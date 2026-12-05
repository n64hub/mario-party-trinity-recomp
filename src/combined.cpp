// MP2's and MP1's minigames played from an MP3 party. MP3 is the program (its own main.cpp, launcher and settings), and
// MP2's game, linked in as build/mp2_all.o (tools/build.sh), is a second game in slot 1 of the runtime's slots
// (runtime-patches/slots.patch), MP1's (build/mp1_all.o) a third in slot 2. All the games stay alive: a game's threads are host threads, so a copy of its RDRAM could
// not be resumed, and switching between them is a swap of their state.
//
// MP2 boots once, at MP3's first frame, and runs only its core init: its first trip to an overlay (its boot leaving for
// the logos, 0x57) reaches the hook at its omOvlGotoEx (mp2_goto_hook), which parks it there and switches back to MP3.
// Nothing of it has been shown or heard by then. MP1 boots the same way at MP3's next frame, and parks at its first trip
// (its boot leaving for the logos, 0x67, or the save's check, 0x68: lib/marioparty's src/engine/gameman.c).
//
// MP3's roulette (mp3-patches/roulette.c) draws each kind's minigame (free-for-all, 1 vs 3, 2 vs 2, Item, Battle and
// Duel) from one pool of the kind, MP3's, MP2's and MP1's (4-player, 1 vs 3, 2 vs 2, and its 1-player ones as Item
// minigames), each shown by its own name, and tells this program which it landed on (combined_roulette_landed).
// MP3's board leaves for a minigame with the screen faded to black and its music faded out, by its boardcall overlay
// (0x47) calling the minigame's instructions (0x70) (lib/marioparty3's ovl_80_shared_board). For a party's minigame
// MP2 plays (one of MP2's the roulette landed on), the hook at
// MP3's omOvlGotoEx (__wrap_mp_survey_goto, the linker's --wrap of MP3's survey hook) switches to MP2 there instead,
// with MP3's players: their characters, controllers, which ones the computer plays and how well, and what the kind
// needs (the Battle's pot, the Item minigame's player, the Duel's two). MP2 takes them where it was parked and goes to
// the minigame as its own board would: its explanation screen (0x5F/0x60), or for a Duel its overlay. When the
// minigame leaves, the hook reads its outcome from MP2's memory, parks MP2 there for the next one and switches back,
// and MP3 goes on as after its own minigame of that kind, which pays by its own rules:
//
//   kind          from MP2 (gPlayers)              into MP3 (GwPlayer)            MP3 goes to
//   4P, 1v3, 2v2  coins_mg, coins_mg_bonus         gameCoin, bonusCoin            its minigame results (0x71)
//   Battle        each one's place (coins_mg_bonus) bonusCoin, 0 first            its Battle results (0x74): the pot
//   Item          the item won (coins_mg_bonus)    the player's bonusCoin, MP3's ID the board, which gives it
//   Duel          the winner (0x800FC880)          bonusCoin, 10 the winner's     the board, which pays the stake
//
// A Duel plays without MP2's wager (as from its debug menu, not Mario Land): MP3's board has taken the stake and pays it.
//
// MP1 plays a minigame of its own the roulette landed on the same way (mp1_goto_hook): MP3's players set in its
// GwPlayer, the minigame's ID in GwSystem (unk_1E, which its explanation screen 0x6F reads), the teams its kind's, and
// its explanation screen then the minigame, as its board goes there. Its outcome is each one's coins_mg (the winner's 10
// in it, as its results 0x7C would add it), which goes into MP3's gameCoin, bonusCoin 0, and MP3 goes to its results.
// Its 1-player ones are MP3's Item minigames: the player alone in group 0 and MP1's current player; any coins won is a
// win, which gets one of Toad's items (mp3::TOAD_ITEMS, drawn by MP3's MBRand) into their bonusCoin, and MP3's board
// gives it as after its own Item minigame.
// Bowser's Chance Time (MP2's Chance Time scene, 0x34, with Bowser hosting) goes the same way, for the Bowser Bomb on a
// board with no Baby Bowser (combined_chance_time): MP3's players, coins and Stars in, the coins and Stars it moved out.
//
// Each game's values cross only here, in its own layout, by the plain struct between them.
//
//   COMBINED_MP2            the roulette's pools: 0 MP3's minigames alone, 1 MP3's and MP2's (1), 2 MP2's alone (for
//                           a test, an MP2 one every time)
//   COMBINED_MP2_ROM        MP2's ROM (marioparty2.us.z64 in the working directory)
//   COMBINED_BABY_BOWSER    for a test, Baby Bowser on the board played, for the Bowser Bomb: his space's index, or
//                           playerN for the space before player N's (1 to 4)
//   COMBINED_CHARACTERS     the first players' characters as MP3's are handed to a guest's minigame, a digit each, MP3's
//                           numbers (67: Waluigi and Daisy), for a test of MP3's own two in one (MP3's party picks at
//                           random)
//   COMBINED_MP1            the roulette's pools, as COMBINED_MP2 for MP1's: 0 MP1 not booted, 1 its minigames with
//                           the others (1), 2 without MP3's (for a test, with COMBINED_MP2=0 an MP1 one every
//                           4-player, 1 vs 3, 2 vs 2 and Item roulette)
//   COMBINED_MP1_ROM        MP1's ROM (marioparty.us.z64 in the working directory)
//
// MP1 is in the program when COMBINED_WITH_MP1 is 1, which cmake/inject.cmake sets in both builds (Linux links
// mp1_all.o, Windows MP1's renamed objects).
//
// Each step prints its time, the process's memory and the games' frame counts to stderr, "[combined] ...".

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iterator>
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
#ifndef COMBINED_WITH_MP1
#define COMBINED_WITH_MP1 0
#endif
#if COMBINED_WITH_MP1
extern "C" void mp1_register_overlays();
extern "C" void mp1_register_patches();
extern "C" void mp1_recomp_entrypoint(uint8_t* rdram, recomp_context* ctx);
extern "C" gpr mp1_get_entrypoint_address();
extern "C" RspExitReason mp1_aspMain_run(uint8_t* rdram, uint32_t ucode_addr);
extern "C" void mp1_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
#endif
extern "C" void __real_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
// MP3's main.cpp's reading of the audio queue (osAiGetLength's): the frames queued less a retrace.
size_t get_frames_remaining();

namespace {
    const std::u8string mp2_game_id = u8"marioparty2.n64.us.1.0";
    const std::u8string mp1_game_id = u8"marioparty.n64.us.1.0";

    constexpr gpr addr(uint32_t a) { return (gpr)(int32_t)a; }

    // The kinds of minigame MP2 and MP1 play for MP3, in none's numbering. Bowser's Chance Time is no minigame but a
    // scene of MP2's own (its overlay 0x34), played the same way.
    enum class Kind { None, FourPlayer, OneVsThree, TwoVsTwo, Battle, Item, Duel, ChanceTime };
    constexpr const char* kind_names[] = { "none", "4-player", "1 vs 3", "2 vs 2", "Battle", "Item", "Duel",
        "Bowser's Chance Time" };

