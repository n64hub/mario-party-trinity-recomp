// One MP2 minigame played from an MP3 party. MP3 is the program (its own main.cpp, launcher and settings), and MP2's
// game, linked in as build/mp2_all.o (tools/build.sh), is a second game in slot 1 of the runtime's slots
// (runtime-patches/slots.patch). Both games stay alive: a game's threads are host threads, so a copy of its RDRAM could
// not be resumed, and switching between them is a swap of their state.
//
// MP2 boots once, at MP3's first frame, and runs only its core init: its first trip to an overlay (its boot leaving for
// the logos, 0x57) reaches the hook at its omOvlGotoEx (mp2_goto_hook), which parks it there and switches back to MP3.
// Nothing of it has been shown or heard by then.
//
// MP3's roulette (mp3-patches/roulette.c) draws a free-for-all, 1 vs 3 or 2 vs 2 minigame from one pool of the kind,
// MP3's and MP2's, each shown by its own name, and tells this program which it landed on (combined_roulette_landed).
// MP3's board leaves for a minigame with the screen faded to black and its music faded out, by its boardcall overlay
// (0x47) going to the minigame's instructions (0x70) (lib/marioparty3's ovl_80_shared_board). For an MP2 one, the hook
// at MP3's omOvlGotoEx (__wrap_mp_survey_goto, the linker's --wrap of MP3's survey hook) switches to MP2 there instead,
// with MP3's players: their characters, controllers, which ones the computer plays and how well. MP2 takes
// them where it was parked and goes to the minigame's explanation screen (0x5F/0x60), as its debug menu does, which goes
// to the minigame as a board's does. When the minigame leaves, the hook reads each player's coins and bonus coins (10
// for a win) from MP2's memory, parks MP2 there for the next one and switches back. MP3 writes them as its own
// minigame would have (GwPlayer's gameCoin and bonusCoin) and goes to its minigame results (0x71) in place of the
// instructions, which add them to the players' coins and go back to the board. Each game's values cross only here, in
// its own layout, by the plain struct between them.
//
//   COMBINED_MP2            the roulette's pools: 0 MP3's minigames alone, 1 MP3's and MP2's (1), 2 MP2's alone (for
//                           a test, an MP2 one every time)
//   COMBINED_MP2_ROM        MP2's ROM (marioparty2.us.z64 in the working directory)
//
// Each step prints its time, the process's memory and both games' frame counts to stderr, "[combined] ...".

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "recomp.h"
#include "ultramodern/ultra64.h"
#include "ultramodern/ultramodern.hpp"
#include "librecomp/game.hpp"
#include "librecomp/rsp.hpp"

extern "C" void mp2_register_overlays();
extern "C" void mp2_register_patches();
extern "C" void mp2_recomp_entrypoint(uint8_t* rdram, recomp_context* ctx);
extern "C" gpr mp2_get_entrypoint_address();
extern "C" RspExitReason mp2_aspMain_run(uint8_t* rdram, uint32_t ucode_addr);
extern "C" void mp2_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
extern "C" void __real_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
// MP3's main.cpp's reading of the audio queue (osAiGetLength's): the frames queued less a retrace.
size_t get_frames_remaining();

namespace {
    const std::u8string mp2_game_id = u8"marioparty2.n64.us.1.0";

    constexpr gpr addr(uint32_t a) { return (gpr)(int32_t)a; }

