// Online play in the combined program: the engine's netplay (lib/mario-party-engine's docs/netplay.md) with every
// player on the same game, MP3's or a guest's, frame for frame.
//
// One netplay, MP3's. Each game's patches call the engine's native mp_netplay_flush from their own pad flush, and the
// guests' netplay code (their src/game/netplay.cpp) asks the engine for the match. Built alone, each game has its own
// copy of the engine's netplay; here the guests' copies are left out of the link (tools/build.sh,
// tools/build_windows.sh), so their calls reach MP3's: one match, one frame count, whichever game is playing. That
// needs one layout of the engine's netplay hooks in all three games, which tools/netplay_layout.sh checks before the
// guests are linked.
//
// Each game's hooks. Every game fills mp_netplay::hooks() in its own init_netplay: its noise list, the bytes of state
// its patches keep, its own noise each frame. MP3's main.cpp runs MP3's; online_init (from the launcher, before any
// match) runs the guests' in turn, keeps what each filled, and leaves the hooks MP3's but for the noise, which the
// checker then asks for each frame by the game playing (the runtime's slots: MP3 0, MP2 1, MP1 2). All three games
// share one RDRAM, swapped in by the slot playing, so the checker hashes whichever game is live with no change.
//
// The checker's area past the 8 MB covers the patches' state of the game that keeps the most (MP3's 0x7000); for a game
// that keeps less, the rest is noise while it plays.
//
// The settings two players must share are MP3's (the guests' switches are MP3's here: tools/guest_settings.txt), and
// 2D Backgrounds, as Zoom to Fill moves a guest's sprites in its memory, and Costumes on Boards and in
// Minigames, as the players' models are there too. The play options, the held screen and the
// message box are MP3's.
//
// The window shape a match plays by is the engine's for MP3 (its own native); each guest's own engine code (its
// widening, its sprite drop bounds) reads it from MP3's match too.
//
// The program's own files the games read go with the host's save (combined_own_files, src/combined.cpp).
//
// The facts across a switch. Each frame a game's pad flush gives the engine this PC's sound facts (is a sound player
// busy, which songs and voices play) and takes back every PC's, joined, from a frame or two back (mp_netplay::facts_age),
// so that the game asks the same question of every PC's sound and gets one answer. Just after a switch those frames
// back were the other game's: its facts, of its own sound. An MP2 minigame resumed after MP3's board read "song 0
// stopped" from MP3's facts, and its song check (MP2's func_80011018_11C18) asks a song the facts say stopped of this
// PC's own sound thread: one PC's had stopped the song left from before the park, the other's not yet, and the two
// games parted. So here (__wrap_mp_netplay_flush) facts from a frame another game played are not handed on: the game
// gets the last it had from its own frames, from before it was set aside, as its sound was then; a game with none yet in
// this match gets every fact set (all busy and playing: it waits on them, the same on every PC). Every PC switches on
// the same frame and the facts' age is the same on all, so they all hand on the same.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "recomp.h"
#include "start_watch.h"
#include "ultramodern/ultramodern.hpp"
#include "recompui/config.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/engine_native.h"

// Each guest's own (tools/build.sh and tools/coff_names.py name them so): its game's init_netplay, which fills
// mp_netplay::hooks(), and its engine's mp_display_list::set_play_aspect_source.
extern "C" void mp2_init_netplay();
extern "C" void mp1_init_netplay();
extern "C" void mp2_set_play_aspect_source(float (*source)());
extern "C" void mp1_set_play_aspect_source(float (*source)());

// The engine's mp_netplay_flush (its src/netplay/engine_native.cpp): every game's pad flush calls it, and reaches
// __wrap_mp_netplay_flush first (the linker's wrap, cmake/inject.cmake).
extern "C" void __real_mp_netplay_flush(uint8_t* rdram, recomp_context* ctx);

// src/combined.cpp: the program's own files a game reads (the guests' minigame records, the Mini-Game Room's played
// list), as bytes, and taking the host's for the match.
std::vector<uint8_t> combined_own_files();
void combined_use_own_files(const std::vector<uint8_t>& bytes);
// src/combined.cpp: MP2's and MP1's boots, once, at MP3's first pad flush.
void combined_boot_guests(uint8_t* rdram);
// src/combined.cpp: MP3's party setup, the characters in the outfits chosen there.
void combined_dress_setup(uint8_t* rdram);
// src/combined.cpp: a guest's main sound set, after its boot's trip.
void combined_guest_sound_set(uint8_t* rdram, int slot);

namespace {
    constexpr int GAMES = 3; // the runtime's slots: MP3, MP2, MP1
    const char* const NAMES[GAMES] = { "MP3", "MP2", "MP1" };
    constexpr uint32_t PATCHES = 0x00801000u; // the runtime's patch_rdram_start, as an offset

    struct GameHooks {
        std::vector<netplay::NoiseRange> noise;
        uint32_t patch_state = 0;
        std::function<void(const uint8_t* rdram, std::vector<netplay::Range>& dynamic, uint32_t& noise_mask)> dynamic_noise;
    };
    GameHooks games[GAMES];
    uint32_t patch_state = 0; // the most any game keeps: the checker's

    GameHooks taken(const mp_netplay::Hooks& h) {
        return { h.noise, h.patch_state, h.dynamic_noise };
    }