    // The items an Item minigame gives, in MP2's numbering (its gPlayers' item).
    enum class Item { None = -1, Mushroom, SkeletonKey, PlunderChest, BowserBomb, DuelingGlove, WarpBlock,
        GoldenMushroom, BooBell, BowserSuit, MagicLamp, Count };

    // MP3's (lib/marioparty3: include/game/gamework_data.h, src/objmain.c, include/common_structs.h,
    // ovl_80_shared_board).
    namespace mp3 {
        constexpr gpr OMOVL = addr(0x800CE200);          // the overlay running (omOvlGotoEx's last)
        constexpr gpr OMOVLHISIDX = addr(0x800A1768);    // s16, omovlhis's top
        constexpr gpr OMOVLHIS = addr(0x800D2010);       // omOvlHisData[12]: s32 overlay, s16 event, u16 stat
        constexpr int OMOVLHIS_SIZE = 0x08;
        constexpr gpr PLAYERS = addr(0x800D1108);        // GwPlayer[4]
        constexpr int PLAYER_SIZE = 0x38;
        constexpr int CPU_DIFFICULTY = 0x01, PORT = 0x02, CHR = 0x03, STAT = 0x04; // STAT bit 0: the computer plays
        constexpr int GAME_COIN = 0x06, BONUS_COIN = 0x08, COIN = 0x0A, STAR = 0x0E;
        constexpr gpr PLAY_MODE = addr(0x800CD058);      // GwSystem's, bit 1: Duel mode (its own duels, 0x73)
        constexpr gpr CURRENT_PLAYER = addr(0x800CD067); // s8, GwSystem's: whose turn it is
        constexpr gpr MINIGAME_INDEX = addr(0x800CD068); // GwSystem's, the minigame's overlay (1 to 0x46)
        constexpr gpr DUEL_OPPONENT = addr(0x800CD0B0);  // s16, GwSystem's unk_58: the Duel's other player
        constexpr gpr DUEL_STAKE = addr(0x800CD0B2);     // s16, the coins each puts in
        constexpr gpr BATTLE_POT = addr(0x800CC698);     // s16, the Battle's coins
        constexpr gpr MINIGAME_TABLE = addr(0x800A6D44); // MinigameTable[], 0x14 bytes each, the type its first byte
        constexpr int MINIGAME_SIZE = 0x14;
        constexpr int GROUP = 0x00;                      // the team
        // The table's types, not the roulette's kinds (enums.h's MINIGAME_TYPE, 0 4P 1 1v3 2 2v2): its 1 vs 3
        // minigames (1 to 0x0A) are 2, its 2 vs 2 ones (0x0B to 0x14) 1.
        constexpr int TYPE_4P = 0, TYPE_1V3 = 2, TYPE_2V2 = 1, TYPE_BATTLE = 3, TYPE_DUEL = 4, TYPE_ITEM = 5;
        constexpr int32_t BOARDCALL = 0x47, INSTRUCTIONS = 0x70, RESULTS = 0x71, BATTLE_RESULTS = 0x74;
        constexpr int32_t RESULTS_STAT = 0x12;           // what the instructions leave for a party minigame's results
        constexpr int16_t DUEL_WIN = 10;                 // the winner's bonusCoin (MBKettouResultExec)
        // MP3's item for each of MP2's, by name. The Bowser Bomb is MP3's 20, after its own (mp3-patches/bowser_bomb.c).
        constexpr int8_t ITEMS[(int)Item::Count] = { 0, 1, 6, 20, 8, 5, 10, 11, 13, 14 };
        // The items Toad gives on a board (ovl_80_shared_board's D_80101A20, func_800F74E4): Mushroom, Skeleton Key,
        // Boo Repellent, Dueling Glove, Warp Block, Golden Mushroom, Magic Lamp, Cellular Shopper. An MP1 1-player
        // minigame won pays one of them.
        constexpr int8_t TOAD_ITEMS[] = { 0, 1, 12, 8, 5, 10, 14, 4 };
        constexpr gpr RND_SEED = addr(0x80097650);       // u32, rand8's (src/util.c), which MBRand draws from
        // MBRand(n) (ovl_80_shared_board's 101840.c): two of rand8's bytes, as a fraction of n.
        int mb_rand(uint8_t* rdram, int n) {
            auto rand8 = [rdram] {
                const uint32_t seed = (uint32_t)MEM_W(0, RND_SEED) * 0x41C64E6Du + 0x3039u;
                MEM_W(0, RND_SEED) = (int32_t)seed;
                return (uint8_t)((seed + 1) >> 16);
            };
            const int high = rand8();
            const int low = rand8();
            return (int)(((high << 8 | low) / 65536.0f) * n);
        }
        Kind kind(int type) {
            switch (type) {
            case TYPE_4P: return Kind::FourPlayer;
            case TYPE_1V3: return Kind::OneVsThree;
            case TYPE_2V2: return Kind::TwoVsTwo;
            case TYPE_BATTLE: return Kind::Battle;
            case TYPE_DUEL: return Kind::Duel;
            case TYPE_ITEM: return Kind::Item;
            default: return Kind::None;
            }
        }
    }