    // MP3's (lib/marioparty3: include/game/gamework_data.h, src/objmain.c, include/common_structs.h).
    namespace mp3 {
        constexpr gpr OMOVL = addr(0x800CE200);          // the overlay running (omOvlGotoEx's last)
        constexpr gpr PLAYERS = addr(0x800D1108);        // GwPlayer[4]
        constexpr int PLAYER_SIZE = 0x38;
        constexpr int CPU_DIFFICULTY = 0x01, PORT = 0x02, CHR = 0x03, STAT = 0x04; // STAT bit 0: the computer plays
        constexpr int GAME_COIN = 0x06, BONUS_COIN = 0x08, COIN = 0x0A;
        constexpr gpr MINIGAME_INDEX = addr(0x800CD068); // GwSystem's, the minigame's overlay (1 to 0x46)
        constexpr gpr MINIGAME_TABLE = addr(0x800A6D44); // MinigameTable[], 0x14 bytes each, the type its first byte
        constexpr int MINIGAME_SIZE = 0x14;
        constexpr int GROUP = 0x00;                      // the team, in 1 vs 3 and 2 vs 2
        // The table's types, not the roulette's kinds (enums.h's MINIGAME_TYPE, 0 4P 1 1v3 2 2v2): its 1 vs 3
        // minigames (1 to 0x0A) are 2, its 2 vs 2 ones (0x0B to 0x14) 1.
        constexpr int TYPE_4P = 0, TYPE_1V3 = 2, TYPE_2V2 = 1;
        constexpr int32_t BOARDCALL = 0x47, INSTRUCTIONS = 0x70, RESULTS = 0x71;
        constexpr int32_t RESULTS_STAT = 0x12;           // what the instructions leave for a party minigame's results
    }

    // MP2's (lib/marioparty2: include/common_structs.h, src/objmain.c, src/68990.c, ovl_00_Debug).
    namespace mp2 {
        constexpr gpr OMOVL = addr(0x800FA63C);          // the overlay running
        constexpr gpr PLAYERS = addr(0x800FD2C0);        // gPlayers[4]
        constexpr int PLAYER_SIZE = 0x34;
        constexpr int GROUP = 0x00, CPU_DIFFICULTY = 0x01, PORT = 0x03, CHARACTER = 0x04;
        constexpr int FLAGS = 0x06;                      // s16, bit 0: the computer plays
        constexpr int COINS_MG = 0x0A, COINS_MG_BONUS = 0x0C;
        constexpr gpr MINIGAME_INDEX = addr(0x800F93C8); // GwSystem's chosenMinigameIndex
        constexpr gpr SKIP_EXPLANATION = addr(0x800F93CD); // GwSystem's unk_25
        constexpr gpr FLAGS_ARRAY = addr(0x800F8CD8);    // _SetFlag's bits, 8 a byte
        constexpr int FLAG_NO_RESULTS = 0xC, FLAG_NO_RESULTS_2 = 0x13; // either sends the minigame back, not to 0x70
        constexpr int MINIGAME_FIRST = 0x01, MINIGAME_LAST = 0x3C; // the minigames' overlays
        constexpr int32_t EXPLANATION_STAT = 0x84;       // as the debug menu goes there
        constexpr int CHARACTERS = 6;                    // Mario, Luigi, Peach, Yoshi, Wario, DK: as MP3's first six
        int32_t explanation(int id) { return id < 30 ? 0x5F : 0x60; }
    }

    long env_or(const char* name, long fallback) {
        const char* value = std::getenv(name);
        return value != nullptr && *value != '\0' ? std::strtol(value, nullptr, 0) : fallback;
    }

    const auto started = std::chrono::steady_clock::now();

