// The spike's switch: MP3 is the program (its own main.cpp, launcher and settings), and MP2's game, linked in as
// build/mp2_all.o (tools/build.sh), is a second game in slot 1 of the runtime's slots (runtime-patches/slots.patch).
// A frame hook, called on the game's thread at each osViSwapBuffer, counts each game's frames and switches by them:
//
//   COMBINED_SWITCH_AT   MP3's frames before the first switch to MP2 (1200)
//   COMBINED_GUEST       MP2's frames each time before it switches back (600)
//   COMBINED_HOST        MP3's frames after each return before the next switch (600)
//   COMBINED_TRIPS       how many times MP3 goes to MP2 and back (2: MP2's boot, then MP2 resumed where it was)
//   COMBINED_MP2_ROM     MP2's ROM (marioparty2.us.z64 in the working directory)
//
// Each switch prints its time, the process's memory and both games' frame counts to stderr, "[combined] ...".

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "ultramodern/ultra64.h"
#include "ultramodern/ultramodern.hpp"
#include "librecomp/game.hpp"
#include "librecomp/rsp.hpp"

extern "C" void mp2_register_overlays();
extern "C" void mp2_register_patches();
extern "C" void mp2_recomp_entrypoint(uint8_t* rdram, recomp_context* ctx);
extern "C" gpr mp2_get_entrypoint_address();
extern "C" RspExitReason mp2_aspMain_run(uint8_t* rdram, uint32_t ucode_addr);

namespace {
    const std::u8string mp2_game_id = u8"marioparty2.n64.us.1.0";

    long env_or(const char* name, long fallback) {
        const char* value = std::getenv(name);
        return value != nullptr && *value != '\0' ? std::strtol(value, nullptr, 0) : fallback;
    }

    long rss_kib() {
        std::ifstream status("/proc/self/status");
        std::string line;
        while (std::getline(status, line)) {
            if (line.rfind("VmRSS:", 0) == 0) {
                return std::strtol(line.c_str() + 6, nullptr, 10);
            }
        }
        return -1;
    }

    RspUcodeFunc* mp2_get_rsp_microcode(const OSTask* task) {
        if (task->t.type == M_AUDTASK) {
            return mp2_aspMain_run;
        }
        fprintf(stderr, "[combined] MP2: unknown task %" PRIu32 "\n", task->t.type);
        return nullptr;
    }

    // Slot 1's game, registered on its first switch, on its own start thread, with slot 1's tables in place.
    void register_mp2(uint8_t* rdram) {
        (void)rdram;
        mp2_register_overlays();
        mp2_register_patches();
        recomp::rsp::set_callbacks({ .get_rsp_microcode = mp2_get_rsp_microcode });

        const char* path = std::getenv("COMBINED_MP2_ROM");
        std::ifstream file(path != nullptr ? path : "marioparty2.us.z64", std::ios::binary);
        std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (rom.size() < 0x1000 || rom[0] != 0x80 || rom[1] != 0x37) {
            fprintf(stderr, "[combined] MP2's ROM (big-endian .z64) not found: COMBINED_MP2_ROM\n");
            std::exit(1);
        }
        fprintf(stderr, "[combined] MP2 registered, its ROM %zu bytes\n", rom.size());
        recomp::set_rom_contents(std::move(rom));
    }

    const auto started = std::chrono::steady_clock::now();

    // Seconds since the program started, to match the switches with a run's shots.
    double seconds() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    }

    long frames[ultramodern::slots::max_slots]{};
    long trips = 0;
    long since = 0;

    void switch_slot(uint8_t* rdram, int to) {
        const int from = ultramodern::slots::active();
        const long before = rss_kib();
        fprintf(stderr, "[combined] %.2f s: switch %d -> %d at MP3 frame %ld, MP2 frame %ld, RSS %ld MiB\n",
            seconds(), from, to, frames[0], frames[1], before / 1024);
        // Reset before the switch: the other game counts its frames while this thread waits in switch_to.
        since = 0;
        recomp::slots::switch_to(rdram, to);
        // Back in `from`, after the other game ran and switched back: the time printed is that switch's, back here.
        fprintf(stderr, "[combined] %.2f s: back in %d: the switch back took %" PRIu64 " us; RSS %ld MiB\n",
            seconds(), from, recomp::slots::last_switch_us(), rss_kib() / 1024);
        since = 0;
    }

    void frame_hook(uint8_t* rdram) {
        const int slot = ultramodern::slots::active();
        frames[slot]++;
        since++;
        static const long switch_at = env_or("COMBINED_SWITCH_AT", 1200);
        static const long guest = env_or("COMBINED_GUEST", 600);
        static const long host = env_or("COMBINED_HOST", 600);
        static const long max_trips = env_or("COMBINED_TRIPS", 2);

        if (slot == 0) {
            const long wait = trips == 0 ? switch_at : host;
            if (trips < max_trips && since >= wait) {
                if (trips == 0) {
                    static recomp::GameEntry mp2{
                        .rom_hash = 0xd2dbfb3b4d7a5e81ULL,
                        .internal_name = "MarioParty2",
                        .display_name = "Mario Party 2",
                        .game_id = mp2_game_id,
                        .mod_game_id = "marioparty2",
                        .save_type = recomp::SaveType::Eep4k,
                        .is_enabled = false,
                        .entrypoint_address = mp2_get_entrypoint_address(),
                        .entrypoint = mp2_recomp_entrypoint,
                    };
                    recomp::register_game(mp2);
                    recomp::slots::set_slot_game(1, mp2_game_id, register_mp2);
                }
                trips++;
                switch_slot(rdram, 1);
            }
        }
        else if (since >= guest) {
            switch_slot(rdram, 0);
        }
    }

    const bool hooked = [] {
        ultramodern::slots::set_frame_hook(frame_hook);
        return true;
    }();
}