    // MP2's (lib/marioparty2: include/common_structs.h, src/objmain.c, src/68990.c, ovl_00_Debug, ovl_5F_name).
    namespace mp2 {
        constexpr gpr OMOVL = addr(0x800FA63C);          // the overlay running
        constexpr gpr PLAYERS = addr(0x800FD2C0);        // gPlayers[4]
        constexpr int PLAYER_SIZE = 0x34;
        constexpr int GROUP = 0x00, CPU_DIFFICULTY = 0x01, PORT = 0x03, CHARACTER = 0x04;
        constexpr int FLAGS = 0x06;                      // s16, bit 0: the computer plays
        constexpr int COINS = 0x08, COINS_MG = 0x0A, COINS_MG_BONUS = 0x0C, STARS = 0x0E, ITEM = 0x19;
        constexpr gpr CURRENT_PLAYER = addr(0x800F93C6); // s16, GwSystem's current_player_index
        // s16, GwSystem's current_board_index: the Duel's board, whose duel it is (MP2's duel overlays by board, ROM
        // 0xCD95C, are its minigame table's 0x3B to 0x40 in the same order).
        constexpr gpr CURRENT_BOARD = addr(0x800F93AA);
        constexpr gpr MINIGAME_INDEX = addr(0x800F93C8); // GwSystem's chosenMinigameIndex
        constexpr gpr SKIP_EXPLANATION = addr(0x800F93CD); // GwSystem's unk_25
        constexpr gpr BATTLE_POT = addr(0x800F9208);     // u16, the Battle's coins, as its explanation shows them
        constexpr gpr DUEL_OPPONENTS = addr(0x800F8D1A); // s16, a bit for each player the challenger may pick
        constexpr gpr DUEL_CHALLENGER = addr(0x800F8D1C); // s16, the challenger's bit
        constexpr gpr DUEL_WINNER = addr(0x800FC880);    // s32, the winner's index, -1 a draw
        constexpr gpr DUEL_LOSER = addr(0x800F8C5C);     // s32
        constexpr gpr FLAGS_ARRAY = addr(0x800F8CD8);    // _SetFlag's bits, 8 a byte
        constexpr int FLAG_NO_RESULTS = 0xC, FLAG_NO_RESULTS_2 = 0x13; // either sends the minigame back, not to 0x70
        // A Duel started from Mario Land (0x5B), the only one to set it: clear, a duel plays without a wager, taking
        // and paying no coins of its own (each duel's init reads it into its mode word).
        constexpr int FLAG_DUEL_WAGER = 0x17;
        constexpr int FLAG_DEBUG = 0x19;                 // the debug menu's: a duel's masks and mode from its buttons
        // Chance Time (0x34) hosted by Bowser, as his Bowser space's roulette (0x53) sends it there: his blocks, his
        // text, the coins given to him. MP2's end of the turn clears it.
        constexpr int FLAG_BOWSER_CHANCE_TIME = 0x45;
        // Chance Time's scene: the one on the space is the player whose group is 0, the others 1. It writes the coins
        // and Stars it moves into gPlayers itself, and leaves by omOvlReturnEx(1).
        constexpr int32_t CHANCE_TIME = 0x34;
        constexpr int32_t CHANCE_TIME_STAT = 0x192;      // as its Chance space's turn end goes there
        constexpr gpr MINIGAME_TABLE = addr(0x800CAD90); // D_800CAD90, 8 bytes an ID from 1: s32 overlay, u8 type
        constexpr int MINIGAME_SIZE = 0x08;
        constexpr int TYPE_4P = 0, TYPE_1V3 = 1, TYPE_2V2 = 2, TYPE_BATTLE = 3, TYPE_ITEM = 4, TYPE_DUEL = 7;
        constexpr int DUEL_FIRST = 0x3B;                 // the Duels, one a board, in the boards' order
        constexpr int32_t EXPLANATION_STAT = 0x84;       // as the debug menu goes there
        constexpr int32_t DUEL_STAT = 0x192;             // as a board starts its Duel
        constexpr int CHARACTERS = 6;                    // Mario, Luigi, Peach, Yoshi, Wario, DK: as MP3's first six
        // A character's name as the minigames' own text writes it (beside "WON", "LOSES"): a pointer a
        // character, Mario to DK, to its name in 7 letters, centred in spaces (" MARIO "), in MP2's main data.
        constexpr gpr NAMES = addr(0x800CD028);
        constexpr int NAME_SIZE = 7;
        int32_t explanation(int id) { return id < 30 ? 0x5F : 0x60; }
        Kind kind(int type) {
            switch (type) {
            case TYPE_4P: return Kind::FourPlayer;
            case TYPE_1V3: return Kind::OneVsThree;
            case TYPE_2V2: return Kind::TwoVsTwo;
            case TYPE_BATTLE: return Kind::Battle;
            case TYPE_ITEM: return Kind::Item;
            case TYPE_DUEL: return Kind::Duel;
            default: return Kind::None;
            }
        }
    }

    // MP1's (lib/marioparty: include/common_structs.h, symbol_addrs.txt, src/objmain.c, ovl_6F_MinigameInstructions).
    namespace mp1 {
        constexpr int SLOT = 2;
        constexpr gpr OMOVL = addr(0x800F09F4);          // the overlay running
        constexpr gpr PLAYERS = addr(0x800F32B0);        // GwPlayer[4]
        constexpr int PLAYER_SIZE = 0x30;
        constexpr int GROUP = 0x00, CPU_DIFFICULTY = 0x01, CPU_DIFFICULTY_COPY = 0x02, PORT = 0x03, CHARACTER = 0x04;
        constexpr int FLAGS = 0x06;                      // u16, bit 0: the computer plays
        constexpr int COINS = 0x08, COINS_MG = 0x0A;     // s16: coins_mg, what the minigame gives (the winner's 10 in it)
        constexpr gpr MINIGAME_ID = addr(0x800ED5DE);    // s16, GwSystem's unk_1E: the explanation's minigame
        constexpr gpr SKIP_EXPLANATION = addr(0x800ED5E3); // s8, GwSystem's minigameExplanation: 1 skips it
        constexpr gpr CURRENT_PLAYER = addr(0x800ED5DC); // s16, GwSystem's curPlayerIndex
        constexpr int32_t INSTRUCTIONS = 0x6F;
        constexpr int32_t EXPLANATION_STAT = 0x94;       // as a board goes there
        constexpr int CHARACTERS = 6;                    // Mario, Luigi, Peach, Yoshi, Wario, DK: as MP3's first six
        // The kinds of its party minigames, by their teams (its tools/shader_plan.json opens each with the teams a board
        // gives it), its 1-player ones (a board's Mini-Game space's, one player playing for coins) MP3's Item ones. The
        // other courses of Slot Car Derby and Minigame 0x2A are none MP3 plays.
        Kind kind(int id) {
            switch (id) {
            case 0x03: case 0x04: case 0x07: case 0x0B: case 0x0D: case 0x0E: case 0x13: case 0x14: case 0x16: case 0x17:
            case 0x18: case 0x1A: case 0x1C: case 0x1E: case 0x21: case 0x22: case 0x25: case 0x26: case 0x28: case 0x2B:
            case 0x2C: case 0x2D: case 0x2E: case 0x37:
                return Kind::FourPlayer;
            case 0x10: case 0x11: case 0x12: case 0x15: case 0x1F: case 0x23: case 0x32: case 0x33: case 0x34:
                return Kind::OneVsThree;
            case 0x1D: case 0x27: case 0x2F: case 0x31:
                return Kind::TwoVsTwo;
            case 0x00: case 0x02: case 0x05: case 0x09: case 0x0A: case 0x0C: case 0x0F: case 0x19: case 0x1B: case 0x20:
            case 0x24: case 0x29: case 0x35: case 0x36:
                return Kind::Item;
            default:
                return Kind::None;
            }
        }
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

#if COMBINED_WITH_MP1
    RspUcodeFunc* mp1_get_rsp_microcode(const OSTask* task) {
        if (task->t.type == M_AUDTASK) {
            return mp1_aspMain_run;
        }
        fprintf(stderr, "[combined] MP1: unknown task %" PRIu32 "\n", task->t.type);
        return nullptr;
    }

    // Slot 2's game, as slot 1's.
    void register_mp1(uint8_t* rdram) {
        (void)rdram;
        mp1_register_overlays();
        mp1_register_patches();
        recomp::rsp::set_callbacks({ .get_rsp_microcode = mp1_get_rsp_microcode });

        const char* path = std::getenv("COMBINED_MP1_ROM");
        std::ifstream file(path != nullptr ? path : "marioparty.us.z64", std::ios::binary);
        std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (rom.size() < 0x1000 || rom[0] != 0x80 || rom[1] != 0x37) {
            fprintf(stderr, "[combined] MP1's ROM (big-endian .z64) not found: COMBINED_MP1_ROM\n");
            std::exit(1);
        }
        recomp::set_rom_contents(std::move(rom));
    }

#endif