    double seconds() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    }

    // The process's memory, MiB: all of it, anonymous (heaps, both RDRAMs, the renderer's own), file-backed (the
    // program and its libraries) and shared (the graphics driver's mappings).
    std::string memory() {
        std::ifstream status("/proc/self/status");
        std::string line;
        long rss = -1, anon = -1, file = -1, shmem = -1;
        while (std::getline(status, line)) {
            auto field = [&](const char* name, long& out) {
                if (line.rfind(name, 0) == 0) {
                    out = std::strtol(line.c_str() + std::strlen(name), nullptr, 10) / 1024;
                }
            };
            field("VmRSS:", rss);
            field("RssAnon:", anon);
            field("RssFile:", file);
            field("RssShmem:", shmem);
        }
        char text[128];
        snprintf(text, sizeof(text), "RSS %ld MiB (anon %ld, file %ld, shmem %ld)", rss, anon, file, shmem);
        return text;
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
        recomp::set_rom_contents(std::move(rom));
    }

    // What crosses between the games, in neither's layout.
    struct Player {
        int group = 0;     // the team (1 vs 3: the one 0, the three 1; 2 vs 2: 0 and 1)
        int character = 0; // 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 DK (both games)
        int port = 0;
        bool computer = false;
        int difficulty = 0;
        int coins = 0;     // won in the minigame
        int bonus = 0;     // 10 for a win
    };
    struct Minigame {
        int id = 0;        // MP2's
        Player players[4];
    };
    Minigame minigame;
    int landed = 0; // the MP2 minigame the roulette landed on, its ID, until MP3 leaves for it (0: MP3's)

    enum class Mp2 { Off, Booting, Parked, Playing };
    Mp2 mp2_state = Mp2::Off;
    long frames[ultramodern::slots::max_slots]{};
    std::chrono::steady_clock::time_point mark;
    long mark_frame = 0;

    double ms_since(std::chrono::steady_clock::time_point then) {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - then).count();
    }

    void switch_slot(uint8_t* rdram, int to, const char* why) {
        fprintf(stderr, "[combined] %.3f s: %s: switch %d -> %d at MP3 frame %ld, MP2 frame %ld, %s\n", seconds(), why,
            ultramodern::slots::active(), to, frames[0], frames[1], memory().c_str());
        recomp::slots::switch_to(rdram, to);
        fprintf(stderr, "[combined] %.3f s: back in %d, the switch back %" PRIu64 " us, %s\n", seconds(),
            ultramodern::slots::active(), recomp::slots::last_switch_us(), memory().c_str());
    }

    // MP2's own reading of the audio queue (its main.cpp's get_frames_remaining), from MP3's, while MP2 runs
    // (ultramodern::slots::set_frames_remaining): the frames queued less three retraces, and never more than one. MP2's
    // audio manager makes each buffer a retrace's frames less this, so it keeps about two retraces more queued than
    // with MP3's, which left it 7 ms: every stall of its audio thread longer than that played silence.
    size_t mp2_frames_remaining() {
        const size_t retrace = ultramodern::slots::audio_frequency() / 60;
        const size_t queued_less_one = get_frames_remaining();
        const size_t remaining = queued_less_one > 2 * retrace ? queued_less_one - 2 * retrace : 0;
        return remaining < retrace ? remaining : retrace;
    }

    void boot_mp2(uint8_t* rdram) {
        static recomp::GameEntry entry{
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
        recomp::register_game(entry);
        recomp::slots::set_slot_game(1, mp2_game_id, register_mp2);
        ultramodern::slots::set_frames_remaining(1, mp2_frames_remaining);
        mp2_state = Mp2::Booting;
        mark = std::chrono::steady_clock::now();
        switch_slot(rdram, 1, "MP2's boot");
    }

    void frame_hook(uint8_t* rdram) {
        const int slot = ultramodern::slots::active();
        frames[slot]++;
        static const bool enabled = env_or("COMBINED_MP2", 1) != 0;
        if (slot == 0 && mp2_state == Mp2::Off && enabled) {
            boot_mp2(rdram);
        }
    }

    const bool hooked = [] {
        ultramodern::slots::set_frame_hook(frame_hook);
        return true;
    }();

    long pools() {
        static const long mode = env_or("COMBINED_MP2", 1);
        return mode;
    }

    void set_flag(uint8_t* rdram, gpr flags, int flag, bool on) {
        const uint8_t bit = 1 << (flag % 8);
        uint8_t& byte = (uint8_t&)MEM_B(flag / 8, flags);
        byte = on ? (byte | bit) : (byte & ~bit);
    }
}

// The roulette's natives (mp3-patches/roulette.c). combined_roulette_mp2(): its pools' MP2 part, 0 none, 1 MP2's with
// MP3's, 2 MP2's alone (COMBINED_MP2), none while MP2 is not there to play them.
extern "C" void combined_roulette_mp2(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = mp2_state == Mp2::Off ? 0 : pools();
}