    // The live game's noise: its own this frame, its list's lines this frame's mask turns on, and the patches' area
    // past its state.
    void live_noise(const uint8_t* rdram, std::vector<netplay::Range>& dynamic, uint32_t& noise_mask) {
        const int slot = ultramodern::slots::active();
        noise_mask = 0;
        if (slot < 0 || slot >= GAMES) {
            return;
        }
        const GameHooks& g = games[slot];
        uint32_t mask = 0;
        if (g.dynamic_noise) {
            g.dynamic_noise(rdram, dynamic, mask);
        }
        for (const netplay::NoiseRange& n : g.noise) {
            if (n.when < 0 || (n.when < 32 && (mask >> n.when & 1) != 0)) {
                dynamic.push_back(n.range);
            }
        }
        if (g.patch_state < patch_state) {
            dynamic.push_back({ PATCHES + g.patch_state, netplay::RDRAM_8MB + netplay::BUCKET_SIZE });
        }
    }

    std::string value_text(const recomp::config::ConfigValueVariant& value) {
        return std::visit([](const auto& v) -> std::string {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, std::string>) {
                return v;
            }
            else if constexpr (std::is_arithmetic_v<T>) {
                return std::to_string(v);
            }
            else {
                return "?";
            }
        }, value);
    }

    // The facts across a switch (the top of this file): the match's frames so far, the game that played each of the
    // last PLAYED (more than any facts' age), and each game's last facts from its own frames.
    constexpr uint32_t PLAYED = 256;
    uint64_t flushed = 0;
    int8_t played_by[PLAYED];
    uint32_t own_facts[GAMES];
    bool has_own[GAMES];
    int lent_to = -1; // the game last handed facts not from its own frames, to say so once a switch

    float match_aspect() {
        netplay::Session* s = mp_netplay::session();
        return s != nullptr ? s->play_aspect() : 0.0f;
    }

    // No match yet: the next one counts its frames from 0.
    void no_facts() {
        flushed = 0;
        std::fill(has_own, has_own + GAMES, false);
        lent_to = -1;
    }

    // The facts the game playing is handed this frame (the top of this file).
    void hand_facts(uint8_t* rdram, gpr io, int slot, bool in_match) {
        if (!in_match || slot < 0 || slot >= GAMES) {
            no_facts();
            return;
        }
        const uint64_t now = flushed++;
        played_by[now % PLAYED] = int8_t(slot);
        const uint64_t age = mp_netplay::facts_age();
        if (age > now || age >= PLAYED) {
            return; // from before the match's first frame: the engine's own
        }
        const int from = played_by[(now - age) % PLAYED];
        if (from == slot) {
            own_facts[slot] = uint32_t(MEM_W(0, io));
            has_own[slot] = true;
            lent_to = -1;
            return;
        }
        MEM_W(0, io) = int32_t(has_own[slot] ? own_facts[slot] : 0xFFFFFFFFu);
        if (lent_to != slot) {
            lent_to = slot;
            fprintf(stderr, "[combined] online: %s's facts at match frame %llu are %s's (its frame %llu): it keeps %s\n",
                NAMES[slot], (unsigned long long)now, NAMES[from], (unsigned long long)(now - age),
                has_own[slot] ? "its own from before" : "every fact set");
        }
    }
}

extern "C" void __wrap_mp_netplay_flush(uint8_t* rdram, recomp_context* ctx) {
    const gpr io = ctx->r4;
    const int slot = ultramodern::slots::active();
    start_watch::running(); // before the match's wait for the other players
    __real_mp_netplay_flush(rdram, ctx);
    hand_facts(rdram, io, slot, uint32_t(ctx->r2) != 0);
    combined_guest_sound_set(rdram, slot);
    if (slot == 0) {
        combined_boot_guests(rdram); // their own pad flushes come here in turn, on the match's next frames
        combined_dress_setup(rdram);
    }
}

// The game starts over in the window it runs in (src/combined.cpp's starts_over): its match hasn't had a frame.
void combined_online_starts_over() {
    no_facts();
}

// Once, after MP3's init_netplay and before any match: the launcher's (src/launcher.cpp), before its Online option.
void combined_online_init() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    mp_netplay::Hooks& h = mp_netplay::hooks();
    const mp_netplay::Hooks mp3 = h;
    games[0] = taken(mp3);
    // Here MP3's sound heap is not where its own list says (0x802E0000): mp3-patches/boards.c moves it to 1 MB at
    // 0x80400000, for the guest boards' banks. Its mix commands there are made on the sound clock, which differs from
    // PC to PC (a first online run went out of step on them at frame 40, before any switch).
    games[0].noise.push_back({ { 0x00400000u, 0x00500000u }, -1,
        "MP3's sound heap, moved to 0x80400000 by mp3-patches/boards.c (AUDIO_HEAP): voices and mix commands" });
    h = {};
    mp2_init_netplay();
    games[1] = taken(h);
    h = {};
    mp1_init_netplay();
    games[2] = taken(h);

    h = mp3;
    h.noise.clear();
    patch_state = 0;
    for (const GameHooks& g : games) {
        patch_state = std::max(patch_state, g.patch_state);
    }
    h.patch_state = patch_state;
    h.dynamic_noise = live_noise;
    h.settings = [mp3_settings = mp3.settings]() {
        std::vector<std::pair<std::string, std::string>> out;
        if (mp3_settings) {
            out = mp3_settings();
        }
        for (const char* key : {"bg_2d_mode", "board_costumes", "minigame_costumes"}) {
            out.emplace_back(key, value_text(recompui::config::get_graphics_config().get_option_value(key)));
        }
        return out;
    };
    mp2_set_play_aspect_source(match_aspect);
    mp1_set_play_aspect_source(match_aspect);
    mp_netplay::set_extra_save(combined_own_files, combined_use_own_files);
    for (int i = 0; i < GAMES; i++) {
        fprintf(stderr, "[combined] online: %s's noise list %zu ranges, %s, patches' state 0x%X\n", NAMES[i],
            games[i].noise.size(), games[i].dynamic_noise ? "its own noise each frame" : "no noise of its own",
            games[i].patch_state);
    }
}