    // What crosses between the games, in none's layout.
    struct Player {
        int group = 0;     // the team (1 vs 3: the one 0, the three 1; 2 vs 2: 0 and 1)
        int character = 0; // 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 DK (both games), 6 Waluigi, 7 Daisy (MP3's)
        int port = 0;
        bool computer = false;
        int difficulty = 0;
        int coins = 0;     // before the minigame
        int stars = 0;     // before it (Chance Time)
        int coins_after = 0, stars_after = 0; // Chance Time
        int won = 0;       // won in the minigame (4P, 1 vs 3, 2 vs 2)
        int bonus = 0;     // 10 for a win (4P, 1 vs 3, 2 vs 2)
        int place = 0;     // 0 first (Battle)
    };
    struct Minigame {
        Kind kind = Kind::None;
        int game = 2;      // the game that plays it: 2 MP2, 1 MP1
        int id = 0;        // that game's
        Player players[4];
        int pot = 0;       // Battle: the coins split
        int player = 0;    // Item: whose minigame; Duel: the challenger; Chance Time: whose
        int opponent = 0;  // Duel
        int stake = 0;     // Duel: each one's coins
        int item = -1;     // Item: what the player won, MP3's ID, -1 none
        int winner = -1;   // Duel: -1 a draw
    };
    Minigame minigame;
    // The minigame the roulette landed on, until MP3 leaves for it: its game (0 MP3, 2 MP2, 1 MP1, as Minigame's) and
    // that game's ID.
    int landed_game = 0;
    int landed = 0;

    // A guest game's: not booted, booting, parked between minigames, or playing one.
    enum class Guest { Off, Booting, Parked, Playing };
    Guest mp2_state = Guest::Off;
    Guest mp1_state = Guest::Off;
    // The MP3 character (Waluigi, Daisy) each MP2 character's slot is played by in the minigame, -1 none.
    int stand_in[mp2::CHARACTERS]{ -1, -1, -1, -1, -1, -1 };
    const char* const mp3_names[] = { "MARIO", "LUIGI", "PEACH", "YOSHI", "WARIO", "DK", "WALUIGI", "DAISY" };
    // MP2's own names (mp2::NAMES) where a stand-in's are written while it plays, to be put back when it ends.
    std::string mp2_names[mp2::CHARACTERS];
    long frames[ultramodern::slots::max_slots]{};
    std::chrono::steady_clock::time_point mark;
    long mark_frame = 0;

    double ms_since(std::chrono::steady_clock::time_point then) {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - then).count();
    }

    void switch_slot(uint8_t* rdram, int to, const char* why) {
        fprintf(stderr, "[combined] %.3f s: %s: switch %d -> %d at MP3 frame %ld, MP2 frame %ld, MP1 frame %ld, %s\n",
            seconds(), why, ultramodern::slots::active(), to, frames[0], frames[1], frames[mp1::SLOT], memory().c_str());
        recomp::slots::switch_to(rdram, to);
        fprintf(stderr, "[combined] %.3f s: back in %d, the switch back %" PRIu64 " us, %s\n", seconds(),
            ultramodern::slots::active(), recomp::slots::last_switch_us(), memory().c_str());
    }

    // MP2's own reading of the audio queue (its main.cpp's get_frames_remaining, and MP1's the same), from MP3's, while MP2 runs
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
        mp2_state = Guest::Booting;
        mark = std::chrono::steady_clock::now();
        switch_slot(rdram, 1, "MP2's boot");
    }

    // The minigame's names (mp2::NAMES): a slot a stand-in plays says its player's MP3 name (theirs), or MP2's own
    // again (!theirs). In MP2's RDRAM, so while MP2 is the slot running.
    void minigame_names(uint8_t* rdram, bool theirs) {
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            const gpr name = (int32_t)MEM_W(c * 4, mp2::NAMES);
            if ((uint32_t)name < 0x80000000u || (uint32_t)name >= 0x80800000u - mp2::NAME_SIZE) {
                fprintf(stderr, "[combined] MP2's name %d is at 0x%08X, not in its RDRAM: left as it is\n", c,
                    (uint32_t)name);
                continue;
            }
            if (!theirs) {
                for (size_t i = 0; i < mp2_names[c].size(); i++) {
                    MEM_B(i, name) = mp2_names[c][i];
                }
                mp2_names[c].clear();
                continue;
            }
            if (stand_in[c] < 0) {
                continue;
            }
            // MP2's own, kept, and the MP3 name centred in its 7 letters as MP2 centres its own.
            mp2_names[c].clear();
            for (int i = 0; i < mp2::NAME_SIZE; i++) {
                mp2_names[c] += (char)MEM_B(i, name);
            }
            const std::string text = mp3_names[stand_in[c]];
            const size_t left = (mp2::NAME_SIZE - text.size()) / 2;
            std::string centred = std::string(left, ' ') + text;
            centred.resize(mp2::NAME_SIZE, ' ');
            for (int i = 0; i < mp2::NAME_SIZE; i++) {
                MEM_B(i, name) = centred[i];
            }
            fprintf(stderr, "[combined] MP2's \"%s\" says \"%s\" in this minigame\n", mp2_names[c].c_str(),
                centred.c_str());
        }
    }

#if COMBINED_WITH_MP1
    void boot_mp1(uint8_t* rdram) {
        static recomp::GameEntry entry{
            .rom_hash = 0x19f905a0cbc9fe8fULL,
            .internal_name = "MarioParty",
            .display_name = "Mario Party",
            .game_id = mp1_game_id,
            .mod_game_id = "marioparty",
            .save_type = recomp::SaveType::Eep4k,
            .is_enabled = false,
            .entrypoint_address = mp1_get_entrypoint_address(),
            .entrypoint = mp1_recomp_entrypoint,
        };
        recomp::register_game(entry);
        recomp::slots::set_slot_game(mp1::SLOT, mp1_game_id, register_mp1);
        ultramodern::slots::set_frames_remaining(mp1::SLOT, mp2_frames_remaining);
        mp1_state = Guest::Booting;
        mark = std::chrono::steady_clock::now();
        switch_slot(rdram, mp1::SLOT, "MP1's boot");
    }
#endif

    // MP2 boots at MP3's first frame, MP1 at the next (each parked before MP3's frame goes on).
    void frame_hook(uint8_t* rdram) {
        const int slot = ultramodern::slots::active();
        frames[slot]++;
        static const bool mp2_enabled = env_or("COMBINED_MP2", 1) != 0;
        static const bool mp1_enabled = COMBINED_WITH_MP1 && env_or("COMBINED_MP1", 1) != 0;
        if (slot != 0) {
            return;
        }
        if (mp2_state == Guest::Off && mp2_enabled) {
            boot_mp2(rdram);
        }
#if COMBINED_WITH_MP1
        else if (mp2_state != Guest::Booting && mp1_state == Guest::Off && mp1_enabled) {
            boot_mp1(rdram);
        }
#else
        (void)mp1_enabled;
#endif
    }

    const bool hooked = [] {
        ultramodern::slots::set_frame_hook(frame_hook);
        return true;
    }();

    long pools() {
        static const long mode = env_or("COMBINED_MP2", 1);
        return mode;
    }
    long mp1_pools() {
        static const long mode = env_or("COMBINED_MP1", 1);
        return mode;
    }

    // Each player's character in a guest game, which has MP3's first six (both MP2 and MP1): MP3's own two (Waluigi,
    // Daisy) one of the six no other player has.
    void guest_characters(int out[4]) {
        constexpr int six = mp2::CHARACTERS;
        bool taken[six]{};
        for (const Player& p : minigame.players) {
            if (p.character < six) {
                taken[p.character] = true;
            }
        }
        for (int i = 0; i < 4; i++) {
            out[i] = minigame.players[i].character;
            for (int c = 0; out[i] >= six && c < six; c++) {
                if (!taken[c]) {
                    taken[c] = true;
                    out[i] = c;
                }
            }
        }
    }

    void set_flag(uint8_t* rdram, gpr flags, int flag, bool on) {
        const uint8_t bit = 1 << (flag % 8);
        uint8_t& byte = (uint8_t&)MEM_B(flag / 8, flags);
        byte = on ? (byte | bit) : (byte & ~bit);
    }
}