// combined_roulette_landed(id): the minigame it landed on, its MP2 ID, or 0 for MP3's.
extern "C" void combined_roulette_landed(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    landed = (int32_t)ctx->r4;
    if (landed != 0) {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on MP2's minigame 0x%02X\n", seconds(), landed);
    } else {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on one of MP3's\n", seconds());
    }
}

// MP2's omOvlGotoEx, at its start (its survey hook, renamed by tools/build.sh): where MP2 waits between minigames.
extern "C" void mp2_goto_hook(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    mp2_survey_goto(rdram, overlay, event, stat);
    const int32_t to = (int32_t)*overlay;
    const int32_t from = (int32_t)MEM_W(0, mp2::OMOVL);
    if (mp2_state == Mp2::Booting) {
        fprintf(stderr, "[combined] %.3f s: MP2 booted in %.1f ms, %ld frames, its first trip to 0x%02X: parked there\n",
            seconds(), ms_since(mark), frames[1], to);
    }
    else if (mp2_state == Mp2::Playing && from >= mp2::MINIGAME_FIRST && from <= mp2::MINIGAME_LAST) {
        for (int i = 0; i < 4; i++) {
            const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
            minigame.players[i].coins = (int16_t)MEM_H(mp2::COINS_MG, player);
            minigame.players[i].bonus = (int16_t)MEM_H(mp2::COINS_MG_BONUS, player);
        }
        fprintf(stderr, "[combined] %.3f s: MP2's minigame %d (overlay 0x%02X) over after %.1f s, %ld frames, on to 0x%02X:"
            " coins %d+%d %d+%d %d+%d %d+%d\n", seconds(), minigame.id, from, ms_since(mark) / 1000, frames[1] - mark_frame,
            to, minigame.players[0].coins, minigame.players[0].bonus, minigame.players[1].coins, minigame.players[1].bonus,
            minigame.players[2].coins, minigame.players[2].bonus, minigame.players[3].coins, minigame.players[3].bonus);
    }
    else {
        return;
    }

    mp2_state = Mp2::Parked;
    switch_slot(rdram, 0, "MP2 parked");

    // MP3 asked for a minigame: this trip goes to its explanation screen instead, with MP3's players.
    mp2_state = Mp2::Playing;
    const double resumed_ms = ms_since(mark); // since MP3 asked
    mark = std::chrono::steady_clock::now();
    mark_frame = frames[1];
    bool taken[mp2::CHARACTERS]{};
    for (const Player& p : minigame.players) {
        if (p.character < mp2::CHARACTERS) {
            taken[p.character] = true;
        }
    }
    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        int character = p.character;
        // MP3's own two (Waluigi, Daisy), MP2 has not: a character of MP2's no other player has.
        for (int c = 0; character >= mp2::CHARACTERS && c < mp2::CHARACTERS; c++) {
            if (!taken[c]) {
                taken[c] = true;
                character = c;
            }
        }
        const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
        MEM_B(mp2::GROUP, player) = p.group;
        MEM_B(mp2::CPU_DIFFICULTY, player) = p.difficulty;
        MEM_B(mp2::PORT, player) = p.port;
        MEM_B(mp2::CHARACTER, player) = character;
        MEM_H(mp2::FLAGS, player) = (MEM_H(mp2::FLAGS, player) & ~1) | (p.computer ? 1 : 0);
        MEM_H(mp2::COINS_MG, player) = 0;
        MEM_H(mp2::COINS_MG_BONUS, player) = 0;
    }
    MEM_H(0, mp2::MINIGAME_INDEX) = (int16_t)minigame.id;
    MEM_B(0, mp2::SKIP_EXPLANATION) = 0;
    set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_NO_RESULTS, false);
    set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_NO_RESULTS_2, false);
    *overlay = mp2::explanation(minigame.id);
    *event = 0;
    *stat = mp2::EXPLANATION_STAT;
    fprintf(stderr, "[combined] %.3f s: MP2 resumed %.1f ms after MP3 asked, to its explanation 0x%02X\n",
        seconds(), resumed_ms, (int)*overlay);
}