// MP1's engine (a newer pin than MP3's) sets RT64's texture filter from its Graphics tab, which MP3's RecompFrontend has
// no call for yet. MP3's renderer and settings draw every game here, so MP1's call does nothing; weak, so the
// frontend's own takes its place once MP3's pin has it.
#if COMBINED_WITH_MP1
namespace recompui::renderer {
    enum class TextureFilter;
    __attribute__((weak)) void set_texture_filter(TextureFilter) {}
}
#endif

// The roulette's natives (mp3-patches/roulette.c). combined_roulette_mp2(kind): its pool of the kind's MP2 part, 0
// none, 1 MP2's with MP3's, 2 MP2's alone (COMBINED_MP2), none while MP2 is not there to play them, and none for a
// duel of Duel mode, which stays MP3's (mp3_kind).
extern "C" void combined_roulette_mp2(uint8_t* rdram, recomp_context* ctx) {
    constexpr int ROULETTE_DUEL = 5; // enums.h's MINIGAME_1V1
    const bool duel_mode = (int32_t)ctx->r4 == ROULETTE_DUEL && (MEM_B(0, mp3::PLAY_MODE) & 2) != 0;
    ctx->r2 = mp2_state == Guest::Off || duel_mode ? 0 : pools();
}

// combined_roulette_mp1(kind): its pool of the kind's MP1 part, as combined_roulette_mp2's (COMBINED_MP1), for a
// 4-player, 1 vs 3, 2 vs 2 or Item one (MP1 has no Battles or Duels) while MP1 is there to play them.
extern "C" void combined_roulette_mp1(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int kind = (int32_t)ctx->r4; // enums.h's MINIGAME_4P, MINIGAME_1V3, MINIGAME_2V2, MINIGAME_ITEM
    ctx->r2 = mp1_state == Guest::Off || kind < 0 || kind > 3 ? 0 : mp1_pools();
}

// combined_roulette_landed(game, id): the minigame it landed on, its game (2 MP2, 1 MP1) and ID, or 0 for MP3's.
extern "C" void combined_roulette_landed(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    landed_game = (int32_t)ctx->r4;
    landed = landed_game != 0 ? (int32_t)ctx->r5 : 0;
    if (landed != 0) {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on MP%d's minigame 0x%02X\n", seconds(), landed_game,
            landed);
    } else {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on one of MP3's\n", seconds());
    }
}

// The Bowser Bomb's native (mp3-patches/bowser_bomb.c). combined_baby_bowser_test(): COMBINED_BABY_BOWSER's space, -1
// for none, -2 - p for the space before player p's.
extern "C" void combined_baby_bowser_test(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    static const int32_t space = [] {
        const char* value = std::getenv("COMBINED_BABY_BOWSER");
        if (value == nullptr || *value == 0) {
            return -1;
        }
        if (std::strncmp(value, "player", 6) == 0) {
            const int p = std::atoi(value + 6);
            return p >= 1 && p <= 4 ? -2 - (p - 1) : -1;
        }
        const int at = std::atoi(value);
        return at >= 0 ? at : -1;
    }();
    ctx->r2 = (gpr)(int64_t)space;
}

// MP2's omOvlGotoEx, at its start (its survey hook, renamed by tools/build.sh): where MP2 waits between minigames.
extern "C" void mp2_goto_hook(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    mp2_survey_goto(rdram, overlay, event, stat);
    const int32_t to = (int32_t)*overlay;
    const int32_t from = (int32_t)MEM_W(0, mp2::OMOVL);
    static int32_t playing = -1; // the minigame's overlay
    if (mp2_state == Guest::Booting) {
        fprintf(stderr, "[combined] %.3f s: MP2 booted in %.1f ms, %ld frames, its first trip to 0x%02X: parked there\n",
            seconds(), ms_since(mark), frames[1], to);
    }
    else if (mp2_state == Guest::Playing && from == playing) {
        // Its outcome, as MP2's own board would read it: a Battle's places and an Item minigame's item are in
        // coins_mg_bonus, the Battle's results (0x6F) not yet run; a Duel's winner is the duel's own.
        for (int i = 0; i < 4; i++) {
            const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
            Player& p = minigame.players[i];
            p.won = (int16_t)MEM_H(mp2::COINS_MG, player);
            p.bonus = (int16_t)MEM_H(mp2::COINS_MG_BONUS, player);
            p.place = p.bonus;
        }
        if (minigame.kind == Kind::Item) {
            const int item = minigame.players[minigame.player].bonus;
            minigame.item = item >= 0 && item < (int)Item::Count ? mp3::ITEMS[item] : -1;
        }
        if (minigame.kind == Kind::ChanceTime) {
            for (int i = 0; i < 4; i++) {
                const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
                minigame.players[i].coins_after = (int16_t)MEM_H(mp2::COINS, player);
                minigame.players[i].stars_after = (int16_t)MEM_H(mp2::STARS, player);
            }
            set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOWSER_CHANCE_TIME, false);
        }
        if (minigame.kind == Kind::Duel) {
            const int winner = (int32_t)MEM_W(0, mp2::DUEL_WINNER);
            minigame.winner = winner == minigame.player || winner == minigame.opponent ? winner : -1;
        }
        fprintf(stderr, "[combined] %.3f s: MP2's %s minigame %d (overlay 0x%02X) over after %.1f s, %ld frames, on to"
            " 0x%02X: coins %d+%d %d+%d %d+%d %d+%d, item %d, winner %d (loser %d)\n", seconds(),
            kind_names[(int)minigame.kind], minigame.id, from, ms_since(mark) / 1000, frames[1] - mark_frame, to,
            minigame.players[0].won, minigame.players[0].bonus, minigame.players[1].won, minigame.players[1].bonus,
            minigame.players[2].won, minigame.players[2].bonus, minigame.players[3].won, minigame.players[3].bonus,
            minigame.item, (int32_t)MEM_W(0, mp2::DUEL_WINNER), (int32_t)MEM_W(0, mp2::DUEL_LOSER));
        minigame_names(rdram, false);
    }
    else {
        return;
    }

    mp2_state = Guest::Parked;
    switch_slot(rdram, 0, "MP2 parked");

    // MP3 asked for a minigame: this trip goes to it instead, with MP3's players, as MP2's board would.
    mp2_state = Guest::Playing;
    const double resumed_ms = ms_since(mark); // since MP3 asked
    mark = std::chrono::steady_clock::now();
    mark_frame = frames[1];
    // The roulette's pools hold MP2's minigames of each kind alone: one of another kind is a wrong list there.
    const gpr row = mp2::MINIGAME_TABLE + (minigame.id - 1) * mp2::MINIGAME_SIZE;
    if (minigame.kind == Kind::ChanceTime) {
        playing = mp2::CHANCE_TIME;
    }
    else if (minigame.id < 1 || minigame.id > 0x48 || mp2::kind(MEM_B(4, row)) != minigame.kind) {
        fprintf(stderr, "[combined] MP2's minigame 0x%02X is not a %s one: mp3-patches/roulette.c's pools are wrong\n",
            minigame.id, kind_names[(int)minigame.kind]);
        std::abort();
    }
    else {
        playing = (int32_t)MEM_W(0, row);
    }

    int characters[4];
    guest_characters(characters);
    std::fill(std::begin(stand_in), std::end(stand_in), -1);
    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        const int character = characters[i];
        if (character != p.character && character < mp2::CHARACTERS) {
            stand_in[character] = p.character;
        }
        const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
        MEM_B(mp2::GROUP, player) = p.group;
        MEM_B(mp2::CPU_DIFFICULTY, player) = p.difficulty;
        MEM_B(mp2::PORT, player) = p.port;
        MEM_B(mp2::CHARACTER, player) = character;
        MEM_H(mp2::FLAGS, player) = (MEM_H(mp2::FLAGS, player) & ~1) | (p.computer ? 1 : 0);
        MEM_H(mp2::COINS, player) = (int16_t)p.coins;
        MEM_H(mp2::STARS, player) = (int16_t)p.stars;
        MEM_H(mp2::COINS_MG, player) = 0;
        MEM_H(mp2::COINS_MG_BONUS, player) = 0;
        MEM_B(mp2::ITEM, player) = (uint8_t)-1;
    }
    minigame_names(rdram, true);
    MEM_H(0, mp2::MINIGAME_INDEX) = (int16_t)minigame.id;
    MEM_B(0, mp2::SKIP_EXPLANATION) = 0;
    set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_NO_RESULTS, false);
    set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_NO_RESULTS_2, false);
    *event = 0;
    switch (minigame.kind) {
    case Kind::Battle:
        MEM_H(0, mp2::BATTLE_POT) = (int16_t)minigame.pot;
        break;
    case Kind::Item:
        // Its explanation makes the teams: the player alone.
        MEM_H(0, mp2::CURRENT_PLAYER) = (int16_t)minigame.player;
        break;
    case Kind::Duel:
        // Not by its explanation, which plays player 1 against all three: by the duel, as MP2's board starts it,
        // the challenger's pick of the one opponent.
        MEM_H(0, mp2::CURRENT_PLAYER) = (int16_t)minigame.player;
        MEM_H(0, mp2::CURRENT_BOARD) = (int16_t)(minigame.id - mp2::DUEL_FIRST);
        MEM_H(0, mp2::DUEL_CHALLENGER) = (int16_t)(1 << minigame.player);
        MEM_H(0, mp2::DUEL_OPPONENTS) = (int16_t)(1 << minigame.opponent);
        // MP3's board takes and pays the stake: the duel without a wager of its own.
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_DUEL_WAGER, false);
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_DEBUG, false);
        // Not every duel sets these before it is decided: one that ends without (a reset's way out) is a draw.
        MEM_W(0, mp2::DUEL_WINNER) = -1;
        MEM_W(0, mp2::DUEL_LOSER) = -1;
        *overlay = playing;
        *stat = mp2::DUEL_STAT;
        break;
    case Kind::ChanceTime:
        // No explanation: straight to the scene, Bowser hosting.
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOWSER_CHANCE_TIME, true);
        *overlay = playing;
        *stat = mp2::CHANCE_TIME_STAT;
        break;
    default:
        break;
    }
    if (minigame.kind != Kind::Duel && minigame.kind != Kind::ChanceTime) {
        *overlay = mp2::explanation(minigame.id);
        *stat = mp2::EXPLANATION_STAT;
    }
    fprintf(stderr, "[combined] %.3f s: MP2 resumed %.1f ms after MP3 asked, for its %s minigame 0x%02X (overlay 0x%02X), to"
        " 0x%02X\n", seconds(), resumed_ms, kind_names[(int)minigame.kind], minigame.id, playing, (int)*overlay);
}

#if COMBINED_WITH_MP1
// MP1's omOvlGotoEx, at its start (its survey hook, renamed by tools/build.sh): where MP1 waits between minigames, as
// MP2 does at its own (mp2_goto_hook).
extern "C" void mp1_goto_hook(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    mp1_survey_goto(rdram, overlay, event, stat);
    const int32_t to = (int32_t)*overlay;
    const int32_t from = (int32_t)MEM_W(0, mp1::OMOVL);
    if (mp1_state == Guest::Booting) {
        fprintf(stderr, "[combined] %.3f s: MP1 booted in %.1f ms, %ld frames, its first trip to 0x%02X: parked there\n",
            seconds(), ms_since(mark), frames[mp1::SLOT], to);
    }
    else if (mp1_state == Guest::Playing && from != mp1::INSTRUCTIONS && to != mp1::INSTRUCTIONS) {
        // The minigame leaving (its omOvlReturnEx), not the explanation leaving for it: each one's coins_mg, as MP1's
        // results would add it, and what the minigame took or gave straight from their coins, none's below none.
        for (int i = 0; i < 4; i++) {
            const gpr player = mp1::PLAYERS + i * mp1::PLAYER_SIZE;
            Player& p = minigame.players[i];
            const int won = (int16_t)MEM_H(mp1::COINS_MG, player) + (int16_t)MEM_H(mp1::COINS, player) - p.coins;
            p.won = won < -p.coins ? -p.coins : won;
            p.bonus = 0;
        }
        fprintf(stderr, "[combined] %.3f s: MP1's %s minigame 0x%02X (overlay 0x%02X) over after %.1f s, %ld frames, on to"
            " 0x%02X: coins %d %d %d %d\n", seconds(), kind_names[(int)minigame.kind], minigame.id, from,
            ms_since(mark) / 1000, frames[mp1::SLOT] - mark_frame, to, minigame.players[0].won, minigame.players[1].won,
            minigame.players[2].won, minigame.players[3].won);
    }
    else {
        return;
    }

    mp1_state = Guest::Parked;
    switch_slot(rdram, 0, "MP1 parked");

    // MP3 asked for a minigame: this trip goes to its explanation instead, with MP3's players and the teams of its kind.
    mp1_state = Guest::Playing;
    const double resumed_ms = ms_since(mark);
    mark = std::chrono::steady_clock::now();
    mark_frame = frames[mp1::SLOT];
    int characters[4];
    guest_characters(characters);
    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        const gpr player = mp1::PLAYERS + i * mp1::PLAYER_SIZE;
        MEM_B(mp1::GROUP, player) = p.group;
        MEM_B(mp1::CPU_DIFFICULTY, player) = p.difficulty;
        MEM_B(mp1::CPU_DIFFICULTY_COPY, player) = p.difficulty;
        MEM_B(mp1::PORT, player) = p.port;
        MEM_B(mp1::CHARACTER, player) = characters[i];
        MEM_H(mp1::FLAGS, player) = (MEM_H(mp1::FLAGS, player) & ~1) | (p.computer ? 1 : 0);
        MEM_H(mp1::COINS, player) = (int16_t)p.coins;
        MEM_H(mp1::COINS_MG, player) = 0;
    }
    MEM_H(0, mp1::MINIGAME_ID) = (int16_t)minigame.id;
    MEM_B(0, mp1::SKIP_EXPLANATION) = 0;
    if (minigame.kind == Kind::Item) {
        // A 1-player one: the player alone in group 0 (its explanation's), and MP1's current player, as on its board.
        MEM_H(0, mp1::CURRENT_PLAYER) = (int16_t)minigame.player;
    }
    *overlay = mp1::INSTRUCTIONS;
    *event = 0;
    *stat = mp1::EXPLANATION_STAT;
    fprintf(stderr, "[combined] %.3f s: MP1 resumed %.1f ms after MP3 asked, for its %s minigame 0x%02X, to 0x%02X\n",
        seconds(), resumed_ms, kind_names[(int)minigame.kind], minigame.id, (int)*overlay);
}
#endif