// MP3's omOvlGotoEx, at its start (its survey hook, by the linker's --wrap): where a board's minigame goes to MP2.
extern "C" void __wrap_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    __real_mp_survey_goto(rdram, overlay, event, stat);
    if ((int32_t)*overlay != mp3::INSTRUCTIONS || (int32_t)MEM_W(0, mp3::OMOVL) != mp3::BOARDCALL) {
        return;
    }
    const int index = (int8_t)MEM_B(0, mp3::MINIGAME_INDEX);
    const int type = index >= 1 ? MEM_B((index - 1) * mp3::MINIGAME_SIZE, mp3::MINIGAME_TABLE) : -1;
    // The teams MP3 made, by their sizes: four of one (each alone), a three and a one, or two and two. A board's own
    // event (a Game Guy's or Bowser's, one player against the rest) makes its own, whatever the minigame's type, and
    // MP3's results pay by the type: one whose teams are not the type's is MP3's own.
    int team_sizes[4] = {};
    for (int i = 0; i < 4; i++) {
        team_sizes[MEM_B(mp3::GROUP, mp3::PLAYERS + i * mp3::PLAYER_SIZE) & 3]++;
    }
    int alone = 0, pairs = 0, threes = 0;
    for (int size : team_sizes) {
        alone += size == 1;
        pairs += size == 2;
        threes += size == 3;
    }
    const int teams_type = alone == 4 ? mp3::TYPE_4P : threes == 1 ? mp3::TYPE_1V3 : pairs == 2 ? mp3::TYPE_2V2 : -1;
    // The roulette's MP2 minigame, MP3's first of the kind standing in for it as the minigame_index.
    const int id = landed;
    landed = 0;
    if (id == 0 || type != teams_type || mp2_state != Mp2::Parked) {
        fprintf(stderr, "[combined] %.3f s: MP3's minigame 0x%02X, of type %d (its teams' %d)%s: MP3's own, %s\n", seconds(),
            index, type, teams_type, id != 0 ? ", MP2's landed on but its teams or MP2 not there" : "", memory().c_str());
        return;
    }

    minigame.id = id;
    for (int i = 0; i < 4; i++) {
        const gpr player = mp3::PLAYERS + i * mp3::PLAYER_SIZE;
        minigame.players[i] = Player{
            .group = MEM_B(mp3::GROUP, player),
            .character = MEM_B(mp3::CHR, player),
            .port = MEM_B(mp3::PORT, player),
            .computer = (MEM_B(mp3::STAT, player) & 1) != 0,
            .difficulty = MEM_B(mp3::CPU_DIFFICULTY, player),
        };
    }
    fprintf(stderr, "[combined] %.3f s: MP2's minigame 0x%02X (type %d, MP3's 0x%02X standing in); teams %d%d%d%d, characters"
        " %d %d %d %d, computers %d%d%d%d\n", seconds(), minigame.id, type, index, minigame.players[0].group, minigame.players[1].group,
        minigame.players[2].group, minigame.players[3].group, minigame.players[0].character, minigame.players[1].character,
        minigame.players[2].character, minigame.players[3].character, minigame.players[0].computer,
        minigame.players[1].computer, minigame.players[2].computer, minigame.players[3].computer);

    mark = std::chrono::steady_clock::now();
    switch_slot(rdram, 1, "MP3's minigame");

    // Back with what each player won, as MP3's own minigame leaves it: its results add it to their coins.
    for (int i = 0; i < 4; i++) {
        const gpr player = mp3::PLAYERS + i * mp3::PLAYER_SIZE;
        MEM_H(mp3::GAME_COIN, player) = (int16_t)minigame.players[i].coins;
        MEM_H(mp3::BONUS_COIN, player) = (int16_t)minigame.players[i].bonus;
        fprintf(stderr, "[combined] MP3's player %d: %d coins, +%d from the minigame, +%d bonus\n", i + 1,
            (int16_t)MEM_H(mp3::COIN, player), minigame.players[i].coins, minigame.players[i].bonus);
    }
    *overlay = mp3::RESULTS;
    *event = 0;
    *stat = mp3::RESULTS_STAT;
}