namespace {
    // MP3's players, into what crosses.
    void mp3_players(uint8_t* rdram) {
        for (int i = 0; i < 4; i++) {
            const gpr player = mp3::PLAYERS + i * mp3::PLAYER_SIZE;
            minigame.players[i] = Player{
                .group = MEM_B(mp3::GROUP, player),
                .character = MEM_B(mp3::CHR, player),
                .port = MEM_B(mp3::PORT, player),
                .computer = (MEM_B(mp3::STAT, player) & 1) != 0,
                .difficulty = MEM_B(mp3::CPU_DIFFICULTY, player),
                .coins = (int16_t)MEM_H(mp3::COIN, player),
                .stars = (int8_t)MEM_B(mp3::STAR, player),
            };
        }
        if (const char* characters = std::getenv("COMBINED_CHARACTERS")) {
            for (int i = 0; i < 4 && characters[i] >= '0' && characters[i] < '0' + (int)std::size(mp3_names); i++) {
                minigame.players[i].character = characters[i] - '0';
            }
        }
    }

    // MP3's omOvlReturnEx(1) from the instructions: back to the overlay that called them, the board's boardcall.
    void mp3_return(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
        int16_t index = (int16_t)MEM_H(0, mp3::OMOVLHISIDX) - 1;
        if (index < 0) {
            index = 0;
        }
        MEM_H(0, mp3::OMOVLHISIDX) = index;
        const gpr entry = mp3::OMOVLHIS + index * mp3::OMOVLHIS_SIZE;
        *overlay = (int32_t)MEM_W(0, entry);
        *event = (int16_t)MEM_H(4, entry);
        *stat = (uint16_t)MEM_H(6, entry);
    }

    // The kind MP3's minigame is, when its teams are that kind's: a board's own event (a Game Guy's or Bowser's, one
    // player against the rest) makes its own teams, whatever the minigame's type, and MP3 pays by the type, so a
    // minigame whose teams are not its type's stays MP3's own. A Duel of Duel mode (its own 0x73) stays MP3's too.
    Kind mp3_kind(uint8_t* rdram, int type) {
        int groups[4];
        int team_sizes[4] = {};
        for (int i = 0; i < 4; i++) {
            groups[i] = MEM_B(mp3::GROUP, mp3::PLAYERS + i * mp3::PLAYER_SIZE) & 3;
            team_sizes[groups[i]]++;
        }
        int alone = 0, pairs = 0, threes = 0;
        for (int size : team_sizes) {
            alone += size == 1;
            pairs += size == 2;
            threes += size == 3;
        }
        const int current = (int8_t)MEM_B(0, mp3::CURRENT_PLAYER);
        const int opponent = (int16_t)MEM_H(0, mp3::DUEL_OPPONENT);
        switch (const Kind kind = mp3::kind(type)) {
        case Kind::FourPlayer:
            return alone == 4 ? kind : Kind::None;
        case Kind::OneVsThree:
            return threes == 1 ? kind : Kind::None;
        case Kind::TwoVsTwo:
            return pairs == 2 ? kind : Kind::None;
        case Kind::Battle:
            return kind;
        case Kind::Item:
            // The player alone (0), the others watching (1).
            if (current < 0 || current > 3) {
                return Kind::None;
            }
            for (int i = 0; i < 4; i++) {
                if (groups[i] != (i == current ? 0 : 1)) {
                    return Kind::None;
                }
            }
            return kind;
        case Kind::Duel:
            // The challenger (0) and the one picked (1), the others watching (2), in a party.
            if ((MEM_B(0, mp3::PLAY_MODE) & 2) != 0 || current < 0 || current > 3 || opponent < 0 || opponent > 3 ||
                opponent == current) {
                return Kind::None;
            }
            for (int i = 0; i < 4; i++) {
                if (groups[i] != (i == current ? 0 : i == opponent ? 1 : 2)) {
                    return Kind::None;
                }
            }
            return kind;
        default:
            return Kind::None;
        }
    }
}

// MP3's omOvlGotoEx, at its start (its survey hook, by the linker's --wrap): where a board's minigame goes to MP2 or MP1.
extern "C" void __wrap_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    __real_mp_survey_goto(rdram, overlay, event, stat);
    if ((int32_t)*overlay != mp3::INSTRUCTIONS || (int32_t)MEM_W(0, mp3::OMOVL) != mp3::BOARDCALL) {
        return;
    }
    const int index = (int8_t)MEM_B(0, mp3::MINIGAME_INDEX);
    const int type = index >= 1 ? MEM_B((index - 1) * mp3::MINIGAME_SIZE, mp3::MINIGAME_TABLE) : -1;
    const Kind kind = mp3_kind(rdram, type);
    // A guest's when the roulette landed on one of a guest's, MP3's first of the kind standing in for it as the
    // minigame_index.
    const int id = landed;
    const int game = landed_game;
    landed = 0;
    landed_game = 0;
    const bool to_mp1 = game == 1;
    const Guest state = to_mp1 ? mp1_state : mp2_state;
    if (kind == Kind::None || id == 0 || state != Guest::Parked) {
        fprintf(stderr, "[combined] %.3f s: MP3's minigame 0x%02X, of type %d%s: MP3's own, %s\n", seconds(), index, type,
            id != 0 ? ", a guest's landed on but its teams or the guest not there" : "", memory().c_str());
        return;
    }
#if COMBINED_WITH_MP1
    // The roulette's pools hold MP1's minigames of each kind alone: one of another kind is a wrong list there.
    if (to_mp1 && mp1::kind(id) != kind) {
        fprintf(stderr, "[combined] MP1's minigame 0x%02X is not a %s one: mp3-patches/roulette.c's pools are wrong\n",
            id, kind_names[(int)kind]);
        std::abort();
    }
#endif

    minigame = Minigame{
        .kind = kind,
        .game = to_mp1 ? 1 : 2,
        .id = id,
        .pot = (int16_t)MEM_H(0, mp3::BATTLE_POT),
        .player = (int8_t)MEM_B(0, mp3::CURRENT_PLAYER),
        .opponent = (int16_t)MEM_H(0, mp3::DUEL_OPPONENT),
        .stake = (int16_t)MEM_H(0, mp3::DUEL_STAKE),
    };
    mp3_players(rdram);
    fprintf(stderr, "[combined] %.3f s: MP3's %s minigame 0x%02X (type %d) -> MP%d's 0x%02X; teams %d%d%d%d, characters"
        " %d %d %d %d, computers %d%d%d%d, player %d, opponent %d, pot %d, stake %d\n", seconds(), kind_names[(int)kind],
        index, type, minigame.game, minigame.id, minigame.players[0].group, minigame.players[1].group, minigame.players[2].group,
        minigame.players[3].group, minigame.players[0].character, minigame.players[1].character,
        minigame.players[2].character, minigame.players[3].character, minigame.players[0].computer,
        minigame.players[1].computer, minigame.players[2].computer, minigame.players[3].computer, minigame.player,
        minigame.opponent, minigame.pot, minigame.stake);

    mark = std::chrono::steady_clock::now();
    switch_slot(rdram, to_mp1 ? mp1::SLOT : 1, "MP3's minigame");
    if (kind == Kind::Item && to_mp1) {
        // MP1's 1-player minigame pays coins: any is a win, which gets one of Toad's items, drawn by MP3's own
        // random numbers; none gets nothing.
        const int won = minigame.players[minigame.player].won;
        minigame.item = won > 0 ? mp3::TOAD_ITEMS[mp3::mb_rand(rdram, (int)std::size(mp3::TOAD_ITEMS))] : -1;
        fprintf(stderr, "[combined] %.3f s: MP1's Item minigame 0x%02X: player %d won %d coins, MP3's item %d\n",
            seconds(), minigame.id, minigame.player + 1, won, minigame.item);
    }

    // Back with its outcome, as MP3's own minigame of the kind leaves it, and on to what follows that one.
    for (int i = 0; i < 4; i++) {
        const gpr player = mp3::PLAYERS + i * mp3::PLAYER_SIZE;
        const Player& p = minigame.players[i];
        switch (kind) {
        case Kind::Battle:
            // Its results split the pot by the places.
            MEM_H(mp3::GAME_COIN, player) = 0;
            MEM_H(mp3::BONUS_COIN, player) = (int16_t)(p.place >= 0 && p.place <= 3 ? p.place : 3);
            break;
        case Kind::Item:
            // The board gives the player the item in their bonusCoin, -1 none.
            if (i == minigame.player) {
                MEM_H(mp3::GAME_COIN, player) = 0;
                MEM_H(mp3::BONUS_COIN, player) = (int16_t)minigame.item;
            }
            break;
        case Kind::Duel:
            // The board pays the stakes to the one whose bonusCoin is 10; neither's, a draw, gives them back.
            MEM_H(mp3::GAME_COIN, player) = 0;
            MEM_H(mp3::BONUS_COIN, player) = i == minigame.winner ? mp3::DUEL_WIN : 0;
            break;
        default:
            // Its results add them to their coins.
            MEM_H(mp3::GAME_COIN, player) = (int16_t)p.won;
            MEM_H(mp3::BONUS_COIN, player) = (int16_t)p.bonus;
            break;
        }
        fprintf(stderr, "[combined] MP3's player %d: %d coins, gameCoin %d, bonusCoin %d\n", i + 1,
            (int16_t)MEM_H(mp3::COIN, player), (int16_t)MEM_H(mp3::GAME_COIN, player),
            (int16_t)MEM_H(mp3::BONUS_COIN, player));
    }
    switch (kind) {
    case Kind::Battle:
        *overlay = mp3::BATTLE_RESULTS;
        *event = 0;
        *stat = mp3::RESULTS_STAT;
        break;
    case Kind::Item:
    case Kind::Duel:
        mp3_return(rdram, overlay, event, stat);
        break;
    default:
        *overlay = mp3::RESULTS;
        *event = 0;
        *stat = mp3::RESULTS_STAT;
        break;
    }
    fprintf(stderr, "[combined] %.3f s: MP3 on to 0x%02X (event %d, stat 0x%X)\n", seconds(), (int)*overlay, (int)*event,
        (int)*stat);
}

// The Bowser Bomb's native (mp3-patches/bowser_bomb.c), on a board with no Baby Bowser for Bowser to appear from.
// combined_chance_time(player, changes): Bowser's Chance Time in MP2, the Bomb's holder as the one on its space, with
// MP3's screen faded out. It leaves what it moved in changes, s16[8]: each player's coins, then each one's Stars, for
// MP3's board to give or take by its own rules. 0 if MP2 is not there to play it, and nothing changed.
extern "C" void combined_chance_time(uint8_t* rdram, recomp_context* ctx) {
    const int holder = (int32_t)ctx->r4;
    const gpr changes = (gpr)(int32_t)ctx->r5;
    if (mp2_state != Guest::Parked || holder < 0 || holder > 3) {
        fprintf(stderr, "[combined] %.3f s: Bowser's Chance Time for player %d: MP2 not there\n", seconds(), holder + 1);
        ctx->r2 = 0;
        return;
    }
    minigame = Minigame{ .kind = Kind::ChanceTime, .player = holder };
    mp3_players(rdram);
    for (int i = 0; i < 4; i++) {
        minigame.players[i].group = i == holder ? 0 : 1;
    }
    fprintf(stderr, "[combined] %.3f s: Bowser's Chance Time for player %d; coins %d %d %d %d, Stars %d %d %d %d\n",
        seconds(), holder + 1, minigame.players[0].coins, minigame.players[1].coins, minigame.players[2].coins,
        minigame.players[3].coins, minigame.players[0].stars, minigame.players[1].stars, minigame.players[2].stars,
        minigame.players[3].stars);

    mark = std::chrono::steady_clock::now();
    switch_slot(rdram, 1, "Bowser's Chance Time");

    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        MEM_H(i * 2, changes) = (int16_t)(p.coins_after - p.coins);
        MEM_H(8 + i * 2, changes) = (int16_t)(p.stars_after - p.stars);
    }
    fprintf(stderr, "[combined] %.3f s: Bowser's Chance Time over: coins %+d %+d %+d %+d, Stars %+d %+d %+d %+d\n",
        seconds(), (int16_t)MEM_H(0, changes), (int16_t)MEM_H(2, changes), (int16_t)MEM_H(4, changes),
        (int16_t)MEM_H(6, changes), (int16_t)MEM_H(8, changes), (int16_t)MEM_H(10, changes),
        (int16_t)MEM_H(12, changes), (int16_t)MEM_H(14, changes));
    ctx->r2 = 1;
}
