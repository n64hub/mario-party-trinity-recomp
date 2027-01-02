// MP2's and MP1's minigames played from an MP3 party. MP3 is the program (its own main.cpp, launcher and settings), and
// MP2's game, linked in as build/mp2_all.o (tools/build.sh), is a second game in slot 1 of the runtime's slots
// (runtime-patches/slots.patch), MP1's (build/mp1_all.o) a third in slot 2. All the games stay alive: a game's threads are host threads, so a copy of its RDRAM could
// not be resumed, and switching between them is a swap of their state.
//
// MP2 boots once, at MP3's first pad flush (combined_boot_guests), and runs only its core init: its first trip to an overlay (its boot leaving for
// the logos, 0x57) reaches the hook at its omOvlGotoEx (mp2_goto_hook), which parks it there and switches back to MP3.
// Nothing of it has been shown or heard by then. MP1 boots the same way right after it, and parks at its first trip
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
// Its 1-player ones are MP3's Item minigames: the player alone in group 0 and MP1's current player. They pay MP1's coins
// and no item: bonusCoin -1, and MP3's board, back, pays the coins where it would give its own Item minigame's item,
// as a space's are paid (combined_item_coins, mp3-patches/items.c), counted for the Minigame Star here, as MP3's
// results count a minigame's coins. A loss MP1 takes (some cost 5 coins) is taken off both the same way.
// MP2's Chance Time scene (0x34) goes the same way (combined_chance_time): an MP2 board's ! space's, and Bowser's, with
// Bowser hosting. MP3's players, coins and Stars in, the coins and Stars it moved out. So does MP2's Bowser space (0x53,
// combined_bowser_space), an MP2 board's: his roulette's outcome comes back with them, and where it lands on his Chance
// Time, MP2 goes on to it (0x34) in the same trip.
//
// MP3's Mini-Game Room (mp3-patches/minigame_room.c) shelves MP2's and MP1's minigames too, each open once it has come
// up in a party (played_minigames, a file beside the launcher's ROMs). One picked there plays the same way: the room
// leaves for MP3's first minigame of the kind, a stand-in, and at mgenter's goto to it or its instructions the hook
// plays the guest's instead (room_play), with the room's teams, then goes to its "Want to play again?". Their books' pictures are
// taken as a guest's minigame plays, a party's too (src/room_books.cpp).
//
// Each game's values cross only here, in its own layout, by the plain struct between them.
//
// A Daisy or Waluigi player plays an MP2 minigame in the place of an MP2 character (a stand-in), and is heard with their
// own MP3 voice there: MP2's sound bank is grown at its ROM's load with MP3's voice samples for them, and while the
// minigame plays the stand-in's voice entries point at them (guest_voices).
// Their models and face pictures are MP3's there too, with Peach's or Luigi's motions: a dir of their own appended to
// MP2's ROM, the stand-in's dir while the minigame plays (guest_dirs, docs/characters.md).
// MP1's minigames do the same, with dirs of their own in MP1's ROM (mp1_guest_dirs) and their names in MP1's name
// tables (mp1_names), and MP3's voice lines among MP1's sounds (mp1_voices).
//
//   COMBINED_MP2            the roulette's pools: 0 MP3's minigames alone, 1 MP3's and MP2's (1), 2 MP2's alone (for
//                           a test, an MP2 one every time)
//   COMBINED_MP2_MINIGAME   for a test, MP2's minigames played in turn, each for an MP2 one of its kind (4-player, 1 vs
//                           3, 2 vs 2, Battle) the roulette lands on: their IDs, comma- or colon-separated (0x35:0x48:
//                           Slot Car Derby, Deep Sea Salvage; 0x1B: Bobsled Run)
//   COMBINED_MP2_ROM        MP2's ROM, over the one the launcher stored (src/roms.h)
//   COMBINED_BABY_BOWSER    for a test, Baby Bowser on the board played, for the Bowser Bomb: his space's index, or
//                           playerN for the space before player N's (1 to 4)
//   COMBINED_BOMB_WALK      for a test, the Bowser Bomb's Bowser at every round's end with no Bomb held, walking that
//                           many steps (each traced with COMBINED_BOARD_TRACE)
//   COMBINED_MP2_ITEM       for a test, MP2's item (0 to 9; 3 the Bowser Bomb) its Item minigames pay, whatever is won
//   COMBINED_CHARACTERS     the first players' characters as MP3's are handed to a guest's minigame, a digit each, MP3's
//                           numbers (67: Waluigi and Daisy), for a test of MP3's own two in one (MP3's party picks at
//                           random)
//   COMBINED_EXTRAS         for a test, the first players' looks of Party Extras' characters in a guest's game, a digit
//                           each (mp3_extra::Extra: 0 blue Toad, 1 Battle T, 2 to 4 Baby Bowser purple, red and blue,
//                           5 Belltop, 6 yellow Toad; - none), with COMBINED_CHARACTERS saying whom each plays as
//                           (0 Mario, 1 Luigi, 6 Waluigi or 4 Wario, as in a party)
//   COMBINED_GUEST_DIRS     for a test, what of Daisy's and Waluigi's MP3 files an MP2 minigame plays them with
//                           (guest_dirs): 0 none, 1 the pictures, 2 the models, 3 both (3)
//   COMBINED_MP1            the roulette's pools, as COMBINED_MP2 for MP1's: 0 MP1 not booted, 1 its minigames with
//                           the others (1), 2 without MP3's (for a test, with COMBINED_MP2=0 an MP1 one every
//                           4-player, 1 vs 3, 2 vs 2 and Item roulette)
//   COMBINED_MP1_MINIGAME   for a test, MP1's minigames played in turn, each for an MP1 one of its kind the roulette
//                           lands on: their IDs, comma- or colon-separated (0x1E:0x07: Bumper Balls, Hot Bob-omb)
//   COMBINED_MP1_ROM       MP1's ROM, over the one the launcher stored
//   COMBINED_ROULETTE       for a test, each roulette's entries in turn: a game each (1 MP1, 2 MP2, 3 MP3), comma- or
//                           slash-separated, an entry drawn from that game's pool of the kind, or game:ID for that
//                           minigame (3/2:0x0F/1:0x11 in a 1 vs 3 one: one of MP3's, MP2's Bowl Over and MP1's)
//   COMBINED_ROOM_ALL       1: every guest minigame open in the Mini-Game Room, for a test
//   COMBINED_NO_BANK_SCENE  1: a party's coins told of in the Results' window, not seen going into the coin bank
//   COMBINED_GOTO_TRACE     1: each of MP3's overlay changes on stderr
//
// MP1 is in the program when COMBINED_WITH_MP1 is 1, which cmake/inject.cmake sets in both builds (Linux links
// mp1_all.o, Windows MP1's renamed objects).
//
// Each step prints its time, the process's memory and the games' frame counts to stderr, "[combined] ...".

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cctype>
#include <cinttypes>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <mutex>
#include <numbers>
#include <random>
#include <set>
#include <sstream>
#include <span>
#include <string>
#include <vector>

#include "recomp.h"
#include "drawn_icons.h"
#include "flat_icons.h"
#include "costumes.h"
#include "extra_guests.h"
#include "ultramodern/ultra64.h"
#include "ultramodern/ultramodern.hpp"
#include "librecomp/addresses.hpp"
#include "librecomp/game.hpp"
#include "librecomp/overlays.hpp"
#include "librecomp/rsp.hpp"
#include "roms.h"
#include "bank.h"
#include "board_records.h"
#include "minigame_toggles.h"
#include "party_options.h"
#include "room_books.h"
#include "rewind_state.h"
#include "select_extras.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/crash_report.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/engine_native.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/same_math.h"

extern "C" void mp2_register_overlays();
extern "C" void mp2_register_patches();
extern "C" void mp2_recomp_entrypoint(uint8_t* rdram, recomp_context* ctx);
extern "C" gpr mp2_get_entrypoint_address();
extern "C" RspExitReason mp2_aspMain_run(uint8_t* rdram, uint32_t ucode_addr);
extern "C" void mp2_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
// MP2's song stopped, one of its song players' (r4) stopped, and all its sound effects. tools/build.sh names them so.
extern "C" void mp2_func_80079464_7A064(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp2_func_80011128_11D28(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp2_func_80079868_7A468(uint8_t* rdram, recomp_context* ctx);
// Its engine's: every process's thread ended (src/process_threads.cpp there).
extern "C" void mp2_recomp_prc_reset(uint8_t* rdram, recomp_context* ctx);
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
// MP1's music stopped, and all its sound effects. tools/build.sh names them so.
extern "C" void mp1_func_80060198(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp1_func_8006073C(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp1_recomp_prc_reset(uint8_t* rdram, recomp_context* ctx); // as MP2's
// MP3's own sound, which mp3_music runs on its parked RDRAM under MP1's board scenes: its audio manager's ageing of its
// DMA buffers (lib/marioparty3's __clearAudioDMA), n_audio's frame (n_alAudioFrame) and its audio microcode.
extern "C" void func_80008BAC_main(uint8_t* rdram, recomp_context* ctx);
extern "C" void func_8006BA3C_main(uint8_t* rdram, recomp_context* ctx);
// One of MP3's sound effects started, which returns its voice, and a message to its sound driver.
extern "C" void func_80007080_main(uint8_t* rdram, recomp_context* ctx);
extern "C" void func_80006CD4_main(uint8_t* rdram, recomp_context* ctx);
// And its sound effects' part of its audio manager's frame, which reads those messages and plays the effects on.
extern "C" void func_80006E30_main(uint8_t* rdram, recomp_context* ctx);
extern RspUcodeFunc n_aspMain_run;
// MP3's song started (HuAudSeqPlay), and its music's part of its audio manager's frame, which end_music runs there too.
extern "C" void HuAudSeqPlay(uint8_t* rdram, recomp_context* ctx);
extern "C" void func_800023B4_main(uint8_t* rdram, recomp_context* ctx);
extern "C" void func_800035E8_main(uint8_t* rdram, recomp_context* ctx); // its music manager's stop of one of its songs
#endif
extern "C" void __real_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
// MP3's main.cpp's count of the frames queued to play, at the game's rate.
size_t queued_game_frames();
void queue_samples(int16_t* audio_data, size_t sample_count);

void combined_boards_map_roms();
const std::vector<uint8_t>& combined_boards_guest_rom(combined_roms::Game game); // src/boards.cpp's
uint32_t combined_boards_item_mask(uint8_t* rdram); // src/boards.cpp: the items (MP3's, a bit each) the board can't use
int combined_boards_mp1_board(uint8_t* rdram); // src/boards.cpp: the party's MP1 board, MP1's number, -1 none
const int16_t* combined_boards_mp1_battles(uint8_t* rdram); // src/boards.cpp: its four battle spaces, -1 none
int combined_boards_mp1_game_guy(uint8_t* rdram); // and its Game Guy space, -1 none
int combined_boards_mp2_board(uint8_t* rdram); // src/boards.cpp: the party's MP2 board, MP2's number, -1 none
// src/boards.cpp: MP3's copy of the song a guest's party end leaves on (its own number, by game, 1 or 2), -1 none.
int combined_boards_end_song(int game, int song);
void combined_launcher_start_went_well(); // src/launcher.cpp
void combined_online_starts_over(); // src/online.cpp: its count of a match's frames from 0
int combined_boards_costume(uint8_t* rdram, int chr); // src/boards.cpp: MP3's character's on the party's board, -1 none
bool combined_boards_costume_bought(uint8_t* rdram, int chr); // and whether it is one bought from the coin bank
int combined_boards_bought_costume(int chr); // and the bought one they wear, whatever the board or with none, -1 none
bool combined_minigame_costumes_on(); // src/settings.cpp: Costumes in Minigames in Game Options

namespace {
    const std::u8string mp2_game_id = u8"marioparty2.n64.us.1.0";
    const std::u8string mp1_game_id = u8"marioparty.n64.us.1.0";

    constexpr gpr addr(uint32_t a) { return (gpr)(int32_t)a; }

    // The kinds of minigame MP2 and MP1 play for MP3, in none's numbering. Chance Time is no minigame but a scene of
    // MP2's own (its overlay 0x34), Bowser's or its ! space's, played the same way; and Scene one of MP1's board scenes
    // (its id the overlay: Chance Time, the Bowser space, Boo, the Event Block's Koopa and Bowser) or MP2's opening
    // (mp2::OPENING) or Last 5 Turns (mp2::LAST5); and Ending a guest
    // board's party end, its own game's (the bonus Stars and its Superstar, combined_guest_ending); and Bank the coins
    // and Stars kept going into the coin bank, the end of either's results (combined_bank_scene); and Title MP1's title
    // and opening, which the program starts with (combined_mp1_title).
    enum class Kind { None, FourPlayer, OneVsThree, TwoVsTwo, Battle, Item, Duel, ChanceTime, BowserSpace, Scene, Ending,
        Bank, Title };
    constexpr const char* kind_names[] = { "none", "4-player", "1 vs 3", "2 vs 2", "Battle", "Item", "Duel",
        "Chance Time", "Bowser space", "scene", "ending", "bank", "title" };
    constexpr bool is_minigame(Kind kind) { return kind >= Kind::FourPlayer && kind <= Kind::Duel; }
    // One of a guest board's scenes, whose status panels are MP3's as the board's are.
    constexpr bool is_board_scene(Kind kind) {
        return kind == Kind::Scene || kind == Kind::ChanceTime || kind == Kind::BowserSpace;
    }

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
        constexpr int32_t OPENING = 0x7A;                // its title (event 0) and the movie before it (2)
        constexpr gpr RND_SEED = addr(0x80097650);       // rand8's state
        constexpr gpr PLAYERS = addr(0x800D1108);        // GwPlayer[4]
        constexpr int PLAYER_SIZE = 0x38;
        constexpr gpr ROULETTE_LIST = addr(0x80102C08);  // s8[5], the roulette's entries (mp3-patches/roulette.c's picks)
        constexpr int CPU_DIFFICULTY = 0x01, PORT = 0x02, CHR = 0x03, STAT = 0x04; // STAT bit 0: the computer plays
        constexpr int GAME_COIN = 0x06, BONUS_COIN = 0x08, COIN = 0x0A, STAR = 0x0E;
        constexpr int ITEM_NO = 0x18;                    // s8[3], the items held, -1 none
        constexpr int COLOR = 0x1C;                      // u8, the status panel's colour: the space landed on this turn
        constexpr int GAME_PRIZE = 0x28, COIN_PRIZE = 0x2A; // s16: the Minigame Star's coins, the Coin Star's most held
        constexpr int HAPPENING_PRIZE = 0x2C;            // s8: the Happening Star's count of ? spaces landed on
        constexpr gpr PLAY_MODE = addr(0x800CD058);      // GwSystem's, bit 1: Duel mode (its own duels, 0x73)
        constexpr gpr BOARD_INDEX = addr(0x800CD059);    // s8, GwSystem's current_board_index: 0 Chilly Waters to 5 Waluigi's Island
        constexpr gpr CURRENT_PLAYER = addr(0x800CD067); // s8, GwSystem's: whose turn it is
        constexpr gpr MINIGAME_INDEX = addr(0x800CD068); // GwSystem's, the minigame's overlay (1 to 0x46)
        constexpr gpr HIDE_EXPLANATIONS = addr(0x800CD06B); // s8, GwSystem's show_minigame_explanations: 1 hides them
        constexpr gpr MG_UNLOCK = addr(0x800CC0DE);      // GwCommon's, in its save: a bit a minigame (GWMgUnlockSet)
        constexpr int MINIGAMES = 0x46;                  // the bits this program sets of it, one for each overlay from 1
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
        // Whether `overlay` is a minigame, or the explanation or results around one.
        bool around_minigame(int32_t overlay) {
            return (overlay >= 0 && overlay < BOARDCALL) || (overlay >= INSTRUCTIONS && overlay <= BATTLE_RESULTS);
        }
        constexpr int32_t MGENTER = 0x68, MGMODE = 0x69; // the Mini-Game Room's minigame entrance, and the room
        constexpr int32_t PARTY_SETUP = 0x78; // msetup: the character select, and the star with the questions after it
        constexpr int32_t PARTY_END = 0x4F; // boardresult: the bonus Stars and the winner
        constexpr int32_t RESULTS_STAT = 0x12;           // what the instructions leave for a party minigame's results
        constexpr int16_t DUEL_WIN = 10;                 // the winner's bonusCoin (MBKettouResultExec)
        // The wipe's type (WipeExecAlways's, u8), set by WipeCreateIn and WipeCreateOut but for type 0xFF, which keeps
        // it: 0 stripes, 1 a circle, 2 stars, 3 to 0xA stripes with a picture in them (0xA Tumble), 0xB a plain fade.
        constexpr gpr WIPE_TYPE = addr(0x800A26D0);
        constexpr uint8_t WIPE_FADE = 0xB;
        // MP3's item for each of MP2's, by name. The Bowser Bomb is MP3's 20, after its own (mp3-patches/bowser_bomb.c).
        constexpr int8_t ITEMS[(int)Item::Count] = { 0, 1, 6, 20, 8, 5, 10, 11, 13, 14 };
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
        constexpr gpr PAUSE = addr(0x800FDD98);          // the pause's object, 0 before a scene has one (func_80078EA8)
        constexpr gpr OMOVLHISIDX = addr(0x800CD418);    // s16, omovlhis's top
        constexpr gpr OMOVLHIS = addr(0x800FDBE8);       // [12] { s32 overlay, s16 event, u16 stat }
        constexpr gpr RND_SEED = addr(0x800C99B4);       // rand8's state
        constexpr gpr PLAYERS = addr(0x800FD2C0);        // gPlayers[4]
        constexpr int PLAYER_SIZE = 0x34;
        constexpr int GROUP = 0x00, CPU_DIFFICULTY = 0x01, PORT = 0x03, CHARACTER = 0x04;
        constexpr int FLAGS = 0x06;                      // s16, bit 0: the computer plays
        constexpr int COINS = 0x08, COINS_MG = 0x0A, COINS_MG_BONUS = 0x0C, STARS = 0x0E, ITEM = 0x19;
        constexpr int SPACE_COLOR = 0x1B;                // u8, that of the space the player last landed on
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
        // The party's end (its board's end of the last turn pushes it, event 0, stat 0x192): the bonus Stars, given
        // where flag FLAG_BONUS is set (the party's Bonus), and the Superstar, its song 0x10 (after the bonus's 0xF)
        // playing on as it fades to black and leaves for its results (0x51, omOvlGotoEx). gPlayers' bonus counts:
        // coins_total (the Mini-Game Star's), coins_max (the Coin Star's) and happening_spaces_landed_on.
        constexpr int32_t ENDING = 0x52, ENDING_STAT = 0x192, RESULTS = 0x51;
        // Its results, which the program plays from the coin bank on (mp2-patches/bank.c): the bank's coins, which the
        // scene counts up as it takes the players' in, the players from first to fourth, each one's bonus Stars (added
        // to their Stars at its start), and the word that ends it.
        constexpr int32_t RESULTS_STAT = 0x82;           // as the party's end goes there
        constexpr gpr BANK = addr(0x800F8CD0);           // s32
        constexpr gpr RANKING = addr(0x800F8CE4);        // s16[4]
        constexpr gpr BONUS_STARS = addr(0x800F8CF8);    // s16[4]
        constexpr gpr RESULTS_OVER = addr(0x801011FC);   // u16
        constexpr int FLAG_BONUS = 0x4E;
        constexpr int COINS_TOTAL = 0x28, COINS_MAX = 0x2A, HAPPENINGS = 0x2C; // s16, s16, u8
        constexpr gpr TOTAL_TURNS = addr(0x800F93AE);    // s16, GwSystem's total_turns
        constexpr gpr CURRENT_TURN = addr(0x800F93B0);   // s16, GwSystem's current_turn
        constexpr gpr SONG = addr(0x800CD524);           // s16, the song playing (PlayMusic's)
        // Its sound set, s16 each, as MP1's (mp1::SOUND_SET): 1 the title's (for 0x58, 0x5A to 0x5D and 0x62), 0 the main
        // one (guest_voices). omOvlGotoEx sets SOUND_SET for the overlay it goes to, and the overlay change (omMain)
        // reloads MP2's sounds by it (func_80079DB4) when it, or the heap's size, differs from the one loaded
        // (func_80079D7C). The boot (func_8001C4B0) sets both to 1 itself after its first trip.
        constexpr gpr SOUND_SET = addr(0x800CD52C);
        constexpr int SUPERSTAR_SONG = 0x10;             // its party's end's, playing on under its results
        constexpr gpr SOUND_SIZE_LOADED = addr(0x800CD52A); // s16, beside the one the overlay asks for (0x800CD528)
        // GwCommon's minigame records, s16 each (its setter 0x80068088, its getter 0x800680D4, the defaults 0x8001CA48
        // sets): 1 Bobsled Run, 2 Handcar Havoc, 3 Sky Pilots, 4 Mecha-Marathon, 5-7 Slot Car Derby's courses, 8-12
        // Driver's Ed's (records::As), as its Records Bottle (messages 0x3A3 to 0x3AE) shows them.
        constexpr gpr RECORDS = addr(0x800F8C62);
        constexpr int RECORD_COUNT = 13;
        constexpr int FLAG_NO_RESULTS = 0xC, FLAG_NO_RESULTS_2 = 0x13; // either sends the minigame back, not to 0x70
        constexpr int FLAG_PRACTICE = 0x15; // its explanation's: set by R there (Practice), cleared as it starts the real one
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
        // The Bowser space's scene (overlay 0x53), as MP2's board goes there (event 0, stat 0x192): Bowser's welcome and
        // his roulette, for the current player. Its outcome, an s32 in its bss: 0 Coins for Bowser, 1 Bowser's Coin
        // Potluck, 2 Bowser's Chance Time (on to 0x34 itself, with Bowser's flag set and the visitor's group 0), 3 Bowser
        // Revolution, 4 Bowser's Appearing Act, 5 Bowser's Multiplying Toads (on to its board's overlay, event 4). It
        // takes and gives coins in gPlayers itself, and leaves by omOvlReturnEx(1) but for 2 and 5.
        constexpr int32_t BOWSER_SPACE = 0x53;
        constexpr int32_t BOWSER_SPACE_STAT = 0x192;
        // Last 5 Turns (overlay 0x40), as MP2's board's turn end calls it (event 0, stat 0x192) at the end of the round
        // five turns before the last: the land's Toad (Baby Bowser in Bowser Land, board 5) on the land's own stage, and
        // a guest who picks a winner and gives that player a 10-coin present (Bowser in Bowser Land, to one of those
        // last). It reads only current_board_index and gPlayers' characters, ports, coins and Stars, gives the coins in
        // gPlayers itself, and leaves by omOvlReturnEx(1).
        constexpr int32_t LAST5 = 0x40;
        constexpr int32_t LAST5_STAT = 0x192;
        constexpr gpr BOWSER_OUTCOME = addr(0x80105DC4);
        constexpr int BOWSER_CHANCE_TIME = 2, BOWSER_APPEARING_ACT = 4, BOWSER_TOADS = 5;
        // s16, set by the Appearing Act: Bowser walks from Baby Bowser's space at the turn's end, as for a Bowser Bomb
        // held (func_8004E94C reads both).
        constexpr gpr APPEARING_ACT = addr(0x800F8D16);
        // A party's start, as MP2's board's event 0 goes there: 0x3D's event 0 (current_board_index the board, 0 to 5:
        // Western, Pirate, Horror, Space, Mystery and Bowser Land) queues the board's event 1 (its players' setup),
        // the opening (0x55: the land's story, the dice for the turn order, which move gPlayers' whole structs into
        // it, and 10 coins each) and the board's event 4, and its event 1 plays them in turn, each leaving by
        // omOvlReturnEx(1). Flag 0x41 (a party resumed) leaves the first two out.
        constexpr int32_t BOARD_START = 0x3D;
        constexpr int32_t OPENING = 0x55;
        constexpr int32_t OPENING_STAT = 0x192;
        constexpr int FLAG_RESUMED = 0x41;
        // Flag 5 + the board (5 to 0xA): that board was played to its results, whose overlay (0x51) sets it. 0x55 takes
        // Start (its func_801029F4: a human player's, once its logo is up) for a skip past the characters' run under the
        // logo and the flight over the map, to the land's story, only with it set.
        constexpr int FLAG_BOARD_PLAYED = 5;
        constexpr gpr MINIGAME_TABLE = addr(0x800CAD90); // D_800CAD90, 8 bytes an ID from 1: s32 overlay, u8 type
        constexpr int MINIGAME_SIZE = 0x08;
        constexpr int TYPE_4P = 0, TYPE_1V3 = 1, TYPE_2V2 = 2, TYPE_BATTLE = 3, TYPE_ITEM = 4, TYPE_DUEL = 7;
        // Driver's Ed's own type: one player, as an Item one, played from MP2's Mini-Game modes only.
        constexpr int TYPE_DRIVERS_ED = 5;
        // Driver's Ed and its five courses. Its explanation takes the course from DRIVERS_ED_COURSE (s16, -1 for none
        // picked) as MP2's own course menu leaves it there. In the Mini-Game Room each course is a book, its ID
        // DRIVERS_ED_BOOK + the course, past MP2's own IDs (to 0x48).
        constexpr int DRIVERS_ED = 0x39, DRIVERS_ED_BOOK = 0x50, DRIVERS_ED_COURSES = 5;
        constexpr gpr DRIVERS_ED_COURSE = addr(0x800CAFEE);
        // The course a book in the room is, -1 for any other.
        int drivers_ed_course(int id) {
            const int course = id - DRIVERS_ED_BOOK;
            return course >= 0 && course < DRIVERS_ED_COURSES ? course : -1;
        }
        // Its choice of a minigame's type, which its own Mini-Game modes put before the explanation of each that has more
        // than one (ten of them, and Driver's Ed): the type picked goes to MINIGAME_TYPE, as Driver's Ed's course does,
        // and it goes on to the explanation, or with B back to where the modes were, with MINIGAME_TYPE -1. The pad it
        // listens to is CHOICE_PAD's. With MINIGAME_TYPE -1 the explanation draws the type itself, as in a party.
        constexpr int32_t TYPE_CHOICE = 0x5E;
        constexpr uint16_t TYPE_CHOICE_STAT = 0x114;     // as its own entry in the history is
        constexpr gpr MINIGAME_TYPE = DRIVERS_ED_COURSE; // s16
        constexpr gpr CHOICE_PAD = addr(0x800FD80C);     // s16
        // How many types a minigame has (the table's row's last u16, bits 12 to 14, one less).
        int types(uint8_t* rdram, int id) {
            return ((MEM_HU(6, MINIGAME_TABLE + (id - 1) * MINIGAME_SIZE) & 0x7FFF) >> 12) + 1;
        }
        constexpr int DUEL_FIRST = 0x3B;                 // the Duels, one a board, in the boards' order
        constexpr int32_t EXPLANATION_STAT = 0x84;       // as the debug menu goes there
        constexpr int32_t DUEL_STAT = 0x192;             // as a board starts its Duel
        constexpr int CHARACTERS = 6;                    // Mario, Luigi, Peach, Yoshi, Wario, DK: as MP3's first six
        // A character's name as the minigames' own text writes it (beside "WON", "LOSES"): a pointer a
        // character, Mario to DK, to its name in 7 letters, centred in spaces (" MARIO "), in MP2's main data.
        // The names themselves are at OWN_NAMES, DK's first, each with a NUL after it.
        constexpr gpr NAMES = addr(0x800CD028), OWN_NAMES = addr(0x800D32DC);
        constexpr int NAME_SIZE = 7;
        // The data file system DataRead reads (tools/mainfs.py): in the ROM, u32 dirs and u32 dir_off[] at FS; a dir,
        // u32 files and u32 file_off[] from the dir's start; a file, u32 decoded size, u32 compression (0 none, 1
        // LZSS), the data. DataDirInit keeps the last dir's file_off[] in RAM: FS_DIR is that dir's ROM address,
        // FS_BASE + its dir_off (FS_DIRS, RAM), FS_FILES the copy.
        constexpr uint32_t FS = 0x41DD30;
        constexpr gpr FS_BASE = addr(0x800D81C0), FS_DIRS = addr(0x800D81C8), FS_DIR = addr(0x800D81CC);
        constexpr gpr FS_FILES = addr(0x800D81D4);
        // The names some minigames draw as pictures (Slot Car Derby's and Deep Sea Salvage's corners, Rakin' 'em In,
        // Quicksand Cache, Torpedo Targets), each from its own table of these: dir 0, file 0x28 + character, Mario to
        // DK. 60x12, 8-bit colour; each letter centred in a 12-pixel cell (DK's two not).
        constexpr int NAME_PICTURES = 0x28;
        constexpr int NAME_CELL = 12;
        // Free ROM (0xFF from 0x1E2AFA0 to the end): where the stand-ins' name pictures are put as files of dir 0.
        constexpr uint32_t FREE_ROM = 0x1F00000;
        // Chance Time's (0x34) own names, in its overlay's data (ROM): Mario to Wario in 8 bytes, DK in 4.
        constexpr uint32_t CHANCE_TIME_NAMES[CHARACTERS] = { 0x267304, 0x2672FC, 0x2672F4, 0x2672EC, 0x2672E4, 0x2672E0 };
        constexpr int CHANCE_TIME_NAME_SIZE[CHARACTERS] = { 8, 8, 8, 8, 8, 4 };
        // The board's text names a player by a picture: \x18 and a character's number (Mario to DK; "goes to \x18\x03"
        // in the end's Bonus Stars, "Captain \x18\x03" in its story) draws that character's name in green capitals.
        // Which picture is in a row of WINDOW_NAMES (12 bytes): the u32 at WINDOW_NAME_FILE, a file of dir 0
        // (WINDOW_NAME_FILES, by character), and the u8 at WINDOW_NAME_WIDTH, the room the text gives it. Each file is
        // the 4-bit picture of the name's letters, from column 0, in a 38x12 sprite (func_8008AA90 draws it).
        constexpr gpr WINDOW_NAMES = addr(0x800CD988);
        constexpr int WINDOW_NAME_ROW = 12, WINDOW_NAME_FILE = 4, WINDOW_NAME_WIDTH = 9;
        constexpr int WINDOW_NAME_FILES[CHARACTERS] = { 0x46, 0x47, 0x48, 0x49, 0x4B, 0x4A };
        int32_t explanation(int id) { return id < 30 ? 0x5F : 0x60; }
        Kind kind(int type) {
            switch (type) {
            case TYPE_4P: return Kind::FourPlayer;
            case TYPE_1V3: return Kind::OneVsThree;
            case TYPE_2V2: return Kind::TwoVsTwo;
            case TYPE_BATTLE: return Kind::Battle;
            case TYPE_ITEM: return Kind::Item;
            case TYPE_DRIVERS_ED: return Kind::Item;
            case TYPE_DUEL: return Kind::Duel;
            default: return Kind::None;
            }
        }
        // The kind of one of its minigames, the 4-player, 1 vs 3, 2 vs 2 and Battle ones by mp3-patches/roulette.c's
        // pools: for a test (COMBINED_MP2_MINIGAME, or the survey's 0x4D50GGII), each ID plays for one of its kind.
        Kind kind_of(int id) {
            switch (id) {
            case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E:
            case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37: case 0x45: case 0x46:
            case 0x48:
                return Kind::FourPlayer;
            case 0x0F: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17: case 0x18:
            case 0x47:
                return Kind::OneVsThree;
            case 0x1A: case 0x1B: case 0x1C: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x23: case 0x24: case 0x42:
            case 0x43: case 0x44:
                return Kind::TwoVsTwo;
            case 0x07: case 0x08: case 0x09: case 0x0B: case 0x0C: case 0x0D: case 0x0E: case 0x41:
                return Kind::Battle;
            case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x39:
                return Kind::Item;
            case 0x3B: case 0x3C: case 0x3D: case 0x3E: case 0x3F: case 0x40:
                return Kind::Duel;
            default:
                return Kind::None;
            }
        }
    }

    // MP1's (lib/marioparty: include/common_structs.h, symbol_addrs.txt, src/objmain.c, ovl_6F_MinigameInstructions).
    namespace mp1 {
        constexpr int SLOT = 2;
        constexpr gpr OMOVL = addr(0x800F09F4);          // the overlay running
        constexpr gpr PAUSE = addr(0x800F3858);          // the pause's object, as MP2's (func_8005FD5C)
        constexpr gpr RND_SEED = addr(0x800C2FF4);       // rand8's state
        constexpr gpr PLAYERS = addr(0x800F32B0);        // GwPlayer[4]
        constexpr int PLAYER_SIZE = 0x30;
        constexpr int GROUP = 0x00, CPU_DIFFICULTY = 0x01, CPU_DIFFICULTY_COPY = 0x02, PORT = 0x03, CHARACTER = 0x04;
        constexpr int FLAGS = 0x06;                      // u16, bit 0: the computer plays
        constexpr int COINS = 0x08, COINS_MG = 0x0A;     // s16: coins_mg, what the minigame gives (the winner's 10 in it)
        constexpr int STARS = 0x0C;                      // s16
        constexpr int TURN_STATUS = 0x17;                // u8, the status panel's colour, as MP3's COLOR
        // s16, GwSystem's unk_00: 2 in a party, which MP1's start of one sets (func_800567D4, overlay 0x35's) and its
        // boards' code reads. The Superstar's (overlay 0x41) makes 3, 5 or 7 of its models by it (0, 1, 2) and moves
        // 4 of them: with 0, as MP1 never started the party here, Yoshi's Tropical Island's moved a fourth it never made.
        constexpr gpr PARTY_MODE = addr(0x800ED5C0);
        constexpr int16_t PARTY_MODE_PARTY = 2;
        constexpr gpr BOARD = addr(0x800ED5C2);          // s16, GwSystem's curBoardIndex: 0 DK's Jungle Adventure, ...
        constexpr gpr MAX_TURNS = addr(0x800ED5C6);      // s16, GwSystem's maxTurns
        constexpr gpr CURRENT_TURN = addr(0x800ED5C8);   // s16, GwSystem's currentTurn
        constexpr gpr OMOVLHISIDX = addr(0x800C597E);    // s16: omOvlCallEx's and omOvlReturnEx's place in omovlhis
        constexpr gpr OMOVLHIS = addr(0x800F37F8);       // [8] { s32 overlay, s16 event, u16 stat }
        constexpr int OMOVLHIS_SIZE = 8;
        constexpr gpr FEATURE_FLAGS = addr(0x800ED148);  // GwCommon's flag[12]: BoardFeatureFlag n, byte n / 8, bit n % 8
        constexpr int FLAG_BOWSER_CHANCE_TIME = 0x45;    // Bowser's Chance Time (his space's), not the ! space's
        // Its board scenes (lib/marioparty's src/overlays): each a whole overlay its board goes to (its 0x800587BC
        // request), and leaves by omOvlReturnEx(1) to the board. The Bowser space's goes on to Chance Time
        // (omOvlGotoEx) or to a minigame's explanation (omOvlCallEx), which comes back to it (event 1) to pay out.
        constexpr int32_t CHANCE_TIME = 0x01, BOWSER_SPACE = 0x46, BOO = 0x65, KOOPA = 0x60, BOWSER = 0x45;
        // Boo's See Map leaves with BOO_MAP set (its own data, 0 as it loads) to the event that asks again from the
        // window it was picked in: 1 his offer, 2 whose coins, 3 whose Star.
        constexpr gpr BOO_MAP = addr(0x800F93D4);
        // Koopa at the start (its first pass and every tenth: 10 coins, or 10 for every ten passes, at most 50, by
        // START_PASSES), and Bowser's visits: DK's (10 coins), Peach's detour's (20), Yoshi's island's (30), Wario's
        // cannon's (20), Luigi's (20), Magma Mountain's (his Roulette of Fate: coins or a Star), Mario's castle top's
        // (by CASTLE_TOP, the scene is Toad's, who sells the Star for 20 coins, or Bowser's, who takes 40; either way the
        // castle's top turns round after, bringing the other to the front, as HAPPENING_MARIO's does).
        constexpr int32_t KOOPA_START = 0x5F, BOWSER_DK = 0x48, BOWSER_PEACH = 0x49, BOWSER_YOSHI = 0x4F,
            BOWSER_WARIO = 0x53, BOWSER_LUIGI = 0x54, BOWSER_MAGMA = 0x5B, BOWSER_MARIO = 0x57;
        constexpr gpr CASTLE_TOP = addr(0x800ED154);     // s16, GwCommon's boardWork[0]: Mario's castle's, 1 Bowser
        // Its Toad's See Map leaves with CASTLE_MAP set (its own data, 0 as it loads), the top not turned, to its event
        // 1, which asks again without his greeting.
        constexpr gpr CASTLE_MAP = addr(0x800F7EC8);
        // The Last 5 Turns, which its board goes to at the end of the round five turns before the last: Koopa reads the
        // standings and says who he thinks will win. It gives no coins and no Star.
        constexpr int32_t LAST5 = 0x3F;
        // Mario's castle's ? spaces' happening (ovl_56_BowserToadSwapPlacesMarioBoard): close up on the castle's top,
        // which turns round to bring whoever is behind (Toad or Bowser, by CASTLE_TOP, which it flips) to the front.
        constexpr int32_t HAPPENING_MARIO = 0x56;
        // Magma Mountain's roulettes: its course's (which of two roads) and its shortcuts' (10 coins to try for the
        // shortcut at one of three forks, ROULETTE_AT, whose look it is). Each leaves its result in ROULETTE_WON: not 0,
        // the course's second road, or the shortcut won.
        constexpr int32_t ROULETTE_COURSE = 0x59, ROULETTE_FORK = 0x5A;
        constexpr gpr ROULETTE_AT = addr(0x800ED154);    // s16, GwCommon's boardWork[0]
        constexpr gpr ROULETTE_WON = addr(0x800ED156);   // s16, boardWork[1]
        // Eternal Star's: its ? spaces' happening (everyone back to its start), Bowser's visit (a Star, else 20 coins)
        // and a star keeper's (20 coins for a dice duel: a Star won or one lost). The keeper's View map leaves with
        // STAR_ES_MAP set (its own data, 0 as it loads), which MP3 shows and comes back from.
        constexpr int32_t HAPPENING_ES = 0x5C, BOWSER_ES = 0x5D, STAR_ES = 0x5E;
        constexpr gpr STAR_ES_MAP = addr(0x800F7DC8);
        // Every other board's Star (ovl_44_UnknownStarPurchaseScene0): Toad close up before the board's backdrop, 20
        // coins for a Star. Its View map leaves with STAR_MAP set (its own data, 0 as it loads). Yoshi's backdrop is the
        // island Toad is on (YOSHI_ISLAND), Wario's the plateau of the chain the player is on (their cur_chain, CHAIN).
        constexpr int32_t STAR = 0x44;
        constexpr gpr STAR_MAP = addr(0x800F7500);
        constexpr gpr YOSHI_ISLAND = addr(0x800ED15E);   // s16, GwCommon's boardWork[5]: 0 Toad on one island, 1 the other
        constexpr int CHAIN = 0x0E;                      // s16, a player's cur_chain
        // Peach's Birthday Cake's Piranha Plants: a pot's planting (30 coins, or the See Map answer, which leaves with
        // PEACH_MAP set, its own data, 0 as it loads) and a planted pot's robbing (a Star to its owner). Both read the pot
        // from PEACH_POT and its owner from PEACH_POTS[pot] (-1 none), which planting sets to the one on the space.
        constexpr int32_t PEACH_PLANT = 0x4A, PEACH_STEAL = 0x4C;
        constexpr int PEACH_POT_COUNT = 14;
        constexpr gpr PEACH_POTS = addr(0x800ED154);     // s16[14], GwCommon's boardWork[0..13]
        constexpr gpr PEACH_POT = addr(0x800ED170);      // s16, boardWork[14]
        constexpr gpr PEACH_MAP = addr(0x800F7B00);
        // DK's Jungle Adventure's Whomps (ovl_47): a Whomp in the way of the path picked asks 10 coins to step aside. It
        // reads the Whomp from WHOMP_AT, and paid, takes the coins and turns its place, WHOMP_PLACES[it] (0 or 1). Its
        // View map leaves with WHOMP_MAP set (its own data, 0 as it loads).
        constexpr int32_t WHOMP_DK = 0x47;
        constexpr gpr WHOMP_PLACES = addr(0x800ED154);   // s16[3], GwCommon's boardWork[0..2]
        constexpr gpr WHOMP_AT = addr(0x800ED172);       // s16, boardWork[15]
        constexpr gpr WHOMP_MAP = addr(0x800F6EE0);
        // Peach's Birthday Cake's Flower Lottery (ovl_4B): the Goomba takes the fee (10 coins, all of them under 10,
        // none at 0) and the player picks one of the seeds left. LOTTERY_LEFT is the seeds left (not 1 to 3, it draws
        // them again: all four, Bowser's LOTTERY_WINNER 0 to 3), LOTTERY_SEEDS[seed] who took each (-1 none, which is
        // all it asks of it), and it leaves LOTTERY_WON 1 where the seed taken was Bowser's (the detour), else 0.
        constexpr int32_t LOTTERY_PEACH = 0x4B;
        constexpr gpr LOTTERY_LEFT = addr(0x800ED178);   // s16, GwCommon's boardWork[18]
        constexpr gpr LOTTERY_WINNER = addr(0x800ED17A); // s16, boardWork[19]
        constexpr gpr LOTTERY_SEEDS = addr(0x800ED17C);  // s16[4], boardWork[20..23]
        constexpr gpr LOTTERY_WON = addr(0x800ED184);    // s16, boardWork[24]
        // Luigi's Engine Room's door switches (ovl_55): the switch's robot asks 20 coins to turn the doors over. Its
        // computer's answer (func_800F66D0) reads the switch, DOOR_SWITCH (0 the one at space 0x71, 1 at 0x6D), the
        // doors' count, DOOR_COUNT (1 until they first turn over, its low bit 1 with the red doors shut), the Star's
        // place (STAR_PLACES[STAR_PLACE]) and the steps left (STEPS_LEFT, a player's s8 every PLAYER_STEPS bytes).
        // Paid, it takes the coins and sets DOOR_PAID (boardWork[1], its board's 0 before it); its View map leaves
        // with DOORS_MAP set (its own data, 0 as it loads).
        constexpr int32_t DOORS_LUIGI = 0x55;
        constexpr gpr DOOR_SWITCH = addr(0x800ED154);    // s16, boardWork[0]
        constexpr gpr DOOR_PAID = addr(0x800ED156);      // s16, boardWork[1]
        constexpr gpr DOOR_COUNT = addr(0x800ED158);     // s16, boardWork[2]
        constexpr gpr STAR_PLACE = addr(0x800ED5CA);     // s16, GwSystem's: the index in STAR_PLACES of the Star's
        constexpr gpr STAR_PLACES = addr(0x800ED5CC);    // s16[], GwSystem's: the Star's places (numbered from 0)
        constexpr gpr STEPS_LEFT = addr(0x800C62D3);     // s8, func_800415E8's
        constexpr int PLAYER_STEPS = 0x44;
        constexpr gpr DOORS_MAP = addr(0x800F7720);
        // Yoshi's Tropical Island's Thwomps (ovl_4D): the Thwomp at the bridge picked (THWOMP_AT, 0 or 1) asks more than
        // its toll (THWOMP_TOLLS[it]) to let the player by. Paid, it takes the coins, sets THWOMP_PAID and the toll to
        // what was paid (49 for 50). Its See Map leaves with THWOMP_MAP set (its own data, 0 as it loads).
        constexpr int32_t THWOMP_YOSHI = 0x4D;
        constexpr gpr THWOMP_TOLLS = addr(0x800ED154);   // s16[2], GwCommon's boardWork[0..1]
        constexpr gpr THWOMP_AT = addr(0x800ED158);      // s16, boardWork[2]
        constexpr gpr THWOMP_PAID = addr(0x800ED15A);    // s16, boardWork[3]
        constexpr gpr THWOMP_MAP = addr(0x800F7620);
        // Its ? spaces' happening (ovl_4E): Bubba's trick, Toad and Bowser trading islands. It flips YOSHI_ISLAND, its
        // backdrop the island Toad was on, and leaves with its own words.
        constexpr int32_t HAPPENING_YOSHI = 0x4E;
        // Wario's Battle Canyon's: the party's first cannon firing (ovl_50), Wario's orders as the player climbs into
        // cannon CANNON_AT, whose body is model 0xF where CANNON_MODEL is 1, 0xE where 0; its ? spaces' swap (ovl_51), the
        // barrels turning from the targets CANNON_TARGETS was (it flips it); and its Fly Guy (ovl_52), who for 10 coins
        // takes the player to Bowser's plateau or brings another player, by the Star's place and the steps left for its
        // computer's choice, and only one on path 3 (CHAIN). It takes the coins and leaves its choice in FLY_GUY_TO (-1
        // nothing, 4 the ride, else the player brought); its See Map leaves with FLY_GUY_MAP set to the menu it was asked
        // from (1, 2), and its event 2 asks from the second.
        constexpr int32_t CANNON_WARIO = 0x50;
        constexpr int32_t SWAP_WARIO = 0x51;
        constexpr int32_t FLY_GUY_WARIO = 0x52;
        constexpr gpr CANNON_MODEL = addr(0x800ED154);   // s16, boardWork[0]
        constexpr gpr FLY_GUY_TO = addr(0x800ED156);     // s16, boardWork[1]
        constexpr gpr CANNON_AT = addr(0x800ED158);      // s16, boardWork[2]
        constexpr gpr CANNON_TARGETS = addr(0x800ED172); // s16, boardWork[15]
        constexpr gpr FLY_GUY_MAP = addr(0x800F807C);
        constexpr int16_t FLY_GUY_PATH = 3;
        // Its party's opening (ovl_62_BoardIntro): the board's logo, Koopa's welcome and the dice blocks that pick the
        // turn order, which swap the players' GwPlayer entries (func_800F6660). It gives everyone 10 coins, which
        // MP3 gives itself (combined_guest_opening), and leaves by omOvlReturnEx(1) to the board.
        constexpr int32_t BOARD_INTRO = 0x62;
        constexpr gpr START_PASSES = addr(0x800ED192);   // s16, GwCommon's boardWork[31]: the start's passes, everyone's
        // The title (ovl_81_PressStartScreen), and the opening it leaves for when nobody presses Start, by way of the logos.
        // The title's picture is the last party's winner's (s8, a character, -1 none yet: everyone's, number 6), and the
        // colour the screen last closed to says how it comes up: white (the opening's end) through the Star and the logo
        // flying in, any other straight to the title, fading in.
        constexpr int32_t TITLE = 0x81, TITLE_LOGOS = 0x66, TITLE_OPENING = 0x61;
        constexpr uint16_t TITLE_STAT = 0x91;
        constexpr gpr TITLE_WINNER = addr(0x800ED146), WIPE_COLOUR = addr(0x800EDEB0); // u8[3]
        constexpr int TITLE_PICTURES = 7;
        constexpr int FLAG_KOOPA_ALT = 0x2C;             // Koopa's other model and look, which MP1's boards clear
        constexpr int32_t BOARD_FIRST = 0x36;            // DK's Jungle Adventure's overlay, the others after it
        constexpr uint16_t SCENE_STAT = 0x92;            // as a board goes to them
        constexpr gpr MINIGAME_ID = addr(0x800ED5DE);    // s16, GwSystem's unk_1E: the explanation's minigame
        constexpr gpr SKIP_EXPLANATION = addr(0x800ED5E3); // s8, GwSystem's minigameExplanation: 1 skips it
        constexpr gpr CURRENT_PLAYER = addr(0x800ED5DC); // s16, GwSystem's curPlayerIndex
        // Its sound set, s16 each: 1 the title's (an FX table of 0xA5 sounds, for 0x41, 0x61, 0x63, 0x64, 0x66 to 0x68
        // and 0x81), 0 the main one (mp1_voices::tables). omOvlGotoEx sets SOUND_SET for the overlay it goes to
        // (func_8005E044), and the overlay change (func_8005E3FC) reloads MP1's sounds by it (func_80060AF0) when it
        // differs from SOUND_SET_LOADED. The boot (src/engine/gameman.c) loads the title's and sets both to 1 itself after its first trip.
        // Each set has its songs too (an 'S2' table: the title's 7, the main one's 0x51), and a song past the loaded
        // table's count is no song (func_8000BEEC): with the title's, every song a scene asks for is silence.
        constexpr gpr SOUND_SET = addr(0x800C599E), SOUND_SET_LOADED = addr(0x800C59A0);
        // s16: the size of sound heap loaded, beside the one the overlay asks for (0x800C599A, which func_8005E044 sets
        // with SOUND_SET). The change of overlay (omMain) reloads the sounds, over a few frames of its own (its music
        // stopped, func_8000B198, then func_80060AF0 by SOUND_SET), when either pair differs (func_80060AB4).
        constexpr gpr SOUND_SIZE_LOADED = addr(0x800C599C);
        // s16, the song playing (func_80060128 sets it, func_80060198 and the change's reload -1), -1 none.
        constexpr gpr SONG = addr(0x800C5996);
        // The party's end, as its board's end of the last turn pushes it (func_8005700C, stat 0x92 each): the bonus
        // Stars (BONUS, songs 0x3F then 0x40, back by omOvlReturnEx(1)), then the board's Superstar (ENDING, its
        // SUPERSTAR_SONG from the winner's announcing on, of the title's set, playing on as it fades to black and
        // leaves for its results, 0x64, by omOvlGotoEx); or, where nobody has a Star, NO_STARS (the bonus, 0x40 playing
        // on into the results, overlay 0x40). Neither results play a song of their own. GwPlayer's bonus counts:
        // coins_total, coins_max and happening_count.
        constexpr int32_t BONUS = 0x42, ENDING = 0x41, NO_STARS = 0x43;
        constexpr int SUPERSTAR_SONG = 3;
        // s16[4], GwCommon's boardWork[0..3]: the players from first to fourth, the first the Superstar that ENDING shows
        // and cheers. BONUS and NO_STARS fill it (func_800F7C18, func_800F7DE0); the board's start clears it.
        constexpr gpr RANKING = addr(0x800ED154);
        constexpr int COINS_TOTAL = 0x24, COINS_MAX = 0x26, HAPPENINGS = 0x28; // s16, s16, u8
        // Its results, played from the coin bank on (mp1-patches/bank.c), as MP2's (mp2::BANK): the bank's coins, the
        // byte that has them seen for the first time, each one's bonus Stars, and the word that ends it.
        constexpr int32_t RESULTS = 0x64;
        constexpr uint16_t RESULTS_STAT = 0x1094;        // as the Superstar goes there
        constexpr gpr BANK = addr(0x800ED140);           // s32
        constexpr gpr BANK_FIRST = addr(0x800ED147);     // u8
        constexpr gpr BONUS_STARS = addr(0x800ED168);    // s16[4]
        constexpr gpr RESULTS_OVER = addr(0x800F5144);   // u16
        // s16, the music's level times 256 (func_8000C4A0 reads it, func_8000C390 sets it): what the Boo's and Koopa's
        // scenes lower while they talk (func_800500A4, a fifteenth of it a frame) and bring back up after
        // (func_80050160, over 75 frames).
        constexpr gpr MUSIC_LEVEL = addr(0x800CDB00);
        // GwCommon.mgRecord[8] (lib/marioparty's src/59E80.c; the defaults in src/engine/gameman.c): 0 Bobsled Run, 1-2
        // Slot Car Derby's courses, 3 Handcar Havoc, 4 the Mini-Game House's (not a minigame's), 5-7 Bumper Ball Maze 1-3.
        constexpr gpr RECORDS = addr(0x800ED102);
        constexpr int RECORD_COUNT = 8;
        constexpr int32_t INSTRUCTIONS = 0x6F;
        constexpr int32_t EXPLANATION_STAT = 0x94;       // as a board goes there
        constexpr int CHARACTERS = 6;                    // Mario, Luigi, Peach, Yoshi, Wario, DK: as MP3's first six
        // The kinds of its party minigames, by the lists its boards' roulettes draw from (0x800C4CD0 on, each entry an ID
        // plus 1: 4-player, 1 vs 3, 2 vs 2, 1-player), its 1-player ones (a board's Mini-Game space's, one player playing
        // for coins) MP3's Item ones, as are Bumper Ball Maze 1-3 (0x1B, 0x24, 0x35), which are in none of the lists. Slot
        // Car Derby is 0x25, whose explanation tosses a coin for its track; slot_car_track's two are the tracks' own.
        Kind kind(int id) {
            switch (id) {
            case 0x03: case 0x04: case 0x07: case 0x0B: case 0x0D: case 0x0E: case 0x13: case 0x14: case 0x16: case 0x17:
            case 0x18: case 0x1A: case 0x1C: case 0x1E: case 0x21: case 0x22: case 0x25: case 0x26: case 0x28: case 0x2B:
            case 0x2C: case 0x2D: case 0x2E: case 0x37:
                return Kind::FourPlayer;
            case 0x09: case 0x10: case 0x11: case 0x15: case 0x1F: case 0x23: case 0x32: case 0x33: case 0x34: case 0x36:
                return Kind::OneVsThree;
            case 0x1D: case 0x27: case 0x2A: case 0x2F: case 0x31:
                return Kind::TwoVsTwo;
            case 0x00: case 0x02: case 0x05: case 0x0A: case 0x0C: case 0x0F: case 0x12: case 0x19: case 0x1B: case 0x20:
            case 0x24: case 0x29: case 0x35:
                return Kind::Item;
            default:
                return Kind::None;
            }
        }
        // MP1's Mini-Game House has a book for each of Slot Car Derby's two tracks, an ID each, which the explanation
        // takes the track from. The Mini-Game Room has the two as well.
        constexpr int SLOT_CAR_DERBY = 0x25, SLOT_CAR_TRACKS[] = { 0x06, 0x08 };
        // The track an ID is, 0 or 1; -1 for any other.
        int slot_car_track(int id) {
            return id == SLOT_CAR_TRACKS[0] ? 0 : id == SLOT_CAR_TRACKS[1] ? 1 : -1;
        }
    }

    long env_or(const char* name, long fallback) {
        const char* value = std::getenv(name);
        return value != nullptr && *value != '\0' ? std::strtol(value, nullptr, 0) : fallback;
    }

    // An environment variable's IDs, comma- or colon-separated (a test's minigames).
    std::vector<int> env_ids(const char* name) {
        std::vector<int> ids;
        for (const char* at = std::getenv(name); at != nullptr && *at != '\0';) {
            char* end = nullptr;
            const long value = std::strtol(at, &end, 0);
            if (end == at) {
                break;
            }
            ids.push_back((int)value);
            at = *end == ',' || *end == ':' ? end + 1 : end;
        }
        return ids;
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

    // Daisy's and Waluigi's voices in MP2's minigames. MP2 plays a character's voice line as one sound of a run of six
    // in its sound bank, the line's first (Mario's) plus the character (func_80079718, func_800797DC), and MP3 its own as
    // a run of nine, the first a silence, plus the character plus one (CharFXPlay): Waluigi's the 7th, Daisy's the 8th.
    // A stand-in's six lines are made theirs: MP3's nearest line of each, its wave in MP2's bank.
    //
    // Party Extras' characters (mp3_extra) speak with their own voices too, as they do in MP3: its mp3_extra::voice
    // says which of MP3's sounds each says for a line, and at what pitch. One has a line of its own whether it plays in
    // its character's own slot (Mario's) or a stand-in's (Waluigi's), and the sounds of a body from who it plays as.
    //
    // Both banks are Hudson's SBF0. Its header (from its start, 0x40 on) gives each table's offset and size, which MP2's
    // loader (func_80014520) reads into its audio heap (0x802E0000, 512 KiB, a bank using about a third) and makes
    // pointers of:
    //   waves:   16 bytes each, {envelope, sample rate, wave table, pan and volume}, then those (offsets from the table):
    //            envelope 0x10, ADPCM book (order, predictors, order * predictors * 16 bytes), loop 0x30, wave table 0x18
    //            {samples (from the bank's samples), length, type, loop, book}
    //   sounds:  an offset for each (from the table), then each {layers, priority, 6 bytes, then 8 a layer: flags,
    //            script}, then the scripts (0x93 wave, 0xB5 sample rate, 0x94 volume, 0x9B, 0x90, 0x80 the end)
    // At MP2's ROM load (append), the waves table is made again, after the ROM, with MP3's waves in it (each a new
    // index, its samples after the ROM too), and the sounds table with a sound for each of the stand-in's lines played
    // with one of them, after the table's own (not one of its numbered sounds). The header says where.
    //
    // MP2 loads this bank (0x190A090, its boards' and minigames') when it leaves its title and menus, which have another
    // (func_80079DB4), and again when it comes back to them. So while a stand-in plays, MP2's frames (frame_hook) point
    // its lines' sounds at the new ones whenever the bank is loaded and they are not (apply), and the minigame's end puts
    // them back (undress).
    namespace guest_voices {
        constexpr uint32_t MP2_BANK = 0x190A090, MP3_BANK = 0x1A56870;
        constexpr uint32_t NWAVES = 0x44, WAVES = 0x48, WAVES_SIZE = 0x4C, SAMPLES = 0x54, NSOUNDS = 0x5C, SOUNDS = 0x60,
            SOUNDS_SIZE = 0x64;
        constexpr uint32_t ENVELOPE_SIZE = 0x10, LOOP_SIZE = 0x30, WAVE_TABLE_SIZE = 0x18;
        constexpr gpr LOADED_BANK = addr(0x800D586C); // the audio's config in use (func_8000E3FC): its SBF0
        constexpr gpr HEAP = addr(0x800D5850);        // its ALHeap: base, cur, len
        constexpr gpr PLAYER = addr(0x800D58E4);      // the sound player (func_80014520), 0x454 bytes from the heap
        constexpr int TABLE = 0x0C;                   // its sounds table
        constexpr int READY = 0x450;                  // 1.0f, the last it sets once the bank is loaded
        constexpr int PLAYER_SIZE = 0x454;
        constexpr int SCRIPT = 0x0C;                  // a sound's first layer's script
        // Who has a voice of MP3's: its characters MP2 and MP1 have not, then Party Extras', EXTRA and its number.
        constexpr int WALUIGI = 6, DAISY = 7, EXTRA = 8, SPEAKERS = EXTRA + mp3_extra::Count;

        // What a speaker says for one of MP3's lines (its silence's sound): the sound, and how much higher it plays it,
        // in cents. No sound (0) for an extra character where the line is no voice.
        mp3_extra::Voice says(uint16_t line, int who) {
            if (who < EXTRA) {
                return { line + who + 1, 0 };
            }
            mp3_extra::Plays plays;
            plays.fill(-1);
            plays[0] = who - EXTRA;
            const mp3_extra::Voice voice = mp3_extra::voice(plays, line + 1);
            return voice.id == line + 1 ? mp3_extra::Voice{ 0, 0 } : voice;
        }

        // MP2's voice lines (Mario's sound of each), and MP3's nearest by ear and by length; then the sounds of a
        // player's body, a row of them each player has (func_8000C6FC, 0x800BF7E4 + 28 * player), and MP3's of the same
        // places in its own (0x800EB784): a walk's step, a run's, a landing, a jump, a hip drop's landing (0x06C) and four others.
        // MP2 plays its lines louder than MP3 does: its winner's cheer (0x103) by 3 dB, and Waluigi's laugh for it is
        // MP3's quietest, 5 dB under MP2's own and lost in the winner's music. So where MP3's volume leaves a line over
        // 1 dB under MP2's six (their waves' loudest 0.3 s at their scripts' volumes), it has one here that brings it
        // to their mean, or to the full 0x7F.
        struct Line { uint16_t mp2, mp3; uint8_t waluigi = 0, daisy = 0; }; // 0: MP3's volume
        constexpr Line lines[] = { { 0x0F5, 0x262, 127, 102 }, { 0x0FC, 0x26B }, { 0x2CA, 0x26B },
            { 0x103, 0x2BD, 127, 103 }, { 0x1B8, 0x2BD, 123, 93 }, { 0x4B6, 0x2BD, 123, 93 },
            { 0x10A, 0x27D }, { 0x111, 0x286 }, { 0x1DF, 0x286 }, { 0x2C3, 0x286 },
            { 0x034, 0x01F }, { 0x03B, 0x028 }, { 0x049, 0x043 }, { 0x042, 0x03A }, { 0x050, 0x031 }, { 0x057, 0x04C },
            { 0x05E, 0x055 }, { 0x065, 0x05E }, { 0x06C, 0x067 } };
        // Move to the Music's dance cries: no line's run but four sounds of each character's own (Mario's 0x195 to
        // 0x198, "Woohoo!", "Hee hee!", "Yee-hee!", "Oh!", then Luigi's, Peach's, Yoshi's and Wario's; DK's, never a
        // stand-in's, after them), a step's chosen by the dancer's character from a table of the minigame's own
        // (0x8010CC0C). So a stand-in's are its slot's character's four, each pointed at MP3's 0x2BD in its own voice,
        // Daisy's "Yahoo!" and Waluigi's laugh: MP3's other lines are sentences or cries of alarm.
        constexpr uint16_t CRIES = 0x195, CRY_LINE = 0x2BD;
        constexpr uint8_t CRY_WALUIGI = 127, CRY_DAISY = 103; // their volumes, as the lines'
        constexpr int CRIES_EACH = 4, CRY_CHARACTERS = 5;

        uint32_t be32(std::span<const uint8_t> b, size_t o) {
            return (uint32_t)b[o] << 24 | (uint32_t)b[o + 1] << 16 | (uint32_t)b[o + 2] << 8 | b[o + 3];
        }
        void put_be32(std::vector<uint8_t>& b, size_t o, uint32_t v) {
            b[o] = v >> 24; b[o + 1] = v >> 16; b[o + 2] = v >> 8; b[o + 3] = v;
        }
        void align(std::vector<uint8_t>& b, size_t to) {
            b.resize((b.size() + to - 1) & ~(to - 1));
        }

        // A script's first ops, to its first delay or an op not of these: its wave, the rate it plays it at if it sets
        // one (else the wave's own), its volume and 0x9B, and its note's pitch, in cents. MP3's sounds of a body are one
        // sample or two at a pitch of each character's, all in the rate and the note. Then its ending, what it does
        // once the note plays (read_ending).
        struct Script {
            int wave = -1; int rate = -1; int volume = -1; int fx = -1; int16_t pitch = 0;
            std::vector<uint8_t> ending;
        };
        // How many bytes an op of an ending has after it (and after its delay), -1 for one not known.
        int ending_args(uint8_t op) {
            switch (op) {
                case 0x81: case 0x91: return 0;            // nothing, the note's end
                case 0x94: case 0x95: case 0x96: case 0x9B: return 1; // the volume, a step of it, the pan
                case 0x9A: return 2;                       // a step of the pitch
                default: return -1;
            }
        }
        // A script from its first delay (or jump) to its end, as ops that can stand after any note: a line is often
        // cut short of its sample, faded out and its note ended (Daisy's cry of 0x286, 2 s long, is gone in 1.4 s). A
        // jump (0x83) is followed, not copied; a loop (0x82) is of the bytes just before it, so its offset holds. A
        // 0x90 with a delay is the note itself, held: its pitch is the script's, the delay a 0x81's. Empty, which lets
        // the sample play out, when the script has an op not known here.
        void read_ending(std::span<const uint8_t> b, size_t i, Script& s) {
            std::vector<uint8_t> ending;
            size_t segment = 0; // where the bytes since the last jump start
            for (int ops = 0; ops < 32 && i + 8 <= b.size(); ops++) {
                const uint8_t op = b[i] | 0x80;
                if (b[i] == 0x80) {
                    ending.push_back(0x80);
                    s.ending = std::move(ending);
                    return;
                }
                if (b[i] == 0x83) {
                    i += (int32_t)be32(b, i + 1);
                    segment = ending.size();
                    continue;
                }
                if (b[i] == 0x82) {
                    const int back = -(int16_t)(b[i + 2] << 8 | b[i + 3]);
                    if (back <= 0 || (size_t)back > ending.size() - segment) {
                        return;
                    }
                    ending.insert(ending.end(), b.begin() + i, b.begin() + i + 4);
                    i += 4;
                    continue;
                }
                size_t args = i + 1;
                if ((b[i] & 0x80) == 0) { // the delay: 7 bits a byte, bit 7 set on all but the last
                    while (args < i + 4 && (b[args] & 0x80) != 0) {
                        args++;
                    }
                    args++;
                }
                if (op == 0x90 && ending.empty()) {
                    s.pitch = (int16_t)(b[args] << 8 | b[args + 1]);
                    if (args > i + 1) {
                        ending.push_back(0x01);
                        ending.insert(ending.end(), b.begin() + i + 1, b.begin() + args);
                    }
                    i = args + 2;
                    continue;
                }
                const int n = ending_args(op);
                if (n < 0) {
                    return;
                }
                ending.insert(ending.end(), b.begin() + i, b.begin() + args + n);
                i = args + n;
            }
        }
        // An ending's times, in ticks (60 a second), for a game that plays the line with an envelope: how long the note
        // is at its full volume, and how long it then fades until it is silent or ended. {0, 0} for an ending that has none.
        struct Times { uint32_t hold = 0, fade = 0; };
        Times times(const std::vector<uint8_t>& ending, int volume) {
            uint32_t tick = 0, hold = 0;
            bool fading = false;
            int loops = -1;
            for (size_t i = 0; i < ending.size();) {
                const uint8_t op = ending[i] | 0x80;
                if (op == 0x82) {
                    loops = loops < 0 ? ending[i + 1] : loops; // the times it goes back
                    if (loops-- > 0) {
                        i += (int16_t)(ending[i + 2] << 8 | ending[i + 3]);
                    }
                    else {
                        loops = -1;
                        i += 4;
                    }
                    continue;
                }
                uint32_t delay = 0;
                size_t args = i + 1;
                if ((ending[i] & 0x80) == 0) {
                    do {
                        delay = delay << 7 | (ending[args] & 0x7Fu);
                    } while ((ending[args++] & 0x80) != 0);
                }
                if (op == 0x95) {
                    if (!fading) {
                        fading = true;
                        hold = tick;
                    }
                    volume += (int8_t)ending[args];
                }
                if (op == 0x91 || op == 0x80 || volume <= 0) {
                    return { fading ? hold : tick, fading ? tick - hold : 0 };
                }
                tick += delay;
                i = args + ending_args(op);
            }
            return {};
        }
        Script read_script(std::span<const uint8_t> b, size_t at) {
            Script s;
            for (size_t i = at; i + 3 <= b.size() && i < at + 32;) {
                const uint8_t op = b[i];
                if ((op & 0x80) == 0 || op == 0x83) {
                    read_ending(b, i, s);
                    break;
                }
                if (op == 0x93 || op == 0x92) { s.wave = b[i + 1] << 8 | b[i + 2]; i += 3; }
                else if (op == 0xB5) { s.rate = b[i + 1] << 8 | b[i + 2]; i += 3; }
                else if (op == 0x90) { s.pitch = (int16_t)(b[i + 1] << 8 | b[i + 2]); i += 3; }
                else if (op == 0x99) { i += 3; }
                else if (op == 0x81) { i += 1; } // nothing
                else if (op == 0x94) { s.volume = b[i + 1]; i += 2; }
                else if (op == 0x9B) { s.fx = b[i + 1]; i += 2; }
                else if (op == 0x96) { i += 2; }
                else { break; }
            }
            return s;
        }

        // MP3's waves of the lines, each speaker's, read on MP3's thread (take_mp3_waves).
        struct Wave {
            uint16_t mp3_sound = 0;
            uint32_t rate = 0, pan_volume = 0, type = 0;
            uint8_t volume = 0x7F;
            int16_t pitch = 0; // the note's, in cents
            std::vector<uint8_t> ending; // its script's (read_ending), empty to play to its samples' end
            std::vector<uint8_t> envelope, book, loop, samples;
        };
        std::vector<Wave> waves;
        // A line's sound for a character, in MP2's bank once grown (append): its offset in the sounds table, and its
        // script's.
        // owner -1 for a line's run, whose stand-in's sound is mp2 + its slot; else the character the sound is
        // (a dance cry), pointed only for that slot's stand-in.
        struct Sound { uint16_t mp2; int owner, who; uint32_t at, script; };
        std::vector<Sound> sounds;

        void take_mp3_waves() {
            const std::span<const uint8_t> rom = recomp::get_rom();
            waves.clear();
            if (rom.size() < MP3_BANK + 0x80 || be32(rom, MP3_BANK) != 0x53424630) { // "SBF0"
                fprintf(stderr, "[combined] MP3's sound bank not found (a ROM not the US one?): no voices of its own in MP2\n");
                return;
            }
            const size_t bank_waves = MP3_BANK + be32(rom, MP3_BANK + WAVES), samples = MP3_BANK + be32(rom, MP3_BANK + SAMPLES);
            const size_t table = MP3_BANK + be32(rom, MP3_BANK + SOUNDS);
            const uint32_t nwaves = be32(rom, MP3_BANK + NWAVES), nsounds = be32(rom, MP3_BANK + NSOUNDS);
            for (const Line& line : lines) {
                for (int who = WALUIGI; who < SPEAKERS; who++) {
                    const uint16_t id = (uint16_t)says(line.mp3, who).id;
                    if (id == 0 || std::any_of(waves.begin(), waves.end(), [&](const Wave& w) { return w.mp3_sound == id; })) {
                        continue;
                    }
                    if (id >= nsounds) {
                        waves.clear();
                        return;
                    }
                    const size_t sound = table + be32(rom, table + 4 * id);
                    const Script script = read_script(rom, table + be32(rom, sound + SCRIPT));
                    if (script.wave < 0 || (uint32_t)script.wave >= nwaves) {
                        fprintf(stderr, "[combined] MP3's sound 0x%X plays no wave first: no voices of its own in MP2\n", id);
                        waves.clear();
                        return;
                    }
                    const size_t entry = bank_waves + 16 * script.wave;
                    const size_t wave_table = bank_waves + be32(rom, entry + 8);
                    const size_t book = bank_waves + be32(rom, wave_table + 0x10);
                    const uint32_t loop = be32(rom, wave_table + 0x0C);
                    const size_t book_size = 8 + 16 * (size_t)be32(rom, book) * be32(rom, book + 4);
                    const size_t start = samples + be32(rom, wave_table), length = be32(rom, wave_table + 4);
                    Wave w;
                    w.mp3_sound = id;
                    w.rate = script.rate > 0 ? (uint32_t)script.rate : be32(rom, entry + 4);
                    w.pitch = script.pitch;
                    w.ending = script.ending;
                    w.pan_volume = be32(rom, entry + 12) & 0xFFFF0000u; // the low half the loader's
                    w.type = be32(rom, wave_table + 8) & 0xFF000000u;   // the type, not the loader's mark after it
                    w.volume = script.volume >= 0 ? (uint8_t)script.volume : 0x7F;
                    const size_t envelope = bank_waves + be32(rom, entry);
                    w.envelope.assign(rom.begin() + envelope, rom.begin() + envelope + ENVELOPE_SIZE);
                    w.book.assign(rom.begin() + book, rom.begin() + book + book_size);
                    if (loop != 0) {
                        w.loop.assign(rom.begin() + bank_waves + loop, rom.begin() + bank_waves + loop + LOOP_SIZE);
                    }
                    w.samples.assign(rom.begin() + start, rom.begin() + start + length);
                    waves.push_back(std::move(w));
                }
            }
        }

        // MP2's ROM as it is loaded: its bank grown with MP3's waves, and a sound for each line and character.
        void append(std::vector<uint8_t>& rom) {
            sounds.clear();
            if (waves.empty()) {
                return;
            }
            const uint32_t B = MP2_BANK;
            if (rom.size() < B + 0x80 || be32(rom, B) != 0x53424630) {
                fprintf(stderr, "[combined] MP2's sound bank not found (a ROM not the US one?): its stand-ins keep their voices\n");
                return;
            }
            const uint32_t nwaves = be32(rom, B + NWAVES), nsounds = be32(rom, B + NSOUNDS);
            const size_t old_waves = B + be32(rom, B + WAVES), old_waves_size = be32(rom, B + WAVES_SIZE);
            const size_t old_sounds = B + be32(rom, B + SOUNDS), old_sounds_size = be32(rom, B + SOUNDS_SIZE);
            const size_t samples = B + be32(rom, B + SAMPLES);

            // The waves table: MP2's entries, MP3's after them, then everything after the entries one entry further
            // for each, and MP3's waves' envelopes, books, loops and wave tables after it all.
            const uint32_t shift = 16 * (uint32_t)waves.size();
            std::vector<uint8_t> table(rom.begin() + old_waves, rom.begin() + old_waves + 16 * nwaves);
            table.resize(table.size() + shift);
            table.insert(table.end(), rom.begin() + old_waves + 16 * nwaves, rom.begin() + old_waves + old_waves_size);
            std::vector<uint32_t> wave_tables;
            for (uint32_t i = 0; i < nwaves; i++) {
                const uint32_t envelope = be32(table, 16 * i), wave_table = be32(table, 16 * i + 8);
                if (envelope < 16 * nwaves || wave_table < 16 * nwaves) {
                    fprintf(stderr, "[combined] MP2's wave %u is not as expected: its stand-ins keep their voices\n", i);
                    return;
                }
                put_be32(table, 16 * i, envelope + shift);
                put_be32(table, 16 * i + 8, wave_table + shift);
                if (std::find(wave_tables.begin(), wave_tables.end(), wave_table) == wave_tables.end()) {
                    wave_tables.push_back(wave_table);
                }
            }
            for (uint32_t wave_table : wave_tables) {
                const size_t at = wave_table + shift;
                if (const uint32_t loop = be32(table, at + 0x0C); loop != 0) {
                    put_be32(table, at + 0x0C, loop + shift);
                }
                if (const uint32_t book = be32(table, at + 0x10); book != 0) { // none for a PCM wave
                    put_be32(table, at + 0x10, book + shift);
                }
            }
            align(rom, 16);
            const size_t sample_at = rom.size(); // MP3's samples, after the ROM
            size_t sample_end = sample_at;
            for (size_t k = 0; k < waves.size(); k++) {
                const Wave& w = waves[k];
                align(table, 16);
                const uint32_t envelope = (uint32_t)table.size();
                table.insert(table.end(), w.envelope.begin(), w.envelope.end());
                const uint32_t book = (uint32_t)table.size();
                table.insert(table.end(), w.book.begin(), w.book.end());
                align(table, 8);
                uint32_t loop = 0;
                if (!w.loop.empty()) {
                    loop = (uint32_t)table.size();
                    table.insert(table.end(), w.loop.begin(), w.loop.end());
                }
                const uint32_t wave_table = (uint32_t)table.size();
                table.resize(table.size() + WAVE_TABLE_SIZE);
                sample_end = (sample_end + 15) & ~(size_t)15;
                put_be32(table, wave_table, (uint32_t)(sample_end - samples));
                put_be32(table, wave_table + 4, (uint32_t)w.samples.size());
                put_be32(table, wave_table + 8, w.type);
                put_be32(table, wave_table + 0x0C, loop);
                put_be32(table, wave_table + 0x10, book);
                sample_end += w.samples.size();
                const size_t entry = 16 * (nwaves + k);
                put_be32(table, entry, envelope);
                put_be32(table, entry + 4, w.rate);
                put_be32(table, entry + 8, wave_table);
                put_be32(table, entry + 12, w.pan_volume);
            }
            align(table, 16);
            for (const Wave& w : waves) {
                align(rom, 16);
                rom.insert(rom.end(), w.samples.begin(), w.samples.end());
            }

            // The sounds table: MP2's, then a sound of one layer for each line or cry and character, as its own
            // (a line's Mario's) but for its wave: MP3's, at MP3's rate and pitch, at the line's volume or MP3's, and
            // ended as MP3 ends it.
            std::vector<uint8_t> sound_table(rom.begin() + old_sounds, rom.begin() + old_sounds + old_sounds_size);
            struct Own { uint16_t mp2, mp3; int owner; uint8_t waluigi, daisy; };
            std::vector<Own> owns;
            for (const Line& line : lines) {
                owns.push_back({ line.mp2, line.mp3, -1, line.waluigi, line.daisy });
            }
            for (int c = 0; c < CRY_CHARACTERS; c++) {
                for (int i = 0; i < CRIES_EACH; i++) {
                    owns.push_back({ (uint16_t)(CRIES + CRIES_EACH * c + i), CRY_LINE, c, CRY_WALUIGI, CRY_DAISY });
                }
            }
            for (const Own& line : owns) {
                if (line.mp2 >= nsounds) {
                    return;
                }
                const uint32_t own = be32(sound_table, 4 * line.mp2);
                const Script mario = read_script(sound_table, be32(sound_table, own + SCRIPT));
                for (int who = WALUIGI; who < SPEAKERS; who++) {
                    const mp3_extra::Voice voice = says(line.mp3, who);
                    if (voice.id == 0) {
                        continue;
                    }
                    size_t k = 0;
                    while (waves[k].mp3_sound != voice.id) {
                        k++;
                    }
                    const Wave& w = waves[k];
                    align(sound_table, 8);
                    const uint32_t at = (uint32_t)sound_table.size();
                    const std::vector<uint8_t> header(sound_table.begin() + own, sound_table.begin() + own + 16);
                    sound_table.insert(sound_table.end(), header.begin(), header.end());
                    sound_table[at] = 1;
                    const uint32_t script = at + 16;
                    const uint32_t wave = nwaves + (uint32_t)k;
                    const uint16_t pitch = (uint16_t)(w.pitch + voice.pitch);
                    const uint8_t high = (uint8_t)(pitch >> 8), low = (uint8_t)pitch;
                    const uint8_t louder = who == WALUIGI ? line.waluigi : who == DAISY ? line.daisy : 0;
                    std::vector<uint8_t> bytes = { 0x93, (uint8_t)(wave >> 8), (uint8_t)wave,
                        0xB5, (uint8_t)(w.rate >> 8), (uint8_t)w.rate,
                        0x94, louder != 0 ? louder : w.volume,
                        0x9B, (uint8_t)(mario.fx >= 0 ? mario.fx : 0x0A), 0x90, high, low };
                    // MP3's own ending: MP2's scripts are the same, and its own lines' cries end the same way.
                    if (w.ending.empty()) {
                        bytes.push_back(0x80);
                    }
                    bytes.insert(bytes.end(), w.ending.begin(), w.ending.end());
                    sound_table.insert(sound_table.end(), bytes.begin(), bytes.end());
                    put_be32(sound_table, at + SCRIPT, script);
                    sounds.push_back({ line.mp2, line.owner, who, at, script });
                }
            }
            align(sound_table, 16);

            align(rom, 16);
            const size_t waves_at = rom.size();
            rom.insert(rom.end(), table.begin(), table.end());
            const size_t sounds_at = rom.size();
            rom.insert(rom.end(), sound_table.begin(), sound_table.end());
            put_be32(rom, B + NWAVES, nwaves + (uint32_t)waves.size());
            put_be32(rom, B + WAVES, (uint32_t)(waves_at - B));
            put_be32(rom, B + WAVES_SIZE, (uint32_t)table.size());
            put_be32(rom, B + SOUNDS, (uint32_t)(sounds_at - B));
            put_be32(rom, B + SOUNDS_SIZE, (uint32_t)sound_table.size());
            fprintf(stderr, "[combined] MP2's sound bank: %zu of MP3's waves and %zu sounds in, at ROM 0x%zX, 0x%zX bytes\n",
                waves.size(), sounds.size(), sample_at, rom.size() - sample_at);
            waves.clear();
        }

        // The sounds a stand-in's lines play while it plays: each line's sound of the character's slot, its own then.
        // `moved`: the line's sound this is instead of, when it is pointed at from another (move), else 0.
        struct Pointed { uint32_t slot; uint32_t at, script; uint32_t own = 0, moved = 0; };
        std::vector<Pointed> pointed;

        // `extra`: the extra character the player is, its lines before its character's, or -1.
        void dress(int slot, int character, int extra) {
            for (int who : { extra < 0 ? -1 : EXTRA + extra, character }) {
                for (const Sound& s : sounds) {
                    if (s.who != who || (s.owner >= 0 && s.owner != slot)) {
                        continue;
                    }
                    const uint32_t at = 4u * (s.owner < 0 ? s.mp2 + slot : s.mp2);
                    if (std::none_of(pointed.begin(), pointed.end(), [&](const Pointed& p) { return p.slot == at; })) {
                        pointed.push_back({ at, s.at, s.script });
                    }
                }
            }
        }

        // A line's sound of a slot left its slot's character's own, for a minigame where they say it by its number, and
        // the stand-in's moved to the same slot's of a line nobody says there: where a player's line plays it from
        // (combined_voice). Between dress and apply.
        void move(uint16_t line, uint16_t to, int slot) {
            const uint32_t sound = line + slot, spare = to + slot;
            std::erase_if(pointed, [&](const Pointed& p) { return p.slot == 4 * spare; });
            for (Pointed& p : pointed) {
                if (p.slot == 4 * sound) {
                    p.slot = 4 * spare;
                    p.moved = sound;
                }
            }
        }

        // The sound a player's line plays: itself, or where it was moved.
        uint32_t played(uint32_t sound) {
            for (const Pointed& p : pointed) {
                if (p.moved != 0 && p.moved == sound) {
                    return p.slot / 4;
                }
            }
            return sound;
        }

        // The sounds table when the bank is loaded and its sound player made, else 0. The player and the table, each
        // from the heap, are below its next free byte unless the heap is being filled again (the bank reloaded).
        uint32_t loaded_table(uint8_t* rdram) {
            if ((uint32_t)MEM_W(0, LOADED_BANK) != MP2_BANK) {
                return 0;
            }
            const uint32_t base = (uint32_t)MEM_W(0, HEAP), next = (uint32_t)MEM_W(4, HEAP);
            const uint32_t player = (uint32_t)MEM_W(0, PLAYER);
            if (player < base || player + PLAYER_SIZE > next || (uint32_t)MEM_W(READY, addr(player)) != 0x3F800000u) {
                return 0;
            }
            const uint32_t table = (uint32_t)MEM_W(TABLE, addr(player));
            return table >= base && table < next ? table : 0;
        }

        // On MP2's thread (its frames, its goto hook): the sounds pointed at the stand-ins' ones.
        void apply(uint8_t* rdram) {
            if (pointed.empty()) {
                return;
            }
            const uint32_t table = loaded_table(rdram);
            if (table == 0) {
                return;
            }
            int n = 0;
            for (Pointed& p : pointed) {
                const uint32_t sound = table + p.at;
                if ((uint32_t)MEM_W(p.slot, addr(table)) == sound) {
                    continue;
                }
                p.own = (uint32_t)MEM_W(p.slot, addr(table));
                MEM_W(SCRIPT, addr(sound)) = (int32_t)(table + p.script);
                MEM_W(p.slot, addr(table)) = (int32_t)sound;
                n++;
            }
            if (n != 0) {
                const uint32_t free = (uint32_t)MEM_W(0, HEAP) + (uint32_t)MEM_W(8, HEAP) - (uint32_t)MEM_W(4, HEAP);
                fprintf(stderr, "[combined] MP2's sound bank (its sounds at 0x%08X, its heap 0x%X bytes free): %d voice"
                    " lines of the stand-ins' players\n", table, free, n);
            }
        }

        void undress(uint8_t* rdram) {
            const uint32_t table = loaded_table(rdram);
            for (const Pointed& p : pointed) {
                if (table != 0 && p.own != 0 && (uint32_t)MEM_W(p.slot, addr(table)) == table + p.at) {
                    MEM_W(p.slot, addr(table)) = (int32_t)p.own;
                }
            }
            pointed.clear();
        }
    }

    RspExitReason mp2_audio_task(uint8_t* rdram, uint32_t ucode_addr); // below, after mp3_music

    RspUcodeFunc* mp2_get_rsp_microcode(const OSTask* task) {
        if (task->t.type == M_AUDTASK) {
            return mp2_audio_task;
        }
        fprintf(stderr, "[combined] MP2: unknown task %" PRIu32 "\n", task->t.type);
        return nullptr;
    }

    // MP2's ROM as the runtime has it: the buffer set_rom_contents takes over, and the slot switches swap without moving.
    uint8_t* mp2_rom = nullptr;
    size_t mp2_rom_size = 0;
    KeptRom mp2_rom_kept(mp2_rom, mp2_rom_size); // told of each write
    // Who a guest's slot is played by: MP3's character (0 to 7), or EXTRA + its look for one of Party Extras'
    // (extra_guests, mp3_extra::Extra), whom MP3 plays as one of its own in another body.
    constexpr int EXTRA = 8, WHO = EXTRA + extra_guests::LOOKS;
    // Their names as MP1's and MP2's tables have room for (7 letters), and in full.
    constexpr const char* mp3_names[] = { "MARIO", "LUIGI", "PEACH", "YOSHI", "WARIO", "DK", "WALUIGI", "DAISY",
        "TOAD", "TOAD", "BABY B", "BABY B", "BABY B", "BELLTOP", "TOAD" };
    constexpr const char* full_names[] = { "MARIO", "LUIGI", "PEACH", "YOSHI", "WARIO", "DK", "WALUIGI", "DAISY",
        "TOAD", "BATTLE T", "BABY BOWSER", "BABY BOWSER", "BABY BOWSER", "BELLTOP", "TOAD" };
    static_assert(std::size(mp3_names) == WHO && std::size(full_names) == WHO);
    // The one its name picture says: in full where that is about as wide as WALUIGI, a corner's room.
    const char* picture_name(int who) { return strlen(full_names[who]) > 8 ? mp3_names[who] : full_names[who]; }
    // A name with a small letter after each word's first.
    std::string mixed_case(std::string name) {
        for (size_t i = 1; i < name.size(); i++) {
            if (name[i - 1] != ' ') {
                name[i] = (char)std::tolower((unsigned char)name[i]);
            }
        }
        return name;
    }
    // The stand-ins' name pictures, by who: as dir 0's file offsets (from the dir's start), 0 none.
    uint32_t name_picture[WHO]{};
    // And their names as the board's text draws them (mp2::WINDOW_NAMES): dir 0's file offsets, 0 none, and widths.
    uint32_t window_name[WHO]{};
    uint8_t window_name_width[WHO]{};

    // A word of MP1's RAM copy of its message offsets (mp1_names) pointed at a stand-in's name, with what it held. Put
    // back only while the copy is still where it was and the word still holds what was set: a guest loads the copy
    // again when it changes banks or boots, and a word of an old copy may be another allocation's.
    struct MessageWord {
        gpr table, entry; // the pointer to the copy, and the word
        uint32_t copy;    // the copy's address when set
        int32_t was, set;
    };
    void put_back(uint8_t* rdram, std::vector<MessageWord>& words) {
        for (auto w = words.rbegin(); w != words.rend(); w++) {
            if ((uint32_t)MEM_W(0, w->table) == w->copy && MEM_W(0, w->entry) == w->set) {
                MEM_W(0, w->entry) = w->was;
            } else {
                fprintf(stderr, "[combined] the message offsets at 0x%08X moved (now 0x%08X): their word at 0x%08X"
                    " left as it is\n", w->copy, (uint32_t)MEM_W(0, w->table), (uint32_t)w->entry);
            }
        }
        words.clear();
    }

    uint32_t rom_u32(const std::vector<uint8_t>& rom, size_t at) {
        return at + 4 > rom.size() ? 0 : (uint32_t)rom[at] << 24 | rom[at + 1] << 16 | rom[at + 2] << 8 | rom[at + 3];
    }
    uint16_t rom_u16(std::span<const uint8_t> data, size_t at) {
        return at + 2 > data.size() ? 0 : (uint16_t)(data[at] << 8 | data[at + 1]);
    }
    void put_u32(uint8_t* to, uint32_t value) {
        to[0] = value >> 24; to[1] = value >> 16; to[2] = value >> 8; to[3] = (uint8_t)value;
    }
    void put_u16(uint8_t* to, uint16_t value) { to[0] = value >> 8; to[1] = (uint8_t)value; }

    // A file as a file system holds it (its decoded size, its compression, its data), decoded: none or LZSS (the same
    // numbers in MP1, MP2 and MP3, as DecodeData), or empty.
    std::vector<uint8_t> decoded(std::span<const uint8_t> stored) {
        const auto u32 = [&](size_t at) {
            return at + 4 > stored.size() ? 0u : (uint32_t)stored[at] << 24 | (uint32_t)stored[at + 1] << 16
                | (uint32_t)stored[at + 2] << 8 | stored[at + 3];
        };
        const uint32_t size = u32(0), compression = u32(4);
        size_t at = 8;
        if (size > 0x100000 || at >= stored.size()) {
            return {};
        }
        std::vector<uint8_t> out;
        if (compression == 0) {
            if (at + size <= stored.size()) {
                out.assign(stored.begin() + at, stored.begin() + at + size);
            }
            return out;
        }
        if (compression != 1) {
            return {};
        }
        uint8_t window[1024]{};
        size_t w = 0x3BE;
        while (out.size() < size && at < stored.size()) {
            const uint8_t flags = stored[at++];
            for (int bit = 0; bit < 8 && out.size() < size && at < stored.size(); bit++) {
                if (flags & (1 << bit)) {
                    out.push_back(window[w] = stored[at++]);
                    w = (w + 1) & 0x3FF;
                    continue;
                }
                if (at + 2 > stored.size()) {
                    break;
                }
                const size_t from = stored[at] | (stored[at + 1] & 0xC0) << 2;
                const int count = (stored[at + 1] & 0x3F) + 3;
                at += 2;
                for (int i = 0; i < count; i++) {
                    out.push_back(window[w] = window[(from + i) & 0x3FF]);
                    w = (w + 1) & 0x3FF;
                }
            }
        }
        out.resize(size);
        return out;
    }

    // Dir `dir` of MP2's data file system, file `f`, decoded (decoded), or empty.
    std::vector<uint8_t> mp2_file(const std::vector<uint8_t>& rom, uint32_t dir, uint32_t f) {
        if (dir >= rom_u32(rom, mp2::FS)) {
            return {};
        }
        const size_t d = mp2::FS + rom_u32(rom, mp2::FS + 4 + 4 * dir);
        if (f >= rom_u32(rom, d)) {
            return {};
        }
        const size_t at = d + rom_u32(rom, d + 4 + 4 * f);
        return at < rom.size() ? decoded(std::span<const uint8_t>(rom).subspan(at)) : std::vector<uint8_t>{};
    }

    // The two letters none of the games' six names has, for Party Extras' (TOAD, BATTLE T, BABY B): drawn here, each
    // pixel as bright as PEACH's H is in the same row at its edge ('-'), just in from it ('+') or in its stem ('#').
    constexpr int DRAWN_WIDTH = 10;
    constexpr const char* DRAWN_B[mp2::NAME_CELL] = { "          ", "-+####+-  ", "-+#####+- ", "-+##++##+-",
        "-+##--##+-", "-+##++##+-", "-+#####+- ", "-+##++##+-", "-+##--##+-", "-+######+-", "-+#####+- ",
        "          " };
    constexpr const char* DRAWN_T[mp2::NAME_CELL] = { "          ", "-++####++-", "-+######+-", "-+######+-",
        "---+##+---", "  -+##+-  ", "  -+##+-  ", "  -+##+-  ", "  -+##+-  ", "  -+##+-  ", "  -+##+-  ",
        "          " };
    // The same in the board's text's thin white letters.
    constexpr const char* THIN_B[mp2::NAME_CELL] = { "", "", "FFFF ", "F  F8", "F   F", "F  F8", "FFFF ", "F  F8", "F   F",
        "F  F8", "FFFF ", "" };
    constexpr const char* THIN_T[mp2::NAME_CELL] = { "", "", "FFFFF", "  F  ", "  F  ", "  F  ", "  F  ", "  F  ", "  F  ",
        "  F  ", "  F  ", "" };

    // A name picture (mp2::NAME_PICTURES, MP1's mp1_names::PICTURES) for `name`, of the game's own letters from its own
    // name pictures (`source`, Mario's to DK's, decoded) and the two drawn above, each centred in its cell as theirs
    // are, a space narrower; empty if a letter is not in them or the pictures are not as expected. MP1's and MP2's are
    // alike: 60x12, 8 bits a pixel, the same letters in the same cells. In their layout: the header (Mario's, its
    // width, palette's offset and size, and centre made this one's), the 8-bit pixels, the RGBA5551 palette (0 clear).
    std::vector<uint8_t> name_picture_for(const std::vector<uint8_t> (&source)[mp2::CHARACTERS], const char* game,
        const char* name) {
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            const std::vector<uint8_t>& f = source[c];
            if (f.size() < 0x2C || (uint32_t)rom_u16(f, 0x14) * mp2::NAME_CELL + 0x2C != rom_u32(f, 0xC)
                || rom_u16(f, 0x16) != mp2::NAME_CELL || rom_u16(f, 0x18) != 8
                || rom_u32(f, 0xC) + 2 * f[0x1A] > f.size()) {
                fprintf(stderr, "[combined] %s's name picture %d is not as expected\n", game, c);
                return {};
            }
        }
        // Each letter: the picture, and the columns it is in (DK's D, the cell's first 10, as its letters are not
        // in cells).
        struct Letter { char letter; int from, x0, x1; };
        const Letter letters[] = { { 'W', 4, 0, 12 }, { 'A', 0, 12, 24 }, { 'L', 1, 0, 12 }, { 'U', 1, 12, 24 },
            { 'G', 1, 36, 48 }, { 'I', 1, 48, 60 }, { 'Y', 3, 0, 12 }, { 'S', 3, 24, 36 }, { 'D', 5, 0, 10 },
            { 'M', 0, 0, 12 }, { 'R', 0, 24, 36 }, { 'O', 0, 48, 60 }, { 'P', 2, 0, 12 }, { 'E', 2, 12, 24 } };
        constexpr int cell = mp2::NAME_CELL, h = mp2::NAME_CELL, space = 8;
        const int width = cell * (int)strlen(name) - (cell - space) * (int)std::count(name, name + strlen(name), ' ');
        std::vector<uint8_t> pixels(width * h);
        std::vector<uint16_t> palette{ 0 };
        auto put = [&](int x, int y, uint16_t c) {
            auto at = std::find(palette.begin(), palette.end(), c);
            if (at == palette.end()) {
                at = palette.insert(palette.end(), c);
            }
            pixels[y * width + x] = (uint8_t)(at - palette.begin());
            return palette.size() <= 256;
        };
        int cell_at = 0;
        for (int i = 0; name[i] != '\0'; cell_at += name[i++] == ' ' ? space : cell) {
            if (name[i] == ' ') {
                continue;
            }
            if (name[i] == 'B' || name[i] == 'T') {
                const std::vector<uint8_t>& peach = source[2];
                constexpr int H = 48; // her H's cell, its edge a column in
                for (int y = 0; y < h; y++) {
                    const char* row = (name[i] == 'B' ? DRAWN_B : DRAWN_T)[y];
                    for (int x = 0; x < DRAWN_WIDTH; x++) {
                        const int from = row[x] == '-' ? 1 : row[x] == '+' ? 2 : 3;
                        const uint8_t v = peach[0x2C + y * rom_u16(peach, 0x14) + H + from];
                        if (row[x] != ' ' && !put(cell_at + 1 + x, y, rom_u16(peach, rom_u32(peach, 0xC) + 2 * v))) {
                            return {};
                        }
                    }
                }
                continue;
            }
            const Letter* letter = nullptr;
            for (const Letter& l : letters) {
                letter = l.letter == name[i] ? &l : letter;
            }
            if (letter == nullptr) {
                return {};
            }
            const std::vector<uint8_t>& f = source[letter->from];
            const int w = rom_u16(f, 0x14);
            const uint32_t colours = rom_u32(f, 0xC);
            auto colour = [&](int x, int y) { return rom_u16(f, colours + 2 * f[0x2C + y * w + x]); };
            // The letter's columns, without the clear ones round it.
            int x0 = letter->x1, x1 = letter->x0;
            for (int x = letter->x0; x < letter->x1; x++) {
                for (int y = 0; y < h; y++) {
                    if (colour(x, y) & 1) {
                        x0 = std::min(x0, x);
                        x1 = std::max(x1, x + 1);
                    }
                }
            }
            const int left = cell_at + (cell - (x1 - x0)) / 2;
            for (int y = 0; y < h; y++) {
                for (int x = x0; x < x1; x++) {
                    const uint16_t c = colour(x, y);
                    if ((c & 1) && !put(left + x - x0, y, c)) {
                        return {};
                    }
                }
            }
        }
        std::vector<uint8_t> out(source[0].begin(), source[0].begin() + 0x2C);
        put_u32(&out[0xC], 0x2C + width * h);
        put_u16(&out[0x14], (uint16_t)width);
        out[0x1A] = (uint8_t)palette.size();
        put_u16(&out[0x24], (uint16_t)width);
        put_u16(&out[0x28], (uint16_t)(width / 2));
        out.insert(out.end(), pixels.begin(), pixels.end());
        for (uint16_t c : palette) {
            out.push_back(c >> 8);
            out.push_back((uint8_t)c);
        }
        return out;
    }

    // A name as the board's text draws it (mp2::WINDOW_NAMES), of the letters of MP2's own (`source`, Mario's to DK's,
    // decoded) and the two drawn above, each a run of columns apart from the next by a clear one, put one clear column
    // apart as MP2's are, a space three more; empty if a letter is not in them or they are not as expected. Their
    // layout: a 0x39-byte header (Mario's, its widths and the pixels' end made this one's), then 4 bits a pixel, a
    // row's in half the width's bytes. `width` the room the text gives it: the letters' and two columns, as MP2's (30
    // and 32, MARIO's).
    std::vector<uint8_t> window_name_for(const std::vector<uint8_t> (&source)[mp2::CHARACTERS], const char* name,
        int* width) {
        constexpr int header = 0x39, h = mp2::NAME_CELL;
        const char* const names[mp2::CHARACTERS] = { "MARIO", "LUIGI", "PEACH", "YOSHI", "WARIO", "DK" };
        struct Letter { int from, x0, x1; };
        std::map<char, Letter> letters;
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            const std::vector<uint8_t>& f = source[c];
            const int w = rom_u16(f, 0x14);
            if (f.size() < header || rom_u32(f, 0x8) != header || rom_u16(f, 0x16) != h
                || f.size() < header + (size_t)(w + 1) / 2 * h) {
                fprintf(stderr, "[combined] MP2's picture of %s for its text is not as expected\n", names[c]);
                return {};
            }
            auto set = [&](int x) {
                for (int y = 0; y < h; y++) {
                    if ((f[header + y * ((w + 1) / 2) + x / 2] >> (x % 2 == 0 ? 4 : 0)) & 0xF) {
                        return true;
                    }
                }
                return false;
            };
            std::vector<Letter> runs;
            for (int x = 0; x < w; x++) {
                if (set(x) && (x == 0 || !set(x - 1))) {
                    runs.push_back({ c, x, x + 1 });
                }
                if (set(x)) {
                    runs.back().x1 = x + 1;
                }
            }
            if (runs.size() != strlen(names[c])) {
                fprintf(stderr, "[combined] MP2's picture of %s for its text has %zu letters\n", names[c], runs.size());
                return {};
            }
            for (size_t i = 0; i < runs.size(); i++) {
                letters.try_emplace(names[c][i], runs[i]);
            }
        }
        constexpr int space = 3, drawn = 5; // a space's columns and a drawn letter's
        int columns = -1;
        for (int i = 0; name[i] != '\0'; i++) {
            if (name[i] == ' ') {
                columns += space;
            }
            else if (name[i] == 'B' || name[i] == 'T') {
                columns += drawn + 1;
            }
            else if (letters.count(name[i]) == 0) {
                return {};
            }
            else {
                columns += letters[name[i]].x1 - letters[name[i]].x0 + 1;
            }
        }
        const int w = std::max<int>(rom_u16(source[0], 0x14), (columns + 1) & ~1), stride = (w + 1) / 2;
        std::vector<uint8_t> out(source[0].begin(), source[0].begin() + header);
        put_u32(&out[0xC], header + stride * h);
        put_u16(&out[0x14], (uint16_t)w);
        put_u16(&out[0x24], (uint16_t)w);
        out.resize(header + stride * h, 0);
        int x = 0;
        for (int i = 0; name[i] != '\0'; i++) {
            if (name[i] == ' ') {
                x += space;
                continue;
            }
            if (name[i] == 'B' || name[i] == 'T') {
                for (int y = 0; y < h; y++) {
                    const char* row = (name[i] == 'B' ? THIN_B : THIN_T)[y];
                    for (int sx = 0; row[sx] != '\0'; sx++) {
                        const uint8_t v = row[sx] == ' ' ? 0 : row[sx] == 'F' ? 0xF : 8;
                        out[header + y * stride + (x + sx) / 2] |= v << ((x + sx) % 2 == 0 ? 4 : 0);
                    }
                }
                x += drawn + 1;
                continue;
            }
            const Letter& l = letters[name[i]];
            const std::vector<uint8_t>& f = source[l.from];
            const int from_stride = (rom_u16(f, 0x14) + 1) / 2;
            for (int sx = l.x0; sx < l.x1; sx++, x++) {
                for (int y = 0; y < h; y++) {
                    const uint8_t v = (f[header + y * from_stride + sx / 2] >> (sx % 2 == 0 ? 4 : 0)) & 0xF;
                    out[header + y * stride + x / 2] |= v << (x % 2 == 0 ? 4 : 0);
                }
            }
            x++;
        }
        *width = columns + 2;
        return out;
    }

    // WALUIGI and DAISY, and Party Extras' names, as name pictures, put in the ROM's free end as files of dir 0
    // (uncompressed), for stand_in_rom to point the slots a stand-in plays at.
    void add_name_pictures(std::vector<uint8_t>& rom) {
        const uint32_t dir0 = mp2::FS + rom_u32(rom, mp2::FS + 4);
        uint32_t at = mp2::FREE_ROM;
        std::vector<uint8_t> source[mp2::CHARACTERS];
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            source[c] = mp2_file(rom, 0, mp2::NAME_PICTURES + c);
        }
        for (int character = 6; character < WHO; character++) {
            const char* name = picture_name(character);
            const std::vector<uint8_t> picture = name_picture_for(source, "MP2", name);
            const uint32_t size = (8 + (uint32_t)picture.size() + 15) & ~15u;
            if (picture.empty() || at + size > rom.size()
                || !std::all_of(rom.begin() + at, rom.begin() + at + size, [](uint8_t b) { return b == 0xFF; })) {
                fprintf(stderr, "[combined] MP2: no name picture for %s: its minigames' pictures say the slot's\n", name);
                continue;
            }
            std::fill(rom.begin() + at, rom.begin() + at + size, 0);
            put_u32(&rom[at], (uint32_t)picture.size());
            std::copy(picture.begin(), picture.end(), rom.begin() + at + 8);
            name_picture[character] = at - dir0;
            at += size;
        }
        // And their names as the board's text draws them (mp2::WINDOW_NAMES), for stand_in_rom likewise.
        std::vector<uint8_t> window_source[mp2::CHARACTERS];
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            window_source[c] = mp2_file(rom, 0, mp2::WINDOW_NAME_FILES[c]);
        }
        for (int character = 6; character < WHO; character++) {
            const char* name = full_names[character];
            int width = 0;
            const std::vector<uint8_t> picture = window_name_for(window_source, name, &width);
            const uint32_t size = (8 + (uint32_t)picture.size() + 15) & ~15u;
            if (picture.empty() || at + size > rom.size()
                || !std::all_of(rom.begin() + at, rom.begin() + at + size, [](uint8_t b) { return b == 0xFF; })) {
                fprintf(stderr, "[combined] MP2: no picture of %s for its board's text: it names the slot's\n", name);
                continue;
            }
            std::fill(rom.begin() + at, rom.begin() + at + size, 0);
            put_u32(&rom[at], (uint32_t)picture.size());
            std::copy(picture.begin(), picture.end(), rom.begin() + at + 8);
            window_name[character] = at - dir0;
            window_name_width[character] = (uint8_t)width;
            at += size;
        }
    }

    namespace guest_files {
        std::vector<uint8_t> posed_motion(const std::vector<uint8_t>& motion, const std::vector<uint8_t>& model, bool size,
            int legs = -1);
    }

    // Daisy and Waluigi in MP2's minigames (docs/characters.md). MP2 reads all of a character's things (models,
    // motions, pictures) as `dir << 16 | file`, the dir from its character table's row, and its DataRead finds a dir
    // through DataDirTbl, a table in RAM of each dir's offset from the file system's start. So each of the two has a dir
    // of their own, appended to MP2's ROM as it is loaded: a copy of Peach's dir (Daisy, who has Peach's skeleton, as
    // MP3 plays her) or Luigi's (Waluigi, the male one), every motion of it theirs, with its models and pictures MP3's
    // Daisy's or Waluigi's, as MP3's ROM holds them (MP2 reads the same FORM models and pictures, and the same
    // compressions under other numbers: as_mp2_compression). A
    // Daisy or Waluigi player still plays as an MP2 character no other player has (the stand-in, so every six-row table
    // stays valid), and for the minigame the stand-in's DataDirTbl entry is that dir and its row's scale MP3's, 1.0.
    // Both are put back when the minigame leaves.
    namespace guest_dirs {
        constexpr uint32_t MP2_FS = mp2::FS, MP3_FS = 0x557E20; // each game's file system in its ROM
        constexpr gpr DATA_ROM_ADDR = mp2::FS_BASE, DATA_DIR_TBL = mp2::FS_DIRS, DATA_FILE_ROM_ADDR = mp2::FS_DIR;
        constexpr gpr FS_FILE_MAX = addr(0x800D81D0);    // DataFileMax: the kept table's count
        constexpr gpr CHARACTER_TABLE = addr(0x800CD43C); // 0x18 a row: dir << 16, models, scale (float, +0x10)
        constexpr int ROW_SIZE = 0x18, SCALE = 0x10;
        constexpr uint32_t ONE = 0x3F800000;              // 1.0f: MP3's Daisy's and Waluigi's scale
        constexpr uint32_t DIR_FILES = 236;               // a character's dir in MP2

        // What Peach's motions need on Daisy, whose skeleton is hers but whose figure is not: her shoulders are 3.6 units
        // nearer each other's middle, so Peach's arms put her hands in her skirt, and the skirt's size is a track of
        // nearly every motion, Peach's wider and deeper than her own idle has it (docs/characters.md, Daisy's figure).
        struct Figure {
            float wide = 1, deep = 1; // the skirt's scale over the motion's, across, and from front to back as she stands
            float arms = 0;           // degrees each upper arm is turned out from the body; 0 for a guest not so made
        };

        // MP2's file in the made-up dir, MP3's in the character's MP3 dir. MP2's models: 0xD1 high, 0xD2 medium, 0xD3
        // low, and ten more in pairs, low then high, with the same skeleton; its pictures 0xDE-0xEB (the faces table,
        // 0x800C9A70, is 0xDF-0xE8 of the dir). Daisy's MP3 dir has her fourteen in MP2's order; Waluigi's has nine, as
        // MP3's Luigi, whose match MP2's Luigi's 0xDE-0xE2, 0xE6, 0xE9-0xEB byte for byte: the five MP3 dropped are
        // taken from their neighbours.
        struct File { uint16_t mp2, mp3; };
        struct Guest {
            const char* name;
            int mp3_character;   // MP3's numbering: Waluigi 6, Daisy 7
            int source_dir;      // MP2's dir of the motions: Peach's 7, Luigi's 3
            int mp3_dir;         // MP3's: Waluigi 8, Daisy 9
            const char* head;    // their models' head's name (slot_dirs)
            const char* face;    // their models' face textures' name, before its "l_0_DEF" or "n_0_DEF" (slot_dirs)
            int first_pose;      // MP3's file of FIRST_POSE in mp3_dir, the rest after it (own_poses)
            std::vector<File> files;
            Figure figure;       // what the source's motions need on their model (fit_figure)
            std::vector<std::vector<uint8_t>> bytes; // MP3's files, taken while MP3 runs (boot_mp2)
            std::vector<std::vector<uint8_t>> poses; // and their win and lose poses (take_poses)
            uint32_t dirs[6]{};  // the made-up dir of each slot (slot_dirs), from MP2's file system's start; 0 none
            uint32_t outfits[6][2 * COMBINED_OUTFITS]{}; // their models in the outfits by slot, a low and a high one
                                 // each, in MP2's ROM; 0 none
        };
        std::vector<File> files(uint16_t high, uint16_t medium, uint16_t low, std::initializer_list<uint16_t> pictures) {
            std::vector<File> out{ { 0xD1, high }, { 0xD2, medium }, { 0xD3, low } };
            for (uint16_t f = 0xD4; f <= 0xDD; f++) {
                out.push_back({ f, (f & 1) ? high : low });
            }
            uint16_t f = 0xDE;
            for (uint16_t picture : pictures) {
                out.push_back({ f++, picture });
            }
            return out;
        }
        Guest guests[] = {
            { "Waluigi", 6, 3, 8, "c001_000-atama_2", "c300", 0x2F, files(0xA0, 0xA1, 0xA2,
                { 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA7, 0xA7, 0xA8, 0xA8, 0xA9, 0xA9, 0xAA, 0xAA, 0xAB }) },
            { "Daisy", 7, 7, 9, "C002_000b-bmerge10_1", "c301", 0x07, files(0x00, 0x01, 0x03,
                { 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27 }), { 0.945f, 0.86f, 6 } },
        };

        uint32_t be32(std::span<const uint8_t> rom, size_t at) {
            return at + 4 <= rom.size() ?
                (uint32_t)rom[at] << 24 | (uint32_t)rom[at + 1] << 16 | (uint32_t)rom[at + 2] << 8 | rom[at + 3] : 0;
        }
        void put_be32(std::vector<uint8_t>& rom, size_t at, uint32_t value) {
            for (int i = 0; i < 4; i++) {
                rom[at + i] = (uint8_t)(value >> (24 - 8 * i));
            }
        }
        // A dir's place in a ROM, [start, end): up to the next dir, or the ROM's end. {0, 0} if there is none.
        std::pair<size_t, size_t> dir_range(std::span<const uint8_t> rom, uint32_t fs, int dir) {
            const uint32_t dirs = be32(rom, fs);
            if (dir < 0 || (uint32_t)dir >= dirs || dirs > 0x400) {
                return { 0, 0 };
            }
            const size_t start = fs + be32(rom, fs + 4 + 4 * dir);
            const size_t end = (uint32_t)dir + 1 < dirs ? fs + be32(rom, fs + 8 + 4 * dir) : rom.size();
            return start < end && end <= rom.size() ? std::pair{ start, end } : std::pair<size_t, size_t>{ 0, 0 };
        }
        // A file as the file system holds it (its decoded size, its compression, its data): up to the next file of its
        // dir, or the dir's end. Empty if there is none.
        std::vector<uint8_t> file_bytes(std::span<const uint8_t> rom, uint32_t fs, int dir, int file) {
            const auto [dir_start, dir_end] = dir_range(rom, fs, dir);
            const uint32_t count = be32(rom, dir_start);
            if (dir_end == 0 || (uint32_t)file >= count || dir_start + 4 + 4 * (size_t)count > dir_end) {
                return {};
            }
            const size_t start = dir_start + be32(rom, dir_start + 4 + 4 * file);
            size_t end = dir_end;
            for (uint32_t f = 0; f < count; f++) {
                const size_t other = dir_start + be32(rom, dir_start + 4 + 4 * f);
                if (other > start && other < end) {
                    end = other;
                }
            }
            if (start + 8 > end || be32(rom, start + 4) > 5) { // DecodeData's six kinds
                return {};
            }
            return std::vector<uint8_t>(rom.begin() + start, rom.begin() + end);
        }
        // An MP3 file's compression as MP2's DecodeData numbers it. MP3's has six kinds, fslide twice (3 and 4) and RLE
        // 5; MP2's five, fslide 3 and RLE 4 (its jump table, 0x800D1EB0), so an MP3 file of kind 4 (most of its
        // models) would be decoded as RLE there: garbage, written past the end of its buffer into MP2's heap (the
        // synthesizer's player list, a crash in __nextSampleTime). The data is the same; only the number changes.
        void as_mp2_compression(std::vector<uint8_t>& file) {
            static constexpr uint8_t MP2_KIND[6] = { 0, 1, 2, 3, 3, 4 };
            if (file.size() >= 8 && file[4] == 0 && file[5] == 0 && file[6] == 0 && file[7] <= 5) {
                file[7] = MP2_KIND[file[7]];
            }
        }

        // An MP3 file (decoded size, compression, data) as one MP1 reads, and as guest_files edits one: its data
        // decoded, compression 0. tools/mainfs.py has the same decoders. Empty if it does not decode.
        std::vector<uint8_t> uncompressed(const std::vector<uint8_t>& file) {
            if (file.size() < 8) {
                return {};
            }
            const uint32_t size = be32(file, 0), kind = be32(file, 4);
            const std::span<const uint8_t> src(file.data() + 8, file.size() - 8);
            std::vector<uint8_t> out;
            out.reserve(size);
            size_t i = 0;
            auto byte = [&](bool& ok) -> uint8_t {
                if (i >= src.size()) {
                    ok = false;
                    return 0;
                }
                return src[i++];
            };
            bool ok = size < 0x100000;
            if (kind == 0) {
                ok = ok && size <= src.size();
                if (ok) {
                    out.assign(src.begin(), src.begin() + size);
                }
            }
            else if (kind == 1) { // LZSS: 1 KiB window from 0x3BE, flag bytes, a set bit a literal
                uint8_t window[1024]{};
                uint32_t at = 0x3BE;
                while (ok && out.size() < size) {
                    const uint8_t flags = byte(ok);
                    for (int bit = 0; bit < 8 && ok && out.size() < size; bit++) {
                        if (flags & (1 << bit)) {
                            const uint8_t c = byte(ok);
                            out.push_back(c);
                            window[at] = c;
                            at = (at + 1) & 0x3FF;
                            continue;
                        }
                        const uint8_t b1 = byte(ok), b2 = byte(ok);
                        const uint32_t from = b1 | (b2 & 0xC0) << 2;
                        for (uint32_t k = 0; k < (uint32_t)(b2 & 0x3F) + 3u; k++) {
                            const uint8_t c = window[(from + k) & 0x3FF];
                            out.push_back(c);
                            window[at] = c;
                            at = (at + 1) & 0x3FF;
                        }
                    }
                }
            }
            else if (kind >= 2 && kind <= 4) { // slide: 4 bytes skipped, 32-bit flag words, a set bit a literal
                i = 4;
                uint32_t code = 0;
                int bits = 0;
                while (ok && out.size() < size) {
                    if (bits == 0) {
                        code = (uint32_t)byte(ok) << 24;
                        code |= (uint32_t)byte(ok) << 16;
                        code |= (uint32_t)byte(ok) << 8;
                        code |= byte(ok);
                        bits = 32;
                    }
                    if (code & 0x80000000u) {
                        out.push_back(byte(ok));
                    }
                    else {
                        const uint32_t hi = byte(ok), lo = byte(ok); // in this order: not one expression's operands
                        const uint32_t v = hi << 8 | lo;
                        uint32_t n = v >> 12;
                        const size_t back = (v & 0xFFF) + 1;
                        n = n == 0 ? (uint32_t)byte(ok) + 18 : n + 2;
                        for (uint32_t k = 0; k < n; k++) {
                            out.push_back(out.size() >= back ? out[out.size() - back] : 0);
                        }
                    }
                    code <<= 1;
                    bits--;
                }
            }
            else if (kind == 5) { // RLE: a set top bit a run of literals, else the next byte repeated
                while (ok && out.size() < size) {
                    const uint8_t c = byte(ok);
                    if (c & 0x80) {
                        for (int k = 0; k < (c & 0x7F); k++) {
                            out.push_back(byte(ok));
                        }
                    }
                    else {
                        const uint8_t b = byte(ok);
                        out.insert(out.end(), c, b);
                    }
                }
            }
            else {
                ok = false;
            }
            if (!ok || out.size() < size) {
                return {};
            }
            out.resize(size);
            std::vector<uint8_t> result(8);
            put_be32(result, 0, size);
            result.insert(result.end(), out.begin(), out.end());
            return result;
        }

        // MP3's Waluigi stands with his root scaled 1.201 (his model's root group, the motions' joint 0), the rest of
        // him under it so; his own motions put his root 75.4 up and scale it so again. Luigi's motions, his in MP1 and
        // MP2 (and MP3's), put the root at Luigi's height, 68.852, and most have no scale track: on Waluigi the scale
        // stays the model's, so his legs below the root are 1.2 times Luigi's and his feet end some 14 below the ground,
        // his shoes in the floor but for their toes and heels (#188). So each motion of his dir has its root's position
        // scaled as the model's root is: the whole of Luigi's pose 1.2 times as big, from the ground. The few that scale
        // the root do it in the model's place, for Luigi's model, whose root is 1 (1 in his jump at the dice, #617, 0.5
        // in some of MP2's): those too, or he shrinks while they play. Daisy's root is 1, as Peach's: nothing to do.
        // A model's root scale (its OBJ1's first group's, Y); 1 if it has none. `model` as the file system holds it,
        // decoded (its size, compression 0, its data).
        float root_scale(const std::vector<uint8_t>& model) {
            if (model.size() < 20 || be32(model, 4) != 0 || memcmp(&model[8], "FORM", 4) != 0) {
                return 1;
            }
            for (size_t at = 20; at + 8 <= model.size();) {
                const uint32_t size = be32(model, at + 4);
                if (at + 8 + size > model.size()) {
                    return 1;
                }
                if (memcmp(&model[at], "OBJ1", 4) != 0) {
                    at += 8 + size + (size & 1);
                    continue;
                }
                const size_t end = at + 8 + size;
                size_t p = at + 8 + 5;
                for (uint32_t i = 0, count = size < 5 ? 0 : rom_u16(model, at + 8); i < count && p + 6 <= end; i++) {
                    if (model[p + 1] == 0x3D) { // a group: its name, its children's count and names, then 9 floats
                        const size_t scale = p + 2 + 4 + 2 * (size_t)rom_u16(model, p + 4) + 24;
                        if (scale + 12 > end || scale + 12 > p + 2 + model[p]) {
                            return 1;
                        }
                        const uint32_t bits = be32(model, scale + 4);
                        float y;
                        memcpy(&y, &bits, 4);
                        return std::isfinite(y) && y > 0.25f && y < 4 ? y : 1;
                    }
                    p += 2 + model[p];
                }
                return 1;
            }
            return 1;
        }
        // An MTNX (from its magic, `size` bytes at `data`) with its root's (joint 0's) position and scale tracks (X, Y,
        // Z: kinds 0x1745-0x1747 and 0x1B45-0x1B47) scaled by `k`, in place: a Hermite key's value and its two slopes
        // (MP3 and MP1 number Hermite 0x23CD, MP2 0x23 and any byte), a linear one's (0x4954) value. False (and left) if
        // it is not one so, or if a value of theirs is also another track's.
        bool scale_root(uint8_t* data, size_t size, float k) {
            auto u16 = [&](size_t at) { return (uint32_t)data[at] << 8 | data[at + 1]; };
            auto u32 = [&](size_t at) { return u16(at) << 16 | u16(at + 2); };
            if (size < 0x18 || u32(0) != 0x4D544E58) { // "MTNX"
                return false;
            }
            const uint32_t tracks = u16(8), values = u32(0x14);
            if (0x18 + 4 * (size_t)tracks > size || values > size) {
                return false;
            }
            std::vector<uint8_t> owner((size - values) / 4); // 1 the root's position or scale, 2 another track's
            std::vector<std::pair<uint32_t, uint32_t>> root; // its values: first, count
            for (uint32_t t = 0; t < tracks; t++) {
                const size_t track = u32(0x18 + 4 * (size_t)t);
                if (track + 16 > size || data[track + 8] != 0x80) {
                    return false;
                }
                const uint32_t kind = u16(track), interpolation = u16(track + 2), keys = u16(track + 14);
                const uint32_t first = u16(track + 12);
                const bool hermite = interpolation >> 8 == 0x23;
                if (!hermite && interpolation != 0x4954) {
                    return false;
                }
                const uint32_t count = hermite && keys > 1 ? 3 * keys : keys;
                const uint8_t mine = data[track + 9] == 0 && ((kind >= 0x1745 && kind <= 0x1747)
                    || (kind >= 0x1B45 && kind <= 0x1B47)) ? 1 : 2;
                if (first + (size_t)count > owner.size()) {
                    return false;
                }
                for (uint32_t v = first; v < first + count; v++) {
                    if (owner[v] != 0 && owner[v] != mine) {
                        return false;
                    }
                    owner[v] = mine;
                }
                if (mine == 1) {
                    root.push_back({ first, count });
                }
            }
            std::vector<bool> done(owner.size());
            for (const auto& [first, count] : root) {
                for (uint32_t v = first; v < first + count; v++) {
                    if (done[v]) {
                        continue;
                    }
                    done[v] = true;
                    uint8_t* at = data + values + 4 * (size_t)v;
                    uint32_t bits = (uint32_t)at[0] << 24 | (uint32_t)at[1] << 16 | (uint32_t)at[2] << 8 | at[3];
                    float f;
                    memcpy(&f, &bits, 4);
                    f *= k;
                    memcpy(&bits, &f, 4);
                    put_u32(at, bits);
                }
            }
            return true;
        }
        // Every file among the first `files` of the dir copied at `at` (its end the ROM's) through `edit`, which changes a
        // motion's data where it is, or returns false and leaves it (one that is not such a motion): one stored
        // uncompressed in place (MP1's), one compressed (MP2's, LZSS 1 or 2, which every game numbers so) decoded, edited
        // and appended, stored uncompressed, its entry pointed at it. How many.
        int edit_motions(std::vector<uint8_t>& rom, size_t at, uint32_t files,
            const std::function<bool(uint8_t* data, size_t size)>& edit) {
            const size_t end = rom.size();
            const uint32_t count = be32(rom, at);
            if (at + 4 + 4 * (size_t)count > end) {
                return 0;
            }
            std::vector<size_t> starts;
            for (uint32_t f = 0; f < count; f++) {
                starts.push_back(at + be32(rom, at + 4 + 4 * f));
            }
            int done = 0;
            for (uint32_t f = 0; f < std::min(files, count); f++) {
                const size_t start = starts[f];
                size_t stop = end;
                for (const size_t other : starts) {
                    if (other > start && other < stop) {
                        stop = other;
                    }
                }
                if (start + 8 + 0x18 > stop) {
                    continue;
                }
                const uint32_t size = be32(rom, start), kind = be32(rom, start + 4);
                if (kind == 0) {
                    done += start + 8 + size <= stop && edit(&rom[start + 8], size);
                    continue;
                }
                if (kind != 1 && kind != 2) {
                    continue;
                }
                std::vector<uint8_t> file = uncompressed(std::vector<uint8_t>(rom.begin() + start, rom.begin() + stop));
                if (file.size() < 8 || !edit(&file[8], file.size() - 8)) {
                    continue;
                }
                rom.resize((rom.size() + 15) & ~(size_t)15);
                put_be32(rom, at + 4 + 4 * f, (uint32_t)(rom.size() - at));
                rom.insert(rom.end(), file.begin(), file.end());
                done++;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            return done;
        }

        // Every motion among the first `files` of the dir copied at `at` with its root's position (and scale, if it has
        // one) scaled by the root scale of `model` (decoded, as root_scale). How many.
        int scale_root_motions(std::vector<uint8_t>& rom, size_t at, uint32_t files, const std::vector<uint8_t>& model,
            const char* game, const char* name) {
            const float k = root_scale(model);
            if (std::fabs(k - 1) < 1e-4f) {
                return 0;
            }
            const int done = edit_motions(rom, at, files,
                [k](uint8_t* data, size_t size) { return scale_root(data, size, k); });
            fprintf(stderr, "[combined] %s: %s's root scale %.3f: %d motions with their root's position so\n", game, name,
                k, done);
            return done;
        }

        // MP3's joints of Daisy's model, and MP2's of Peach's: the skirt, the legs' six, the upper arms.
        constexpr uint8_t SKIRT = 1, FIRST_LEG = 2, LAST_LEG = 7, LEFT_ARM = 8, RIGHT_ARM = 10;

        // The least and the most each of the legs' turns (kind << 8 | joint) is at a motion's keys; empty if it is not one.
        using LegTurns = std::map<uint32_t, std::pair<float, float>>;
        LegTurns leg_turns(std::span<const uint8_t> d) {
            LegTurns out;
            if (d.size() < 0x18 || be32(d, 0) != 0x4D544E58) { // "MTNX"
                return out;
            }
            const uint32_t tracks = rom_u16(d, 8), values = be32(d, 0x14);
            for (uint32_t t = 0; t < tracks && 0x1C + 4 * (size_t)t <= d.size(); t++) {
                const size_t track = be32(d, 0x18 + 4 * (size_t)t);
                if (track + 16 > d.size() || d[track] != 0x4C || d[track + 9] < FIRST_LEG || d[track + 9] > LAST_LEG) {
                    continue;
                }
                const uint16_t first = rom_u16(d, track + 12), keys = rom_u16(d, track + 14);
                const size_t step = d[track + 2] == 0x23 && keys > 1 ? 3 : 1; // a value and its two slopes a key
                for (size_t k = 0; k < keys && values + 4 * (first + k * step) + 4 <= d.size(); k++) {
                    const uint32_t bits = be32(d, values + 4 * (first + k * step));
                    float turn;
                    memcpy(&turn, &bits, 4);
                    const auto [at, added] = out.try_emplace((uint32_t)rom_u16(d, track) << 8 | d[track + 9], turn, turn);
                    at->second = { std::min(at->second.first, turn), std::max(at->second.second, turn) };
                }
            }
            return out;
        }
        // Whether legs that turn so stand as the idle's do throughout, within 3 degrees.
        bool stands(const LegTurns& legs, const LegTurns& idle) {
            constexpr float WITHIN = 3;
            return !idle.empty() && legs.size() == idle.size()
                && std::equal(legs.begin(), legs.end(), idle.begin(), [](const auto& a, const auto& b) {
                       return a.first == b.first && a.second.first >= b.second.first - WITHIN
                           && a.second.second <= b.second.second + WITHIN;
                   });
        }

        // A motion's data made for `figure`, on those joints: its skirt's scale tracks' keys (0x1B45 x, 0x1B47 z), slopes
        // and all, multiplied, and its upper arms' turn about z (0x4C47) moved by a constant, which a slope does not feel.
        // The depth only of one that `standing` says stands as the idle does: a leg stretched back in another would come
        // through a skirt less deep, and her own walk has Peach's depth.
        // No track of the two games' motions shares a value with another. False (and left) if it is not one or has neither.
        bool fit_figure(uint8_t* data, size_t size, const Figure& figure, bool standing) {
            const std::span<const uint8_t> d(data, size);
            if (size < 0x18 || be32(d, 0) != 0x4D544E58) { // "MTNX"
                return false;
            }
            const uint32_t tracks = rom_u16(d, 8), values = be32(d, 0x14);
            struct Change { size_t at; float times, plus; };
            std::vector<Change> changes;
            for (uint32_t t = 0; t < tracks; t++) {
                if (0x1C + 4 * (size_t)t > size) {
                    return false;
                }
                const size_t track = be32(d, 0x18 + 4 * (size_t)t);
                if (track + 16 > size) {
                    return false;
                }
                const uint16_t kind = rom_u16(d, track), keys = rom_u16(d, track + 14);
                const uint8_t joint = data[track + 9];
                const bool wide = joint == SKIRT && kind == 0x1B45, deep = standing && joint == SKIRT && kind == 0x1B47;
                const bool arm = (joint == LEFT_ARM || joint == RIGHT_ARM) && kind == 0x4C47;
                if (!wide && !deep && !arm) {
                    continue;
                }
                const bool slopes = data[track + 2] == 0x23 && keys > 1; // a value and its two slopes a key
                const size_t first = values + 4 * (size_t)rom_u16(d, track + 12), count = slopes ? 3 * (size_t)keys : keys;
                if (first + 4 * count > size) {
                    return false;
                }
                for (size_t v = 0; v < count; v++) {
                    const float plus = !arm || (slopes && v % 3 != 0) ? 0 : joint == LEFT_ARM ? figure.arms : -figure.arms;
                    changes.push_back({ first + 4 * v, wide ? figure.wide : deep ? figure.deep : 1, plus });
                }
            }
            for (const Change& change : changes) {
                uint32_t bits = be32(d, change.at);
                float value;
                memcpy(&value, &bits, 4);
                value = value * change.times + change.plus;
                memcpy(&bits, &value, 4);
                put_u32(data + change.at, bits);
            }
            return !changes.empty();
        }

        // Every motion among the first `files` of the dir copied at `at`, on MP3's joints, made for `figure`. Before their
        // own poses go in, which are made for it. How many.
        int fit_figure_motions(std::vector<uint8_t>& rom, size_t at, uint32_t files, const Figure& figure,
            const char* game, const char* name) {
            if (figure.arms == 0) {
                return 0;
            }
            // Motion 0 is the idle. Its end is not needed to decode it: its size is.
            const size_t start = at + be32(rom, at + 4);
            const size_t stop = std::min(rom.size(), start + 8 + 2 * (size_t)be32(rom, start) + 16);
            const std::vector<uint8_t> first = start + 8 > stop ? std::vector<uint8_t>{}
                : uncompressed(std::vector<uint8_t>(rom.begin() + start, rom.begin() + stop));
            const LegTurns idle = first.size() < 8 ? LegTurns{} : leg_turns(std::span(first).subspan(8));
            int standing = 0;
            const int done = edit_motions(rom, at, files, [&](uint8_t* data, size_t size) {
                const bool still = stands(leg_turns({ data, size }), idle);
                standing += still;
                return fit_figure(data, size, figure, still);
            });
            fprintf(stderr, "[combined] %s: %s: %d motions made for their figure, %d of them standing\n", game, name,
                done, standing);
            return done;
        }

        // A character's model, decoded, without its size (the models are of a compression ::decoded has not), or empty.
        std::vector<uint8_t> rest_model(const std::vector<uint8_t>& rom, uint32_t fs, int dir, uint32_t file) {
            const std::vector<uint8_t> model = uncompressed(file_bytes(rom, fs, dir, file));
            return model.size() < 8 ? std::vector<uint8_t>{} : std::vector<uint8_t>(model.begin() + 8, model.end());
        }

        // Some of Luigi's motions of the whole body (those that turn the root) leave a joint, or his height, to his model
        // at rest: MP2's 0x59 and 0xCF his knees, feet and height, six more his height, 0x20 and 0x5D his elbows; MP1's
        // six an elbow, 0x49 his height. MP3's Waluigi rests in a crouch, his elbows bent, so there his legs folded or
        // his arm did. And a third of them (57 in MP1, 45 in MP2) only turn the legs, where the others also place the
        // hips, knees and feet as far apart as Luigi's: Waluigi's own legs are longer, so in those his feet were in the
        // floor (#816), and they get the places too; the legs' six joints are from `legs` on in the game's Luigi.
        // Each of the first `files` of the dir
        // copied at `at` (its end the ROM's) that does gets it written in from `source`, the model it was made for
        // (decoded, without its size), and is appended, uncompressed. One that does not turn the root is played over
        // another (every character's 0x13, 0x19, 0x37, 0x6A, 0x97 in MP2) and stays. Only for a `model` (as root_scale's)
        // whose root is scaled, Waluigi's: Daisy's rests as Peach's. Before the root's position is scaled. How many.
        int pose_motions(std::vector<uint8_t>& rom, size_t at, uint32_t files, const std::vector<uint8_t>& model,
            const std::vector<uint8_t>& source, int legs, const char* game, const char* name) {
            const size_t end = rom.size();
            const uint32_t count = be32(rom, at);
            if (std::fabs(root_scale(model) - 1) < 1e-4f || at + 4 + 4 * (size_t)count > end) {
                return 0;
            }
            int done = 0;
            for (uint32_t f = 0; f < std::min(files, count); f++) {
                const size_t start = at + be32(rom, at + 4 + 4 * f);
                if (start + 8 + 0x18 > end) {
                    continue;
                }
                // Its end is not needed to decode it: its size is.
                const size_t stop = std::min(end, start + 8 + 2 * (size_t)be32(rom, start) + 16);
                const std::vector<uint8_t> file = uncompressed(std::vector<uint8_t>(rom.begin() + start, rom.begin() + stop));
                if (file.size() < 8 + 0x18 || be32(file, 8) != 0x4D544E58) { // "MTNX"
                    continue;
                }
                const std::vector<uint8_t> motion(file.begin() + 8, file.end());
                bool whole = false; // it turns the root
                for (uint32_t t = 0, tracks = rom_u16(motion, 8); t < tracks && 0x1C + 4 * (size_t)t <= motion.size(); t++) {
                    const size_t track = be32(motion, 0x18 + 4 * t);
                    whole = whole || (track + 16 <= motion.size() && motion[track + 9] == 0 && motion[track] == 0x4C);
                }
                const std::vector<uint8_t> posed = whole ? guest_files::posed_motion(motion, source, false, legs)
                    : std::vector<uint8_t>{};
                if (posed.empty()) {
                    continue;
                }
                rom.resize((rom.size() + 15) & ~(size_t)15);
                put_be32(rom, at + 4 + 4 * f, (uint32_t)(rom.size() - at));
                rom.insert(rom.end(), posed.begin(), posed.end());
                done++;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            fprintf(stderr, "[combined] %s: %s: %d motions with the rest of their pose written in\n", game, name, done);
            return done;
        }

        // An MTNX's tracks (16 bytes: kind, interpolation, first frame (signed), frames, 0x80, joint, its keys' first
        // time and first value, key count) keep their keys' times (signed halfwords) from the file's +0x10 and their
        // values (floats) from +0x14: a Hermite key (0x23 and any byte in MP2 and MP3, 0x23CD in MP1) the value and its
        // two slopes a frame, three floats (one with a single key), a linear one (0x4954) the value alone.
        constexpr uint16_t HERMITE = 0x23CD, LINEAR = 0x4954;

        // A motion (as the file system holds it: its size, compression 0, its data) retimed from its frames (+0xA) to
        // `to`: each key's time scaled, each Hermite slope by the inverse, so it plays whole in that many
        // frames. Empty if a track is of another kind or two of a track's keys would fall on one frame.
        std::vector<uint8_t> retimed(const std::vector<uint8_t>& file, uint16_t to) {
            constexpr size_t DATA = 8;
            const uint32_t size = rom_u32(file, 0);
            if (file.size() < DATA + 0x18 || rom_u32(file, 4) != 0 || rom_u32(file, DATA) != 0x4D544E58
                || DATA + size > file.size()) {
                return {};
            }
            std::vector<uint8_t> out = file;
            const uint16_t from = rom_u16(out, DATA + 0xA), tracks = rom_u16(out, DATA + 8);
            const uint32_t times = rom_u32(out, DATA + 0x10), values = rom_u32(out, DATA + 0x14);
            if (to < 2 || from < 2 || times > values || values > size || 0x18 + 4 * (size_t)tracks > size) {
                return {};
            }
            const double k = (double)(to - 1) / (from - 1);
            auto scaled = [&](uint16_t t) { return (uint16_t)(int16_t)std::lround((int16_t)t * k); };
            std::vector<bool> time_done((values - times) / 2), value_done((size - values) / 4);
            for (uint32_t t = 0; t < tracks; t++) {
                const size_t track = DATA + rom_u32(out, DATA + 0x18 + 4 * (size_t)t);
                if (track + 16 > DATA + size) {
                    return {};
                }
                const uint16_t kind = rom_u16(out, track + 2), first = rom_u16(out, track + 4);
                const uint16_t frames = rom_u16(out, track + 6), key = rom_u16(out, track + 10);
                const uint16_t value = rom_u16(out, track + 12), keys = rom_u16(out, track + 14);
                const bool hermite = kind >> 8 == HERMITE >> 8, slopes = hermite && keys > 1;
                if ((!hermite && kind != LINEAR) || key + (size_t)keys > time_done.size()
                    || (slopes && value + 3 * (size_t)keys > value_done.size())) {
                    return {};
                }
                const uint16_t start = scaled(first);
                put_u16(&out[track + 4], start);
                put_u16(&out[track + 6], (uint16_t)(scaled((uint16_t)(first + frames - 1)) - start + 1));
                for (uint16_t i = 0; i < keys; i++) {
                    const size_t at = DATA + times + 2 * ((size_t)key + i);
                    if (!time_done[key + i]) {
                        put_u16(&out[at], scaled(rom_u16(out, at)));
                        time_done[key + i] = true;
                    }
                    if (i > 0 && (int16_t)rom_u16(out, at) <= (int16_t)rom_u16(out, at - 2)) {
                        return {};
                    }
                }
                for (size_t v = value; slopes && v < value + 3 * (size_t)keys; v++) {
                    if ((v - value) % 3 == 0 || value_done[v]) {
                        continue;
                    }
                    const size_t at = DATA + values + 4 * v;
                    uint32_t bits = rom_u32(out, at);
                    float slope;
                    memcpy(&slope, &bits, 4);
                    slope = (float)(slope / k);
                    memcpy(&bits, &slope, 4);
                    put_u32(&out[at], bits);
                    value_done[v] = true;
                }
            }
            put_u16(&out[DATA + 0xA], to);
            return out;
        }

        // Daisy's and Waluigi's own win and lose poses, MP3's (its motions 0x2F-0x3A: seven of a win, five of a loss),
        // for the guest's of Peach's and Luigi's that say the same, so she cheers as Daisy and he sulks as Waluigi
        // (#638). MP2 has the twelve in MP3's order. MP1 has eight, 0x38-0x3F, each given the one nearest in what it
        // shows and how it ends (a cheer that ends as it began, one held at its end); its 0x3B, the hop before a
        // party, is neither a win nor a loss and stays.
        struct Pose { uint32_t guest, mp3; };
        constexpr uint32_t FIRST_POSE = 0x2F, POSES = 12;
        constexpr Pose MP2_POSES[] = { { 0x4E, 0x2F }, { 0x4F, 0x30 }, { 0x50, 0x31 }, { 0x51, 0x32 }, { 0x52, 0x33 },
            { 0x53, 0x34 }, { 0x54, 0x35 }, { 0x55, 0x36 }, { 0x56, 0x37 }, { 0x57, 0x38 }, { 0x58, 0x39 }, { 0x59, 0x3A } };
        constexpr Pose MP1_POSES[] = { { 0x38, 0x2F }, { 0x39, 0x33 }, { 0x3A, 0x32 }, { 0x3C, 0x37 }, { 0x3D, 0x39 },
            { 0x3E, 0x3A }, { 0x3F, 0x39 } };

        // MP3's POSES of a guest's, from file `first` of their dir, decoded.
        std::vector<std::vector<uint8_t>> take_poses(std::span<const uint8_t> rom, int dir, int first) {
            std::vector<std::vector<uint8_t>> out;
            for (uint32_t i = 0; i < POSES; i++) {
                out.push_back(uncompressed(file_bytes(rom, MP3_FS, dir, first + (int)i)));
            }
            return out;
        }

        // Each of `map` in the dir copied at `at` (its end the ROM's), as long as the motion it takes the place of: a
        // scene that counts its frames or waits for its end goes on as before. They are made for MP3's models, so they
        // come after what fits Peach's and Luigi's to those (pose_motions, remap_motions, scale_root_motions). MP1
        // knows a Hermite track by 0x23CD, so theirs are made so. How many.
        int own_poses(std::vector<uint8_t>& rom, size_t at, std::span<const Pose> map,
            const std::vector<std::vector<uint8_t>>& poses, const char* game, const char* name) {
            constexpr size_t DATA = 8;
            const size_t end = rom.size();
            int done = 0;
            for (const Pose& pose : map) {
                const size_t start = at + be32(rom, at + 4 + 4 * pose.guest);
                if (pose.mp3 - FIRST_POSE >= poses.size() || start + DATA + 0x18 > end) {
                    continue;
                }
                // Its end is not needed to decode it: its size is.
                const size_t stop = std::min(end, start + DATA + 2 * (size_t)be32(rom, start) + 16);
                const std::vector<uint8_t> theirs =
                    uncompressed(std::vector<uint8_t>(rom.begin() + start, rom.begin() + stop));
                if (theirs.size() < DATA + 0x18 || be32(theirs, DATA) != 0x4D544E58) { // "MTNX"
                    continue;
                }
                std::vector<uint8_t> made = retimed(poses[pose.mp3 - FIRST_POSE], rom_u16(theirs, DATA + 0xA));
                if (made.empty()) {
                    continue;
                }
                for (uint32_t t = 0, tracks = rom_u16(made, DATA + 8); t < tracks; t++) {
                    uint8_t* track = &made[DATA + be32(made, DATA + 0x18 + 4 * t)];
                    if (track[2] == HERMITE >> 8) {
                        put_u16(track + 2, HERMITE);
                    }
                }
                rom.resize((rom.size() + 15) & ~(size_t)15);
                put_be32(rom, at + 4 + 4 * pose.guest, (uint32_t)(rom.size() - at));
                rom.insert(rom.end(), made.begin(), made.end());
                done++;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            fprintf(stderr, "[combined] %s: %s: %d of %zu win and lose poses their own\n", game, name, done, map.size());
            return done;
        }

        // MP3's pictures of its status panels, and of its Boo Repellant at work, for a guest's scenes on a board
        // (mp1-patches/, mp2-patches/): MP3's file, its data decoded (taken on MP3's thread, let go once in the
        // guest's ROM), and the number the guest reads it by, 0 before.
        struct PanelFile { uint32_t mp3 = 0; std::vector<uint8_t> data; uint32_t number = 0; };
        using PanelFiles = std::vector<PanelFile>;
        struct FileRange { uint32_t first, last; };
        constexpr uint32_t PANEL_FACE = 0x130107;        // MP3's first character's, the other seven's after it
        // The digits, COM; the 8 faces, the back, the places, the Star, the coin; the items.
        constexpr FileRange PANEL_FILES[] = { { 0x1300CF, 0x1300CF }, { 0x1300D1, 0x1300D1 }, { PANEL_FACE, 0x130112 },
            { 0x1301A2, 0x1301B0 }, { 0x1301B2, 0x1301B5 } };
        // Party Extras' faces there by this and the look, which is no number of MP3's.
        constexpr uint32_t EXTRA_PANEL_FACE = 0xFF000000;

        // Of the file system at `fs`, each kept by its number there with `mark` over it.
        void take_panel_files(std::span<const uint8_t> rom, std::span<const FileRange> ranges, PanelFiles& out,
            uint32_t fs = MP3_FS, uint32_t mark = 0) {
            for (const FileRange& range : ranges) {
                for (uint32_t file = range.first; file <= range.last; file++) {
                    std::vector<uint8_t> data = uncompressed(file_bytes(rom, fs, (int)(file >> 16), (int)(file & 0xFFFF)));
                    data.erase(data.begin(), data.begin() + std::min<size_t>(8, data.size()));
                    out.push_back({ mark | file, std::move(data) });
                }
            }
        }

        // Each of them added by `add` (its data, to the number the guest reads it by), and let go here.
        template <typename Add> void add_panel_files(PanelFiles& files, const char* game, Add&& add) {
            for (PanelFile& f : files) {
                f.number = f.data.empty() ? 0 : add(f.data);
                if (f.data.empty()) {
                    fprintf(stderr, "[combined] %s: no file 0x%06X for its panels and pictures\n", game, f.mp3);
                }
                f.data = {};
            }
        }

        // Party Extras' faces with MP3's, before add_panel_files.
        void take_extra_panels(PanelFiles& files) {
            for (int look = 0; extra_guests::taken() && look < extra_guests::LOOKS; look++) {
                files.push_back({ EXTRA_PANEL_FACE | (uint32_t)look, extra_guests::box(look) });
            }
        }

        // The number a guest reads MP3's file by; 0 if it has none.
        uint32_t panel_file(const PanelFiles& files, uint32_t mp3) {
            for (const PanelFile& f : files) {
                if (f.mp3 == mp3) {
                    return f.number;
                }
            }
            return 0;
        }

        // Data as a file of a file system, of no compression: its size, 0, the data.
        std::vector<uint8_t> plain_file(const std::vector<uint8_t>& data) {
            std::vector<uint8_t> file(8);
            put_be32(file, 0, (uint32_t)data.size());
            file.insert(file.end(), data.begin(), data.end());
            return file;
        }

        // Dir `number` of the file system at `fs` again at rom's end, `made` (files as a file system holds them: size,
        // compression, data) after its own files, numbered from its count on, and the file system pointing at it.
        // Where it is; 0, and rom left, if there is no such dir or nothing to add.
        size_t extend_dir(std::vector<uint8_t>& rom, uint32_t fs, int number, const std::vector<std::vector<uint8_t>>& made) {
            const auto [start, end] = dir_range(rom, fs, number);
            const uint32_t count = end == 0 ? 0 : be32(rom, start);
            if (made.empty() || end == 0 || start + 4 + 4 * (size_t)count > end) {
                return 0;
            }
            const uint32_t more = 4 * (uint32_t)made.size();
            std::vector<uint8_t> dir(4 + 4 * (size_t)count + more);
            put_be32(dir, 0, count + (uint32_t)made.size());
            for (uint32_t f = 0; f < count; f++) {
                put_be32(dir, 4 + 4 * f, be32(rom, start + 4 + 4 * f) + more);
            }
            dir.insert(dir.end(), rom.begin() + start + 4 + 4 * count, rom.begin() + end);
            for (size_t i = 0; i < made.size(); i++) {
                dir.resize((dir.size() + 15) & ~(size_t)15);
                put_be32(dir, 4 + 4 * (count + i), (uint32_t)dir.size());
                dir.insert(dir.end(), made[i].begin(), made[i].end());
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            const size_t at = rom.size();
            rom.insert(rom.end(), dir.begin(), dir.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
            put_be32(rom, fs + 4 + 4 * number, (uint32_t)(at - fs));
            return at;
        }

        // MP2's ROM as it is loaded: the dir of its own status boxes' faces again after it, with MP3's status panels'
        // pictures as more files (none compressed), the file system pointing at it (mp2-patches/panels.c).
        constexpr int PANEL_DIR = 0x0A;
        PanelFiles panel_files;

        void append_panels(std::vector<uint8_t>& rom) {
            const auto [start, end] = dir_range(rom, MP2_FS, PANEL_DIR);
            const uint32_t count = end == 0 ? 0 : be32(rom, start);
            std::vector<std::vector<uint8_t>> made;
            take_extra_panels(panel_files);
            add_panel_files(panel_files, "MP2", [&](const std::vector<uint8_t>& data) {
                made.push_back(plain_file(data));
                return (uint32_t)PANEL_DIR << 16 | (count + (uint32_t)made.size() - 1);
            });
            const size_t at = extend_dir(rom, MP2_FS, PANEL_DIR, made);
            if (at == 0) {
                fprintf(stderr, "[combined] MP2: no dir 0x%02X for MP3's status panels (a ROM not the US one?)\n", PANEL_DIR);
                for (PanelFile& f : panel_files) {
                    f.number = 0;
                }
                return;
            }
            fprintf(stderr, "[combined] MP2: dir 0x%02X at ROM 0x%zX with MP3's status panels\n", PANEL_DIR, at);
        }

        // The left half of MP3's Game Guy space's picture, 16x32 in RGBA32, for a guest board's (combined_game_guy_picture).
        constexpr size_t GAME_GUY_BYTES = 16 * 32 * 4;
        std::vector<uint8_t> game_guy_face;
        void take_game_guy(std::span<const uint8_t> rom) {
            game_guy_face = uncompressed(file_bytes(rom, MP3_FS, 0x13, 0x021A));
            // the picture's 16 bytes of size and kind, and what uncompressed keeps of the file's before them
            game_guy_face.erase(game_guy_face.begin(),
                game_guy_face.end() - (ptrdiff_t)std::min(GAME_GUY_BYTES, game_guy_face.size()));
        }

        // On MP3's thread, MP3's ROM in place: their files, as MP3 has them, and its panels' pictures.
        void take_mp3_files() {
            const std::span<const uint8_t> rom = recomp::get_rom();
            extra_guests::take(rom);
            take_game_guy(rom);
            panel_files.clear();
            take_panel_files(rom, PANEL_FILES, panel_files);
            for (Guest& g : guests) {
                g.bytes.clear();
                for (const File& f : g.files) {
                    g.bytes.push_back(file_bytes(rom, MP3_FS, g.mp3_dir, f.mp3));
                }
                g.poses = take_poses(rom, g.mp3_dir, g.first_pose);
            }
        }

        // MP1's and MP2's minigames that put a player's head on something else (Tug o' War's and Bash 'n' Cash's
        // Bowser suit, Slot Car Derby's car, Bowl Over's pin, and more, in their overlays and the rules' demos) find it
        // in the player's model by its object's name, the one the player's character has: from a table of the six by
        // character, or by dir, or a name in each of a row's, a 16-bit sum of its letters compared (MP1's
        // func_8001CD00). Daisy's model names her head as Peach's does and Waluigi's as MP2's Luigi's, so in another
        // character's slot the head is not found: the thing keeps its own (Tug o' War's suit Mario's). So each slot has
        // a dir of its own for a guest, the guest's dir with the models' head named as that slot's character's.
        constexpr int SLOTS = 6; // Mario, Luigi, Peach, Yoshi, Wario, DK
        constexpr int MP2_SLOT_DIRS[SLOTS] = { 2, 3, 7, 4, 5, 6 }; // Mario's to DK's (the table at 0x800CD43C)
        using Heads = const char* const[SLOTS];
        constexpr Heads MP1_HEADS = { "atama_2", "Luigi1-atama_2", "C002_000b-bmerge10_1", "c003_000-head_1",
            "Luigi1-atama_1", "c005_000-bmerge1" };
        constexpr Heads MP2_HEADS = { "atama_2", "c001_000-atama_2", "C002_000b-bmerge10_1", "c003_000-head_1",
            "Luigi1-atama_1", "c005_000-bmerge1" };

        // A model in a file of no compression (its size, 0, FORM "HBIN") with its object name `from` made `to`, in
        // its STRG chunk, the last one (a u16 count, a byte the length of each, the names one after another). Empty if
        // it has no `from`, or has a `to` already.
        std::vector<uint8_t> renamed(const std::vector<uint8_t>& file, const std::string& from, const std::string& to) {
            if (file.size() < 20 || be32(file, 4) != 0 || memcmp(&file[8], "FORM", 4) != 0
                || memcmp(&file[16], "HBIN", 4) != 0 || to.empty() || to.size() > 0xFF) {
                return {};
            }
            for (size_t at = 20; at + 8 <= file.size();) {
                const uint32_t size = be32(file, at + 4);
                const size_t next = at + 8 + size + (size & 1);
                if (at + 8 + size > file.size()) {
                    return {};
                }
                if (memcmp(&file[at], "STRG", 4) != 0) {
                    at = next;
                    continue;
                }
                if (next < file.size() || size < 2) { // not the last chunk: moving what follows is not done here
                    return {};
                }
                const uint8_t* data = &file[at + 8];
                const size_t count = (size_t)data[0] << 8 | data[1];
                std::vector<std::string> names;
                size_t p = 2 + count;
                for (size_t i = 0; i < count && p <= size; i++) {
                    names.emplace_back((const char*)data + p, std::min<size_t>(data[2 + i], size - p));
                    p += data[2 + i];
                }
                if (p > size || std::find(names.begin(), names.end(), to) != names.end()) {
                    return {};
                }
                const auto name = std::find(names.begin(), names.end(), from);
                if (name == names.end()) {
                    return {};
                }
                *name = to;
                std::vector<uint8_t> strg{ data[0], data[1] };
                for (const std::string& n : names) {
                    strg.push_back((uint8_t)n.size());
                }
                for (const std::string& n : names) {
                    strg.insert(strg.end(), n.begin(), n.end());
                }
                strg.insert(strg.end(), data + p, data + size); // whatever follows the names, kept
                std::vector<uint8_t> out(file.begin(), file.begin() + at + 4);
                out.resize(at + 8 + strg.size() + (strg.size() & 1));
                put_be32(out, at + 4, (uint32_t)strg.size());
                std::copy(strg.begin(), strg.end(), out.begin() + at + 8);
                put_be32(out, 0, (uint32_t)(out.size() - 8));
                put_be32(out, 12, (uint32_t)(out.size() - 16));
                return out;
            }
            return {};
        }

        // A model's object names, as renamed reads them (a file of no compression, its STRG chunk); none if it is not
        // one.
        std::vector<std::string> object_names(const std::vector<uint8_t>& file) {
            std::vector<std::string> names;
            if (file.size() < 20 || be32(file, 4) != 0 || memcmp(&file[8], "FORM", 4) != 0) {
                return names;
            }
            for (size_t at = 20; at + 8 <= file.size();) {
                const uint32_t size = be32(file, at + 4);
                if (at + 8 + size > file.size()) {
                    break;
                }
                if (memcmp(&file[at], "STRG", 4) == 0 && size >= 2) {
                    const uint8_t* data = &file[at + 8];
                    const size_t count = (size_t)data[0] << 8 | data[1];
                    for (size_t i = 0, p = 2 + count; i < count && 2 + i < size && p + data[2 + i] <= size; i++) {
                        names.emplace_back((const char*)data + p, data[2 + i]);
                        p += data[2 + i];
                    }
                    return names;
                }
                at += 8 + size + (size & 1);
            }
            return names;
        }

        // A model's body: the object its root group is named for ("Root_<body>_group", one of its objects). Empty if
        // it has none.
        std::string body_name(const std::vector<uint8_t>& file) {
            const std::vector<std::string> names = object_names(file);
            static const std::string ROOT = "Root_", GROUP = "_group";
            for (const std::string& n : names) {
                if (n.size() > ROOT.size() + GROUP.size() && n.starts_with(ROOT) && n.ends_with(GROUP)) {
                    std::string body = n.substr(ROOT.size(), n.size() - ROOT.size() - GROUP.size());
                    return std::find(names.begin(), names.end(), body) != names.end() ? body : std::string();
                }
            }
            return {};
        }

        // The body's name each slot's character's model has, by the dir's file of the model; empty if not known. MP1's
        // Grab Bag hangs each player's bag on the low model's body, found by its name as the head is (above): with no
        // such name the bag's object is -1, and the bag is drawn by a matrix read from before the model's objects
        // (MP1's func_800247FC, at a model flagged 0x4000), a null one with a guest's model, a crash.
        using Bodies = std::function<std::string(int slot, uint32_t file)>;

        // A guest's model (`model`, decoded, for the dir's file `file`) with slot `s`'s names, as slot_dirs says: its head
        // (`head`) as `heads` has the slot's, its body `body` where that isn't empty, and its face textures with a
        // `face`. Empty if it has them all already, or none could be named.
        std::vector<uint8_t> named_for_slot(const std::vector<uint8_t>& model, int s, const char* head, const Heads& heads,
            const std::string& body, const char* face, const char* name, uint32_t file) {
            std::vector<uint8_t> named;
            auto rename = [&](const std::string& from, const std::string& as, const char* what) {
                if (from == as || as.empty()) {
                    return;
                }
                std::vector<uint8_t> out = renamed(named.empty() ? model : named, from, as);
                if (out.empty()) {
                    fprintf(stderr, "[combined] %s's model in dir file 0x%X has no %s %s to name %s: in"
                        " that slot a minigame may not find it\n", name, file, what,
                        from.empty() ? "(none)" : from.c_str(), as.c_str());
                    return;
                }
                named = std::move(out);
            };
            rename(head, heads[s], "head");
            rename(body.empty() ? std::string() : body_name(model), body, "body");
            if (face) { // a model has one of the two, or both
                const std::vector<std::string> names = object_names(named.empty() ? model : named);
                for (const char* level : { "l", "n" }) {
                    const std::string from = std::string(face) + level + "_0_DEF";
                    if (std::find(names.begin(), names.end(), from) != names.end()) {
                        rename(from, "c00" + std::to_string(s) + level + "_0_DEF", "face");
                    }
                }
            }
            return named;
        }

        // A guest's dir in a ROM being made, at `at` (its file table there, its files after it), with room for SLOTS
        // tables of as many files at `tables`, before it: each slot's table the dir's, but for `models` (the dir's
        // files of the guest's models, decoded), which are after the ROM with the head (`head`) named as `heads` has
        // the slot's, and its body as `bodies` has it. A model several files share is stored once a slot. `dirs` the
        // tables, from the file system's start `fs`.
        //
        // With a `face` (MP2's), the model's face textures are named as the slot character's too: `<face>l_0_DEF` and
        // `<face>n_0_DEF` become c00<slot>l_0_DEF and c00<slot>n_0_DEF. MP2 puts a face picture on a player's model by
        // that name (func_80025384, from the table at 0x800C9D64, by the model's level and the character: c00Xn_0_DEF
        // for the low model, c00Xl_0_DEF for the others), as Destruction Duet's end does, and Chance Time and more.
        // MP3 names a guest's faces c300 (Waluigi) and c301 (Daisy), so with a guest's model the lookup found nothing,
        // and with its -1 func_8003E4F4 set a bit in the byte before the texture table: the heap block's next pointer,
        // a crash at the next allocation.
        void slot_dirs(std::vector<uint8_t>& rom, uint32_t fs, size_t tables, size_t at,
            const std::vector<std::pair<uint32_t, const std::vector<uint8_t>*>>& models, const char* head,
            const Heads& heads, uint32_t (&dirs)[SLOTS], const char* name, const Bodies& bodies = {},
            const char* face = nullptr) {
            const uint32_t count = be32(rom, at);
            const size_t table_size = (4 + 4 * (size_t)count + 15) & ~(size_t)15;
            for (int s = 0; s < SLOTS; s++) {
                const size_t table = tables + s * table_size;
                put_be32(rom, table, count);
                for (uint32_t f = 0; f < count; f++) {
                    put_be32(rom, table + 4 + 4 * f, (uint32_t)(at + be32(rom, at + 4 + 4 * f) - table));
                }
                dirs[s] = (uint32_t)(table - fs);
                struct Stored { const std::vector<uint8_t>* model; std::string body; uint32_t offset; };
                std::vector<Stored> stored;
                for (const auto& [file, model] : models) {
                    const std::string to = bodies ? bodies(s, file) : std::string();
                    auto same = std::find_if(stored.begin(), stored.end(),
                        [&](const Stored& m) { return m.model == model && m.body == to; });
                    if (same == stored.end()) {
                        const std::vector<uint8_t> named = named_for_slot(*model, s, head, heads, to, face, name, file);
                        if (named.empty()) {
                            continue;
                        }
                        rom.resize((rom.size() + 15) & ~(size_t)15);
                        same = stored.insert(stored.end(), { model, to, (uint32_t)(rom.size() - table) });
                        rom.insert(rom.end(), named.begin(), named.end());
                    }
                    put_be32(rom, table + 4 + 4 * file, same->offset);
                }
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
        }

        // Guest `g`'s costume for MP2's file `file` (0xD4 to 0xDD: a low and a high model for each of its five costume
        // boards): `model`, their MP3 model of that level, in `rom`'s MP2 costume, which MP2 (its file system at `fs`)
        // has for the character whose motions they play, Luigi or Peach (src/costumes.cpp). Both are files as
        // uncompressed gives them. Empty if it can't be made.
        std::vector<uint8_t> costume(std::span<const uint8_t> rom, uint32_t fs, const Guest& g,
            const std::vector<uint8_t>& model, int file) {
            const std::vector<uint8_t> made = combined_costume(::decoded(model),
                ::decoded(uncompressed(file_bytes(rom, fs, g.source_dir, file))), (int)(&g - guests), (file - 0xD4) / 2);
            return made.empty() ? made : plain_file(made);
        }

        // The model `model` of MP3's character `character` in outfit `outfit` (src/costumes.cpp's combined_outfit), and
        // a picture for their face in it. Files as uncompressed gives them. Empty if it can't be made, or, for a
        // picture, if the outfit changes nothing on it.
        std::vector<uint8_t> outfit_model(const std::vector<uint8_t>& model, int character, int outfit) {
            const std::vector<uint8_t> made = combined_outfit(::decoded(model), character, outfit);
            return made.empty() ? made : plain_file(made);
        }
        std::vector<uint8_t> outfit_face(const std::vector<uint8_t>& picture, int character, int outfit) {
            const std::vector<uint8_t> made = combined_outfit_face(::decoded(picture), character, outfit);
            return made.empty() ? made : plain_file(made);
        }
        // The six's own models the outfits are made from, MP2's: the low one and the high one, as a costume has them.
        constexpr int OWN_MODELS[2] = { 0xD3, 0xD1 };

        // `file` at the end of `rom`, its start and the end on 16 bytes: where it is.
        uint32_t append_file(std::vector<uint8_t>& rom, const std::vector<uint8_t>& file) {
            rom.resize((rom.size() + 15) & ~(size_t)15);
            const uint32_t at = (uint32_t)rom.size();
            rom.insert(rom.end(), file.begin(), file.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
            return at;
        }

        // Every costume's models in MP3's own image of the ROMs, for the board view's pieces (combined_board_costume) and
        // MP3's scenes (party_costumes::append_mp3): MP2's own of its six are in its file system at `fs` already; the
        // two guests' and the outfits' are made, in the dir of the character in MP2 (the guests' the costumes' owner's)
        // again at the image's end, after its own files.
        CombinedCostumeFiles board_costumes(std::vector<uint8_t>& rom, uint32_t fs) {
            const auto started = std::chrono::steady_clock::now();
            const size_t before = rom.size();
            CombinedCostumeFiles numbers{};
            // In the dirs' order: dir_range ends a dir at the next one's start, which must not have moved yet.
            for (const int s : { 0, 1, 3, 4, 5, 2 }) {
                const int dir = MP2_SLOT_DIRS[s];
                const auto [start, end] = dir_range(rom, fs, dir);
                if (end == 0) {
                    continue;
                }
                const uint32_t count = be32(rom, start);
                std::vector<std::vector<uint8_t>> made;
                std::vector<uint32_t*> places;
                auto add = [&](std::vector<uint8_t>&& file, uint32_t& number) {
                    if (!file.empty()) {
                        made.push_back(std::move(file));
                        places.push_back(&number);
                    }
                };
                for (int i = 0; i < 2 * COMBINED_MP2_COSTUMES; i++) {
                    numbers[s][i] = (uint32_t)dir << 16 | (0xD4 + i);
                }
                for (int level = 0; level < 2; level++) {
                    const std::vector<uint8_t> own = uncompressed(file_bytes(rom, fs, dir, OWN_MODELS[level]));
                    for (int o = 0; o < COMBINED_OUTFITS; o++) {
                        add(outfit_model(own, s, o), numbers[s][2 * (COMBINED_MP2_COSTUMES + o) + level]);
                    }
                }
                for (const Guest& g : guests) {
                    if (g.source_dir != dir) {
                        continue;
                    }
                    for (int level = 0; level < 2; level++) {
                        const auto own = std::find_if(g.files.begin(), g.files.end(),
                            [&](const File& f) { return f.mp2 == OWN_MODELS[level]; });
                        const std::vector<uint8_t> model = uncompressed(file_bytes(rom, MP3_FS, g.mp3_dir, own->mp3));
                        for (int i = 0; i < COMBINED_COSTUMES; i++) {
                            add(i < COMBINED_MP2_COSTUMES ? costume(rom, fs, g, model, 0xD4 + 2 * i + level)
                                : outfit_model(model, g.mp3_character, i - COMBINED_MP2_COSTUMES),
                                numbers[g.mp3_character][2 * i + level]);
                        }
                    }
                }
                if (extend_dir(rom, fs, dir, made) == 0) {
                    continue;
                }
                for (size_t i = 0; i < places.size(); i++) {
                    *places[i] = (uint32_t)dir << 16 | (count + (uint32_t)i);
                }
            }
            for (size_t c = 0; c < numbers.size(); c++) { // a costume is both its models
                for (int i = 0; i < COMBINED_COSTUMES; i++) {
                    if (numbers[c][2 * i] == 0 || numbers[c][2 * i + 1] == 0) {
                        fprintf(stderr, "[combined] boards: no costume %d for MP3's character %zu: MP3's model there\n", i, c);
                        numbers[c][2 * i] = numbers[c][2 * i + 1] = 0;
                    }
                }
            }
            fprintf(stderr, "[combined] boards: the costumes and outfits made, 0x%zX bytes, in %.0f ms\n",
                rom.size() - before,
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count());
            return numbers;
        }

        // MP2's ROM as it is loaded: their dirs after it.
        void append_dirs(std::vector<uint8_t>& rom) {
            // For a test, what is theirs (COMBINED_GUEST_DIRS): 0 nothing, 1 the pictures, 2 the models, 3 both.
            const int what = (int)env_or("COMBINED_GUEST_DIRS", 3);
            // Each slot's character's body in its own high, medium and low models (0xD1-0xD3), read before the ROM
            // grows: MP2's Grab Bag hangs a player's bag on it by name (A bag on the body, docs/characters.md). The
            // costumes (0xD4-0xDD, a low and a high model each) have the low and the high model's, as they stand in for
            // those in a costume board's party (party_costumes).
            std::string bodies[SLOTS][3];
            for (int s = 0; s < SLOTS; s++) {
                for (int i = 0; i < 3; i++) {
                    bodies[s][i] = body_name(uncompressed(file_bytes(rom, MP2_FS, MP2_SLOT_DIRS[s], 0xD1 + i)));
                }
            }
            const Bodies body = [&](int slot, uint32_t file) {
                return file >= 0xD1 && file <= 0xD3 ? bodies[slot][file - 0xD1]
                    : file >= 0xD4 && file <= 0xDD ? bodies[slot][(file & 1) != 0 ? 0 : 2] : std::string();
            };
            for (Guest& g : guests) {
                std::fill(std::begin(g.dirs), std::end(g.dirs), 0);
                if ((what & 3) == 0) {
                    continue;
                }
                const auto [source, source_end] = dir_range(rom, MP2_FS, g.source_dir);
                bool whole = source_end != 0 && be32(rom, source) == DIR_FILES && g.bytes.size() == g.files.size();
                for (const auto& bytes : g.bytes) {
                    whole = whole && !bytes.empty();
                }
                if (!whole) {
                    fprintf(stderr, "[combined] MP2: no dir for %s (a ROM not the US one?): the stand-in plays as itself\n",
                        g.name);
                    continue;
                }
                const std::vector<uint8_t> copy(rom.begin() + source, rom.begin() + source_end);
                rom.resize((rom.size() + 15) & ~(size_t)15);
                const size_t tables = rom.size();
                rom.resize(tables + SLOTS * ((4 + 4 * DIR_FILES + 15) & ~15u));
                const size_t at = rom.size();
                rom.insert(rom.end(), copy.begin(), copy.end());
                if (what & 2) { // its motions, 0-0xD0, on their model
                    const std::vector<uint8_t> model = uncompressed(g.bytes[0]);
                    pose_motions(rom, at, 0xD1, model, rest_model(rom, MP2_FS, g.source_dir, 0xD1), 6, "MP2", g.name);
                    scale_root_motions(rom, at, 0xD1, model, "MP2", g.name);
                    fit_figure_motions(rom, at, 0xD1, g.figure, "MP2", g.name);
                    own_poses(rom, at, MP2_POSES, g.poses, "MP2", g.name);
                }
                std::vector<std::vector<uint8_t>> decoded(g.files.size());
                std::vector<std::pair<uint32_t, const std::vector<uint8_t>*>> models;
                for (size_t i = 0; i < g.files.size(); i++) {
                    const bool model = g.files[i].mp2 < 0xDE;
                    if ((what & (model ? 2 : 1)) == 0) {
                        continue;
                    }
                    rom.resize((rom.size() + 15) & ~(size_t)15);
                    put_be32(rom, at + 4 + 4 * g.files[i].mp2, (uint32_t)(rom.size() - at));
                    std::vector<uint8_t> file = g.bytes[i];
                    as_mp2_compression(file);
                    if (model) { // one decoded copy of each MP3 file, which several of MP2's share
                        size_t first = 0;
                        while (g.files[first].mp3 != g.files[i].mp3) {
                            first++;
                        }
                        if (first == i) {
                            decoded[i] = uncompressed(g.bytes[i]);
                        }
                        else if (g.files[i].mp2 >= 0xD4) { // the board costumes, for MP2's own scenes of its boards
                            decoded[i] = costume(rom, MP2_FS, g, decoded[first], g.files[i].mp2);
                            if (!decoded[i].empty()) {
                                file = decoded[i];
                                first = i;
                            }
                            else {
                                fprintf(stderr, "[combined] MP2: no costume 0x%02X for %s: MP3's model\n",
                                    g.files[i].mp2, g.name);
                            }
                        }
                        models.push_back({ g.files[i].mp2, &decoded[first] });
                    }
                    rom.insert(rom.end(), file.begin(), file.end());
                }
                slot_dirs(rom, MP2_FS, tables, at, models, g.head, MP2_HEADS, g.dirs, g.name, body, g.face);
                for (int i = 0; i < 2 * COMBINED_OUTFITS && (what & 2); i++) {
                    const uint32_t file = OWN_MODELS[i & 1];
                    const auto own = std::find_if(models.begin(), models.end(), [&](const auto& m) { return m.first == file; });
                    const std::vector<uint8_t> model = outfit_model(*own->second, g.mp3_character, i / 2);
                    for (int s = 0; s < SLOTS && !model.empty(); s++) {
                        const std::vector<uint8_t> named =
                            named_for_slot(model, s, g.head, MP2_HEADS, body(s, file), g.face, g.name, file);
                        g.outfits[s][i] = append_file(rom, named.empty() ? model : named);
                    }
                }
                g.bytes.clear();
                g.poses.clear();
                fprintf(stderr, "[combined] MP2: %s's dirs at ROM 0x%zX, 0x%zX bytes\n", g.name, tables,
                    rom.size() - tables);
            }
        }

        // Party Extras' characters (src/extra_guests.h). MP3 plays one as Mario, Luigi, Waluigi or Wario, whose slot it
        // has here too (Waluigi's stand-in's, if as him), so any slot can be any of them. Their dirs are made as
        // the ROM is loaded, for every look in every slot: the movements Mario has made over for their body, which the
        // slots share, and their model with the slot's names in it (slot_dirs). `files` a character's dir's count, of
        // which `motions` are movements; `mario` Mario's dir, `model` his model there. `rest` puts the others: it is
        // given a look, a slot and a call that has a file of the dir be the one at a place in the ROM. `dirs` as
        // slot_dirs'.
        using ExtraDirs = uint32_t[extra_guests::LOOKS][SLOTS];
        using PutFile = std::function<void(uint32_t file, uint32_t at)>;
        void append_extras(std::vector<uint8_t>& rom, uint32_t fs, extra_guests::Game game, uint32_t files,
            uint32_t motions, int mario, int model, const std::function<void(int look, int slot, const PutFile&)>& rest,
            ExtraDirs& dirs) {
            const auto started = std::chrono::steady_clock::now();
            const char* const game_name = game == extra_guests::Game::MP1 ? "MP1" : "MP2";
            for (auto& slots : dirs) {
                std::fill(std::begin(slots), std::end(slots), 0);
            }
            const auto [dir, dir_end] = dir_range(rom, fs, mario);
            if (dir_end == 0 || be32(rom, dir) != files || !extra_guests::taken()) {
                fprintf(stderr, "[combined] %s: no dirs for Party Extras' characters (a ROM not the US one?): the one each"
                    " plays as is seen\n", game_name);
                return;
            }
            auto data = [&](uint32_t file) { return ::decoded(uncompressed(file_bytes(rom, fs, mario, (int)file))); };
            std::vector<std::vector<uint8_t>> theirs;
            for (uint32_t f = 0; f < motions; f++) {
                theirs.push_back(data(f));
            }
            const std::vector<uint8_t> his = data((uint32_t)model);
            rom.resize((rom.size() + 15) & ~(size_t)15);
            const size_t tables = rom.size(), table_size = (4 + 4 * (size_t)files + 15) & ~(size_t)15;
            rom.resize(tables + extra_guests::LOOKS * SLOTS * table_size);
            std::vector<uint32_t> made[extra_guests::BODIES]; // each movement's place in the ROM
            int failed = 0;
            for (int body = 0; body < extra_guests::BODIES; body++) {
                auto moves = extra_guests::movements(game, his, theirs, body);
                // At the drum of MP1's Mario Bandstand and MP2's Toad Bandstand.
                static constexpr uint32_t DRUMMING[2][3] = { { 0x8B, 0x8C, 0x91 }, { 0xA6, 0xA7, 0xA8 } };
                for (const uint32_t f : DRUMMING[game == extra_guests::Game::MP2]) {
                    if (f < motions) {
                        moves[f] = extra_guests::movements(game, his, { theirs[f] }, body, true)[0];
                    }
                }
                for (uint32_t f = 0; f < motions; f++) {
                    failed += moves[f].empty();
                    made[body].push_back(append_file(rom, plain_file(moves[f].empty() ? theirs[f] : moves[f])));
                }
            }
            for (int look = 0; look < extra_guests::LOOKS; look++) {
                for (int s = 0; s < SLOTS; s++) {
                    const size_t table = tables + (look * SLOTS + s) * table_size;
                    put_be32(rom, table, files);
                    const PutFile put = [&](uint32_t file, uint32_t at) {
                        put_be32(rom, table + 4 + 4 * file, (uint32_t)(at - table));
                    };
                    for (uint32_t f = 0; f < motions; f++) {
                        put(f, made[extra_guests::body_of(look)][f]);
                    }
                    rest(look, s, put);
                    dirs[look][s] = (uint32_t)(table - fs);
                }
            }
            fprintf(stderr, "[combined] %s: Party Extras' characters' dirs at ROM 0x%zX, 0x%zX bytes, in %.0f ms, %d"
                " movements not made\n", game_name, tables, rom.size() - tables,
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count(), failed);
        }

        ExtraDirs extra_dirs{};
        // MP2's: their one model at each of its levels, the faces' texture named as the level's (slot_dirs), and in the
        // costumes too, which they have none of; and their face for the face pictures, 0xDE to 0xEB, the last the one
        // that speaks, as in MP3's own dirs.
        void append_extra_dirs(std::vector<uint8_t>& rom) {
            std::string bodies[SLOTS][3];
            for (int s = 0; s < SLOTS; s++) {
                for (int i = 0; i < 3; i++) {
                    bodies[s][i] = body_name(uncompressed(file_bytes(rom, MP2_FS, MP2_SLOT_DIRS[s], 0xD1 + i)));
                }
            }
            const std::vector<uint8_t> mario = ::decoded(uncompressed(file_bytes(rom, MP2_FS, MP2_SLOT_DIRS[0], 0xD3)));
            uint32_t faces[extra_guests::LOOKS][2]{};
            append_extras(rom, MP2_FS, extra_guests::Game::MP2, DIR_FILES, 0xD1, MP2_SLOT_DIRS[0], 0xD3,
                [&](int look, int s, const PutFile& put) {
                    uint32_t models[3];
                    for (int i = 0; i < 3; i++) {
                        models[i] = i == 1 && bodies[s][1] == bodies[s][0] ? models[0]
                            : append_file(rom, plain_file(extra_guests::standing_model(
                                extra_guests::Game::MP2, mario, look, MP2_HEADS[s], bodies[s][i],
                                "c00" + std::to_string(s) + (i == 2 ? "n" : "l") + "_0_DEF")));
                        put(0xD1 + i, models[i]);
                    }
                    for (uint32_t f = 0xD4; f <= 0xDD; f++) {
                        put(f, models[(f & 1) != 0 ? 0 : 2]);
                    }
                    for (int i = 0; i < 2 && faces[look][i] == 0; i++) {
                        faces[look][i] = append_file(rom, plain_file(extra_guests::face(look, i == 1)));
                    }
                    for (uint32_t f = 0xDE; f <= 0xEB; f++) {
                        put(f, faces[look][f == 0xEB]);
                    }
                }, extra_dirs);
        }

        // DataDirInit keeps the last dir's file table (FS_FILES) and its address (FS_DIR), and DataInfoRead reads a
        // file by them alone: so when the dir moved (from, to) is the one kept, the kept table is made the
        // new dir's, as it would have read it (the two have the same count of files). Another dir's kept stays.
        void move_file_table(uint8_t* rdram, uint32_t from, uint32_t to) {
            const uint32_t base = (uint32_t)MEM_W(0, DATA_ROM_ADDR);
            if ((uint32_t)MEM_W(0, DATA_FILE_ROM_ADDR) != base + from || mp2_rom == nullptr) {
                return;
            }
            const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
            const uint32_t count = (uint32_t)MEM_W(0, FS_FILE_MAX);
            const gpr files = (gpr)(int32_t)MEM_W(0, mp2::FS_FILES);
            if (count != be32(rom, MP2_FS + to)) {
                return;
            }
            for (uint32_t i = 0; i < count; i++) {
                MEM_W(4 * i, files) = (int32_t)be32(rom, MP2_FS + to + 4 + 4 * i);
            }
            MEM_W(0, DATA_FILE_ROM_ADDR) = (int32_t)(base + to);
        }

        struct Dressed { int dir; uint32_t entry; uint32_t guest; uint32_t scale; gpr row; };
        std::vector<Dressed> dressed;

        // MP2's character `slot`'s dir the one at `guest`, `name`'s, at MP3's scale.
        void dress_dir(uint8_t* rdram, int slot, uint32_t guest, const char* name) {
            const gpr row = CHARACTER_TABLE + slot * ROW_SIZE;
            const int dir = (int)((uint32_t)MEM_W(0, row) >> 16);
            const gpr table = (gpr)(int32_t)MEM_W(0, DATA_DIR_TBL);
            const uint32_t entry = (uint32_t)MEM_W(dir * 4, table);
            dressed.push_back({ dir, entry, guest, (uint32_t)MEM_W(SCALE, row), row });
            MEM_W(dir * 4, table) = guest;
            MEM_W(SCALE, row) = ONE;
            move_file_table(rdram, entry, guest);
            fprintf(stderr, "[combined] MP2's character %d (dir %d) is %s for this minigame\n", slot, dir, name);
        }

        // MP2's character `slot` played by Party Extras' `look` (mp3_extra::Extra), -1 none: after dress, where it is also
        // a stand-in, as the last one is undone first.
        void dress_extra(uint8_t* rdram, int slot, int look) {
            if (slot >= 0 && slot < SLOTS && look >= 0 && look < extra_guests::LOOKS && extra_dirs[look][slot] != 0) {
                dress_dir(rdram, slot, extra_dirs[look][slot], extra_guests::name(look));
            }
        }

        // MP2's character `stand_in` played by MP3's `character`: Daisy's or Waluigi's things for its dir.
        void dress(uint8_t* rdram, int stand_in, int character) {
            for (const Guest& g : guests) {
                if (g.mp3_character != character || stand_in < 0 || stand_in >= SLOTS || g.dirs[stand_in] == 0) {
                    continue;
                }
                dress_dir(rdram, stand_in, g.dirs[stand_in], g.name);
            }
        }

        void undress(uint8_t* rdram) {
            const gpr table = (gpr)(int32_t)MEM_W(0, DATA_DIR_TBL);
            for (auto d = dressed.rbegin(); d != dressed.rend(); ++d) {
                MEM_W(d->dir * 4, table) = d->entry;
                MEM_W(SCALE, d->row) = d->scale;
                move_file_table(rdram, d->guest, d->entry);
            }
            dressed.clear();
        }
    }

    // MP3's Mini-Game Room from Party Mode, whose character select has the outfits and the new characters a party's has
    // (mp3-patches/select_bar.c). Not Story Mode's, where player 1 is the story's character.
    namespace mp3_room {
        constexpr gpr PARTY_MODE = addr(0x800B23B0); // u8, func_800465D0's: 1 in Party Mode, 0 in Story Mode
        constexpr gpr SETUP_FOR = addr(0x8011A938);  // s16, msetup's: what the character select is for, 5 this room

        // Whether MP3's scene `to` is the room's: its character select (once that runs), the room itself, or one gone to
        // from there, which has the room in its history with no board after it.
        bool scene(uint8_t* rdram, int32_t to) {
            if (MEM_B(0, PARTY_MODE) != 1) {
                return false;
            }
            if (to == mp3::PARTY_SETUP) {
                return MEM_H(0, SETUP_FOR) == 5;
            }
            if (to == mp3::MGENTER || to == mp3::MGMODE) {
                return true;
            }
            if (!mp3::around_minigame(to)) {
                return false;
            }
            for (int i = std::min<int>((int16_t)MEM_H(0, mp3::OMOVLHISIDX), 11); i >= 0; i--) {
                const int32_t was = (int32_t)MEM_W(i * mp3::OMOVLHIS_SIZE, mp3::OMOVLHIS);
                if (was == mp3::MGMODE || (was >= mp3::BOARDCALL && was <= 0x4D)) {
                    return was == mp3::MGMODE;
                }
            }
            return false;
        }
    }

    // The characters' costumes of five of MP2's boards (Western, Pirate, Horror, Space and Mystery Land, 0 to 4 here, in
    // MP2's own order), worn by a party on one of those boards, or on one of MP1's or MP3's that have one of them too
    // (src/boards.cpp, board_costume and own_board_costume): on MP1's and MP3's boards in their own scenes always, as
    // MP2's own scenes have them on its boards, and in every minigame with Costumes in Minigames On (docs/boards.md,
    // Board costumes). A costume is a low and a high model in the character's MP2 dir, 0xD4 to 0xDD, with the skeleton,
    // the object names and the faces' texture names of the character's own models there and in MP3, so any scene that
    // plays motions on the one plays them on the other. While such a party's scene runs, the character's models are the
    // costume's in the dir's file table: the high and medium ones the high costume (the medium's face textures have the
    // high one's names), the low one the low costume.
    //
    // After them, 5 to 9, come the coin bank's outfits themed on a board: each character's own models in other colours
    // (src/costumes.cpp's combined_outfit), made as the ROMs are loaded, after them, worn in the same way. Yoshi's skin
    // and DK's fur are on the pictures the games put on their faces too, so those of their dirs are the outfit's as well.
    namespace party_costumes {
        constexpr int MP2_COSTUMES = COMBINED_MP2_COSTUMES, OUTFITS = COMBINED_OUTFITS, COSTUMES = COMBINED_COSTUMES;
        constexpr int CHARACTERS = 8;
        constexpr int FIRST = 0xD4; // MP2's file of costume 0's low model; its high one next, then costume 1's
        // MP2's Wario's Mystery Land high model, alone of the sixty, names his head another way (Luigi1-atama1), and
        // scenes find a head by its name: a copy with the name of his others.
        constexpr int WARIO = 4, MYSTERY = 4, WARIO_DIR = 5;
        constexpr int YOSHI = 3, DK = 5; // whose faces the outfits change too

        // For a test, COMBINED_PARTY_COSTUMES is the setting (below) 0 off or 1 on, or 10 + a costume worn in every
        // scene, whatever the board or none.
        int tested() {
            static const int is = (int)env_or("COMBINED_PARTY_COSTUMES", -1);
            return is;
        }
        bool forced() { return tested() >= 10 && tested() < 10 + COSTUMES; }

        // Costumes in Minigames in Game Options (src/settings.cpp).
        bool on() {
            return tested() < 0 ? combined_minigame_costumes_on() : tested() != 0;
        }

        // What MP3's character `character` wears in the party, by the board MP3 plays (in MP3's RDRAM), whatever the
        // setting; -1 none. Each has their own bought one, or the board's, the same for all.
        int of_board(uint8_t* rdram, int character) {
            return forced() ? tested() - 10 : combined_boards_costume(rdram, character);
        }
        // And in a minigame, by the setting too.
        int of_party(uint8_t* rdram, int character) {
            return on() ? of_board(rdram, character) : -1;
        }
        // And in the Mini-Game Room, which has no board: what they have bought, in a minigame (`game`) by the setting.
        int of_room(int character, bool game) {
            return game && !on() ? -1 : forced() ? tested() - 10 : combined_boards_bought_costume(character);
        }
        // And in a guest's minigame `id` (`game` 1 MP1, 2 MP2), a party's or the Mini-Game Room's (`room`): none, from its
        // explanation on, where a costume doesn't work (docs/boards.md, The costumes in the party's minigames):
        // - Bobsled Run's players push the sled as their own models and ride it as seated models of the minigame's own, so
        //   a costume would come off halfway (issue 604);
        // - Slot Car Derby's players are only a head, their own model's, on a car, and from its camera heads in hats alike
        //   are hard to tell apart (issue 610). Bowl Over's pins and Deep Sea Salvage's subs have such a head too, but are
        //   in each player's own colour, so they keep the costume.
        int of_guest_minigame(uint8_t* rdram, int game, int id, int character, bool room) {
            constexpr struct { int game, id; } PLAIN[] = {
                { 1, 0x1D }, { 2, 0x1B }, // Bobsled Run
                { 1, 0x25 }, { 2, 0x35 }, // Slot Car Derby
            };
            for (const auto& plain : PLAIN) {
                if (plain.game == game && plain.id == id) {
                    return -1;
                }
            }
            return room ? of_room(character, true) : of_party(rdram, character);
        }
        // And in MP2's own scenes of a board, which MP2 dresses in its board's costume itself: a bought one's over that,
        // and their usual clothes where the board has none for them (PLAIN: Costumes on Boards Off), which -1, MP2's own
        // way, would not be.
        constexpr int PLAIN = -2;
        bool bought(uint8_t* rdram, int character) {
            return !forced() && combined_boards_costume_bought(rdram, character);
        }
        int of_mp2_scene(uint8_t* rdram, int character) {
            const int costume = of_board(rdram, character);
            return costume < 0 ? PLAIN : bought(rdram, character) || on() ? costume : -1;
        }
        // And in MP3's scene `to`: on the board and in its scenes, the party's end among them, whatever the setting (the
        // pieces of MP3's own boards are made from these files); the minigames, their explanation and results by it.
        int of_mp3_scene(uint8_t* rdram, int32_t to, int character) {
            return mp3::around_minigame(to) ? of_party(rdram, character) : of_board(rdram, character);
        }

        // And in the setup of a party or of the Mini-Game Room (mp3::PARTY_SETUP), where the board isn't picked yet: a
        // bought one, no board's.
        int of_setup(uint8_t* rdram, int character) {
            if (mp3_room::scene(rdram, mp3::PARTY_SETUP)) {
                return of_room(character, false);
            }
            return forced() || bought(rdram, character) ? of_board(rdram, character) : -1;
        }

        // MP2's file system at `fs` in `rom` with Wario's Mystery Land high model again at the ROM's end, his head named
        // as in his other models: where it is, 0 if it can't be made.
        uint32_t append_wario(std::vector<uint8_t>& rom, uint32_t fs) {
            const std::vector<uint8_t> model =
                guest_dirs::uncompressed(guest_dirs::file_bytes(rom, fs, WARIO_DIR, FIRST + 2 * MYSTERY + 1));
            const std::vector<uint8_t> named = guest_dirs::renamed(model, "Luigi1-atama1", "Luigi1-atama_1");
            if (named.empty()) {
                fprintf(stderr, "[combined] Wario's Mystery Land costume has no head to name: MP2's own\n");
                return 0;
            }
            return guest_dirs::append_file(rom, named);
        }

        // The pictures of Yoshi's and DK's face (their dir's files from `first`, `count` of them, in the file system at
        // `fs`) in each outfit at the ROM's end: where they are, 0 for one the outfit doesn't change.
        std::vector<uint32_t> append_faces(std::vector<uint8_t>& rom, uint32_t fs, int dir, int character, int first,
            int count) {
            std::vector<uint32_t> at((size_t)OUTFITS * count);
            for (int i = 0; i < count && (character == YOSHI || character == DK); i++) {
                const std::vector<uint8_t> own = guest_dirs::uncompressed(guest_dirs::file_bytes(rom, fs, dir, first + i));
                for (int o = 0; o < OUTFITS && !own.empty(); o++) {
                    const std::vector<uint8_t> made = guest_dirs::outfit_face(own, character, o);
                    if (!made.empty()) {
                        at[(size_t)o * count + i] = guest_dirs::append_file(rom, made);
                    }
                }
            }
            return at;
        }

        // MP2's: the ROM as it is loaded.
        constexpr int MP2_FACES = 0xDE, MP2_FACE_COUNT = 14; // each dir's last files
        uint32_t mp2_wario = 0;
        uint32_t mp2_outfits[guest_dirs::SLOTS][2 * OUTFITS]{}; // the six's, a low and a high model each; 0 none
        std::vector<uint32_t> mp2_faces[guest_dirs::SLOTS];     // append_faces' of them
        void append_mp2(std::vector<uint8_t>& rom) {
            mp2_wario = append_wario(rom, guest_dirs::MP2_FS);
            for (int s = 0; s < guest_dirs::SLOTS; s++) {
                const int dir = guest_dirs::MP2_SLOT_DIRS[s];
                for (int level = 0; level < 2; level++) {
                    const std::vector<uint8_t> own = guest_dirs::uncompressed(
                        guest_dirs::file_bytes(rom, guest_dirs::MP2_FS, dir, guest_dirs::OWN_MODELS[level]));
                    for (int o = 0; o < OUTFITS; o++) {
                        const std::vector<uint8_t> made = guest_dirs::outfit_model(own, s, o);
                        mp2_outfits[s][2 * o + level] = made.empty() ? 0 : guest_dirs::append_file(rom, made);
                    }
                }
                mp2_faces[s] = append_faces(rom, guest_dirs::MP2_FS, dir, s, MP2_FACES, MP2_FACE_COUNT);
            }
        }

        // MP2's dir of its character `slot` (a stand-in's own, guest_dirs) with costume `costume` for its models, by
        // `write`, a byte of its ROM at a time (stand_in_rom, which puts them back after). `own_kept`: the character's
        // own models stay as they are, for a scene that shows both (a board's opening). PLAIN has the character's own
        // models for every costume.
        template <typename Write>
        void dress_mp2(const std::span<const uint8_t> rom, int slot, int character, int costume, bool own_kept,
            Write&& write) {
            if (slot < 0 || slot >= guest_dirs::SLOTS || (costume < 0 && costume != PLAIN) ||
                costume >= COSTUMES) {
                return;
            }
            uint32_t dir = guest_dirs::be32(rom, guest_dirs::MP2_FS + 4 + 4 * guest_dirs::MP2_SLOT_DIRS[slot]);
            const uint32_t* outfits = mp2_outfits[slot];
            for (const auto& g : guest_dirs::guests) {
                if (g.mp3_character == character) {
                    if (g.dirs[slot] == 0) {
                        return; // the stand-in plays as itself
                    }
                    dir = g.dirs[slot];
                    outfits = g.outfits[slot];
                }
            }
            const uint32_t table = guest_dirs::MP2_FS + dir;
            if (guest_dirs::be32(rom, table) != guest_dirs::DIR_FILES) {
                return;
            }
            const int outfit = costume - MP2_COSTUMES; // below 0 one of MP2's own
            if (outfit >= 0 && (outfits[2 * outfit] == 0 || outfits[2 * outfit + 1] == 0)) {
                return;
            }
            auto file = [&](int level) { // where the costume's low (0) or high (1) model is, from the dir's start
                return outfit >= 0 ? outfits[2 * outfit + level] - table : guest_dirs::be32(rom, table + 4 +
                    4 * (costume == PLAIN ? (uint32_t)guest_dirs::OWN_MODELS[level] : FIRST + 2 * costume + level));
            };
            const uint32_t low = file(0);
            uint32_t high = file(1);
            if (character == WARIO && costume == MYSTERY && mp2_wario != 0) {
                high = mp2_wario - table;
            }
            auto entry = [&](uint32_t file, uint32_t to) {
                for (uint32_t i = 0; i < 4; i++) {
                    write(table + 4 + 4 * file + i, (uint8_t)(to >> (24 - 8 * i)));
                }
            };
            if (!own_kept && costume != PLAIN) {
                entry(0xD1, high);
                entry(0xD2, high);
                entry(0xD3, low);
            }
            // MP2's own scenes of its costume boards ask for that board's: this one's in its place.
            for (int c = 0; c < MP2_COSTUMES; c++) {
                if (c != costume) {
                    entry(FIRST + 2 * c, low);
                    entry(FIRST + 2 * c + 1, high);
                }
            }
            for (int i = 0; i < MP2_FACE_COUNT && outfit >= 0 && character == slot; i++) {
                if (const uint32_t face = mp2_faces[slot][(size_t)outfit * MP2_FACE_COUNT + i]; face != 0) {
                    entry(MP2_FACES + i, face - table);
                }
            }
        }

        // MP3's: each character's dir again after its image of the ROMs, once a costume, the dir's file table alone, its
        // models' entries (high, medium and low) the costume's files there (`files`, combined_mp2_board_costumes' data
        // numbers), and in an outfit Yoshi's and DK's faces'. MP3's DecodeData reads a file of MP2's costumes as it is.
        // A table's place from MP3's file system, as its DataDirTbl has a dir's; 0 for one not made.
        struct Mp3Dir { int dir, high, medium, low; };
        constexpr Mp3Dir MP3_DIRS[CHARACTERS] = { { 2, 0xA0, 0xA1, 0xA2 }, { 3, 0xA0, 0xA1, 0xA2 }, { 7, 0xA0, 0xA1, 0xA2 },
            { 4, 0xA0, 0xA1, 0xA2 }, { 5, 0xA0, 0xA1, 0xA2 }, { 6, 0xA0, 0xA1, 0xA2 }, { 8, 0xA0, 0xA1, 0xA2 },
            { 9, 0, 1, 3 } }; // the character table's at 0x800A178C
        uint32_t mp3_dirs[CHARACTERS][COSTUMES]{};
        constexpr int MP3_FACES = 0xA3, MP3_FACE_COUNT = 9; // Yoshi's and DK's dirs' last files
        void append_mp3(std::vector<uint8_t>& rom, uint32_t mp2_fs, const CombinedCostumeFiles& files) {
            using guest_dirs::be32;
            const uint32_t wario = append_wario(rom, mp2_fs);
            // A file of MP2's: where it is. Its dir by the start alone, since the dirs with files made for them are at
            // the ROM's end by now (extend_dir), where dir_range, which ends a dir at the next one's start, has none.
            auto place = [&](uint32_t number) -> size_t {
                const size_t dir = mp2_fs + be32(rom, mp2_fs + 4 + 4 * (size_t)(number >> 16));
                return dir + be32(rom, dir + 4 + 4 * (size_t)(number & 0xFFFF));
            };
            for (int c = 0; c < CHARACTERS; c++) {
                const Mp3Dir& d = MP3_DIRS[c];
                const auto [start, end] = guest_dirs::dir_range(rom, guest_dirs::MP3_FS, d.dir);
                const uint32_t count = end == 0 ? 0 : be32(rom, start);
                if ((uint32_t)std::max({ d.high, d.medium, d.low }) >= count || start + 4 + 4 * (size_t)count > end) {
                    fprintf(stderr, "[combined] no costumes for MP3's character %d in its minigames\n", c);
                    continue;
                }
                const std::vector<uint32_t> faces =
                    append_faces(rom, guest_dirs::MP3_FS, d.dir, c, MP3_FACES, MP3_FACE_COUNT);
                for (int costume = 0; costume < COSTUMES; costume++) {
                    if (files[c][2 * costume] == 0) {
                        continue;
                    }
                    rom.resize((rom.size() + 15) & ~(size_t)15);
                    const size_t table = rom.size();
                    rom.resize(table + 4 + 4 * (size_t)count);
                    guest_dirs::put_be32(rom, table, count);
                    auto entry = [&](uint32_t file, size_t at) { // from the table, and before it: DataRead's sum wraps
                        guest_dirs::put_be32(rom, table + 4 + 4 * (size_t)file, (uint32_t)(at - table));
                    };
                    for (uint32_t f = 0; f < count; f++) {
                        entry(f, start + be32(rom, start + 4 + 4 * (size_t)f));
                    }
                    const size_t high_at = c == WARIO && costume == MYSTERY && wario != 0
                        ? wario : place(files[c][2 * costume + 1]);
                    entry(d.high, high_at);
                    entry(d.medium, high_at);
                    entry(d.low, place(files[c][2 * costume]));
                    for (int i = 0; i < MP3_FACE_COUNT && costume >= MP2_COSTUMES; i++) {
                        const uint32_t face = faces[(size_t)(costume - MP2_COSTUMES) * MP3_FACE_COUNT + i];
                        if (face != 0 && (uint32_t)(MP3_FACES + i) < count) {
                            entry(MP3_FACES + i, face);
                        }
                    }
                    mp3_dirs[c][costume] = (uint32_t)(table - guest_dirs::MP3_FS);
                }
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
        }

        // MP3's scene `to` is a party's: a board (0x48 to 0x4D) or its call (0x47), or one gone to from there, which has
        // the board in its history until the party is over. Not the Mini-Game Room (mp3_room), nor the menus after.
        bool in_party(uint8_t* rdram, int32_t to) {
            if (forced()) {
                return true;
            }
            auto board = [](int32_t overlay) { return overlay >= mp3::BOARDCALL && overlay <= 0x4D; };
            const int top = std::min<int>((int16_t)MEM_H(0, mp3::OMOVLHISIDX), 11);
            bool party = board(to);
            for (int i = 0; i <= top && !party; i++) {
                party = board((int32_t)MEM_W(i * mp3::OMOVLHIS_SIZE, mp3::OMOVLHIS));
            }
            return party && (MEM_B(0, mp3::PLAY_MODE) & 2) == 0; // Duel mode's boards are MP3's own
        }

        // What MP3's characters have on (dress_mp3), a costume each, -1 none.
        std::array<int, CHARACTERS> mp3_wears = { -1, -1, -1, -1, -1, -1, -1, -1 };

        // MP3's four players, or all eight characters where `everybody`, in their costumes from here on, `of` each
        // character (-1 none, their own models): their dirs' places in its DataDirTbl, which DataRead reads a dir's
        // file table by when the dir's place is not the kept one's. In MP3's RDRAM, as it leaves for another scene.
        template <typename Of>
        void dress_mp3(uint8_t* rdram, bool everybody, Of&& of) {
            constexpr gpr DATA_DIR_MAX = addr(0x800ABFC4), DATA_DIR_TBL = addr(0x800ABFC8);
            std::array<int, CHARACTERS> wears;
            wears.fill(-1);
            const gpr table = (gpr)(int32_t)MEM_W(0, DATA_DIR_TBL);
            const uint32_t dirs = (uint32_t)MEM_W(0, DATA_DIR_MAX);
            for (int i = 0; i < (everybody ? CHARACTERS : 4); i++) {
                const int c = everybody ? i : MEM_B(mp3::CHR, mp3::PLAYERS + i * mp3::PLAYER_SIZE);
                if (c >= 0 && c < CHARACTERS) {
                    wears[c] = of(c);
                }
            }
            const std::span<const uint8_t> rom = recomp::get_rom();
            for (int c = 0; c < CHARACTERS; c++) {
                const uint32_t dir = (uint32_t)MP3_DIRS[c].dir;
                if (dir >= dirs || (uint32_t)table < 0x80000000u) {
                    continue;
                }
                const uint32_t own = guest_dirs::be32(rom, guest_dirs::MP3_FS + 4 + 4 * (size_t)dir);
                if (wears[c] >= 0 && mp3_dirs[c][wears[c]] == 0) {
                    wears[c] = -1;
                }
                const uint32_t to = wears[c] >= 0 ? mp3_dirs[c][wears[c]] : own;
                if ((uint32_t)MEM_W(4 * dir, table) != to) {
                    MEM_W(4 * dir, table) = (int32_t)to;
                }
            }
            if (mp3_wears != wears) {
                std::string text;
                for (int c = 0; c < CHARACTERS; c++) {
                    if (wears[c] >= 0) {
                        text += (text.empty() ? "" : ", ") + std::to_string(c) + " in costume " + std::to_string(wears[c]);
                    }
                }
                fprintf(stderr, "[combined] %.3f s: MP3's characters: %s\n", seconds(),
                    text.empty() ? "all in their own clothes" : text.c_str());
                mp3_wears = wears;
            }
        }

        // MP3's party setup: the characters are picked there, and what they wear with them, then stand on the star in
        // it. So all eight are dressed, and again as a choice changes (combined_dress_setup).
        void dress_setup(uint8_t* rdram) {
            dress_mp3(rdram, true, [&](int character) { return of_setup(rdram, character); });
        }
    }

    // A few of MP2's minigames read a file of their own for each character (docs/characters.md): six in one of the
    // minigame's dirs, Mario's to DK's, the slot's by its character. While a stand-in plays, its slot's file there is
    // Daisy's or Waluigi's: MP3's own where MP3 has one, another character's of the six where that is the nearest,
    // or one made here from MP2's and MP3's. A file of theirs goes after MP2's ROM as it is loaded, and stand_in_rom
    // points the slot's entry of the dir at it while the minigame plays.
    namespace guest_files {
        using guest_dirs::be32;
        const char* const NAMES[] = { "Mario", "Luigi", "Peach", "Yoshi", "Wario", "DK", "Waluigi", "Daisy" };
        enum class From {
            Mp3,       // MP3's file, as it is (a picture of the same layout)
            Character, // the file of the six of another character (MP2's numbering)
            Bubble,    // Day at the Races' bubble of another character in the guest's colours, MP3's portrait's head in it (guest_bubble)
            Made,      // another character's model, textures of it MP3's (swaps) and colours of it turned (hues)
            Recoloured, // each slot's own file, textures of it another character's (swaps) and turned (hues): a file
                        // the minigame finds its parts in by names that differ by slot (Shell Shocked's shells)
            Car,       // Speed Hockey's car of another character made theirs with MP3's low model (daisy_car, waluigi_car)
            Head,      // each slot's: the guest's high model in its dir of the slot, its head alone (head_alone)
            Rider,     // MP3's low model posed as another character's Sky Pilots rider (posed_rider)
            Face,      // each slot's: its strip of three frames with MP3's face picture of one in each (face_strip)
            Picture,   // another character's picture, its palette's colours turned (hues; turned_picture)
            Posed,     // another character's motion, what it leaves to its model at rest written in (posed_motion)
        };
        // Made, Recoloured: the model's `texture`th texture (BMP1, in the file's order) is the `from_texture`th of
        // MP3's model (Made) or of `character`'s file (Recoloured), pixels and colours (the two of one size and bits
        // a pixel).
        struct Swap { int texture, from_texture; };
        // Made, Recoloured: the colours of the `texture`th texture's palette (-1: the model's own, COL1) of a hue from `from` to
        // `to` degrees (`from` below 0 for a span over red) are made hue `hue`, their saturation and value times
        // these. Greys (saturation under 0.2) stay.
        struct Hue { int texture, from, to, hue; float saturation, value; };
        // Made: the `texture`th texture's pixels from (x, y), w by h, turned upside down (`across`: mirrored left to
        // right).
        struct Flip { int texture, x, y, w, h; bool across = false; };
        // Made: the model's mesh `mesh` (an object's name), a head on its own joint, is MP3's model's head
        // (GUEST_HEAD), its textures with it (with_head): `size` times as big, its nose turned up `pitch` degrees, and
        // its neck's joint at (x, y, z) of the mesh.
        struct Head { const char* mesh; float size, pitch, x, y, z; };
        // Made: the model, one mesh of a character in something, has MP3's model's head in place of the character: the
        // faces of its textures `attributes` (ATR1's) go, and the meshes the group `group` of MP3's model holds come,
        // with their textures (with_driver). Size, pitch and place as Head's, the place the model's own.
        struct Driver { std::span<const int> attributes; const char* group; float size, pitch, x, y, z; };
        // Bubble: a guest's icon as EmotionalDaisy drew it (#814), told as what of the games' own pictures goes where, the
        // two of 32x32. The bubble's first colours after the clear one are the guest's (its outline, the ring inside it, the
        // blend of that, its inside), and whatever is left of its old head its inside. The head is the portrait's without the
        // body and a little smaller, by rows and columns left out: a row has the portrait's row `from` in its pixels `left` to
        // before `right`, and the pixel x the portrait's column `columns[x - first]`. Then the points of the outline drawn
        // by hand, over it.
        struct BubbleRow { uint8_t y, from, left, right; };
        struct BubblePoint { uint8_t x, y; };
        struct BubbleInk { uint32_t colour; std::span<const BubblePoint> points; };
        struct GuestBubble {
            uint32_t colours[4];
            std::span<const BubbleRow> rows;
            uint8_t first;
            std::span<const uint8_t> columns;
            std::span<const BubbleInk> inks{};
        };
        constexpr BubbleRow WALUIGI_BUBBLE_ROWS[] = {
            { 4, 0, 16, 20 }, { 5, 1, 14, 21 }, { 6, 3, 13, 22 }, { 7, 4, 12, 22 }, { 8, 5, 11, 22 },
            { 9, 7, 10, 22 }, { 10, 8, 9, 23 }, { 11, 9, 9, 22 }, { 12, 11, 6, 24 }, { 13, 12, 7, 24 },
            { 14, 13, 7, 24 }, { 15, 15, 8, 22 }, { 16, 16, 8, 23 }, { 17, 17, 8, 22 }, { 18, 18, 8, 23 },
            { 19, 20, 10, 22 }, { 20, 21, 11, 22 }, { 21, 22, 12, 22 }, { 22, 24, 13, 22 }, { 23, 25, 15, 22 },
            { 24, 26, 16, 22 }, { 25, 28, 17, 21 }, { 26, 29, 17, 21 }
        };
        constexpr uint8_t WALUIGI_BUBBLE_COLUMNS[] = { 4, 5, 7, 8, 9, 10, 11, 13, 14, 15, 16, 18, 19, 20, 21, 22, 24, 25 };
        constexpr BubbleRow DAISY_BUBBLE_ROWS[] = {
            { 4, 1, 18, 20 }, { 5, 2, 13, 15 }, { 5, 2, 17, 20 }, { 6, 3, 13, 21 }, { 7, 4, 12, 21 },
            { 8, 6, 10, 25 }, { 9, 7, 9, 26 }, { 10, 8, 8, 27 }, { 11, 9, 8, 27 }, { 12, 10, 7, 28 },
            { 13, 11, 7, 28 }, { 14, 12, 6, 28 }, { 15, 14, 6, 28 }, { 16, 15, 6, 27 }, { 17, 16, 6, 25 },
            { 18, 17, 6, 25 }, { 19, 18, 6, 25 }, { 20, 19, 5, 25 }, { 21, 20, 5, 25 }, { 22, 22, 5, 24 },
            { 23, 23, 6, 24 }, { 24, 24, 7, 23 }, { 25, 25, 8, 13 }, { 25, 25, 17, 22 }
        };
        constexpr uint8_t DAISY_BUBBLE_COLUMNS[] = { 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 19, 20, 21, 22, 23, 24, 25, 26,
            27, 28, 29 };
        constexpr BubblePoint DAISY_BUBBLE_DARK[] = {
            { 5, 22 }, { 6, 23 }, { 15, 23 }, { 7, 24 }, { 15, 24 }, { 16, 24 }, { 21, 24 }, { 22, 24 }, { 8, 25 },
            { 9, 25 }, { 10, 25 }, { 11, 25 }, { 12, 25 }, { 17, 25 }, { 18, 25 }, { 19, 25 }, { 20, 25 }, { 21, 25 }
        };
        constexpr BubblePoint DAISY_BUBBLE_BROWN[] = {
            { 8, 23 }, { 9, 23 }, { 10, 23 }, { 8, 24 }, { 9, 24 }, { 10, 24 }
        };
        constexpr BubbleInk DAISY_BUBBLE_INKS[] = { { 0x291000, DAISY_BUBBLE_DARK }, { 0x843908, DAISY_BUBBLE_BROWN } };
        constexpr GuestBubble WALUIGI_BUBBLE{ { 0x421873, 0x9235FF, 0xB180FF, 0x7F7F7F }, WALUIGI_BUBBLE_ROWS, 6,
            WALUIGI_BUBBLE_COLUMNS };
        constexpr GuestBubble DAISY_BUBBLE{ { 0xCFBE01, 0xDED300, 0xE0D696, 0xFFB27F }, DAISY_BUBBLE_ROWS, 5,
            DAISY_BUBBLE_COLUMNS, DAISY_BUBBLE_INKS };
        struct Source {
            From from;
            int character;              // Character, Bubble, Made, Recoloured, Car: whose of the six
            uint16_t mp3_dir, mp3_file; // Mp3, Bubble, Car: MP3's file; Made: MP3's model of the swaps
            std::span<const Swap> swaps{};
            std::span<const Hue> hues{};
            // Made: the last letter of its textures' and their palettes' names (STRG), if not 0. MP2 keeps one
            // texture of a name: of the models loaded together, one's is drawn for all that name it.
            char own_name = 0;
            std::span<const Flip> flips{};
            const Head* head = nullptr;
            const Driver* driver = nullptr;
            const GuestBubble* bubble = nullptr;
        };
        struct Set {
            const char* minigames;
            uint16_t dir;
            uint16_t files[mp2::CHARACTERS]; // Mario's to DK's
            Source guest[2];                 // Waluigi's, Daisy's (MP3's 6, 7)
            std::vector<uint8_t> mp3[2]{};   // MP3's files, taken while MP3 runs (boot_mp2)
            uint32_t entry[2][mp2::CHARACTERS]{}; // each guest's file by slot, its offset from the dir's start; 0 none
        };
        // MP3's head pictures (dir 0x21, 0x08-0x0F by MP3's character, 18x18) are the layout of MP2's (dir 0x2A,
        // 16x16): Waluigi's 0x0E, Daisy's 0x0F.
        constexpr Source WALUIGI_HEAD{ From::Mp3, -1, 0x21, 0x0E }, DAISY_HEAD{ From::Mp3, -1, 0x21, 0x0F };
        // Shell Shocked's tanks: the driver's head is the tank's textures (Luigi's: 0 the tank's bricks in his
        // colour, 2 his face, 3 his overalls and cap; Peach's: 0 bricks, 2 her face, 3 her dress and crown) and its
        // model colours (Peach's hair, yellow, and earrings, blue). Waluigi's is Luigi's with MP3's Waluigi's head
        // (WALUIGI_TANK_HEAD), violet bricks;
        // Daisy's Peach's with MP3's Daisy's face (9 0's texture 0), orange bricks and dress, auburn hair and turquoise
        // earrings (MP3's Daisy's colours). Peach's crown (c002l_4) is Daisy's (9 0's texture 4) in other colours, its
        // blue gem the same: her gold (hue 61) is Daisy's red and her red gem Daisy's gold, so the rows below turn
        // them to that, the gem first (#445: the crown stayed Peach's gold, its gems turquoise). A model colour draws
        // about squared (its green to red 0.40, at 22 degrees, shows 0.16, a red), so the hair is turned to 36 degrees
        // to show MP3's auburn.
        constexpr Swap DAISY_TANK_SWAPS[] = { { 2, 0 } };
        constexpr Hue WALUIGI_TANK_HUES[] = { { 0, 190, 240, 268, 1.0f, 0.85f } };
        constexpr Hue DAISY_TANK_HUES[] = {
            { 0, 290, 350, 33, 1.15f, 1.35f },
            { 3, 290, 332, 33, 1.15f, 1.3f },
            { 3, 333, 360, 50, 2.0f, 1.05f }, // her crown's red gem, gold on Daisy's
            { 3, 58, 70, 0, 1.6f, 1.0f }, // and her gold crown, red
            { -1, 50, 70, 36, 0.95f, 0.8f },
            { -1, 200, 240, 174, 0.9f, 1.0f },
        };
        // Its shells: a ball each, one texture (1) of a ramp of the player's colour, Mario's red the one turned.
        // Wario's is purple (275-288) and DK's brown (17-33), so Waluigi's is a bluer violet and Daisy's a brighter
        // orange than either. The minigame finds a shell's parts by names that are the slot's ("ball2" in Luigi's),
        // so each slot's file stays its own, Mario's texture in it (with another's names it crashes as it loads).
        constexpr Swap SHELL_SWAPS[] = { { 1, 1 } };
        constexpr Hue WALUIGI_SHELL_HUES[] = { { 1, -20, 20, 262, 1.0f, 0.95f } };
        constexpr Hue DAISY_SHELL_HUES[] = { { 1, -20, 20, 35, 1.15f, 1.3f } };
        // Bowl Over's pins, each character's in two files. The pin a player stands as (0x0B-0x10, its skeleton the
        // head's): model colours alone, Luigi's indigo with green bands, Peach's pinks. The striped one (0x12-0x17):
        // one texture (0) of every character's colours, each pin's UVs on its own character's stripe (Luigi's green and
        // indigo, Peach's two pinks), and model colours (Luigi's greens, Peach's yellow hair). Waluigi's are Luigi's with
        // violet for green, and then all their violet (Luigi's indigo, 269-276, and the turned green) lighter, else his
        // pin is Luigi's colour and the two read as one where they stand together (#222). Daisy's are Peach's with
        // orange-yellow for pink and auburn hair. The six name their texture alike (114_pin0_DEF, its palette
        // 114_pin0), so the guests' are named their own: else one pin's stripes are every pin's (the bowler's far
        // view draws these pins).
        constexpr Hue WALUIGI_PIN_HUES[] = { { 0, 90, 150, 275, 1.0f, 0.9f }, { 0, 255, 295, 280, 0.75f, 1.6f },
            { -1, 90, 150, 275, 1.0f, 0.9f }, { -1, 255, 295, 280, 0.75f, 1.6f } };
        constexpr Hue DAISY_PIN_HUES[] = { { 0, -40, 5, 40, 1.3f, 1.0f }, { -1, 42, 70, 20, 1.1f, 0.9f } };
        constexpr Hue WALUIGI_PLAYER_PIN_HUES[] = { { -1, 90, 150, 275, 1.0f, 0.9f },
            { -1, 255, 295, 280, 0.75f, 1.6f } };
        constexpr Hue DAISY_PLAYER_PIN_HUES[] = { { -1, -40, 5, 40, 1.3f, 1.0f } };
        // Sneak 'n' Snore's barrels (dir 0x42, 0-5 by character): textures 0, wood with stripes of the character's
        // colour, and 2, the stamp on its lid (a black emblem outlined in red) over the same. Luigi's stripes are
        // greens (64-95), Peach's crimson (347-351), Wario's purple (283-291), Mario's red, DK's brown: Waluigi's
        // are Luigi's of a bluer violet, his cap's L upside down (a Γ, his: the L's 5 by 5 at 9, 13), Daisy's
        // Peach's in gold, under her own crown. The six name their textures alike (MP2 draws one of a name), so the
        // guests' are named their own.
        constexpr Hue WALUIGI_BARREL_HUES[] = { { 0, 60, 130, 262, 1.3f, 1.05f }, { 2, 60, 130, 262, 1.3f, 1.05f } };
        constexpr Hue DAISY_BARREL_HUES[] = { { 0, 330, 356, 42, 1.05f, 1.0f }, { 2, 330, 356, 42, 1.05f, 1.0f } };
        constexpr Flip WALUIGI_BARREL_FLIPS[] = { { 2, 9, 13, 5, 5 } };
        // Filet Relay's penguins (dir 0x26, 0x0D-0x12): one body, its two suit colours model colours (COL1 0 and 1:
        // Luigi's greens at 160-170 degrees, Peach's pinks at 308-312), its head the character's face (texture 1) and
        // the side of it (texture 2: Luigi's cap, its L in a white disc, at the top left, his overalls at the right,
        // his hair below; Peach's hair and earring). MP3's faces (8 0xA0's 0, 9 0's 0) are of the faces' layout and
        // size, and so is the side of Daisy's hair (9 0's 4). Waluigi's is Luigi's with MP3's Waluigi's head
        // (WALUIGI_PENGUIN_HEAD) and a violet suit; Daisy's Peach's with her face and
        // hair, an orange suit and her auburn hair (the three yellows of Peach's, which draw about squared: 36
        // degrees shows MP3's auburn, as on Shell Shocked's tank). Each penguin names its textures after its
        // character (c001n_0, Luigi's), so the guests' are named their own.
        constexpr Swap DAISY_PENGUIN_SWAPS[] = { { 1, 0 }, { 2, 4 } };
        constexpr Hue WALUIGI_PENGUIN_HUES[] = { { -1, 140, 185, 268, 1.0f, 1.0f } };
        constexpr Hue DAISY_PENGUIN_HUES[] = { { -1, 290, 330, 33, 1.1f, 1.2f }, { -1, 50, 70, 36, 0.95f, 0.8f } };
        // Bobsled Run's riders (below): Peach's model colours are her earrings' blues and her hair's yellows, its
        // texture 1 her crown, gold with a red and a blue gem (Daisy's: red, a gold and a blue gem).
        constexpr Swap DAISY_RIDER_SWAPS[] = { { 0, 0 } };
        // Waluigi's head on Luigi's Bobsled Run's rider, Magnet Carta's driver, Shell Shocked's tank, Filet Relay's
        // penguin and Torpedo Targets' subs. Luigi's mesh with Waluigi's face on it had Luigi's round ears and short
        // nose, no moustache, sideburns or hair, his eyes off centre and half his grin (#331), so the mesh is his own:
        // MP3's high model's (8 0xA0) where Luigi's is his high model's (102 faces), its low one's (8 0xA2) where it is
        // his low one's (60). Each place's Luigi's head is his model's (3 0xD1, 3 0xD3), of the same vertices, moved:
        // the size, pitch and place here are that move (fitted to the vertices), the size times 1.2, the scale MP3's
        // Waluigi's model wears his head at.
        constexpr Head WALUIGI_RIDER_HEAD{ "c001_000-atama_2", 1.2f, 0, 0, 0, 0 };
        constexpr Head WALUIGI_DRIVER_HEAD{ "141_atama_all-atama_2", 1.2f, 0, 0, 0, 0 };
        constexpr Head WALUIGI_TANK_HEAD{ "143tank-l_head", 1.2f, 7.4f, 0, 0, 0 };
        constexpr Head WALUIGI_PENGUIN_HEAD{ "pengin-atama", 1.2f * 1.12f, 0, 0, 0.96f, 2.34f };
        constexpr Head WALUIGI_SUB_HEAD{ "m177_kyara-atama_4_1", 1.2f * 0.99f, 6.5f, -57.38f, 43.71f, 13.55f };
        constexpr Head WALUIGI_OTHER_SUB_HEAD{ "m177_kyara-atama_4", 1.2f * 0.99f, 4.8f, 73.43f, 40.15f, 16.48f };
        constexpr Hue DAISY_RIDER_HUES[] = {
            { -1, 200, 240, 174, 0.9f, 1.0f },
            { -1, 50, 70, 36, 0.95f, 0.8f },
            { 1, 333, 360, 50, 2.0f, 1.05f }, // her crown, as the tank's
            { 1, 58, 70, 0, 1.6f, 1.0f },
        };
        // Magnet Carta's drivers' heads (dir 0x30, 0x0D-0x12; the karts, 0x0B and 0x0C, are the teams'): Luigi's of
        // his face and his overalls and cap (c001l_0, c001l_1, the layout of MP3's 8 0xA0's 0 and 1, as Bobsled Run's
        // rider's); Peach's of her face and her dress and crown (c002l_4: the dress's pink, the crown's blue and red
        // gems), her hair and earrings model colours. Waluigi's is MP3's Waluigi's head; Daisy's Peach's with MP3's
        // face, an orange dress, her crown, turquoise earrings and auburn hair (as on Shell Shocked's tank).
        constexpr Swap DAISY_HEAD_SWAPS[] = { { 0, 0 } };
        constexpr Hue DAISY_HEAD_HUES[] = {
            { 1, 290, 332, 33, 1.15f, 1.3f },
            { 1, 333, 360, 50, 2.0f, 1.05f }, // her crown, as the tank's
            { 1, 58, 70, 0, 1.6f, 1.0f },
            { -1, 50, 70, 36, 0.95f, 0.8f },
            { -1, 200, 240, 174, 0.9f, 1.0f },
        };
        // Archer-ival's (dir 0x27): the archer seen from behind, two a character, Mario's first (0x0E + 2 * character:
        // the overalls, Luigi's c001l_1, or Peach's dress and crown, c002l_4, and the bow; 0x0F + 2 * character: the
        // same overalls, or Peach's earring and dress, c002l_2 and c002l_3, and the quiver). MP3's Waluigi's overalls
        // (8 0xA0's 1) and Daisy's earring and dress (9 0's 2 and 3) are of those layouts; Peach's c002l_4 is turned
        // as Magnet Carta's head's. The six name their textures alike (the bow, the quiver), so the guests' are named
        // their own. The targets the others shoot at are a board a character (0x00 + character, Mario's to DK's): a
        // 32x48 picture of them running on wood, mato_l Luigi's (its texture 0), mato_p Peach's (1, after Mario's
        // board, mato_m, which every one of them holds). The guests' are Luigi's and Peach's turned: Waluigi's greens
        // violet and blues near black; Daisy's pinks orange and yellow hair auburn (the wood, about 30 degrees, stays).
        constexpr Swap WALUIGI_ARCHER_SWAPS[] = { { 0, 1 } }, DAISY_CUTOUT_SWAPS[] = { { 0, 2 }, { 1, 3 } };
        constexpr Hue WALUIGI_TARGET_HUES[] = { { 0, 90, 160, 266, 1.0f, 0.9f }, { 0, 190, 265, 245, 0.7f, 0.25f } };
        constexpr Hue DAISY_TARGET_HUES[] = { { 1, 290, 340, 36, 1.1f, 1.15f }, { 1, 45, 65, 22, 0.9f, 0.75f } };
        constexpr Hue DAISY_ARCHER_HUES[] = {
            { 0, 290, 332, 33, 1.15f, 1.3f },
            { 0, 333, 360, 50, 2.0f, 1.05f }, // her crown, as the tank's
            { 0, 58, 70, 0, 1.6f, 1.0f },
        };
        // Bumper Balloon Cars (dir 0x19, its overlay's tables at 0x80108520, by the character): the cars, 0x00-0x05,
        // each one mesh of the car (one texture, the flag's too) and the character's head in it (Luigi's his face's
        // texture, ATR1's 0; Peach's her hair and face's and her crown's, 1 and 2), and the balloons' pictures,
        // 0x0D-0x12, 32x32 of a ramp of the character's colour. A guest had the stand-in's (#360). Waluigi's car is
        // Luigi's with MP3's Waluigi's low head (8 0xA2) where Luigi's is (his low model's, 3 0xD3, fitted to the car's),
        // Daisy's Peach's with MP3's Daisy's (9 3), hair and all, where Peach's face is. The colours of car and balloon
        // are kept apart from the six: Wario's are purple (284-296), so Waluigi's a bluer violet. Daisy's
        // are light blue, near her jewels': a yellow or orange balloon, half clear, is lost on the arena's yellow floor or
        // is DK's. Her hair, a model colour (COL1), draws about squared, so 36 degrees shows MP3's auburn (as on Shell
        // Shocked's tank). The car's texture is the first once the driver's are gone.
        constexpr int LUIGI_IN_CAR[] = { 0 }, PEACH_IN_CAR[] = { 1, 2 };
        constexpr Driver WALUIGI_IN_CAR{ LUIGI_IN_CAR, "c001_000-atama_2_group", 1.2f * 1.02f, 2.5f, 0, 63.63f, -17.26f };
        constexpr Driver DAISY_IN_CAR{ PEACH_IN_CAR, "C002_000b-bmerge10_1_group", 1.0f, -10, 0, 77, -10.85f };
        constexpr Hue WALUIGI_CAR_HUES[] = { { 0, 60, 150, 262, 0.85f, 1.5f } };
        constexpr Hue DAISY_CAR_HUES[] = { { 0, 320, 356, 205, 1.1f, 1.0f }, { -1, 15, 30, 36, 1.0f, 1.0f } };
        constexpr Hue WALUIGI_BALLOON_HUES[] = { { 0, 90, 150, 262, 0.95f, 1.1f } };
        constexpr Hue DAISY_BALLOON_HUES[] = { { 0, 320, 350, 205, 1.1f, 1.0f } };
        // Driver's Ed's (dir 0x43, 0x17-0x1C by character), bigger ones of the same: the body's texture (0) and the
        // character's head (Luigi's 1 and 2: his high model's, 3 0xD1, tipped 4 degrees and moved). Both guests' are
        // Luigi's, as Peach's face and hair have no texture to be told by, with MP3's high heads (8 0xA0, 9 0) and the
        // colours of the cars above. Daisy looks up a little more, so her hair lies on the boot, not in it.
        constexpr int LUIGI_IN_ED_CAR[] = { 1, 2 };
        constexpr Driver WALUIGI_IN_ED_CAR{ LUIGI_IN_ED_CAR, "c001_000-atama_2_group", 1.2f, 4, 0, 50.1f, -37.58f };
        constexpr Driver DAISY_IN_ED_CAR{ LUIGI_IN_ED_CAR, "C002_000b-bmerge10_1_group", 1.0f, -18, 0, 64, -24 };
        constexpr Hue WALUIGI_ED_CAR_HUES[] = { { 0, 60, 185, 262, 0.85f, 1.5f } };
        constexpr Hue DAISY_ED_CAR_HUES[] = { { 0, 60, 185, 205, 1.1f, 1.6f }, { -1, 15, 30, 36, 1.0f, 1.0f } };
        // Slot Car Derby's cars (dir 0x40, 0-5 by character): the body's texture (0: Luigi's of his teal, 169 degrees, and
        // a pale stripe; Peach's pinks and a red one) and the tyres' (1, their hubs in the same colour). The head on it is
        // the player's own, found by its name. Waluigi's bluer than Wario's purple (284), Daisy's yellower than DK's brown.
        constexpr Hue WALUIGI_SLOT_CAR_HUES[] = { { 0, 90, 200, 262, 1.0f, 1.1f }, { 1, 150, 200, 262, 1.0f, 1.1f } };
        constexpr Hue DAISY_SLOT_CAR_HUES[] = { { 0, 325, 360, 40, 1.8f, 1.1f }, { 1, 325, 360, 40, 1.8f, 1.1f } };
        // Rakin' 'em In's (dir 0x1A, 6-0xB): a player's machine, a 32x128 picture in their colour, its lamps gold.
        constexpr Hue WALUIGI_RAKE_HUES[] = { { 0, 70, 140, 262, 0.9f, 1.4f } };
        constexpr Hue DAISY_RAKE_HUES[] = { { 0, 320, 350, 40, 1.8f, 1.0f } };
        // Shy Guy Says' balloons (dir 0x41, 0x21-0x26): one 16x16 ramp of the player's colour. Wario's is yellow (60)
        // and DK's orange (28), so Daisy's is between them.
        constexpr Hue WALUIGI_AFLOAT_HUES[] = { { 0, 90, 200, 262, 0.95f, 1.05f } };
        constexpr Hue DAISY_AFLOAT_HUES[] = { { 0, 270, 345, 43, 1.0f, 1.05f } };
        // Torpedo Targets' heads in the other team's sub (dir 0x4A, 0x1E-0x23 and 0x2A-0x2F, a set each
        // side): a few faces in model colours, Luigi's green cap over brown hair, Peach's yellow hair.
        constexpr Hue WALUIGI_FAR_HEAD_HUES[] = { { -1, 90, 150, 268, 1.0f, 1.2f } };
        constexpr Hue DAISY_FAR_HEAD_HUES[] = { { -1, 50, 70, 36, 0.95f, 0.8f } };
        // Deep Sea Salvage's subs (dir 0x4C, 3-8): the hull (texture 1: Luigi's blue, Peach's pink; its windows' pale blue
        // stays) and the nose (2: Luigi's green, Peach's magenta). Daisy's nose is her jewels' turquoise, as DK's hull is
        // orange and Wario's nose yellow.
        constexpr Hue WALUIGI_SALVAGE_HUES[] = { { 1, 205, 245, 262, 1.0f, 1.0f }, { 2, 90, 190, 262, 1.0f, 1.0f },
            { 3, 205, 245, 262, 1.0f, 1.0f } };
        constexpr Hue DAISY_SALVAGE_HUES[] = { { 1, 320, 356, 44, 1.5f, 1.1f }, { 2, 290, 356, 174, 1.0f, 1.0f },
            { 3, 290, 356, 44, 1.5f, 1.1f } };
        // Mecha-Marathon's Fly Guys: three pictures each of the character's colour (dir 0x35, 0x10-0x21), a gold belt.
        constexpr Hue WALUIGI_FLY_GUY_HUES[] = { { 0, 150, 190, 262, 0.9f, 1.4f } };
        constexpr Hue DAISY_FLY_GUY_HUES[] = { { 0, 320, 350, 38, 2.0f, 1.0f } };
        // Torpedo Targets' heads in the subs (dir 0x4A, 0x18-0x1D and 0x24-0x29, a set each side): Peach's the
        // textures of Bobsled Run's rider (c002n_0, c002n_1), so Daisy's are made as hers is.
        // Crane Game's dolls, MP1's and MP2's (MP2's dir 0x20, files 2-7 by the character, are MP1's dir 0x36's byte for
        // byte): Waluigi's Luigi's with a violet shirt and cap, near black overalls and the L a Γ; Daisy's Peach's with
        // auburn hair, an orange dress, and turquoise gems and earring (mp1_guest_dirs::append_dolls says which texture is
        // which).
        constexpr Hue WALUIGI_DOLL_HUES[] = {
            { 0, 90, 190, 268, 1.0f, 0.85f },
            { 0, 200, 260, 245, 0.7f, 0.2f },
            { 1, 90, 160, 266, 1.0f, 0.9f },
        };
        constexpr Flip WALUIGI_DOLL_FLIPS[] = { { 1, 10, 7, 10, 10 } };
        constexpr Hue DAISY_DOLL_HUES[] = {
            { 0, 40, 62, 24, 1.0f, 0.8f },
            { 1, 290, 332, 33, 1.15f, 1.3f },
            { 1, 200, 245, 174, 1.0f, 1.0f },
            { 1, 50, 65, 24, 1.0f, 0.8f },
            { 2, 290, 332, 33, 1.15f, 1.3f },
            { 2, 200, 235, 174, 1.0f, 1.0f },
            { 2, 50, 58, 24, 1.0f, 0.8f }, // her hair's back: Peach's hair yellow (55 degrees), not the crown's (61)
            { 2, 333, 360, 50, 2.0f, 1.05f }, // her crown, as the tank's
            { 2, 59, 70, 0, 1.6f, 1.0f },
        };
        Set sets[] = {
            { "Move to the Music, Toad Bandstand, Handcar Havoc (heads)", 0x2A, { 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10 },
                { WALUIGI_HEAD, DAISY_HEAD } },
            // The heads on its progress bar: the files of the set above, byte for byte.
            { "Filet Relay (heads)", 0x26, { 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C }, { WALUIGI_HEAD, DAISY_HEAD } },
            { "Filet Relay (penguins)", 0x26, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 },
                { { From::Made, 1, 0x08, 0xA2, {}, WALUIGI_PENGUIN_HUES, 'W', {}, &WALUIGI_PENGUIN_HEAD },
                  { From::Made, 2, 0x09, 0x00, DAISY_PENGUIN_SWAPS, DAISY_PENGUIN_HUES, 'D' } } },
            { "Bumper Balloon Cars (cars)", 0x19, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 },
                { { From::Made, 1, 0x08, 0xA2, {}, WALUIGI_CAR_HUES, 'W', {}, nullptr, &WALUIGI_IN_CAR },
                  { From::Made, 2, 0x09, 0x03, {}, DAISY_CAR_HUES, 'D', {}, nullptr, &DAISY_IN_CAR } } },
            { "Driver's Ed (cars)", 0x43, { 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C },
                { { From::Made, 1, 0x08, 0xA0, {}, WALUIGI_ED_CAR_HUES, 'W', {}, nullptr, &WALUIGI_IN_ED_CAR },
                  { From::Made, 1, 0x09, 0x00, {}, DAISY_ED_CAR_HUES, 'D', {}, nullptr, &DAISY_IN_ED_CAR } } },
            { "Bumper Balloon Cars (balloons)", 0x19, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 },
                { { From::Picture, 1, 0, 0, {}, WALUIGI_BALLOON_HUES }, { From::Picture, 2, 0, 0, {}, DAISY_BALLOON_HUES } } },
            // A glove of each character's colour: MP3 has none of theirs. Luigi's white one, Peach's long one.
            { "Face Lift (gloves)", 0x31, { 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B },
                { { From::Character, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            // Each character's head in a speech bubble of their colours: DK's bubble in theirs, with the head of MP3's
            // portrait of them facing right (0x13 0x3C, 0x3D), as the six's do.
            { "Day at the Races (bubbles)", 0x1B, { 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10 },
                { { From::Bubble, 5, 0x13, 0x3C, {}, {}, 'W', {}, nullptr, nullptr, &WALUIGI_BUBBLE },
                  { From::Bubble, 5, 0x13, 0x3D, {}, {}, 'D', {}, nullptr, nullptr, &DAISY_BUBBLE } } },
            { "Shell Shocked (tanks)", 0x32, { 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A },
                { { From::Made, 1, 0x08, 0xA0, {}, WALUIGI_TANK_HUES, 'W', {}, &WALUIGI_TANK_HEAD },
                  { From::Made, 2, 0x09, 0x00, DAISY_TANK_SWAPS, DAISY_TANK_HUES, 'D' } } },
            { "Shell Shocked (shells)", 0x32, { 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11 },
                { { From::Recoloured, 0, 0, 0, SHELL_SWAPS, WALUIGI_SHELL_HUES },
                  { From::Recoloured, 0, 0, 0, SHELL_SWAPS, DAISY_SHELL_HUES } } },
            { "Magnet Carta (heads)", 0x30, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 },
                { { From::Made, 1, 0x08, 0xA0, {}, {}, 'W', {}, &WALUIGI_DRIVER_HEAD },
                  { From::Made, 2, 0x09, 0x00, DAISY_HEAD_SWAPS, DAISY_HEAD_HUES, 'D' } } },
            { "Archer-ival (archers)", 0x27, { 0x0E, 0x10, 0x12, 0x14, 0x16, 0x18 },
                { { From::Made, 1, 0x08, 0xA0, WALUIGI_ARCHER_SWAPS, {}, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_ARCHER_HUES, 'D' } } },
            { "Archer-ival (archers, quiver)", 0x27, { 0x0F, 0x11, 0x13, 0x15, 0x17, 0x19 },
                { { From::Made, 1, 0x08, 0xA0, WALUIGI_ARCHER_SWAPS, {}, 'W' },
                  { From::Made, 2, 0x09, 0x00, DAISY_CUTOUT_SWAPS, {}, 'D' } } },
            { "Archer-ival (targets)", 0x27, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_TARGET_HUES, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_TARGET_HUES, 'D' } } },
            // Crane Game's dolls in the machine (the overlay's table at ROM 0x155B20, 8 bytes a row by the character:
            // dir 0x20's file 2 + character; 8-0xA the prizes that are no one's), the plushes of MP1's Crane Game. A
            // guest's was the stand-in's (#273).
            { "Crane Game (dolls)", 0x20, { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_DOLL_HUES, 'W', WALUIGI_DOLL_FLIPS },
                  { From::Made, 2, 0, 0, {}, DAISY_DOLL_HUES, 'D' } } },
            { "Torpedo Targets (heads)", 0x4A, { 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D },
                { { From::Made, 1, 0x08, 0xA2, {}, {}, 'W', {}, &WALUIGI_SUB_HEAD },
                  { From::Made, 2, 0x09, 0x00, DAISY_RIDER_SWAPS, DAISY_RIDER_HUES, 'D' } } },
            { "Torpedo Targets (heads, other side)", 0x4A, { 0x24, 0x25, 0x26, 0x27, 0x28, 0x29 },
                { { From::Made, 1, 0x08, 0xA2, {}, {}, 'W', {}, &WALUIGI_OTHER_SUB_HEAD },
                  { From::Made, 2, 0x09, 0x00, DAISY_RIDER_SWAPS, DAISY_RIDER_HUES, 'D' } } },
            { "Bowl Over (players' pins)", 0x1E, { 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_PLAYER_PIN_HUES }, { From::Made, 2, 0, 0, {}, DAISY_PLAYER_PIN_HUES } } },
            { "Bowl Over (striped pins)", 0x1E, { 0x12, 0x13, 0x14, 0x15, 0x16, 0x17 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_PIN_HUES, 'W' }, { From::Made, 2, 0, 0, {}, DAISY_PIN_HUES, 'D' } } },
            // Each character's car: Luigi's with Waluigi's low model's face and colours, Peach's with Daisy's, each's
            // textures named its own.
            { "Speed Hockey (cars)", 0x2D, { 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20 },
                { { From::Car, 1, 8, 0xA2 }, { From::Car, 2, 9, 0x03 } } },
            // Sneak 'n' Snore's players: each its character's model of few polygons (dir 0x42, 6 + MP2's character,
            // func_8000C6FC), Mario's to DK's a light one of the full model's skeleton, textures and names; the guests'
            // MP3's low ones (Waluigi's 8 0xA2, Daisy's 9 3), as Speed Hockey's drivers. With the stand-in's (Luigi's,
            // 29 joints, under Peach's motions of 35) a guest was drawn mangled, and a game
            // crashed at the close-up of a guest's win (#79).
            { "Sneak 'n' Snore (players)", 0x42, { 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B },
                { { From::Mp3, -1, 0x08, 0xA2 }, { From::Mp3, -1, 0x09, 0x03 } } },
            { "Sneak 'n' Snore (barrels)", 0x42, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_BARREL_HUES, 'W', WALUIGI_BARREL_FLIPS },
                  { From::Made, 2, 0, 0, {}, DAISY_BARREL_HUES, 'D' } } },
            // Look Away's heads (its overlay's table at 0x80106748, by the character): each the head of the
            // character's high model alone. A guest had the stand-in's: Waluigi's face on Peach's head (#178).
            { "Look Away (heads)", 0x23, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 },
                { { From::Head, -1, 0, 0 }, { From::Head, -1, 0, 0 } } },
            // Look Away's faces of its own (the overlay's table at 0x801066E0, three by the character; face_strip): the
            // one a head turns with, and the two the top player's mouth takes in turn as it calls. MP3's nearest of
            // the guest's: Waluigi's wide eyes, his open mouth and his teeth; Daisy's open eyes, her smile (9 0x27,
            // a strip of three frames as it is) and her round mouth. A guest had the stand-in's, Daisy Luigi's eyes
            // and moustache, Waluigi Yoshi's green (#222).
            { "Look Away (faces)", 0x23, { 0x13, 0x16, 0x19, 0x1C, 0x1F, 0x22 },
                { { From::Face, -1, 0x08, 0xAA }, { From::Face, -1, 0x09, 0x25 } } },
            { "Look Away (faces)", 0x23, { 0x14, 0x17, 0x1A, 0x1D, 0x20, 0x23 },
                { { From::Face, -1, 0x08, 0xA8 }, { From::Mp3, -1, 0x09, 0x27 } } },
            { "Look Away (faces)", 0x23, { 0x15, 0x18, 0x1B, 0x1E, 0x21, 0x24 },
                { { From::Face, -1, 0x08, 0xA5 }, { From::Face, -1, 0x09, 0x24 } } },
            // Bobsled Run's (dir 0x29; the heads on its progress bar, 0x0D-0x12, are Sky Pilots', below): each
            // character's rider in the sled (its head alone, under a root at the seat) and the rider's two motions of
            // the five a character (0x1D + 5 * character: 0 its seat, 4 its ride; 1-3, the push and jump, are the
            // player's model's). A guest rode as the stand-in once seated (#180). Waluigi's rider is Luigi's with his
            // head (WALUIGI_RIDER_HEAD); Daisy's Peach's with her face
            // (9 0's 0, 64x64, sampled to the rider's 48x48), auburn hair, turquoise earrings and her red crown. Each
            // rides with its source's motions, made for its root and joints.
            { "Bobsled Run (riders)", 0x29, { 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C },
                { { From::Made, 1, 0x08, 0xA0, {}, {}, 'W', {}, &WALUIGI_RIDER_HEAD },
                  { From::Made, 2, 0x09, 0x00, DAISY_RIDER_SWAPS, DAISY_RIDER_HUES, 'D' } } },
            { "Bobsled Run (riders' seats)", 0x29, { 0x1D, 0x22, 0x27, 0x2C, 0x31, 0x36 },
                { { From::Character, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            { "Bobsled Run (riders' rides)", 0x29, { 0x21, 0x26, 0x2B, 0x30, 0x35, 0x3A },
                { { From::Character, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            // Sky Pilots' (its overlay's tables, by the character): the progress bar's heads (Bobsled Run's bar draws
            // the same files), 16x16 facing right, of the layout of MP3's (dir 0x21, 0-7 by MP3's character); the
            // riders, each character's low model posed on the glider (posed_rider), Waluigi's and Daisy's MP3's posed
            // as Luigi's and Peach's. A guest had the stand-in's (Mario, Peach) in the glider and on the bar (#183).
            // Shy Guy Says' flag hands (dir 0x41, four a character: 4 * character + 0-3; shy_guy_says_hands): a gloved
            // hand holding a flag, Luigi's cuff his shirt (c001l_1, as the archer's overalls), Peach's of her dress
            // (c002l_4). With Luigi's, Waluigi's cuffs were green; so they are made as the archers are.
            { "Shy Guy Says (flag hands)", 0x41, { 0x00, 0x04, 0x08, 0x0C, 0x10, 0x14 },
                { { From::Made, 1, 0x08, 0xA0, WALUIGI_ARCHER_SWAPS, {}, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_ARCHER_HUES, 'D' } } },
            { "Shy Guy Says (flag hands)", 0x41, { 0x01, 0x05, 0x09, 0x0D, 0x11, 0x15 },
                { { From::Made, 1, 0x08, 0xA0, WALUIGI_ARCHER_SWAPS, {}, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_ARCHER_HUES, 'D' } } },
            { "Shy Guy Says (flag hands)", 0x41, { 0x02, 0x06, 0x0A, 0x0E, 0x12, 0x16 },
                { { From::Made, 1, 0x08, 0xA0, WALUIGI_ARCHER_SWAPS, {}, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_ARCHER_HUES, 'D' } } },
            { "Shy Guy Says (flag hands)", 0x41, { 0x03, 0x07, 0x0B, 0x0F, 0x13, 0x17 },
                { { From::Made, 1, 0x08, 0xA0, WALUIGI_ARCHER_SWAPS, {}, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_ARCHER_HUES, 'D' } } },
            { "Sky Pilots, Bobsled Run (heads)", 0x29, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 },
                { { From::Mp3, -1, 0x21, 0x06 }, { From::Mp3, -1, 0x21, 0x07 } } },
            // Dizzy Dancing's stagger (dir 0x46, 5 + the character; the overlay's list at 0x80107814): a model with the
            // motion of a dizzy player, made for that character's skeleton, which a guest played on their own: Daisy
            // walked on her hands, her skirt behind her (#332). Theirs is their source's, whose skeleton they have, its
            // textures (never drawn) of names of its own: as Peach's, a Waluigi in Peach's slot would have her face.
            { "Dizzy Dancing (stagger)", 0x46, { 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A },
                { { From::Made, 1, 0, 0, {}, {}, 'W' }, { From::Made, 2, 0, 0, {}, {}, 'D' } } },
            // Mecha-Marathon's winding up (mecha_marathon_motions), as Dizzy Dancing's stagger. Daisy's was Peach's
            // own file, of Peach's textures' names, and Waluigi in Peach's slot had Peach's face (#332).
            { "Mecha-Marathon (winding up)", 0x35, { 0x22, 0x23, 0x24, 0x25, 0x26, 0x27 },
                { { From::Made, 1, 0, 0, {}, {}, 'W' }, { From::Made, 2, 0, 0, {}, {}, 'D' } } },
            // Motions a character, for that character's joints, a table of them in the minigame's overlay: the stand-in's
            // turned a guest's joints of other numbers (Daisy held no lever of her machine, #497). Theirs are their
            // source's own files, whose skeleton they have: Rakin' 'em In's two at the levers (its list at 0x80106F78),
            // and Speed Hockey's three of the driver in the car (its list at 0x80106B08), whose car is made from their
            // source's. Rakin' 'em In's of Luigi's leave his knees, feet, height and size to his model, which stands
            // straight; MP3's Waluigi's crouches and is 1.2 times as big, so on him they folded his legs under him and
            // held his hands above the levers, which are where they are for everyone. His have Luigi's written in.
            { "Rakin' 'em In (motions)", 0x1A, { 0x13, 0x14, 0x15, 0x16, 0x17, 0x18 },
                { { From::Posed, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            { "Rakin' 'em In (motions)", 0x1A, { 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E },
                { { From::Posed, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            { "Speed Hockey (motions)", 0x2D, { 0x09, 0x0C, 0x0F, 0x12, 0x15, 0x18 },
                { { From::Character, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            { "Speed Hockey (motions)", 0x2D, { 0x0A, 0x0D, 0x10, 0x13, 0x16, 0x19 },
                { { From::Character, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            { "Speed Hockey (motions)", 0x2D, { 0x0B, 0x0E, 0x11, 0x14, 0x17, 0x1A },
                { { From::Character, 1, 0, 0 }, { From::Character, 2, 0, 0 } } },
            { "Slot Car Derby (cars)", 0x40, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_SLOT_CAR_HUES, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_SLOT_CAR_HUES, 'D' } } },
            { "Rakin' 'em In (machines)", 0x1A, { 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B },
                { { From::Picture, 1, 0, 0, {}, WALUIGI_RAKE_HUES }, { From::Picture, 2, 0, 0, {}, DAISY_RAKE_HUES } } },
            { "Shy Guy Says (balloons)", 0x41, { 0x21, 0x22, 0x23, 0x24, 0x25, 0x26 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_AFLOAT_HUES, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_AFLOAT_HUES, 'D' } } },
            { "Torpedo Targets (far heads)", 0x4A, { 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_FAR_HEAD_HUES }, { From::Made, 2, 0, 0, {}, DAISY_FAR_HEAD_HUES } } },
            { "Torpedo Targets (far heads, other side)", 0x4A, { 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F },
                { { From::Made, 1, 0, 0, {}, WALUIGI_FAR_HEAD_HUES }, { From::Made, 2, 0, 0, {}, DAISY_FAR_HEAD_HUES } } },
            { "Deep Sea Salvage (subs)", 0x4C, { 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 },
                { { From::Made, 1, 0, 0, {}, WALUIGI_SALVAGE_HUES, 'W' },
                  { From::Made, 2, 0, 0, {}, DAISY_SALVAGE_HUES, 'D' } } },
            { "Mecha-Marathon (Fly Guys)", 0x35, { 0x10, 0x11, 0x12, 0x13, 0x14, 0x15 },
                { { From::Picture, 1, 0, 0, {}, WALUIGI_FLY_GUY_HUES },
                  { From::Picture, 2, 0, 0, {}, DAISY_FLY_GUY_HUES } } },
            { "Mecha-Marathon (Fly Guys)", 0x35, { 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B },
                { { From::Picture, 1, 0, 0, {}, WALUIGI_FLY_GUY_HUES },
                  { From::Picture, 2, 0, 0, {}, DAISY_FLY_GUY_HUES } } },
            { "Mecha-Marathon (Fly Guys)", 0x35, { 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21 },
                { { From::Picture, 1, 0, 0, {}, WALUIGI_FLY_GUY_HUES },
                  { From::Picture, 2, 0, 0, {}, DAISY_FLY_GUY_HUES } } },
            { "Sky Pilots (pilots)", 0x2C, { 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D },
                { { From::Rider, 1, 0x08, 0xA2 }, { From::Rider, 2, 0x09, 0x03 } } },
            { "Sky Pilots (passengers)", 0x2C, { 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23 },
                { { From::Rider, 1, 0x08, 0xA2 }, { From::Rider, 2, 0x09, 0x03 } } },
        };

        // On MP3's thread, MP3's ROM in place: MP3's files of theirs.
        void take_mp3_files() {
            const std::span<const uint8_t> rom = recomp::get_rom();
            for (Set& s : sets) {
                for (int g = 0; g < 2; g++) {
                    const Source& from = s.guest[g];
                    const bool none = from.from == From::Character || from.from == From::Recoloured
                        || from.from == From::Head || from.from == From::Picture || from.from == From::Posed
                        || (from.from == From::Made && from.swaps.empty() && !from.head && !from.driver);
                    s.mp3[g] = none ? std::vector<uint8_t>{}
                        : guest_dirs::file_bytes(rom, guest_dirs::MP3_FS, from.mp3_dir, from.mp3_file);
                }
            }
        }

        // A picture file's pixels (MP1-3's layout, as name_picture_for's), w by h; empty if it is not one of 4 or 8
        // bits a pixel.
        struct Rgba { uint8_t r, g, b, a; };
        std::vector<Rgba> picture_pixels(const std::vector<uint8_t>& f, int& w, int& h) {
            w = rom_u16(f, 0x14);
            h = rom_u16(f, 0x16);
            const int bits = rom_u16(f, 0x18), colours = f.size() > 0x1A ? f[0x1A] : 0;
            const uint32_t pixels = rom_u32(f, 0x8), palette = rom_u32(f, 0xC);
            if ((bits != 4 && bits != 8) || w <= 0 || h <= 0 || w > 64 || h > 128
                || pixels + (size_t)w * h * bits / 8 > f.size() || palette + 2 * (size_t)colours > f.size()) {
                return {};
            }
            std::vector<Rgba> out;
            for (int i = 0; i < w * h; i++) {
                const int v = bits == 8 ? f[pixels + i] : f[pixels + i / 2] >> (i % 2 ? 0 : 4) & 15;
                const uint16_t c = v < colours ? rom_u16(f, palette + 2 * v) : 0;
                out.push_back({ (uint8_t)((c >> 11) * 255 / 31), (uint8_t)((c >> 6 & 31) * 255 / 31),
                    (uint8_t)((c >> 1 & 31) * 255 / 31), (uint8_t)((c & 1) * 255) });
            }
            return out;
        }

        // A model (FORM) of one texture: its BMP1's pixels (4 or 8 bits a pixel, indices in its PAL1) and its PAL1's
        // colours (RGBA8888 each). The chunks are found by their tags, each checked by its sizes; none if not so.
        struct Texture { size_t pixels = 0, palette = 0; int w = 0, h = 0, bits = 0, colours = 0; };
        Texture form_texture(const std::vector<uint8_t>& form) {
            Texture t;
            int textures = 0, palettes = 0;
            for (size_t at = 0; at + 12 <= form.size(); at++) {
                const uint32_t size = rom_u32(form, at + 4);
                if (memcmp(&form[at], "BMP1", 4) == 0 && size > 17 && at + 8 + size <= form.size()) {
                    const int w = rom_u16(form, at + 8 + 5), h = rom_u16(form, at + 8 + 7);
                    const int bits = w * h == 0 ? 0 : (int)((size - 17) * 8 / ((uint32_t)w * h));
                    if ((bits == 4 || bits == 8) && 17 + (uint32_t)w * h * bits / 8 == size) {
                        t.pixels = at + 8 + 17;
                        t.w = w;
                        t.h = h;
                        t.bits = bits;
                        textures++;
                    }
                }
                if (memcmp(&form[at], "PAL1", 4) == 0 && at + 8 + size <= form.size()
                    && 4 + 4 * (uint32_t)rom_u16(form, at + 10) == size) {
                    t.palette = at + 12;
                    t.colours = rom_u16(form, at + 10);
                    palettes++;
                }
            }
            return textures == 1 && palettes == 1 && t.colours <= (1 << t.bits) ? t : Texture{};
        }

        // A colour of a picture, and how many pixels have it.
        struct Colour { int r, g, b, a, n; };
        int apart(const Colour& a, const Colour& b) {
            return (a.r - b.r) * (a.r - b.r) + (a.g - b.g) * (a.g - b.g) + (a.b - b.b) * (a.b - b.b)
                + (a.a - b.a) * (a.a - b.a);
        }
        size_t nearest(const std::vector<Colour>& colours, const Colour& c) {
            size_t best = 0;
            for (size_t i = 1; i < colours.size(); i++) {
                best = apart(colours[i], c) < apart(colours[best], c) ? i : best;
            }
            return best;
        }
        // `colours` merged till there are `fit`: each time the two the least apart, weighed by the pixels of the fewer
        // of the two (so a colour no pixel has goes first).
        void merge(std::vector<Colour>& colours, size_t fit) {
            while (colours.size() > fit && colours.size() > 1) {
                size_t a = 0, b = 1;
                int64_t best = -1; // not a long, which is 32 bits on Windows and 64 on Linux
                for (size_t i = 0; i < colours.size(); i++) {
                    for (size_t j = i + 1; j < colours.size(); j++) {
                        const int64_t d = (int64_t)apart(colours[i], colours[j]) * std::min(colours[i].n, colours[j].n);
                        if (best < 0 || d < best) {
                            best = d;
                            a = i;
                            b = j;
                        }
                    }
                }
                Colour& m = colours[a];
                const Colour o = colours[b];
                const bool unused = m.n + o.n == 0; // neither has a pixel: halfway
                const int mw = unused ? 1 : m.n, ow = unused ? 1 : o.n;
                m = { (m.r * mw + o.r * ow) / (mw + ow), (m.g * mw + o.g * ow) / (mw + ow),
                    (m.b * mw + o.b * ow) / (mw + ow), (m.a * mw + o.a * ow) / (mw + ow), m.n + o.n };
                colours.erase(colours.begin() + b);
            }
        }

        bool own_names(std::vector<uint8_t>& form, char last);

        // Day at the Races' bubble of a character (`bubble`, decoded) with MP3's head picture (`head`, decoded) in it,
        // as a file of no compression; empty if either is not as expected. The bubble's own colours are those of its
        // top and bottom four rows (clear, its outline, its inside and the blends between them). Its ring, the pixels
        // of those joined to the outside but its inside's, stays, and the rest is made its inside (the colour left of
        // the head). The head goes where the old one was, in the palette's other entries: its colours merged, the
        // nearest first, till they fit. Its texture's and palette's names end in `last` (own_names): each character's
        // bubble names its own (111_ruige, Luigi's), and with Luigi playing too, one of the two was drawn for both.
        std::vector<uint8_t> bubble_with(std::vector<uint8_t> bubble, const std::vector<uint8_t>& head, char last) {
            const Texture t = form_texture(bubble);
            int hw = 0, hh = 0;
            const std::vector<Rgba> face = picture_pixels(head, hw, hh);
            if (t.pixels == 0 || t.w < 16 || t.h < 16 || face.empty() || hw > t.w || hh > t.h) {
                return {};
            }
            auto get = [&](int x, int y) -> int {
                const size_t i = (size_t)y * t.w + x;
                return t.bits == 8 ? bubble[t.pixels + i] : bubble[t.pixels + i / 2] >> (i % 2 ? 0 : 4) & 15;
            };
            auto put = [&](int x, int y, int v) {
                const size_t i = (size_t)y * t.w + x;
                uint8_t& b = bubble[t.pixels + (t.bits == 8 ? i : i / 2)];
                b = t.bits == 8 ? (uint8_t)v : i % 2 ? (uint8_t)((b & 0xF0) | v) : (uint8_t)((b & 0x0F) | v << 4);
            };
            auto valid = [&](int v) { return v < t.colours; };
            std::vector<bool> own(t.colours);
            for (int y = 0; y < t.h; y++) {
                for (int x = 0; x < t.w && (y < 4 || y >= t.h - 4); x++) {
                    if (!valid(get(x, y))) {
                        return {};
                    }
                    own[get(x, y)] = true;
                }
            }
            const int inside = get(3, t.h / 2);
            if (!valid(inside) || !own[inside]) {
                return {};
            }
            // The ring: from the clear outside, through the bubble's colours but its inside.
            std::vector<bool> ring(t.w * t.h);
            std::vector<std::pair<int, int>> todo;
            for (int y = 0; y < t.h; y++) {
                for (int x = 0; x < t.w; x++) {
                    if ((x == 0 || y == 0 || x == t.w - 1 || y == t.h - 1) && get(x, y) == 0) {
                        ring[y * t.w + x] = true;
                        todo.push_back({ x, y });
                    }
                }
            }
            while (!todo.empty()) {
                const auto [x, y] = todo.back();
                todo.pop_back();
                const int next[4][2] = { { x - 1, y }, { x + 1, y }, { x, y - 1 }, { x, y + 1 } };
                for (const auto& [nx, ny] : next) {
                    if (nx >= 0 && ny >= 0 && nx < t.w && ny < t.h && !ring[ny * t.w + nx] && valid(get(nx, ny))
                        && own[get(nx, ny)] && get(nx, ny) != inside) {
                        ring[ny * t.w + nx] = true;
                        todo.push_back({ nx, ny });
                    }
                }
            }
            int x0 = t.w, y0 = t.h, x1 = 0, y1 = 0;
            for (int y = 0; y < t.h; y++) {
                for (int x = 0; x < t.w; x++) {
                    if (ring[y * t.w + x] || get(x, y) == inside) {
                        continue;
                    }
                    if (!valid(get(x, y)) || !own[get(x, y)]) {
                        x0 = std::min(x0, x);
                        y0 = std::min(y0, y);
                        x1 = std::max(x1, x + 1);
                        y1 = std::max(y1, y + 1);
                    }
                    put(x, y, inside);
                }
            }
            std::vector<int> free;
            for (int i = 0; i < t.colours; i++) {
                if (!own[i]) {
                    free.push_back(i);
                }
            }
            // The head's colours, merged till they fit.
            std::vector<Colour> colours;
            for (const Rgba& p : face) {
                if (p.a == 0) {
                    continue;
                }
                auto c = std::find_if(colours.begin(), colours.end(),
                    [&](const Colour& c) { return c.r == p.r && c.g == p.g && c.b == p.b; });
                if (c == colours.end()) {
                    colours.push_back({ p.r, p.g, p.b, 255, 1 });
                }
                else {
                    c->n++;
                }
            }
            merge(colours, free.size());
            if (colours.empty() || colours.size() > free.size()) {
                return {};
            }
            for (size_t i = 0; i < colours.size(); i++) {
                uint8_t* p = &bubble[t.palette + 4 * free[i]];
                p[0] = (uint8_t)colours[i].r;
                p[1] = (uint8_t)colours[i].g;
                p[2] = (uint8_t)colours[i].b;
                p[3] = 0xFF;
            }
            // Centred on the old head (or the bubble, if it had none).
            if (x1 <= x0) {
                x0 = 0, y0 = 0, x1 = t.w, y1 = t.h;
            }
            const int left = std::clamp((x0 + x1 - hw) / 2, 0, t.w - hw);
            const int top = std::clamp((y0 + y1 - hh) / 2, 0, t.h - hh);
            for (int y = 0; y < hh; y++) {
                for (int x = 0; x < hw; x++) {
                    const Rgba& p = face[y * hw + x];
                    if (p.a == 0) {
                        continue;
                    }
                    put(left + x, top + y, free[nearest(colours, { p.r, p.g, p.b, 255, 0 })]);
                }
            }
            if (!own_names(bubble, last)) {
                return {};
            }
            std::vector<uint8_t> out(8);
            put_u32(&out[0], (uint32_t)bubble.size());
            out.insert(out.end(), bubble.begin(), bubble.end());
            return out;
        }

        // Daisy's or Waluigi's bubble (GuestBubble): `bubble`, another character's (decoded), in their colours with the head
        // of `portrait` (MP3's, decoded) in it, as a file of no compression; empty if either is not as expected. The
        // palette grows to hold the head's colours as they are: the six's have 17, of which the old head had twelve. Named
        // their own, as bubble_with's.
        std::vector<uint8_t> guest_bubble(std::vector<uint8_t> bubble, const std::vector<uint8_t>& portrait, const GuestBubble& guest,
            char last) {
            constexpr int SIZE = 32, OWN = 5; // the clear colour and the bubble's four
            const Texture t = form_texture(bubble);
            int w = 0, h = 0;
            const std::vector<Rgba> face = picture_pixels(portrait, w, h);
            if (t.pixels == 0 || t.w != SIZE || t.h != SIZE || t.bits != 8 || t.colours < OWN || w != SIZE || h != SIZE
                || face.empty() || !own_names(bubble, last)) {
                return {};
            }
            std::vector<uint32_t> colours(guest.colours, guest.colours + OWN - 1); // the palette's from its second
            auto put = [&](int x, int y, uint32_t colour) {
                const auto c = std::find(colours.begin() + OWN - 1, colours.end(), colour); // not the bubble's own
                bubble[t.pixels + y * SIZE + x] = (uint8_t)(c - colours.begin() + 1);
                if (c == colours.end()) {
                    colours.push_back(colour);
                }
            };
            for (int i = 0; i < SIZE * SIZE; i++) {
                uint8_t& p = bubble[t.pixels + i];
                p = std::min<uint8_t>(p, OWN - 1);
            }
            for (const BubbleRow& row : guest.rows) {
                for (int x = row.left; x < row.right; x++) {
                    const Rgba& p = face[row.from * SIZE + guest.columns[x - guest.first]];
                    put(x, row.y, (uint32_t)p.r << 16 | p.g << 8 | p.b);
                }
            }
            for (const BubbleInk& ink : guest.inks) {
                for (const BubblePoint& p : ink.points) {
                    put(p.x, p.y, ink.colour);
                }
            }
            if (colours.size() > 255) {
                return {};
            }
            std::vector<uint8_t> palette(4 * colours.size());
            for (size_t i = 0; i < colours.size(); i++) {
                put_u32(&palette[4 * i], colours[i] << 8 | 0xFF);
            }
            // The PAL1 (its size, its id, its count, the colours) and the FORM's size, with it.
            const auto rest = bubble.begin() + t.palette + 4;
            bubble.insert(bubble.erase(rest, rest + 4 * (t.colours - 1)), palette.begin(), palette.end());
            put_u32(&bubble[t.palette - 8], (uint32_t)(4 + 4 + palette.size()));
            put_u16(&bubble[t.palette - 2], (uint16_t)(1 + colours.size()));
            put_u32(&bubble[4], (uint32_t)bubble.size() - 8);
            std::vector<uint8_t> out(8);
            put_u32(&out[0], (uint32_t)bubble.size());
            out.insert(out.end(), bubble.begin(), bubble.end());
            return out;
        }

        // A model's (FORM's) textures, each BMP1 in the file's order: one of colour indices (format 0x28, 4 or 8 bits
        // a pixel) with its pixels and its palette, the PAL1 of the id it names (RGBA8888 each); another kind with
        // none (pixels 0). The chunks are walked as the games do: a tag, a size, the data, padded to an even size.
        // Empty if the file is not so.
        std::vector<Texture> form_textures(const std::vector<uint8_t>& form, size_t* colour_chunk = nullptr) {
            if (form.size() < 12 || memcmp(form.data(), "FORM", 4) != 0) {
                return {};
            }
            std::vector<Texture> out;
            std::map<uint16_t, std::pair<size_t, int>> palettes; // id: colours' offset, count
            for (size_t at = 12; at + 8 <= form.size();) {
                const uint32_t size = rom_u32(form, at + 4);
                const size_t data = at + 8;
                if (size > form.size() - data) {
                    return {};
                }
                if (memcmp(&form[at], "PAL1", 4) == 0 && size >= 4 && 4 + 4 * (uint32_t)rom_u16(form, data + 2) == size) {
                    palettes[rom_u16(form, data)] = { data + 4, rom_u16(form, data + 2) };
                }
                if (memcmp(&form[at], "COL1", 4) == 0 && colour_chunk != nullptr && size >= 2
                    && 2 + 4 * (uint32_t)rom_u16(form, data) <= size) {
                    *colour_chunk = data;
                }
                if (memcmp(&form[at], "BMP1", 4) == 0) {
                    Texture t;
                    const int w = size >= 17 ? rom_u16(form, data + 5) : 0, h = size >= 17 ? rom_u16(form, data + 7) : 0;
                    const uint32_t bytes = rom_u32(form, data + 13);
                    const int bits = w * h == 0 ? 0 : (int)(bytes * 8 / ((uint32_t)w * h));
                    if (form[data + 3] == 0x28 && (bits == 4 || bits == 8) && (uint32_t)w * h * bits / 8 == bytes
                        && 17 + bytes == size) {
                        t = { data + 17, rom_u16(form, data + 9), w, h, bits, 0 }; // palette: its id till all are read
                    }
                    out.push_back(t);
                }
                at = data + size + (size & 1);
            }
            for (Texture& t : out) {
                const auto p = palettes.find((uint16_t)t.palette);
                if (t.pixels != 0 && p != palettes.end() && p->second.second <= (1 << t.bits)) {
                    t.palette = p->second.first;
                    t.colours = p->second.second;
                }
                else {
                    t = {};
                }
            }
            return out;
        }

        // `form`'s texture `to` made `mp3`'s texture `from` (of one bits a pixel, and of one size or `from` a bigger one
        // of the same shape, each of `to`'s pixels its nearest): its pixels, and its colours, merged as bubble_with's
        // when `to`'s palette has fewer. False if they are not alike.
        bool swap_texture(std::vector<uint8_t>& form, const Texture& to, const std::vector<uint8_t>& mp3,
            const Texture& from) {
            if (to.pixels == 0 || from.pixels == 0 || to.w == 0 || to.h == 0 || to.w > from.w
                || to.w * from.h != to.h * from.w || to.bits != from.bits) {
                return false;
            }
            const size_t count = (size_t)to.w * to.h;
            // `from`'s pixel i of `to`'s: the one of its place.
            auto index = [&](const std::vector<uint8_t>& f, const Texture& t, size_t i) -> int {
                i = (i / to.w * t.h / to.h) * t.w + i % to.w * t.w / to.w;
                return t.bits == 8 ? f[t.pixels + i] : f[t.pixels + i / 2] >> (i % 2 ? 0 : 4) & 15;
            };
            std::vector<Colour> colours;
            for (int c = 0; c < from.colours; c++) {
                const uint8_t* p = &mp3[from.palette + 4 * c];
                colours.push_back({ p[0], p[1], p[2], p[3], 0 });
            }
            for (size_t i = 0; i < count; i++) {
                const int v = index(mp3, from, i);
                if (v >= from.colours) {
                    return false;
                }
                colours[v].n++;
            }
            const std::vector<Colour> own = colours;
            merge(colours, (size_t)to.colours);
            for (int c = 0; c < to.colours; c++) {
                const Colour& k = colours[std::min((size_t)c, colours.size() - 1)];
                uint8_t* p = &form[to.palette + 4 * c];
                p[0] = (uint8_t)k.r;
                p[1] = (uint8_t)k.g;
                p[2] = (uint8_t)k.b;
                p[3] = (uint8_t)k.a;
            }
            for (size_t i = 0; i < count; i++) {
                const int v = (int)nearest(colours, own[index(mp3, from, i)]);
                uint8_t& b = form[to.pixels + (to.bits == 8 ? i : i / 2)];
                b = to.bits == 8 ? (uint8_t)v : i % 2 ? (uint8_t)((b & 0xF0) | v) : (uint8_t)((b & 0x0F) | v << 4);
            }
            return true;
        }

        // A colour (RGB at `c`) turned by `h`, if its hue is in h's span and its saturation `grey` or more.
        void turn(uint8_t* c, const Hue& h, float grey = 0.2f) {
            combined_turn_hue(c, { h.from, h.to, h.hue, h.saturation, h.value }, grey);
        }

        // `form`'s textures' and palettes' names (a BMP1's and a PAL1's first halfword, an index into STRG: u16 count,
        // a length byte each, the strings) ending in `last`, as long as they were; or, where that would make two of
        // them alike (Sneak 'n' Snore's barrel's palettes m162_01, m162_06, m162_0b, each then m162_0W, and MP2 drew
        // the stamp in the stripes' palette), starting with it. False if a name is not there.
        bool own_names(std::vector<uint8_t>& form, char last) {
            if (form.size() < 12 || memcmp(form.data(), "FORM", 4) != 0) {
                return false;
            }
            std::vector<uint16_t> names;
            size_t strings = 0;
            for (size_t at = 12; at + 8 <= form.size();) {
                const uint32_t size = rom_u32(form, at + 4);
                const size_t data = at + 8;
                if (size > form.size() - data) {
                    return false;
                }
                if ((memcmp(&form[at], "BMP1", 4) == 0 || memcmp(&form[at], "PAL1", 4) == 0) && size >= 2) {
                    names.push_back(rom_u16(form, data));
                }
                if (memcmp(&form[at], "STRG", 4) == 0 && size >= 2) {
                    strings = data;
                }
                at = data + size + (size & 1);
            }
            if (strings == 0 || names.empty()) {
                return false;
            }
            const uint16_t count = rom_u16(form, strings);
            std::vector<std::pair<size_t, size_t>> spans; // each name's start and length
            for (uint16_t name : names) {
                if (name >= count || form[strings + 2 + name] == 0) {
                    return false;
                }
                size_t at = strings + 2 + count;
                for (uint16_t i = 0; i < name; i++) {
                    at += form[strings + 2 + i];
                }
                const size_t length = form[strings + 2 + name];
                if (at + length > form.size()) {
                    return false;
                }
                spans.push_back({ at, length });
            }
            // A name ending in `last`.
            auto ending = [&](const std::pair<size_t, size_t>& n) {
                std::string t((const char*)&form[n.first], n.second);
                t.back() = last;
                return t;
            };
            bool first = false;
            for (size_t a = 0; a < spans.size() && !first; a++) {
                for (size_t b = 0; b < spans.size() && !first; b++) {
                    first = spans[a].first != spans[b].first && ending(spans[a]) == ending(spans[b]);
                }
            }
            for (const auto& [at, length] : spans) {
                form[first ? at : at + length - 1] = (uint8_t)last;
            }
            return true;
        }

        // A Picture file: `f` (another character's, decoded, of picture_pixels' layout) with its palette's colours turned
        // by `hues`, the pale ones too (a balloon's highlight, of saturation 0.13), as a file of no compression; empty if
        // it is not one.
        std::vector<uint8_t> turned_picture(std::vector<uint8_t> f, std::span<const Hue> hues) {
            int w = 0, h = 0;
            if (f.size() < 0x1C || picture_pixels(f, w, h).empty()) {
                return {};
            }
            const uint32_t palette = rom_u32(f, 0xC);
            for (int i = 0; i < f[0x1A]; i++) {
                const uint16_t c = rom_u16(f, palette + 2 * i);
                uint8_t rgb[3] = { (uint8_t)((c >> 11) * 255 / 31), (uint8_t)((c >> 6 & 31) * 255 / 31),
                    (uint8_t)((c >> 1 & 31) * 255 / 31) };
                for (const Hue& hue : hues) {
                    turn(rgb, hue, 0.05f);
                }
                put_u16(&f[palette + 2 * i], (uint16_t)((rgb[0] * 31 + 127) / 255 << 11 | (rgb[1] * 31 + 127) / 255 << 6
                    | (rgb[2] * 31 + 127) / 255 << 1 | (c & 1)));
            }
            std::vector<uint8_t> out(8);
            put_u32(&out[0], (uint32_t)f.size());
            out.insert(out.end(), f.begin(), f.end());
            return out;
        }

        std::vector<uint8_t> with_head(const std::vector<uint8_t>& form, const std::vector<uint8_t>& guest, const Head& head,
            bool their_names = false);
        std::vector<uint8_t> with_driver(const std::vector<uint8_t>& form, const std::vector<uint8_t>& guest,
            const Driver& driver);
        // A Made or Recoloured file: `form` (an MP2 character's, decoded) with `from`'s head and swaps from `model`
        // (decoded: MP3's model, or another MP2 character's) and its hues, as a file of no compression; empty if a
        // texture is not as expected.
        std::vector<uint8_t> made(std::vector<uint8_t> form, const Source& from, const std::vector<uint8_t>& model) {
            if (from.head) {
                form = with_head(form, model, *from.head, true);
                if (form.empty()) {
                    return {};
                }
            }
            if (from.driver) {
                form = with_driver(form, model, *from.driver);
                if (form.empty()) {
                    return {};
                }
            }
            size_t colour_chunk = 0;
            const std::vector<Texture> textures = form_textures(form, &colour_chunk);
            if (!from.swaps.empty()) {
                const std::vector<Texture> theirs = form_textures(model);
                for (const Swap& s : from.swaps) {
                    if ((size_t)s.texture >= textures.size() || (size_t)s.from_texture >= theirs.size()
                        || !swap_texture(form, textures[s.texture], model, theirs[s.from_texture])) {
                        return {};
                    }
                }
            }
            for (const Hue& h : from.hues) {
                if (h.texture < 0 && colour_chunk == 0) {
                    return {};
                }
                if (h.texture >= 0 && ((size_t)h.texture >= textures.size() || textures[h.texture].pixels == 0)) {
                    return {};
                }
                const size_t at = h.texture < 0 ? colour_chunk + 2 : textures[h.texture].palette;
                const int count = h.texture < 0 ? rom_u16(form, colour_chunk) : textures[h.texture].colours;
                for (int c = 0; c < count; c++) {
                    turn(&form[at + 4 * c], h);
                }
            }
            for (const Flip& f : from.flips) {
                if ((size_t)f.texture >= textures.size() || textures[f.texture].pixels == 0 || f.x < 0 || f.y < 0
                    || f.x + f.w > textures[f.texture].w || f.y + f.h > textures[f.texture].h) {
                    return {};
                }
                const Texture& t = textures[f.texture];
                auto at = [&](int x, int y) -> std::pair<size_t, int> { // a pixel's byte, its shift
                    const size_t i = (size_t)y * t.w + x;
                    return t.bits == 8 ? std::pair{ t.pixels + i, 0 } : std::pair{ t.pixels + i / 2, i % 2 ? 0 : 4 };
                };
                const int mask = t.bits == 8 ? 0xFF : 0x0F;
                for (int y = 0; y < (f.across ? f.h : f.h / 2); y++) {
                    for (int x = 0; x < (f.across ? f.w / 2 : f.w); x++) {
                        const auto [a, sa] = at(f.x + x, f.y + y);
                        const auto [b, sb] = f.across ? at(f.x + f.w - 1 - x, f.y + y) : at(f.x + x, f.y + f.h - 1 - y);
                        const int va = form[a] >> sa & mask, vb = form[b] >> sb & mask;
                        form[a] = (uint8_t)((form[a] & ~(mask << sa)) | vb << sa);
                        form[b] = (uint8_t)((form[b] & ~(mask << sb)) | va << sb);
                    }
                }
            }
            if (from.own_name != 0 && !own_names(form, from.own_name)) {
                return {};
            }
            std::vector<uint8_t> out(8);
            put_u32(&out[0], (uint32_t)form.size());
            out.insert(out.end(), form.begin(), form.end());
            return out;
        }

        // A model (FORM "HBIN") as its chunks, in order: each a tag and its data, padded to an even size in the file.
        // Empty if it is not one.
        struct Chunk { std::string tag; std::vector<uint8_t> data; };
        std::vector<Chunk> form_chunks(const std::vector<uint8_t>& form) {
            if (form.size() < 12 || memcmp(form.data(), "FORM", 4) != 0 || memcmp(&form[8], "HBIN", 4) != 0) {
                return {};
            }
            std::vector<Chunk> out;
            for (size_t at = 12; at + 8 <= form.size();) {
                const uint32_t size = rom_u32(form, at + 4);
                if (at + 8 + size > form.size()) {
                    return {};
                }
                out.push_back({ std::string((const char*)&form[at], 4),
                    std::vector<uint8_t>(form.begin() + at + 8, form.begin() + at + 8 + size) });
                at += 8 + size + (size & 1);
            }
            return out;
        }
        // The chunks as a model in a file of no compression.
        std::vector<uint8_t> form_file(const std::vector<Chunk>& chunks) {
            std::vector<uint8_t> out(8 + 12);
            memcpy(&out[8], "FORM", 4);
            memcpy(&out[16], "HBIN", 4);
            for (const Chunk& c : chunks) {
                const size_t at = out.size();
                out.resize(at + 8 + c.data.size() + (c.data.size() & 1));
                memcpy(&out[at], c.tag.data(), 4);
                put_u32(&out[at + 4], (uint32_t)c.data.size());
                std::copy(c.data.begin(), c.data.end(), out.begin() + at + 8);
            }
            put_u32(&out[0], (uint32_t)(out.size() - 8));
            put_u32(&out[12], (uint32_t)(out.size() - 16));
            return out;
        }

        // Speed Hockey's cars (dir 0x2D, 0x1B-0x20) are each character's low model's textures on a small posed body of
        // their own (head, torso, gloves, shoes); Wario's even keeps Luigi's object names. A guest's is the car of the
        // one who looks the most like them made theirs: Peach's with Daisy's low model's textures (MP3's, Peach's
        // layout), or Luigi's with Waluigi's face, his colours and his cap's emblem. Each is then named its own
        // (own_named): with Peach's own car in the game too, Daisy's wore Peach's dress and crown.
        //
        // A model's chunks, as MP2 and MP3 have them: BMP1 a texture (u16 id, u8 1, u8 format, 0x28 4 bits a pixel,
        // u8 colours, u16 w, h, u16 its PAL1's id, u16 0, u32 pixel bytes, the pixels, the left one the high nibble);
        // PAL1 a palette (u16 id, u16 count, RGBA8888 each); COL1 the materials' colours (u16 count, RGBA each); VTX1
        // the vertices (u16 count, u16, f32 scale, 9 bytes each: s16 x, y, z, s8 a normal's); FAC1 the faces (u16
        // count, 5 bytes, then each: u8, u8 kind, 0x16 three corners or 0x35 four, 12 bytes a corner: u16 vertex, u16
        // colour, f32 u, v; then u16 material, s16 attribute (ATR1's, its texture), -1 none; one byte at the end).
        struct Car {
            std::vector<Chunk> chunks;
            Chunk* chunk(const char* tag, int id = -1) {
                for (Chunk& c : chunks) {
                    if (c.tag == tag && (id < 0 || rom_u16(c.data, 0) == id)) {
                        return &c;
                    }
                }
                return nullptr;
            }
            // A texture's palette; null if there is none.
            Chunk* palette(const Chunk& texture) { return chunk("PAL1", rom_u16(texture.data, 9)); }
        };
        bool four_bits(const Chunk* texture) {
            return texture && texture->data.size() > 17 && texture->data[3] == 0x28
                && texture->data.size() == 17 + (size_t)rom_u16(texture->data, 5) * rom_u16(texture->data, 7) / 2;
        }
        int pixel(const Chunk& texture, int i) { return texture.data[17 + i / 2] >> (i % 2 ? 0 : 4) & 15; }
        void put_pixel(Chunk& texture, int i, int v) {
            uint8_t& b = texture.data[17 + i / 2];
            b = i % 2 ? (uint8_t)((b & 0xF0) | v) : (uint8_t)((b & 0x0F) | v << 4);
        }
        // A palette's entry of colour `rgb` (0xRRGGBB), or -1.
        int entry(const Chunk& palette, uint32_t rgb) {
            for (int i = 0; i < rom_u16(palette.data, 2) && 4 + 4 * (size_t)i + 4 <= palette.data.size(); i++) {
                if (rom_u32(palette.data, 4 + 4 * i) >> 8 == rgb) {
                    return i;
                }
            }
            return -1;
        }
        // Colours `from` made `to` (0xRRGGBB each), in a palette or (at = 2) COL1; how many.
        int recolour(Chunk& colours, std::initializer_list<std::pair<uint32_t, uint32_t>> from_to, size_t at = 4) {
            int n = 0;
            const int count = rom_u16(colours.data, at == 4 ? 2 : 0);
            for (int i = 0; i < count && at + 4 * (size_t)i + 4 <= colours.data.size(); i++) {
                uint8_t* c = &colours.data[at + 4 * i];
                for (const auto& [from, to] : from_to) {
                    if ((uint32_t)(c[0] << 16 | c[1] << 8 | c[2]) == from) {
                        c[0] = (uint8_t)(to >> 16);
                        c[1] = (uint8_t)(to >> 8);
                        c[2] = (uint8_t)to;
                        n++;
                        break;
                    }
                }
            }
            return n;
        }
        // A car's texture made a guest's of the same size: its pixels and its palette's colours, the car's ids kept.
        bool put_texture(Car& car, Chunk& texture, Car& guest, const Chunk& theirs) {
            Chunk* palette = car.palette(texture);
            const Chunk* their_palette = guest.palette(theirs);
            if (!palette || !their_palette || !four_bits(&texture) || !four_bits(&theirs)
                || texture.data.size() != theirs.data.size() || rom_u32(texture.data, 5) != rom_u32(theirs.data, 5)) {
                return false;
            }
            std::copy(theirs.data.begin() + 2, theirs.data.begin() + 9, texture.data.begin() + 2);
            std::copy(theirs.data.begin() + 11, theirs.data.end(), texture.data.begin() + 11);
            palette->data.resize(2);
            palette->data.insert(palette->data.end(), their_palette->data.begin() + 2, their_palette->data.end());
            return true;
        }
        struct Face { size_t corners; int count; uint16_t material; int16_t attribute; };
        std::vector<Face> faces(const Chunk& fac) {
            std::vector<Face> out;
            size_t at = 7;
            for (int i = 0; i < rom_u16(fac.data, 0); i++) {
                const int count = at + 2 > fac.data.size() ? 0 : fac.data[at + 1] == 0x16 ? 3 : fac.data[at + 1] == 0x35 ? 4 : 0;
                const size_t corners = at + 2;
                at = corners + 12 * count + 4;
                if (count == 0 || at > fac.data.size()) {
                    return {};
                }
                out.push_back({ corners, count, rom_u16(fac.data, at - 4), (int16_t)rom_u16(fac.data, at - 2) });
            }
            return at + 1 == fac.data.size() ? out : std::vector<Face>{};
        }
        // The faces of a mesh (`count` from `first`) made to cover nothing: each one's corners all its first. MP2 draws
        // a mesh without its own transform (each of its 5049 has one at rest), so a scale of 0 there hides nothing; on
        // a group it hides all the group holds. False if they are not there.
        bool hide_faces(Chunk& fac, size_t first, size_t count) {
            const std::vector<Face> all = faces(fac);
            if (first + count > all.size()) {
                return false;
            }
            for (size_t f = first; f < first + count; f++) {
                const auto corner = fac.data.begin() + all[f].corners;
                for (int i = 1; i < all[f].count; i++) {
                    std::copy(corner, corner + 12, corner + 12 * i);
                }
            }
            return true;
        }
        float corner_float(const Chunk& fac, size_t at) {
            const uint32_t bits = rom_u32(fac.data, at);
            float f;
            memcpy(&f, &bits, 4);
            return f;
        }
        void put_corner_float(Chunk& fac, size_t at, float f) {
            uint32_t bits;
            memcpy(&bits, &f, 4);
            put_u32(&fac.data[at], bits);
        }
        int16_t vertex(const Chunk& vtx, int v, int axis) { return (int16_t)rom_u16(vtx.data, 8 + 9 * (size_t)v + 2 * axis); }
        // Daisy's: Peach's car, each texture her low model's of its size (her face, crown, dress; the 4x32 strip, the
        // gloves' and dress's, stays Peach's, her pink made Daisy's yellow: Daisy's has skin where the car has gloves).
        // Its hair (material 2, of COL1's three yellows) her auburn, and cut to a bob: what of it hangs below the face
        // (its lowest vertex, y -165) is pressed up to 15%.
        std::vector<uint8_t> daisy_car(const std::vector<uint8_t>& peach, const std::vector<uint8_t>& daisy) {
            Car car{ form_chunks(peach) }, guest{ form_chunks(daisy) };
            Chunk *col = car.chunk("COL1"), *vtx = car.chunk("VTX1"), *fac = car.chunk("FAC1");
            if (car.chunks.empty() || guest.chunks.empty() || !col || !vtx || !fac) {
                return {};
            }
            std::set<const Chunk*> used;
            for (Chunk& texture : car.chunks) {
                if (texture.tag != "BMP1") {
                    continue;
                }
                const Chunk* theirs = nullptr;
                for (const Chunk& c : guest.chunks) {
                    if (!theirs && c.tag == "BMP1" && !used.count(&c) && rom_u32(c.data, 5) == rom_u32(texture.data, 5)) {
                        theirs = &c;
                    }
                }
                if (!theirs) {
                    return {};
                }
                used.insert(theirs);
                Chunk* palette = car.palette(texture);
                const bool strip = rom_u16(texture.data, 5) == 4 && rom_u16(texture.data, 7) == 32;
                if (strip ? !palette || recolour(*palette, { { 0xFB93D1, 0xEFCA11 } }) == 0
                    : !put_texture(car, texture, guest, *theirs)) {
                    return {};
                }
            }
            if (recolour(*col, { { 0x7F7F00, 0x5C2600 }, { 0xB2B200, 0xBB4800 }, { 0xFEFFA7, 0xE37B25 } }, 2) == 0) {
                return {};
            }
            constexpr int HAIR = 2, CHIN = -165;
            const std::vector<Face> all = faces(*fac);
            std::set<int> hair, other;
            for (const Face& f : all) {
                for (int i = 0; i < f.count; i++) {
                    (f.material == HAIR && f.attribute < 0 ? hair : other).insert(rom_u16(fac->data, f.corners + 12 * i));
                }
            }
            int pressed = 0;
            for (int v : hair) {
                const int y = vertex(*vtx, v, 1);
                if (!other.count(v) && y < CHIN && 8 + 9 * (size_t)v + 4 <= vtx->data.size()) {
                    const int16_t to = (int16_t)(CHIN + (y - CHIN) * 0.15);
                    vtx->data[8 + 9 * v + 2] = (uint8_t)(to >> 8);
                    vtx->data[8 + 9 * v + 3] = (uint8_t)to;
                    pressed++;
                }
            }
            return all.empty() || pressed == 0 ? std::vector<uint8_t>{} : form_file(car.chunks);
        }

        // Waluigi's: Luigi's car, the slim one (his MP3 model is built on Luigi's skeleton, its objects of the same
        // names; on Wario's, squat and wide, he was squashed). Its face (texture 0xC, ATR1's attribute 1) his low
        // model's 0x1F, drawn on the face's front as seen from ahead: each face of it that lies in front (each corner
        // past z 400, sampling more than a few texels) takes its corners' u and v from their x and y across the
        // front's box. The nose (the box reaching past z 990) his pink, a 16th colour of the face's palette in a
        // corner the front never samples (its chin is narrower than its brow); the rest of the head the face is on
        // (ears, sides, jaw) a texel of his skin. Its body (0xB): Luigi's greens his purples, the blues his black,
        // the shoes his orange, the hair and skin his; and the cap's L his Γ in yellow: the cap's front is drawn with
        // the texture turned a quarter, so the L, mirrored across its circle, is a Γ.
        std::vector<uint8_t> waluigi_car(const std::vector<uint8_t>& luigi, const std::vector<uint8_t>& waluigi) {
            Car car{ form_chunks(luigi) }, guest{ form_chunks(waluigi) };
            Chunk *face = car.chunk("BMP1", 0xC), *body = car.chunk("BMP1", 0xB), *atr = car.chunk("ATR1");
            Chunk *vtx = car.chunk("VTX1"), *fac = car.chunk("FAC1");
            const Chunk* their_face = guest.chunk("BMP1", 0x1F);
            constexpr int FACE = 1; // ATR1's attribute of texture 0xC: u16 count, 13 bytes each, its texture at 10
            if (!face || !body || !atr || !vtx || !fac || !four_bits(body) || rom_u32(body->data, 5) != (64u << 16 | 64)
                || atr->data.size() < 2 + 13 * (FACE + 1) || rom_u16(atr->data, 2 + 13 * FACE + 10) != 0xC
                || !their_face || rom_u32(their_face->data, 5) != (64u << 16 | 64)
                || !put_texture(car, *face, guest, *their_face)) {
                return {};
            }
            Chunk *face_palette = car.palette(*face), *body_palette = car.palette(*body);
            const int skin = face_palette ? entry(*face_palette, 0xE19556) : -1;
            if (!face_palette || !body_palette || skin < 0 || rom_u16(face_palette->data, 2) != 15
                || face_palette->data.size() != 4 + 4 * 15) {
                return {};
            }
            int skin_at = -1;
            for (int i = 21 * 64; i < 64 * 64 && skin_at < 0; i++) {
                skin_at = pixel(*face, i) == skin ? i : -1;
            }
            constexpr int NOSE_X = 62, NOSE_Y = 62;
            face_palette->data[2] = 0;
            face_palette->data[3] = 16;
            face_palette->data.insert(face_palette->data.end(), { 0xED, 0x1A, 0x72, 0xFF });
            for (int y = NOSE_Y - 1; y <= NOSE_Y + 1; y++) {
                for (int x = NOSE_X - 1; x <= NOSE_X + 1; x++) {
                    put_pixel(*face, y * 64 + x, 15);
                }
            }
            // Each face of the face texture's: its part, and the front's box.
            enum Part { OTHER, FRONT, NOSE };
            const std::vector<Face> all = faces(*fac);
            std::vector<Part> part(all.size(), OTHER);
            int x0 = 1 << 30, x1 = -(1 << 30), y0 = 1 << 30, y1 = -(1 << 30), fronts = 0, noses = 0;
            const size_t vertices = rom_u16(vtx->data, 0);
            for (size_t f = 0; f < all.size(); f++) {
                if (all[f].attribute != FACE) {
                    continue;
                }
                // Not near and far: the Windows headers define both as macros.
                int nearest = 1 << 30, farthest = -(1 << 30);
                float span = 0;
                for (int i = 0; i < all[f].count; i++) {
                    const size_t a = all[f].corners + 12 * i;
                    const int v = rom_u16(fac->data, a);
                    if ((size_t)v >= vertices || 8 + 9 * (size_t)v + 6 > vtx->data.size()) {
                        return {};
                    }
                    nearest = std::min<int>(nearest, vertex(*vtx, v, 2));
                    farthest = std::max<int>(farthest, vertex(*vtx, v, 2));
                    for (int j = 0; j < all[f].count; j++) {
                        const size_t b = all[f].corners + 12 * j;
                        span = std::max(span, std::abs(corner_float(*fac, a + 4) - corner_float(*fac, b + 4))
                            + std::abs(corner_float(*fac, a + 8) - corner_float(*fac, b + 8)));
                    }
                }
                part[f] = farthest >= 990 ? NOSE : nearest >= 400 && span * 64 > 4 ? FRONT : OTHER;
                fronts += part[f] == FRONT;
                noses += part[f] == NOSE;
                for (int i = 0; i < all[f].count && part[f] == FRONT; i++) {
                    const int v = rom_u16(fac->data, all[f].corners + 12 * i);
                    x0 = std::min<int>(x0, vertex(*vtx, v, 0));
                    x1 = std::max<int>(x1, vertex(*vtx, v, 0));
                    y0 = std::min<int>(y0, vertex(*vtx, v, 1));
                    y1 = std::max<int>(y1, vertex(*vtx, v, 1));
                }
            }
            if (skin_at < 0 || fronts == 0 || noses == 0 || x1 <= x0 || y1 <= y0) {
                return {};
            }
            for (size_t f = 0; f < all.size(); f++) {
                for (int i = 0; i < all[f].count && all[f].attribute == FACE; i++) {
                    const size_t at = all[f].corners + 12 * i;
                    const int v = rom_u16(fac->data, at);
                    float u = (NOSE_X + .5f) / 64, w = (NOSE_Y + .5f) / 64;
                    if (part[f] == FRONT) {
                        u = (float)(vertex(*vtx, v, 0) - x0) / (x1 - x0);
                        w = (float)(y1 - vertex(*vtx, v, 1)) / (y1 - y0);
                    }
                    else if (part[f] == OTHER) {
                        u = (skin_at % 64 + .5f) / 64;
                        w = (skin_at / 64 + .5f) / 64;
                    }
                    put_corner_float(*fac, at + 4, u);
                    put_corner_float(*fac, at + 8, w);
                }
            }
            // The emblem: the box of what is not the cap in the texture's top left (the circle, its outline, the L).
            const int cap = entry(*body_palette, 0x008E00), yellow = entry(*body_palette, 0xFDFF00);
            int ex0 = 64, ex1 = -1, ey0 = 64, ey1 = -1;
            for (int y = 0; y < 28; y++) {
                for (int x = 0; x < 20; x++) {
                    if (pixel(*body, y * 64 + x) != cap) {
                        ex0 = std::min(ex0, x);
                        ex1 = std::max(ex1, x);
                        ey0 = std::min(ey0, y);
                        ey1 = std::max(ey1, y);
                    }
                }
            }
            if (cap < 0 || yellow < 0 || ex1 < 0) {
                return {};
            }
            for (int y = ey0; y <= ey1; y++) {
                int row[64];
                for (int x = 0; x < 64; x++) {
                    row[x] = pixel(*body, y * 64 + x);
                }
                int left = 64, right = -1;
                for (int x = ex0; x <= ex1; x++) {
                    put_pixel(*body, y * 64 + x, row[ex0 + ex1 - x]);
                    if (row[ex0 + ex1 - x] != cap) {
                        left = std::min(left, x);
                        right = std::max(right, x);
                    }
                }
                for (int x = left; x <= right; x++) {
                    if (pixel(*body, y * 64 + x) == cap) {
                        put_pixel(*body, y * 64 + x, yellow);
                    }
                }
            }
            if (recolour(*body_palette, { { 0x008E00, 0x340080 }, { 0x54B354, 0x6E48BA }, { 0x007726, 0x1A005D },
                    { 0x9CD49C, 0x9C7CD8 }, { 0x0000FD, 0x111223 }, { 0x0000C1, 0x000001 }, { 0x000090, 0x000000 },
                    { 0x3F1F00, 0xE63300 }, { 0x381F00, 0x674B00 }, { 0x664824, 0x5D3B00 }, { 0xFDBF87, 0xE19556 },
                    { 0xB18254, 0xAF6E46 } }) != 12) {
                return {};
            }
            return form_file(car.chunks);
        }

        // A model file (8 bytes, then its FORM) with its textures' and palettes' names its own (own_names, ending in
        // `last`). MP2 draws one texture of a name for every model loaded with it, so a car made of Peach's, with
        // her car's names, wore her car's textures in a game she plays in. Empty if it is not one.
        std::vector<uint8_t> own_named(std::vector<uint8_t> file, char last) {
            std::vector<uint8_t> form(file.begin() + std::min<size_t>(8, file.size()), file.end());
            if (file.size() < 8 || !own_names(form, last)) {
                return {};
            }
            std::copy(form.begin(), form.end(), file.begin() + 8);
            return file;
        }

        // A model (a file of no compression) as its head alone: each part its root holds but the one holding the
        // object named `head` hidden (a group scaled to nothing, a mesh by hide_faces: Waluigi's and Daisy's torso, which
        // showed inside the head and through its crown, #818), that one at rest, and the root at rest at (0, `y`, `z`), of scale
        // `scale` (0: its own). Empty if it is not one. OBJ1: a u16 count, 3 bytes, then each object: its size, its
        // kind, its body: a u16 name (of STRG's); a group's (0x3D) u16 count of children and their names, then
        // position, rotation and scale; a mesh's (0x3A) a byte, a u16 first face and count of faces, then the same.
        std::vector<uint8_t> head_alone(std::vector<uint8_t> file, const std::string& head, float y, float z, float scale) {
            const std::vector<std::string> names = guest_dirs::object_names(file);
            const auto named = std::find(names.begin(), names.end(), head);
            if (named == names.end() || file.size() < 20 || be32(file, 4) != 0 || memcmp(&file[8], "FORM", 4) != 0) {
                return {};
            }
            const uint16_t head_name = (uint16_t)(named - names.begin());
            auto put_float = [&](size_t at, float f) {
                uint32_t u;
                memcpy(&u, &f, 4);
                guest_dirs::put_be32(file, at, u);
            };
            for (size_t at = 20; at + 8 <= file.size();) {
                const uint32_t size = be32(file, at + 4);
                if (at + 8 + size > file.size()) {
                    return {};
                }
                if (memcmp(&file[at], "OBJ1", 4) != 0) {
                    at += 8 + size + (size & 1);
                    continue;
                }
                const size_t data = at + 8, end = data + size;
                if (size < 5) {
                    return {};
                }
                struct Part { uint8_t kind; size_t transform; std::vector<uint16_t> kids; };
                std::map<uint16_t, Part> parts; // by name
                uint32_t root = 0x10000;
                size_t p = data + 5;
                // Only what is read is checked: the last object (a camera) ends a byte past it (rider_model).
                for (uint32_t i = 0, count = rom_u16(file, data); i < count; i++) {
                    if (p + 4 > end) {
                        return {};
                    }
                    const size_t body = p + 2;
                    Part part{ file[p + 1], 0, {} };
                    if (part.kind == 0x3D) {
                        const size_t kids = rom_u16(file, body + 2);
                        if (4 + 2 * kids + 36 > file[p] || body + 4 + 2 * kids + 36 > end) {
                            return {};
                        }
                        for (size_t k = 0; k < kids; k++) {
                            part.kids.push_back(rom_u16(file, body + 4 + 2 * k));
                        }
                        part.transform = body + 4 + 2 * kids;
                        if (root > 0xFFFF) {
                            root = rom_u16(file, body);
                        }
                    }
                    else if (part.kind == 0x3A && 7 + 36 <= file[p] && body + 7 + 36 <= end) {
                        part.transform = body + 7;
                    }
                    parts[rom_u16(file, body)] = part;
                    p += 2 + file[p];
                }
                auto holds = [&](auto&& self, uint16_t name, int depth) -> bool {
                    const auto part = parts.find(name);
                    if (name == head_name) {
                        return true;
                    }
                    if (part == parts.end() || depth > 64) {
                        return false;
                    }
                    for (uint16_t k : part->second.kids) {
                        if (self(self, k, depth + 1)) {
                            return true;
                        }
                    }
                    return false;
                };
                const auto r = root > 0xFFFF ? parts.end() : parts.find((uint16_t)root);
                if (r == parts.end()) {
                    return {};
                }
                int kept = 0;
                std::vector<std::pair<uint16_t, uint16_t>> hidden; // meshes' first face and count
                for (uint16_t k : r->second.kids) {
                    const auto kid = parts.find(k);
                    if (kid == parts.end() || kid->second.transform == 0) {
                        continue;
                    }
                    const size_t t = kid->second.transform;
                    if (holds(holds, k, 0)) {
                        std::fill(file.begin() + t, file.begin() + t + 24, 0); // at rest: position, rotation 0
                        kept++;
                    }
                    else if (kid->second.kind == 0x3A) {
                        hidden.push_back({ rom_u16(file, t - 4), rom_u16(file, t - 2) });
                    }
                    else {
                        std::fill(file.begin() + t + 24, file.begin() + t + 36, 0); // scale 0
                    }
                }
                if (kept != 1) {
                    return {};
                }
                const size_t t = r->second.transform;
                if (scale == 0) {
                    const uint32_t own = be32(file, t + 24);
                    memcpy(&scale, &own, 4);
                }
                std::fill(file.begin() + t, file.begin() + t + 24, 0);
                put_float(t + 4, y);
                put_float(t + 8, z);
                for (int i = 0; i < 3; i++) {
                    put_float(t + 24 + 4 * i, scale);
                }
                // Without its motions (MTN1, one a joint, its pose), as MP2's heads have none: drawn with them, each
                // joint takes its pose's scale, and the parts scaled to nothing above are all there again.
                std::vector<uint8_t> out(file.begin(), file.begin() + 20);
                for (size_t c = 20; c + 8 <= file.size();) {
                    const size_t next = std::min(file.size(), c + 8 + be32(file, c + 4) + (be32(file, c + 4) & 1));
                    if (memcmp(&file[c], "MTN1", 4) != 0) {
                        out.insert(out.end(), file.begin() + c, file.begin() + next);
                    }
                    c = next;
                }
                guest_dirs::put_be32(out, 0, (uint32_t)(out.size() - 8));
                guest_dirs::put_be32(out, 12, (uint32_t)(out.size() - 16));
                if (hidden.empty()) {
                    return out;
                }
                std::vector<Chunk> chunks = form_chunks(std::vector<uint8_t>(out.begin() + 8, out.end()));
                const auto fac = std::find_if(chunks.begin(), chunks.end(), [](const Chunk& c) { return c.tag == "FAC1"; });
                for (const auto& [first, count] : hidden) {
                    if (fac == chunks.end() || !hide_faces(*fac, first, count)) {
                        return {};
                    }
                }
                return form_file(chunks);
            }
            return {};
        }

        // Look Away's head (From::Head) of guest `g` (Waluigi 0, Daisy 1) in slot `c`: of their high model in their dir
        // of the slot, whose head and face are named as the slot's character's (guest_dirs::slot_dirs), so the face
        // pictures the minigame puts on it (read from the slot's dir) are theirs. MP2's Mario's and Luigi's heads
        // there are their high model's head mesh as it is, at rest: so is Waluigi's, at his model's own scale.
        // Peach's is her head of another make, 1.3 times as big and set lower: Daisy's, of Peach's skeleton, is
        // where Peach's is and of its scale, her hair folded in as Peach's is there (hair_folded_like).
        std::vector<uint8_t> hair_folded_like(std::vector<uint8_t> head, const std::vector<uint8_t>& like);
        std::vector<uint8_t> slot_head(const std::vector<uint8_t>& rom, int g, int c) {
            const uint32_t d = guest_dirs::guests[g].dirs[c];
            constexpr uint32_t HIGH = 0xD1;
            if (d == 0) {
                return {};
            }
            const size_t table = guest_dirs::MP2_FS + (size_t)d;
            const size_t file = table + be32(rom, table + 4 + 4 * HIGH);
            if (be32(rom, table) <= HIGH || file + 8 > rom.size() || be32(rom, file + 4) != 0
                || file + 8 + be32(rom, file) > rom.size()) {
                return {};
            }
            std::vector<uint8_t> model(rom.begin() + file, rom.begin() + file + 8 + be32(rom, file));
            constexpr uint32_t LOOK_AWAY = 0x23, PEACHS_HEAD = 0x0F;
            return g == 0 ? head_alone(std::move(model), guest_dirs::MP2_HEADS[c], 0, 0, 0)
                          : hair_folded_like(head_alone(std::move(model), guest_dirs::MP2_HEADS[c], -7.116f, -5.366f, 1.3f),
                                mp2_file(rom, LOOK_AWAY, PEACHS_HEAD));
        }

        // A model's objects (its OBJ1 chunk's data, as head_alone reads it), in its order: the name (STRG's), the
        // kind, where in the chunk its transform is (position, rotation in degrees, scale: nine floats; 0 none) and
        // the names of a group's children. Empty if it is not one.
        struct Object { uint16_t name; uint8_t kind; size_t transform; std::vector<uint16_t> kids; };
        std::vector<Object> objects(const std::vector<uint8_t>& obj) {
            std::vector<Object> out;
            size_t p = 5;
            for (uint32_t i = 0, count = obj.size() < 5 ? 0 : rom_u16(obj, 0); i < count; i++) {
                if (p + 4 > obj.size()) {
                    return {};
                }
                const size_t body = p + 2;
                Object o{ rom_u16(obj, body), obj[p + 1], 0, {} };
                if (o.kind == 0x3D) {
                    const size_t kids = rom_u16(obj, body + 2);
                    if (4 + 2 * kids + 36 > obj[p] || body + 4 + 2 * kids + 36 > obj.size()) {
                        return {};
                    }
                    for (size_t k = 0; k < kids; k++) {
                        o.kids.push_back(rom_u16(obj, body + 4 + 2 * k));
                    }
                    o.transform = body + 4 + 2 * kids;
                }
                else if (o.kind == 0x3A && 7 + 36 <= obj[p] && body + 7 + 36 <= obj.size()) {
                    o.transform = body + 7;
                }
                out.push_back(std::move(o));
                p += 2 + obj[p];
            }
            return out;
        }

        // A STRG chunk's names: a u16 count, a byte of each one's length, then the names.
        std::vector<std::string> strg_names(const std::vector<uint8_t>& strg) {
            std::vector<std::string> names;
            const size_t count = rom_u16(strg, 0);
            for (size_t i = 0, p = 2 + count; i < count && 2 + i < strg.size() && p + strg[2 + i] <= strg.size(); i++) {
                names.emplace_back((const char*)strg.data() + p, strg[2 + i]);
                p += strg[2 + i];
            }
            return names;
        }

        // The part of the body an object is, as a model and its riders name it alike: its name without "Root_", the
        // model's prefix ("c001_000-", "kyara-"), "_group" and its last number ("atama" of "kyara-atama_4_group" and of
        // "c001_000-atama_2_group").
        std::string part_of(std::string name) {
            if (name.starts_with("Root_")) {
                name.erase(0, 5);
            }
            if (const size_t dash = name.find('-'); dash != std::string::npos) {
                name.erase(0, dash + 1);
            }
            if (name.ends_with("_group")) {
                name.resize(name.size() - 6);
            }
            const size_t last = name.find_last_of('_');
            if (last != std::string::npos && last + 1 < name.size()
                && std::all_of(name.begin() + last + 1, name.end(), [](char c) { return c >= '0' && c <= '9'; })) {
                name.resize(last);
            }
            return name;
        }

        // A Made file's head (Head): `form`'s mesh `head.mesh` made `guest`'s GUEST_HEAD (both models decoded), a FORM.
        // The mesh's faces (an object's 5 bytes: 0, u16 its first face, u16 how many) and vertices are each a run of
        // the model's, so the guest's take their place there and what is after them moves. The textures only the head
        // drew take the guest's first ones, under their own names or, for `their_names`, the guest's, by which
        // src/character_colours.cpp knows whose clothes they are; one more of the guest's is added. The faces keep the
        // head's material. Empty if a model is not as expected.
        constexpr const char* GUEST_HEAD = "c001_000-atama_2";
        std::vector<uint8_t> with_head(const std::vector<uint8_t>& form, const std::vector<uint8_t>& guest_form,
            const Head& head, bool their_names) {
            Car model{ form_chunks(form) }, guest{ form_chunks(guest_form) };
            // A mesh: where in OBJ1 its first face is, its faces' and its vertices' first and count.
            struct Mesh { size_t at = 0, face = 0, faces = 0, vertex = 0, vertices = 0; };
            auto mesh_of = [](Car& car, const char* name, const std::vector<Face>& all) -> Mesh {
                Chunk *obj = car.chunk("OBJ1"), *strg = car.chunk("STRG"), *fac = car.chunk("FAC1"), *vtx = car.chunk("VTX1");
                if (!obj || !strg || !vtx || all.empty() || vtx->data.size() < 8
                    || vtx->data.size() < 8 + 9 * (size_t)rom_u16(vtx->data, 0)) {
                    return {};
                }
                const std::vector<std::string> names = strg_names(strg->data);
                for (const Object& o : objects(obj->data)) {
                    if (o.kind != 0x3A || o.transform == 0 || o.name >= names.size() || names[o.name] != name) {
                        continue;
                    }
                    Mesh m{ o.transform - 4, rom_u16(obj->data, o.transform - 4), rom_u16(obj->data, o.transform - 2) };
                    if (m.faces == 0 || m.face + m.faces > all.size()) {
                        return {};
                    }
                    std::set<size_t> used;
                    for (size_t i = m.face; i < m.face + m.faces; i++) {
                        for (int c = 0; c < all[i].count; c++) {
                            used.insert(rom_u16(fac->data, all[i].corners + 12 * c));
                        }
                    }
                    m.vertex = *used.begin();
                    m.vertices = used.size();
                    const bool run = *used.rbegin() - m.vertex + 1 == m.vertices && *used.rbegin() < rom_u16(vtx->data, 0);
                    return run ? m : Mesh{};
                }
                return {};
            };
            Chunk *fac = model.chunk("FAC1"), *vtx = model.chunk("VTX1"), *atr = model.chunk("ATR1");
            Chunk *obj = model.chunk("OBJ1"), *strg = model.chunk("STRG");
            Chunk *their_fac = guest.chunk("FAC1"), *their_vtx = guest.chunk("VTX1"), *their_atr = guest.chunk("ATR1");
            Chunk* their_strg = guest.chunk("STRG");
            if (!fac || !atr || !their_fac || !their_atr) {
                return {};
            }
            const std::vector<Face> all = faces(*fac), their_all = faces(*their_fac);
            const Mesh to = mesh_of(model, head.mesh, all), from = mesh_of(guest, GUEST_HEAD, their_all);
            if (to.faces == 0 || from.faces == 0) {
                return {};
            }
            // The attributes (ATR1, 13 bytes each, its texture's id at 10) the two heads draw with.
            auto attributes = [](const std::vector<Face>& list, const Mesh& m, const Chunk& a) {
                std::set<int> out;
                for (size_t i = m.face; i < m.face + m.faces; i++) {
                    const int k = list[i].attribute;
                    if (k < 0 || k >= rom_u16(a.data, 0) || 2 + 13 * (size_t)k + 13 > a.data.size()) {
                        return std::set<int>{};
                    }
                    out.insert(k);
                }
                return out;
            };
            const std::set<int> old = attributes(all, to, *atr), theirs = attributes(their_all, from, *their_atr);
            if (old.empty() || theirs.size() < old.size()) {
                return {};
            }
            for (size_t i = 0; i < all.size(); i++) {
                if ((i < to.face || i >= to.face + to.faces) && old.count(all[i].attribute)) {
                    return {}; // a texture of the head's on another part too
                }
            }
            std::vector<std::string> names = strg_names(strg->data);
            const std::vector<std::string> guest_names = strg_names(their_strg->data);
            std::map<int, int> attribute; // the model's of each of the guest's
            std::vector<Chunk> textures, palettes; // more than the head had
            auto next = old.begin();
            for (int k : theirs) {
                Chunk* texture = guest.chunk("BMP1", rom_u16(their_atr->data, 2 + 13 * k + 10));
                Chunk* palette = four_bits(texture) ? guest.palette(*texture) : nullptr;
                if (!palette) {
                    return {};
                }
                const uint16_t name = rom_u16(texture->data, 0), palette_name = rom_u16(palette->data, 0);
                if (name >= guest_names.size() || palette_name >= guest_names.size()) {
                    return {};
                }
                if (next != old.end()) {
                    // Of any size (the guest's second is 32x64, Luigi's 64x64): only the ids stay the model's.
                    Chunk* own = model.chunk("BMP1", rom_u16(atr->data, 2 + 13 * *next + 10));
                    Chunk* own_palette = own && own->data.size() > 17 ? model.palette(*own) : nullptr;
                    if (!own_palette) {
                        return {};
                    }
                    const uint16_t id = rom_u16(own->data, 0), palette_id = rom_u16(own->data, 9);
                    if (their_names) {
                        if (id >= names.size() || palette_id >= names.size()) {
                            return {};
                        }
                        names[id] = guest_names[name];
                        names[palette_id] = guest_names[palette_name];
                    }
                    own->data = texture->data;
                    put_u16(&own->data[0], id);
                    put_u16(&own->data[9], palette_id);
                    own_palette->data = palette->data;
                    put_u16(&own_palette->data[0], palette_id);
                    attribute[k] = *next++;
                    continue;
                }
                names.push_back(guest_names[name]);
                names.push_back(guest_names[palette_name]);
                textures.push_back(*texture);
                put_u16(&textures.back().data[0], (uint16_t)(names.size() - 2));
                put_u16(&textures.back().data[9], (uint16_t)(names.size() - 1));
                palettes.push_back(*palette);
                put_u16(&palettes.back().data[0], (uint16_t)(names.size() - 1));
                attribute[k] = rom_u16(atr->data, 0);
                std::vector<uint8_t> entry(their_atr->data.begin() + 2 + 13 * k, their_atr->data.begin() + 2 + 13 * k + 13);
                put_u16(&entry[10], (uint16_t)(names.size() - 2));
                atr->data.insert(atr->data.begin() + 2 + 13 * attribute[k], entry.begin(), entry.end());
                put_u16(&atr->data[0], (uint16_t)(attribute[k] + 1));
            }
            // The vertices, turned and moved, in the model's scale; their normals turned.
            const float scale = corner_float(*vtx, 4), their_scale = corner_float(*their_vtx, 4);
            const float up = head.pitch * std::numbers::pi_v<float> / 180, cos = mp::same_math::cos(up), sin = mp::same_math::sin(up);
            if (!(scale > 0)) {
                return {};
            }
            std::vector<uint8_t> vertices(9 * from.vertices);
            for (size_t i = 0; i < from.vertices; i++) {
                const size_t at = 8 + 9 * (from.vertex + i);
                const float k = head.size * their_scale;
                const float x = vertex(*their_vtx, (int)(from.vertex + i), 0) * k;
                const float y = vertex(*their_vtx, (int)(from.vertex + i), 1) * k;
                const float z = vertex(*their_vtx, (int)(from.vertex + i), 2) * k;
                const float moved[3] = { x + head.x, y * cos + z * sin + head.y, z * cos - y * sin + head.z };
                for (int a = 0; a < 3; a++) {
                    const long v = std::lround(moved[a] / scale);
                    if (v < INT16_MIN || v > INT16_MAX) {
                        return {};
                    }
                    put_u16(&vertices[9 * i + 2 * a], (uint16_t)v);
                }
                const float ny = (int8_t)their_vtx->data[at + 7], nz = (int8_t)their_vtx->data[at + 8];
                vertices[9 * i + 6] = their_vtx->data[at + 6];
                vertices[9 * i + 7] = (uint8_t)std::clamp(std::lround(ny * cos + nz * sin), -127L, 127L);
                vertices[9 * i + 8] = (uint8_t)std::clamp(std::lround(nz * cos - ny * sin), -127L, 127L);
            }
            // The faces: the ones after the head on their moved vertices, then the head's.
            const int more_vertices = (int)from.vertices - (int)to.vertices, more_faces = (int)from.faces - (int)to.faces;
            for (const Face& f : all) {
                for (int c = 0; c < f.count; c++) {
                    const uint16_t v = rom_u16(fac->data, f.corners + 12 * c);
                    if (v >= to.vertex + to.vertices) {
                        put_u16(&fac->data[f.corners + 12 * c], (uint16_t)(v + more_vertices));
                    }
                }
            }
            auto span_of = [](const std::vector<Face>& list, const Mesh& m) { // its faces' bytes, each from its kind's
                const Face& last = list[m.face + m.faces - 1];
                return std::pair{ list[m.face].corners - 2, last.corners + 12 * last.count + 4 };
            };
            const auto [begin, end] = span_of(their_all, from);
            std::vector<uint8_t> drawn(their_fac->data.begin() + begin, their_fac->data.begin() + end);
            for (size_t i = from.face; i < from.face + from.faces; i++) {
                const Face& f = their_all[i];
                const size_t at = f.corners - begin;
                for (int c = 0; c < f.count; c++) {
                    put_u16(&drawn[at + 12 * c], (uint16_t)(rom_u16(drawn, at + 12 * c) - from.vertex + to.vertex));
                }
                put_u16(&drawn[at + 12 * f.count], all[to.face].material);
                put_u16(&drawn[at + 12 * f.count + 2], (uint16_t)attribute[f.attribute]);
            }
            const auto [old_begin, old_end] = span_of(all, to);
            fac->data.erase(fac->data.begin() + old_begin, fac->data.begin() + old_end);
            fac->data.insert(fac->data.begin() + old_begin, drawn.begin(), drawn.end());
            put_u16(&fac->data[0], (uint16_t)(all.size() + more_faces));
            const auto v = vtx->data.begin() + 8 + 9 * to.vertex;
            const size_t count = rom_u16(vtx->data, 0) + more_vertices;
            vtx->data.insert(vtx->data.erase(v, v + 9 * to.vertices), vertices.begin(), vertices.end());
            put_u16(&vtx->data[0], (uint16_t)count);
            for (const Object& o : objects(obj->data)) {
                if (o.kind == 0x3A && o.transform != 0 && rom_u16(obj->data, o.transform - 4) > to.face) {
                    put_u16(&obj->data[o.transform - 4], (uint16_t)(rom_u16(obj->data, o.transform - 4) + more_faces));
                }
            }
            put_u16(&obj->data[to.at + 2], (uint16_t)from.faces);
            strg->data.assign(2, 0);
            put_u16(&strg->data[0], (uint16_t)names.size());
            for (const std::string& n : names) {
                strg->data.push_back((uint8_t)n.size());
            }
            for (const std::string& n : names) {
                strg->data.insert(strg->data.end(), n.begin(), n.end());
            }
            // The added textures after the model's own, their palettes after its own.
            std::vector<Chunk> chunks;
            for (size_t i = 0; i < model.chunks.size(); i++) {
                const std::string tag = model.chunks[i].tag;
                const bool last = i + 1 == model.chunks.size() || model.chunks[i + 1].tag != tag;
                chunks.push_back(std::move(model.chunks[i]));
                std::vector<Chunk>* added = tag == "BMP1" ? &textures : tag == "PAL1" ? &palettes : nullptr;
                if (last && added) {
                    chunks.insert(chunks.end(), added->begin(), added->end());
                    added->clear();
                }
            }
            const std::vector<uint8_t> file = form_file(chunks);
            return { file.begin() + 8, file.end() };
        }

        // A Made file's driver (Driver): `form` (a FORM of one mesh) without the faces of its textures
        // `driver.attributes` and those textures, and with what the group `driver.group` of `guest` (a FORM) holds, each
        // mesh where its joints at rest put it. The faces that stay and come are in the model's order, the guest's last,
        // each on the vertices it uses. A textured face of the guest's takes the material the model's textured faces have
        // (each game lights its own), an untextured one its own, its colours (COL1) and it (MAT1, 12 bytes each: three
        // u16 colours, a float, 3) added. Empty if a model is not as expected.
        std::vector<uint8_t> with_driver(const std::vector<uint8_t>& form, const std::vector<uint8_t>& guest_form,
            const Driver& driver) {
            Car model{ form_chunks(form) }, guest{ form_chunks(guest_form) };
            Chunk *fac = model.chunk("FAC1"), *vtx = model.chunk("VTX1"), *atr = model.chunk("ATR1");
            Chunk *obj = model.chunk("OBJ1"), *strg = model.chunk("STRG"), *col = model.chunk("COL1");
            Chunk* mat = model.chunk("MAT1");
            const Chunk *their_fac = guest.chunk("FAC1"), *their_vtx = guest.chunk("VTX1"), *their_atr = guest.chunk("ATR1");
            const Chunk *their_obj = guest.chunk("OBJ1"), *their_strg = guest.chunk("STRG"), *their_col = guest.chunk("COL1");
            const Chunk* their_mat = guest.chunk("MAT1");
            if (!fac || !vtx || !atr || !obj || !strg || !col || !mat || !their_fac || !their_vtx || !their_atr || !their_obj
                || !their_strg || !their_col || !their_mat) {
                return {};
            }
            // Each chunk a count of rows of a size, from `first`.
            auto whole = [](const Chunk& c, size_t first, size_t row) {
                return c.data.size() >= first && first + row * rom_u16(c.data, 0) <= c.data.size();
            };
            for (const auto& [v, a, c, m] : { std::tuple{ (const Chunk*)vtx, (const Chunk*)atr, (const Chunk*)col,
                     (const Chunk*)mat }, std::tuple{ their_vtx, their_atr, their_col, their_mat } }) {
                if (!whole(*v, 8, 9) || !whole(*a, 2, 13) || !whole(*c, 2, 4) || !whole(*m, 2, 12)) {
                    return {};
                }
            }
            const float scale = corner_float(*vtx, 4), their_scale = corner_float(*their_vtx, 4);
            const std::vector<Face> all = faces(*fac), their_all = faces(*their_fac);
            if (!(scale > 0) || all.empty() || their_all.empty()) {
                return {};
            }

            // The model's one mesh, of all its faces.
            size_t mesh = 0;
            for (const Object& o : objects(obj->data)) {
                if (o.kind == 0x3A && o.transform != 0) {
                    if (mesh != 0 || rom_u16(obj->data, o.transform - 4) != 0
                        || rom_u16(obj->data, o.transform - 2) != all.size()) {
                        return {};
                    }
                    mesh = o.transform;
                }
            }
            if (mesh == 0) {
                return {};
            }

            // The vertices and faces that stay.
            std::vector<uint8_t> vertices, drawn;
            int kept = 0;
            auto old = [&](int a) {
                return std::find(driver.attributes.begin(), driver.attributes.end(), a) != driver.attributes.end();
            };
            int material = -1; // the model's textured faces'
            std::map<uint16_t, uint16_t> moved;
            for (const Face& f : all) {
                if (old(f.attribute)) {
                    continue;
                }
                const size_t at = drawn.size();
                drawn.insert(drawn.end(), fac->data.begin() + f.corners - 2, fac->data.begin() + f.corners + 12 * f.count + 4);
                for (int c = 0; c < f.count; c++) {
                    const uint16_t v = rom_u16(drawn, at + 2 + 12 * c);
                    if (v >= rom_u16(vtx->data, 0)) {
                        return {};
                    }
                    const auto [to, added] = moved.try_emplace(v, (uint16_t)(vertices.size() / 9));
                    if (added) {
                        vertices.insert(vertices.end(), vtx->data.begin() + 8 + 9 * v, vtx->data.begin() + 8 + 9 * v + 9);
                    }
                    put_u16(&drawn[at + 2 + 12 * c], to->second);
                }
                material = f.attribute >= 0 ? f.material : material;
                kept++;
            }
            if (material < 0 || kept == (int)all.size()) {
                return {};
            }

            // The guest's: a texture, its palette and its attribute, in the place of one that goes or after the rest.
            std::vector<std::string> names = strg_names(strg->data);
            const std::vector<std::string> their_names = strg_names(their_strg->data);
            std::set<uint16_t> gone;
            for (int a : driver.attributes) {
                const Chunk* texture = a < rom_u16(atr->data, 0)
                    ? model.chunk("BMP1", rom_u16(atr->data, 2 + 13 * (size_t)a + 10)) : nullptr;
                if (!texture || texture->data.size() <= 17) {
                    return {};
                }
                gone.insert({ rom_u16(texture->data, 0), rom_u16(texture->data, 9) });
            }
            std::vector<Chunk> textures, palettes;
            std::map<int, int> attribute;
            auto attribute_of = [&](int a) -> int { // the model's of the guest's `a`; -1 if it cannot be
                if (const auto have = attribute.find(a); have != attribute.end()) {
                    return have->second;
                }
                if (a >= rom_u16(their_atr->data, 0)) {
                    return -1;
                }
                const size_t row = 2 + 13 * (size_t)a;
                Chunk* texture = guest.chunk("BMP1", rom_u16(their_atr->data, row + 10));
                Chunk* palette = texture && texture->data.size() > 17 ? guest.palette(*texture) : nullptr;
                if (!palette || palette->data.size() < 4 || rom_u16(texture->data, 0) >= their_names.size()
                    || rom_u16(palette->data, 0) >= their_names.size()) {
                    return -1;
                }
                const uint16_t name = (uint16_t)names.size();
                names.push_back(their_names[rom_u16(texture->data, 0)]);
                names.push_back(their_names[rom_u16(palette->data, 0)]);
                textures.push_back(*texture);
                put_u16(&textures.back().data[0], name);
                put_u16(&textures.back().data[9], (uint16_t)(name + 1));
                palettes.push_back(*palette);
                put_u16(&palettes.back().data[0], (uint16_t)(name + 1));
                std::vector<uint8_t> entry(their_atr->data.begin() + row, their_atr->data.begin() + row + 13);
                put_u16(&entry[10], name);
                const size_t n = attribute.size();
                const int to = n < driver.attributes.size() ? driver.attributes[n] : rom_u16(atr->data, 0);
                if (n < driver.attributes.size()) {
                    std::copy(entry.begin(), entry.end(), atr->data.begin() + 2 + 13 * (size_t)to);
                }
                else {
                    atr->data.insert(atr->data.begin() + 2 + 13 * (size_t)to, entry.begin(), entry.end());
                    put_u16(&atr->data[0], (uint16_t)(to + 1));
                }
                attribute[a] = to;
                return to;
            };
            std::map<int, int> materials;
            auto material_of = [&](int m) -> int { // the model's of the guest's `m`, added; -1 if it cannot be
                if (const auto have = materials.find(m); have != materials.end()) {
                    return have->second;
                }
                if (m >= rom_u16(their_mat->data, 0)) {
                    return -1;
                }
                std::vector<uint8_t> entry(their_mat->data.begin() + 2 + 12 * (size_t)m,
                    their_mat->data.begin() + 2 + 12 * (size_t)m + 12);
                for (int i = 0; i < 3; i++) {
                    const uint16_t c = rom_u16(entry, 2 * i), to = rom_u16(col->data, 0);
                    if (c >= rom_u16(their_col->data, 0)) {
                        return -1;
                    }
                    const auto colour = their_col->data.begin() + 2 + 4 * (size_t)c;
                    col->data.insert(col->data.begin() + 2 + 4 * (size_t)to, colour, colour + 4);
                    put_u16(&col->data[0], (uint16_t)(to + 1));
                    put_u16(&entry[2 * i], to);
                }
                const int to = rom_u16(mat->data, 0);
                mat->data.insert(mat->data.begin() + 2 + 12 * (size_t)to, entry.begin(), entry.end());
                put_u16(&mat->data[0], (uint16_t)(to + 1));
                return materials[m] = to;
            };

            // A place: a point's is turn * point + move.
            struct Place { float turn[3][3], move[3]; };
            auto within = [](const Place& a, const Place& b) { // b's in a
                Place out{};
                for (int i = 0; i < 3; i++) {
                    out.move[i] = a.move[i];
                    for (int k = 0; k < 3; k++) {
                        out.move[i] += a.turn[i][k] * b.move[k];
                        for (int j = 0; j < 3; j++) {
                            out.turn[i][j] += a.turn[i][k] * b.turn[k][j];
                        }
                    }
                }
                return out;
            };
            auto place_of = [&](size_t at) { // an object's transform: position, rotation about x, then y, then z, scale
                float t[9];
                for (int i = 0; i < 9; i++) {
                    t[i] = corner_float(*their_obj, at + 4 * i);
                }
                const float d = std::numbers::pi_v<float> / 180;
                const float cx = mp::same_math::cos(t[3] * d), sx = mp::same_math::sin(t[3] * d), cy = mp::same_math::cos(t[4] * d);
                const float sy = mp::same_math::sin(t[4] * d), cz = mp::same_math::cos(t[5] * d), sz = mp::same_math::sin(t[5] * d);
                return Place{ { { cz * cy * t[6], (cz * sy * sx - sz * cx) * t[7], (cz * sy * cx + sz * sx) * t[8] },
                                  { sz * cy * t[6], (sz * sy * sx + cz * cx) * t[7], (sz * sy * cx - cz * sx) * t[8] },
                                  { -sy * t[6], cy * sx * t[7], cy * cx * t[8] } },
                    { t[0], t[1], t[2] } };
            };
            const std::vector<Object> parts = objects(their_obj->data);
            auto named = [&](uint16_t name) {
                return std::find_if(parts.begin(), parts.end(), [&](const Object& o) { return o.name == name; });
            };
            int came = 0;
            // A mesh's faces, or all a group holds, in `place`; false if they cannot be.
            auto add = [&](auto&& self, const Object& o, const Place& place, int depth) -> bool {
                if (o.kind == 0x3D) {
                    for (uint16_t k : o.kids) {
                        const auto kid = named(k);
                        if (depth > 16 || (kid != parts.end() && kid->transform != 0
                                && !self(self, *kid, within(place, place_of(kid->transform)), depth + 1))) {
                            return false;
                        }
                    }
                    return true;
                }
                const size_t first = rom_u16(their_obj->data, o.transform - 4), n = rom_u16(their_obj->data, o.transform - 2);
                if (first + n > their_all.size()) {
                    return false;
                }
                std::map<uint16_t, uint16_t> to;
                for (size_t i = first; i < first + n; i++) {
                    const Face& f = their_all[i];
                    const int a = f.attribute < 0 ? -1 : attribute_of(f.attribute);
                    const int m = f.attribute < 0 ? material_of(f.material) : material;
                    if ((f.attribute >= 0 && a < 0) || m < 0) {
                        return false;
                    }
                    const size_t at = drawn.size();
                    drawn.insert(drawn.end(), their_fac->data.begin() + f.corners - 2,
                        their_fac->data.begin() + f.corners + 12 * f.count + 4);
                    put_u16(&drawn[at + 2 + 12 * f.count], (uint16_t)m);
                    put_u16(&drawn[at + 4 + 12 * f.count], (uint16_t)a);
                    for (int c = 0; c < f.count; c++) {
                        const uint16_t v = rom_u16(drawn, at + 2 + 12 * c);
                        if (v >= rom_u16(their_vtx->data, 0)) {
                            return false;
                        }
                        const auto [now, added] = to.try_emplace(v, (uint16_t)(vertices.size() / 9));
                        put_u16(&drawn[at + 2 + 12 * c], now->second);
                        if (!added) {
                            continue;
                        }
                        uint8_t row[9];
                        float normal[3]{}, length = 0;
                        for (int i = 0; i < 3; i++) {
                            float p = place.move[i];
                            for (int k = 0; k < 3; k++) {
                                p += place.turn[i][k] * vertex(*their_vtx, v, k) * their_scale;
                                normal[i] += place.turn[i][k] * (int8_t)their_vtx->data[8 + 9 * (size_t)v + 6 + k];
                            }
                            length += normal[i] * normal[i];
                            const long s = std::lround(p / scale);
                            if (s < INT16_MIN || s > INT16_MAX) {
                                return false;
                            }
                            put_u16(&row[2 * i], (uint16_t)s);
                        }
                        for (int i = 0; i < 3; i++) {
                            row[6 + i] = (uint8_t)(length > 0 ? std::lround(normal[i] / std::sqrt(length) * 127) : 0);
                        }
                        vertices.insert(vertices.end(), row, row + 9);
                    }
                    came++;
                }
                return true;
            };
            const auto head = std::find_if(parts.begin(), parts.end(), [&](const Object& o) {
                return o.kind == 0x3D && o.name < their_names.size() && their_names[o.name] == driver.group;
            });
            const float up = driver.pitch * std::numbers::pi_v<float> / 180, k = driver.size;
            const Place place{ { { k, 0, 0 }, { 0, k * mp::same_math::cos(up), k * mp::same_math::sin(up) }, { 0, -k * mp::same_math::sin(up), k * mp::same_math::cos(up) } },
                { driver.x, driver.y, driver.z } };
            if (head == parts.end() || !add(add, *head, place, 0) || came == 0 || vertices.size() / 9 > 0xFFFF
                || attribute.size() < driver.attributes.size()) {
                return {};
            }

            fac->data.erase(fac->data.begin() + 7, fac->data.end() - 1); // its one byte at the end stays
            fac->data.insert(fac->data.begin() + 7, drawn.begin(), drawn.end());
            put_u16(&fac->data[0], (uint16_t)(kept + came));
            vtx->data.erase(vtx->data.begin() + 8, vtx->data.begin() + 8 + 9 * (size_t)rom_u16(vtx->data, 0));
            vtx->data.insert(vtx->data.begin() + 8, vertices.begin(), vertices.end());
            put_u16(&vtx->data[0], (uint16_t)(vertices.size() / 9));
            put_u16(&obj->data[mesh - 2], (uint16_t)(kept + came));
            strg->data.assign(2, 0);
            put_u16(&strg->data[0], (uint16_t)names.size());
            for (const std::string& n : names) {
                strg->data.push_back((uint8_t)n.size());
            }
            for (const std::string& n : names) {
                strg->data.insert(strg->data.end(), n.begin(), n.end());
            }
            // The textures after the model's own, their palettes after its own; those that go left out.
            std::vector<Chunk> chunks;
            for (size_t i = 0; i < model.chunks.size(); i++) {
                const std::string tag = model.chunks[i].tag;
                const bool texture = tag == "BMP1" || tag == "PAL1";
                const bool last = i + 1 == model.chunks.size() || model.chunks[i + 1].tag != tag;
                if (!texture || !gone.count(rom_u16(model.chunks[i].data, 0))) {
                    chunks.push_back(std::move(model.chunks[i]));
                }
                if (texture && last) {
                    std::vector<Chunk>& added = tag == "BMP1" ? textures : palettes;
                    chunks.insert(chunks.end(), added.begin(), added.end());
                    added.clear();
                }
            }
            const std::vector<uint8_t> file = form_file(chunks);
            return { file.begin() + 8, file.end() };
        }

        // Peach's skeleton holds her hair in two joints under the head: one at its top (cone7_2_1) and the long one it
        // holds down her back (cone7_3_1). Her head of Look Away (`like`, a FORM, decoded) has them folded in: the top
        // one shorter (scale 1, 0.60, 0.68) and both turned further forward. Daisy's head there (`head`, a model in a
        // file of no compression, of Peach's skeleton) had them as her model's rest has them, out behind her head: a
        // long spike as she turned it (#222). So each joint of `head` takes the rotation and scale of `like`'s of its
        // name (after the model's prefix), the held one its place under the other too. `head` as it is if either has
        // not both.
        std::vector<uint8_t> hair_folded_like(std::vector<uint8_t> head, const std::vector<uint8_t>& like) {
            static constexpr const char* JOINTS[] = { "cone7_2_1_group", "cone7_3_1_group" };
            if (head.size() < 20 || be32(head, 4) != 0) {
                return head;
            }
            std::vector<Chunk> ours = form_chunks(std::vector<uint8_t>(head.begin() + 8, head.end()));
            const std::vector<Chunk> theirs = form_chunks(like);
            // A model's OBJ1 chunk (its index; the count if none), its objects and their names (STRG's).
            struct Parts { size_t obj; std::vector<Object> objects; std::vector<std::string> names; };
            auto parts = [](const std::vector<Chunk>& chunks) {
                Parts p{ chunks.size(), {}, {} };
                for (size_t i = 0; i < chunks.size(); i++) {
                    if (chunks[i].tag == "OBJ1") {
                        p.obj = i;
                        p.objects = objects(chunks[i].data);
                    }
                    else if (chunks[i].tag == "STRG") {
                        p.names = strg_names(chunks[i].data);
                    }
                }
                return p;
            };
            const Parts a = parts(ours), b = parts(theirs);
            // Where a joint's transform is in its OBJ1 chunk; 0 if it is not there.
            auto joint = [](const Parts& p, const std::vector<Chunk>& chunks, const std::string& name) -> size_t {
                for (const Object& o : p.objects) {
                    if (o.kind == 0x3D && o.name < p.names.size()) {
                        const std::string& n = p.names[o.name];
                        const size_t dash = n.find('-');
                        if ((dash == std::string::npos ? n : n.substr(dash + 1)) == name) {
                            return o.transform + 36 <= chunks[p.obj].data.size() ? o.transform : 0;
                        }
                    }
                }
                return 0;
            };
            size_t to[2], from[2];
            for (int i = 0; i < 2; i++) {
                to[i] = a.obj < ours.size() ? joint(a, ours, JOINTS[i]) : 0;
                from[i] = b.obj < theirs.size() ? joint(b, theirs, JOINTS[i]) : 0;
                if (to[i] == 0 || from[i] == 0) {
                    return head;
                }
            }
            const std::vector<uint8_t>& like_obj = theirs[b.obj].data;
            for (int i = 0; i < 2; i++) {
                const size_t first = i == 0 ? 12 : 0; // the top one stays where Daisy's head holds it
                std::copy(like_obj.begin() + from[i] + first, like_obj.begin() + from[i] + 36,
                    ours[a.obj].data.begin() + to[i] + first);
            }
            return form_file(ours);
        }

        // Look Away's faces of its own (From::Face; dir 0x23 0x13-0x24, three a character) are each a strip of three
        // frames of one look, open, half shut and shut: 64x192 at 4 bits a pixel in one palette, of the layout of
        // MP3's face pictures of one frame but for the frames' table (the frame count at 0x10, its data from 0x24). A
        // guest's is the slot's `strip` (decoded) with MP3's face `face` (decoded, 64x64 at 4 bits) in each frame, and
        // its palette: as a file of no compression, empty if they are not as expected.
        std::vector<uint8_t> face_strip(const std::vector<uint8_t>& strip, const std::vector<uint8_t>& face) {
            constexpr size_t FRAME = 64 * 64 / 2;
            auto picture = [](const std::vector<uint8_t>& f, int h) {
                return f.size() >= 0x1C && rom_u16(f, 0x14) == 64 && rom_u16(f, 0x16) == h && rom_u16(f, 0x18) == 4;
            };
            if (!picture(strip, 192) || !picture(face, 64)) {
                return {};
            }
            const uint32_t pixels = rom_u32(strip, 0x8), from = rom_u32(face, 0x8), palette = rom_u32(face, 0xC);
            const size_t colours = face[0x1A];
            if (rom_u32(strip, 0xC) != pixels + 3 * FRAME || pixels < 0x1C || pixels > strip.size()
                || from + FRAME > face.size() || colours == 0 || colours > 16 || palette + 2 * colours > face.size()) {
                return {};
            }
            std::vector<uint8_t> out(8);
            out.insert(out.end(), strip.begin(), strip.begin() + pixels);
            for (int i = 0; i < 3; i++) {
                out.insert(out.end(), face.begin() + from, face.begin() + from + FRAME);
            }
            out.insert(out.end(), face.begin() + palette, face.begin() + palette + 2 * colours);
            out[8 + 0x1A] = (uint8_t)colours;
            put_u32(&out[0], (uint32_t)(out.size() - 8));
            return out;
        }

        // Sky Pilots' riders (From::Rider; dir 0x2C, by MP2's character: the pilot 0x18-0x1D, the passenger 0x1E-0x23)
        // are each character's low model posed on the glider: the pilot the model without its legs (and skirt, and
        // Peach's long hair), each joint where the model has it and turned as it sits; the passenger the head alone.
        // Their objects are named as the low model's (the passenger's "kyara-<part>_<n>"), and MP3's low models of
        // Waluigi (8 0xA2) and Daisy (9 3) are named as MP2's Luigi's and Peach's. So a guest's rider is their low
        // model `model` (a FORM, decoded) posed as the stand-in's `rider` is: each rider object's is the model's of its
        // name, else the model's one of its part; the model's root takes the rider's root's position, rotation and
        // scale, a group the rider's rotation (its position the model's own: the guest's limbs are their own length);
        // the model's group of the rider root's part (the passenger's head) is at rest under the root; every other
        // object is scaled to nothing, a mesh of the root's hidden by its faces (hide_faces: a passenger's torso). The
        // model's motions (MTN1) are the rider's, each on the model's joint of its
        // name (a motion's first u16 is its joint, by its STRG name). Its textures are the model's own. Empty if a
        // model is not as expected.
        std::vector<uint8_t> posed_rider(const std::vector<uint8_t>& rider_form, const std::vector<uint8_t>& model_form) {
            Car rider{ form_chunks(rider_form) }, model{ form_chunks(model_form) };
            Chunk *rider_obj = rider.chunk("OBJ1"), *rider_strg = rider.chunk("STRG");
            Chunk *model_obj = model.chunk("OBJ1"), *model_strg = model.chunk("STRG");
            if (!rider_obj || !rider_strg || !model_obj || !model_strg) {
                return {};
            }
            const std::vector<std::string> rider_names = strg_names(rider_strg->data), names = strg_names(model_strg->data);
            const std::vector<Object> riders = objects(rider_obj->data), parts = objects(model_obj->data);
            auto root_of = [](const std::vector<Object>& objs) {
                return (size_t)(std::find_if(objs.begin(), objs.end(), [](const Object& o) { return o.kind == 0x3D; })
                    - objs.begin());
            };
            const size_t rider_root = root_of(riders), root = root_of(parts);
            if (rider_root == riders.size() || root == parts.size()) {
                return {};
            }
            auto name = [](const std::vector<std::string>& n, uint16_t i) { return i < n.size() ? n[i] : std::string(); };
            // The model's object of a name, else the one of its part and kind; parts.size() if none.
            auto find = [&](const std::string& n, uint8_t kind) {
                size_t found = parts.size(), of_part = parts.size();
                int same_part = 0;
                for (size_t i = 0; i < parts.size(); i++) {
                    const std::string own = name(names, parts[i].name);
                    if (parts[i].kind != kind || own.empty()) {
                        continue;
                    }
                    if (own == n) {
                        found = i;
                    }
                    else if (part_of(own) == part_of(n)) {
                        of_part = i;
                        same_part++;
                    }
                }
                return found < parts.size() ? found : same_part == 1 ? of_part : parts.size();
            };
            std::map<uint16_t, size_t> of; // the model's object of each rider object, by the rider's name
            for (size_t i = 0; i < riders.size(); i++) {
                const size_t m = i == rider_root ? root : find(name(rider_names, riders[i].name), riders[i].kind);
                if (m < parts.size()) {
                    of[riders[i].name] = m;
                }
            }
            const size_t body = find(name(rider_names, riders[rider_root].name), 0x3D);
            std::vector<size_t> parent(parts.size(), parts.size());
            for (size_t i = 0; i < parts.size(); i++) {
                for (uint16_t k : parts[i].kids) {
                    for (size_t j = 0; j < parts.size(); j++) {
                        if (parts[j].name == k) {
                            parent[j] = i;
                        }
                    }
                }
            }
            std::vector<bool> kept(parts.size());
            auto keep = [&](size_t i) {
                for (int depth = 0; i < parts.size() && !kept[i] && depth < 64; depth++, i = parent[i]) {
                    kept[i] = true;
                }
            };
            for (const auto& [n, m] : of) {
                keep(m);
            }
            keep(body);
            std::vector<uint8_t>& out = model_obj->data;
            const std::vector<uint8_t>& from = rider_obj->data;
            for (size_t i = 0; i < parts.size(); i++) {
                if (parts[i].transform != 0 && !kept[i]) {
                    const size_t t = parts[i].transform;
                    std::fill(out.begin() + t + 24, out.begin() + t + 36, 0);
                    if (parts[i].kind == 0x3A && parent[i] == root) {
                        Chunk* fac = model.chunk("FAC1");
                        if (!fac || !hide_faces(*fac, rom_u16(out, t - 4), rom_u16(out, t - 2))) {
                            return {};
                        }
                    }
                }
            }
            for (size_t i = 0; i < riders.size(); i++) {
                const auto m = of.find(riders[i].name);
                if (m == of.end() || riders[i].transform == 0 || parts[m->second].transform == 0
                    || riders[i].kind != 0x3D) {
                    continue;
                }
                const size_t t = parts[m->second].transform, r = riders[i].transform;
                if (m->second == root) {
                    std::copy(from.begin() + r, from.begin() + r + 36, out.begin() + t);
                }
                else {
                    std::copy(from.begin() + r + 12, from.begin() + r + 24, out.begin() + t + 12);
                }
            }
            for (size_t i = body; i < parts.size() && i != root; i = parent[i]) {
                if (parts[i].transform != 0) {
                    std::fill(out.begin() + parts[i].transform, out.begin() + parts[i].transform + 24, 0);
                }
            }
            std::vector<Chunk> chunks, motions;
            for (const Chunk& c : rider.chunks) {
                const auto m = c.tag == "MTN1" && c.data.size() >= 2 ? of.find(rom_u16(c.data, 0)) : of.end();
                if (m != of.end()) {
                    motions.push_back(c);
                    put_u16(motions.back().data.data(), parts[m->second].name);
                }
            }
            for (const Chunk& c : model.chunks) {
                if (c.tag == "STRG" || c.tag == "MTN1") {
                    chunks.insert(chunks.end(), motions.begin(), motions.end());
                    motions.clear();
                }
                if (c.tag != "MTN1") {
                    chunks.push_back(c);
                }
            }
            return form_file(chunks);
        }

        // A motion (an MTNX, decoded) with what it leaves to the model at rest written in from `model` (a FORM, decoded:
        // the character's it was made for): a track for each angle it does not turn of a joint that rests turned, and
        // for the root's (joint 0's) position and, for `size`, its scale where it has none. So a model of the same
        // joints that rests otherwise takes the whole pose; its limbs stay their own length, but its legs, the
        // six joints from `legs` on unless it is -1, get the places they have in `model` too. A track's keys are Hermite,
        // at the first and the last frame, as the games' own are (every motion of more than a frame has two or more a
        // track); its byte in the table at +0xC is 13, as every track's in MP2. As a file of no compression; empty if
        // there is nothing to write in, or if either is not as expected.
        std::vector<uint8_t> posed_motion(const std::vector<uint8_t>& motion, const std::vector<uint8_t>& model, bool size,
            int legs) {
            constexpr uint16_t POSITION = 0x1745, ROTATION = 0x4C45, SCALE = 0x1B45, HERMITE = 0x23CD; // X; then Y, Z
            Car form{ form_chunks(model) };
            const Chunk* obj = form.chunk("OBJ1");
            if (!obj || motion.size() < 0x18 || rom_u32(motion, 0) != 0x4D544E58) { // "MTNX"
                return {};
            }
            const size_t length = motion.size(), tracks = rom_u16(motion, 8);
            const uint16_t frames = rom_u16(motion, 0xA);
            const size_t bytes = rom_u32(motion, 0xC), times = rom_u32(motion, 0x10), values = rom_u32(motion, 0x14);
            if (frames < 2 || 0x18 + 4 * tracks > length || bytes + tracks > times || times > values || values > length) {
                return {};
            }
            std::vector<uint8_t> old_tracks;
            std::set<std::pair<uint16_t, uint8_t>> has; // kind, joint
            size_t values_end = length;
            for (size_t t = 0; t < tracks; t++) {
                const size_t track = rom_u32(motion, 0x18 + 4 * t);
                if (track < values || track + 16 > length || motion[track + 8] != 0x80) {
                    return {};
                }
                values_end = std::min(values_end, track);
                has.insert({ rom_u16(motion, track), motion[track + 9] });
                old_tracks.insert(old_tracks.end(), motion.begin() + track, motion.begin() + track + 16);
            }
            std::vector<uint8_t> new_times(motion.begin() + times, motion.begin() + values);
            std::vector<uint8_t> new_values(motion.begin() + values, motion.begin() + values_end);
            const size_t key = new_times.size() / 2;
            new_times.resize(2 * key + 4);
            put_u16(&new_times[2 * key + 2], frames - 1);
            new_values.resize(new_values.size() & ~(size_t)3);
            std::vector<uint8_t> added;
            uint8_t joint = 0;
            for (const Object& o : objects(obj->data)) {
                if (o.kind != 0x3D) {
                    continue;
                }
                const bool turned = rom_u32(obj->data, o.transform + 12) << 1 != 0 // not 0 or -0
                    || rom_u32(obj->data, o.transform + 16) << 1 != 0 || rom_u32(obj->data, o.transform + 20) << 1 != 0;
                for (const auto& [kind, at] : { std::pair(POSITION, 0), std::pair(ROTATION, 12), std::pair(SCALE, 24) }) {
                    const bool leg = legs >= 0 && kind == POSITION && joint >= legs && joint < legs + 6;
                    if (kind == ROTATION ? !turned : (joint != 0 && !leg) || (kind == SCALE && !size)) {
                        continue;
                    }
                    for (int axis = 0; axis < 3; axis++) {
                        if (has.count({ (uint16_t)(kind + axis), joint })) {
                            continue;
                        }
                        const uint32_t rest = rom_u32(obj->data, o.transform + at + 4 * axis);
                        const size_t value = new_values.size() / 4, track = added.size();
                        new_values.resize(new_values.size() + 24); // two keys: the value and its two slopes, 0
                        put_u32(&new_values[4 * value], rest);
                        put_u32(&new_values[4 * value + 12], rest);
                        added.resize(track + 16);
                        put_u16(&added[track], kind + axis);
                        put_u16(&added[track + 2], HERMITE);
                        put_u16(&added[track + 6], frames);
                        added[track + 8] = 0x80;
                        added[track + 9] = joint;
                        put_u16(&added[track + 10], (uint16_t)key);
                        put_u16(&added[track + 12], (uint16_t)value);
                        put_u16(&added[track + 14], 2);
                    }
                }
                joint++;
            }
            if (added.empty()) {
                return {};
            }
            const size_t count = tracks + added.size() / 16;
            auto aligned = [](size_t n) { return (n + 3) & ~(size_t)3; };
            const size_t bytes_at = 0x18 + 4 * count, times_at = bytes_at + aligned(count);
            const size_t values_at = times_at + aligned(new_times.size()), tracks_at = values_at + new_values.size();
            std::vector<uint8_t> out(8 + tracks_at + 16 * count);
            uint8_t* data = &out[8];
            put_u32(&out[0], (uint32_t)(out.size() - 8));
            std::copy(motion.begin(), motion.begin() + 0x18, data);
            put_u32(data + 4, (uint32_t)(out.size() - 8 - 4));
            put_u16(data + 8, (uint16_t)count);
            put_u32(data + 0xC, (uint32_t)bytes_at);
            put_u32(data + 0x10, (uint32_t)times_at);
            put_u32(data + 0x14, (uint32_t)values_at);
            for (size_t t = 0; t < count; t++) {
                put_u32(data + 0x18 + 4 * t, (uint32_t)(tracks_at + 16 * t));
                data[bytes_at + t] = t < tracks ? motion[bytes + t] : 13;
            }
            std::copy(new_times.begin(), new_times.end(), data + times_at);
            std::copy(new_values.begin(), new_values.end(), data + values_at);
            std::copy(old_tracks.begin(), old_tracks.end(), data + tracks_at);
            std::copy(added.begin(), added.end(), data + tracks_at + old_tracks.size());
            return out;
        }

        // MP2's ROM as it is loaded: their files after it.
        void append(std::vector<uint8_t>& rom) {
            for (Set& s : sets) {
                const size_t dir = guest_dirs::dir_range(rom, guest_dirs::MP2_FS, s.dir).first;
                bool ours = dir != 0;
                for (uint16_t f : s.files) {
                    ours = ours && f < be32(rom, dir);
                }
                for (int g = 0; g < 2; g++) {
                    const Source& from = s.guest[g];
                    // A file after the ROM, its offset from the dir's start; 0 if none.
                    auto put = [&](const std::vector<uint8_t>& file) -> uint32_t {
                        if (file.empty()) {
                            return 0;
                        }
                        rom.resize((rom.size() + 15) & ~(size_t)15);
                        const uint32_t entry = (uint32_t)(rom.size() - dir);
                        rom.insert(rom.end(), file.begin(), file.end());
                        return entry;
                    };
                    uint32_t entry = 0; // the guest's one file, for every slot
                    if (ours && from.from == From::Character) {
                        entry = be32(rom, dir + 4 + 4 * s.files[from.character]);
                    }
                    else if (ours && from.from == From::Mp3) {
                        std::vector<uint8_t> file = s.mp3[g];
                        guest_dirs::as_mp2_compression(file);
                        entry = put(file);
                    }
                    else if (ours && from.from == From::Bubble) {
                        entry = put(guest_bubble(mp2_file(rom, s.dir, s.files[from.character]), decoded(s.mp3[g]), *from.bubble, from.own_name));
                    }
                    else if (ours && from.from == From::Made) {
                        std::vector<uint8_t> model;
                        if (!from.swaps.empty() || from.head || from.driver) {
                            model = guest_dirs::uncompressed(s.mp3[g]);
                            model.erase(model.begin(), model.begin() + std::min<size_t>(8, model.size()));
                        }
                        entry = put(made(mp2_file(rom, s.dir, s.files[from.character]), from, model));
                    }
                    else if (ours && from.from == From::Picture) {
                        entry = put(turned_picture(mp2_file(rom, s.dir, s.files[from.character]), from.hues));
                    }
                    else if (ours && from.from == From::Car) {
                        const std::vector<uint8_t> model = decoded(guest_dirs::uncompressed(s.mp3[g]));
                        const std::vector<uint8_t> car = mp2_file(rom, s.dir, s.files[from.character]);
                        entry = put(own_named((g == 0 ? waluigi_car : daisy_car)(car, model), g == 0 ? 'W' : 'D'));
                    }
                    else if (ours && from.from == From::Rider) {
                        entry = put(posed_rider(mp2_file(rom, s.dir, s.files[from.character]),
                            decoded(guest_dirs::uncompressed(s.mp3[g]))));
                    }
                    else if (ours && from.from == From::Posed) {
                        entry = put(posed_motion(mp2_file(rom, s.dir, s.files[from.character]),
                            guest_dirs::rest_model(rom, guest_dirs::MP2_FS,
                                guest_dirs::MP2_SLOT_DIRS[from.character], 0xD1), true));
                    }
                    bool all = true;
                    for (int c = 0; c < mp2::CHARACTERS; c++) {
                        s.entry[g][c] = ours && from.from == From::Recoloured
                            ? put(made(mp2_file(rom, s.dir, s.files[c]), from,
                                  mp2_file(rom, s.dir, s.files[from.character])))
                            : ours && from.from == From::Head ? put(slot_head(rom, g, c))
                            : ours && from.from == From::Face
                            ? put(face_strip(mp2_file(rom, s.dir, s.files[c]), decoded(guest_dirs::uncompressed(s.mp3[g]))))
                            : entry;
                        all = all && s.entry[g][c] != 0;
                    }
                    if (!all) {
                        fprintf(stderr, "[combined] MP2: no file of %s's for %s (a ROM not the US one?): the "
                            "stand-in's plays\n", NAMES[6 + g], s.minigames);
                    }
                }
                s.mp3[0].clear();
                s.mp3[1].clear();
            }
        }

        // The slots stand-ins play, their entries made their files (by `write`, which keeps the ROM's own).
        template <typename Write> void dress(const int (&stand_in)[mp2::CHARACTERS], Write write) {
            const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
            for (const Set& s : sets) {
                const uint32_t dir = mp2::FS + be32(rom, mp2::FS + 4 + 4 * s.dir);
                for (int c = 0; c < mp2::CHARACTERS; c++) {
                    const int g = stand_in[c] - 6;
                    if (g < 0 || g > 1 || s.entry[g][c] == 0) {
                        continue;
                    }
                    for (int i = 0; i < 4; i++) {
                        write(dir + 4 + 4 * s.files[c] + i, (uint8_t)(s.entry[g][c] >> (24 - 8 * i)));
                    }
                    fprintf(stderr, "[combined] MP2's %s's file 0x%02X%04X is %s's (%s)\n", NAMES[c], s.dir,
                        s.files[c], NAMES[6 + g], s.minigames);
                }
            }
        }
    }

    // Chance Time's blocks (MP2's, dir 0x44 file 2): one picture of seven frames, 32x32 each at 8 bits a pixel in one
    // palette, a flat icon of each character (Mario's to DK's, by the player's character) and Bowser's. Those of Waluigi,
    // Daisy and Party Extras' characters are made from their heads in MP3 (flat_icons.h), their colours added to the
    // palette. The file goes after MP2's ROM uncompressed, and while a stand-in plays its frame there is its guest's and
    // the dir's entry points at it; both are put back after (stand_in_rom).
    namespace chance_icons {
        constexpr uint32_t DIR = 0x44, FILE = 2;
        constexpr int FRAMES = 7, SIZE = flat_icons::SIZE;
        uint32_t entry = 0;                 // the copy, its offset from the dir's start; 0 none
        size_t frame_at[FRAMES]{};          // each frame's pixels in the ROM
        constexpr int EXTRA = flat_icons::GUESTS; // where Party Extras' characters' start in `icon`
        constexpr int ICONS = EXTRA + extra_guests::LOOKS;
        std::vector<uint8_t> icon[ICONS];   // Waluigi's, Daisy's, then Party Extras' characters' pixels

        // `f` (decoded: seven frames, 32x32 at 8 bits a pixel, in one palette) with the colours of the icons it has not
        // added to its palette, their pixels in `icon` (none of one whose head MP3's ROM did not give): made from their
        // heads, but MP1's Waluigi and Daisy as EmotionalDaisy drew them (drawn_icons.h). Each frame's pixels' offset is in `at`.
        // False if it is not so. The block's colour and the lines' are Mario's frame's. The palette's count is a byte: the
        // colours most of their pixels have come first, and one there is no room for is the nearest.
        bool make(std::vector<uint8_t>& f, flat_icons::Style style, uint32_t (&at)[FRAMES],
            std::vector<uint8_t> (&icon)[ICONS]) {
            bool ok = f.size() >= 0x20 + 12 * FRAMES && rom_u16(f, 0x10) == FRAMES && rom_u16(f, 0x18) == 8;
            const uint32_t palette = ok ? rom_u32(f, 0xC) : 0;
            const int colours = ok ? f[0x1A] : 0;
            ok = ok && palette + 2 * (size_t)colours == f.size();
            for (int i = 0; ok && i < FRAMES; i++) {
                at[i] = rom_u32(f, 0x20 + 12 * i);
                ok = rom_u16(f, 0x24 + 12 * i) == SIZE && rom_u16(f, 0x26 + 12 * i) == SIZE
                    && at[i] + SIZE * SIZE <= palette;
            }
            if (!ok) {
                return false;
            }
            std::vector<uint16_t> all;
            for (int i = 0; i < colours; i++) {
                all.push_back(rom_u16(f, palette + 2 * i));
            }
            // The block's is in the frame's corner, and the lines' is what most of its dark pixels have.
            int seen[256]{};
            int block = f[at[0]], line = -1;
            for (int i = 0; i < SIZE * SIZE; i++) {
                const int p = f[at[0] + i];
                seen[p]++;
                if (p < colours && std::max({ all[p] >> 11, all[p] >> 6 & 31, all[p] >> 1 & 31 }) < 20
                    && (line < 0 || seen[p] > seen[line])) {
                    line = p;
                }
            }
            if (block >= colours || line < 0) {
                return false;
            }
            const auto rgb = [&](int p) {
                uint32_t c = 0;
                for (int shift : { 11, 6, 1 }) {
                    c = c << 8 | (uint32_t)((all[p] >> shift & 31) * 255 / 31);
                }
                return c;
            };
            std::vector<uint16_t> drawn[ICONS];
            std::map<uint16_t, int> used;
            for (int i = 0; i < ICONS; i++) {
                icon[i].clear();
                const auto game = [&](int frame, int x, int y) {
                    const int p = f[at[frame] + y * SIZE + x];
                    return rgb(p < colours ? p : block);
                };
                for (uint32_t c : style == flat_icons::Style::MP1 && i < EXTRA ? drawn_icons::draw(i, game, rgb(block))
                        : flat_icons::draw(i, style, rgb(block), rgb(line))) {
                    uint16_t five = 1;
                    for (int shift : { 16, 8, 0 }) {
                        five |= (uint16_t)(((c >> shift & 0xFF) * 31 + 127) / 255 << (shift / 8 * 5 + 1));
                    }
                    drawn[i].push_back(five);
                    used[five]++;
                }
            }
            std::vector<std::pair<int, uint16_t>> most;
            for (const auto& [c, count] : used) {
                most.push_back({ -count, c });
            }
            std::sort(most.begin(), most.end());
            std::map<uint16_t, uint8_t> place;
            for (const auto& [count, c] : most) {
                auto apart = [c = c](uint16_t d) {
                    int sum = (d & 1) != 0 ? 0 : 1 << 16;
                    for (int shift : { 11, 6, 1 }) {
                        const int by = (c >> shift & 31) - (d >> shift & 31);
                        sum += by * by;
                    }
                    return sum;
                };
                size_t nearest = 0;
                for (size_t k = 1; k < all.size(); k++) {
                    if (apart(all[k]) < apart(all[nearest])) {
                        nearest = k;
                    }
                }
                constexpr int SAME = 6; // no further apart than this (squared, of 5 bits each) looks the same
                if (apart(all[nearest]) > SAME && all.size() < 255) {
                    nearest = all.size();
                    all.push_back(c);
                }
                place[c] = (uint8_t)nearest;
            }
            for (int i = 0; i < ICONS; i++) {
                for (uint16_t c : drawn[i]) {
                    icon[i].push_back(place[c]);
                }
            }
            for (size_t i = colours; i < all.size(); i++) {
                f.push_back(all[i] >> 8);
                f.push_back((uint8_t)all[i]);
            }
            f[0x1A] = (uint8_t)all.size();
            return true;
        }

        // MP2's ROM as it is loaded: the copy after it.
        void append(std::vector<uint8_t>& rom) {
            entry = 0;
            const size_t dir = guest_dirs::dir_range(rom, mp2::FS, DIR).first;
            std::vector<uint8_t> f = mp2_file(rom, DIR, FILE);
            uint32_t at[FRAMES]{};
            if (dir == 0 || !make(f, flat_icons::Style::MP2, at, icon)) {
                fprintf(stderr, "[combined] MP2: Chance Time's block icons are not as expected: a stand-in's shows\n");
                for (std::vector<uint8_t>& pixels : icon) {
                    pixels.clear();
                }
                return;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            entry = (uint32_t)(rom.size() - dir);
            for (int i = 0; i < FRAMES; i++) {
                frame_at[i] = rom.size() + 8 + at[i];
            }
            std::vector<uint8_t> head(8);
            put_u32(&head[0], (uint32_t)f.size());
            rom.insert(rom.end(), head.begin(), head.end());
            rom.insert(rom.end(), f.begin(), f.end());
        }

        // The slots stand-ins play, their frames their guests' and the dir's entry the copy (by `write`); and those of
        // Party Extras' characters (`looks`, -1 none).
        template <typename Write>
        void dress(const int (&stand_in)[mp2::CHARACTERS], const int (&looks)[mp2::CHARACTERS], Write write) {
            if (entry == 0) {
                return;
            }
            bool any = false;
            for (int c = 0; c < mp2::CHARACTERS; c++) {
                const int g = looks[c] >= 0 ? EXTRA + looks[c] : stand_in[c] - 6;
                if (g < 0 || g >= ICONS || icon[g].empty()) {
                    continue;
                }
                for (int i = 0; i < SIZE * SIZE; i++) {
                    write((uint32_t)(frame_at[c] + i), icon[g][i]);
                }
                any = true;
            }
            if (any) {
                const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
                const uint32_t dir = mp2::FS + guest_dirs::be32(rom, mp2::FS + 4 + 4 * DIR);
                for (int i = 0; i < 4; i++) {
                    write(dir + 4 + 4 * FILE + i, (uint8_t)(entry >> (24 - 8 * i)));
                }
            }
        }
    }

    // What the minigames of MP1 and MP2 have of one character each, made for Party Extras' characters (guest_files has
    // Waluigi's and Daisy's): the cars, tanks and balloons in their colours, their head on what has one, and themselves
    // where there is more to see of a player. MP3 has none of these, so each is Luigi's (or, of a rider or a driver,
    // Mario's), whose colours are told apart by their hue.
    namespace extra_pieces {
        using namespace guest_files;

        // The colours each is known by, MP3's: what a thing of theirs has most of, what goes with that, their hands, and
        // what they wear, with what is under it. A thing of one colour has the first, which nobody else in a party has:
        // Toad's is the white of his cap (only one of the two can play), Baby Bowser's his shell, the purple one darker than Waluigi's.
        enum Colour : uint8_t { MAIN, SECOND, SKIN, BODY, SHIRT, COLOURS };
        struct Shade { float hue, saturation, value; };
        constexpr Shade SHADES[extra_guests::LOOKS][COLOURS] = {
            { { 220, 0.04f, 1.0f }, { 220, 0.95f, 0.9f }, { 24, 0.42f, 0.95f }, { 228, 0.95f, 0.9f }, { 220, 0.04f, 0.95f } },
            { { 166, 0.85f, 0.95f }, { 18, 0.9f, 0.97f }, { 24, 0.42f, 0.95f }, { 18, 0.9f, 0.95f }, { 22, 0.6f, 1.0f } },
            { { 280, 0.9f, 0.55f }, { 40, 0.85f, 0.95f }, { 40, 0.8f, 0.95f }, { 280, 0.9f, 0.55f }, { 40, 0.85f, 0.95f } },
            { { 354, 0.9f, 0.55f }, { 40, 0.85f, 0.95f }, { 40, 0.8f, 0.95f }, { 354, 0.9f, 0.55f }, { 40, 0.85f, 0.95f } },
            { { 222, 0.85f, 0.7f }, { 40, 0.85f, 0.95f }, { 40, 0.8f, 0.95f }, { 222, 0.85f, 0.7f }, { 40, 0.85f, 0.95f } },
            { { 52, 0.88f, 0.95f }, { 343, 0.9f, 0.8f }, { 30, 0.35f, 0.95f }, { 343, 0.9f, 0.8f }, { 30, 0.35f, 0.95f } },
            { { 220, 0.04f, 1.0f }, { 46, 0.95f, 0.95f }, { 24, 0.42f, 0.95f }, { 228, 0.95f, 0.9f }, { 220, 0.04f, 0.95f } },
        };

        // The colours of a texture (guest_files' number of it; -1 the model's own, COL1; a picture has the one, 0) from
        // one hue to another, of more colour than `grey`, that become one of theirs. A colour is one paint's, the first
        // it fits. The palest and darkest of them keep their place, so a ramp stays one; `flat` ones are all of one colour.
        struct Paint {
            int texture;
            float from, to;
            Colour colour;
            float grey = 0.2f;
            bool flat = false;
        };

        struct Hsv { float h, s, v; };
        Hsv hsv_of(const uint8_t* c) {
            const float r = c[0] / 255.0f, g = c[1] / 255.0f, b = c[2] / 255.0f;
            const float hi = std::max({ r, g, b }), chroma = hi - std::min({ r, g, b });
            if (chroma <= 0) {
                return { 0, 0, hi };
            }
            const float hue = hi == r ? (g - b) / chroma : hi == g ? (b - r) / chroma + 2 : (r - g) / chroma + 4;
            return { std::fmod(hue * 60 + 360, 360.0f), chroma / hi, hi };
        }

        // `count` colours, `step` bytes each from `at` (a palette's RGBA8888), painted for a look. A model's own colours
        // are drawn about squared (`squared`), so those are the root of what is to be seen.
        void paint(std::vector<uint8_t>& form, size_t at, int count, std::span<const Paint> paints, int texture, int look,
            bool squared) {
            std::vector<int> whose(count, -1);
            std::vector<Hsv> was(count);
            for (int c = 0; c < count; c++) {
                was[c] = hsv_of(&form[at + 4 * c]);
                for (size_t p = 0; p < paints.size() && whose[c] < 0; p++) {
                    const float h = was[c].h;
                    if (paints[p].texture == texture && was[c].s >= paints[p].grey
                        && ((h >= paints[p].from && h <= paints[p].to) || (h - 360 >= paints[p].from && h - 360 <= paints[p].to))) {
                        whose[c] = (int)p;
                    }
                }
            }
            for (size_t p = 0; p < paints.size(); p++) {
                float s = 0, v = 0;
                for (int c = 0; c < count; c++) {
                    if (whose[c] == (int)p) {
                        s = std::max(s, was[c].s), v = std::max(v, was[c].v);
                    }
                }
                const Shade& shade = SHADES[look][paints[p].colour];
                for (int c = 0; c < count; c++) {
                    if (whose[c] != (int)p) {
                        continue;
                    }
                    // Where whites and greys are painted too, or are all there is, all are of the full colour.
                    const bool full = paints[p].flat || paints[p].grey <= 0 || s <= 0.25f;
                    const float saturation = shade.saturation * (full ? 1.0f : was[c].s / s);
                    const float value = shade.value * (paints[p].flat && was[c].v > 0.35f * v ? 1.0f : v > 0 ? was[c].v / v : 0);
                    for (int i = 0; i < 3; i++) {
                        const float m = std::fmod((float)(5 - 2 * i) + shade.hue / 60, 6.0f);
                        const float channel = value - value * saturation * std::max(0.0f, std::min({ m, 4 - m, 1.0f }));
                        form[at + 4 * c + i] = (uint8_t)std::lround(255 * (squared ? std::sqrt(channel) : channel));
                    }
                }
            }
        }

        // A model (FORM) so painted. False if it has not the textures.
        bool paint_model(std::vector<uint8_t>& form, std::span<const Paint> paints, int look) {
            size_t colour_chunk = 0;
            const std::vector<Texture> textures = form_textures(form, &colour_chunk);
            for (const Paint& p : paints) {
                if (p.texture < 0 ? colour_chunk == 0
                    : (size_t)p.texture >= textures.size() || textures[p.texture].pixels == 0) {
                    return false;
                }
            }
            if (colour_chunk != 0) {
                paint(form, colour_chunk + 2, rom_u16(form, colour_chunk), paints, -1, look, true);
            }
            for (size_t t = 0; t < textures.size(); t++) {
                if (textures[t].pixels != 0) {
                    paint(form, textures[t].palette, textures[t].colours, paints, (int)t, look, false);
                }
            }
            return true;
        }

        // A picture (picture_pixels' layout) so painted; empty if it is not one.
        std::vector<uint8_t> painted_picture(std::vector<uint8_t> f, std::span<const Paint> paints, int look) {
            int w = 0, h = 0;
            if (f.size() < 0x1C || picture_pixels(f, w, h).empty()) {
                return {};
            }
            const uint32_t palette = rom_u32(f, 0xC);
            std::vector<uint8_t> colours;
            for (int i = 0; i < f[0x1A]; i++) {
                const uint16_t c = rom_u16(f, palette + 2 * i);
                for (const int shift : { 11, 6, 1 }) {
                    colours.push_back((uint8_t)((c >> shift & 31) * 255 / 31));
                }
                colours.push_back((uint8_t)(c & 1));
            }
            paint(colours, 0, f[0x1A], paints, 0, look, false);
            for (int i = 0; i < f[0x1A]; i++) {
                const uint8_t* c = &colours[4 * i];
                put_u16(&f[palette + 2 * i], (uint16_t)((c[0] * 31 + 127) / 255 << 11 | (c[1] * 31 + 127) / 255 << 6
                    | (c[2] * 31 + 127) / 255 << 1 | c[3]));
            }
            return f;
        }

        // A texture's pixel, the number of its colour.
        int pixel(const std::vector<uint8_t>& form, const Texture& t, int x, int y) {
            const size_t i = (size_t)y * t.w + x;
            return t.bits == 8 ? form[t.pixels + i] : form[t.pixels + i / 2] >> (i % 2 ? 0 : 4) & 15;
        }
        void set_pixel(std::vector<uint8_t>& form, const Texture& t, int x, int y, int colour) {
            const size_t i = (size_t)y * t.w + x;
            uint8_t& b = form[t.pixels + (t.bits == 8 ? i : i / 2)];
            b = t.bits == 8 ? (uint8_t)colour : i % 2 ? (uint8_t)((b & 0xF0) | colour) : (uint8_t)((b & 0x0F) | colour << 4);
        }

        // Archer-ival's targets are a board with a picture of who it is, 32x48, on wood whose grain runs down it: Luigi's
        // with the wood where he was, from the row at the top he doesn't reach, and MP3's small picture of them on it.
        // False if it is not so.
        bool picture_on_board(std::vector<uint8_t>& form, int look) {
            constexpr int CLEAR = 1, SIDE = 32;
            const std::vector<Texture> textures = form_textures(form);
            const extra_guests::Icon& icon = extra_guests::icon(look);
            if (textures.empty() || textures[0].bits != 8 || textures[0].w != SIDE || textures[0].h != 48) {
                return false;
            }
            const Texture& t = textures[0];
            std::set<int> wood;
            for (int y = 0; y < t.h; y++) {
                for (int x = 0; x < t.w; x++) {
                    set_pixel(form, t, x, y, pixel(form, t, x, CLEAR));
                    wood.insert(pixel(form, t, x, y));
                }
            }
            std::vector<int> free; // the colours he had
            for (int c = 0; c < t.colours; c++) {
                if (!wood.count(c)) {
                    free.push_back(c);
                }
            }
            if (free.size() < icon.colours.size()) {
                return false;
            }
            for (size_t c = 1; c < icon.colours.size(); c++) {
                for (int i = 0; i < 3; i++) {
                    form[t.palette + 4 * free[c] + i] = (uint8_t)((icon.colours[c] >> (11 - 5 * i) & 31) * 255 / 31);
                }
                form[t.palette + 4 * free[c] + 3] = 0xFF;
            }
            for (int y = 0; y < SIDE; y++) {
                for (int x = 0; x < SIDE; x++) {
                    if (const int c = icon.pixels[y * SIDE + x]; c != 0) {
                        set_pixel(form, t, x, y + (t.h - SIDE) / 2, free[c]);
                    }
                }
            }
            return true;
        }

        // Sneak 'n' Snore's barrels have who is under each on the front, black in a red line on the staves, as a stencil:
        // Luigi's is his cap, its badge the wood. Theirs, by body: Toad, Baby Bowser and Belltop's hat ('#' black, '.' the
        // wood within).
        constexpr int STENCIL_W = 24, STENCIL_H = 20;
        constexpr const char* STENCILS[extra_guests::BODIES][STENCIL_H] = {
            { "         ######         ",
              "      #####..#####      ",
              "    #####......#####    ",
              "   #####........#####   ",
              "  ######........######  ",
              "  ######........######  ",
              " ########......######## ",
              " ....##############.... ",
              "#....##############....#",
              "#....##############....#",
              "#....##############....#",
              " ....###........###.... ",
              " ######..#....#..###### ",
              "     ##..#....#..##     ",
              "      #..#....#..#      ",
              "      #..........#      ",
              "      #...####...#      ",
              "       #........#       ",
              "        ##....##        ",
              "          ####          " },
            { "                        ",
              "  #        ##        #  ",
              "  ##      ####      ##  ",
              "   #     ######     #   ",
              "   ##    ######    ##   ",
              "   ### ########## ###   ",
              "   ##################   ",
              "   ##################   ",
              "    ###.#.####.#.###    ",
              "    ###.#.####.#.###    ",
              "   #####.######.#####   ",
              "    ################    ",
              "   #######.##.#######   ",
              "  ####################  ",
              "  ####################  ",
              "  ##.##############.##  ",
              "  ###.#..#..#..#..####  ",
              "   ##################   ",
              "     ##############     ",
              "       ##########       " },
            { "   ###            ###   ",
              "   #..##        ##..#   ",
              "   #....##    ##....#   ",
              "   #..##  ####  ##..#   ",
              "   ###  ########  ###   ",
              "      ############      ",
              "     ####......####     ",
              "    #####......#####    ",
              "    #########..#####    ",
              "   #########..#######   ",
              "   ########..########   ",
              "  #########..#########  ",
              "  #########..#########  ",
              "  ####################  ",
              " ###################### ",
              "########################",
              " ###################### ",
              "                        ",
              "                        ",
              "                        " }
        };
        // The wood where his was, its stripes going up to the right, and theirs on it. False if it is not his.
        bool stencil_on_barrel(std::vector<uint8_t>& form, int look) {
            constexpr int EMBLEM = 2, SIDE = 32, BLACK = 0xB, RED = 0xC, FIRST_OF_HIS = 0xA; // the last of the 16 colours are his
            const std::vector<Texture> textures = form_textures(form);
            if (textures.size() <= EMBLEM || textures[EMBLEM].bits != 4 || textures[EMBLEM].w != SIDE
                || textures[EMBLEM].h != SIDE || textures[EMBLEM].colours != 16) {
                return false;
            }
            const Texture& t = textures[EMBLEM];
            const std::vector<uint8_t> was = form;
            auto wood = [&](int x, int y) {
                return x >= 0 && y >= 0 && x < SIDE && y < SIDE && pixel(was, t, x, y) < FIRST_OF_HIS;
            };
            const char* const* stencil = STENCILS[extra_guests::body_of(look)];
            auto theirs = [&](int x, int y) {
                x -= (SIDE - STENCIL_W) / 2, y -= (SIDE - STENCIL_H) / 2;
                return x >= 0 && y >= 0 && x < STENCIL_W && y < STENCIL_H ? stencil[y][x] : ' ';
            };
            for (int y = 0; y < SIDE; y++) {
                for (int x = 0; x < SIDE; x++) {
                    if (theirs(x, y) == '#') {
                        set_pixel(form, t, x, y, BLACK);
                        continue;
                    }
                    if (theirs(x, y) == ' ' && (theirs(x - 1, y) != ' ' || theirs(x + 1, y) != ' ' || theirs(x, y - 1) != ' '
                        || theirs(x, y + 1) != ' ')) {
                        set_pixel(form, t, x, y, RED);
                        continue;
                    }
                    for (int k = 0; k < SIDE; k++) {
                        if (const int way = wood(x - k, y + k) ? -k : k; wood(x + way, y - way)) {
                            set_pixel(form, t, x, y, pixel(was, t, x + way, y - way));
                            break;
                        }
                    }
                }
            }
            return true;
        }

        // Where a head of theirs goes, for each body (extra_guests::body_of: Toad's, Baby Bowser's, Belltop's): how big,
        // of the size it has on them, and how far from where Luigi's is.
        struct Fit { float size, x, y, z; };

        // Baby Bowser's where it is on what isn't his body (a tank, a pin, a car's seat), which is made for Mario's: his is
        // most of him, half as big again as Mario's, so it hid what it sat on (#885). A little less than Mario's.
        constexpr float BABY_BOWSERS_HEAD = 0.7f;

        // Slot Car Derby's race gives the head on a car its size and its move (x, y) from its own tables, by the slot's
        // character (MP1's overlay 0x25, 0x80100CE8 and 0x80100D04; MP2's 0x30, 0x8010F4A8 and 0x8010F4C4). Baby Bowser's
        // is BABY_BOWSERS_HEAD of Mario's size, not moved, in whichever slot. MP1's rules do the same
        // (mp1-patches/slot_car.c).
        struct SlotCarHeads {
            uint32_t sizes, moves; // in the ROM, by character, Koopa the 7th: a float each, and two
            float mario, koopa;
        };
        constexpr SlotCarHeads MP1_SLOT_CAR_HEADS{ 0x1CC5B8, 0x1CC5D4, 1.2f, 0.9f };
        constexpr SlotCarHeads MP2_SLOT_CAR_HEADS{ 0x245388, 0x2453A4, 1.32f, 0.99f };

        // `put(address, word)` writes a word of the ROM for as long as the minigame plays.
        template <typename Put>
        void slot_car_heads(std::span<const uint8_t> rom, const SlotCarHeads& heads, int slot, int look, Put put) {
            if (look < 0 || extra_guests::body_of(look) != 1) {
                return;
            }
            // Koopa's, as nobody plays in his place: it is never one written here.
            if (heads.moves + 8 * 7 > rom.size()
                || guest_dirs::be32(rom, heads.sizes + 4 * 6) != std::bit_cast<uint32_t>(heads.koopa)) {
                fprintf(stderr, "[combined] Slot Car Derby's head sizes are not at ROM 0x%X: left as they are\n", heads.sizes);
                return;
            }
            put(heads.sizes + 4 * (uint32_t)slot, std::bit_cast<uint32_t>(heads.mario * BABY_BOWSERS_HEAD));
            put(heads.moves + 8 * (uint32_t)slot, 0u);
            put(heads.moves + 8 * (uint32_t)slot + 4, 0u);
            fprintf(stderr, "[combined] Slot Car Derby: character %d's head on the car is %s's\n", slot,
                extra_guests::name(look));
        }

        // The part of `form` (decoded) whose name ends so, `size` times as big about its own place: false if it has none.
        bool resize_part(std::vector<uint8_t>& form, const char* name, float size) {
            Car model{ form_chunks(form) };
            Chunk *obj = model.chunk("OBJ1"), *strg = model.chunk("STRG");
            if (!obj || !strg) {
                return false;
            }
            const std::vector<std::string> names = strg_names(strg->data);
            for (const Object& o : objects(obj->data)) {
                if (o.transform == 0 || o.name >= names.size() || !names[o.name].ends_with(name)) {
                    continue;
                }
                // Where it has a skeleton the part is where its bone is, whatever its own place: of 56 bytes from 3, the
                // name (u16) at 1, and as an object's the position, rotation and size (nine floats) from 3.
                Chunk* skl = model.chunk("SKL1");
                std::vector<uint8_t>& data = skl ? skl->data : obj->data;
                size_t place = skl ? 0 : o.transform;
                for (size_t bone = 3; skl && bone + 56 <= data.size() && place == 0; bone += 56) {
                    place = (data[bone + 1] << 8 | data[bone + 2]) == o.name ? bone + 3 : 0;
                }
                if (place == 0) {
                    return false;
                }
                for (size_t at = place + 24; at < place + 36; at += 4) {
                    put_u32(&data[at], std::bit_cast<uint32_t>(std::bit_cast<float>(rom_u32(data, at)) * size));
                }
                const std::vector<uint8_t> file = form_file(model.chunks);
                form.assign(file.begin() + 8, file.end());
                return true;
            }
            return false;
        }

        // How a file is made of the one the minigame has (Luigi's, or each slot's own).
        struct Recipe {
            std::span<const Paint> paints{};
            const Head* head = nullptr;     // their head for the mesh (with_head)
            const Driver* driver = nullptr; // their head for the driver of the textures (with_driver)
            Fit fit[extra_guests::BODIES]{ { 1, 0, 0, 0 }, { BABY_BOWSERS_HEAD, 0, 0, 0 }, { 1, 0, 0, 0 } };
            // Named their own: MP1 and MP2 draw one texture of a name. Not where a minigame looks for a slot's names.
            bool own_name = true;
            bool (*draw)(std::vector<uint8_t>& form, int look) = nullptr; // what else is on it, before its colours
            const char* place = nullptr; // the part the minigame joins their head to (resize_part), sized as `fit` says
        };

        // The recipe's file of `form` (decoded) for a look, decoded; empty if it is not as expected.
        std::vector<uint8_t> made(std::vector<uint8_t> form, const Recipe& recipe, int look) {
            const Fit& fit = recipe.fit[extra_guests::body_of(look)];
            if (recipe.head) {
                Head head = *recipe.head;
                head.size *= fit.size, head.x += fit.x, head.y += fit.y, head.z += fit.z;
                form = with_head(form, extra_guests::model(look, GUEST_HEAD, "", ""), head);
            }
            if (recipe.driver) {
                constexpr const char* GROUPS[extra_guests::BODIES] = { "c100_1-atama_group", "c162_000-atama_group", "kao_group" };
                Driver driver = *recipe.driver;
                driver.group = GROUPS[extra_guests::body_of(look)];
                driver.size *= fit.size, driver.x += fit.x, driver.y += fit.y, driver.z += fit.z;
                form = with_driver(form, extra_guests::model(look, "", "", ""), driver);
            }
            if (recipe.place && fit.size != 1 && !resize_part(form, recipe.place, fit.size)) {
                return {};
            }
            if (form.empty() || (recipe.draw && !recipe.draw(form, look)) || !paint_model(form, recipe.paints, look)
                || (recipe.own_name && !own_names(form, (char)('0' + look)))) {
                return {};
            }
            return form;
        }

        // A hand of Mario's or Luigi's hangs from its arm, down along y; each of theirs lies out to its side, the right one
        // along -x (retarget.h's hands_out), and their arms' movements are turned for that. So what one of Luigi's holds is
        // turned as far in theirs: as it hung, Shy Guy Says' flags lay flat against them (issue 1134). `mesh` is the hand's
        // number among the model's meshes, in their order.
        bool lay_out_hand(std::vector<uint8_t>& form, int mesh, bool right) {
            constexpr uint8_t MESH = 0x3A, QUAD = 0x35;
            constexpr size_t POINTS = 8, POINT = 9; // VTX1: a point's x, y and z (s16) and its normal's (s8)
            Car model{ form_chunks(form) };
            Chunk *obj = model.chunk("OBJ1"), *fac = model.chunk("FAC1"), *vtx = model.chunk("VTX1");
            if (!obj || !fac || !vtx) {
                return false;
            }
            size_t first = 0, last = 0;
            for (size_t p = 5; p + 9 <= obj->data.size(); p += 2 + obj->data[p]) {
                if (obj->data[p + 1] == MESH && mesh-- == 0) {
                    first = rom_u16(obj->data, p + 5), last = first + rom_u16(obj->data, p + 7);
                    break;
                }
            }
            std::set<size_t> points;
            for (size_t p = 7, face = 0; face < last && p + 2 <= fac->data.size(); face++) {
                const size_t corners = fac->data[p + 1] == QUAD ? 4 : 3, end = p + 2 + 12 * corners + 4;
                for (size_t k = 0; face >= first && k < corners && end <= fac->data.size(); k++) {
                    points.insert(rom_u16(fac->data, p + 2 + 12 * k));
                }
                p = end;
            }
            if (points.empty() || POINTS + (*points.rbegin() + 1) * POINT > vtx->data.size()) {
                return false;
            }
            const int side = right ? 1 : -1;
            for (const size_t i : points) {
                uint8_t* at = &vtx->data[POINTS + i * POINT];
                const int x = (int16_t)(at[0] << 8 | at[1]), y = (int16_t)(at[2] << 8 | at[3]);
                put_u16(at, (uint16_t)(int16_t)std::clamp(side * y, -32768, 32767));
                put_u16(at + 2, (uint16_t)(int16_t)std::clamp(-side * x, -32768, 32767));
                const int nx = (int8_t)at[6], ny = (int8_t)at[7];
                at[6] = (uint8_t)(int8_t)std::clamp(side * ny, -127, 127);
                at[7] = (uint8_t)(int8_t)std::clamp(-side * nx, -127, 127);
            }
            const std::vector<uint8_t> file = form_file(model.chunks);
            form.assign(file.begin() + 8, file.end());
            return true;
        }
        bool lay_out_right(std::vector<uint8_t>& form, int) { return lay_out_hand(form, 0, true); }
        bool lay_out_left(std::vector<uint8_t>& form, int) { return lay_out_hand(form, 0, false); }

        // Luigi's, in both games: his greens, his blues.
        constexpr Head RIDER_HEAD{ "c001_000-atama_2", 1, 0, 0, 0, 0 }, CARTA_HEAD{ "141_atama_all-atama_2", 1, 0, 0, 0, 0 };
        constexpr Head TANK_HEAD{ "143tank-l_head", 1, 7.4f, 0, 0, 0 }, PENGUIN_HEAD{ "pengin-atama", 1.12f, 0, 0, 0.96f, 2.34f };
        constexpr Head SUB_HEAD{ "m177_kyara-atama_4_1", 0.99f, 6.5f, -57.38f, 43.71f, 13.55f };
        constexpr Head OTHER_SUB_HEAD{ "m177_kyara-atama_4", 0.99f, 4.8f, 73.43f, 40.15f, 16.48f };
        constexpr Head PASSENGER_HEAD{ "kyara-atama_4", 1, 0, 0, 0, 0 };
        constexpr Driver IN_CAR{ LUIGI_IN_CAR, "", 1.02f, 2.5f, 0, 63.63f, -17.26f };
        constexpr Driver IN_ED_CAR{ LUIGI_IN_ED_CAR, "", 1, 4, 0, 50.1f, -37.58f };

        constexpr Paint TANK_PAINTS[] = { { 0, 190, 240, MAIN } };
        constexpr Paint SHELL_PAINTS[] = { { 1, -1, 361, MAIN } }; // each slot's own ramp
        constexpr Paint PENGUIN_PAINTS[] = { { -1, 140, 185, MAIN } };
        constexpr Paint CAR_PAINTS[] = { { 0, 60, 185, MAIN } };
        constexpr Paint SLOT_CAR_PAINTS[] = { { 0, 90, 200, MAIN }, { 0, 205, 260, SECOND }, { 1, 150, 200, MAIN } };
        constexpr Paint MP1_SLOT_CAR_PAINTS[] = { { 0, 90, 170, MAIN }, { 0, 190, 260, SECOND } };
        constexpr Paint BALLOON_PAINTS[] = { { 0, 60, 200, MAIN, 0.05f } };
        constexpr Paint SALVAGE_PAINTS[] = { { 1, 205, 245, MAIN }, { 2, 90, 190, SECOND }, { 3, 205, 245, MAIN } };
        constexpr Paint PLAYER_PIN_PAINTS[] = { { -1, 90, 150, SECOND }, { -1, 255, 295, MAIN } };
        constexpr Paint PIN_PAINTS[] = { { 0, 90, 150, SECOND }, { 0, 255, 295, MAIN }, { -1, 90, 150, SECOND } };
        // MP1's have every slot's stripes in one texture, each on white: theirs are on their second colour.
        constexpr Paint MP1_PIN_PAINTS[] = { { 0, -1, 361, MAIN, 0.2f, true }, { 0, -1, 361, SECOND, 0 } };
        constexpr Paint FAR_HEAD_PAINTS[] = { { -1, 90, 150, MAIN }, { -1, 10, 60, SKIN } };
        constexpr Paint BARREL_PAINTS[] = { { 0, 60, 130, MAIN }, { 2, 60, 130, MAIN } };
        constexpr Paint HAND_PAINTS[] = { { 0, 90, 185, SKIN }, { 0, -1, 361, SKIN, 0 } }; // the sleeve; the glove
        constexpr Paint BACK_PAINTS[] = { { 0, 90, 185, SHIRT }, { 0, 200, 260, BODY }, { 0, 40, 70, BODY } }; // and the buttons

        constexpr Recipe RIDER{ {}, &RIDER_HEAD }, CARTA{ {}, &CARTA_HEAD };
        // The camera is behind the plane, and the passenger's head is right before the pilot's back: as big as they have
        // them, a Toad's cap and Belltop's were near twice as wide as the others' heads and hid the pilot (#906).
        constexpr Recipe PASSENGER{ {}, &PASSENGER_HEAD, nullptr,
            { { 0.68f, 0, -6, 4 }, { BABY_BOWSERS_HEAD, 0, 0, 0 }, { 0.73f, 0, -4, 0 } } };
        constexpr Recipe TANK{ TANK_PAINTS, &TANK_HEAD }, PENGUIN{ PENGUIN_PAINTS, &PENGUIN_HEAD };
        // Under the sub's glass, which their heads as they are come out of.
        constexpr Recipe SUB{ {}, &SUB_HEAD, nullptr, { { 0.68f, 0, -3, 0 }, { 0.66f, 0, -1, -6 }, { 0.73f, 0, 7, 6 } } };
        constexpr Recipe OTHER_SUB{ {}, &OTHER_SUB_HEAD, nullptr,
            { { 0.68f, 0, -10, 6 }, { 0.66f, 0, -3, -12 }, { 0.73f, 0, 1, 12 } } };
        constexpr Recipe CAR{ CAR_PAINTS, nullptr, &IN_CAR }, ED_CAR{ CAR_PAINTS, nullptr, &IN_ED_CAR };
        constexpr Recipe SHELL{ .paints = SHELL_PAINTS, .own_name = false };
        // The race sizes the head on a car itself, by a table (slot_car_heads).
        constexpr Recipe SLOT_CAR{ .paints = SLOT_CAR_PAINTS };
        constexpr Recipe MP1_SLOT_CAR{ .paints = MP1_SLOT_CAR_PAINTS };
        constexpr Recipe SALVAGE{ .paints = SALVAGE_PAINTS, .place = "kubi_group" };
        constexpr Recipe BALLOON{ BALLOON_PAINTS }, PIN{ PIN_PAINTS };
        constexpr Recipe MP1_PIN{ .paints = MP1_PIN_PAINTS, .place = "kaodamy_group" };
        constexpr Recipe BARREL{ .paints = BARREL_PAINTS, .draw = stencil_on_barrel };
        constexpr Recipe PLAYER_PIN{ .paints = PLAYER_PIN_PAINTS, .own_name = false, .place = "kaodamy_2" };
        constexpr Recipe FAR_HEAD{ .paints = FAR_HEAD_PAINTS, .own_name = false };
        constexpr std::array<float, 3> RIDER_LIFT[extra_guests::BODIES] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
        constexpr std::array<float, 3> PILOT_LIFT[extra_guests::BODIES] = { { 0, 18, 0 }, { 0, 20, -10 }, { 0, 6, 0 } };
        constexpr float PILOT_HEAD[extra_guests::BODIES] = { 0.78f, 0.8f, 0.8f }; // as near the others' as the passengers'
        constexpr Recipe HAND{ HAND_PAINTS }, BACK{ BACK_PAINTS };
        constexpr Recipe RIGHT_FLAG{ .paints = HAND_PAINTS, .draw = lay_out_right };
        constexpr Recipe LEFT_FLAG{ .paints = HAND_PAINTS, .draw = lay_out_left };
        constexpr Recipe TARGET{ .draw = picture_on_board };
    }

    // Shell Shocked's hits left, as shells in the corner of each player's view (MP2's, dir 0x32 file 0x14): a picture of 28
    // frames, 40x32 each at 8 bits a pixel in one palette, four of each character (1 to 4 shells, Mario's to DK's by
    // the player's character) and of Bowser's. Waluigi's and Daisy's are Mario's with his red turned to the colours of
    // their shells in the 3D view (guest_files), Party Extras' characters' to their tanks' (extra_pieces). The palette
    // has no room for more (254 colours), so they go where the slot's own frames alone have theirs, and no other's
    // change. As chance_icons: the file goes after MP2's ROM uncompressed, and its bytes and the dir's entry are a
    // stand-in's, or an extra's, while one plays.
    namespace shell_icons {
        constexpr uint32_t DIR = 0x32, FILE = 0x14;
        constexpr int EACH = 4, KINDS = mp2::CHARACTERS + 1, W = 40, H = 32, PIXELS = EACH * W * H;
        // The shells' own (WALUIGI_SHELL_HUES, DAISY_SHELL_HUES), of a wider span: the picture's red has browns in it.
        constexpr guest_files::Hue HUES[2] = { { 0, -20, 32, 262, 1.0f, 0.95f }, { 0, -20, 32, 35, 1.15f, 1.3f } };
        constexpr extra_pieces::Paint EXTRAS[] = { { 0, -20, 32, extra_pieces::MAIN } }; // that red, one of theirs
        struct Dress {
            std::vector<uint8_t> pixels;                      // the slot's four frames, one after the other
            std::vector<std::pair<uint8_t, uint16_t>> colours; // the palette's entries it changes
        };
        uint32_t entry = 0;                 // the copy, its offset from the dir's start; 0 none
        size_t palette_at = 0;              // its palette in the ROM
        size_t frame_at[KINDS * EACH]{};    // each frame's pixels in the ROM
        Dress dresses[2 + extra_guests::LOOKS][mp2::CHARACTERS]; // Waluigi's, Daisy's, each extra's look's, in each slot

        // The dresses of the file `f` (decoded), each frame's pixels' offset in `at`. False if it is not as expected.
        bool make(const std::vector<uint8_t>& f, uint32_t (&at)[KINDS * EACH]) {
            bool ok = f.size() >= 0x20 + 12 * KINDS * EACH && rom_u16(f, 0x10) == KINDS * EACH && rom_u16(f, 0x18) == 8;
            const uint32_t palette = ok ? rom_u32(f, 0xC) : 0;
            const int colours = ok ? f[0x1A] : 0;
            ok = ok && palette + 2 * (size_t)colours <= f.size();
            for (int i = 0; ok && i < KINDS * EACH; i++) {
                at[i] = rom_u32(f, 0x20 + 12 * i);
                ok = rom_u16(f, 0x24 + 12 * i) == W && rom_u16(f, 0x26 + 12 * i) == H
                    && (size_t)at[i] + W * H <= palette;
            }
            if (!ok) {
                return false;
            }
            int used[KINDS][256]{}; // how many pixels of each character's have each colour
            for (int i = 0; i < KINDS * EACH; i++) {
                for (int p = 0; p < W * H; p++) {
                    used[i / EACH][f[at[i] + p]]++;
                }
            }
            auto only = [&](int kind, int colour) { // whether that character's frames alone have it
                for (int k = 0; k < KINDS; k++) {
                    if ((used[k][colour] != 0) != (k == kind)) {
                        return false;
                    }
                }
                return true;
            };
            std::vector<uint8_t> marios; // the palette, in RGBA8888, of his colours: the others are clear
            for (int i = 0; i < colours; i++) {
                const uint16_t c = used[0][i] == 0 ? 0 : rom_u16(f, palette + 2 * i);
                for (const int shift : { 11, 6, 1 }) {
                    marios.push_back((uint8_t)((c >> shift & 31) * 255 / 31));
                }
                marios.push_back((uint8_t)(c & 1));
            }
            for (int g = 0; g < (int)std::size(dresses); g++) {
                std::vector<uint8_t> theirs = marios;
                if (g >= 2) {
                    extra_pieces::paint(theirs, 0, colours, EXTRAS, 0, g - 2, false);
                }
                // Mario's colours that turn, and those his frames alone have (his slot may be the other guest's).
                std::vector<guest_files::Colour> turned;
                int place[256];
                std::fill(std::begin(place), std::end(place), -1);
                for (int i = 0; i < colours; i++) {
                    if (used[0][i] == 0) {
                        continue;
                    }
                    uint8_t* const rgb = &theirs[4 * i];
                    if (g < 2 && rgb[3] != 0) {
                        guest_files::turn(rgb, HUES[g]);
                    }
                    if (memcmp(rgb, &marios[4 * i], 3) != 0 || only(0, i)) {
                        place[i] = (int)turned.size();
                        turned.push_back({ rgb[0], rgb[1], rgb[2], rgb[3] * 255, used[0][i] });
                    }
                }
                for (int slot = 0; slot < mp2::CHARACTERS; slot++) {
                    std::vector<uint8_t> room;
                    for (int i = 0; i < colours; i++) {
                        if (only(slot, i)) {
                            room.push_back((uint8_t)i);
                        }
                    }
                    if (room.empty() || turned.empty()) {
                        return false;
                    }
                    std::vector<guest_files::Colour> fit = turned;
                    guest_files::merge(fit, room.size());
                    Dress& d = dresses[g][slot];
                    d = {};
                    for (size_t i = 0; i < fit.size(); i++) {
                        const guest_files::Colour& k = fit[i];
                        d.colours.push_back({ room[i], (uint16_t)((k.r * 31 + 127) / 255 << 11
                            | (k.g * 31 + 127) / 255 << 6 | (k.b * 31 + 127) / 255 << 1 | (k.a >= 128)) });
                    }
                    for (int i = 0; i < PIXELS; i++) {
                        const uint8_t p = f[at[i / (W * H)] + i % (W * H)];
                        d.pixels.push_back(place[p] < 0 ? p : room[guest_files::nearest(fit, turned[place[p]])]);
                    }
                }
            }
            return true;
        }

        // MP2's ROM as it is loaded: the copy after it.
        void append(std::vector<uint8_t>& rom) {
            entry = 0;
            const size_t dir = guest_dirs::dir_range(rom, mp2::FS, DIR).first;
            const std::vector<uint8_t> f = mp2_file(rom, DIR, FILE);
            uint32_t at[KINDS * EACH]{};
            if (dir == 0 || !make(f, at)) {
                fprintf(stderr, "[combined] MP2: Shell Shocked's hits left are not as expected: a stand-in's, or an"
                    " extra's, show\n");
                return;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            entry = (uint32_t)(rom.size() - dir);
            palette_at = rom.size() + 8 + rom_u32(f, 0xC);
            for (int i = 0; i < KINDS * EACH; i++) {
                frame_at[i] = rom.size() + 8 + at[i];
            }
            std::vector<uint8_t> head(8);
            put_u32(&head[0], (uint32_t)f.size());
            rom.insert(rom.end(), head.begin(), head.end());
            rom.insert(rom.end(), f.begin(), f.end());
        }

        // The slots stand-ins and extras (`looks`, -1 none) play, their frames and colours theirs and the dir's entry the
        // copy (by `write`).
        template <typename Write>
        void dress(const int (&stand_in)[mp2::CHARACTERS], const int (&looks)[mp2::CHARACTERS], Write write) {
            if (entry == 0) {
                return;
            }
            bool any = false;
            for (int c = 0; c < mp2::CHARACTERS; c++) {
                const int g = looks[c] >= 0 ? 2 + looks[c] : stand_in[c] - 6;
                if (g < 0 || (looks[c] < 0 && g > 1)) {
                    continue;
                }
                const Dress& d = dresses[g][c];
                for (int i = 0; i < PIXELS; i++) {
                    write((uint32_t)(frame_at[EACH * c + i / (W * H)] + i % (W * H)), d.pixels[i]);
                }
                for (const auto& [i, colour] : d.colours) {
                    write((uint32_t)(palette_at + 2 * i), (uint8_t)(colour >> 8));
                    write((uint32_t)(palette_at + 2 * i + 1), (uint8_t)colour);
                }
                any = true;
            }
            if (any) {
                const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
                const uint32_t dir = mp2::FS + guest_dirs::be32(rom, mp2::FS + 4 + 4 * DIR);
                for (int i = 0; i < 4; i++) {
                    write(dir + 4 + 4 * FILE + i, (uint8_t)(entry >> (24 - 8 * i)));
                }
            }
        }
    }

    // The balls of Bumper Balls (and MP1's Bumper Ball Maze) and the boards of Skateboard Scamper (and MP1's Piranha's
    // Pursuit) are one model for all, whose texture the game swaps by its name for the one of the player's character
    // (MP1's func_80027AC8, MP2's func_8002BB4C; the rules screens' too): Mario's is in the model's file, the others' (the
    // boards' with Mario's again) in the file after. So a stand-in or an extra had the slot's colours, another one's each
    // time they played as another (issue #953). Each picture has two parts that change from character to character, and
    // theirs is Mario's with those two in their own colours. As shell_icons: the files go after the ROM uncompressed,
    // their palettes made wide enough for any of the pictures, and the slot's picture there and the dir's entries are
    // theirs while they play.
    namespace slot_pictures {
        enum Game { MP1, MP2 };
        constexpr int SLOTS = mp2::CHARACTERS, WIDE = 16; // colours a 4-bit palette can have
        enum Part : uint8_t { MAIN, SECOND, PARTS };

        // One of Mario's picture's colours: its part's colour, as bright as `value` of it, `share` of the way to `into`
        // (0xRRGGBB) where the picture goes from one colour to the next.
        struct Tint { uint8_t entry; Part part; float value = 1; uint32_t into = 0; float share = 0; };
        constexpr uint32_t WHITE = 0xFDFDFD, GOLD = 0xFBBA05;
        // MP1's ball: a face, with the mane, the nose and the lips round it (most of the ball) in the other colour.
        constexpr Tint MP1_BALL[] = { { 9, MAIN }, { 1, MAIN, 0.9f }, { 0, MAIN, 0.8f }, { 12, MAIN, 0.72f },
            { 2, MAIN, 0.62f }, { 10, MAIN, 0.5f }, { 13, MAIN, 0.35f }, { 5, SECOND }, { 4, SECOND, 0.88f },
            { 6, SECOND, 0.7f } };
        // MP1's board: the cloth a gold star is on, and a wedge in the middle.
        constexpr Tint MP1_BOARD[] = { { 0, MAIN }, { 10, MAIN }, { 9, MAIN, 1, WHITE, 0.5f }, { 5, SECOND, 0.8f },
            { 7, SECOND, 0.95f } };
        // MP2's ball: its ground, and the star in a gold ring.
        constexpr Tint MP2_BALL[] = { { 0, MAIN }, { 1, MAIN, 1, GOLD, 0.1f }, { 2, MAIN, 1, GOLD, 0.25f },
            { 3, MAIN, 1, GOLD, 0.55f }, { 15, SECOND }, { 12, SECOND, 1, GOLD, 0.1f }, { 14, SECOND, 1, GOLD, 0.35f },
            { 13, SECOND, 1, GOLD, 0.6f } };
        // MP2's board: the ground behind a Boo, and a flash across it.
        constexpr Tint MP2_BOARD[] = { { 0, MAIN }, { 1, MAIN, 0.64f }, { 13, SECOND }, { 12, SECOND, 0.86f },
            { 14, SECOND, 0.6f } };

        struct Set {
            const char* what;
            Game game;
            int dir;
            int files[2];
            const char* names[SLOTS]; // each slot's picture's
            int colours;              // how many Mario's has
            std::span<const Tint> tints;
        };
        constexpr Set SETS[] = {
            { "Bumper Balls (balls)", MP1, 0x31, { 1, 2 }, { "38mt001_DEF", "38mt002_DEF", "38mt003_DEF", "38mt004_DEF",
                "38mt005_DEF", "38mt006_DEF" }, 14, MP1_BALL },
            { "Skateboard Scamper (boards)", MP1, 0x28, { 3, 6 }, { "27mt003_DEF", "27mt004_DEF", "27mt005_DEF",
                "27mt006_DEF", "27mt007_DEF", "27mt008_DEF" }, 11, MP1_BOARD },
            { "Bumper Balls (balls)", MP2, 0x3A, { 6, 7 }, { "152_01a_DEF", "152_01b_DEF", "152_01c_DEF", "152_01d_DEF",
                "152_01e_DEF", "152_01f_DEF" }, 16, MP2_BALL },
            { "Skateboard Scamper (boards)", MP2, 0x3F, { 0x0B, 0x0C }, { "m159_00_DEF", "m159_01_DEF", "m159_02_DEF",
                "m159_03_DEF", "m159_04_DEF", "m159_05_DEF" }, 15, MP2_BOARD },
        };

        // Waluigi's and Daisy's two colours; an extra's are extra_pieces' first two. Daisy's first is a lighter orange than
        // Wario's and DK's, and her second no other ball or board has.
        constexpr extra_pieces::Shade GUESTS[2][PARTS] = { { { 266, 0.72f, 0.75f }, { 255, 0.35f, 0.22f } },
            { { 36, 0.62f, 1.0f }, { 178, 0.8f, 0.75f } } };

        struct Place { uint32_t pixels, palette; }; // a slot's picture in the copies, in the ROM
        struct Made {
            uint32_t entry[2]{};                  // the copies, from the dir's start; 0 none
            std::vector<Place> places[SLOTS];
            std::vector<uint8_t> pixels;          // Mario's
            uint8_t palettes[2 + extra_guests::LOOKS][4 * WIDE]{}; // it in Waluigi's, Daisy's and each extra's look's colours
        };
        Made made[std::size(SETS)];

        void tint(uint8_t* c, const extra_pieces::Shade& shade, const Tint& t) {
            for (int i = 0; i < 3; i++) {
                const float m = std::fmod((float)(5 - 2 * i) + shade.hue / 60, 6.0f);
                const float own = shade.value * t.value * (1 - shade.saturation * std::max(0.0f, std::min({ m, 4 - m, 1.0f })));
                const float into = (float)(t.into >> (16 - 8 * i) & 0xFF) / 255;
                c[i] = (uint8_t)std::lround(255 * (own + (into - own) * t.share));
            }
        }

        // The name of a texture: its number's in the model's strings (STRG: u16 count, each one's length, the strings).
        std::string name_of(const guest_files::Chunk& strings, int id) {
            const std::vector<uint8_t>& s = strings.data;
            const int count = s.size() < 2 ? 0 : rom_u16(s, 0);
            size_t at = 2 + (size_t)count;
            if (id >= count || at > s.size()) {
                return {};
            }
            for (int i = 0; i < id; i++) {
                at += s[2 + i];
            }
            return at + s[2 + id] > s.size() ? std::string() : std::string((const char*)&s[at], s[2 + id]);
        }

        // One set's copies, as files of no compression, and where each slot's pictures are in each (from the file's start).
        // False if the files are not as expected.
        bool make(const Set& set, std::span<const uint8_t> rom, uint32_t fs, Made& m, std::vector<uint8_t> (&files)[2],
            std::vector<Place> (&places)[2][SLOTS]) {
            for (int f = 0; f < 2; f++) {
                guest_files::Car model{ guest_files::form_chunks(decoded(guest_dirs::file_bytes(rom, fs, set.dir, set.files[f]))) };
                const guest_files::Chunk* strings = model.chunk("STRG");
                if (!strings) {
                    return false;
                }
                int slot_of[64];
                std::fill(std::begin(slot_of), std::end(slot_of), -1);
                if (model.chunks.size() > std::size(slot_of)) {
                    return false;
                }
                for (size_t i = 0; i < model.chunks.size(); i++) {
                    guest_files::Chunk& texture = model.chunks[i];
                    if (texture.tag != "BMP1" || texture.data.size() < 17) {
                        continue;
                    }
                    const std::string name = name_of(*strings, rom_u16(texture.data, 0));
                    const auto slot = std::find(std::begin(set.names), std::end(set.names), name);
                    if (slot == std::end(set.names)) {
                        continue;
                    }
                    guest_files::Chunk* palette = model.palette(texture);
                    if (!guest_files::four_bits(&texture) || !palette || palette->data.size() < 4
                        || palette->data.size() < 4 + 4 * (size_t)rom_u16(palette->data, 2)) {
                        return false;
                    }
                    slot_of[i] = (int)(slot - std::begin(set.names));
                    if (slot_of[i] == 0 && m.pixels.empty()) {
                        if (rom_u16(palette->data, 2) != set.colours) {
                            return false;
                        }
                        m.pixels.assign(texture.data.begin() + 17, texture.data.end());
                        for (int g = 0; g < (int)std::size(m.palettes); g++) {
                            std::copy_n(palette->data.begin() + 4, 4 * set.colours, m.palettes[g]);
                            for (const Tint& t : set.tints) {
                                tint(&m.palettes[g][4 * t.entry], g < 2 ? GUESTS[g][t.part]
                                    : extra_pieces::SHADES[g - 2][t.part == MAIN ? extra_pieces::MAIN : extra_pieces::SECOND], t);
                            }
                        }
                    }
                    if (texture.data.size() - 17 != m.pixels.size()) { // Mario's comes first, in the first file
                        return false;
                    }
                    texture.data[4] = WIDE;
                    palette->data.resize(4 + 4 * WIDE);
                    palette->data[2] = 0;
                    palette->data[3] = WIDE;
                }
                files[f] = guest_files::form_file(model.chunks);
                std::vector<uint32_t> starts; // each chunk's data, in the file
                size_t at = 8 + 12;
                for (const guest_files::Chunk& c : model.chunks) {
                    starts.push_back((uint32_t)at + 8);
                    at += 8 + c.data.size() + (c.data.size() & 1);
                }
                for (size_t i = 0; i < model.chunks.size(); i++) {
                    if (slot_of[i] >= 0) {
                        const size_t palette = model.palette(model.chunks[i]) - model.chunks.data();
                        places[f][slot_of[i]].push_back({ starts[i] + 17, starts[palette] + 4 });
                    }
                }
            }
            for (int slot = 0; slot < SLOTS; slot++) {
                if (places[0][slot].empty() && places[1][slot].empty()) {
                    return false;
                }
            }
            return true;
        }

        // A game's ROM as it is loaded: the copies after it.
        void append(std::vector<uint8_t>& rom, Game game, uint32_t fs) {
            for (size_t s = 0; s < std::size(SETS); s++) {
                const Set& set = SETS[s];
                if (set.game != game) {
                    continue;
                }
                Made& m = made[s];
                m = {};
                std::vector<uint8_t> files[2];
                std::vector<Place> places[2][SLOTS];
                const size_t dir = guest_dirs::dir_range(rom, fs, set.dir).first;
                if (dir == 0 || !make(set, rom, fs, m, files, places)) {
                    fprintf(stderr, "[combined] MP%d: %s are not as expected: a stand-in's, or an extra's, are the slot's\n",
                        game == MP1 ? 1 : 2, set.what);
                    m = {};
                    continue;
                }
                for (int f = 0; f < 2; f++) {
                    rom.resize((rom.size() + 15) & ~(size_t)15);
                    const uint32_t at = (uint32_t)rom.size();
                    m.entry[f] = (uint32_t)(at - dir);
                    for (int slot = 0; slot < SLOTS; slot++) {
                        for (const Place& p : places[f][slot]) {
                            m.places[slot].push_back({ at + p.pixels, at + p.palette });
                        }
                    }
                    rom.insert(rom.end(), files[f].begin(), files[f].end());
                }
            }
        }

        // The slot `slot` played by MP3's `character` (6 Waluigi, 7 Daisy) or by an extra of `look` (-1 none): its pictures
        // theirs (by `write`, a byte of the ROM) and the dirs' entries the copies (by `enter`: the dir, the file, the
        // entry).
        template <typename Write, typename Enter>
        void dress(Game game, int slot, int character, int look, Write write, Enter enter) {
            const int g = look >= 0 ? 2 + look : character - 6;
            if (slot < 0 || slot >= SLOTS || g < 0 || g >= 2 + extra_guests::LOOKS || (look < 0 && g > 1)) {
                return;
            }
            for (size_t s = 0; s < std::size(SETS); s++) {
                const Made& m = made[s];
                if (SETS[s].game != game || m.entry[0] == 0) {
                    continue;
                }
                for (const Place& p : m.places[slot]) {
                    for (size_t i = 0; i < m.pixels.size(); i++) {
                        write((uint32_t)(p.pixels + i), m.pixels[i]);
                    }
                    for (uint32_t i = 0; i < 4 * WIDE; i++) {
                        write(p.palette + i, m.palettes[g][i]);
                    }
                }
                for (int f = 0; f < 2; f++) {
                    enter(SETS[s].dir, SETS[s].files[f], m.entry[f]);
                }
            }
        }
    }

    // Party Extras' characters' files in MP2's minigames, for the ones made for one character each that show the character
    // or move their model (guest_files has Waluigi's and Daisy's): all made of their model, their face and MP3's
    // pictures of them (src/extra_guests.h), or of Mario's file, and what the minigames have in a character's colours or
    // shape (cars, balloons, dolls, pins and such) as extra_pieces says. The files go after MP2's ROM, and while one
    // plays, the dirs' entries point at theirs (stand_in_rom).
    namespace extra_files {
        using guest_dirs::be32, guest_files::NAMES;
        enum class How {
            Head,     // their head, 18x18
            TinyHead, // 16x16
            Bubble,   // the 18x18 head in Mario's bubble
            Light,    // their model, as their dir's low one
            HeadOnly, // the high one's head alone
            Eyes, Open, Round, // Look Away's strips: open, half shut and shut, and two mouths
            Motion,   // Mario's movement made over
            Moving,   // a model with a movement of its own in it, Mario's
            Luigis,   // Luigi's as it is
            Piece,    // Luigi's made theirs by the recipe (extra_pieces)
            SlotPiece, // the slot's own, whose names the minigame looks for, by the recipe
            Picture,  // a picture of Luigi's, in the recipe's paints
            Doll,     // their model as Mario's sits
            Pilot,    // their model as Mario's rides
            Driver,   // and as he drives, with the movements he has for it (Speed Hockey, whose files are HOCKEY's)
        };
        struct Set {
            const char* what;
            uint16_t dir;
            uint16_t files[mp2::CHARACTERS];
            How how;
            const extra_pieces::Recipe* recipe = nullptr;
            int part = 0; // Driver: 0 the model, or which movement
            uint32_t entry[extra_guests::LOOKS][mp2::CHARACTERS]{}; // each look's in each slot, from the dir's start; 0 none
        };
        Set sets[] = {
            { "Move to the Music, Toad Bandstand, Handcar Havoc (heads)", 0x2A, { 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10 },
                How::Head },
            { "Filet Relay (heads)", 0x26, { 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C }, How::Head },
            { "Sky Pilots, Bobsled Run (heads)", 0x29, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 }, How::TinyHead },
            { "Day at the Races (bubbles)", 0x1B, { 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10 }, How::Bubble },
            { "Sneak 'n' Snore (players)", 0x42, { 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B }, How::Light },
            { "Look Away (heads)", 0x23, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 }, How::HeadOnly },
            { "Look Away (faces)", 0x23, { 0x13, 0x16, 0x19, 0x1C, 0x1F, 0x22 }, How::Eyes },
            { "Look Away (faces)", 0x23, { 0x14, 0x17, 0x1A, 0x1D, 0x20, 0x23 }, How::Open },
            { "Look Away (faces)", 0x23, { 0x15, 0x18, 0x1B, 0x1E, 0x21, 0x24 }, How::Round },
            { "Rakin' 'em In (motions)", 0x1A, { 0x13, 0x14, 0x15, 0x16, 0x17, 0x18 }, How::Motion },
            { "Rakin' 'em In (motions)", 0x1A, { 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E }, How::Motion },
            { "Bobsled Run (push)", 0x29, { 0x1E, 0x23, 0x28, 0x2D, 0x32, 0x37 }, How::Motion },
            { "Bobsled Run (push)", 0x29, { 0x1F, 0x24, 0x29, 0x2E, 0x33, 0x38 }, How::Motion },
            { "Bobsled Run (jump)", 0x29, { 0x20, 0x25, 0x2A, 0x2F, 0x34, 0x39 }, How::Motion },
            { "Dizzy Dancing (stagger)", 0x46, { 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A }, How::Moving },
            { "Mecha-Marathon (winding up)", 0x35, { 0x22, 0x23, 0x24, 0x25, 0x26, 0x27 }, How::Moving },
            { "Bobsled Run (riders)", 0x29, { 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C }, How::Piece, &extra_pieces::RIDER },
            { "Bobsled Run (riders' seats)", 0x29, { 0x1D, 0x22, 0x27, 0x2C, 0x31, 0x36 }, How::Luigis },
            { "Bobsled Run (riders' rides)", 0x29, { 0x21, 0x26, 0x2B, 0x30, 0x35, 0x3A }, How::Luigis },
            { "Sky Pilots (pilots)", 0x2C, { 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D }, How::Pilot },
            { "Sky Pilots (passengers)", 0x2C, { 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23 },
                How::Piece, &extra_pieces::PASSENGER },
            { "Slot Car Derby (cars)", 0x40, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 }, How::Piece, &extra_pieces::SLOT_CAR },
            { "Speed Hockey (drivers)", 0x2D, { 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20 }, How::Driver, nullptr, 0 },
            { "Speed Hockey (motions)", 0x2D, { 0x09, 0x0C, 0x0F, 0x12, 0x15, 0x18 }, How::Driver, nullptr, 1 },
            { "Speed Hockey (motions)", 0x2D, { 0x0A, 0x0D, 0x10, 0x13, 0x16, 0x19 }, How::Driver, nullptr, 2 },
            { "Speed Hockey (motions)", 0x2D, { 0x0B, 0x0E, 0x11, 0x14, 0x17, 0x1A }, How::Driver, nullptr, 3 },
            { "Bumper Balloon Cars (cars)", 0x19, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 }, How::Piece, &extra_pieces::CAR },
            { "Bumper Balloon Cars (balloons)", 0x19, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 },
                How::Picture, &extra_pieces::BALLOON },
            { "Driver's Ed (cars)", 0x43, { 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C }, How::Piece, &extra_pieces::ED_CAR },
            { "Crane Game (dolls)", 0x20, { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 }, How::Doll },
            { "Bowl Over (players' pins)", 0x1E, { 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10 },
                How::Piece, &extra_pieces::PLAYER_PIN },
            { "Bowl Over (striped pins)", 0x1E, { 0x12, 0x13, 0x14, 0x15, 0x16, 0x17 }, How::Piece, &extra_pieces::PIN },
            { "Shell Shocked (tanks)", 0x32, { 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A }, How::Piece, &extra_pieces::TANK },
            { "Shell Shocked (shells)", 0x32, { 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11 }, How::SlotPiece, &extra_pieces::SHELL },
            { "Deep Sea Salvage (subs)", 0x4C, { 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 }, How::Piece, &extra_pieces::SALVAGE },
            { "Torpedo Targets (heads)", 0x4A, { 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D }, How::Piece, &extra_pieces::SUB },
            { "Torpedo Targets (heads, other side)", 0x4A, { 0x24, 0x25, 0x26, 0x27, 0x28, 0x29 },
                How::Piece, &extra_pieces::OTHER_SUB },
            { "Torpedo Targets (far heads)", 0x4A, { 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23 },
                How::Piece, &extra_pieces::FAR_HEAD },
            { "Torpedo Targets (far heads, other side)", 0x4A, { 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F },
                How::Piece, &extra_pieces::FAR_HEAD },
            { "Filet Relay (penguins)", 0x26, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 }, How::Piece, &extra_pieces::PENGUIN },
            { "Magnet Carta (heads)", 0x30, { 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12 }, How::Piece, &extra_pieces::CARTA },
            { "Archer-ival (archers)", 0x27, { 0x0E, 0x10, 0x12, 0x14, 0x16, 0x18 }, How::Piece, &extra_pieces::HAND },
            { "Archer-ival (archers, quiver)", 0x27, { 0x0F, 0x11, 0x13, 0x15, 0x17, 0x19 },
                How::Piece, &extra_pieces::BACK },
            { "Archer-ival (targets)", 0x27, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 }, How::Piece, &extra_pieces::TARGET },
            { "Sneak 'n' Snore (barrels)", 0x42, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05 }, How::Piece, &extra_pieces::BARREL },
            { "Rakin' 'em In (machines)", 0x1A, { 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B },
                How::Picture, &extra_pieces::BALLOON },
            { "Shy Guy Says (flag hands)", 0x41, { 0x00, 0x04, 0x08, 0x0C, 0x10, 0x14 }, How::Piece,
                &extra_pieces::RIGHT_FLAG },
            { "Shy Guy Says (flag hands)", 0x41, { 0x01, 0x05, 0x09, 0x0D, 0x11, 0x15 }, How::Piece,
                &extra_pieces::RIGHT_FLAG },
            { "Shy Guy Says (flag hands)", 0x41, { 0x02, 0x06, 0x0A, 0x0E, 0x12, 0x16 }, How::Piece,
                &extra_pieces::LEFT_FLAG },
            { "Shy Guy Says (flag hands)", 0x41, { 0x03, 0x07, 0x0B, 0x0F, 0x13, 0x17 }, How::Piece,
                &extra_pieces::LEFT_FLAG },
            { "Shy Guy Says (balloons)", 0x41, { 0x21, 0x22, 0x23, 0x24, 0x25, 0x26 }, How::Piece, &extra_pieces::BALLOON },
            { "Face Lift (gloves)", 0x31, { 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B }, How::Picture, &extra_pieces::HAND },
            { "Mecha-Marathon (Fly Guys)", 0x35, { 0x10, 0x11, 0x12, 0x13, 0x14, 0x15 },
                How::Picture, &extra_pieces::BALLOON },
            { "Mecha-Marathon (Fly Guys)", 0x35, { 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B },
                How::Picture, &extra_pieces::BALLOON },
            { "Mecha-Marathon (Fly Guys)", 0x35, { 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21 },
                How::Picture, &extra_pieces::BALLOON },
        };

        // The file `f` of a look's dir in a slot (guest_dirs::append_extra_dirs), its place in the ROM; 0 none.
        uint32_t own_file(const std::vector<uint8_t>& rom, int look, int slot, uint32_t f) {
            const uint32_t dir = guest_dirs::extra_dirs[look][slot];
            return dir == 0 ? 0 : guest_dirs::MP2_FS + dir + be32(rom, guest_dirs::MP2_FS + dir + 4 + 4 * f);
        }

        // Speed Hockey's Mario, and the three movements he has.
        constexpr uint16_t HOCKEY_DRIVER = 0x1B, HOCKEY_MOTIONS[] = { 0x09, 0x0A, 0x0B };

        // Which look's file, of a set of one for each look (a movement is one for each body).
        std::vector<uint8_t> made(const std::vector<uint8_t>& rom, const Set& s, const std::vector<uint8_t>& mario, int look) {
            using extra_guests::Game;
            constexpr int EYES[3] = { 0, 0, 1 }, OPEN[3] = { 2, 2, 2 }, ROUND[3] = { 0, 0, 0 };
            const std::vector<uint8_t> his = mp2_file(rom, s.dir, s.files[0]);
            switch (s.how) {
                case How::Head: return extra_guests::head(look, false);
                case How::TinyHead: return extra_guests::head(look, true);
                case How::Eyes: return extra_guests::face_strip(look, false, EYES);
                case How::Open: return extra_guests::face_strip(look, true, OPEN);
                case How::Round: return extra_guests::face_strip(look, true, ROUND);
                case How::Motion: return extra_guests::movements(Game::MP2, mario, { his }, extra_guests::body_of(look))[0];
                case How::Moving: return extra_guests::moving_model(Game::MP2, mario, his, look);
                case How::Piece: return extra_pieces::made(mp2_file(rom, s.dir, s.files[1]), *s.recipe, look);
                case How::Picture:
                    return extra_pieces::painted_picture(mp2_file(rom, s.dir, s.files[1]), s.recipe->paints, look);
                case How::Doll: return extra_guests::doll(his, look);
                case How::Pilot: return extra_guests::piece(his, {}, look, true, extra_pieces::PILOT_LIFT[extra_guests::body_of(look)],
                    extra_pieces::PILOT_HEAD[extra_guests::body_of(look)]).model;
                case How::Driver: {
                    std::vector<extra_guests::Bytes> motions;
                    for (const uint16_t f : HOCKEY_MOTIONS) {
                        motions.push_back(mp2_file(rom, s.dir, f));
                    }
                    extra_guests::Piece p = extra_guests::piece(mp2_file(rom, s.dir, HOCKEY_DRIVER), motions, look, false, {});
                    return p.model.empty() ? p.model : s.part == 0 ? p.model : p.motions[s.part - 1];
                }
                default: return {};
            }
        }

        // MP2's ROM as it is loaded, their dirs in it: their files after it.
        void append(std::vector<uint8_t>& rom) {
            for (Set& s : sets) {
                memset(s.entry, 0, sizeof(s.entry));
            }
            if (!extra_guests::taken() || guest_dirs::extra_dirs[0][0] == 0) {
                return;
            }
            const std::vector<uint8_t> mario = ::decoded(guest_dirs::uncompressed( // of a kind mp2_file doesn't read
                guest_dirs::file_bytes(rom, guest_dirs::MP2_FS, guest_dirs::MP2_SLOT_DIRS[0], 0xD3)));
            for (Set& s : sets) {
                const size_t dir = guest_dirs::dir_range(rom, guest_dirs::MP2_FS, s.dir).first;
                const bool ours = dir != 0
                    && std::all_of(std::begin(s.files), std::end(s.files), [&](uint16_t f) { return f < be32(rom, dir); });
                bool all = ours;
                for (int look = 0; ours && look < extra_guests::LOOKS; look++) {
                    std::vector<uint8_t> one; // the look's for every slot, as the file system has it
                    if (s.how == How::Bubble) {
                        one = guest_files::bubble_with(mp2_file(rom, s.dir, s.files[0]), extra_guests::head(look, false),
                            (char)('0' + look));
                    }
                    else if (const std::vector<uint8_t> data = made(rom, s, mario, look); !data.empty()) {
                        one = guest_dirs::plain_file(data);
                    }
                    const uint32_t at = one.empty() ? 0 : guest_dirs::append_file(rom, one);
                    for (int c = 0; c < mp2::CHARACTERS; c++) {
                        uint32_t place = at;
                        if (s.how == How::Light) {
                            place = own_file(rom, look, c, 0xD3);
                        }
                        else if (s.how == How::Luigis) {
                            place = (uint32_t)dir + be32(rom, dir + 4 + 4 * s.files[1]);
                        }
                        else if (s.how == How::SlotPiece) {
                            const std::vector<uint8_t> data = extra_pieces::made(mp2_file(rom, s.dir, s.files[c]), *s.recipe,
                                look);
                            place = data.empty() ? 0 : guest_dirs::append_file(rom, guest_dirs::plain_file(data));
                        }
                        else if (s.how == How::HeadOnly) {
                            const uint32_t from = own_file(rom, look, c, 0xD1);
                            std::vector<uint8_t> head = guest_files::head_alone(
                                { rom.begin() + from, rom.begin() + from + 8 + be32(rom, from) }, guest_dirs::MP2_HEADS[c],
                                0, 0, 0);
                            if (!head.empty() && extra_guests::body_of(look) == 1) {
                                // The root ("": the first there is), as the minigame gives the head itself a size.
                                std::vector<uint8_t> form(head.begin() + 8, head.end());
                                head = extra_pieces::resize_part(form, "", extra_pieces::BABY_BOWSERS_HEAD) ? guest_dirs::plain_file(form) : std::vector<uint8_t>{};
                            }
                            place = head.empty() ? 0 : guest_dirs::append_file(rom, head);
                        }
                        s.entry[look][c] = place == 0 ? 0 : (uint32_t)(place - dir);
                        all = all && place != 0;
                    }
                }
                if (!all) {
                    fprintf(stderr, "[combined] MP2: no file of Party Extras' characters for %s (a ROM not the US one?):"
                        " the one's each plays as is used\n", s.what);
                }
            }
        }

        // The slots they play in (`looks`, -1 none), their entries made their files by `write`.
        template <typename Write> void dress(const int (&looks)[mp2::CHARACTERS], Write write) {
            const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
            for (int c = 0; c < mp2::CHARACTERS; c++) {
                int files = 0;
                for (const Set& s : sets) {
                    if (looks[c] < 0 || s.entry[looks[c]][c] == 0) {
                        continue;
                    }
                    const uint32_t dir = mp2::FS + be32(rom, mp2::FS + 4 + 4 * s.dir);
                    for (int i = 0; i < 4; i++) {
                        write(dir + 4 + 4 * s.files[c] + i, (uint8_t)(s.entry[looks[c]][c] >> (24 - 8 * i)));
                    }
                    files++;
                }
                if (files > 0) {
                    fprintf(stderr, "[combined] %d of MP2's %s's files are %s's\n", files, NAMES[c],
                        extra_guests::name(looks[c]));
                }
            }
        }
    }

    // The left stick of a drummer in MP2's Toad Bandstand (minigame 0x1A, overlay 0x18): on no joint, as in MP1's Mario
    // Bandstand (mp1_guest_dirs::HELD), but each of its three movements in a model of its own, dir 0x28's 8 to 10, which go
    // with the drummer's motions 0xA6 to 0xA8. Two players are drummers and load the same three, so each player's are put
    // in the dir as that player is set up (combined_toad_drummer, mp2-patches/toad_bandstand.c).
    namespace toad_bandstand {
        constexpr int DIR = 0x28;
        constexpr uint32_t STICK = 8, MOTION = 0xA6, STICKS = 3;
        // Their places in the ROM: by Party Extras' body, then guest_dirs::guests', and the game's own; 0 none.
        constexpr size_t GUESTS = extra_guests::BODIES, OWN = GUESTS + std::size(guest_dirs::guests);
        uint32_t sticks[OWN + 1][STICKS]{};

        // MP2's ROM as it is loaded, after everyone's dirs.
        void append(std::vector<uint8_t>& rom) {
            using guest_dirs::be32;
            memset(sticks, 0, sizeof(sticks));
            const size_t dir = guest_dirs::dir_range(rom, mp2::FS, DIR).first;
            if (dir == 0 || be32(rom, dir) < STICK + STICKS) {
                return;
            }
            auto read = [&](int dir_number, uint32_t file) {
                return ::decoded(guest_dirs::uncompressed(guest_dirs::file_bytes(rom, mp2::FS, dir_number, (int)file)));
            };
            auto read_in = [&](uint32_t their_dir, uint32_t file) { // as mp1_guest_dirs::append_extra_files' file_in
                const size_t at = mp2::FS + (size_t)their_dir + be32(rom, mp2::FS + (size_t)their_dir + 4 + 4 * file);
                return at + 8 > rom.size() ? std::vector<uint8_t>{} : ::decoded(guest_dirs::uncompressed({ rom.begin() + at,
                    rom.begin() + std::min(rom.size(), at + 8 + 2 * (size_t)be32(rom, at)) }));
            };
            auto put = [&](const std::vector<uint8_t>& data) {
                return data.empty() ? 0 : guest_dirs::append_file(rom, guest_dirs::plain_file(data));
            };
            const std::vector<uint8_t> mario = read(guest_dirs::MP2_SLOT_DIRS[0], 0xD3);
            int missing = 0;
            for (uint32_t i = 0; i < STICKS; i++) {
                const std::vector<uint8_t> his = read(guest_dirs::MP2_SLOT_DIRS[0], MOTION + i), stick = read(DIR, STICK + i);
                sticks[OWN][i] = (uint32_t)dir + be32(rom, dir + 4 + 4 * (STICK + i));
                for (int body = 0; body < extra_guests::BODIES && guest_dirs::extra_dirs[0][0] != 0; body++) {
                    sticks[body][i] = put(extra_guests::in_left_hand(extra_guests::Game::MP2, mario, his, stick, body,
                        extra_guests::Hold::Drumstick));
                    missing += sticks[body][i] == 0;
                }
                for (const auto& g : guest_dirs::guests) { // the same in every slot
                    uint32_t& at = sticks[GUESTS + (&g - guest_dirs::guests)][i];
                    at = g.dirs[0] == 0 ? 0 : put(extra_guests::in_guests_left_hand(extra_guests::Game::MP2, mario, his, stick,
                        g.mp3_character, read_in(g.dirs[0], 0xD1), read_in(g.dirs[0], MOTION + i),
                        extra_guests::Hold::Drumstick));
                    missing += g.dirs[0] != 0 && at == 0;
                }
            }
            if (missing > 0) {
                fprintf(stderr, "[combined] MP2: %d of the new characters' drumsticks not made (a ROM not the US one?): MP2's"
                    " own are used\n", missing);
            }
        }

        // Whose sticks a player has: MP3's `character` of its own two (-1 none), or Party Extras' `look` (-1 none).
        size_t holder(int character, int look) {
            if (look >= 0 && look < extra_guests::LOOKS) {
                return (size_t)extra_guests::body_of(look);
            }
            for (const auto& g : guest_dirs::guests) {
                if (g.mp3_character == character) {
                    return GUESTS + (&g - guest_dirs::guests);
                }
            }
            return OWN;
        }
    }

#if COMBINED_WITH_MP1
    // MP1's ROM as the runtime has it, as mp2_rom.
    uint8_t* mp1_rom = nullptr;
    size_t mp1_rom_size = 0;
    KeptRom mp1_rom_kept(mp1_rom, mp1_rom_size); // told of each write

    mp3_extra::Plays player_extras(); // below: a test's too (COMBINED_EXTRAS)

    // Daisy and Waluigi in MP1's minigames, as in MP2's (guest_dirs): a dir each, appended to MP1's ROM as it is
    // loaded, a copy of Peach's (dir 6) or Luigi's (dir 2), with its two models MP3's Daisy's or Waluigi's, and the
    // stand-in's DataDirTbl entry and its row's scale theirs while the minigame plays. A character's dir in MP1 is 163
    // files, the same numbers in each: motions 0-0x9D, the high model 0x9E, the low 0x9F, and 0xA0-0xA2 face pictures
    // that only the model maker's face path (0x80008DE0, turned on by 0x8000960C from overlay 0x70, none of the
    // minigames) puts on a model, by a texture's name ("luigi_lod_DEF"): the copy keeps Peach's or Luigi's there, which
    // nothing in a minigame reads. Every motion a minigame asks for of the stand-in is so Peach's or Luigi's own.
    // MP1's DecodeFile knows only two compressions, none (0) and LZSS (1), and does nothing for any other: MP3's models
    // (its slide, 4) are decoded here and stored as none.
    namespace mp1_guest_dirs {
        using guest_dirs::be32;
        using guest_dirs::SLOTS;
        constexpr uint32_t MP1_FS = 0x31C7E0, MP3_FS = guest_dirs::MP3_FS;
        // lib/marioparty's src/engine/data.c: D_800D12F0 the file system's ROM address, D_800D12F8 the dir table
        // (offsets from it), D_800D12FC the kept dir's ROM address, D_800D1300 its file count, D_800D1304 its table.
        constexpr gpr FS_BASE = addr(0x800D12F0), FS_DIRS = addr(0x800D12F8), KEPT_DIR = addr(0x800D12FC);
        constexpr gpr KEPT_COUNT = addr(0x800D1300), KEPT_FILES = addr(0x800D1304);
        constexpr gpr CHARACTER_TABLE = addr(0x800C59A8); // 0x14 a row: character, dir << 16, models, scale (+0x10)
        constexpr int ROW_SIZE = 0x14, DIR = 0x04, SCALE = 0x10;
        constexpr uint32_t DIR_FILES = 163;
        constexpr uint16_t HIGH = 0x9E, LOW = 0x9F;
        constexpr int SLOT_DIRS[SLOTS] = { 1, 2, 6, 3, 4, 5 }; // each slot's character's dir: Mario's to DK's

        // MP1's status box (its scenes' and its board's, func_80053D88) shows the face the table at 0x800C5680 names by
        // the player's character: dir 0x0A's 0x37-0x3C, Mario's to DK's.
        constexpr gpr FACES = addr(0x800C5680);
        constexpr int FACE_DIR = 0x0A, MARIO_FACE = 0x37;
        // FACE_DIR also has two motions of the whole body for each character, six files in SLOT_DIRS' order, which MP1's
        // scenes play beside those of the characters' own dirs (append_shared_motions).
        constexpr int SHARED_MOTIONS[] = { 0x8B, 0x91 };
        constexpr uint16_t MP3_BOXES = 0x13; // MP3's status boxes, 0x107-0x10E by MP3's character
        // MP1's board models' table (MBModelCreate's: {data number, its shadow's, scale, shadow's} a row; boards.cpp's
        // `models` in the ROM). Peach's Birthday Cake's robbing (overlay 0x4C) puts the pot owner's sign on the pot by
        // it, model 0x1D + their character: FACE_DIR's 0x9F-0xA4, Mario's to DK's, a model of one 32x64 texture of 16
        // bits a pixel (RGBA5551), the character's status box face at (1, 1) on a black square.
        constexpr gpr MODELS = addr(0x800C4350);
        constexpr int MODEL_ROW = 0x10, SIGN_MODEL = 0x1D, MARIO_SIGN = 0x9F;

        // The costumes' models (party_costumes), a low and a high one each, in their order there.
        constexpr int COSTUME_FILES = 2 * party_costumes::COSTUMES;

        struct Guest {
            const char* name;
            int mp3_character;   // Waluigi 6, Daisy 7
            int source_dir;      // MP1's dir of the motions: Peach's 6, Luigi's 2
            int mp3_dir;
            uint16_t high, low;  // MP3's files for MP1's 0x9E and 0x9F
            const char* head;    // their models' head's name (guest_dirs::slot_dirs)
            uint16_t box;        // MP3's status box of theirs, in MP3_BOXES
            std::vector<uint8_t> joints; // MP3's joint of each joint MP1's motions name (remap_motions)
            std::vector<uint8_t> rider;  // MP1's joint of each joint of the source's Bobsled Run rider (bobsled)
            guest_dirs::Figure figure;   // what the source's motions need on their model (guest_dirs::fit_figure)
            std::vector<uint8_t> high_bytes, low_bytes, box_bytes, head_bytes, staff_bytes;
            std::vector<std::vector<uint8_t>> poses; // MP3's win and lose poses of theirs (guest_dirs::take_poses)
            uint32_t dirs[SLOTS]{}; // the made-up dir of each slot, from MP1's file system's start; 0 none
            uint32_t face = 0;   // their face's file (FACE_DIR << 16 | file); 0 none
            uint32_t sign = 0;   // their pot sign's model (FACE_DIR << 16 | file); 0 none
            uint32_t bobsled[SLOTS][6]{}; // their Bobsled Run files by slot (bobsled_file), in the ROM; 0 none
            uint32_t bobsled_head = 0; // their head on Bobsled Run's progress bar (append_bobsled_head), in the ROM; 0 none
            uint32_t doll = 0;   // their Crane Game doll (append_dolls), in the ROM; 0 none
            uint32_t staff = 0;  // their Mario Bandstand face (append_staff_faces), in the ROM; 0 none
            uint32_t flags[2]{}; // their Shy Guy Says red and white flag hands (append_flags), in the ROM; 0 none
            uint32_t slot_car = 0; // their Slot Car Derby car (append_slot_car), in the ROM; 0 none
            float root = 1;      // their model's root scale (guest_dirs::root_scale)
            uint32_t shared[std::size(SHARED_MOTIONS)]{}; // theirs of SHARED_MOTIONS, in the ROM; 0 none
            uint32_t pins[SLOTS]{}; // their Bowl Over pin by slot (append_pins), in the ROM; 0 none
            std::vector<uint8_t> costume_bytes[COSTUME_FILES]; // their models in the costumes (append_costumes)
            uint32_t costumes[SLOTS][COSTUME_FILES]{}; // those by slot, in the ROM; 0 none
        };
        // MP3's models: Waluigi's 0xA0 high, 0xA2 low; Daisy's 0 high, 3 low (her 1 and 2 are medium ones).
        Guest guests[] = {
            { "Waluigi", 6, 2, 8, 0xA0, 0xA2, "c001_000-atama_2", 0x10D, { 0, 12, 9, 10, 11, 6, 7, 8, 3, 4, 5, 1, 2 },
                { 0, 1, 11, 12 } },
            { "Daisy", 7, 6, 9, 0x00, 0x03, "C002_000b-bmerge10_1", 0x10E,
                { 0, 13, 14, 15, 10, 11, 12, 8, 9, 5, 6, 7, 2, 3, 4, 1 }, { 0, 1, 2, 7, 8 }, { 0.92f, 0.86f, 6 } },
        };

        // A motion (MTNX) names each track's joint by number: the joint is the model's Nth group object, in its OBJ1's
        // order. MP1's models list the skeleton depth first, children in order; MP3's list it depth first, children
        // reversed (high and low models alike, the same names). So Luigi's motions on MP3's Waluigi, and Peach's on
        // MP3's Daisy, would drive the wrong joints: in MP1's Chance Time Waluigi's head would take his hand's pitch
        // and he folds into a ball. Waluigi's joints (MP1 order: root, head, left leg, shin, foot, right leg, shin,
        // foot, left arm, hand, item hook, right arm, hand), Daisy's (cone7_1, bmerge10, cone7_2, cone7_3, bmerge13,
        // bmerge14, item_hook, bmerge15, bmerge16, cyl1_1, cyl1_5, octa2_1, cyl1_2_1, cyl2, octa3_1, skirt) as MP3's
        // models number them. Every motion of the dir copied at `at` (MP1's are stored uncompressed: a file's size,
        // compression 0, its data) gets its tracks' joints so; a track is 16 bytes, its joint the byte at +9 after
        // 0x80. A motion not so is left. The count rewritten.
        // One motion, at `file`; false (and left) if it is not one so.
        bool remap_motion(std::vector<uint8_t>& rom, size_t file, const std::vector<uint8_t>& joints) {
            const size_t data = file + 8;
            if (data + 0x18 > rom.size() || be32(rom, file + 4) != 0 || be32(rom, data) != 0x4D544E58) { // "MTNX"
                return false;
            }
            const uint32_t size = be32(rom, file), tracks = rom_u16(rom, data + 8);
            bool ok = data + size <= rom.size() && 0x18 + 4 * (size_t)tracks <= size;
            for (uint32_t t = 0; ok && t < tracks; t++) {
                const uint32_t track = be32(rom, data + 0x18 + 4 * t);
                ok = track + 16 <= size && rom[data + track + 8] == 0x80 && rom[data + track + 9] < joints.size();
            }
            if (!ok) {
                return false;
            }
            for (uint32_t t = 0; t < tracks; t++) {
                uint8_t& joint = rom[data + be32(rom, data + 0x18 + 4 * t) + 9];
                joint = joints[joint];
            }
            return true;
        }
        int remap_motions(std::vector<uint8_t>& rom, size_t at, const std::vector<uint8_t>& joints) {
            int done = 0;
            for (uint32_t f = 0; f < DIR_FILES; f++) {
                if (f != HIGH && f != LOW && remap_motion(rom, at + be32(rom, at + 4 + 4 * f), joints)) {
                    done++;
                }
            }
            return done;
        }

        // MP1's scenes give some motions a length by the character's dir (the character table's, the stand-in's for a
        // guest), each the dir's own motion's: Chance Time (overlay 0x01, func_800F78C4) plays the winner's cheer, 0x39,
        // 70 frames for Mario and Peach and 60 for the rest. The player stops the motion there (func_80017DB0 gives it
        // to func_80025FF0: the model's end frame) and the scene waits for its frame to reach the motion's own length
        // (func_800FB00C, by func_80025D40). Peach's cheer on Daisy in Yoshi's slot stopped at 60 of its 70 frames, her
        // arms in her body, and the wait never ended: the game hung. So each slot's table (guest_dirs::slot_dirs) gets,
        // for each of those motions of the guest's longer than the slot's character's own, a copy retimed to that
        // length; one whose keys don't fit in it cut to it, stopping short but ending. Only those: a motion retimed
        // plays faster, and every other motion of the guest's plays at its own pace, looped or ended by the scene
        // (Luigi's 79-frame idle, 0, cut to Yoshi's 40 looped Waluigi's breath half way through). The copies, how many
        // retimed and how many cut.
        constexpr uint32_t TIMED_MOTIONS[] = { 0x39, 0x3D, 0x3F }; // Chance Time's (func_800F78C4, func_800F7E08)
        std::pair<int, int> fit_motions(std::vector<uint8_t>& rom, size_t at, int source_dir, const uint32_t (&dirs)[SLOTS]) {
            int fitted = 0, cut = 0;
            for (const uint32_t f : TIMED_MOTIONS) {
                const size_t file = at + be32(rom, at + 4 + 4 * f);
                if (file + 8 + 0x18 > rom.size() || be32(rom, file + 4) != 0
                    || be32(rom, file + 8) != 0x4D544E58 || file + 8 + be32(rom, file) > rom.size()) {
                    continue;
                }
                const std::vector<uint8_t> mine(rom.begin() + file, rom.begin() + file + 8 + be32(rom, file));
                const uint16_t from = rom_u16(mine, 8 + 0xA);
                std::map<uint16_t, uint32_t> copies; // by length: its place in the ROM
                for (int s = 0; s < SLOTS; s++) {
                    if (SLOT_DIRS[s] == source_dir || dirs[s] == 0) {
                        continue;
                    }
                    const std::vector<uint8_t> theirs = guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[s], (int)f);
                    if (theirs.size() < 8 + 0x18 || rom_u32(theirs, 4) != 0 || rom_u32(theirs, 8) != 0x4D544E58) {
                        continue;
                    }
                    const uint16_t to = rom_u16(theirs, 8 + 0xA);
                    if (to == 0 || to >= from) {
                        continue;
                    }
                    auto copy = copies.find(to);
                    if (copy == copies.end()) {
                        std::vector<uint8_t> made = guest_dirs::retimed(mine, to);
                        if (made.empty()) {
                            made = mine;
                            put_u16(&made[8 + 0xA], to);
                            cut++;
                        } else {
                            fitted++;
                        }
                        rom.resize((rom.size() + 15) & ~(size_t)15);
                        copy = copies.emplace(to, (uint32_t)rom.size()).first;
                        rom.insert(rom.end(), made.begin(), made.end());
                    }
                    const size_t table = MP1_FS + dirs[s];
                    guest_dirs::put_be32(rom, table + 4 + 4 * f, (uint32_t)(copy->second - table));
                }
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            return { fitted, cut };
        }

        // How many frames a motion has (its data, decoded), 0 if it is not one.
        uint16_t motion_frames(const std::vector<uint8_t>& motion) {
            return motion.size() < 0x18 || rom_u32(motion, 0) != 0x4D544E58 ? 0 : rom_u16(motion, 0xA);
        }

        // A motion (its data, decoded) in no more than `frames`, retimed or else cut.
        std::vector<uint8_t> in_frames(std::vector<uint8_t> his, uint16_t frames) {
            if (frames < motion_frames(his)) {
                const std::vector<uint8_t> file = guest_dirs::retimed(guest_dirs::plain_file(his), frames);
                if (file.empty()) {
                    put_u16(&his[0xA], frames);
                } else {
                    his.assign(file.begin() + 8, file.end());
                }
            }
            return his;
        }

        // A motion of Mario's (`his`, decoded; `mario` his low model) in no more than `frames` (in_frames), made over for a
        // body of Party Extras' characters. Empty if it is not one.
        std::vector<uint8_t> made_over(const std::vector<uint8_t>& mario, const std::vector<uint8_t>& his, uint16_t frames,
            int body) {
            return motion_frames(his) == 0 ? std::vector<uint8_t>{}
                : extra_guests::movements(extra_guests::Game::MP1, mario, { in_frames(his, frames) }, body)[0];
        }

        // MP1's Bobsled Run (minigame 0x1D) reads its riders from its own dir, 0x30, by the player's character, which
        // a guest's stand-in keeps: 0xC + the slot the rider in the sled (a model of the head, the body and the right
        // arm, as many joints as its motions name: Luigi's root, head, right arm and hand, MP1's joints 0, 1, 11 and 12;
        // Peach's root, head, hair, right arm and hand, 0, 1, 2, 7 and 8), and 0x12 + 5 the slot + 0-4 its motions:
        // 0 and 4 the rider's, 1-3 the push and the jump on the player's own model, on MP1's joints. So Waluigi rode as
        // Luigi and Daisy as Yoshi, and pushed folded by motions of another skeleton. Theirs, made as the ROM is loaded:
        // the rider their low model with every group under its root that is no rider's joint (the legs, the left arm,
        // Daisy's skirt) scaled to nothing; the source's (Luigi's or Peach's) motions on MP3's joints, the rider's by
        // its joints; and each made, as fit_motions, as long as the slot's own where that is shorter. While the minigame
        // plays, dir 0x30's table names theirs for the stand-in's slot (dress_bobsled); undress puts it back.
        constexpr int BOBSLED = 0x1D, BOBSLED_DIR = 0x30, RIDER = 0xC, BOBSLED_MOTIONS = 0x12, BOBSLED_FILES = 6;
        uint32_t bobsled_file(int slot, int i) { return i == 0 ? RIDER + slot : BOBSLED_MOTIONS + 5 * slot + i - 1; }

        // A model (a file of no compression) with the base scale of each group its root group (the first, joint 0)
        // holds that is none of `keep` (joints: groups by their order) 0, and so all under it. Empty if it is not one.
        std::vector<uint8_t> rider_model(std::vector<uint8_t> file, const std::vector<uint8_t>& keep) {
            if (file.size() < 20 || be32(file, 4) != 0 || memcmp(&file[8], "FORM", 4) != 0) {
                return {};
            }
            for (size_t at = 20; at + 8 <= file.size();) {
                const uint32_t size = be32(file, at + 4);
                if (at + 8 + size > file.size()) {
                    return {};
                }
                if (memcmp(&file[at], "OBJ1", 4) != 0) {
                    at += 8 + size + (size & 1);
                    continue;
                }
                // OBJ1: a u16 count, 3 bytes, then each object: its size, its kind (0x3D a group), its body: a u16
                // name (of STRG's), a group's u16 count of children and their names, then position, rotation, scale.
                const size_t data = at + 8, end = data + size;
                if (size < 5) {
                    return {};
                }
                const uint32_t count = rom_u16(file, data);
                std::map<uint16_t, size_t> groups; // name: its body
                std::vector<size_t> order;
                size_t p = data + 5;
                // Only what is read is checked: the last object (a camera, in MP3's low models) ends a byte past it.
                for (uint32_t i = 0; i < count; i++) {
                    if (p + 2 > end) {
                        return {};
                    }
                    if (file[p + 1] == 0x3D) {
                        const size_t body = p + 2;
                        if (body + 4 > end) {
                            return {};
                        }
                        const size_t kids = rom_u16(file, body + 2);
                        if (4 + 2 * kids + 36 > file[p] || body + 4 + 2 * kids + 36 > end) {
                            return {};
                        }
                        groups[rom_u16(file, body)] = body;
                        order.push_back(body);
                    }
                    p += 2 + file[p];
                }
                if (order.empty()) {
                    return {};
                }
                const size_t root = order[0];
                int hidden = 0;
                for (size_t k = 0; k < rom_u16(file, root + 2); k++) {
                    const auto kid = groups.find(rom_u16(file, root + 4 + 2 * k));
                    if (kid == groups.end()) {
                        continue;
                    }
                    const size_t joint = std::find(order.begin(), order.end(), kid->second) - order.begin();
                    if (std::find(keep.begin(), keep.end(), (uint8_t)joint) != keep.end()) {
                        continue;
                    }
                    const size_t scale = kid->second + 4 + 2 * (size_t)rom_u16(file, kid->second + 2) + 24;
                    std::fill(file.begin() + scale, file.begin() + scale + 12, 0);
                    hidden++;
                }
                return hidden > 0 ? file : std::vector<uint8_t>();
            }
            return {};
        }

        // Before append_dirs clears their low model, `g`'s dirs made (g.dirs).
        void append_bobsled(std::vector<uint8_t>& rom, Guest& g) {
            for (auto& slot : g.bobsled) {
                std::fill(std::begin(slot), std::end(slot), 0);
            }
            const auto [dir, dir_end] = guest_dirs::dir_range(rom, MP1_FS, BOBSLED_DIR);
            const int source = (int)(std::find(std::begin(SLOT_DIRS), std::end(SLOT_DIRS), g.source_dir) - SLOT_DIRS);
            std::vector<uint8_t> rider; // MP3's joint of each of the rider's
            for (uint8_t j : g.rider) {
                rider.push_back(j < g.joints.size() ? g.joints[j] : 0);
            }
            const std::vector<uint8_t> model = rider_model(g.low_bytes, rider);
            if (dir_end == 0 || be32(rom, dir) <= bobsled_file(SLOTS - 1, BOBSLED_FILES - 1) || model.empty()) {
                fprintf(stderr, "[combined] MP1: no Bobsled Run rider for %s: the stand-in's rides\n", g.name);
                return;
            }
            auto append = [&](const std::vector<uint8_t>& file) {
                rom.resize((rom.size() + 15) & ~(size_t)15);
                const uint32_t at = (uint32_t)rom.size();
                rom.insert(rom.end(), file.begin(), file.end());
                return at;
            };
            uint32_t made[BOBSLED_FILES][SLOTS]{};
            int fitted = 0, cut = 0;
            for (int i = 1; i < BOBSLED_FILES; i++) {
                std::vector<uint8_t> mine = guest_dirs::uncompressed(
                    guest_dirs::file_bytes(rom, MP1_FS, BOBSLED_DIR, (int)bobsled_file(source, i)));
                if (!remap_motion(mine, 0, i == 1 || i == 5 ? rider : g.joints)) {
                    fprintf(stderr, "[combined] MP1: Bobsled Run's motion 0x%X is not as expected: %s's stand-in's"
                        " rides\n", bobsled_file(source, i), g.name);
                    return;
                }
                const uint16_t from = rom_u16(mine, 8 + 0xA);
                std::map<uint16_t, uint32_t> copies; // by length: its place in the ROM
                for (int s = 0; s < SLOTS; s++) {
                    const std::vector<uint8_t> theirs = guest_dirs::uncompressed(
                        guest_dirs::file_bytes(rom, MP1_FS, BOBSLED_DIR, (int)bobsled_file(s, i)));
                    const uint16_t own = theirs.size() >= 8 + 0x18 ? rom_u16(theirs, 8 + 0xA) : 0;
                    const uint16_t to = own > 0 && own < from ? own : from;
                    auto copy = copies.find(to);
                    if (copy == copies.end()) {
                        std::vector<uint8_t> file = to == from ? mine : guest_dirs::retimed(mine, to);
                        if (file.empty()) {
                            file = mine;
                            put_u16(&file[8 + 0xA], to);
                            cut++;
                        } else if (to != from) {
                            fitted++;
                        }
                        copy = copies.emplace(to, append(file)).first;
                    }
                    made[i][s] = copy->second;
                }
            }
            const uint32_t at = append(model);
            for (int s = 0; s < SLOTS; s++) {
                if (g.dirs[s] == 0) {
                    continue;
                }
                g.bobsled[s][0] = at;
                for (int i = 1; i < BOBSLED_FILES; i++) {
                    g.bobsled[s][i] = made[i][s];
                }
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            fprintf(stderr, "[combined] MP1: %s's Bobsled Run rider at ROM 0x%X, its motions on MP3's joints, %d"
                " retimed to a slot's length and %d cut to it\n", g.name, at, fitted, cut);
        }

        // The heads on Bobsled Run's progress bar: dir 0x30's 0x30 + the character, 16x16 of 4 bits a pixel facing right,
        // so the bar showed the stand-ins' (#332). Theirs are MP3's of the same size (its dir 0x21, by MP3's character,
        // which MP2's bar has too: guest_files), in the header of MP1's Peach's: an MP1 picture has a list of frames
        // before its pixels, which MP3's have not.
        constexpr int BOBSLED_HEADS = 0x30, HEAD_SIZE = 16, HEAD_COLOURS = 16, MP3_HEADS = 0x21;

        void append_bobsled_head(std::vector<uint8_t>& rom, Guest& g) {
            constexpr int PEACH = 2;
            constexpr size_t PIXELS = HEAD_SIZE * HEAD_SIZE / 2, PALETTE = 2 * HEAD_COLOURS;
            g.bobsled_head = 0;
            // Both files' bytes from their pictures' start, after the 8 of size and kind.
            auto is_head = [&](const std::vector<uint8_t>& f) {
                return f.size() >= 8 + 0x1C && be32(f, 4) == 0 && rom_u16(f, 8 + 0x14) == HEAD_SIZE
                    && rom_u16(f, 8 + 0x16) == HEAD_SIZE && rom_u16(f, 8 + 0x18) == 4 && f[8 + 0x1A] == HEAD_COLOURS
                    && 8 + be32(f, 8 + 0x8) + PIXELS <= f.size() && 8 + be32(f, 8 + 0xC) + PALETTE <= f.size();
            };
            std::vector<uint8_t> head = guest_dirs::uncompressed(
                guest_dirs::file_bytes(rom, MP1_FS, BOBSLED_DIR, BOBSLED_HEADS + PEACH));
            const std::vector<uint8_t>& mp3 = g.head_bytes;
            if (!is_head(head) || !is_head(mp3)) {
                fprintf(stderr, "[combined] MP1: no head for %s on Bobsled Run's bar: the stand-in's is on it\n", g.name);
                return;
            }
            const auto copy = [&](uint32_t field, size_t size) {
                const auto from = mp3.begin() + 8 + be32(mp3, 8 + field);
                std::copy(from, from + size, head.begin() + 8 + be32(head, 8 + field));
            };
            copy(0x8, PIXELS);
            copy(0xC, PALETTE);
            rom.resize((rom.size() + 15) & ~(size_t)15);
            g.bobsled_head = (uint32_t)rom.size();
            rom.insert(rom.end(), head.begin(), head.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
        }

        // A head of 16x16 at 4 bits a pixel in the file of another of that size, `file` (both decoded), whose palette has
        // all 16 colours; empty if either is not so.
        std::vector<uint8_t> in_frame_of(std::vector<uint8_t> file, const std::vector<uint8_t>& head) {
            constexpr size_t PIXELS = HEAD_SIZE * HEAD_SIZE / 2;
            for (const std::vector<uint8_t>* f : { &std::as_const(file), &head }) {
                if (f->size() < 0x1C || rom_u16(*f, 0x14) != HEAD_SIZE || rom_u16(*f, 0x16) != HEAD_SIZE
                    || rom_u16(*f, 0x18) != 4 || rom_u32(*f, 0x8) + PIXELS > f->size()
                    || rom_u32(*f, 0xC) + 2 * (size_t)(*f)[0x1A] > f->size()) {
                    return {};
                }
            }
            if (file[0x1A] != HEAD_COLOURS || head[0x1A] > HEAD_COLOURS) {
                return {};
            }
            std::copy_n(head.begin() + rom_u32(head, 0x8), PIXELS, file.begin() + rom_u32(file, 0x8));
            std::copy_n(head.begin() + rom_u32(head, 0xC), 2 * (size_t)head[0x1A], file.begin() + rom_u32(file, 0xC));
            return file;
        }

        // Crane Game (minigame 0x23) puts a doll of each other player's character in the machine: dir 0x36's file
        // 2 + the character (its table at 0x800FFC00, by the character, func_800FA154), a plush of MP1's own textures
        // (Luigi's: lu_DEF his overalls and shirt, the low model's, and ng01_DEF his face and cap, its L at 10, 7 in a
        // white disc; Peach's: ng03_DEF her face and hair, peach_2_DEF her dress, peach_3_DEF her crown, earring and
        // dress), none of MP3's layouts. So a guest's doll was the stand-in's (Luigi's or Yoshi's, #221). Theirs, made
        // as the ROM is loaded: Waluigi's Luigi's with a violet shirt and cap, near black overalls and the L a Γ (his,
        // upside down); Daisy's Peach's with auburn hair, an orange dress, and turquoise gems and earring. MP1 keeps
        // textures by name, as MP2 does, and the low models' share them (lu_DEF), so theirs are named their own. While
        // the minigame plays, dir 0x36's table names theirs for the stand-in (dress_doll); undress puts it back.
        constexpr int CRANE_GAME = 0x23, DOLL_DIR = 0x36, DOLL = 2;
        using guest_files::WALUIGI_DOLL_HUES, guest_files::WALUIGI_DOLL_FLIPS, guest_files::DAISY_DOLL_HUES;

        void append_dolls(std::vector<uint8_t>& rom, Guest& g) {
            using guest_files::From;
            g.doll = 0;
            const auto [dir, dir_end] = guest_dirs::dir_range(rom, MP1_FS, DOLL_DIR);
            const int source = (int)(std::find(std::begin(SLOT_DIRS), std::end(SLOT_DIRS), g.source_dir) - SLOT_DIRS);
            if (dir_end == 0 || source >= SLOTS || be32(rom, dir) < (uint32_t)(DOLL + SLOTS)) {
                fprintf(stderr, "[combined] MP1: no Crane Game doll for %s: the stand-in's is in the machine\n", g.name);
                return;
            }
            const bool waluigi = g.mp3_character == 6;
            const guest_files::Source from{ From::Made, source, 0, 0, {},
                waluigi ? std::span<const guest_files::Hue>(WALUIGI_DOLL_HUES) : std::span<const guest_files::Hue>(DAISY_DOLL_HUES),
                waluigi ? 'W' : 'D',
                waluigi ? std::span<const guest_files::Flip>(WALUIGI_DOLL_FLIPS) : std::span<const guest_files::Flip>() };
            const std::vector<uint8_t> file = guest_dirs::uncompressed(
                guest_dirs::file_bytes(rom, MP1_FS, DOLL_DIR, DOLL + source));
            const std::vector<uint8_t> doll = file.size() > 8 && be32(file, 4) == 0
                ? guest_files::made(std::vector<uint8_t>(file.begin() + 8, file.end()), from, {})
                : std::vector<uint8_t>();
            if (doll.empty()) {
                fprintf(stderr, "[combined] MP1: Crane Game's doll 0x%X is not as expected: %s's stand-in's is in the"
                    " machine\n", DOLL + source, g.name);
                return;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            g.doll = (uint32_t)rom.size();
            rom.insert(rom.end(), doll.begin(), doll.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
            fprintf(stderr, "[combined] MP1: %s's Crane Game doll at ROM 0x%X\n", g.name, g.doll);
        }

        // Mario Bandstand (minigame 0x26, its overlay at ROM 0x1CCCF0, 0x800F65E0) puts each player's face by their row of
        // the staff, and the conductor's in the box of notes, from a table of files by character (0x800FD128: dir 0x3A's
        // 0x1B-0x20, Mario's to DK's, 16x16 pictures). So a guest's was the stand-in's (#372). Theirs are MP3's small
        // heads as they are, which MP2's Toad Bandstand gives them too (guest_files): 18x18, of the same layout.
        // Handcar Havoc's heads (minigame 0x2F, dir 0x43's 0x0F-0x14), of the same layout, are the same two.
        constexpr int BANDSTAND = 0x26, STAFF_DIR = 0x3A, STAFF_FACE = 0x1B;
        constexpr int HANDCAR_HAVOC = 0x2F, HANDCAR_DIR = 0x43, HANDCAR_HEAD = 0x0F;

        void append_staff_faces(std::vector<uint8_t>& rom, Guest& g) {
            g.staff = 0;
            const auto [dir, dir_end] = guest_dirs::dir_range(rom, MP1_FS, STAFF_DIR);
            if (dir_end == 0 || be32(rom, dir) < (uint32_t)(STAFF_FACE + SLOTS) || g.staff_bytes.size() <= 8) {
                fprintf(stderr, "[combined] MP1: no Mario Bandstand face for %s: the stand-in's shows\n", g.name);
                return;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            g.staff = (uint32_t)rom.size();
            rom.insert(rom.end(), g.staff_bytes.begin(), g.staff_bytes.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
            g.staff_bytes.clear();
            fprintf(stderr, "[combined] MP1: %s's Mario Bandstand face at ROM 0x%X\n", g.name, g.staff);
        }

        // Its drummer, the player of group 1 (func_800F97D0), has the right stick on the model's hook, but the left one on
        // nothing: it moves by a motion of its own, made for where Mario's hand is, 0x3A's 0x09 while the drummer waits
        // (character motion 0x8C) or beats with one hand (0x8B), and 0x08 with the other (0x91). So is the violin of the
        // player of group 2, 0x04, a model with its motion in it. Party Extras' characters, Daisy and Waluigi have that
        // hand elsewhere, so the stick hung in the air, behind the drum or went through the arm, and the violin was over
        // the face, in the head or in Daisy's dress. They have one of each for their own (append_extra_files). Its rules
        // show the same players with the same files, and the Toads that play along have others.
        using Hold = extra_guests::Hold;
        constexpr struct Held { int group; uint32_t file, motion; Hold hold; } HELD[] = {
            { 1, 0x08, 0x91, Hold::Drumstick }, { 1, 0x09, 0x8C, Hold::Drumstick }, { 2, 0x04, 0x89, Hold::Violin } };
        // Their places in the ROM: by Party Extras' body, and then `guests`'.
        uint32_t held_files[extra_guests::BODIES + std::size(guests)][std::size(HELD)]{};

        // Slot Car Derby's cars (minigame 0x25, dir 0x39's 0 + the character): the body one texture, Luigi's green and
        // Peach's pink, each with its decals' blue; the head on it is the player's own, found by its name. Theirs are
        // Luigi's violet and Peach's orange-yellow, their textures named their own.
        constexpr int SLOT_CAR_DERBY = 0x25, SLOT_CAR_DIR = 0x39, SLOT_CAR = 0;
        constexpr guest_files::Hue WALUIGI_SLOT_CAR[] = { { 0, 90, 170, 262, 1.0f, 1.1f } };
        constexpr guest_files::Hue DAISY_SLOT_CAR[] = { { 0, 285, 340, 40, 1.6f, 1.05f } };
        // Bowl Over's pins (minigame 0x11, dir 0x23's 9 + the character): six alike but for the name of the dummy their
        // player's head goes on, which the overlay looks up by the slot, and their UVs, each on its own character's stripe
        // of the one texture they share. So a guest's is the slot's own, all the texture's colours turned to theirs
        // (Yoshi's and Wario's dark stripes lighter first), named their own.
        constexpr int BOWL_OVER = 0x11, PIN_DIR = 0x23, PIN = 9;
        constexpr int GLOVE_DIR = 0x20, GLOVE = 5; // Face Lift's (mp1_names::face_lift)
        constexpr guest_files::Hue WALUIGI_PIN[] = { { 0, 90, 150, 272, 1.0f, 1.3f }, { 0, 300, 330, 272, 1.1f, 1.25f },
            { 0, -1, 361, 272, 1.0f, 1.15f } };
        constexpr guest_files::Hue DAISY_PIN[] = { { 0, 90, 150, 42, 1.0f, 1.3f }, { 0, 300, 330, 42, 1.1f, 1.25f },
            { 0, -1, 361, 42, 1.35f, 1.35f } };

        // The file `file` of MP1's dir `dir_number`, its colours turned by `hues` for `g`, after the ROM: where; 0 if it is
        // not as expected.
        uint32_t append_turned(std::vector<uint8_t>& rom, const Guest& g, int dir_number, int file,
            std::span<const guest_files::Hue> hues) {
            const auto [dir, dir_end] = guest_dirs::dir_range(rom, MP1_FS, dir_number);
            if (dir_end == 0 || be32(rom, dir) <= (uint32_t)file) {
                return 0;
            }
            const std::vector<uint8_t> bytes = guest_dirs::uncompressed(
                guest_dirs::file_bytes(rom, MP1_FS, dir_number, file));
            const guest_files::Source from{ guest_files::From::Made, 0, 0, 0, {}, hues, g.mp3_character == 6 ? 'W' : 'D' };
            const std::vector<uint8_t> made = bytes.size() > 8 && be32(bytes, 4) == 0
                ? guest_files::made(std::vector<uint8_t>(bytes.begin() + 8, bytes.end()), from, {})
                : std::vector<uint8_t>();
            if (made.empty()) {
                return 0;
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            const uint32_t at = (uint32_t)rom.size();
            rom.insert(rom.end(), made.begin(), made.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
            return at;
        }

        void append_slot_car(std::vector<uint8_t>& rom, Guest& g) {
            const int source = (int)(std::find(std::begin(SLOT_DIRS), std::end(SLOT_DIRS), g.source_dir) - SLOT_DIRS);
            const bool waluigi = g.mp3_character == 6;
            g.slot_car = source >= SLOTS ? 0 : append_turned(rom, g, SLOT_CAR_DIR, SLOT_CAR + source,
                waluigi ? std::span<const guest_files::Hue>(WALUIGI_SLOT_CAR)
                        : std::span<const guest_files::Hue>(DAISY_SLOT_CAR));
            if (g.slot_car == 0) {
                fprintf(stderr, "[combined] MP1: no Slot Car Derby car for %s: the stand-in's is raced\n", g.name);
            }
        }

        void append_pins(std::vector<uint8_t>& rom, Guest& g) {
            const bool waluigi = g.mp3_character == 6;
            for (int s = 0; s < SLOTS; s++) {
                g.pins[s] = append_turned(rom, g, PIN_DIR, PIN + s,
                    waluigi ? std::span<const guest_files::Hue>(WALUIGI_PIN)
                            : std::span<const guest_files::Hue>(DAISY_PIN));
                if (g.pins[s] == 0) {
                    fprintf(stderr, "[combined] MP1: no Bowl Over pin 0x%X for %s: the stand-in's stands\n", PIN + s,
                        g.name);
                }
            }
        }

        // Shy Guy Says' flag hands (dir 0x3C's 0x0B + character red, 0x11 + character white; dress_flags). Daisy
        // holds Peach's, whose white gloves are hers too. Luigi's cuffs are his green shirt (lu_DEF, the files' one
        // texture), so Waluigi's are Luigi's made as his doll is: lu_DEF's greens his violet, its blues near black,
        // and the texture named his own (MP1 keeps textures by name, and a Luigi may play beside him).
        constexpr int SHY_GUY_SAYS = 0x28, FLAGS_DIR = 0x3C, RED_FLAGS = 0x0B, WHITE_FLAGS = 0x11;

        void append_flags(std::vector<uint8_t>& rom, Guest& g) {
            using guest_files::From;
            g.flags[0] = g.flags[1] = 0;
            const auto [dir, dir_end] = guest_dirs::dir_range(rom, MP1_FS, FLAGS_DIR);
            const int source = (int)(std::find(std::begin(SLOT_DIRS), std::end(SLOT_DIRS), g.source_dir) - SLOT_DIRS);
            if (g.mp3_character != 6) {
                return;
            }
            if (dir_end == 0 || source >= SLOTS || be32(rom, dir) < (uint32_t)(WHITE_FLAGS + SLOTS)) {
                fprintf(stderr, "[combined] MP1: no Shy Guy Says flag hands for %s: Luigi's are held\n", g.name);
                return;
            }
            const guest_files::Source from{ From::Made, source, 0, 0, {},
                std::span<const guest_files::Hue>(WALUIGI_DOLL_HUES).first(2), 'W' };
            std::vector<uint8_t> made[2];
            for (int i = 0; i < 2; i++) {
                const int file = (i == 0 ? RED_FLAGS : WHITE_FLAGS) + source;
                const std::vector<uint8_t> bytes = guest_dirs::uncompressed(
                    guest_dirs::file_bytes(rom, MP1_FS, FLAGS_DIR, file));
                made[i] = bytes.size() > 8 && be32(bytes, 4) == 0
                    ? guest_files::made(std::vector<uint8_t>(bytes.begin() + 8, bytes.end()), from, {})
                    : std::vector<uint8_t>();
                if (made[i].empty()) {
                    fprintf(stderr, "[combined] MP1: Shy Guy Says' flag hands 0x%X are not as expected: %s holds"
                        " Luigi's\n", file, g.name);
                    return;
                }
            }
            for (int i = 0; i < 2; i++) {
                rom.resize((rom.size() + 15) & ~(size_t)15);
                g.flags[i] = (uint32_t)rom.size();
                rom.insert(rom.end(), made[i].begin(), made[i].end());
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            fprintf(stderr, "[combined] MP1: %s's Shy Guy Says flag hands at ROM 0x%X, 0x%X\n", g.name, g.flags[0],
                g.flags[1]);
        }

        // MP1 colours a face by its material only in part: func_8002E488 gives the material's diffuse to one
        // directional light and, where the scene sets D_800ECB14's 0x200, its ambient to the ambient light, and the
        // scene's other lights shine their own colour. Its characters' materials are grey, their colour all in their
        // textures, so that is enough for them. MP3's Daisy has parts with no texture, coloured by their material
        // alone (her hair, ambient 5C2600 and diffuse BB4800, and two of her skin's), as have MP2's costumes (Luigi's
        // arms and legs, which Waluigi wears), and in Hot Rope Jump, Pedal Power, Teetering Towers and Piranha's Pursuit
        // those came out pale, her hair near white. So each such part (its material's ambient not grey) gets a texture
        // of one colour, its material's diffuse, and the model's material of grey ambient and white diffuse (7F7F7F,
        // FFFFFF), made if it has none, as Waluigi's has not: MP1 lights it as it lights a texture of its own
        // characters, ambient D/2 and diffuse D, as MP3 draws her materials (each D/2, D). A texture is 16x16 of 4
        // bits, every pixel and palette entry the colour, named in STRG (MP1 keeps textures by name, func_80037DA0)
        // as the model's first texture's with _m<material>; its palette _p<material>. A model with no such part is
        // left. How many parts done.
        int textured_colours(std::vector<uint8_t>& file) {
            using namespace guest_files;
            if (file.size() < 8) {
                return 0;
            }
            Car model{ form_chunks(std::vector<uint8_t>(file.begin() + 8, file.end())) };
            Chunk *col = model.chunk("COL1"), *mat = model.chunk("MAT1"), *atr = model.chunk("ATR1");
            Chunk *fac = model.chunk("FAC1"), *strg = model.chunk("STRG"), *first = model.chunk("BMP1");
            if (!col || !mat || !atr || !fac || !strg || !first || atr->data.size() < 2 + 13) {
                return 0;
            }
            auto colour = [&](int i) { return 2 + 4 * (size_t)i + 4 <= col->data.size() ? rom_u32(col->data, 2 + 4 * i) >> 8 : 0xFFFFFFFFu; };
            const int materials = rom_u16(mat->data, 0);
            auto ambient = [&](int m) { return colour(rom_u16(mat->data, 2 + 12 * m)); };
            auto diffuse = [&](int m) { return colour(rom_u16(mat->data, 2 + 12 * m + 2)); };
            // The grey of a part with no colour of its own. A darker one, black too (Peach's space suit's 000000 and
            // 191919), is a colour: the scene's other lights would make it pale.
            auto grey = [](uint32_t c) { return c >= 0x7F7F7F && c <= 0xFFFFFF && (c >> 16) == (c & 0xFF) && (c >> 8 & 0xFF) == (c & 0xFF); };
            int lit = -1;
            for (int m = 0; m < materials && 2 + 12 * (size_t)m + 12 <= mat->data.size() && lit < 0; m++) {
                lit = ambient(m) == 0x7F7F7F && diffuse(m) == 0xFFFFFF ? m : -1;
            }
            const std::vector<Face> all = faces(*fac);
            std::map<int, int> parts; // a coloured material's faces: its new attribute
            for (const Face& f : all) {
                if (f.attribute < 0 && f.material < materials && 2 + 12 * (size_t)f.material + 12 <= mat->data.size()
                    && !grey(ambient(f.material)) && ambient(f.material) <= 0xFFFFFF && diffuse(f.material) <= 0xFFFFFF) {
                    parts[f.material] = -1;
                }
            }
            if (parts.empty()) {
                return 0;
            }
            if (lit < 0) { // none of it: one like the model's first, in colours of its own
                const uint16_t colours = rom_u16(col->data, 0);
                col->data.resize(2 + 4 * (size_t)colours + 8);
                put_u32(&col->data[2 + 4 * (size_t)colours], 0x7F7F7FFF);
                put_u32(&col->data[2 + 4 * (size_t)colours + 4], 0xFFFFFFFF);
                put_u16(&col->data[0], (uint16_t)(colours + 2));
                const std::vector<uint8_t> like(mat->data.begin() + 2, mat->data.begin() + 2 + 12);
                mat->data.resize(2 + 12 * (size_t)materials);
                mat->data.insert(mat->data.end(), like.begin(), like.end());
                lit = materials;
                put_u16(&mat->data[2 + 12 * (size_t)lit], colours);
                put_u16(&mat->data[2 + 12 * (size_t)lit + 2], (uint16_t)(colours + 1));
                put_u16(&mat->data[0], (uint16_t)(materials + 1));
            }
            // STRG: u16 count, a length byte each, then the names one after another.
            std::vector<std::string> names;
            for (size_t i = 0, at = 2 + rom_u16(strg->data, 0); i < rom_u16(strg->data, 0); i++) {
                const size_t n = strg->data[2 + i];
                names.emplace_back(strg->data.begin() + at, strg->data.begin() + at + n);
                at += n;
            }
            const uint16_t base_id = rom_u16(first->data, 0);
            if (base_id >= names.size()) {
                return 0;
            }
            auto name = [&](const std::string& s) {
                names.push_back(s);
                return (uint16_t)(names.size() - 1);
            };
            std::vector<Chunk> added;
            for (auto& [m, attribute] : parts) {
                const uint16_t texture = name(names[base_id] + "_m" + std::to_string(m));
                const uint16_t palette = name(names[base_id] + "_p" + std::to_string(m));
                Chunk bmp{ "BMP1", std::vector<uint8_t>(17 + 16 * 16 / 2) };
                put_u16(&bmp.data[0], texture);
                bmp.data[2] = 1;
                bmp.data[3] = 0x28;
                bmp.data[4] = 16;
                put_u16(&bmp.data[5], 16);
                put_u16(&bmp.data[7], 16);
                put_u16(&bmp.data[9], palette);
                put_u32(&bmp.data[13], 16 * 16 / 2);
                Chunk pal{ "PAL1", std::vector<uint8_t>(4 + 16 * 4) };
                put_u16(&pal.data[0], palette);
                put_u16(&pal.data[2], 16);
                for (int i = 0; i < 16; i++) {
                    put_u32(&pal.data[4 + 4 * i], diffuse(m) << 8 | 0xFF);
                }
                added.push_back(std::move(bmp));
                added.push_back(std::move(pal));
                attribute = rom_u16(atr->data, 0);
                std::vector<uint8_t> entry(atr->data.begin() + 2, atr->data.begin() + 2 + 13);
                put_u16(&entry[10], texture);
                atr->data.insert(atr->data.end(), entry.begin(), entry.end());
                put_u16(&atr->data[0], (uint16_t)(attribute + 1));
            }
            for (const Face& f : all) {
                const auto part = parts.find(f.material);
                if (f.attribute < 0 && part != parts.end()) {
                    put_u16(&fac->data[f.corners + 12 * f.count], (uint16_t)lit);
                    put_u16(&fac->data[f.corners + 12 * f.count + 2], (uint16_t)part->second);
                }
            }
            strg->data.assign(2, 0);
            put_u16(&strg->data[0], (uint16_t)names.size());
            for (const std::string& s : names) {
                strg->data.push_back((uint8_t)s.size());
            }
            for (const std::string& s : names) {
                strg->data.insert(strg->data.end(), s.begin(), s.end());
            }
            // the new textures and palettes after the model's own, before its motions
            auto after = model.chunks.begin();
            for (auto c = model.chunks.begin(); c != model.chunks.end(); ++c) {
                if (c->tag == "BMP1" || c->tag == "PAL1") {
                    after = c + 1;
                }
            }
            model.chunks.insert(after, added.begin(), added.end());
            file = form_file(model.chunks);
            return (int)parts.size();
        }

        // Their status box in a ROM with MP3's at its start, decoded: its data alone, as decoded's (uncompressed keeps
        // the file's 8 bytes of size and kind before it).
        std::vector<uint8_t> box_of(std::span<const uint8_t> rom, const Guest& g) {
            std::vector<uint8_t> box = guest_dirs::uncompressed(guest_dirs::file_bytes(rom, MP3_FS, MP3_BOXES, g.box));
            box.erase(box.begin(), box.begin() + std::min<size_t>(8, box.size()));
            return box;
        }

        // MP3's status panels' pictures for MP1's scenes, with the spray's cloud and can and the Boo who brings the can.
        constexpr guest_dirs::FileRange SPRAY_FILES[] = { { 0x1301B9, 0x1301BA }, { 0x21002C, 0x21002C } };
        // For Practice on MP1's rules screen (mp1-patches/practice.c): MP3's "QUIT R", and MP2's "PRACTICE R" and "QUIT R"
        // there and its title of the practice page, from MP2's ROM, whose number a guest asks for with FROM_MP2 over it.
        constexpr guest_dirs::FileRange QUIT_FILES[] = { { 0x000094, 0x000094 } };
        constexpr guest_dirs::FileRange PRACTICE_FILES[] = { { 0x0B001A, 0x0B001A }, { 0x0B0022, 0x0B0023 } };
        // MP2's Battle space's pictures, the board's and the map view's (mp1-patches/battle_spaces.c), asked for the same way.
        constexpr guest_dirs::FileRange BATTLE_FILES[] = { { 0x0A0035, 0x0A0035 }, { 0x0A0053, 0x0A0053 } };
        constexpr uint32_t FROM_MP2 = 0x02000000;
        guest_dirs::PanelFiles panel_files;

        // On MP3's thread, MP3's ROM in place: their models and status boxes, decoded, and its panels' pictures.
        void take_mp3_files() {
            const std::span<const uint8_t> rom = recomp::get_rom();
            extra_guests::take(rom);
            guest_dirs::take_game_guy(rom);
            panel_files.clear();
            guest_dirs::take_panel_files(rom, guest_dirs::PANEL_FILES, panel_files);
            guest_dirs::take_panel_files(rom, SPRAY_FILES, panel_files);
            guest_dirs::take_panel_files(rom, QUIT_FILES, panel_files);
            const std::vector<uint8_t>& mp2 = combined_boards_guest_rom(combined_roms::MP2);
            if (!mp2.empty()) {
                guest_dirs::take_panel_files(mp2, PRACTICE_FILES, panel_files, guest_dirs::MP2_FS, FROM_MP2);
                guest_dirs::take_panel_files(mp2, BATTLE_FILES, panel_files, guest_dirs::MP2_FS, FROM_MP2);
            }
            for (Guest& g : guests) {
                g.high_bytes = guest_dirs::uncompressed(guest_dirs::file_bytes(rom, MP3_FS, g.mp3_dir, g.high));
                g.low_bytes = guest_dirs::uncompressed(guest_dirs::file_bytes(rom, MP3_FS, g.mp3_dir, g.low));
                for (int i = 0; i < COSTUME_FILES && !mp2.empty(); i++) {
                    const std::vector<uint8_t>& model = (i & 1) != 0 ? g.high_bytes : g.low_bytes;
                    g.costume_bytes[i] = i < 2 * party_costumes::MP2_COSTUMES
                        ? guest_dirs::costume(mp2, guest_dirs::MP2_FS, guest_dirs::guests[&g - guests], model,
                            party_costumes::FIRST + i)
                        : guest_dirs::outfit_model(model, g.mp3_character, i / 2 - party_costumes::MP2_COSTUMES);
                    textured_colours(g.costume_bytes[i]);
                }
                const int high = textured_colours(g.high_bytes), low = textured_colours(g.low_bytes);
                fprintf(stderr, "[combined] MP1: %s's models' parts of colour alone given a texture of it: %d high, %d"
                    " low\n", g.name, high, low);
                g.poses = guest_dirs::take_poses(rom, g.mp3_dir, guest_dirs::guests[&g - guests].first_pose);
                g.box_bytes = box_of(rom, g);
                g.head_bytes = guest_dirs::uncompressed(
                    guest_dirs::file_bytes(rom, MP3_FS, MP3_HEADS, g.mp3_character));
                const guest_files::Source& head = g.mp3_character == 6 ? guest_files::WALUIGI_HEAD : guest_files::DAISY_HEAD;
                g.staff_bytes = guest_dirs::uncompressed(guest_dirs::file_bytes(rom, MP3_FS, head.mp3_dir, head.mp3_file));
            }
        }

        // A picture of 8 bits a pixel (MP1-3's layout: pixels at +0x8, palette at +0xC, its RGBA5551 colours), each
        // pixel its colour; none if it is not one.
        struct Picture { int w = 0, h = 0; std::vector<uint16_t> px; };
        Picture picture(const std::vector<uint8_t>& f) {
            Picture p;
            if (f.size() < 0x1C || rom_u16(f, 0x18) != 8) {
                return p;
            }
            const int w = rom_u16(f, 0x14), h = rom_u16(f, 0x16), colours = f[0x1A];
            const uint32_t pixels = rom_u32(f, 0x8), palette = rom_u32(f, 0xC);
            if (w <= 0 || h <= 0 || w > 128 || h > 128 || pixels + (size_t)w * h > f.size()
                || palette + 2 * (size_t)colours > f.size()) {
                return p;
            }
            p.w = w, p.h = h;
            for (int i = 0; i < w * h; i++) {
                const int v = f[pixels + i];
                p.px.push_back(v < colours ? rom_u16(f, palette + 2 * v) : 0);
            }
            return p;
        }

        // MP1's face for a guest (decoded): MP3's face from its status box (`box`, decoded), a square of MP1's face's
        // size inside a frame of other colours (the colours of its top and bottom four rows), in the header and the
        // clear corners of MP1's `face`, black where MP1's is drawn and MP3's is its rim. The rim is the greys joined to
        // the box's edge, its bevel's with them, not every pixel of the frame's colours: the whites of their eyes, teeth
        // and hat are its white too, and came out as black specks (#495). Empty if they are not so.
        std::vector<uint8_t> face_from(const std::vector<uint8_t>& face, const std::vector<uint8_t>& box) {
            const Picture a = picture(face), m = picture(box);
            const uint32_t pixels = rom_u32(face, 0x8);
            if (a.px.empty() || m.px.empty() || rom_u32(face, 0xC) != pixels + (uint32_t)(a.w * a.h)) {
                return {};
            }
            std::vector<uint16_t> frame;
            for (int y = 0; y < m.h; y++) {
                for (int x = 0; x < m.w && (y < 4 || y >= m.h - 4); x++) {
                    if (std::find(frame.begin(), frame.end(), m.px[y * m.w + x]) == frame.end()) {
                        frame.push_back(m.px[y * m.w + x]);
                    }
                }
            }
            auto ours = [&](uint16_t c) { return (c & 1) && std::find(frame.begin(), frame.end(), c) == frame.end(); };
            int x0 = m.w, y0 = m.h, x1 = 0, y1 = 0;
            for (int y = 0; y < m.h; y++) {
                for (int x = 0; x < m.w; x++) {
                    if (ours(m.px[y * m.w + x])) {
                        x0 = std::min(x0, x), y0 = std::min(y0, y), x1 = std::max(x1, x + 1), y1 = std::max(y1, y + 1);
                    }
                }
            }
            if (x1 - x0 != a.w || y1 - y0 != a.h) {
                return {};
            }
            constexpr uint16_t BLACK = 0x0001;
            std::vector<bool> rim(m.px.size());
            std::vector<std::pair<int, int>> next{ { 0, 0 } };
            while (!next.empty()) {
                const auto [x, y] = next.back();
                next.pop_back();
                if (x < 0 || y < 0 || x >= m.w || y >= m.h || rim[y * m.w + x]) {
                    continue;
                }
                const uint16_t c = m.px[y * m.w + x];
                const int red = c >> 11, green = c >> 6 & 31, blue = c >> 1 & 31;
                if ((c & 1) && (c == BLACK || red != green || red != blue)) { // the square's black, or the face
                    continue;
                }
                rim[y * m.w + x] = true;
                for (int i = 0; i < 9; i++) {
                    next.emplace_back(x + i % 3 - 1, y + i / 3 - 1);
                }
            }
            std::vector<uint16_t> palette{ 0 }; // clear first
            std::vector<uint8_t> out(face.begin(), face.begin() + pixels);
            for (int y = 0; y < a.h; y++) {
                for (int x = 0; x < a.w; x++) {
                    const int at_box = (y0 + y) * m.w + x0 + x;
                    const uint16_t to = (a.px[y * a.w + x] & 1) == 0 ? 0 : rim[at_box] ? BLACK : m.px[at_box];
                    auto at = std::find(palette.begin(), palette.end(), to);
                    if (at == palette.end()) {
                        if (palette.size() == 255) { // its count of colours is a byte
                            return {};
                        }
                        at = palette.insert(palette.end(), to);
                    }
                    out.push_back((uint8_t)(at - palette.begin()));
                }
            }
            for (uint16_t c : palette) {
                out.push_back((uint8_t)(c >> 8));
                out.push_back((uint8_t)c);
            }
            out[0x1A] = (uint8_t)palette.size();
            return out;
        }

        // A guest's pot sign (decoded): Mario's (`sign`, decoded) with their face (face_from's, decoded) drawn over his
        // at (1, 1) where it is not clear. face_from leaves it clear just where MP1's face is, so the sign's own
        // rounded corners (black, white at its rim) show round it as round Mario's. Empty if they are not as expected.
        // The model's chunks after its FORM header: a tag, a size, the data, padded to even; its
        // texture's BMP1: u16 id (its name in STRG), u8 1, u8 format, u8 bits a pixel (16), u16 w, h, u32 pixel bytes,
        // the pixels. Its texture's name (Mario's 010_RGBA16, the others' 020_ to 060_) ends in `last` (own_names): the
        // game keeps one texture of a name, so two guests' signs (or one and Mario's) out at once drew the first's.
        std::vector<uint8_t> sign_from(const std::vector<uint8_t>& sign, const std::vector<uint8_t>& face, char last) {
            const Picture f = picture(face);
            if (f.px.empty() || sign.size() < 12 || memcmp(sign.data(), "FORM", 4) != 0) {
                return {};
            }
            for (size_t at = 12; at + 8 <= sign.size();) {
                const uint32_t size = rom_u32(sign, at + 4);
                const size_t data = at + 8, pixels = data + 13;
                if (data + size > sign.size()) {
                    return {};
                }
                if (memcmp(&sign[at], "BMP1", 4) == 0) {
                    const int w = rom_u16(sign, data + 5), h = rom_u16(sign, data + 7);
                    if (sign[data + 4] != 16 || size != 13 + 2 * (uint32_t)(w * h) || f.w + 1 > w || f.h + 1 > h) {
                        return {};
                    }
                    std::vector<uint8_t> out = sign;
                    for (int y = 0; y < f.h; y++) {
                        for (int x = 0; x < f.w; x++) {
                            const uint16_t c = f.px[y * f.w + x];
                            if (c & 1) {
                                put_u16(&out[pixels + 2 * ((size_t)(y + 1) * w + x + 1)], c);
                            }
                        }
                    }
                    return guest_files::own_names(out, last) ? out : std::vector<uint8_t>{};
                }
                at = data + size + (size & 1);
            }
            return {};
        }

        // Party Extras' characters', as Guest's face and sign.
        uint32_t extra_faces[extra_guests::LOOKS]{}, extra_signs[extra_guests::LOOKS]{};

        // MP1's ROM as it is loaded: FACE_DIR again after it with their faces and pot signs as more files (none
        // compressed), the file system pointing at it, so a stand-in's entries of FACES and MODELS can name theirs while
        // it plays (dress).
        void append_faces(std::vector<uint8_t>& rom) {
            for (Guest& g : guests) {
                g.face = 0;
                g.sign = 0;
            }
            const auto [start, end] = guest_dirs::dir_range(rom, MP1_FS, FACE_DIR);
            const uint32_t count = be32(rom, start);
            const std::vector<uint8_t> mario = decoded(guest_dirs::file_bytes(rom, MP1_FS, FACE_DIR, MARIO_FACE));
            const std::vector<uint8_t> mario_sign = count > MARIO_SIGN
                ? decoded(guest_dirs::file_bytes(rom, MP1_FS, FACE_DIR, MARIO_SIGN)) : std::vector<uint8_t>{};
            std::vector<std::vector<uint8_t>> made;
            auto add = [&](const std::vector<uint8_t>& data) {
                made.push_back(guest_dirs::plain_file(data));
                return (uint32_t)FACE_DIR << 16 | (count + (uint32_t)made.size() - 1);
            };
            for (Guest& g : guests) {
                std::vector<uint8_t> face = face_from(mario, g.box_bytes);
                g.box_bytes.clear();
                if (face.empty()) {
                    fprintf(stderr, "[combined] MP1: no status box face for %s: the stand-in's shows\n", g.name);
                    continue;
                }
                g.face = add(face);
                const std::vector<uint8_t> sign = sign_from(mario_sign, face, g.name[0]);
                if (sign.empty()) {
                    fprintf(stderr, "[combined] MP1: no pot sign for %s: the stand-in's shows\n", g.name);
                    continue;
                }
                g.sign = add(sign);
            }
            for (int look = 0; look < extra_guests::LOOKS; look++) {
                extra_faces[look] = extra_signs[look] = 0;
                if (!extra_guests::taken()) {
                    continue;
                }
                const std::vector<uint8_t> face = face_from(mario, extra_guests::box(look));
                const std::vector<uint8_t> sign = face.empty() ? face : sign_from(mario_sign, face, (char)('0' + look));
                if (sign.empty()) {
                    fprintf(stderr, "[combined] MP1: no status box %s for %s: the one's it plays as shows\n",
                        face.empty() ? "face" : "sign", extra_guests::name(look));
                }
                extra_faces[look] = face.empty() ? 0 : add(face);
                extra_signs[look] = sign.empty() ? 0 : add(sign);
            }
            guest_dirs::take_extra_panels(panel_files);
            guest_dirs::add_panel_files(panel_files, "MP1", add);
            const size_t at = count <= MARIO_FACE ? 0 : guest_dirs::extend_dir(rom, MP1_FS, FACE_DIR, made);
            if (at == 0) {
                for (Guest& g : guests) {
                    g.face = 0;
                    g.sign = 0;
                }
                std::fill(std::begin(extra_faces), std::end(extra_faces), 0);
                std::fill(std::begin(extra_signs), std::end(extra_signs), 0);
                for (guest_dirs::PanelFile& f : panel_files) {
                    f.number = 0;
                }
                return;
            }
            fprintf(stderr, "[combined] MP1: dir 0x%02X at ROM 0x%zX with the guests' status box faces and MP3's status"
                " panels\n", FACE_DIR, at);
        }

        // SHARED_MOTIONS are not in the characters' dirs, so append_dirs' copies have none of them: 0x8B-0x90 the jump at
        // the dice block (the board's opening, overlay 0x62; the bonus Stars', 0x42 and 0x43; Bowser's Magma Mountain's,
        // 0x59 and 0x5A; Eternal Star's Star, 0x5E), 0x91-0x96 a pose as a Star is bought (0x44). A guest played the
        // stand-in's, on MP1's joints: Waluigi hit the dice with one leg stretched to the ground and his head thrown back
        // (#617). Theirs: the source's (Luigi's, Peach's) on MP3's joints, the root scaled as their dirs' motions are.
        // Those have a track for every joint: no pose to write in. After append_faces, whose FACE_DIR they are named in
        // (dress_shared_motions): a file is found by its distance after its dir. That dir is behind the last one then,
        // so guest_dirs::file_bytes, which ends a dir where the next number's starts, finds none of it: read here from
        // its start, as far as its data can go (LZSS's is at most a bit a byte longer than what it decodes to).
        void append_shared_motions(std::vector<uint8_t>& rom) {
            const size_t dir = MP1_FS + be32(rom, MP1_FS + 4 + 4 * FACE_DIR);
            auto stored = [&](int file) {
                const size_t at = dir + be32(rom, dir + 4 + 4 * (size_t)file);
                const size_t end = std::min(rom.size(), at + 8 + 2 * (size_t)be32(rom, at));
                return (uint32_t)file < be32(rom, dir) && at < end
                    ? std::vector<uint8_t>(rom.begin() + at, rom.begin() + end) : std::vector<uint8_t>{};
            };
            for (Guest& g : guests) {
                std::fill(std::begin(g.shared), std::end(g.shared), 0);
                const int source = (int)(std::find(std::begin(SLOT_DIRS), std::end(SLOT_DIRS), g.source_dir) - SLOT_DIRS);
                int made = 0;
                for (size_t i = 0; i < std::size(SHARED_MOTIONS); i++) {
                    std::vector<uint8_t> file = guest_dirs::uncompressed(stored(SHARED_MOTIONS[i] + source));
                    if (!remap_motion(file, 0, g.joints)
                        || (std::fabs(g.root - 1) >= 1e-4f && !guest_dirs::scale_root(&file[8], file.size() - 8, g.root))) {
                        fprintf(stderr, "[combined] MP1: the shared motion 0x%X is not as expected: %s's stand-in's plays\n",
                            SHARED_MOTIONS[i] + source, g.name);
                        continue;
                    }
                    if (g.figure.arms != 0) {
                        guest_dirs::fit_figure(&file[8], file.size() - 8, g.figure, false);
                    }
                    rom.resize((rom.size() + 15) & ~(size_t)15);
                    g.shared[i] = (uint32_t)rom.size();
                    rom.insert(rom.end(), file.begin(), file.end());
                    made++;
                }
                rom.resize((rom.size() + 15) & ~(size_t)15);
                fprintf(stderr, "[combined] MP1: %s: %d of dir 0x%02X's motions on MP3's joints, root scale %.3f\n", g.name,
                    made, FACE_DIR, g.root);
            }
        }

        // The board view's pot signs (mp3-patches/boards.c's peach_spot_show). MP3 reads MP1's board files from its
        // own image of the ROMs (src/boards.cpp's combined_boards_map_roms: MP3's ROM at 0, MP1's file system at `fs`),
        // not from slot 2's copy above, so Waluigi's and Daisy's signs are made in it as append_faces makes them:
        // FACE_DIR again past its end with them. Their data numbers in `fs` (FACE_DIR << 16 | file), Waluigi's then
        // Daisy's; 0 for one not made, whose stand-in's sign shows.
        std::array<uint32_t, 2> board_signs(std::vector<uint8_t>& rom, uint32_t fs) {
            std::array<uint32_t, 2> numbers{};
            const auto [start, end] = guest_dirs::dir_range(rom, fs, FACE_DIR);
            const uint32_t count = end == 0 ? 0 : be32(rom, start);
            if (count <= MARIO_SIGN) {
                return numbers;
            }
            const std::vector<uint8_t> mario = decoded(guest_dirs::file_bytes(rom, fs, FACE_DIR, MARIO_FACE));
            const std::vector<uint8_t> mario_sign = decoded(guest_dirs::file_bytes(rom, fs, FACE_DIR, MARIO_SIGN));
            std::vector<std::vector<uint8_t>> made;
            for (size_t i = 0; i < std::size(guests); i++) {
                const std::vector<uint8_t> sign = sign_from(mario_sign, face_from(mario, box_of(rom, guests[i])), guests[i].name[0]);
                if (sign.empty()) {
                    fprintf(stderr, "[combined] boards: no MP1 pot sign for %s: the stand-in's shows\n", guests[i].name);
                    continue;
                }
                made.push_back(guest_dirs::plain_file(sign));
                numbers[i] = (uint32_t)FACE_DIR << 16 | (count + (uint32_t)made.size() - 1);
            }
            const size_t at = made.empty() ? 0 : guest_dirs::extend_dir(rom, fs, FACE_DIR, made);
            if (at == 0) {
                return {};
            }
            fprintf(stderr, "[combined] boards: MP1's dir 0x%02X at 0x%zX with the guests' pot signs (%08X %08X)\n",
                FACE_DIR, at, numbers[0], numbers[1]);
            return numbers;
        }

        // MP1's Chance Time's blocks (overlay 0x01, and Bowser's) show each player's character as a flat icon: dir 0x13
        // file 4, seven frames in the layout of MP2's (chance_icons), Mario's to DK's and Bowser's. Theirs are in
        // MP1's way (drawn_icons.h, flat_icons.h). MP1's ROM as it is loaded: dir 0x13 again after it with that file made
        // so (none compressed), and while a scene plays a stand-in's frame in it is its guest's and DataDirTbl's entry of
        // dir 0x13 the copy (dress); undress puts both back.
        constexpr int ICON_DIR = 0x13, ICON_FILE = 4;
        uint32_t icon_dir = 0;                       // the copy, from MP1's file system's start; 0 none
        size_t icon_at[chance_icons::FRAMES]{};      // each frame's pixels in the ROM
        std::vector<uint8_t> icons[chance_icons::ICONS]; // each one's pixels, as chance_icons::icon
        std::vector<uint8_t> icon_frames;            // the copy's frames as made, to put back

        void append_icons(std::vector<uint8_t>& rom) {
            using chance_icons::FRAMES, chance_icons::SIZE;
            icon_dir = 0;
            const auto [start, end] = guest_dirs::dir_range(rom, MP1_FS, ICON_DIR);
            std::vector<uint8_t> f = decoded(guest_dirs::file_bytes(rom, MP1_FS, ICON_DIR, ICON_FILE));
            uint32_t at[FRAMES]{};
            if (end == 0 || be32(rom, start) <= ICON_FILE || !chance_icons::make(f, flat_icons::Style::MP1, at, icons)) {
                fprintf(stderr, "[combined] MP1: Chance Time's block icons are not as expected: a stand-in's shows\n");
                return;
            }
            std::vector<uint8_t> dir(rom.begin() + start, rom.begin() + end);
            dir.resize((dir.size() + 15) & ~(size_t)15);
            guest_dirs::put_be32(dir, 4 + 4 * ICON_FILE, (uint32_t)dir.size());
            std::vector<uint8_t> head(8);
            put_u32(&head[0], (uint32_t)f.size());
            const size_t file = dir.size() + 8;
            dir.insert(dir.end(), head.begin(), head.end());
            dir.insert(dir.end(), f.begin(), f.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
            const size_t copy = rom.size();
            rom.insert(rom.end(), dir.begin(), dir.end());
            rom.resize((rom.size() + 15) & ~(size_t)15);
            icon_frames.clear();
            for (int i = 0; i < FRAMES; i++) {
                icon_at[i] = copy + file + at[i];
                icon_frames.insert(icon_frames.end(), f.begin() + at[i], f.begin() + at[i] + SIZE * SIZE);
            }
            icon_dir = (uint32_t)(copy - MP1_FS);
            fprintf(stderr, "[combined] MP1: dir 0x%02X at ROM 0x%zX with the guests' Chance Time icons (%d colours)\n",
                ICON_DIR, copy, f[0x1A]);
        }

        // MP1's ROM as it is loaded: their dirs after it. COMBINED_GUEST_DIRS as MP2's: 0 none, else the models.
        void append_dirs(std::vector<uint8_t>& rom) {
            const int what = (int)env_or("COMBINED_GUEST_DIRS", 3);
            // Each slot's character's body in its own high and low models (Wario's and DK's differ between the two),
            // read before the ROM grows.
            std::string bodies[SLOTS][2];
            for (int s = 0; s < SLOTS; s++) {
                for (int i = 0; i < 2; i++) {
                    bodies[s][i] = guest_dirs::body_name(guest_dirs::uncompressed(
                        guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[s], i == 0 ? HIGH : LOW)));
                }
            }
            const guest_dirs::Bodies body = [&](int slot, uint32_t file) {
                return file == HIGH ? bodies[slot][0] : file == LOW ? bodies[slot][1] : std::string();
            };
            for (Guest& g : guests) {
                std::fill(std::begin(g.dirs), std::end(g.dirs), 0);
                if ((what & 2) == 0) {
                    continue;
                }
                const auto [source, source_end] = guest_dirs::dir_range(rom, MP1_FS, g.source_dir);
                if (source_end == 0 || be32(rom, source) != DIR_FILES || g.high_bytes.empty() || g.low_bytes.empty()) {
                    fprintf(stderr, "[combined] MP1: no dir for %s (a ROM not the US one?): the stand-in plays as itself\n",
                        g.name);
                    continue;
                }
                const std::vector<uint8_t> copy(rom.begin() + source, rom.begin() + source_end);
                rom.resize((rom.size() + 15) & ~(size_t)15);
                const size_t tables = rom.size();
                rom.resize(tables + SLOTS * ((4 + 4 * DIR_FILES + 15) & ~15u));
                const size_t at = rom.size();
                rom.insert(rom.end(), copy.begin(), copy.end());
                // On MP1's own joints: before they are MP3's.
                guest_dirs::pose_motions(rom, at, HIGH, g.high_bytes,
                    guest_dirs::rest_model(rom, MP1_FS, g.source_dir, HIGH), 2, "MP1", g.name);
                const int motions = remap_motions(rom, at, g.joints);
                guest_dirs::scale_root_motions(rom, at, DIR_FILES, g.high_bytes, "MP1", g.name);
                guest_dirs::fit_figure_motions(rom, at, HIGH, g.figure, "MP1", g.name);
                guest_dirs::own_poses(rom, at, guest_dirs::MP1_POSES, g.poses, "MP1", g.name);
                const std::vector<std::pair<uint32_t, const std::vector<uint8_t>*>> models = { { HIGH, &g.high_bytes },
                    { LOW, &g.low_bytes } };
                for (const auto& [file, bytes] : models) {
                    rom.resize((rom.size() + 15) & ~(size_t)15);
                    guest_dirs::put_be32(rom, at + 4 + 4 * file, (uint32_t)(rom.size() - at));
                    rom.insert(rom.end(), bytes->begin(), bytes->end());
                }
                guest_dirs::slot_dirs(rom, MP1_FS, tables, at, models, g.head, guest_dirs::MP1_HEADS, g.dirs, g.name,
                    body);
                const auto [fitted, cut] = fit_motions(rom, at, g.source_dir, g.dirs);
                append_bobsled(rom, g);
                append_bobsled_head(rom, g);
                append_dolls(rom, g);
                append_staff_faces(rom, g);
                append_flags(rom, g);
                append_slot_car(rom, g);
                append_pins(rom, g);
                g.root = guest_dirs::root_scale(g.high_bytes);
                g.high_bytes.clear();
                g.low_bytes.clear();
                g.head_bytes.clear();
                g.poses.clear();
                fprintf(stderr, "[combined] MP1: %s's dirs at ROM 0x%zX, 0x%zX bytes, %d motions on MP3's joints, %d"
                    " retimed to a slot's length and %d cut to it\n", g.name, tables, rom.size() - tables, motions,
                    fitted, cut);
            }
        }

        // Party Extras' characters' (guest_dirs::append_extras): their one model for both of MP1's, and the dir's last
        // files, Mario's.
        guest_dirs::ExtraDirs extra_dirs{};
        void append_extra_dirs(std::vector<uint8_t>& rom) {
            std::string bodies[SLOTS][2];
            for (int s = 0; s < SLOTS; s++) {
                for (int i = 0; i < 2; i++) {
                    bodies[s][i] = guest_dirs::body_name(guest_dirs::uncompressed(
                        guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[s], i == 0 ? HIGH : LOW)));
                }
            }
            const std::vector<uint8_t> mario = decoded(guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[0], LOW));
            uint32_t others[DIR_FILES - LOW - 1]{};
            guest_dirs::append_extras(rom, MP1_FS, extra_guests::Game::MP1, DIR_FILES, HIGH, SLOT_DIRS[0], LOW,
                [&](int look, int s, const guest_dirs::PutFile& put) {
                    uint32_t at = 0;
                    for (int i = 0; i < 2; i++) {
                        if (i == 0 || bodies[s][1] != bodies[s][0]) {
                            std::vector<uint8_t> file = guest_dirs::plain_file(
                                extra_guests::standing_model(extra_guests::Game::MP1, mario, look,
                                    guest_dirs::MP1_HEADS[s], bodies[s][i], ""));
                            textured_colours(file);
                            at = guest_dirs::append_file(rom, file);
                        }
                        put(i == 0 ? HIGH : LOW, at);
                    }
                    for (uint32_t f = LOW + 1; f < DIR_FILES; f++) {
                        uint32_t& other = others[f - LOW - 1];
                        if (other == 0) {
                            other = guest_dirs::append_file(rom, guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[0], (int)f));
                        }
                        put(f, other);
                    }
                }, extra_dirs);
            // As fit_motions: a slot whose character's own is shorter has it that long.
            for (const uint32_t f : TIMED_MOTIONS) {
                const std::vector<uint8_t> his = decoded(guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[0], (int)f));
                for (int s = 0; s < SLOTS && extra_dirs[0][0] != 0; s++) {
                    const std::vector<uint8_t> own = decoded(guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[s], (int)f));
                    if (motion_frames(own) == 0 || motion_frames(own) >= motion_frames(his)) {
                        continue;
                    }
                    for (int body = 0; body < extra_guests::BODIES; body++) {
                        const std::vector<uint8_t> file = made_over(mario, his, motion_frames(own), body);
                        const uint32_t at = file.empty() ? 0 : guest_dirs::append_file(rom, guest_dirs::plain_file(file));
                        for (int look = 0; look < extra_guests::LOOKS && at != 0; look++) {
                            if (extra_guests::body_of(look) == body) {
                                const size_t table = MP1_FS + extra_dirs[look][s];
                                guest_dirs::put_be32(rom, table + 4 + 4 * f, (uint32_t)(at - table));
                            }
                        }
                    }
                }
            }
        }

        // MP1's Shy Guy Says (minigame 0x28, its overlay at ROM 0x1D9690, 0x800F65E0) puts flags in its players'
        // hands by drawing two of each player's meshes from another model of the player's character: dir 0x3C's
        // 0x0B + character (red) and 0x11 + character (white), each a whole model of the character with a flag in
        // each hand. A table in its data (ROM FLAG_HANDS, 0x800FD6C8: two u16 a character, Mario's to DK's) names the
        // two hands by their mesh number (the Nth object of kind 0x3A in OBJ1), and the overlay (func_800F7C0C) makes
        // the group of the player's model that holds that mesh draw its meshes from the flag model, in that group's
        // place. A stand-in kept its character's row and files: Waluigi in Yoshi's slot had Yoshi's 4 and 7, his feet,
        // drawn from Yoshi's flag model, and Daisy in Luigi's had Luigi's flag hands on her legs (issue #223). MP3's
        // Waluigi and Daisy number their meshes as MP1's Luigi and Peach do (each MP1's model's names, in its order),
        // so while Shy Guy Says plays the stand-in's row is their source's (Luigi's 9 and 12, Peach's 5 and 8) and its
        // files their source's flag hands: Peach's in Daisy's hands, Luigi's made Waluigi's (append_flags) in his.
        // Its rules (the explanation's overlay 0x6F, ROM 0x2DB2A0 at 0x800F65E0) show the players with the same flags, by
        // a copy of the table of their own (ROM 0x2F3B08), so a row goes in both: with the stand-in's there, the players
        // MP1 doesn't have stood on that page with empty hands (issue #758).
        constexpr uint32_t FLAG_HANDS = 0x1E0778, FLAG_HANDS_RULES = 0x2F3B08;
        constexpr uint8_t FLAG_HANDS_BYTES[SLOTS * 4] = { 0, 9, 0, 12, 0, 9, 0, 12, 0, 5, 0, 8, 0, 4, 0, 7, 0, 9,
            0, 11, 0, 5, 0, 8 };

        // Party Extras' characters' files in the minigames' dirs, and of SHARED_MOTIONS: each look's in each slot, as MP2's
        // (extra_files). What is Mario's made over is as long as the slot's own where that is shorter (append_bobsled).
        // What a minigame has of one character each is made as MP2's too (extra_pieces).
        struct ExtraFile { int look, slot, dir; uint32_t file, at; };
        std::vector<ExtraFile> extra_files;

        // One of MP1's flag models (append_flags) with the flag hands `from` where a body has its hands, `to` (their
        // meshes' numbers): Shy Guy Says draws the mesh of one number in both. Its objects' records change places, not
        // their names, so all that holds them still does. Empty if it is not one.
        std::vector<uint8_t> flags_for(std::vector<uint8_t> file, const int (&from)[2], const int (&to)[2]) {
            constexpr uint8_t MESH = 0x3A;
            for (size_t at = 12; at + 8 <= file.size();) {
                const size_t data = at + 8, size = rom_u32(file, at + 4);
                if (data + size > file.size()) {
                    return {};
                }
                if (memcmp(&file[at], "OBJ1", 4) != 0) {
                    at = data + size + (size & 1);
                    continue;
                }
                std::vector<std::vector<uint8_t>> objects;
                std::vector<size_t> meshes;
                size_t p = data + 5;
                for (int i = 0; i < rom_u16(file, data); i++) {
                    if (p + 2 > data + size) {
                        return {};
                    }
                    const size_t end = std::min(p + 2 + file[p], data + size);
                    if (file[p + 1] == MESH) {
                        meshes.push_back(objects.size());
                    }
                    objects.emplace_back(file.begin() + p, file.begin() + end);
                    p = end;
                }
                int now[2] = { from[0], from[1] };
                for (int i = 0; i < 2; i++) {
                    if (now[i] >= (int)meshes.size() || to[i] < 0 || to[i] >= (int)meshes.size()) {
                        return {};
                    }
                    std::swap(objects[meshes[now[i]]], objects[meshes[to[i]]]);
                    if (i == 0 && now[1] == to[0]) {
                        now[1] = now[0];
                    }
                }
                p = data + 5;
                for (const std::vector<uint8_t>& object : objects) {
                    p = std::copy(object.begin(), object.end(), file.begin() + p) - file.begin();
                }
                return file;
            }
            return {};
        }

        // After append_faces and as append_shared_motions, whose FACE_DIR's files are read from where it is now.
        void append_extra_files(std::vector<uint8_t>& rom) {
            extra_files.clear();
            if (extra_dirs[0][0] == 0) {
                return;
            }
            const std::vector<uint8_t> mario = decoded(guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[0], LOW));
            auto file_in = [&](size_t dir, uint32_t file) {
                if (file >= be32(rom, dir)) {
                    return std::vector<uint8_t>{};
                }
                const size_t at = dir + be32(rom, dir + 4 + 4 * (size_t)file);
                return at + 8 > rom.size() ? std::vector<uint8_t>{} : decoded(std::span<const uint8_t>(rom).subspan(at,
                    std::min(rom.size() - at, 8 + 2 * (size_t)be32(rom, at))));
            };
            auto file_of = [&](int dir_number, uint32_t file) {
                return file_in(MP1_FS + be32(rom, MP1_FS + 4 + 4 * dir_number), file);
            };
            int missing = 0;
            auto add = [&](int look, int slot, int dir, uint32_t file, uint32_t at) {
                if (at != 0) {
                    extra_files.push_back({ look, slot, dir, file, at });
                } else {
                    missing++;
                }
            };
            auto put = [&](const std::vector<uint8_t>& data) {
                return data.empty() ? 0 : guest_dirs::append_file(rom, guest_dirs::plain_file(data));
            };

            // One of a motion's length in a slot: the slot's own, where that is shorter than Mario's.
            auto frames_in = [&](int dir, uint32_t file, const std::vector<uint8_t>& his) {
                const int own = motion_frames(file_of(dir, file)), whole = motion_frames(his);
                return own > 0 ? std::min(own, whole) : whole;
            };

            struct Movement { int dir; std::function<uint32_t(int slot)> file; };
            std::vector<Movement> movements;
            for (int i = 2; i < BOBSLED_FILES - 1; i++) { // the push and the jump
                movements.push_back({ BOBSLED_DIR, [i](int slot) { return bobsled_file(slot, i); } });
            }
            for (const int first : SHARED_MOTIONS) {
                movements.push_back({ FACE_DIR, [first](int slot) { return (uint32_t)(first + slot); } });
            }
            for (const Movement& m : movements) {
                const std::vector<uint8_t> his = file_of(m.dir, m.file(0));
                std::map<std::pair<int, int>, uint32_t> made; // by body and length: its place in the ROM
                for (int slot = 0; slot < SLOTS; slot++) {
                    const int frames = frames_in(m.dir, m.file(slot), his);
                    for (int look = 0; look < extra_guests::LOOKS; look++) {
                        const int body = extra_guests::body_of(look);
                        const auto [at, first] = made.try_emplace({ body, frames }, 0);
                        if (first) {
                            at->second = put(made_over(mario, his, (uint16_t)frames, body));
                        }
                        add(look, slot, m.dir, m.file(slot), at->second);
                    }
                }
            }

            // The heads: Mario Bandstand's and Handcar Havoc's (append_staff_faces), and Bobsled Run's bar's, in MP1's
            // Peach's file (append_bobsled_head).
            const std::vector<uint8_t> bar = file_of(BOBSLED_DIR, BOBSLED_HEADS + 2);
            for (int look = 0; look < extra_guests::LOOKS; look++) {
                const uint32_t head = put(extra_guests::head(look, false));
                const uint32_t tiny = put(in_frame_of(bar, extra_guests::head(look, true)));
                for (int slot = 0; slot < SLOTS; slot++) {
                    add(look, slot, STAFF_DIR, STAFF_FACE + slot, head);
                    add(look, slot, HANDCAR_DIR, HANDCAR_HEAD + slot, head);
                    add(look, slot, BOBSLED_DIR, BOBSLED_HEADS + slot, tiny);
                }
            }

            // A model, its parts of colour alone lit as MP1's own are (textured_colours).
            auto put_model = [&](const std::vector<uint8_t>& data) {
                if (data.empty()) {
                    return 0u;
                }
                std::vector<uint8_t> file = guest_dirs::plain_file(data);
                textured_colours(file);
                return (uint32_t)guest_dirs::append_file(rom, file);
            };

            // Bobsled Run's rider, in Mario's place, and its two movements.
            const std::vector<uint8_t> rider = file_of(BOBSLED_DIR, bobsled_file(0, 0));
            const std::vector<uint8_t> rides[2] = { file_of(BOBSLED_DIR, bobsled_file(0, 1)),
                file_of(BOBSLED_DIR, bobsled_file(0, BOBSLED_FILES - 1)) };
            std::array<int, 2> frames[SLOTS];
            for (int slot = 0; slot < SLOTS; slot++) {
                for (int i = 0; i < 2; i++) {
                    frames[slot][i] = frames_in(BOBSLED_DIR, bobsled_file(slot, i == 0 ? 1 : BOBSLED_FILES - 1), rides[i]);
                }
            }
            for (int look = 0; look < extra_guests::LOOKS; look++) {
                std::map<std::array<int, 2>, std::array<uint32_t, 2>> made; // by length: their places in the ROM
                uint32_t model = 0;
                for (int slot = 0; slot < SLOTS; slot++) {
                    const auto [at, first] = made.try_emplace(frames[slot]);
                    if (first) {
                        const extra_guests::Piece piece = extra_guests::piece(rider, { in_frames(rides[0],
                            (uint16_t)frames[slot][0]), in_frames(rides[1], (uint16_t)frames[slot][1]) }, look, true,
                            extra_pieces::RIDER_LIFT[extra_guests::body_of(look)]);
                        if (piece.motions.size() == 2) {
                            at->second = { put(piece.motions[0]), put(piece.motions[1]) };
                        }
                        model = model != 0 ? model : put_model(piece.model);
                    }
                    add(look, slot, BOBSLED_DIR, bobsled_file(slot, 0), model);
                    add(look, slot, BOBSLED_DIR, bobsled_file(slot, 1), at->second[0]);
                    add(look, slot, BOBSLED_DIR, bobsled_file(slot, BOBSLED_FILES - 1), at->second[1]);
                }
            }

            // What Mario Bandstand's players have in the left hand, one a body: the player's alone (dress_held).
            for (size_t i = 0; i < std::size(HELD); i++) {
                const std::vector<uint8_t> his = file_of(SLOT_DIRS[0], HELD[i].motion), thing = file_of(STAFF_DIR, HELD[i].file);
                for (int body = 0; body < extra_guests::BODIES; body++) {
                    held_files[body][i] = put(extra_guests::in_left_hand(extra_guests::Game::MP1, mario, his, thing, body,
                        HELD[i].hold));
                    missing += held_files[body][i] == 0;
                }
                for (const Guest& g : guests) { // the same in every slot
                    uint32_t& at = held_files[extra_guests::BODIES + (&g - guests)][i];
                    at = g.dirs[0] == 0 ? 0 : put(extra_guests::in_guests_left_hand(extra_guests::Game::MP1, mario, his, thing,
                        g.mp3_character, file_in(MP1_FS + (size_t)g.dirs[0], HIGH), file_in(MP1_FS + (size_t)g.dirs[0],
                        HELD[i].motion), HELD[i].hold));
                    missing += g.dirs[0] != 0 && at == 0;
                }
            }

            // Crane Game's dolls, Slot Car Derby's cars, and Bowl Over's pins, whose parts are named by the slot.
            const std::vector<uint8_t> doll = file_of(DOLL_DIR, DOLL), car = file_of(SLOT_CAR_DIR, 1);
            for (int look = 0; look < extra_guests::LOOKS; look++) {
                const uint32_t their_doll = put_model(extra_guests::doll(doll, look));
                const uint32_t their_car = put(extra_pieces::made(car, extra_pieces::MP1_SLOT_CAR, look));
                for (int slot = 0; slot < SLOTS; slot++) {
                    add(look, slot, DOLL_DIR, (uint32_t)(DOLL + slot), their_doll);
                    add(look, slot, SLOT_CAR_DIR, (uint32_t)slot, their_car);
                    add(look, slot, PIN_DIR, (uint32_t)(PIN + slot),
                        put(extra_pieces::made(file_of(PIN_DIR, (uint32_t)(PIN + slot)), extra_pieces::MP1_PIN, look)));
                }
            }

            // Face Lift's gloves, in the colour of their hands as MP2's (HAND), made from Luigi's. Its rules screen's too.
            for (int look = 0; look < extra_guests::LOOKS; look++) {
                const uint32_t glove = put(extra_pieces::painted_picture(file_of(GLOVE_DIR, GLOVE + 1),
                    extra_pieces::HAND.paints, look));
                for (int slot = 0; slot < SLOTS; slot++) {
                    add(look, slot, GLOVE_DIR, (uint32_t)(GLOVE + slot), glove);
                }
            }

            // Shy Guy Says' flags: Luigi's in their hands, whose cuffs the green of his texture tells from his gloves.
            if (FLAG_HANDS_RULES + sizeof(FLAG_HANDS_BYTES) <= rom.size()
                && memcmp(&rom[FLAG_HANDS], FLAG_HANDS_BYTES, sizeof(FLAG_HANDS_BYTES)) == 0
                && memcmp(&rom[FLAG_HANDS_RULES], FLAG_HANDS_BYTES, sizeof(FLAG_HANDS_BYTES)) == 0) {
                const int own[2] = { FLAG_HANDS_BYTES[4 + 1], FLAG_HANDS_BYTES[4 + 3] };
                for (const int first : { RED_FLAGS, WHITE_FLAGS }) {
                    std::vector<uint8_t> flags = file_of(FLAGS_DIR, (uint32_t)(first + 1));
                    if (!extra_pieces::lay_out_hand(flags, own[0], true) || !extra_pieces::lay_out_hand(flags, own[1], false)) {
                        flags.clear();
                    }
                    for (int look = 0; look < extra_guests::LOOKS; look++) {
                        const uint32_t at = put(extra_pieces::made(flags_for(flags, own, { extra_guests::hand_number(look, true),
                            extra_guests::hand_number(look, false) }), extra_pieces::HAND, look));
                        for (int slot = 0; slot < SLOTS; slot++) {
                            add(look, slot, FLAGS_DIR, (uint32_t)(first + slot), at);
                        }
                    }
                }
            }
            fprintf(stderr, "[combined] MP1: %zu files of Party Extras' characters in its minigames, %d not as expected"
                " (the one's each plays as is used)\n", extra_files.size(), missing);
        }

        // Grab Bag's sacks (dir 0x2F, a character's small one 2 * the character and the big one after it) hang at the
        // body by their points alone. Peach's reach into her: their front is in her dress and hair, in any clothes, and
        // most of all in a costume's wide skirt (issue 993). Hers again after the ROM, every point moved back and up, clear
        // of both, for her and for Daisy, who is built as she is (dress_bag). 0 if one is not as expected.
        constexpr int GRAB_BAG = 0x1C, BAG_DIR = 0x2F, BAG_PEACH = 2;
        constexpr float BAG_UP = 12, BAG_BACK = 26;
        uint32_t bags[2]{}; // small and big: their places in the ROM
        void append_bags(std::vector<uint8_t>& rom) {
            constexpr size_t POINTS = 8, POINT = 9; // VTX1: how many, a 1, the scale; a point's x, y, z and its normal
            for (int size = 0; size < 2; size++) {
                bags[size] = 0;
                std::vector<uint8_t> bag = decoded(guest_dirs::file_bytes(rom, MP1_FS, BAG_DIR, 2 * BAG_PEACH + size));
                for (size_t at = 12; at + 8 <= bag.size();) {
                    const size_t data = at + 8, bytes = rom_u32(bag, at + 4);
                    if (data + bytes > bag.size()) {
                        break;
                    }
                    if (memcmp(&bag[at], "VTX1", 4) != 0) {
                        at = data + bytes + (bytes & 1);
                        continue;
                    }
                    const size_t count = bytes < POINTS ? 0 : rom_u16(bag, data);
                    const float scale = count == 0 ? 0 : std::bit_cast<float>(rom_u32(bag, data + 4));
                    if (POINTS + count * POINT > bytes || !(scale > 0.001f)) {
                        break;
                    }
                    for (size_t i = 0; i < count; i++) {
                        const size_t point = data + POINTS + i * POINT;
                        for (const auto& [axis, move] : { std::pair<size_t, float>{ 2, BAG_UP }, { 4, -BAG_BACK } }) {
                            put_u16(&bag[point + axis], (uint16_t)(int16_t)std::clamp(
                                std::lround((int16_t)rom_u16(bag, point + axis) + move / scale), -32768L, 32767L));
                        }
                    }
                    bags[size] = guest_dirs::append_file(rom, guest_dirs::plain_file(bag));
                    break;
                }
                if (bags[size] == 0) {
                    fprintf(stderr, "[combined] MP1: Peach's Grab Bag sack %d is not as expected: hers as it is\n", size);
                }
            }
        }

        // The players' models in the costumes (party_costumes), for MP1's scenes and minigames of a party that wears one,
        // made as the ROM is loaded: the six's MP2's costume, or MP2's usual model in an outfit's colours, on MP1's own
        // model (combined_mp1_costume), the guests' MP3's model in it, a copy for each slot with its character's names (guest_dirs::slot_dirs). Parts of
        // colour alone have a texture of it (textured_colours). An address in the ROM by character and file (low and
        // high a costume, MP2's order); 0 for one not made, who plays in their own clothes.
        uint32_t costumes[SLOTS][COSTUME_FILES]{};
        void append_costumes(std::vector<uint8_t>& rom, const std::vector<uint8_t>& mp2) {
            const auto start = std::chrono::steady_clock::now();
            const size_t before = rom.size();
            int made = 0;
            auto append = [&](const std::vector<uint8_t>& file) {
                rom.resize((rom.size() + 15) & ~(size_t)15);
                const uint32_t at = (uint32_t)rom.size();
                rom.insert(rom.end(), file.begin(), file.end());
                made++;
                return at;
            };
            for (int s = 0; s < SLOTS && !mp2.empty(); s++) {
                std::vector<uint8_t> own[2]; // low, high
                std::string body[2];
                for (int i = 0; i < 2; i++) {
                    own[i] = guest_dirs::uncompressed(
                        guest_dirs::file_bytes(rom, MP1_FS, SLOT_DIRS[s], i == 0 ? LOW : HIGH));
                    body[i] = guest_dirs::body_name(own[i]);
                }
                for (int i = 0; i < COSTUME_FILES; i++) {
                    const int outfit = i / 2 - party_costumes::MP2_COSTUMES; // below 0 one of MP2's own
                    std::vector<uint8_t> theirs = decoded(guest_dirs::uncompressed(guest_dirs::file_bytes(mp2,
                        guest_dirs::MP2_FS, guest_dirs::MP2_SLOT_DIRS[s],
                        outfit < 0 ? party_costumes::FIRST + i : guest_dirs::OWN_MODELS[i & 1])));
                    if (outfit >= 0) {
                        theirs = combined_outfit(theirs, s, outfit);
                    }
                    const std::vector<uint8_t> form = combined_mp1_costume(decoded(own[i & 1]), theirs);
                    if (!form.empty()) {
                        std::vector<uint8_t> file = guest_dirs::plain_file(form);
                        textured_colours(file);
                        costumes[s][i] = append(file);
                    }
                    for (Guest& g : guests) {
                        std::vector<uint8_t> file = g.costume_bytes[i];
                        if (file.empty() || g.dirs[s] == 0) {
                            continue;
                        }
                        const std::string theirs = guest_dirs::body_name(file);
                        for (const auto& [from, to] : { std::pair<std::string, std::string>{ g.head,
                            guest_dirs::MP1_HEADS[s] }, { theirs, body[i & 1] } }) {
                            if (from != to && !from.empty() && !to.empty()) {
                                if (std::vector<uint8_t> named = guest_dirs::renamed(file, from, to); !named.empty()) {
                                    file = std::move(named);
                                }
                            }
                        }
                        g.costumes[s][i] = append(file);
                    }
                }
            }
            for (Guest& g : guests) {
                for (std::vector<uint8_t>& bytes : g.costume_bytes) {
                    bytes = {};
                }
            }
            rom.resize((rom.size() + 15) & ~(size_t)15);
            fprintf(stderr, "[combined] MP1: %d models in the costumes, 0x%zX bytes, in %.0f ms\n", made,
                rom.size() - before,
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }

        // As guest_dirs::move_file_table: MP1's DataInfoRead reads a file of the kept dir by its table alone.
        void move_file_table(uint8_t* rdram, uint32_t from, uint32_t to) {
            const uint32_t base = (uint32_t)MEM_W(0, FS_BASE);
            if ((uint32_t)MEM_W(0, KEPT_DIR) != base + from || mp1_rom == nullptr) {
                return;
            }
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            const uint32_t count = (uint32_t)MEM_W(0, KEPT_COUNT);
            const gpr files = (gpr)(int32_t)MEM_W(0, KEPT_FILES);
            if (count != be32(rom, MP1_FS + to)) {
                return;
            }
            for (uint32_t i = 0; i < count; i++) {
                MEM_W(4 * i, files) = (int32_t)be32(rom, MP1_FS + to + 4 + 4 * i);
            }
            MEM_W(0, KEPT_DIR) = (int32_t)(base + to);
        }

        struct Dressed { int dir; uint32_t entry; uint32_t guest; uint32_t scale; gpr row; };
        std::vector<Dressed> dressed;
        struct Face { gpr at; uint32_t entry; };
        std::vector<Face> faces;
        uint32_t icon_entry = 0; // DataDirTbl's entry of ICON_DIR while the copy's is there; 0 none
        // A file of a dir (its start) that names another while a trip lasts, and its own entry; a costume's or not.
        struct Rider { uint32_t dir; uint32_t file; uint32_t entry; bool costume = false; };
        std::vector<Rider> riders;
        std::vector<std::pair<uint32_t, uint8_t>> rom_kept; // ROM bytes of an overlay's, to put back

        // MP1's Superstar scene (overlay 0x41, its ROM at 0x25FC70, 0x800F65E0) ends a party on Wario's Battle Canyon
        // with Bowser firing the player in fourth place out of his cannon, and puts them in its mouth (func_8010102C)
        // by two tables in its data by the player's character, Mario's to DK's: a place (0x8010F254: x, y, z) and a
        // turn (0x8010F29C, degrees), each made for that character's own model. A stand-in was put where the slot's
        // character goes: Waluigi in Mario's slot hung over the mouth's corner, and Daisy there was down in the
        // barrel but for her hat (issue #580). CANNON_GUESTS are the guests' own places: Daisy's is Peach's, and Waluigi's
        // Luigi's down the barrel by 13 and 20, as he is the taller and stood out of it to the waist; any higher or further
        // left and his feet kick through its back.
        constexpr uint32_t CANNON_PLACES = 0x2788E4;
        constexpr uint32_t CANNON_TURNS = 0x27892C;
        struct CannonPlace { float x, y, z, turn; };
        constexpr CannonPlace CANNON_OWN[SLOTS] = { { 165, 200, 1000, 30 }, { 125, 175, 1000, -30 },
            { 165, 225, 1000, 30 }, { 125, 195, 1000, 30 }, { 165, 155, 1000, 30 }, { 125, 150, 1000, 30 } };
        struct CannonGuest { int mp3_character; CannonPlace place; };
        constexpr CannonGuest CANNON_GUESTS[] = { { 6, { 112, 155, 1000, -30 } }, { 7, { 165, 225, 1000, 30 } } };

        // Treasure Divers (overlay 0x04, ROM 0xEE9A0) puts a chest carried up from its diver by a table in its data by the
        // player's character, Mario's to DK's (func_800F8B98: 0x800FE3E4, x, y, z), each made for how that one's own
        // movement holds it: over the head in Mario's and Luigi's raised hands, out in front of Peach. A stand-in has its
        // source's movements and had the slot's place, so Daisy in Mario's slot swam up with the chest over her head and
        // her arms held out below it (issue #1057).
        constexpr int TREASURE_DIVERS = 0x04;
        constexpr uint32_t CHEST_PLACES = 0xF67A4;
        constexpr float CHESTS[SLOTS][3] = { { 0, 3, 12 }, { 0, 3, 12 }, { 0, 8, -2 }, { 0, 3, 4 }, { 0, 6, 8 },
            { 0, 12, 0 } };

        // A file's entry in the table of the dir at `dir` (from the file system's start), in the ROM and in the kept
        // dir's table if it is that one.
        void put_entry(uint8_t* rdram, uint32_t dir, uint32_t file, uint32_t entry) {
            mp1_rom_kept.writes(MP1_FS + dir + 4 + 4 * file, 4);
            put_u32(&mp1_rom[MP1_FS + dir + 4 + 4 * file], entry);
            if ((uint32_t)MEM_W(0, KEPT_DIR) == (uint32_t)MEM_W(0, FS_BASE) + dir
                && file < (uint32_t)MEM_W(0, KEPT_COUNT)) {
                MEM_W(4 * file, (gpr)(int32_t)MEM_W(0, KEPT_FILES)) = (int32_t)entry;
            }
        }

        // In Bobsled Run, MP1's character `stand_in` played by MP3's `character`: their rider and its motions, and their
        // head on the bar.
        void dress_bobsled(uint8_t* rdram, int stand_in, int character) {
            for (const Guest& g : guests) {
                if (g.mp3_character != character || stand_in < 0 || stand_in >= SLOTS || g.bobsled[stand_in][0] == 0
                    || mp1_rom == nullptr) {
                    continue;
                }
                const uint32_t dir = (uint32_t)MEM_W(BOBSLED_DIR * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
                const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
                if (MP1_FS + (size_t)dir + 4 > rom.size() || be32(rom, MP1_FS + dir) <= bobsled_file(SLOTS - 1,
                    BOBSLED_FILES - 1)) {
                    continue;
                }
                for (int i = 0; i < BOBSLED_FILES; i++) {
                    const uint32_t file = bobsled_file(stand_in, i);
                    riders.push_back({ dir, file, be32(rom, MP1_FS + dir + 4 + 4 * file) });
                    put_entry(rdram, dir, file, g.bobsled[stand_in][i] - (uint32_t)(MP1_FS + dir));
                }
                const uint32_t head = BOBSLED_HEADS + stand_in;
                if (g.bobsled_head != 0 && head < be32(rom, MP1_FS + dir)) {
                    riders.push_back({ dir, head, be32(rom, MP1_FS + dir + 4 + 4 * head) });
                    put_entry(rdram, dir, head, g.bobsled_head - (uint32_t)(MP1_FS + dir));
                }
                fprintf(stderr, "[combined] MP1's character %d rides Bobsled Run as %s\n", stand_in, g.name);
            }
        }

        // The meshes MP1's character `slot` holds Shy Guy Says' flags by, in it and on its rules page.
        void hold_flags(int slot, uint8_t right, uint8_t left) {
            const uint8_t row[4] = { 0, right, 0, left };
            for (const uint32_t table : { FLAG_HANDS, FLAG_HANDS_RULES }) {
                for (uint32_t i = 0; i < 4; i++) {
                    const uint32_t at = table + 4 * (uint32_t)slot + i;
                    mp1_rom_kept.writes(at);
                    rom_kept.push_back({ at, mp1_rom[at] });
                    mp1_rom[at] = row[i];
                }
            }
        }

        // In Shy Guy Says, MP1's character `stand_in` played by MP3's `character`: their source's flag hands.
        void dress_flags(uint8_t* rdram, int stand_in, int character) {
            for (const Guest& g : guests) {
                const int source = (int)(std::find(std::begin(SLOT_DIRS), std::end(SLOT_DIRS), g.source_dir)
                    - SLOT_DIRS);
                if (g.mp3_character != character || stand_in < 0 || stand_in >= SLOTS || source >= SLOTS
                    || mp1_rom == nullptr || FLAG_HANDS_RULES + sizeof(FLAG_HANDS_BYTES) > mp1_rom_size) {
                    continue;
                }
                const uint32_t dir = (uint32_t)MEM_W(FLAGS_DIR * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
                const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
                // The ROM's own, as another stand-in's may have been changed already and be this one's source.
                auto own_byte = [&](uint32_t at) {
                    const auto k = std::find_if(rom_kept.begin(), rom_kept.end(),
                        [&](const std::pair<uint32_t, uint8_t>& b) { return b.first == at; });
                    return k != rom_kept.end() ? k->second : mp1_rom[at];
                };
                auto own_entry = [&](uint32_t file) {
                    const auto r = std::find_if(riders.begin(), riders.end(),
                        [&](const Rider& x) { return x.dir == dir && x.file == file; });
                    return r != riders.end() ? r->entry : be32(rom, MP1_FS + dir + 4 + 4 * file);
                };
                bool same = true;
                for (uint32_t i = 0; i < sizeof(FLAG_HANDS_BYTES); i++) {
                    same = same && own_byte(FLAG_HANDS + i) == FLAG_HANDS_BYTES[i]
                        && own_byte(FLAG_HANDS_RULES + i) == FLAG_HANDS_BYTES[i];
                }
                if (!same || MP1_FS + (size_t)dir + 4 > rom.size()
                    || be32(rom, MP1_FS + dir) <= WHITE_FLAGS + SLOTS - 1) {
                    fprintf(stderr, "[combined] MP1's Shy Guy Says is not as expected: %s holds the flags of"
                        " character %d\n", g.name, stand_in);
                    continue;
                }
                for (const int first : { RED_FLAGS, WHITE_FLAGS }) {
                    const uint32_t file = (uint32_t)(first + stand_in);
                    const uint32_t made = g.flags[first == RED_FLAGS ? 0 : 1];
                    const uint32_t theirs = made != 0 ? made - (uint32_t)(MP1_FS + dir)
                        : own_entry((uint32_t)(first + source));
                    riders.push_back({ dir, file, own_entry(file) });
                    put_entry(rdram, dir, file, theirs);
                }
                hold_flags(stand_in, FLAG_HANDS_BYTES[4 * source + 1], FLAG_HANDS_BYTES[4 * source + 3]);
                fprintf(stderr, "[combined] MP1's character %d holds Shy Guy Says' flags as %s\n", stand_in, g.name);
            }
        }

        // In the party's end, MP1's character `stand_in` played by MP3's `character`: their own place in Bowser's cannon.
        void dress_cannon(int stand_in, int character) {
            const auto guest = std::find_if(std::begin(CANNON_GUESTS), std::end(CANNON_GUESTS),
                [&](const CannonGuest& g) { return g.mp3_character == character; });
            if (guest == std::end(CANNON_GUESTS) || stand_in < 0 || stand_in >= SLOTS || mp1_rom == nullptr
                || CANNON_TURNS + 4 * SLOTS > mp1_rom_size) {
                return;
            }
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            const CannonPlace& own = CANNON_OWN[stand_in];
            const CannonPlace& place = guest->place;
            const uint32_t row = CANNON_PLACES + 12 * (uint32_t)stand_in;
            const struct { uint32_t at; float own, theirs; } words[] = { { row, own.x, place.x },
                { row + 4, own.y, place.y }, { row + 8, own.z, place.z },
                { CANNON_TURNS + 4 * (uint32_t)stand_in, own.turn, place.turn } };
            for (const auto& w : words) {
                if (be32(rom, w.at) != std::bit_cast<uint32_t>(w.own)) {
                    fprintf(stderr, "[combined] MP1's Superstar scene is not as expected: character %d's place in"
                        " Bowser's cannon is left\n", stand_in);
                    return;
                }
            }
            for (const auto& w : words) {
                for (uint32_t i = 0; i < 4; i++) {
                    rom_kept.push_back({ w.at + i, mp1_rom[w.at + i] });
                }
                mp1_rom_kept.writes(w.at, 4);
                put_u32(&mp1_rom[w.at], std::bit_cast<uint32_t>(w.theirs));
            }
            fprintf(stderr, "[combined] MP1's character %d has MP3's character %d's place in Bowser's cannon\n",
                stand_in, character);
        }

        // MP1's character `stand_in` played by MP3's `character`, in a minigame with a file a character in `dir_number`
        // from `first`: the stand-in's is the guest's file `own` gives (an address in the ROM; 0 none), `what` for stderr.
        template <typename Own>
        void dress_file(uint8_t* rdram, int stand_in, int character, int dir_number, int first, Own own, const char* what) {
            for (const Guest& g : guests) {
                if (g.mp3_character != character || stand_in < 0 || stand_in >= SLOTS || mp1_rom == nullptr) {
                    continue;
                }
                const uint32_t theirs = own(g);
                if (theirs == 0) {
                    continue;
                }
                const uint32_t dir = (uint32_t)MEM_W(dir_number * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
                const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
                const uint32_t file = first + stand_in;
                if (MP1_FS + (size_t)dir + 4 > rom.size() || be32(rom, MP1_FS + dir) <= file) {
                    continue;
                }
                riders.push_back({ dir, file, be32(rom, MP1_FS + dir + 4 + 4 * file) });
                put_entry(rdram, dir, file, theirs - (uint32_t)(MP1_FS + dir));
                fprintf(stderr, "[combined] MP1's character %d's %s is %s's\n", stand_in, what, g.name);
            }
        }

        // MP1's character `stand_in` played by MP3's `character`, or an extra of `look` (-1 none): their colours on the balls
        // and boards (slot_pictures).
        void dress_pictures(uint8_t* rdram, int stand_in, int character, int look) {
            if (mp1_rom == nullptr) {
                return;
            }
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            slot_pictures::dress(slot_pictures::MP1, stand_in, character, look,
                [](uint32_t at, uint8_t value) {
                    mp1_rom_kept.writes(at);
                    rom_kept.push_back({ at, mp1_rom[at] });
                    mp1_rom[at] = value;
                },
                [&](int dir_number, int file, uint32_t entry) {
                    const uint32_t dir = (uint32_t)MEM_W(dir_number * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
                    const uint32_t was = be32(rom, MP1_FS + dir + 4 + 4 * file);
                    if (was != entry) { // another's in this minigame has done it
                        riders.push_back({ dir, (uint32_t)file, was });
                        put_entry(rdram, dir, (uint32_t)file, entry);
                    }
                });
        }

        // In Slot Car Derby, the size of a Party Extras' character's head on the car.
        void dress_slot_car_head(int slot, int look) {
            if (slot < 0 || slot >= SLOTS || mp1_rom == nullptr) {
                return;
            }
            extra_pieces::slot_car_heads({ mp1_rom, mp1_rom_size }, extra_pieces::MP1_SLOT_CAR_HEADS, slot, look,
                [](uint32_t at, uint32_t word) {
                    for (uint32_t i = 0; i < 4; i++) {
                        rom_kept.push_back({ at + i, mp1_rom[at + i] });
                    }
                    mp1_rom_kept.writes(at, 4);
                    put_u32(&mp1_rom[at], word);
                });
        }

        // In Crane Game, their doll in the machine.
        void dress_doll(uint8_t* rdram, int stand_in, int character) {
            dress_file(rdram, stand_in, character, DOLL_DIR, DOLL, [](const Guest& g) { return g.doll; },
                "Crane Game doll");
        }

        // In Mario Bandstand, their face by the staff or in the conductor's box.
        void dress_staff_face(uint8_t* rdram, int stand_in, int character) {
            dress_file(rdram, stand_in, character, STAFF_DIR, STAFF_FACE, [](const Guest& g) { return g.staff; },
                "Mario Bandstand face");
        }

        // In Handcar Havoc, their head on the bar.
        void dress_handcar_head(uint8_t* rdram, int stand_in, int character) {
            dress_file(rdram, stand_in, character, HANDCAR_DIR, HANDCAR_HEAD, [](const Guest& g) { return g.staff; },
                "Handcar Havoc head");
        }

        // In Slot Car Derby, their car.
        void dress_slot_car(uint8_t* rdram, int stand_in, int character) {
            dress_file(rdram, stand_in, character, SLOT_CAR_DIR, SLOT_CAR, [](const Guest& g) { return g.slot_car; },
                "Slot Car Derby car");
        }

        // Their motions among the shared ones, whatever is played: only the player's own model takes them.
        void dress_shared_motions(uint8_t* rdram, int stand_in, int character) {
            for (size_t i = 0; i < std::size(SHARED_MOTIONS); i++) {
                dress_file(rdram, stand_in, character, FACE_DIR, SHARED_MOTIONS[i],
                    [&](const Guest& g) { return g.dirs[stand_in] == 0 ? 0 : g.shared[i]; },
                    i == 0 ? "jump at the dice" : "pose at the Star");
            }
        }

        // In Bowl Over, their pin.
        void dress_pin(uint8_t* rdram, int stand_in, int character) {
            dress_file(rdram, stand_in, character, PIN_DIR, PIN, [&](const Guest& g) { return g.pins[stand_in]; },
                "Bowl Over pin");
        }

        // In Grab Bag, Peach's and Daisy's sacks behind their dress and hair (append_bags), whatever slot they are in.
        void dress_bag(uint8_t* rdram, int slot, int character) {
            const uint32_t dir = (uint32_t)MEM_W(BAG_DIR * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            if ((character != 2 && character != 7) || slot < 0 || slot >= SLOTS || bags[0] == 0 || bags[1] == 0
                || mp1_rom == nullptr || MP1_FS + (size_t)dir + 4 > rom.size()
                || be32(rom, MP1_FS + dir) < (uint32_t)(2 * SLOTS)) {
                return;
            }
            for (int size = 0; size < 2; size++) {
                const uint32_t file = (uint32_t)(2 * slot + size);
                riders.push_back({ dir, file, be32(rom, MP1_FS + dir + 4 + 4 * file) });
                put_entry(rdram, dir, file, bags[size] - (uint32_t)(MP1_FS + dir));
            }
        }

        // MP1's character `slot`'s dir the one at `guest`, `name`'s, at MP3's scale.
        void dress_dir(uint8_t* rdram, int slot, uint32_t guest, const char* name) {
            const gpr row = CHARACTER_TABLE + slot * ROW_SIZE;
            const int dir = (int)((uint32_t)MEM_W(DIR, row) >> 16);
            const gpr table = (gpr)(int32_t)MEM_W(0, FS_DIRS);
            const uint32_t entry = (uint32_t)MEM_W(dir * 4, table);
            dressed.push_back({ dir, entry, guest, (uint32_t)MEM_W(SCALE, row), row });
            MEM_W(dir * 4, table) = guest;
            MEM_W(SCALE, row) = guest_dirs::ONE;
            move_file_table(rdram, entry, guest);
            fprintf(stderr, "[combined] MP1's character %d (dir %d) is %s for this minigame\n", slot, dir, name);
        }

        // MP1's character `slot`'s status box face and pot sign these (append_faces); 0 leaves its own.
        void dress_face(uint8_t* rdram, int slot, uint32_t face, uint32_t sign) {
            for (const auto& [at, theirs] : { std::pair<gpr, uint32_t>{ FACES + 4 * slot, face },
                { MODELS + (SIGN_MODEL + slot) * MODEL_ROW, sign } }) {
                if (theirs != 0) {
                    faces.push_back({ at, (uint32_t)MEM_W(0, at) });
                    MEM_W(0, at) = (int32_t)theirs;
                }
            }
        }

        // MP1's character `slot`'s Chance Time icon the `which`th of `icons`.
        void dress_icon(uint8_t* rdram, int slot, int which) {
            if (icon_dir == 0 || mp1_rom == nullptr || icons[which].empty()) {
                return;
            }
            mp1_rom_kept.writes(icon_at[slot], chance_icons::SIZE * chance_icons::SIZE);
            std::copy(icons[which].begin(), icons[which].end(), mp1_rom + icon_at[slot]);
            const gpr table = (gpr)(int32_t)MEM_W(0, FS_DIRS);
            if (icon_entry == 0) {
                icon_entry = (uint32_t)MEM_W(ICON_DIR * 4, table);
                MEM_W(ICON_DIR * 4, table) = (int32_t)icon_dir;
                move_file_table(rdram, icon_entry, icon_dir);
            }
        }

        // MP1's character `slot` played by Party Extras' `look`, -1 none: its dir, its own files of the minigames'
        // (append_extra_files), and in a board scene (`scene`) its face, sign and icon as dress has the guests'. After
        // all of a stand-in's, whose the rest stay.
        void dress_extra(uint8_t* rdram, int slot, int look, bool scene) {
            if (slot < 0 || slot >= SLOTS || look < 0 || look >= extra_guests::LOOKS || extra_dirs[look][slot] == 0) {
                return;
            }
            dress_dir(rdram, slot, extra_dirs[look][slot], extra_guests::name(look));
            if (scene) {
                dress_face(rdram, slot, extra_faces[look], extra_signs[look]);
                dress_icon(rdram, slot, chance_icons::EXTRA + look);
            }
            if (mp1_rom == nullptr) {
                return;
            }
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            bool flags = false;
            for (const ExtraFile& f : extra_files) {
                const uint32_t dir = (uint32_t)MEM_W(f.dir * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
                if (f.look != look || f.slot != slot || MP1_FS + (size_t)dir + 4 > rom.size()
                    || be32(rom, MP1_FS + dir) <= f.file) {
                    continue;
                }
                riders.push_back({ dir, f.file, be32(rom, MP1_FS + dir + 4 + 4 * f.file) });
                put_entry(rdram, dir, f.file, f.at - (uint32_t)(MP1_FS + dir));
                flags = flags || f.dir == FLAGS_DIR;
            }
            if (flags) {
                hold_flags(slot, (uint8_t)extra_guests::hand_number(look, true), (uint8_t)extra_guests::hand_number(look, false));
            }
        }

        // In Mario Bandstand, what its player of `group`, MP1's character `slot`, has in the left hand in that of the one who
        // plays it, MP3's `character` and Party Extras' `look` (-1 none) (append_extra_files).
        void dress_held(uint8_t* rdram, int group, int slot, int character, int look) {
            int holder = -1;
            for (const Guest& g : guests) {
                if (g.mp3_character == character && slot >= 0 && slot < SLOTS && g.dirs[slot] != 0) {
                    holder = extra_guests::BODIES + (int)(&g - guests);
                }
            }
            if (look >= 0 && look < extra_guests::LOOKS) {
                holder = extra_guests::body_of(look);
            }
            const uint32_t dir = (uint32_t)MEM_W(STAFF_DIR * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            if (holder < 0 || mp1_rom == nullptr || MP1_FS + (size_t)dir + 4 > rom.size()) {
                return;
            }
            for (size_t i = 0; i < std::size(HELD); i++) {
                const uint32_t file = HELD[i].file, at = held_files[holder][i];
                if (HELD[i].group != group || at == 0 || be32(rom, MP1_FS + dir) <= file) {
                    continue;
                }
                riders.push_back({ dir, file, be32(rom, MP1_FS + dir + 4 + 4 * file) });
                put_entry(rdram, dir, file, at - (uint32_t)(MP1_FS + dir));
                fprintf(stderr, "[combined] MP1's Mario Bandstand's file 0x%X is in %s's hand\n", file,
                    look >= 0 ? extra_guests::name(look) : guests[holder - extra_guests::BODIES].name);
            }
        }

        // What dress_held put in, back as it was.
        void undress_held(uint8_t* rdram) {
            const uint32_t dir = (uint32_t)MEM_W(STAFF_DIR * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
            const auto held = [&](const Rider& r) {
                return r.dir == dir && std::any_of(std::begin(HELD), std::end(HELD), [&](const Held& h) { return h.file == r.file; });
            };
            for (const Rider& r : riders) {
                if (held(r)) {
                    put_entry(rdram, r.dir, r.file, r.entry);
                }
            }
            std::erase_if(riders, held);
        }

        // In Treasure Divers, MP1's character `slot` played by MP3's `character`, and as Party Extras' `look` (-1 none):
        // the chest where the one whose movements they have holds it, which for every extra is Mario.
        void dress_chest(int slot, int character, int look) {
            if (slot < 0 || slot >= SLOTS || mp1_rom == nullptr || CHEST_PLACES + sizeof(CHESTS) > mp1_rom_size) {
                return;
            }
            int source = slot;
            for (const Guest& g : guests) {
                if (g.mp3_character == character && g.dirs[slot] != 0) {
                    source = (int)(std::find(std::begin(SLOT_DIRS), std::end(SLOT_DIRS), g.source_dir) - SLOT_DIRS);
                }
            }
            if (look >= 0 && look < extra_guests::LOOKS && extra_dirs[look][slot] != 0) {
                source = 0;
            }
            if (source >= SLOTS || std::equal(std::begin(CHESTS[source]), std::end(CHESTS[source]), CHESTS[slot])) {
                return;
            }
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            const uint32_t row = CHEST_PLACES + 12 * (uint32_t)slot;
            for (uint32_t i = 0; i < 3; i++) {
                if (be32(rom, row + 4 * i) != std::bit_cast<uint32_t>(CHESTS[slot][i])) {
                    fprintf(stderr, "[combined] MP1's Treasure Divers is not as expected: character %d's place for a"
                        " chest is left\n", slot);
                    return;
                }
            }
            for (uint32_t i = 0; i < 12; i++) {
                rom_kept.push_back({ row + i, mp1_rom[row + i] });
            }
            mp1_rom_kept.writes(row, 12);
            for (uint32_t i = 0; i < 3; i++) {
                put_u32(&mp1_rom[row + 4 * i], std::bit_cast<uint32_t>(CHESTS[source][i]));
            }
            fprintf(stderr, "[combined] MP1's character %d carries Treasure Divers' chests as character %d\n", slot,
                source);
        }

        // MP1's character `stand_in` played by MP3's `character`: its models, and in a board scene (`scene`) its face,
        // which only those scenes' status boxes read by its file number (a minigame's own tables of the faces are left
        // the stand-in's), and its pot sign (Peach's Birthday Cake's robbing).
        void dress(uint8_t* rdram, int stand_in, int character, bool scene) {
            for (const Guest& g : guests) {
                if (g.mp3_character != character || stand_in < 0 || stand_in >= SLOTS) {
                    continue;
                }
                if (scene) {
                    dress_face(rdram, stand_in, g.face, g.sign);
                }
                if (scene) {
                    dress_icon(rdram, stand_in, (int)(&g - guests));
                }
                if (g.dirs[stand_in] == 0) {
                    continue;
                }
                dress_dir(rdram, stand_in, g.dirs[stand_in], g.name);
            }
        }

        // MP1's character `slot`, played by MP3's `character` (its own, or a guest, dressed already), in costume
        // `costume` (party_costumes): the models of its dir, a guest's own one there.
        void dress_costume(uint8_t* rdram, int slot, int character, int costume) {
            if (slot < 0 || slot >= SLOTS || costume < 0 || costume >= party_costumes::COSTUMES || mp1_rom == nullptr
                || player_extras()[character] >= 0) { // theirs are none
                return;
            }
            const uint32_t* made = costumes[slot];
            for (const Guest& g : guests) {
                if (g.mp3_character == character && g.dirs[slot] != 0) {
                    made = g.costumes[slot];
                }
            }
            const uint32_t low = made[2 * costume], high = made[2 * costume + 1];
            const uint32_t dir = (uint32_t)MEM_W(SLOT_DIRS[slot] * 4, (gpr)(int32_t)MEM_W(0, FS_DIRS));
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            if (low == 0 || high == 0 || MP1_FS + (size_t)dir + 4 > rom.size() || be32(rom, MP1_FS + dir) != DIR_FILES) {
                return;
            }
            for (const auto& [file, at] : { std::pair<uint32_t, uint32_t>{ HIGH, high }, { LOW, low } }) {
                riders.push_back({ dir, file, be32(rom, MP1_FS + dir + 4 + 4 * file), true });
                put_entry(rdram, dir, file, at - (uint32_t)(MP1_FS + dir));
            }
        }

        // The files put in the dirs, back as they were: all of them, or the costumes' alone.
        void undress_files(uint8_t* rdram, bool costumes_only = false) {
            for (auto r = riders.rbegin(); r != riders.rend(); ++r) {
                if (r->costume || !costumes_only) {
                    put_entry(rdram, r->dir, r->file, r->entry);
                }
            }
            std::erase_if(riders, [&](const Rider& r) { return r.costume || !costumes_only; });
        }

        bool in_costume() {
            return std::any_of(riders.begin(), riders.end(), [](const Rider& r) { return r.costume; });
        }

        void undress(uint8_t* rdram) {
            const gpr table = (gpr)(int32_t)MEM_W(0, FS_DIRS);
            for (auto d = dressed.rbegin(); d != dressed.rend(); ++d) {
                MEM_W(d->dir * 4, table) = d->entry;
                MEM_W(SCALE, d->row) = d->scale;
                move_file_table(rdram, d->guest, d->entry);
            }
            dressed.clear();
            undress_files(rdram);
            for (auto k = rom_kept.rbegin(); k != rom_kept.rend(); ++k) {
                mp1_rom_kept.writes(k->first);
                mp1_rom[k->first] = k->second;
            }
            rom_kept.clear();
            for (auto f = faces.rbegin(); f != faces.rend(); ++f) {
                MEM_W(0, f->at) = (int32_t)f->entry;
            }
            faces.clear();
            if (icon_entry != 0) {
                MEM_W(ICON_DIR * 4, table) = (int32_t)icon_entry;
                move_file_table(rdram, icon_dir, icon_entry);
                for (int i = 0; i < chance_icons::FRAMES; i++) {
                    mp1_rom_kept.writes(icon_at[i], chance_icons::SIZE * chance_icons::SIZE);
                    std::copy_n(icon_frames.begin() + i * chance_icons::SIZE * chance_icons::SIZE,
                        chance_icons::SIZE * chance_icons::SIZE, mp1_rom + icon_at[i]);
                }
                icon_entry = 0;
            }
        }
    }

    // Daisy's and Waluigi's voices in MP1's minigames, MP3's as in MP2's (guest_voices). MP1's sound effects are no
    // ALBank: a sound is an entry of an FX table ('T3', ROM 0x01832AE0, 8 bytes an ID: its pan and volume, an index of
    // an array of libaudio ALSounds, and a sample rate), and the array (the "blob") is read whole into the audio heap
    // by its descriptor, after the table's entries, its envelopes', wave tables', books' and loops' offsets in it made
    // pointers there. A wave's samples stay in the ROM, read as they play, from the wave table's base, an offset from
    // the descriptor's tbl. So MP1's ROM as it is loaded has MP3's waves of the lines in it: their samples after the
    // ROM, and a new blob after them, the old one's sounds, one for each MP3 wave, then the rest of the old one moved
    // down to make room, with the descriptor pointing at it. A stand-in's lines (an ID each, Mario's + its character)
    // point at the new sounds while it plays: MP1's frames (frame_hook) write them in the FX table, in the audio heap,
    // whenever they are the loaded table's own, and the minigame's end puts them back (undress). MP1 has two such
    // tables, the main one and the title's set's, which the Superstar's scene plays from too: each grown the same.
    // Party Extras' characters' lines are theirs as in MP2 (guest_voices::says), a wave they say at two pitches two
    // sounds, as a sound's envelope lasts as long as its wave does at its rate.
    namespace mp1_voices {
        using guest_voices::be32;
        using guest_voices::put_be32;
        using guest_voices::align;
        // An FX table: 'T3', its count, its entries, then its descriptor: sounds, blob, blob size, tbl (offsets from fx).
        // room: how much more of the audio heap its blob may take. The sound system's start stops at the first block that
        // does not fit, and MP1 then waits for its sounds forever, on a white screen. The main set with
        // MP1's own blob leaves 0x3C60 bytes before the start's last two blocks, which take 0x2570 and 0xA0. The title's
        // set leaves over 0x30000.
        struct Table {
            uint32_t fx, count, room;
            constexpr uint32_t desc() const { return fx + 8 + 8 * count; }
            constexpr uint32_t header() const { return 0x54330000u | count; }
        };
        // The main one, and the title's set's (mp1::SOUND_SET 1), which the Superstar's scene plays from too.
        constexpr int MAIN = 0, TITLE = 1;
        constexpr Table tables[] = { { 0x01832AE0, 0x4AE, 0x1650 }, { 0x01BB8460, 0xA5, 0x4000 } };
        constexpr uint32_t SOUND_SIZE = 16, ENVELOPE_SIZE = 16, WAVE_TABLE_SIZE = 0x18;
        constexpr uint32_t OUTPUT_RATE = 32000; // MP1's audio's (0x800C18A8)
        constexpr uint32_t RELEASE = 3;         // an envelope's fade for one of a script's (grow)
        constexpr gpr FX_TABLE = addr(0x800CEA90); // the FX table in the audio heap (func_8000D65C)
        using guest_voices::WALUIGI;
        using guest_voices::EXTRA;
        using guest_voices::SPEAKERS;
        using guest_voices::says;

        // MP1's voice lines (Mario's ID of each; Luigi's to DK's after it, the ID before Mario's another take), the
        // same recordings as MP2's lines (guest_voices), and so MP3's line for each as MP2's has it. Mario's is the
        // FX ID a minigame plays for character + base + 1 (Slot Machine 0x44A, Ground Pound and Ghost Guess 0x45F).
        // Then the sounds of a player's body, MP2's samples too: its row of them (0x800B89A4), in the order of MP2's
        // and MP3's. Last the Superstar's cheer, 0x99 +
        // character in the title's set's table (its scene, overlay 0x41, has that set: func_800F67EC, by func_80060468;
        // the main table's 0x99 to 0x9E are other sounds, no one's voice), and MP3's winner's line for it, the one
        // MP3's own "YOU ARE THE WINNER" plays (boardresult's HuAudFXPlay of 0x27E + character).
        struct Line { int table; uint16_t mp1, mp3; };
        constexpr Line lines[] = { { MAIN, 0x443, 0x262 }, { MAIN, 0x44A, 0x26B }, { MAIN, 0x451, 0x2BD },
            { MAIN, 0x458, 0x27D }, { MAIN, 0x45F, 0x286 }, { MAIN, 0x113, 0x01F }, { MAIN, 0x11A, 0x028 },
            { MAIN, 0x121, 0x043 }, { MAIN, 0x128, 0x03A }, { MAIN, 0x12F, 0x031 }, { MAIN, 0x136, 0x04C },
            { MAIN, 0x13D, 0x055 }, { MAIN, 0x148, 0x05E }, { MAIN, 0x14F, 0x067 }, { TITLE, 0x099, 0x27D } };

        std::vector<guest_voices::Wave> waves;
        // MP3's waves' sounds in a table's blob once grown (append): its index, the rate that plays it at MP3's rate and
        // pitch (MP1's entries have a rate alone), and MP3's volume.
        struct Sound { int table; mp3_extra::Voice voice; uint16_t index; uint32_t rate; uint8_t volume; };
        std::vector<Sound> sounds;

        // On MP3's thread, its ROM in place: guest_voices's waves, which MP2's bank has had already.
        void take_mp3_waves() {
            std::vector<guest_voices::Wave> kept = std::move(guest_voices::waves);
            guest_voices::take_mp3_waves();
            waves = std::move(guest_voices::waves);
            guest_voices::waves = std::move(kept);
        }

        // One table's blob grown with the waves its lines play.
        void grow(std::vector<uint8_t>& rom, int which) {
            const uint32_t FX = tables[which].fx, DESC = tables[which].desc();
            struct Its { const guest_voices::Wave* wave; mp3_extra::Voice voice; };
            std::vector<Its> its;
            for (const Line& line : lines) {
                for (int who = WALUIGI; line.table == which && who < SPEAKERS; who++) {
                    const mp3_extra::Voice voice = says(line.mp3, who);
                    const auto w = std::find_if(waves.begin(), waves.end(),
                        [&](const guest_voices::Wave& w) { return w.mp3_sound == voice.id; });
                    if (w != waves.end() && std::none_of(its.begin(), its.end(), [&](const Its& i) {
                            return i.voice.id == voice.id && i.voice.pitch == voice.pitch;
                        })) {
                        its.push_back({ &*w, voice });
                    }
                }
            }
            if (rom.size() < DESC + 0x24 || be32(rom, FX) != tables[which].header()) {
                fprintf(stderr, "[combined] MP1's FX table 0x%X not found (a ROM not the US one?): its stand-ins keep their"
                    " voices\n", FX);
                return;
            }
            const uint32_t nsounds = be32(rom, DESC), blob = FX + be32(rom, DESC + 4), blob_size = be32(rom, DESC + 8);
            const uint32_t tbl = FX + be32(rom, DESC + 12);
            if ((uint64_t)blob + blob_size > rom.size() || SOUND_SIZE * nsounds > blob_size) {
                fprintf(stderr, "[combined] MP1's sounds are not as expected: its stand-ins keep their voices\n");
                return;
            }

            // The blob: MP1's sounds, MP3's after them, then everything after the sounds one sound further for each,
            // and MP3's waves' envelopes, books, loops and wave tables after it all.
            const uint32_t shift = SOUND_SIZE * (uint32_t)its.size();
            std::vector<uint8_t> table(rom.begin() + blob, rom.begin() + blob + SOUND_SIZE * nsounds);
            table.resize(table.size() + shift);
            table.insert(table.end(), rom.begin() + blob + SOUND_SIZE * nsounds, rom.begin() + blob + blob_size);
            std::vector<uint32_t> wave_tables;
            for (uint32_t i = 0; i < nsounds; i++) {
                const uint32_t at = SOUND_SIZE * i;
                const uint32_t envelope = be32(table, at), wave_table = be32(table, at + 8);
                if (envelope < SOUND_SIZE * nsounds || wave_table < SOUND_SIZE * nsounds || table[at + 0xE] != 0) {
                    fprintf(stderr, "[combined] MP1's sound %u is not as expected: its stand-ins keep their voices\n", i);
                    return;
                }
                put_be32(table, at, envelope + shift);
                put_be32(table, at + 8, wave_table + shift);
                if (std::find(wave_tables.begin(), wave_tables.end(), wave_table) == wave_tables.end()) {
                    wave_tables.push_back(wave_table);
                }
            }
            for (uint32_t wave_table : wave_tables) {
                const size_t at = wave_table + shift;
                if (const uint32_t loop = be32(table, at + 0x0C); loop != 0) {
                    put_be32(table, at + 0x0C, loop + shift);
                }
                if (const uint32_t book = be32(table, at + 0x10); book != 0) {
                    put_be32(table, at + 0x10, book + shift);
                }
            }
            align(rom, 16);
            const size_t sample_at = rom.size(), first_sound = sounds.size();
            // Each one's wave table, one for all that play the same wave: a voice line at two pitches, and most of the
            // sounds of a body, which MP3 has as one sample at several rates.
            std::vector<uint32_t> its_tables;
            for (size_t k = 0; k < its.size(); k++) {
                const guest_voices::Wave& w = *its[k].wave;
                const uint32_t rate = (uint32_t)std::lround(
                    (w.rate != 0 ? w.rate : 32000) * mp::same_math::pow(2.0, (w.pitch + its[k].voice.pitch) / 1200.0));
                // As MP1's own: full volume from 100 us in to the wave's end (ADPCM, 16 samples in 9 bytes), or to
                // where MP3's script begins to fade it or ends its note, then the fade. An envelope's times are the
                // wave's at the 32000 Hz MP1 plays at: MP1 divides them by the sound's rate over it. Its fade falls by
                // the same dB all the way to its end, 90 of them, where MP3's steps are of a volume that counts as its
                // square: a fade RELEASE times as long is within 3 dB of MP3's for three quarters of it and 30 dB down at
                // its end.
                align(table, 16);
                const uint32_t envelope = (uint32_t)table.size();
                table.resize(table.size() + ENVELOPE_SIZE);
                const guest_voices::Times ending = guest_voices::times(w.ending, w.volume);
                const auto ticks = [&](uint32_t n) { return (uint64_t)n * 1000000 / 60 * rate / OUTPUT_RATE; };
                uint64_t full = (uint64_t)w.samples.size() / 9 * 16 * 1000000 / OUTPUT_RATE;
                if (ending.hold + ending.fade != 0) {
                    full = std::min(full, ticks(ending.hold));
                }
                put_be32(table, envelope, 100);
                put_be32(table, envelope + 4, (uint32_t)full);
                put_be32(table, envelope + 8, (uint32_t)std::max<uint64_t>(100, RELEASE * ticks(ending.fade)));
                table[envelope + 12] = 0x7F;
                table[envelope + 13] = 0x7F;
                const auto same = std::find_if(its.begin(), its.begin() + k, [&](const Its& i) {
                    return i.wave->type == w.type && i.wave->samples == w.samples && i.wave->book == w.book
                        && i.wave->loop == w.loop;
                });
                uint32_t wave_table = 0;
                if (same != its.begin() + k) {
                    wave_table = its_tables[same - its.begin()];
                }
                else {
                    align(rom, 16);
                    const uint32_t base = (uint32_t)(rom.size() - tbl);
                    rom.insert(rom.end(), w.samples.begin(), w.samples.end());
                    const uint32_t book = (uint32_t)table.size();
                    table.insert(table.end(), w.book.begin(), w.book.end());
                    align(table, 8);
                    uint32_t loop = 0;
                    if (!w.loop.empty()) {
                        loop = (uint32_t)table.size();
                        table.insert(table.end(), w.loop.begin(), w.loop.end());
                    }
                    wave_table = (uint32_t)table.size();
                    table.resize(table.size() + WAVE_TABLE_SIZE);
                    put_be32(table, wave_table, base);
                    put_be32(table, wave_table + 4, (uint32_t)w.samples.size());
                    table[wave_table + 8] = (uint8_t)(w.type >> 24);
                    put_be32(table, wave_table + 0x0C, loop);
                    put_be32(table, wave_table + 0x10, book);
                }
                its_tables.push_back(wave_table);
                const uint32_t sound = SOUND_SIZE * (nsounds + (uint32_t)k);
                put_be32(table, sound, envelope);
                put_be32(table, sound + 8, wave_table);
                table[sound + 0xC] = 0x40; // centre
                table[sound + 0xD] = 0x7F;
                sounds.push_back({ which, its[k].voice, (uint16_t)(nsounds + k), rate, w.volume });
            }
            align(table, 16);
            if (table.size() - blob_size > tables[which].room) {
                fprintf(stderr, "[combined] MP1's sounds (its %s FX table) would take 0x%zX bytes more of its audio heap,"
                    " which has 0x%X: its stand-ins keep their voices\n", which == MAIN ? "main" : "title's",
                    table.size() - blob_size, tables[which].room);
                sounds.resize(first_sound);
                rom.resize(sample_at);
                return;
            }
            align(rom, 16);
            const size_t blob_at = rom.size();
            rom.insert(rom.end(), table.begin(), table.end());
            put_be32(rom, DESC, nsounds + (uint32_t)its.size());
            put_be32(rom, DESC + 4, (uint32_t)(blob_at - FX));
            put_be32(rom, DESC + 8, (uint32_t)table.size());
            fprintf(stderr, "[combined] MP1's sounds (its %s FX table): %zu of MP3's waves in, at ROM 0x%zX, 0x%zX bytes"
                " (its blob 0x%zX bytes more)\n", which == MAIN ? "main" : "title's", its.size(), sample_at,
                rom.size() - sample_at, table.size() - blob_size);
        }

        void append(std::vector<uint8_t>& rom) {
            sounds.clear();
            if (waves.empty()) {
                return;
            }
            grow(rom, MAIN);
            grow(rom, TITLE);
            waves.clear();
        }

        // The IDs a stand-in's lines are while it plays: its own entry, and the one of the character's sound.
        struct Pointed { int table; uint16_t id; uint8_t own[8], ours[8]; };
        std::vector<Pointed> pointed;

        // `extra`: the extra character the player is, its lines before its character's, or -1.
        void dress(int slot, int character, int extra) {
            if (mp1_rom == nullptr || mp1_rom_size < tables[TITLE].desc()) {
                return;
            }
            for (const Line& line : lines) {
                mp3_extra::Voice voice = extra < 0 ? mp3_extra::Voice{ 0, 0 } : says(line.mp3, EXTRA + extra);
                if (voice.id == 0) {
                    voice = says(line.mp3, character); // none of sounds, for a character MP1 has
                }
                const auto s = std::find_if(sounds.begin(), sounds.end(), [&](const Sound& s) {
                    return s.table == line.table && s.voice.id == voice.id && s.voice.pitch == voice.pitch;
                });
                if (s == sounds.end()) {
                    continue;
                }
                Pointed p{};
                p.table = line.table;
                p.id = (uint16_t)(line.mp1 + slot);
                std::memcpy(p.own, mp1_rom + tables[p.table].fx + 4 + 8 * p.id, 8);
                // Its own pan and volume, if it plays a sound, not a script; else MP1's voices', and for a sound of the
                // body MP3's volume. The two after them are its own either way: the last is its priority (the high
                // half) and the one channel it plays on (the low half, 0 any). MP1 looks at that channel, before it
                // adds the player's step to it, and starts nothing while a higher priority plays there. A cry that is a
                // script (0x45F's) got the body's there, 0x51, in place of its 0x62, and Grab Bag's own sound of a grab,
                // 0x81, kept every one of them from starting (#782).
                const bool body = line.table == MAIN && line.mp1 < 0x443;
                const bool script = (p.own[0] & 0x80) != 0;
                p.ours[0] = script ? 0x40 : p.own[0];
                p.ours[1] = !script ? p.own[1] : body ? s->volume : 0x60;
                p.ours[2] = p.own[2];
                p.ours[3] = p.own[3];
                p.ours[4] = (uint8_t)(0x80 | s->index >> 8); // bit 15 as MP1's voices have it
                p.ours[5] = (uint8_t)s->index;
                p.ours[6] = (uint8_t)(s->rate >> 8);
                p.ours[7] = (uint8_t)s->rate;
                pointed.push_back(p);
            }
        }

        // The FX table in the audio heap when it is one of tables (which: the one), else 0.
        uint32_t loaded_table(uint8_t* rdram, int& which) {
            const uint32_t table = (uint32_t)MEM_W(0, FX_TABLE);
            if (table < 0x80000400u || table >= 0x80800000u - 4 || (table & 3) != 0) {
                return 0;
            }
            const uint32_t header = (uint32_t)MEM_W(0, addr(table));
            for (which = 0; which < (int)std::size(tables); which++) {
                if (header == tables[which].header() && table < 0x80800000u - (4 + 8 * tables[which].count)) {
                    return table;
                }
            }
            return 0;
        }

        bool entry_is(uint8_t* rdram, uint32_t table, uint16_t id, const uint8_t (&bytes)[8]) {
            for (int i = 0; i < 8; i++) {
                if ((uint8_t)MEM_B(4 + 8 * id + i, addr(table)) != bytes[i]) {
                    return false;
                }
            }
            return true;
        }
        void put_entry(uint8_t* rdram, uint32_t table, uint16_t id, const uint8_t (&bytes)[8]) {
            for (int i = 0; i < 8; i++) {
                MEM_B(4 + 8 * id + i, addr(table)) = bytes[i];
            }
        }

        // On MP1's thread (its frames): the stand-ins' lines pointed at their characters' sounds.
        void apply(uint8_t* rdram) {
            if (pointed.empty()) {
                return;
            }
            int which = 0;
            const uint32_t table = loaded_table(rdram, which);
            if (table == 0) {
                return;
            }
            int n = 0;
            for (const Pointed& p : pointed) {
                if (p.table == which && entry_is(rdram, table, p.id, p.own)) {
                    put_entry(rdram, table, p.id, p.ours);
                    n++;
                }
            }
            if (n != 0) {
                fprintf(stderr, "[combined] MP1's %s FX table (at 0x%08X): %d voice lines of the stand-ins' players\n",
                    which == MAIN ? "main" : "title's", table, n);
            }
        }

        void undress(uint8_t* rdram) {
            int which = 0;
            const uint32_t table = loaded_table(rdram, which);
            for (const Pointed& p : pointed) {
                if (table != 0 && p.table == which && entry_is(rdram, table, p.id, p.ours)) {
                    put_entry(rdram, table, p.id, p.own);
                }
            }
            pointed.clear();
        }
    }
#endif

    // Slot 1's game, registered on its first switch, on its own start thread, with slot 1's tables in place.
    void register_mp2(uint8_t* rdram) {
        (void)rdram;
        mp2_register_overlays();
        mp2_register_patches();
        recomp::rsp::set_callbacks({ .get_rsp_microcode = mp2_get_rsp_microcode });

        // The one the launcher stored (src/roms.h), or a message box naming the game when it is not there.
        std::vector<uint8_t> rom = combined_roms::read_guest_or_quit(combined_roms::MP2);
        add_name_pictures(rom);
        guest_voices::append(rom); // grows the ROM: its pointer is taken after
        guest_dirs::append_dirs(rom);
        guest_dirs::append_extra_dirs(rom);
        guest_dirs::append_panels(rom);
        guest_files::append(rom);
        chance_icons::append(rom);
        shell_icons::append(rom);
        slot_pictures::append(rom, slot_pictures::MP2, mp2::FS);
        extra_files::append(rom);
        toad_bandstand::append(rom);
        party_costumes::append_mp2(rom);
        rom.shrink_to_fit(); // as combined_boards_map_roms does
        mp2_rom = rom.data();
        mp2_rom_size = rom.size();
        recomp::set_rom_contents(std::move(rom));
    }

    // The sound queue across a switch of games. The first buffer the game switched to queues seldom starts where the
    // last one queued ended (each game's sound is its own), and that step is heard as a pop: on the wipes into and out
    // of MP1's board scenes. So the first samples after a switch are eased from where the last buffer ended to their
    // own, over a few milliseconds: the step goes, the sound stays. The seam after that first buffer is eased the same
    // way (apply).
    //
    // The game switched to is also silent for its first buffers (settle). A game parks in the middle of its sound: the
    // buffer it made last waits to be queued, its voices are still fading out after their stop, and its reverb holds
    // the echo of all of it. Back seconds or minutes later, that end of a sound long over was heard: a blip and its
    // echo as a minigame's rules came up, and MP3's song for 50 ms after a scene that had played its own (Bowser's),
    // until its board got to stopping it (Trinity #333). So its own sound is dropped until its voices are quiet, its
    // reverb emptied meanwhile, and then comes back over a few milliseconds. No game starts a sound that soon after a
    // switch. What mp3_music mixes in is made for now, and stays. MP3 back from an MP1 scene that its song played on
    // under isn't settled: that sound never stopped (mp3_music::leave).
    //
    // COMBINED_AUDIO_TRACE prints each join, the level of the game's first buffers, and mp3_music's changes, timed by the
    // sound queued so far: the sound's own clock, which a recording of it keeps.
    namespace sound_join {
        constexpr double EASE_SECONDS = 0.01;
        constexpr int SETTLE_BUFFERS = 6; // a buffer a retrace: 100 ms
        const bool tracing = std::getenv("COMBINED_AUDIO_TRACE") != nullptr;
        double queued_seconds = 0; // the sound queued before the buffer being queued
        int last_slot = -1;
        int seams_left = 0;        // the seams still to ease after a switch
        float last[2]{};
        int own_slot = -1;         // the game whose own buffer was last queued, and its buffers still to drop
        int settling = 0;
        int buffers = 0;           // that game's buffers since the switch to it

        // Each game's reverb: its synthesizer's (libaudio's alGlobals, which points at it) auxiliary bus's effect's
        // delay line, 16-bit samples.
        constexpr gpr AL_GLOBALS[ultramodern::slots::max_slots] = { addr(0x800A2D40), addr(0x800CDE50), addr(0x800C64D0) };

        void empty_reverb(uint8_t* rdram, int slot) {
            const auto in_ram = [](uint32_t at, uint32_t size) {
                return at >= 0x80000000u && (at & 3) == 0 && at < 0x80800000u && size <= 0x80800000u - at;
            };
            const uint32_t synth = MEM_W(0, AL_GLOBALS[slot]);
            if (!in_ram(synth, 0x38)) {
                return;
            }
            const uint32_t bus = MEM_W(0x34, addr(synth));
            if (!in_ram(bus, 0x40)) {
                return;
            }
            const uint32_t line = MEM_W(0x20 + 0x14, addr(bus)), samples = MEM_W(0x20 + 0x1C, addr(bus));
            if (samples == 0 || samples > 0x40000 || !in_ram(line, samples * 2)) {
                return;
            }
            memset(rdram + (line - 0x80000000u), 0, (samples * 2) & ~3u);
        }

        // Each buffer the running game queues, before any mixing in: its first after a switch silenced. `goes_on`: MP3's,
        // back to a sound that went on without it, whose first alone is old (mp3_music): false, not to be queued.
        bool settle(int16_t* samples, size_t sample_count, bool goes_on) {
            const int slot = ultramodern::slots::active();
            const bool switched = slot != own_slot && own_slot >= 0;
            own_slot = slot;
            buffers = switched ? 0 : buffers + 1;
            if (switched) {
                settling = goes_on ? 0 : SETTLE_BUFFERS;
                if (goes_on) {
                    return false;
                }
            }
            if (tracing && buffers < 3 * SETTLE_BUFFERS) {
                double sum = 0;
                for (size_t i = 0; i < sample_count; i++) {
                    sum += (double)samples[i] * samples[i];
                }
                const double level = sample_count ? std::sqrt(sum / sample_count) : 0.0;
                fprintf(stderr, "[combined] sound %.4f s: game %d's own buffer %d, %s (%zu pairs, rms %.0f)\n",
                    queued_seconds, slot, buffers, settling > 0 ? "dropped" : "played", sample_count / 2, level);
            }
            if (settling == 0) {
                return true;
            }
            settling--;
            uint8_t* rdram = const_cast<uint8_t*>(mp_crash_report::game.rdram.load()); // the running game's
            if (rdram != nullptr) {
                empty_reverb(rdram, slot);
            }
            // The last comes back in over its end.
            const size_t pairs = sample_count / 2;
            const size_t in = settling == 0 ? std::min(pairs, (size_t)(ultramodern::slots::audio_frequency() * EASE_SECONDS)) : 0;
            std::fill(samples, samples + (pairs - in) * 2, (int16_t)0);
            for (size_t i = 0; i < in; i++) {
                const float gain = (float)i / in;
                for (int c = 0; c < 2; c++) {
                    int16_t& v = samples[(pairs - in + i) * 2 + c];
                    v = (int16_t)(v * gain);
                }
            }
            return true;
        }

        // Each buffer queued, after any mixing in, on the thread of the game queueing it (one at a time).
        void apply(int16_t* samples, size_t sample_count) {
            const int slot = ultramodern::slots::active();
            const size_t pairs = sample_count / 2;
            const uint32_t rate = ultramodern::slots::audio_frequency();
            if (pairs == 0 || rate == 0) {
                return;
            }
            const bool switched = slot != last_slot && last_slot >= 0;
            if (switched || seams_left > 0) {
                const size_t ease = std::min(pairs, (size_t)(rate * EASE_SECONDS));
                const float step[2] = { last[0] - samples[0], last[1] - samples[1] };
                for (size_t i = 0; i < ease; i++) {
                    const float weight = 0.5f * (1.0f + std::cos(3.14159265f * (float)i / (float)ease));
                    for (int c = 0; c < 2; c++) {
                        const float v = samples[i * 2 + c] + step[c] * weight;
                        samples[i * 2 + c] = (int16_t)std::clamp(v, -32768.0f, 32767.0f);
                    }
                }
                if (tracing) {
                    if (switched) {
                        fprintf(stderr, "[combined] sound %.4f s: game %d -> %d at %u Hz, a step of %.0f, %.0f eased\n",
                            queued_seconds, last_slot, slot, rate, step[0], step[1]);
                    } else {
                        fprintf(stderr, "[combined] sound %.4f s: game %d's first buffer back over, "
                            "a step of %.0f, %.0f eased\n", queued_seconds, slot, step[0], step[1]);
                    }
                }
                seams_left = switched ? 1 : seams_left - 1;
            }
            last_slot = slot;
            last[0] = samples[(pairs - 1) * 2];
            last[1] = samples[(pairs - 1) * 2 + 1];
            queued_seconds += (double)pairs / rate;
        }
    }

#if COMBINED_WITH_MP1
    namespace mp1_names {
        void append_pictures(std::vector<uint8_t>& rom);
    }

    // The guest's party end that plays (Kind::Ending), below at minigame: its game (1 MP1, 2 MP2, 0 none) and, once it
    // has left, the song it left on.
    struct PartyEnd { int game, song; };
    PartyEnd party_end();

    // MP3's music under MP1's board scenes (Boo's, Koopa's, the Event Block's), as MP1's board's plays on under them:
    // MP3's own sound goes on from where it was, not stopped or started over, mixed into MP1's, at the level MP1's
    // scene sets its music to: it goes down over the scene's first half second, and MP1's board brings it back up over
    // its own first half second after, as MP3's does here. Only the game playing runs, so MP3's sound is made here, on
    // its parked RDRAM, a frame at a time: each of MP1's audio tasks (its microcode, mp1_audio_task) first runs MP3's
    // audio manager's frame (its __amHandleFrameMsg's n_audio part: its DMA buffers aged, n_alAudioFrame, its microcode)
    // into a buffer of
    // combined.cpp's own, and MP1's audio queue mixes it in (mix). The slots' switch waits for the RSP's tasks, so
    // MP3's RDRAM stays parked while one runs. Its Results' song plays on in the same way under the coin bank's scene,
    // MP1's or MP2's (Kind::Bank): "MP1" below is the guest whose scene it is (under).
    namespace mp3_music {
        // MP3's audio manager (lib/marioparty3's, libultra's n_audio one; func_8000889C is its frame): the DMAs its last
        // frame made (dmaCallBack counts them, __clearAudioDMA takes as many messages off DMA_QUEUE, where each one's
        // completion goes), and its frame's sample count.
        constexpr gpr NEXT_DMA = addr(0x800ABA7C);
        constexpr gpr DMA_QUEUE = addr(0x800ABDA0);
        constexpr int QUEUE_VALID_COUNT = 0x08;          // OSMesgQueue's
        constexpr gpr FRAME_SAMPLES = addr(0x800ABA96);  // u16
        // Its audio task's (func_80008D28's): its microcode, boot and data.
        constexpr uint32_t UCODE_BOOT = 0x8008F0F0, UCODE_BOOT_SIZE = 0xD0, UCODE = 0x800954C0, UCODE_DATA = 0x800A6050,
            UCODE_DATA_SIZE = 0x800;
        // combined.cpp's own, in MP3's RDRAM past its patches' (which end before 0x80B00000) and below the mods' and
        // the heap's (0x81000000): the command list, the samples made, the list's length and a stack.
        constexpr uint32_t LIST = 0x80FF0000, OUTPUT = 0x80FF8000, MAX_SAMPLES = 0x800, CMD_LEN = 0x80FFFF80,
            STACK = 0x80FFFF00;
        // Its frames' buffers (its audioInfo[3], each the samples' address and their count, s16 at 4), and the count
        // of its frames made: the last one made waits in the buffer before that count's, to be queued at its next.
        constexpr gpr FRAME_INFOS = addr(0x800AB7E0), FRAME_COUNT = addr(0x800ABA78);
        // Frames of MP3's samples kept made ahead of MP1's queue, at most, and made at most in one of MP1's tasks.
        constexpr int FRAMES_AHEAD = 3, FRAMES_AT_ONCE = 4;
        // Frames queued as MP1 takes over, before its own first buffer: MP3 keeps little more than one queued, gone by
        // the time that buffer comes, and the music stopped for 20 to 60 ms (Trinity #333).
        constexpr int FRAMES_QUEUED = 2;

        // On from the switch to MP1 for a board scene (enter) to the switch back (leave). MP1's own song (Bowser's)
        // holds MP3's from when it starts to the scene's end, as MP1's board's gives way to it: MP1 plays one song at a
        // time, so the board's is gone once the scene's has played, and the rest of the scene is silent but for its
        // sounds (the drumroll as Rainbow Castle's top turns after Bowser's visit), not MP3's song back once the
        // scene's is over. The scene's end then starts MP3's over (held), as MP1's board starts its own over after it,
        // so the one held is stopped there and then and its last notes played out unheard (finish_song).
        bool wanted = false;             // MP3's side, before the switch: a scene the music plays on under
        std::atomic<int> under{ mp1::SLOT }; // the slot of the guest whose scene it is, or last was
        std::atomic<bool> on{ false };
        std::atomic<bool> in_scene{ false }; // MP1's own in the scene (start, stop): its song and level count
        std::atomic<bool> held{ false };
        bool goes_on = false;            // back in MP3, whose sound goes on from what was made under MP1
        bool starts_over = false;        // the scene is a board's, whose song MP3 starts over once held
        int song = -1; // MP1's song as feed last saw it, for COMBINED_AUDIO_TRACE
        // The song held under MP1's, finished: the frames its last notes may still take, 0 once they are over, and how
        // many in a row were quiet. Stopped, a song's notes ring on for up to a second. Left to the board's own stop
        // after the scene, they rang as its picture came back, before the song started over (Trinity #984).
        constexpr gpr SONG_HANDLE = addr(0x800CDBC8); // the player HuAudSeqPlay's song is on
        constexpr int FINISH_FRAMES = 300, FINISH_AT_ONCE = 2, QUIET_FRAMES = 6, QUIET_PEAK = 16;
        int finishing = 0;
        int quiet = 0;
        std::mutex mutex;
        std::vector<int16_t> made;   // MP3's samples made and not yet mixed, two channels as RDRAM holds them
        // MP3's sound effects an MP1 scene asked for (combined_mp3_sound), waiting for MP3's next frame, and the
        // voice of each one played since the scene's start, to stop it by. MP3's own voices, not the stand-ins its
        // HuAudFXPlay gives (its patches/frame_facts.c): those are the same on every PC online, and this thread runs at
        // each one's own pace.
        struct Effect { int fx; bool stop; };
        std::vector<Effect> effects;
        std::map<int, int32_t> effect_voices;
        // Its sound driver's data, its voices in it, and a voice's state: at least 2 while it plays, 1 once stopped.
        constexpr gpr EFFECT_DRIVER = addr(0x800A97BC);
        constexpr int DRIVER_VOICES = 0x08, VOICE_SIZE = 0xFC, VOICE_STATE = 0x04;
        constexpr int STOP_VOICE = 0x0B; // the message's
        double read_at = 0;          // in made, in sample pairs, between two of them
        // MP1's music volume over its full one (0x7F). MP1 plays a volume as its square, as every N64 game's audio
        // library does: its scenes' 0x60 is 4.9 dB down.
        float level = 1, level_was = 1;
        constexpr float FULL_LEVEL = 0x7F;
        // MP1's board brings its volume back at 1.9375 a frame, 30 a second (func_800420A0): 0x60 to 0x7F in 0.53 s.
        constexpr double LEVEL_BACK_A_SECOND = 1.9375 * 30 / FULL_LEVEL;
        // MP3's sound fades in and out over a few milliseconds, never cut: out before what is made runs out (MP1's song
        // holding MP3's), in when more is made. Cut, MP3's music steps to silence and back, a pop.
        constexpr double FADE_SECONDS = 0.01;
        float fade = 0;

        // MP1's scene starts (MP1's side, its song from before stopped and its volume full). `board`: one of a board's,
        // after which MP3 starts its song over if the scene played one of its own; after the bank's its own goes on.
        void start(bool board) {
            std::lock_guard lock{ mutex };
            held = false;
            starts_over = board;
            finishing = quiet = 0;
            song = -1;
            effects.clear();
            effect_voices.clear();
            in_scene = true;
            on = true;
        }

        // On MP1's thread: one of MP3's effects to play, or to stop, with MP3's next frame. It is heard as its music is,
        // at the scene's level; none once a song of MP1's holds MP3's sound.
        void effect(int fx, bool stop) {
            std::lock_guard lock{ mutex };
            if (on && in_scene && !held) {
                effects.push_back({ fx, stop });
            }
        }

        // On MP2's thread: its scene's music level, times 256 as MP1's own is (combined_music_level).
        void scene_level(int now) {
            std::lock_guard lock{ mutex };
            if (on && in_scene && under != mp1::SLOT) {
                level = std::clamp((float)(now >> 8) / FULL_LEVEL, 0.0f, 1.0f);
            }
        }

        // MP1's scene is over: MP3's sound still goes on, at the level the scene left it, till the switch (leave).
        void stop() {
            in_scene = false;
        }

        size_t frame_samples(uint8_t* rdram) {
            return MEM_HU(0, FRAME_SAMPLES);
        }

        // One of MP3's functions called on its parked RDRAM, with the thread's slot MP3's: what it returns.
        int32_t call(uint8_t* mp3, void (*fn)(uint8_t*, recomp_context*), int32_t a0 = 0, int32_t a1 = 0) {
            recomp_context ctx{};
            ctx.f_odd = &ctx.f0.u32h;
            ctx.r29 = addr(STACK);
            ctx.r4 = (gpr)a0;
            ctx.r5 = (gpr)a1;
            fn(mp3, &ctx);
            return (int32_t)ctx.r2;
        }

        // One frame of MP3's sound (samples pairs), made on its parked RDRAM (rdram here): false if its synthesizer
        // made none.
        bool make_frame(uint8_t* rdram, uint32_t ucode_addr, size_t samples, std::vector<int16_t>& out) {
            // The completions of the DMAs it made are no messages of ours (the PI sends none on this thread), so none
            // waits; and the ones left from before its park are old.
            MEM_W(0, NEXT_DMA) = 0;
            MEM_W(QUEUE_VALID_COUNT, DMA_QUEUE) = 0;
            call(rdram, func_80008BAC_main);
            recomp_context ctx{};
            ctx.f_odd = &ctx.f0.u32h;
            ctx.r29 = addr(STACK);
            ctx.r4 = addr(LIST);
            ctx.r5 = addr(CMD_LEN);
            ctx.r6 = OUTPUT & 0x1FFFFFFF;
            ctx.r7 = samples;
            func_8006BA3C_main(rdram, &ctx);
            const uint32_t list_end = (uint32_t)ctx.r2;
            if (MEM_W(0, addr(CMD_LEN)) == 0 || list_end <= LIST || list_end - LIST > OUTPUT - LIST) {
                return false;
            }

            // The task, as librecomp's run_task loads it.
            OSTask task{};
            task.t.type = M_AUDTASK;
            task.t.ucode_boot = (PTR(u64))UCODE_BOOT;
            task.t.ucode_boot_size = UCODE_BOOT_SIZE;
            task.t.ucode = (PTR(u64))UCODE;
            task.t.ucode_data = (PTR(u64))UCODE_DATA;
            task.t.ucode_data_size = UCODE_DATA_SIZE;
            task.t.data_ptr = (PTR(u64))LIST;
            task.t.data_size = (list_end - LIST) & ~7u;
            memcpy(&dmem[0xFC0], &task, sizeof(OSTask));
            dma_rdram_to_dmem(rdram, 0x0000, task.t.ucode_data, 0xF80 - 1);
            n_aspMain_run(rdram, ucode_addr);

            const int16_t* from = reinterpret_cast<const int16_t*>(rdram + (OUTPUT - 0x80000000));
            out.insert(out.end(), from, from + samples * 2);
            return true;
        }

        // Frames of MP3's sound (count of them, samples pairs each) made on its parked RDRAM, with no RSP task running
        // but the caller's own: that one's task in librecomp's RSP memory and the data ultramodern copied of it kept.
        // With its music's own part of a frame before each (songs: a song asked for loaded and started, func_800023B4)
        // where a song starts there (end_music), and always its effects' (func_80006E30), as MP3's own sound thread runs
        // it with every frame: it plays an effect on, and ends it. Without it one still sounding at the switch held its
        // last note to the scene's end, as the Dice Block's hit did under all of MP1's Boo in Fast-Forward (Trinity #994).
        void make_frames(uint8_t* mp3, int count, size_t samples, std::vector<int16_t>& out, bool songs = false) {
            static uint8_t was_dmem[0x1000];
            memcpy(was_dmem, dmem, sizeof(was_dmem));
            const ultramodern::rsp::SubmittedData was_data = ultramodern::rsp::submitted_data;
            ultramodern::rsp::submitted_data = {};
            recomp::slots::set_thread_slot(0);
            for (int i = 0; i < count; i++) {
                if (songs) {
                    call(mp3, func_800023B4_main);
                }
                call(mp3, func_80006E30_main);
                if (!make_frame(mp3, UCODE, samples, out)) {
                    out.resize(out.size() + samples * 2, 0);
                }
            }
            recomp::slots::set_thread_slot(-1);
            ultramodern::rsp::submitted_data = was_data;
            memcpy(dmem, was_dmem, sizeof(was_dmem));
        }

        // The effects asked for, given to MP3's sound driver on its parked RDRAM, for the frame about to be made.
        void play_effects(uint8_t* mp3) {
            std::lock_guard lock{ mutex };
            if (effects.empty()) {
                return;
            }
            recomp::slots::set_thread_slot(0);
            uint8_t* rdram = mp3;
            for (const Effect& effect : effects) {
                int32_t voice = -1;
                if (!effect.stop) {
                    voice = effect_voices[effect.fx] = call(mp3, func_80007080_main, effect.fx);
                } else if (const auto played = effect_voices.find(effect.fx); played != effect_voices.end()) {
                    voice = played->second;
                    effect_voices.erase(played);
                    const uint32_t driver = MEM_W(0, EFFECT_DRIVER);
                    const uint32_t voices = driver != 0 ? MEM_W(DRIVER_VOICES, addr(driver)) : 0;
                    if (voice >= 0 && voices != 0) {
                        const gpr state = addr(voices + voice * VOICE_SIZE + VOICE_STATE);
                        if (MEM_W(0, state) >= 2) {
                            call(mp3, func_80006CD4_main, voice, STOP_VOICE);
                            MEM_W(0, state) = 1;
                        }
                    }
                }
                if (sound_join::tracing) {
                    fprintf(stderr, "[combined] sound %.4f s: MP3's effect 0x%X %s under MP1's scene, voice %d\n",
                        sound_join::queued_seconds, effect.fx, effect.stop ? "stopped" : "played", voice);
                }
            }
            recomp::slots::set_thread_slot(-1);
            effects.clear();
        }

        // MP3's song, held under one of MP1's for its board to start over, stopped, and its frames made and dropped, a
        // few with each of MP1's audio tasks, until its last notes have died away.
        void finish_song(uint8_t* mp3) {
            const size_t samples = frame_samples(mp3);
            if (samples == 0 || samples > MAX_SAMPLES) {
                return;
            }
            if (finishing == FINISH_FRAMES) {
                uint8_t* rdram = mp3;
                recomp::slots::set_thread_slot(0);
                call(mp3, func_800035E8_main, (int16_t)MEM_H(0, SONG_HANDLE));
                recomp::slots::set_thread_slot(-1);
            }
            thread_local std::vector<int16_t> out;
            out.clear();
            make_frames(mp3, FINISH_AT_ONCE, samples, out, true);
            int peak = 0;
            for (const int16_t v : out) {
                peak = std::max(peak, std::abs((int)v));
            }
            quiet = peak <= QUIET_PEAK ? quiet + FINISH_AT_ONCE : 0;
            finishing = quiet >= QUIET_FRAMES ? 0 : finishing - FINISH_AT_ONCE;
            if (sound_join::tracing) {
                fprintf(stderr, "[combined] sound %.4f s: MP3's song finished unheard, peak %d%s\n",
                    sound_join::queued_seconds, peak, finishing > 0 ? "" : ", over");
            }
        }

        // Before each of MP1's audio tasks (rdram MP1's, or MP2's under its own), on the RSP's thread: MP3's frames made,
        // enough to stay ahead.
        void feed(uint8_t* rdram) {
            if (!on) {
                return;
            }
            const bool scene = in_scene;
            const bool mp1 = under == mp1::SLOT;
            const int now_song = scene ? (int16_t)MEM_H(0, mp1 ? mp1::SONG : mp2::SONG) : -1;
            if (sound_join::tracing && now_song != song) {
                fprintf(stderr, "[combined] sound %.4f s: MP%d's song %d -> %d under its scene%s\n",
                    sound_join::queued_seconds, mp1 ? 1 : 2, song, now_song,
                    held || now_song >= 0 ? ", MP3's held" : "");
            }
            song = now_song;
            uint8_t* mp3 = recomp::slots::parked_rdram(0);
            if (held || now_song >= 0) {
                if (!held && starts_over) {
                    finishing = FINISH_FRAMES;
                }
                held = true;
                if (finishing > 0 && mp3 != nullptr) {
                    finish_song(mp3);
                }
                return;
            }
            if (mp3 == nullptr) {
                return;
            }
            const size_t samples = frame_samples(mp3);
            // The scene over, less is made: what is left at the switch is queued at once (leave).
            const int ahead = scene ? FRAMES_AHEAD : FRAMES_QUEUED;
            size_t have;
            {
                std::lock_guard lock{ mutex };
                if (scene && mp1) { // MP2's scene gives its own (scene_level)
                    level = std::clamp((float)((int16_t)MEM_H(0, mp1::MUSIC_LEVEL) >> 8) / FULL_LEVEL, 0.0f, 1.0f);
                }
                have = made.size() / 2;
            }
            if (samples == 0 || samples > MAX_SAMPLES || have >= samples * ahead) {
                return;
            }
            play_effects(mp3);
            thread_local std::vector<int16_t> out;
            out.clear();
            make_frames(mp3, std::min(FRAMES_AT_ONCE, (int)((samples * ahead - have + samples - 1) / samples)), samples, out);

            std::lock_guard lock{ mutex };
            if (on) {
                made.insert(made.end(), out.begin(), out.end());
            }
        }

        // Samples of MP3's own at its level (level_was, up to full), as MP1's board brings its music back up.
        void bring_back(int16_t* samples, size_t pairs) {
            const float a_pair = (float)(LEVEL_BACK_A_SECOND / std::max(1u, ultramodern::slots::audio_frequency()));
            for (size_t i = 0; i < pairs && level_was < 1; i++) {
                for (int c = 0; c < 2; c++) {
                    samples[i * 2 + c] = (int16_t)(samples[i * 2 + c] * level_was * level_was);
                }
                level_was = std::min(1.0f, level_was + a_pair);
            }
        }

        // Each buffer queued (ultramodern::slots::set_audio_mix), MP1's under its scenes: MP3's samples mixed in, from
        // MP3's rate to MP1's, at MP1's music level, eased across the buffer, and faded in and out (fade).
        void mix(int16_t* samples, size_t sample_count) {
            std::lock_guard lock{ mutex };
            if (ultramodern::slots::active() != under) {
                if (goes_on) {
                    bring_back(samples, sample_count / 2);
                }
                return;
            }
            if (!on && made.empty()) {
                return;
            }
            const uint32_t to_rate = ultramodern::slots::audio_frequency();
            const uint32_t from_rate = ultramodern::slots::slot_audio_frequency(0);
            if (to_rate == 0 || from_rate == 0) {
                return;
            }
            const double step = (double)from_rate / to_rate;
            const double fade_pairs = to_rate * FADE_SECONDS;
            const float fade_step = (float)(1.0 / fade_pairs);
            const float fade_was = fade;
            const size_t pairs = sample_count / 2, have = made.size() / 2;
            for (size_t i = 0; i < pairs; i++) {
                const size_t at = (size_t)read_at;
                // Faded out before what is made runs out, and kept while out until more is.
                const bool enough = at + 1 < have && (have - 1 - read_at) / step > fade_pairs;
                fade = enough ? std::min(1.0f, fade + fade_step) : std::max(0.0f, fade - fade_step);
                if (fade == 0 || at + 1 >= have) {
                    fade = 0;
                    break;
                }
                const float frac = (float)(read_at - at);
                const float volume = level_was + (level - level_was) * (float)i / pairs;
                const float gain = volume * volume * fade;
                for (int c = 0; c < 2; c++) {
                    const float a = made[at * 2 + c], b = made[at * 2 + 2 + c];
                    const float v = samples[i * 2 + c] + (a + (b - a) * frac) * gain;
                    samples[i * 2 + c] = (int16_t)std::clamp(v, -32768.0f, 32767.0f);
                }
                read_at += step;
            }
            if (sound_join::tracing && level != level_was) {
                fprintf(stderr, "[combined] sound %.4f s: MP3's music under MP%d's at volume %.1f of 127\n",
                    sound_join::queued_seconds, under == mp1::SLOT ? 1 : 2, level * FULL_LEVEL);
            }
            level_was = level;
            const size_t used = std::min((size_t)read_at, have);
            made.erase(made.begin(), made.begin() + used * 2);
            read_at -= used;
            if (sound_join::tracing && (fade == 0) != (fade_was == 0)) {
                fprintf(stderr, "[combined] sound %.4f s: MP3's music under MP%d's fading %s (%s, %zu pairs made)\n",
                    sound_join::queued_seconds, under == mp1::SLOT ? 1 : 2, fade > 0 ? "in" : "out", on ? "on" : "off",
                    made.size() / 2);
            }
        }

        // The switch to MP1 (slot, or MP2's) for a scene the music plays on under (switched): MP3's sound goes on with no
        // buffer of it lost, from the one it had made and not queued, and enough of it queued for MP1 to take over
        // without a gap.
        void enter(int slot) {
            under = slot;
            uint8_t* rdram = recomp::slots::parked_rdram(0);
            const size_t samples = rdram != nullptr ? frame_samples(rdram) : 0;
            {
                std::lock_guard lock{ mutex };
                made.clear();
                read_at = 0;
                level = level_was = 1;
                fade = 1;
                held = false;
                goes_on = false;
                song = -1;
            }
            on = true;
            if (samples == 0 || samples > MAX_SAMPLES) {
                return;
            }
            std::vector<int16_t> out;
            const uint32_t last = (uint32_t)MEM_W(0, FRAME_COUNT) - 1;
            const uint32_t info = MEM_W(last % 3 * 4, FRAME_INFOS);
            if (info >= 0x80000000u && info < 0x80800000u - 8 && (info & 3) == 0) {
                const uint32_t data = MEM_W(0, addr(info));
                const int count = (int16_t)MEM_H(4, addr(info));
                if (data >= 0x80000000u && (data & 3) == 0 && count > 0 && count <= (int)MAX_SAMPLES &&
                    data < 0x80800000u - count * 4) {
                    const int16_t* from = reinterpret_cast<const int16_t*>(rdram + (data - 0x80000000u));
                    out.assign(from, from + count * 2);
                }
            }
            make_frames(rdram, FRAMES_QUEUED + FRAMES_AHEAD - 1, samples, out);
            {
                std::lock_guard lock{ mutex };
                made = std::move(out);
            }
            const size_t pairs = samples * ultramodern::slots::audio_frequency() / std::max(1u,
                ultramodern::slots::slot_audio_frequency(0));
            for (int i = 0; i < FRAMES_QUEUED && pairs > 0; i++) {
                std::vector<int16_t> buffer(pairs * 2, 0);
                mix(buffer.data(), buffer.size());
                sound_join::apply(buffer.data(), buffer.size());
                queue_samples(buffer.data(), buffer.size());
            }
        }

        // The switch back to MP3 (switched). Its sound went on under MP1: what is made and not yet mixed is queued now,
        // and MP3's next frame follows on from it. The one it parked with was queued then (enter), and isn't again
        // (settle). MP3's audio manager makes a little less a frame while more is queued than it keeps. Held under a
        // song of MP1's, MP3's has stopped instead, for its board to start over.
        void leave() {
            std::vector<int16_t> rest;
            {
                std::lock_guard lock{ mutex };
                goes_on = !held;
                if (goes_on) {
                    rest.assign(made.begin() + std::min(made.size(), (size_t)read_at * 2), made.end());
                    bring_back(rest.data(), rest.size() / 2);
                }
                made.clear();
                read_at = 0;
                fade = 0;
            }
            on = false;
            if (sound_join::tracing) {
                fprintf(stderr, "[combined] sound %.4f s: MP3's music back in MP3, %s, %zu pairs of it queued\n",
                    sound_join::queued_seconds, goes_on ? "going on" : "held", rest.size() / 2);
            }
            if (rest.size() >= 128) { // queue_samples needs a few
                sound_join::apply(rest.data(), rest.size());
                queue_samples(rest.data(), rest.size());
            }
        }

        // The song a guest's party end leaves playing for its results, from there on MP3's to play on under its own
        // Results (Trinity #569, where MP3 started its copy of it over). MP3's copy (src/boards.cpp's end_songs) is the
        // same MIDI, so it's started on parked MP3 as the guest starts its own, unheard, and kept beside it: before
        // each of the guest's audio tasks (feed) MP3's frames are made up to where the guest's song is and a few past
        // it, and those before that dropped. At the switch to MP3 what is left is queued, and MP3's own next frame
        // follows on from it.
        namespace end_music {
            // Frames kept made past the guest's, which are queued at the switch with the guest's own last one (made by
            // then, and not queued).
            constexpr int FRAMES_PAST = 2;
            // MP3's music manager, as MP2's: its players, PLAYER_SIZE each, HuAudSeqPlay's in SONG_HANDLE and its song's
            // number in SONG_PLAYED. A player's sequence player (libaudio's ALCSPlayer) is at 0, its song loaded and
            // what it does (STATUS_PLAYING once started) as below.
            constexpr gpr MANAGER = addr(0x800A97B8), SONG_PLAYED = addr(0x800A1904);
            constexpr gpr MP2_MANAGER = addr(0x800D58D8), MP2_HANDLE = addr(0x800FA188);
            constexpr gpr MP1_PLAYER = addr(0x800CDAD4); // MP1's one sequence player
            constexpr int PLAYER_SIZE = 0x34, PLAYER_LOADED = 0x18, PLAYER_STATUS = 0x20, STATUS_PLAYING = 4;
            // An ALCSPlayer's: the ALCSeq it plays and its time in µs, and that sequence's ticks so far.
            constexpr int SEQUENCE = 0x18, TIME = 0x1C, TICKS = 0x0C;

            // Where a song is: at its sequence's last event, in ticks, and since then, in µs. A loop's ticks go on.
            struct Place {
                uint32_t ticks = 0, since = 0;
                bool past(const Place& o) const { return ticks != o.ticks ? ticks > o.ticks : since > o.since; }
            };
            struct Follow {
                Place at;
                uint32_t event = 0; // the player's time as its last event was first seen past
                void see(uint32_t ticks, uint32_t time) {
                    if (ticks != at.ticks) event = time;
                    at = { ticks, time - event };
                }
            };
            struct Frame {
                Place at; // as it ends
                std::vector<int16_t> samples;
            };
            int playing = -1;     // MP3's song followed, -1 none
            bool ready = false;   // and started there
            Follow guest, copy;
            std::vector<Frame> frames; // the guest's last one's place first

            bool in_ram(uint32_t at) {
                return at >= 0x80000000u && at < 0x807FFF00u && (at & 3) == 0;
            }

            // A music manager's player, 0 none.
            uint32_t player(uint8_t* rdram, gpr manager, gpr handle) {
                const uint32_t m = MEM_W(0, manager);
                const int which = (int16_t)MEM_H(0, handle);
                if (!in_ram(m) || which < 0 || which >= MEM_B(0x18, addr(m)) || !in_ram(MEM_W(0, addr(m)))) {
                    return 0;
                }
                return MEM_W(0, addr(m)) + which * PLAYER_SIZE;
            }

            bool see(uint8_t* rdram, uint32_t sequence_player, Follow& follow) {
                if (!in_ram(sequence_player)) {
                    return false;
                }
                const uint32_t sequence = MEM_W(SEQUENCE, addr(sequence_player));
                if (!in_ram(sequence)) {
                    return false;
                }
                follow.see(MEM_W(TICKS, addr(sequence)), MEM_W(TIME, addr(sequence_player)));
                return true;
            }

            void see_copy(uint8_t* rdram) {
                const uint32_t p = player(rdram, MANAGER, SONG_HANDLE);
                if (!in_ram(p)) {
                    return;
                }
                if (!ready) {
                    if ((int16_t)MEM_H(PLAYER_LOADED, addr(p)) != playing || MEM_W(PLAYER_STATUS, addr(p)) != STATUS_PLAYING) {
                        return;
                    }
                    ready = true;
                    copy = {};
                    copy.event = MEM_W(TIME, addr(MEM_W(0, addr(p))));
                }
                see(rdram, MEM_W(0, addr(p)), copy);
            }

            // Before each of a guest's audio tasks (rdram the guest's), on the RSP's thread.
            void feed(uint8_t* rdram, int slot) {
                if (party_end().game == 0) {
                    return;
                }
                const bool mp1 = slot == mp1::SLOT;
                const int song = (int16_t)MEM_H(0, mp1 ? mp1::SONG : mp2::SONG);
                if (song < 0) { // stopped as the end leaves (mp1_silence, mp2_silence), or none yet
                    return;
                }
                std::lock_guard lock{ mutex };
                // MP1's bonus Stars play NO_STARS' song too, and its Superstar's own follows.
                const int32_t overlay = mp1 ? (int32_t)MEM_W(0, mp1::OMOVL) : 0;
                const int end = mp1 && overlay != mp1::ENDING && overlay != mp1::NO_STARS ? -1 :
                    combined_boards_end_song(mp1 ? 1 : 2, song);
                uint8_t* mp3 = recomp::slots::parked_rdram(0);
                if (end < 0 || mp3 == nullptr) {
                    playing = -1;
                    frames.clear();
                    return;
                }
                const uint32_t ticks_were = guest.at.ticks;
                const uint32_t p = mp1 ? 0 : player(rdram, MP2_MANAGER, MP2_HANDLE);
                if (!see(rdram, mp1 ? MEM_W(0, MP1_PLAYER) : in_ram(p) ? MEM_W(0, addr(p)) : 0, guest)) {
                    return;
                }
                const size_t samples = frame_samples(mp3);
                if (samples == 0 || samples > MAX_SAMPLES) {
                    return;
                }
                // Its own song starting, or over again: what its sequence said until then was the last song's.
                if (playing != end || guest.at.ticks < ticks_were) {
                    playing = end;
                    ready = false;
                    copy = {};
                    frames.clear();
                    recomp::slots::set_thread_slot(0);
                    {
                        uint8_t* rdram = mp3;
                        MEM_H(0, SONG_PLAYED) = (int16_t)-1;
                    }
                    call(mp3, ::HuAudSeqPlay, end);
                    recomp::slots::set_thread_slot(-1);
                    if (sound_join::tracing) {
                        fprintf(stderr, "[combined] sound %.4f s: the party end's song 0x%02X, MP3's %d started beside it\n",
                            sound_join::queued_seconds, song, end);
                    }
                }
                for (int i = 0; i < FRAMES_AT_ONCE; i++) {
                    while (frames.size() > 1 && !frames[1].at.past(guest.at)) {
                        frames.erase(frames.begin());
                    }
                    if (frames.size() > FRAMES_PAST) {
                        break;
                    }
                    Frame frame;
                    make_frames(mp3, 1, samples, frame.samples, true);
                    see_copy(mp3);
                    frame.at = copy.at;
                    frames.push_back(std::move(frame));
                }
            }

            // The switch to MP3 (switched): its copy of the song the guest left on goes on where the guest's was. False
            // where it doesn't play there, for MP3 to start it (combined_guest_ending).
            bool take_over() {
                std::vector<int16_t> rest;
                {
                    std::lock_guard lock{ mutex };
                    const PartyEnd end = party_end();
                    const bool there = end.game != 0 && playing >= 0 && ready && !frames.empty() &&
                        playing == combined_boards_end_song(end.game, end.song);
                    if (there) {
                        if (sound_join::tracing) {
                            fprintf(stderr, "[combined] sound %.4f s: the party end's song at tick %u + %u us, MP3's on "
                                "from tick %u + %u us, %zu frames of it queued\n", sound_join::queued_seconds,
                                guest.at.ticks, guest.at.since, frames.front().at.ticks, frames.front().at.since,
                                frames.size());
                        }
                        for (const Frame& frame : frames) {
                            rest.insert(rest.end(), frame.samples.begin(), frame.samples.end());
                        }
                    }
                    playing = -1;
                    frames.clear();
                }
                if (rest.empty()) {
                    return false;
                }
                sound_join::apply(rest.data(), rest.size());
                queue_samples(rest.data(), rest.size());
                return true;
            }
        }

        // Each switch, the game switched to not running yet (recomp::slots::set_switch_hook).
        void switched(int from, int to) {
            (void)from;
            if (to != 0 && wanted) {
                enter(to);
            } else if (to == 0 && on) {
                leave();
            } else if (to == 0 && end_music::take_over()) {
                std::lock_guard lock{ mutex };
                goes_on = true;
                level = level_was = 1;
            } else {
                goes_on = false;
            }
            wanted = false;
        }
    }

    // MP1's audio microcode, with MP3's sound's frames made first under its board scenes (mp3_music).
    RspExitReason mp1_audio_task(uint8_t* rdram, uint32_t ucode_addr) {
        mp3_music::feed(rdram);
        mp3_music::end_music::feed(rdram, mp1::SLOT);
        return mp1_aspMain_run(rdram, ucode_addr);
    }

    RspUcodeFunc* mp1_get_rsp_microcode(const OSTask* task) {
        if (task->t.type == M_AUDTASK) {
            return mp1_audio_task;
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

        std::vector<uint8_t> rom = combined_roms::read_guest_or_quit(combined_roms::MP1);
        mp1_guest_dirs::append_dirs(rom);
        mp1_guest_dirs::append_extra_dirs(rom);
        mp1_guest_dirs::append_costumes(rom, combined_boards_guest_rom(combined_roms::MP2));
        mp1_guest_dirs::append_bags(rom);
        mp1_guest_dirs::append_faces(rom);
        mp1_guest_dirs::append_shared_motions(rom);
        mp1_guest_dirs::append_extra_files(rom);
        mp1_guest_dirs::append_icons(rom);
        slot_pictures::append(rom, slot_pictures::MP1, mp1_guest_dirs::MP1_FS);
        mp1_names::append_pictures(rom);
        mp1_voices::append(rom);
        rom.shrink_to_fit(); // as combined_boards_map_roms does
        mp1_rom = rom.data();
        mp1_rom_size = rom.size();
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
        int game_prize = 0, coin_prize = 0, happenings = 0; // the bonus Stars' counts (Ending)
        int items[3] = { -1, -1, -1 }; // MP3's items held, -1 none (an MP1 board's scene, its status panels)
        int color = 0;     // the status panel's (an MP1 board's scene)
        int used = -1;     // the item a scene used, gone from MP3's player after it
        int costume = -1;  // what they wear in it (party_costumes), below 0 none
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
        int course = -1;   // MP2's Driver's Ed, from the Mini-Game Room: its course, 0 to 4
        // From the Mini-Game Room, one with types: the one to play, from 0 (MP1's Slot Car Derby's track, MP2's
        // MINIGAME_TYPE), -1 drawn. With choose, MP2's own screen asks for it first, and cancelled is its B.
        int type = -1;
        bool choose = false, cancelled = false;
        int history = 0;   // MP2's OMOVLHISIDX as that screen came up
        int item = -1;     // Item: what the player won, MP3's ID, -1 none
        int winner = -1;   // Duel: -1 a draw
        bool bowser = false; // Chance Time: Bowser's (he hosts it), else the ! space's
        int outcome = -1;  // Bowser space: its roulette's (mp2::BOWSER_OUTCOME); Ending: the song it left on; -1 none
        uint32_t left_out = 0; // Item: what combined_boards_item_mask leaves out, read while MP3's memory is in place
        bool appearing_act = false; // Bowser space: Bowser walks at the turn's end
        bool skip_rules = false; // its explanation skipped (MP3's Hide Mini-Game Explanations, its room's Skip Rules)
        bool bonus_stars = true; // Ending: the party's Bonus, the bonus Stars given
        int bank = 0;      // Bank: the coins in it before the party's
        int guest_bank = 0; // and the guest's own bank's, put back after it
        int special = -1;  // Bank: the special bank in use (combined_bank::special), -1 none; MP1's scene alone has them
        int star_coins = 0; // what the party's Stars are worth in coins there
        int extra = 0;     // and what the special bank gave
        int ranking[4] = { 0, 1, 2, 3 }; // Bank: the players from first to fourth
        bool costumes() const { // whether anybody wears one
            return std::any_of(std::begin(players), std::end(players), [](const Player& p) { return p.costume >= 0; });
        }
    };
    Minigame minigame;
    PartyEnd party_end() {
        return minigame.kind == Kind::Ending ? PartyEnd{ minigame.game, minigame.outcome } : PartyEnd{ 0, -1 };
    }
    // The minigame the roulette landed on, until MP3 leaves for it: its game (0 MP3, 2 MP2, 1 MP1, as Minigame's) and
    // that game's ID. The game alone says whether a guest's was landed on: MP1's ID 0 is a minigame, Memory Match.
    int landed_game = 0;
    int landed = 0;
    // An MP1 Item minigame's coins, until MP3's board, back, pays them (combined_item_coins): whose, and how many (a
    // loss below 0); -1 none.
    int item_coins_player = -1;
    int item_coins = 0;

    // A guest game's: not booted, booting, parked between minigames, or playing one.
    enum class Guest { Off, Booting, Parked, Playing };
    Guest mp2_state = Guest::Off;
    Guest mp1_state = Guest::Off;
    int32_t mp2_playing = -1; // MP2's minigame's overlay (mp2_goto_hook)
    // MP1 sent on from its boot's trip, parked there (mp1_goto_hook), where it set its sound set for where it went, and
    // its boot then set the title's over it (mp1::SOUND_SET), loaded it, and called it loaded, all in the frame its
    // overlay changes in, which so has nothing to reload. So the trip marks the loaded size stale (mp1::SOUND_SIZE_LOADED)
    // for that change to reload them, and MP1's next frame, before that reload's call, puts the set back
    // (combined_guest_sound_set). Else a scene plays with the title's songs, none of the scene's (MP1's party opening, a minigame's explanation silent), and
    // the title's FX table, its sounds past its end not played: Bowser's visit on Luigi's Engine Room (0x54) keeps the
    // handle of its sound 0xD7, -1 then, and fades it at its end, which writes before MP1's sound slots, over its
    // heap's next block, and MP1 crashed in its fade-out.
    bool mp1_boot_sound_set = false;
    // And MP2, the same (mp2_goto_hook, mp2::SOUND_SET): its session's first minigame had the title's sounds on its rules
    // screen, where many of the main set's numbers are the bank's placeholder, an 882 Hz beep (#263: 0xE6, an Item
    // minigame's).
    bool mp2_boot_sound_set = false;
    // The top of a stack of combined.cpp's own for its calls of a guest's code, in the guest's RDRAM past the 4 MB the
    // game uses (and past the display lists MP2's patches move there, up to 0x80700000).
    constexpr gpr GUEST_CALL_STACK = addr(0x807FFF00);
    // What of the RDRAM's end those calls may have written: far more below the stack's top than any of them goes, and
    // the few words above it where a function keeps its arguments.
    constexpr uint32_t GUEST_CALL_USED = 0x7FF000, GUEST_CALL_USED_END = 0x800000;
    // MP2's audio microcode, with MP3's sound's frames made first under its coin bank's scene (mp3_music), and MP3's copy
    // of its party's end's song kept beside it (end_music).
    RspExitReason mp2_audio_task(uint8_t* rdram, uint32_t ucode_addr) {
#if COMBINED_WITH_MP1
        mp3_music::feed(rdram);
        mp3_music::end_music::feed(rdram, 1);
#endif
        return mp2_aspMain_run(rdram, ucode_addr);
    }

    // One of the running guest's sound calls, from combined.cpp. What it left on its stack is cleared after it: the
    // sound's numbers and pointers there are this PC's own (which voice was free, how far the sound thread was), and
    // online play compares this memory between the players' PCs.
    void guest_sound(uint8_t* rdram, void (*fn)(uint8_t*, recomp_context*), int32_t a0 = 0) {
        recomp_context ctx{};
        ctx.f_odd = &ctx.f0.u32h;
        ctx.r29 = GUEST_CALL_STACK;
        ctx.r4 = (gpr)a0;
        fn(rdram, &ctx);
        memset(rdram + GUEST_CALL_USED, 0, GUEST_CALL_USED_END - GUEST_CALL_USED);
    }

    // A guest's song and sound effects stopped as it parks after a minigame, a scene or an ending. Each game's main loop
    // does this as it changes overlays (MP2's at 0x800779C8, MP1's at 0x8005E730), but a guest parks in the change's
    // omOvlGotoEx, before that loop: what still sounded was held with the rest of the game, and played on at the start
    // of its next trip, until the loop came to that change.
    void mp2_silence(uint8_t* rdram) {
        guest_sound(rdram, mp2_func_80079464_7A064);
        guest_sound(rdram, mp2_func_80011128_11D28, 0);
        guest_sound(rdram, mp2_func_80011128_11D28, 1);
        guest_sound(rdram, mp2_func_80079868_7A468);
    }
#if COMBINED_WITH_MP1
    void mp1_silence(uint8_t* rdram) {
        guest_sound(rdram, mp1_func_80060198);
        guest_sound(rdram, mp1_func_8006073C);
    }
#endif
    // The MP3 character (Waluigi, Daisy) each MP2 character's slot is played by in the minigame, -1 none.
    int stand_in[mp2::CHARACTERS]{ -1, -1, -1, -1, -1, -1 };
    // The look of Party Extras' character each slot is played by (one MP3 plays as Mario, Luigi or Wario in that slot
    // itself, no stand-in), -1 none; and whether a player has the slot at all.
    int extra_in[mp2::CHARACTERS]{ -1, -1, -1, -1, -1, -1 };
    bool played[mp2::CHARACTERS]{};
    // Whose name a slot says, -1 the slot's own.
    int shown(int c) { return extra_in[c] >= 0 ? EXTRA + extra_in[c] : stand_in[c]; }
    // `name` in full-width Shift-JIS capitals (A-Z only), NUL ended.
    std::string full_width(const char* name) {
        std::string wide;
        for (const char* c = name; *c != '\0'; c++) {
            wide += (char)0x82;
            wide += (char)(0x60 + (*c - 'A'));
        }
        return wide + '\0';
    }
    // MP2's own names (mp2::NAMES) where a stand-in's are written while it plays, to be put back when it ends.
    std::array<std::string, mp2::CHARACTERS> mp2_names;
    long frames[ultramodern::slots::max_slots]{};
    std::chrono::steady_clock::time_point mark;
    long mark_frame = 0;

    double ms_since(std::chrono::steady_clock::time_point then) {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - then).count();
    }

    // Each slot's game as a crash report names it, and where it keeps its scene words (omovl, omovlhis and its size,
    // omovlhisidx: the engine's crash_report.h).
    struct SlotScenes {
        const char* name;
        gpr overlay, history, index;
        int count;
    };
    constexpr SlotScenes slot_scenes[] = {
        { "Mario Party 3", mp3::OMOVL, mp3::OMOVLHIS, mp3::OMOVLHISIDX, 12 },
        { "Mario Party 2", mp2::OMOVL, mp2::OMOVLHIS, mp2::OMOVLHISIDX, 12 },
        { "Mario Party 1", mp1::OMOVL, mp1::OMOVLHIS, mp1::OMOVLHISIDX, 8 },
    };
    static_assert(mp1::SLOT == 2);

    // A crash report reads the scene words of the game running, and names it. The games take turns in one RDRAM (a
    // switch copies the next one's in), so only the words' addresses change: MP3's main gives its own at the start,
    // and a switch gives the next game's before it and the game's back after it.
    void report_scenes(int slot) {
        const SlotScenes& s = slot_scenes[slot];
        mp_crash_report::scenes((uint32_t)s.overlay, (uint32_t)s.history, (uint32_t)s.index, s.count, s.name);
    }

    // A call by address to where no function is (the runtime's get_function, runtime-patches/slots.patch) ends the
    // program with a crash report that says so (mp_crash_report::fail): the address, the game whose code made it and
    // that game's scene. The runtime's own exit() ran the program's static destructors while its other threads still
    // ran, and the crash in them was what the report showed (a NULL read at 0x2c, Trinity #60), with MP3's scene word.
    // slot: the parked slot whose code this thread runs (MP3's sound, under MP1), -1 the running game's.
    [[noreturn]] void missing_function(int32_t addr, int slot) {
        const int game = slot < 0 ? ultramodern::slots::active() : slot;
        const uint8_t* rdram = slot < 0 ? mp_crash_report::game.rdram.load() : recomp::slots::parked_rdram(slot);
        char message[256];
        int n = snprintf(message, sizeof(message), "Failed to find function at 0x%08X, called by %s's code",
            (uint32_t)addr, slot_scenes[game].name);
        if (rdram != nullptr && n > 0 && n < (int)sizeof(message)) {
            n += snprintf(message + n, sizeof(message) - n, " in its scene 0x%02X",
                (uint32_t)MEM_W(0, slot_scenes[game].overlay));
        }
        if (slot >= 0 && n > 0 && n < (int)sizeof(message)) {
            snprintf(message + n, sizeof(message) - n, " (run while %s played)",
                slot_scenes[ultramodern::slots::active()].name);
        }
        mp_crash_report::fail(message);
    }

    // The guest's next rand8 state, drawn from MP3's as MP3 leaves for it (guest_random). Each game starts its own at
    // one number at power-on and only its draws move it on. A console's draws go on all through a party, but a parked
    // guest draws nothing, so its scenes met the same few numbers in every party: the first Boo robbed by the same roll
    // each time. From MP3's memory alone, which the two PCs of an online match share. One draw of MP3's, so that two
    // trips with nothing drawn between them differ; then stirred, so that the guest doesn't draw what MP3 draws next.
    uint32_t guest_seed = 0;

    void draw_guest_seed(uint8_t* rdram) {
        uint32_t x = (uint32_t)MEM_W(0, mp3::RND_SEED) * 0x41C64E6D + 0x3039;
        MEM_W(0, mp3::RND_SEED) = (int32_t)x;
        x = (x ^ (x >> 16)) * 0x85EBCA6B;
        x = (x ^ (x >> 13)) * 0xC2B2AE35;
        guest_seed = x ^ (x >> 16);
    }

    // In the guest, woken for a minigame or a scene. seed: its game's RND_SEED.
    void guest_random(uint8_t* rdram, gpr seed) {
        fprintf(stderr, "[combined] the guest's random numbers go on from 0x%08X, not 0x%08X\n", guest_seed,
            (uint32_t)MEM_W(0, seed));
        MEM_W(0, seed) = (int32_t)guest_seed;
    }

    void switch_slot(uint8_t* rdram, int to, const char* why) {
        if (ultramodern::slots::active() == 0) draw_guest_seed(rdram);
        fprintf(stderr, "[combined] %.3f s: %s: switch %d -> %d at MP3 frame %ld, MP2 frame %ld, MP1 frame %ld, %s\n",
            seconds(), why, ultramodern::slots::active(), to, frames[0], frames[1], frames[mp1::SLOT], memory().c_str());
        report_scenes(to);
        recomp::slots::switch_to(rdram, to);
        report_scenes(ultramodern::slots::active());
        fprintf(stderr, "[combined] %.3f s: back in %d, the switch back %" PRIu64 " us, %s\n", seconds(),
            ultramodern::slots::active(), recomp::slots::last_switch_us(), memory().c_str());
    }

    // MP2's own reading of the audio queue (its main.cpp's get_frames_remaining, and MP1's the same), while MP2 runs
    // (ultramodern::slots::set_frames_remaining): the frames queued less three retraces, and never more than one. MP2's
    // audio manager makes each buffer a retrace's frames less this, so it keeps about two retraces more queued than
    // with MP3's desktop reading (one retrace off), which left it 7 ms: every stall of its audio thread longer than that
    // played silence.
    size_t mp2_frames_remaining() {
        const size_t retrace = ultramodern::slots::audio_frequency() / 60;
        const size_t queued = queued_game_frames();
        const size_t remaining = queued > 3 * retrace ? queued - 3 * retrace : 0;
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
        static bool taken = false; // a start over boots MP2 again (starts_over), its ROM and what is in it still there
        if (!taken) {
            taken = true;
            recomp::register_game(entry);
            guest_voices::take_mp3_waves();
            guest_dirs::take_mp3_files();
            guest_files::take_mp3_files();
        }
        recomp::slots::set_slot_game(1, mp2_game_id, register_mp2);
        ultramodern::slots::set_frames_remaining(1, mp2_frames_remaining);
        mp2_state = Guest::Booting;
        mark = std::chrono::steady_clock::now();
        switch_slot(rdram, 1, "MP2's boot");
    }

    // Face Lift's name of one of Party Extras', in full-width letters, which have no space.
    const char* wide_name(int who) { return strchr(mp3_names[who], ' ') != nullptr ? "BABY" : mp3_names[who]; }

    // The minigame's names (mp2::NAMES): a slot a stand-in plays says its player's MP3 name (theirs), centred in its 7
    // letters as MP2's are, or MP2's own again (!theirs). In MP2's RDRAM, so while MP2 is the slot running. A banner that
    // names players side by side moves them apart for WALUIGI, which fills all 7, by pointing the table at its own copy
    // of a name (mp2-patches/names.c): so each is written where MP2 keeps it, and the table made to point there again.
    void minigame_names(uint8_t* rdram, bool theirs) {
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            const gpr name = mp2::OWN_NAMES + (mp2::CHARACTERS - 1 - c) * (mp2::NAME_SIZE + 1);
            MEM_W(c * 4, mp2::NAMES) = (int32_t)name;
            if (!theirs) {
                for (size_t i = 0; i < mp2_names[c].size(); i++) {
                    MEM_B(i, name) = mp2_names[c][i];
                }
                mp2_names[c].clear();
                continue;
            }
            mp2_names[c].clear();
            if (shown(c) < 0) {
                continue;
            }
            for (int i = 0; i < mp2::NAME_SIZE; i++) {
                mp2_names[c] += (char)MEM_B(i, name);
            }
            const std::string text = mp3_names[shown(c)];
            const size_t room = text.size() < (size_t)mp2::NAME_SIZE ? mp2::NAME_SIZE - text.size() : 0;
            std::string placed = std::string(room / 2, ' ') + text;
            placed.resize(mp2::NAME_SIZE, ' ');
            for (int i = 0; i < mp2::NAME_SIZE; i++) {
                MEM_B(i, name) = placed[i];
            }
            fprintf(stderr, "[combined] MP2's \"%s\" says \"%s\" in this minigame\n", mp2_names[c].c_str(),
                placed.c_str());
        }
    }

#if COMBINED_WITH_MP1
    // The names MP1's minigames write, as minigame_names and stand_in_rom are MP2's: a stand-in's slot says its
    // player's MP3 name while the minigame plays, and MP1's own again after. Each name is 8 bytes, its NUL in them
    // (DK's 4, never a stand-in's). MP1's main code keeps three tables of them, each of pointers by character (Mario
    // to DK): UPPER ("MARIO", the "<name> WINS" banners'), MIXED ("Mario", which many minigames' overlays read) and
    // PADDED ("Mario ", space to 6 letters). MP1's Chance Time's overlay (0x01) keeps its own mixed-case ones in its
    // read-only data, DK first then Wario to Mario, the ROM's bytes, which the overlay is loaded from after the
    // handover. Face Lift's (overlay 0x0E) are full-width (face_lift).
    namespace mp1_names {
        constexpr gpr UPPER = (gpr)(int32_t)0x800C624Cu;
        constexpr gpr MIXED = (gpr)(int32_t)0x800C5218u;
        constexpr gpr PADDED = (gpr)(int32_t)0x800C5230u;
        constexpr int NAME_SIZE = 8;
        constexpr uint32_t UPPER_MARIO = 0x800CBA68u; // where UPPER's Mario is, each next one's to Wario's before it
        struct OverlayNames { const char* minigame; uint32_t dk; bool upper; };
        constexpr OverlayNames OVERLAY_NAMES[] = { { "Chance Time", 0xE0230, false } };
        // Where each of Mario to Wario's is from an overlay's DK.
        constexpr uint32_t OVERLAY_SLOT[] = { 0x24, 0x1C, 0x14, 0x0C, 0x04 };

        // Face Lift's overlay (ROM 0x12BC20, at 0x800F65E0) draws each player's name in their corner, full-width
        // Shift-JIS ("ＭＡＲＩＯ"), by a table of pointers by character (Mario to DK) in its data at WIDE_TABLE. Its
        // strings have 12 bytes each, too few for a full-width WALUIGI and its NUL (15), so the stand-in's pointer
        // is made one to the player's name, written over the overlay's uppercase ASCII names at ROOM (DK's "DK" to
        // Mario's, 44 bytes), which nothing in the overlay reads: Waluigi's 16 bytes from ROOM, Daisy's from 16 on.
        namespace face_lift {
            constexpr uint32_t ROM = 0x12BC20, VRAM = 0x800F65E0u;
            constexpr uint32_t WIDE_TABLE = 0x131DEC, ROOM = 0x131F00, ROOM_SIZE = 0x2C, SLOT = 16;
            constexpr uint32_t OWN_SIZE = 12, OWN_END = 0x131F70; // a string's; Mario's, the last, ends there
            // The glove each player points with: a table of files by character (Mario to DK, dir 0x20's 5-0xA), the
            // same six as MP2's Face Lift's, where guest_files gives Waluigi Luigi's and Daisy Peach's. So here. The
            // rules screen before it, an overlay of its own (ROM 0x2DB2A0), has the same table for its row of gloves.
            constexpr uint32_t GLOVES[] = { 0x131DBC, 0x2F3A90 }, MARIO_GLOVE = 0x00200005;
        }

        std::vector<std::pair<gpr, uint8_t>> ram_kept;
        std::vector<MessageWord> words_kept; // the names' messages (NAME_MESSAGES)
        std::vector<std::pair<uint32_t, uint8_t>> rom_kept;

        // The names some minigames draw as pictures, in their purple and yellow letters (Bash 'n' Cash's, Grab Bag's,
        // Crane Game's and Piranha's Pursuit's corners, each read by its player's character): dir 0's files PICTURES +
        // character, Mario to DK, 60x12 as MP2's (mp2::NAME_PICTURES). WALUIGI and DAISY, of MP1's own letters, go
        // after the ROM as it is loaded, and a stand-in's entry in dir 0's file table is its player's while the
        // minigame plays (dress).
        constexpr uint32_t PICTURES = 0x6E;
        uint32_t pictures[WHO]{}; // by who: the file's offset from dir 0's start; 0 none
        uint32_t dir0 = 0;      // dir 0's ROM address

        // The message bank (ROM 0xFCB860, as MP2's: u32 count, each message's u32 offset from the bank; a message its
        // u16 size and its text). MP1 keeps the bank's ROM address at MESSAGE_BANK and a copy of its offsets at
        // *MESSAGE_OFFSETS (func_8005B6D0), by which func_8005B75C finds a message to read from the ROM. The names of
        // the characters there ("Mario" and its NUL), Mario to DK from each of NAME_MESSAGES, are what the board's
        // text says of a player, the end's among it, and what a minigame's pause box heads each side's controls with
        // (0x8007B71C on): Waluigi's and Daisy's go after the ROM as it is loaded, and a stand-in's offsets are made
        // theirs while MP1 plays (dress).
        constexpr gpr MESSAGE_BANK = (gpr)(int32_t)0x800D8910u, MESSAGE_OFFSETS = (gpr)(int32_t)0x800D8918u;
        constexpr int NAME_MESSAGES[] = { 0x2C, 0x32 };
        uint32_t messages[WHO]{}; // by who: the name's message's ROM address; 0 none

        void append_pictures(std::vector<uint8_t>& rom) {
            const uint32_t fs = mp1_guest_dirs::MP1_FS;
            dir0 = fs + rom_u32(rom, fs + 4);
            std::vector<uint8_t> source[mp2::CHARACTERS];
            for (int c = 0; c < mp2::CHARACTERS; c++) {
                source[c] = decoded(guest_dirs::file_bytes(rom, fs, 0, PICTURES + c));
            }
            for (int character = 6; character < WHO; character++) {
                const std::vector<uint8_t> picture = name_picture_for(source, "MP1", picture_name(character));
                if (picture.empty()) {
                    fprintf(stderr, "[combined] MP1: no name picture for %s: its minigames' pictures say the slot's\n",
                        mp3_names[character]);
                    continue;
                }
                rom.resize((rom.size() + 15) & ~(size_t)15);
                pictures[character] = (uint32_t)(rom.size() - dir0);
                std::vector<uint8_t> file(8); // its size, no compression
                put_u32(&file[0], (uint32_t)picture.size());
                rom.insert(rom.end(), file.begin(), file.end());
                rom.insert(rom.end(), picture.begin(), picture.end());
            }
            for (int character = 6; character < WHO; character++) {
                std::string text = mixed_case(full_names[character]);
                text += '\0';
                rom.resize((rom.size() + 15) & ~(size_t)15);
                messages[character] = (uint32_t)rom.size();
                rom.push_back((uint8_t)(text.size() >> 8));
                rom.push_back((uint8_t)text.size());
                rom.insert(rom.end(), text.begin(), text.end());
            }
        }

        // MP1's DataRead finds a file of the dir it keeps by the copy of its file table in RAM, and reads a dir's from
        // the ROM only as it changes dirs: so with dir 0 kept, its copy of the pictures' entries is made the ROM's.
        void kept_pictures(uint8_t* rdram) {
            using namespace mp1_guest_dirs;
            const gpr dirs = (gpr)(int32_t)MEM_W(0, FS_DIRS);
            const uint32_t base = (uint32_t)MEM_W(0, FS_BASE);
            if (mp1_rom == nullptr || (uint32_t)MEM_W(0, KEPT_DIR) != base + (uint32_t)MEM_W(0, dirs)
                || (uint32_t)MEM_W(0, KEPT_COUNT) < PICTURES + mp2::CHARACTERS) {
                return;
            }
            const gpr files = (gpr)(int32_t)MEM_W(0, KEPT_FILES);
            const std::span<const uint8_t> rom(mp1_rom, mp1_rom_size);
            for (uint32_t f = PICTURES; f < PICTURES + mp2::CHARACTERS; f++) {
                MEM_W(4 * f, files) = (int32_t)be32(rom, dir0 + 4 + 4 * f);
            }
        }

        std::string name_of(int character, bool upper, bool padded) {
            std::string name = upper ? mp3_names[character] : mixed_case(mp3_names[character]);
            if (padded && name.size() < 6) {
                name.resize(6, ' ');
            }
            name.resize(NAME_SIZE, '\0');
            return name;
        }

        // MP1's character `stand_in` played by MP3's `character`, in MP1's RDRAM and ROM: so while MP1 runs.
        void dress(uint8_t* rdram, int stand_in, int character) {
            if (stand_in < 0 || stand_in >= (int)std::size(OVERLAY_SLOT) || character < 6) {
                return;
            }
            // The last three winners' banner may have left the pointer at its own copy of the name (mp1-patches/names.c).
            MEM_W(4 * stand_in, UPPER) = (int32_t)(UPPER_MARIO - (uint32_t)stand_in * NAME_SIZE);
            for (const gpr table : { UPPER, MIXED, PADDED }) {
                const uint32_t at = (uint32_t)MEM_W(4 * stand_in, table);
                if (at < 0x80000000u || at >= 0x80800000u - NAME_SIZE) {
                    fprintf(stderr, "[combined] MP1's name %d of 0x%08X is at 0x%08X, not in its RDRAM: left as it is\n",
                        stand_in, (uint32_t)table, at);
                    continue;
                }
                const std::string name = name_of(character, table == UPPER, table == PADDED);
                for (int i = 0; i < NAME_SIZE; i++) {
                    ram_kept.push_back({ (gpr)(int32_t)(at + i), MEM_B(i, (gpr)(int32_t)at) });
                    MEM_B(i, (gpr)(int32_t)at) = (uint8_t)name[i];
                }
            }
            for (const OverlayNames& o : OVERLAY_NAMES) {
                const uint32_t at = o.dk + OVERLAY_SLOT[stand_in];
                if (mp1_rom == nullptr || at + NAME_SIZE > mp1_rom_size) {
                    continue;
                }
                const std::string name = name_of(character, o.upper, false);
                for (int i = 0; i < NAME_SIZE; i++) {
                    mp1_rom_kept.writes(at + i);
                    rom_kept.push_back({ at + i, mp1_rom[at + i] });
                    mp1_rom[at + i] = (uint8_t)name[i];
                }
            }
            {
                using namespace face_lift;
                const uint32_t pointer = WIDE_TABLE + 4 * (uint32_t)stand_in;
                const std::string wide = full_width(character >= EXTRA ? wide_name(character) : mp3_names[character]);
                // Party Extras' BELLTOP after Daisy's; their others are short enough for the stand-in's own string.
                uint32_t slot = character == 6 ? ROOM : character == 7 ? ROOM + SLOT : ROOM + ROOM_SIZE - SLOT;
                uint32_t end = ROOM + ROOM_SIZE;
                if (character >= EXTRA && wide.size() <= OWN_SIZE && mp1_rom != nullptr && pointer + 4 <= mp1_rom_size) {
                    slot = guest_dirs::be32(std::span<const uint8_t>(mp1_rom, mp1_rom_size), pointer) - VRAM + ROM;
                    end = OWN_END;
                }
                if (mp1_rom != nullptr && wide.size() <= SLOT && slot >= ROOM && slot + wide.size() <= end
                    && end <= mp1_rom_size) {
                    uint8_t to[4];
                    put_u32(to, VRAM + (slot - ROM));
                    for (int i = 0; i < 4; i++) {
                        mp1_rom_kept.writes(pointer + i);
                        rom_kept.push_back({ pointer + i, mp1_rom[pointer + i] });
                        mp1_rom[pointer + i] = to[i];
                    }
                    for (size_t i = 0; i < wide.size(); i++) {
                        mp1_rom_kept.writes(slot + (uint32_t)i);
                        rom_kept.push_back({ slot + (uint32_t)i, mp1_rom[slot + i] });
                        mp1_rom[slot + i] = (uint8_t)wide[i];
                    }
                }
                const uint32_t own = MARIO_GLOVE + (uint32_t)stand_in, source = character == 7 ? 2 : 1;
                for (const uint32_t gloves : GLOVES) {
                    if (character >= EXTRA) { // Party Extras' are in the slot's file (append_extra_files)
                        break;
                    }
                    const uint32_t glove = gloves + 4 * (uint32_t)stand_in;
                    if (mp1_rom != nullptr && glove + 4 <= mp1_rom_size
                        && guest_dirs::be32(std::span<const uint8_t>(mp1_rom, mp1_rom_size), glove) == own) {
                        uint8_t to[4];
                        put_u32(to, MARIO_GLOVE + source);
                        for (int i = 0; i < 4; i++) {
                            mp1_rom_kept.writes(glove + i);
                            rom_kept.push_back({ glove + i, mp1_rom[glove + i] });
                            mp1_rom[glove + i] = to[i];
                        }
                    } else {
                        fprintf(stderr, "[combined] MP1's Face Lift's glove of character %d is not at ROM 0x%X: left as"
                            " it is\n", stand_in, glove);
                    }
                }
            }
            const uint32_t entry = dir0 + 4 + 4 * (PICTURES + stand_in);
            if (mp1_rom != nullptr && pictures[character] != 0 && entry + 4 <= mp1_rom_size) {
                uint8_t to[4];
                put_u32(to, pictures[character]);
                for (int i = 0; i < 4; i++) {
                    mp1_rom_kept.writes(entry + i);
                    rom_kept.push_back({ entry + i, mp1_rom[entry + i] });
                    mp1_rom[entry + i] = to[i];
                }
                kept_pictures(rdram);
            }
            const uint32_t bank = (uint32_t)MEM_W(0, MESSAGE_BANK), offsets = (uint32_t)MEM_W(0, MESSAGE_OFFSETS);
            for (const int id : NAME_MESSAGES) {
                const uint32_t n = (uint32_t)(id + stand_in);
                const gpr entry = (gpr)(int32_t)(offsets + 4 * n);
                if (mp1_rom == nullptr || messages[character] == 0 || offsets < 0x80000000u || offsets >= 0x80800000u
                    || (size_t)bank + 8 + 4 * (size_t)n > mp1_rom_size
                    || (uint32_t)MEM_W(0, entry)
                        != guest_dirs::be32(std::span<const uint8_t>(mp1_rom, mp1_rom_size), bank + 4 + 4 * n)) {
                    fprintf(stderr, "[combined] MP1's message 0x%X (bank 0x%08X, its offsets at 0x%08X) not the ROM's:"
                        " the board's text names character %d\n", n, bank, offsets, stand_in);
                    continue;
                }
                words_kept.push_back({ MESSAGE_OFFSETS, entry, offsets, MEM_W(0, entry),
                    (int32_t)(messages[character] - bank) });
                MEM_W(0, entry) = words_kept.back().set;
            }
            fprintf(stderr, "[combined] MP1's names, name picture and board's names of character %d say %s in this"
                " minigame\n", stand_in, mp3_names[character]);
        }

        void undress(uint8_t* rdram) {
            put_back(rdram, words_kept);
            for (auto k = ram_kept.rbegin(); k != ram_kept.rend(); ++k) {
                MEM_B(0, k->first) = k->second;
            }
            for (auto k = rom_kept.rbegin(); k != rom_kept.rend(); ++k) {
                mp1_rom_kept.writes(k->first);
                mp1_rom[k->first] = k->second;
            }
            if (!rom_kept.empty()) {
                kept_pictures(rdram);
            }
            ram_kept.clear();
            rom_kept.clear();
        }
    }
#endif

    // MP2's Item minigames' prizes: five of its items, one of four sets its explanation (overlay 0x5F, func_8010881C)
    // draws at random (the party's flag 0x17 clear, as here) into the list the minigame pays from. The sets are in the
    // overlay's data (u16[4][5] at 0x80113B50, ROM 0x3BCCF0), which MP2 loads from the ROM, so before an Item minigame
    // the items the board can't use (mp3-patches/items.c) are changed there, each to the first of MP2_SPARES not in its
    // set yet. The Bowser Bomb is one every board can, left out where the party has it off. Which they are is read as MP3
    // leaves (minigame.left_out): MP2's memory is in place by here.
    constexpr uint32_t ITEM_SETS = 0x3BCCF0;
    constexpr uint16_t MP2_SETS[4][5] = { { 4, 6, 7, 8, 9 }, { 2, 3, 4, 5, 7 }, { 0, 1, 2, 3, 6 }, { 0, 1, 2, 5, 6 } };
    constexpr uint16_t MP2_SPARES[] = { 5, 4, 7, 8, 6, 0, 2 }; // Warp, Glove, Boo Bell, Suit, Golden, Mushroom, Plunder

    template <typename Write> void item_sets(Write write) {
        auto out = [&](int item) { return (minigame.left_out >> mp3::ITEMS[item] & 1) != 0; };
        if (ITEM_SETS + sizeof(MP2_SETS) > mp2_rom_size) {
            return;
        }
        for (int set = 0; set < 4; set++) {
            for (int i = 0; i < 5; i++) {
                const uint32_t at = ITEM_SETS + 2 * (5 * set + i);
                if ((mp2_rom[at] << 8 | mp2_rom[at + 1]) != MP2_SETS[set][i]) {
                    fprintf(stderr, "[combined] MP2's Item minigame prizes are not at ROM 0x%X: left as they are\n",
                        ITEM_SETS);
                    return;
                }
            }
        }
        const char* test = std::getenv("COMBINED_MP2_ITEM");
        const int paid = test != nullptr && *test != '\0' ? std::atoi(test) : -1;
        for (int i = 0; paid >= 0 && paid < (int)Item::Count && i < 4 * 5; i++) {
            write(ITEM_SETS + 2 * i, (uint8_t)0);
            write(ITEM_SETS + 2 * i + 1, (uint8_t)paid);
        }
        if (paid >= 0) {
            return;
        }
        for (int set = 0; set < 4; set++) {
            uint16_t items[5];
            std::copy(std::begin(MP2_SETS[set]), std::end(MP2_SETS[set]), items);
            for (int i = 0; i < 5; i++) {
                if (!out(items[i])) {
                    continue;
                }
                uint16_t instead = (uint16_t)Item::Mushroom;
                for (const uint16_t spare : MP2_SPARES) {
                    if (!out(spare) && std::find(std::begin(items), std::end(items), spare) == std::end(items)) {
                        instead = spare;
                        break;
                    }
                }
                fprintf(stderr, "[combined] MP2's Item minigame prizes, set %d: item %d, which this board can't use, is %d\n",
                    set, items[i], instead);
                items[i] = instead;
                write(ITEM_SETS + 2 * (5 * set + i), (uint8_t)(instead >> 8));
                write(ITEM_SETS + 2 * (5 * set + i) + 1, (uint8_t)instead);
            }
        }
    }

    // Bowl Over (overlay 0x0E) puts each pin player's head on their pin: its table (ROM 0x143FC0, 72 bytes a dir, Mario's
    // dir 2 to Peach's 7: the dir, the pin's skeleton file, the name of the head's bone in the character's low model,
    // 32 bytes, and the name of the face dummy in the pin's file, 32) is found by the character's row's dir, and the
    // head joined to the pin by the two names. A guest's dir of the slot (guest_dirs::slot_dirs) names its head as the
    // slot's character, but its pin (guest_files) is Luigi's or Peach's, with its dummy's name: so the stand-in's entry
    // takes Luigi's or Peach's dummy's name, else the pin is drawn headless, its dummy a bare box.
    // Its rules (the explanation's overlay 0x5F, ROM 0x3AB9A0 at 0x80102800) draw the pins with their heads again, by
    // their own table (ROM 0x3BD0E4, 12 bytes a character, Mario's to DK's: the pin's file, 0x0B on, and pointers to the
    // same two names): so there the stand-in's row takes Luigi's or Peach's dummy's pointer, else its pin stands faceless.
    // Party Extras' characters' pins are Luigi's file in every slot (extra_files), so theirs take Luigi's dummy too.
    constexpr int BOWL_OVER = 0x0F; // MP2's minigame
    constexpr uint32_t BOWL_OVER_HEADS = 0x143FC0, BOWL_OVER_ROW = 72, BOWL_OVER_NAMES = 8, BOWL_OVER_NAME = 32;
    constexpr uint32_t BOWL_OVER_RULES = 0x3BD0E4, BOWL_OVER_RULES_ROW = 12, BOWL_OVER_RULES_DUMMY = 8, BOWL_OVER_PIN = 0x0B;
    constexpr uint32_t EXPLANATION_ROM = 0x3AB9A0, EXPLANATION_VRAM = 0x80102800, EXPLANATION_SIZE = 0x125C0;

    template <typename Write> void bowl_over_heads(uint8_t* rdram, Write write) {
        if (BOWL_OVER_HEADS + 6 * BOWL_OVER_ROW > mp2_rom_size) {
            return;
        }
        auto row = [](int dir) { return BOWL_OVER_HEADS + BOWL_OVER_ROW * (uint32_t)(dir - 2); };
        for (int dir = 2; dir <= 7; dir++) {
            if (guest_dirs::be32({ mp2_rom, mp2_rom_size }, row(dir)) != (uint32_t)dir) {
                fprintf(stderr, "[combined] Bowl Over's pin heads are not at ROM 0x%X: left as they are\n", BOWL_OVER_HEADS);
                return;
            }
        }
        const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
        bool rules = BOWL_OVER_RULES + mp2::CHARACTERS * BOWL_OVER_RULES_ROW <= mp2_rom_size;
        uint32_t dummies[mp2::CHARACTERS]{}; // the rules' own pointers, as the names
        for (int c = 0; rules && c < mp2::CHARACTERS; c++) {
            const uint32_t at = BOWL_OVER_RULES + BOWL_OVER_RULES_ROW * (uint32_t)c;
            dummies[c] = guest_dirs::be32(rom, at + BOWL_OVER_RULES_DUMMY);
            rules = guest_dirs::be32(rom, at) == BOWL_OVER_PIN + (uint32_t)c && dummies[c] >= EXPLANATION_VRAM
                && dummies[c] < EXPLANATION_VRAM + EXPLANATION_SIZE;
        }
        if (!rules) {
            fprintf(stderr, "[combined] Bowl Over's rules' pin heads are not at ROM 0x%X: left as they are\n", BOWL_OVER_RULES);
        }
        auto rules_row = [&](int dir) { return (int)guest_dirs::be32(rom, row(dir) + 4) - (int)BOWL_OVER_PIN; };
        char names[8][2 * BOWL_OVER_NAME + 1]{}; // the ROM's own, as one stand-in's entry may be another's source
        for (int dir = 2; dir <= 7; dir++) {
            memcpy(names[dir], &mp2_rom[row(dir) + BOWL_OVER_NAMES], 2 * BOWL_OVER_NAME);
        }
        // The slot `c`'s pin, made from the one of `source_dir`, takes `name`'s head on that one's dummy.
        auto take = [&](int c, int source_dir, const char* name) {
            const int dir = (int)((uint32_t)MEM_W(0, guest_dirs::CHARACTER_TABLE + c * guest_dirs::ROW_SIZE) >> 16);
            if (dir < 2 || dir > 7 || dir == source_dir) {
                return;
            }
            for (uint32_t i = BOWL_OVER_NAME; i < 2 * BOWL_OVER_NAME; i++) {
                write(row(dir) + BOWL_OVER_NAMES + i, (uint8_t)names[source_dir][i]);
            }
            fprintf(stderr, "[combined] Bowl Over: dir %d's pin takes %s's head on its dummy %s\n", dir, name,
                names[source_dir] + BOWL_OVER_NAME);
            const int mine = rules_row(dir), source = rules_row(source_dir);
            if (rules && mine >= 0 && mine < mp2::CHARACTERS && source >= 0 && source < mp2::CHARACTERS) {
                uint8_t to[4];
                put_u32(to, dummies[source]);
                for (int i = 0; i < 4; i++) {
                    write(BOWL_OVER_RULES + BOWL_OVER_RULES_ROW * (uint32_t)mine + BOWL_OVER_RULES_DUMMY + i, to[i]);
                }
                fprintf(stderr, "[combined] Bowl Over's rules: pin 0x%X takes %s's head on pin 0x%X's dummy\n",
                    BOWL_OVER_PIN + mine, name, BOWL_OVER_PIN + source);
            }
        };
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            if (extra_in[c] >= 0) {
                take(c, 3, extra_guests::name(extra_in[c])); // Luigi's (extra_files)
                continue;
            }
            for (const guest_dirs::Guest& g : guest_dirs::guests) {
                if (g.mp3_character == stand_in[c] && g.dirs[c] != 0) {
                    take(c, g.source_dir, g.name);
                }
            }
        }
    }

    // Rows of tables by character in a minigame's overlay data (each its ROM offset and row size): a stand-in's row
    // made its guest's source's (Luigi's for Waluigi, Peach's for Daisy) by `write`, for the minigame's `what`; but a
    // table's `kept`, if not 0, the offset in its row of a word left the stand-in's own.
    struct Rows { uint32_t at, size, kept = 0; };
    template <typename Write> void source_rows(Write write, std::initializer_list<Rows> tables, const char* what) {
        constexpr int DIRS[mp2::CHARACTERS] = { 2, 3, 7, 4, 5, 6 }; // each character's dir: Mario's to DK's
        // The ROM's own, as one stand-in's row may be another's source.
        std::vector<std::vector<uint8_t>> own;
        for (const Rows& t : tables) {
            own.emplace_back(mp2_rom + t.at, mp2_rom + t.at + mp2::CHARACTERS * t.size);
        }
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            for (const guest_dirs::Guest& g : guest_dirs::guests) {
                const int source = (int)(std::find(std::begin(DIRS), std::end(DIRS), g.source_dir) - DIRS);
                if (g.mp3_character != stand_in[c] || g.dirs[c] == 0 || source == c || source >= mp2::CHARACTERS) {
                    continue;
                }
                size_t k = 0;
                for (const Rows& t : tables) {
                    for (uint32_t i = 0; i < t.size; i++) {
                        if (t.kept == 0 || i / 4 != t.kept / 4) {
                            write(t.at + t.size * c + i, own[k][t.size * source + i]);
                        }
                    }
                    k++;
                }
                fprintf(stderr, "[combined] %s: MP2's character %d's are %s's source's\n", what, c, g.name);
            }
        }
    }

    // Shy Guy Says (minigame 0x36, its overlay at ROM 0x246110, 0x80102800) puts flags in its players' hands: for each
    // player it finds the two hand meshes in the character's model by the names in a table in its data (ROM
    // SHY_GUY_HANDS, 0x80109DC8: two of 32 bytes a character, Mario's to DK's, Luigi's "c001_000-migi-te2_2" and
    // "-te2_3"), and draws each from a model of dir 0x41 (four by character, their numbers in SHY_GUY_FLAGS,
    // 0x80109F48: 16 bytes a character), a gloved hand holding a flag, in that mesh's place. A stand-in kept its
    // character's names, which a guest's model has none of (Waluigi's hands are MP3's "c001_000-migi-te2_2", Daisy's
    // "C002_000b-bmerge14", as MP2's Luigi's and Peach's), so nothing was found and they held no flags (issue #223).
    // While it plays, the stand-in's names are their source's (Luigi's for Waluigi, Peach's for Daisy), and its four
    // flag models the guest's (guest_files' "Shy Guy Says (flag hands)": Luigi's with Waluigi's sleeves, Peach's
    // turned Daisy's), its row of their numbers left its own.
    constexpr int SHY_GUY_SAYS = 0x36; // MP2's minigame
    constexpr uint32_t SHY_GUY_HANDS = 0x24D6D8, SHY_GUY_FLAGS = 0x24D858;
    // Its rules (the explanation's overlay 0x60, ROM 0x3BDF60 at 0x80102800) show the players with their flags too, and
    // hang each by two names (func_8010FA50): the hand's in the player's model and the hand's in the flag model. Both are
    // tables of pointers, two a character (ROM SHY_GUY_RULES_HANDS and SHY_GUY_RULES_FLAGS), into one room of names. So
    // that room is filled anew with those the four players need (shy_guy_says_rules), as Face Lift's is (issue #758).
    constexpr uint32_t SHY_GUY_RULES_HANDS = 0x3CF47C, SHY_GUY_RULES_FLAGS = 0x3CF4AC;
    constexpr uint32_t SHY_GUY_RULES_ROOM = 0x3CFEE0, SHY_GUY_RULES_ROOM_SIZE = 0xE8;
    constexpr uint32_t SHY_GUY_RULES_VRAM = 0x80102800 - 0x3BDF60; // from the overlay's ROM address to its RDRAM one
    // Mecha-Marathon (minigame 0x29, its overlay at ROM 0x1F1540, 0x80102800) gives each player the motions of a row
    // of its data (ROM MECHA_MARATHON_MOTIONS, 0x80108068: eight words a character, Mario's to DK's), each a file of
    // the character's dir but the second, the winding up of the Mecha Fly Guy: a file of its dir 0x35 (0x22 + the
    // character), a model with a motion (MTN1) made for that character's skeleton. A stand-in played its character's:
    // Daisy in Mario's slot wound up with Mario's 13 joints on her 16 and was drawn bent at the waist into her dress,
    // Waluigi with Mario's arms in the Fly Guy (#223). The row's seventh, 0x55 for Peach and Yoshi and 0x56 for the
    // rest, is another the stand-in's too. While it plays, the stand-in's row is the source's but for the second, whose
    // file is made the source's (guest_files' "Mecha-Marathon (winding up)").
    constexpr int SLOT_CAR_DERBY = 0x35;
    constexpr int MECHA_MARATHON = 0x29;
    constexpr uint32_t MECHA_MARATHON_MOTIONS = 0x1F6DA8;

    template <typename Write> void shy_guy_says_hands(Write write) {
        constexpr char LUIGI[] = "c001_000-migi-te2_2";
        if (SHY_GUY_FLAGS + mp2::CHARACTERS * 0x10 > mp2_rom_size
            || memcmp(&mp2_rom[SHY_GUY_HANDS + 0x40], LUIGI, sizeof(LUIGI)) != 0) {
            fprintf(stderr, "[combined] Shy Guy Says' hands are not at ROM 0x%X: left as they are\n", SHY_GUY_HANDS);
            return;
        }
        source_rows(write, { { SHY_GUY_HANDS, 0x40 } }, "Shy Guy Says (hands)");
        // Party Extras' characters' own hands, the right one first.
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            for (int left = 0; extra_in[c] >= 0 && left < 2; left++) {
                const std::string hand = extra_guests::hand(extra_in[c], left == 0);
                for (uint32_t i = 0; !hand.empty() && i < 0x20; i++) {
                    write(SHY_GUY_HANDS + 0x40 * c + 0x20 * left + i, i < hand.size() && i < 0x1F ? (uint8_t)hand[i] : 0);
                }
            }
        }
    }

    // After shy_guy_says_hands, whose table has the names of each player's own hands by then.
    template <typename Write> void shy_guy_says_rules(Write write) {
        constexpr int DIRS[mp2::CHARACTERS] = { 2, 3, 7, 4, 5, 6 }; // each character's dir: Mario's to DK's
        constexpr int LUIGI = 1; // whose flag models Party Extras' characters' are made from (extra_files)
        const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
        if (SHY_GUY_RULES_ROOM + SHY_GUY_RULES_ROOM_SIZE > mp2_rom_size) {
            return;
        }
        std::string flags[mp2::CHARACTERS][2]; // the names in each character's flag models, the right hand's first
        for (int i = 0; i < 2 * mp2::CHARACTERS; i++) {
            for (const uint32_t table : { SHY_GUY_RULES_HANDS, SHY_GUY_RULES_FLAGS }) {
                const uint32_t at = guest_dirs::be32(rom, table + 4 * i) - SHY_GUY_RULES_VRAM;
                if (at < SHY_GUY_RULES_ROOM || at >= SHY_GUY_RULES_ROOM + SHY_GUY_RULES_ROOM_SIZE) {
                    fprintf(stderr, "[combined] Shy Guy Says' rules' hands are not at ROM 0x%X: left as they are\n", table);
                    return;
                }
                flags[i / 2][i % 2] = (const char*)&mp2_rom[at]; // the flags' table last
            }
        }
        std::string room;
        auto pointer = [&](const std::string& name) {
            const std::string ended = name + '\0';
            size_t at = room.find(ended);
            if (at == std::string::npos) {
                at = room.size();
                room += ended;
            }
            return SHY_GUY_RULES_ROOM + SHY_GUY_RULES_VRAM + (uint32_t)at;
        };
        uint32_t pointers[mp2::CHARACTERS][2][2]{}; // a slot's hands', then its flags'
        bool any = false;
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            if (!played[c]) { // nobody reads its names: they take no room
                continue;
            }
            int from = c;
            for (const guest_dirs::Guest& g : guest_dirs::guests) {
                if (g.mp3_character == stand_in[c] && g.dirs[c] != 0) {
                    from = (int)(std::find(std::begin(DIRS), std::end(DIRS), g.source_dir) - DIRS);
                }
            }
            from = extra_in[c] >= 0 ? LUIGI : from < mp2::CHARACTERS ? from : c;
            any = any || shown(c) >= 6;
            for (int i = 0; i < 2; i++) {
                pointers[c][0][i] = pointer((const char*)&mp2_rom[SHY_GUY_HANDS + 0x40 * c + 0x20 * i]);
                pointers[c][1][i] = pointer(flags[from][i]);
            }
        }
        if (!any) {
            return;
        }
        if (room.size() > SHY_GUY_RULES_ROOM_SIZE) {
            fprintf(stderr, "[combined] Shy Guy Says' rules' hands take %zu bytes, more than their room: left as they are\n",
                room.size());
            return;
        }
        for (uint32_t i = 0; i < room.size(); i++) {
            write(SHY_GUY_RULES_ROOM + i, (uint8_t)room[i]);
        }
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            for (int i = 0; played[c] && i < 4; i++) {
                uint8_t to[4];
                put_u32(to, pointers[c][i / 2][i % 2]);
                for (int k = 0; k < 4; k++) {
                    write((i < 2 ? SHY_GUY_RULES_HANDS : SHY_GUY_RULES_FLAGS) + 8 * c + 4 * (i % 2) + k, to[k]);
                }
            }
        }
        fprintf(stderr, "[combined] Shy Guy Says' rules: the players' hands, in %zu bytes of names\n", room.size());
    }

    template <typename Write> void mecha_marathon_motions(Write write) {
        constexpr uint8_t LUIGI[0x20] = { 0, 0, 0, 0, 0, 0, 0, 0x23, 0, 0, 0, 2, 0, 0, 0, 0x0F, 0, 0, 0, 0x4E, 0, 0, 0,
            0x4F, 0, 0, 0, 0x56, 0, 0, 0, 1 };
        if (MECHA_MARATHON_MOTIONS + mp2::CHARACTERS * 0x20 > mp2_rom_size
            || memcmp(&mp2_rom[MECHA_MARATHON_MOTIONS + 0x20], LUIGI, sizeof(LUIGI)) != 0) {
            fprintf(stderr, "[combined] Mecha-Marathon's motions are not at ROM 0x%X: left as they are\n",
                MECHA_MARATHON_MOTIONS);
            return;
        }
        const std::vector<uint8_t> marios(mp2_rom + MECHA_MARATHON_MOTIONS, mp2_rom + MECHA_MARATHON_MOTIONS + 0x20);
        source_rows(write, { { MECHA_MARATHON_MOTIONS, 0x20, 4 } }, "Mecha-Marathon (motions)");
        // Party Extras' characters' movements are Mario's made over, so his row; the second is the slot's file as theirs.
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            for (uint32_t i = 0; extra_in[c] >= 0 && i < 0x20; i++) {
                if (i / 4 != 1) {
                    write(MECHA_MARATHON_MOTIONS + 0x20 * c + i, marios[i]);
                }
            }
        }
    }

    // Face Lift (minigame 0x0C, its overlay at ROM 0x1CFB60, 0x80102800) draws each player's name in their corner as
    // MP1's does (mp1_names::face_lift): full-width, by a table of pointers by character (Mario to DK) in its data. It
    // has no names it doesn't read, and a string's 12 bytes are too few for WALUIGI's 15, so the six strings' room is
    // filled anew: each name the six slots need once, one right after another, and the pointers made theirs. With both
    // guests they take 64 of the 68 bytes. MP2 reads a name a byte at a time, so one may start at an odd address.
    constexpr int FACE_LIFT = 0x0C;
    constexpr uint32_t FACE_LIFT_VRAM = 0x7FF32CA0u; // from the overlay's ROM address to its RDRAM one
    constexpr uint32_t FACE_LIFT_NAMES = 0x1D6D84, FACE_LIFT_ROOM = 0x1D6E70, FACE_LIFT_ROOM_SIZE = 0x44;

    template <typename Write> void face_lift_names(Write write) {
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            const std::string own = full_width(mp3_names[c]);
            const uint32_t at = FACE_LIFT_NAMES + 4 * c < mp2_rom_size - 4
                ? guest_dirs::be32(std::span<const uint8_t>(mp2_rom, mp2_rom_size), FACE_LIFT_NAMES + 4 * c)
                    - FACE_LIFT_VRAM : 0;
            if (at < FACE_LIFT_ROOM || at + own.size() > FACE_LIFT_ROOM + FACE_LIFT_ROOM_SIZE
                || at + own.size() > mp2_rom_size || memcmp(&mp2_rom[at], own.data(), own.size()) != 0) {
                fprintf(stderr, "[combined] Face Lift's names are not at ROM 0x%X: left as they are\n", FACE_LIFT_ROOM);
                return;
            }
        }
        std::string room;
        uint32_t pointers[mp2::CHARACTERS];
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            if (!played[c]) { // nobody reads it: it takes no room
                pointers[c] = 0;
                continue;
            }
            const std::string name = full_width(shown(c) >= EXTRA ? wide_name(shown(c))
                : mp3_names[stand_in[c] >= 6 ? stand_in[c] : c]);
            size_t at = room.find(name); // two players may both be Waluigi, whose name ends in LUIGI
            if (at == std::string::npos) {
                at = room.size();
                room += name;
            }
            pointers[c] = FACE_LIFT_ROOM + FACE_LIFT_VRAM + (uint32_t)at;
        }
        if (room.size() > FACE_LIFT_ROOM_SIZE) {
            fprintf(stderr, "[combined] Face Lift's names take %zu bytes, more than their room: left as they are\n",
                room.size());
            return;
        }
        std::replace(std::begin(pointers), std::end(pointers), 0u, FACE_LIFT_ROOM + FACE_LIFT_VRAM);
        room.resize(FACE_LIFT_ROOM_SIZE, '\0');
        for (uint32_t i = 0; i < FACE_LIFT_ROOM_SIZE; i++) {
            write(FACE_LIFT_ROOM + i, (uint8_t)room[i]);
        }
        for (int c = 0; c < mp2::CHARACTERS; c++) {
            uint8_t to[4];
            put_u32(to, pointers[c]);
            for (int i = 0; i < 4; i++) {
                write(FACE_LIFT_NAMES + 4 * c + i, to[i]);
            }
            if (shown(c) >= 6) {
                fprintf(stderr, "[combined] Face Lift (names): MP2's %s's is %s\n", mp3_names[c], mp3_names[shown(c)]);
            }
        }
    }

    // The ROM's bytes stand_in_rom changed, each with its own, to be put back; and MP2's RDRAM's (its main data's).
    std::vector<std::pair<uint32_t, uint8_t>> rom_kept;
    std::vector<std::pair<gpr, uint8_t>> ram_kept;

    // Rock, Paper, Mario (Bowser Land's Duel, overlay 0x4A) brings Mario, Peach and Bowser out of its pipes, whoever
    // plays: by rows 0, 2 and 6 of MP2's model table and three lists of motions of the overlay's (func_80102CA0), with
    // Mario's and Peach's own dirs. Someone else in Mario's or Peach's slot has that dir (guest_dirs), and came out of
    // the pipe in their place. So that row and that list are given the number of a dir the duel has no file of, which
    // is the character's own dir, as the ROM has it, meanwhile. The duellists are of other rows (0x60 and on).
    // The one out of the pipe also speaks, by the numbers of their own lines (0x103 and 0x111, and their slot), which
    // are a stand-in's in that slot: left theirs. The duel's winner cheers with 0x103 too, by their player, so a
    // stand-in's are moved to two lines nobody says here.
    constexpr int ROCK_PAPER_MARIO = 0x40;
    struct PipeCharacter {
        int slot;
        int spare;      // the dir that is theirs meanwhile: Shy Guy Says' and Looney Lumberjacks'
        uint32_t list;  // their motions in the overlay, in the ROM: a count and that many files, 0 none
        uint32_t files[4];
    };
    constexpr PipeCharacter PIPE_CHARACTERS[] = {
        { 0, 0x41, 0x325138, { 0x00020000, 0x00020003, 0x00020005, 0x00020008 } },
        { 2, 0x45, 0x32514C, { 0x00070000, 0x0007004E, 0, 0x00070055 } },
    };
    constexpr struct { uint16_t line, spare; } PIPE_LINES[] = { { 0x103, 0x1B8 }, { 0x111, 0x1DF } };
    constexpr gpr MODEL_TABLE = addr(0x800CB160); // a model's file, its shadow's, its scale and its shadow's a row
    constexpr int MODEL_TABLE_ROW = 0x10, LOW_MODEL = 0xD3;

    template <typename Write> void pipe_characters(uint8_t* rdram, Write write) {
        const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
        auto write_ram = [&](gpr at, uint32_t word) {
            for (int i = 0; i < 4; i++) {
                ram_kept.push_back({ at + i, MEM_BU(i, at) });
                MEM_B(i, at) = (uint8_t)(word >> (24 - 8 * i));
            }
        };
        for (const PipeCharacter& p : PIPE_CHARACTERS) {
            if (stand_in[p.slot] < 0 && extra_in[p.slot] < 0) {
                continue; // nobody else has their dir
            }
            const uint32_t dir = guest_dirs::MP2_SLOT_DIRS[p.slot];
            const gpr model = MODEL_TABLE + p.slot * MODEL_TABLE_ROW;
            bool ours = (uint32_t)MEM_W(0, model) == (dir << 16 | LOW_MODEL) && guest_dirs::be32(rom, p.list) == 4;
            for (uint32_t i = 0; i < 4; i++) {
                ours = ours && guest_dirs::be32(rom, p.list + 4 + 4 * i) == p.files[i];
            }
            if (!ours) {
                fprintf(stderr, "[combined] Rock, Paper, Mario: MP2's %s's files are not where they are in the US ROM:"
                    " left as they are\n", mp3_names[p.slot]);
                continue;
            }
            write_ram((gpr)(int32_t)MEM_W(0, mp2::FS_DIRS) + p.spare * 4, guest_dirs::be32(rom, mp2::FS + 4 + 4 * dir));
            write_ram(model, (uint32_t)p.spare << 16 | LOW_MODEL);
            for (uint32_t i = 0; i < 4; i++) {
                if (p.files[i] != 0) {
                    write(p.list + 4 + 4 * i, 0);
                    write(p.list + 4 + 4 * i + 1, (uint8_t)p.spare);
                }
            }
            for (const auto& l : PIPE_LINES) {
                guest_voices::move(l.line, l.spare, p.slot);
            }
            fprintf(stderr, "[combined] Rock, Paper, Mario: the pipe's %s is MP2's own\n", mp3_names[p.slot]);
        }
    }

    // The names a minigame reads from the ROM, as minigame_names: dir 0's entries for a stand-in's slot's name picture
    // and its board text's name made the stand-in's, and Chance Time's own name for the slot; or, !theirs, MP2's own
    // again. MP2 reads them after the handover (a picture by its entry, as it is first drawn; the name with Chance
    // Time's overlay). In MP2's RDRAM, so while MP2 is the slot running, as DataRead's cache of dir 0's entries is made
    // the ROM's.
    void stand_in_rom(uint8_t* rdram, bool theirs) {
        if (mp2_rom == nullptr) {
            return;
        }
        if (!theirs) {
            for (auto at = rom_kept.rbegin(); at != rom_kept.rend(); at++) {
                mp2_rom_kept.writes(at->first);
                mp2_rom[at->first] = at->second;
            }
            rom_kept.clear();
            for (auto at = ram_kept.rbegin(); at != ram_kept.rend(); at++) {
                MEM_B(0, at->first) = at->second;
            }
            ram_kept.clear();
        }
        auto write = [](uint32_t at, uint8_t value) {
            if (at < mp2_rom_size) {
                mp2_rom_kept.writes(at);
                rom_kept.push_back({ at, mp2_rom[at] });
                mp2_rom[at] = value;
            }
        };
        const uint32_t dir0 = mp2::FS + ((uint32_t)mp2_rom[mp2::FS + 4] << 24 | mp2_rom[mp2::FS + 5] << 16
            | mp2_rom[mp2::FS + 6] << 8 | mp2_rom[mp2::FS + 7]);
        for (int c = 0; theirs && c < mp2::CHARACTERS; c++) {
            const int who = shown(c);
            if (who < 6) {
                continue;
            }
            const uint32_t entry = dir0 + 4 + 4 * (mp2::NAME_PICTURES + c);
            if (name_picture[who] != 0) {
                uint8_t to[4];
                put_u32(to, name_picture[who]);
                for (int i = 0; i < 4; i++) {
                    write(entry + i, to[i]);
                }
            }
            const char* name = mp3_names[who];
            if ((int)strlen(name) < mp2::CHANCE_TIME_NAME_SIZE[c]) {
                for (int i = 0; i < mp2::CHANCE_TIME_NAME_SIZE[c]; i++) {
                    write(mp2::CHANCE_TIME_NAMES[c] + i, i < (int)strlen(name) ? name[i] : 0);
                }
            }
            // MP2's text's name for the slot, a board scene's ("goes to YOSHI!", "YOSHI is First.", Bowser's "Well,
            // well, well! YOSHI!") and a minigame's pause box's (each side's names over its controls): the picture's
            // entry in dir 0 made the stand-in's, and the room its row gives it, in MP2's main data, made the
            // picture's.
            const gpr row = mp2::WINDOW_NAMES + mp2::WINDOW_NAME_ROW * c;
            if (window_name[who] != 0
                && MEM_W(mp2::WINDOW_NAME_FILE, row) == mp2::WINDOW_NAME_FILES[c]) {
                uint8_t to[4];
                put_u32(to, window_name[who]);
                for (int i = 0; i < 4; i++) {
                    write(dir0 + 4 + 4 * mp2::WINDOW_NAME_FILES[c] + i, to[i]);
                }
                ram_kept.push_back({ row + mp2::WINDOW_NAME_WIDTH, MEM_BU(mp2::WINDOW_NAME_WIDTH, row) });
                MEM_B(mp2::WINDOW_NAME_WIDTH, row) = window_name_width[who];
            }
            fprintf(stderr, "[combined] MP2's %s's name picture, Chance Time name and text's name are %s's in this"
                " minigame\n", mp3_names[c], name);
        }
        if (theirs && minigame.kind == Kind::Item) {
            item_sets(write);
        }
        // MP2's opening of a board (issue 613): the players first run past as their own models and come back as the
        // board's costume's (func_8005DFE8_5EBE8), so their own stay. Bowser Land's never changes them: there a worn
        // costume is on all through.
        constexpr int BOWSER_LAND = 5;
        const bool own_kept = minigame.kind == Kind::Scene && minigame.game == 2 && minigame.id == mp2::OPENING &&
            minigame.pot != BOWSER_LAND;
        for (int i = 0; theirs && i < 4; i++) {
            const int character = minigame.players[i].character;
            if (player_extras()[character] >= 0) { // Party Extras' have none
                continue;
            }
            for (int c = 0; c < mp2::CHARACTERS; c++) { // the slot they play in: their own, or a stand-in's
                if (stand_in[c] == character || (c == character && stand_in[c] < 0)) {
                    party_costumes::dress_mp2({ mp2_rom, mp2_rom_size }, c, character,
                        minigame.players[i].costume, own_kept, write);
                }
            }
        }
        if (theirs) {
            guest_files::dress(stand_in, write);
            chance_icons::dress(stand_in, extra_in, write);
            shell_icons::dress(stand_in, extra_in, write);
            for (int c = 0; c < mp2::CHARACTERS; c++) {
                slot_pictures::dress(slot_pictures::MP2, c, stand_in[c], extra_in[c], write,
                    [&](int dir, int file, uint32_t entry) {
                        const uint32_t at = mp2::FS + guest_dirs::be32({ mp2_rom, mp2_rom_size }, mp2::FS + 4 + 4 * dir)
                            + 4 + 4 * file;
                        for (int i = 0; i < 4; i++) {
                            write(at + i, (uint8_t)(entry >> (24 - 8 * i)));
                        }
                    });
            }
            extra_files::dress(extra_in, write);
        }
        if (theirs && minigame.kind == Kind::OneVsThree && minigame.id == BOWL_OVER) {
            bowl_over_heads(rdram, write);
        }
        if (theirs && minigame.kind == Kind::FourPlayer && minigame.id == SHY_GUY_SAYS) {
            shy_guy_says_hands(write);
            shy_guy_says_rules(write);
        }
        for (int c = 0; theirs && is_minigame(minigame.kind) && minigame.id == SLOT_CAR_DERBY && c < mp2::CHARACTERS; c++) {
            extra_pieces::slot_car_heads({ mp2_rom, mp2_rom_size }, extra_pieces::MP2_SLOT_CAR_HEADS, c, extra_in[c],
                [&](uint32_t at, uint32_t word) {
                    for (uint32_t i = 0; i < 4; i++) {
                        write(at + i, (uint8_t)(word >> (24 - 8 * i)));
                    }
                });
        }
        if (theirs && minigame.kind == Kind::FourPlayer && minigame.id == MECHA_MARATHON) {
            mecha_marathon_motions(write);
        }
        if (theirs && minigame.kind == Kind::Battle && minigame.id == FACE_LIFT) {
            face_lift_names(write);
        }
        if (theirs && minigame.kind == Kind::Duel && minigame.id == ROCK_PAPER_MARIO) {
            pipe_characters(rdram, write);
        }
        // DataRead's kept file table (of dir 0, or of one guest_files changed), the ROM's as it is now: the whole of
        // the kept dir's, when it has as many files as the table. Not when none is kept yet: DataInit leaves the file
        // system's own start kept, its table DataDirTbl itself, which holds guest_dirs' dirs and no entry of the ROM's
        // to take (made the ROM's, the stand-ins would be themselves; MP2 parked from its boot keeps none).
        const uint32_t cached = (uint32_t)MEM_W(0, mp2::FS_DIR), base = (uint32_t)MEM_W(0, mp2::FS_BASE);
        const uint32_t files = (uint32_t)MEM_W(0, mp2::FS_FILES), count = (uint32_t)MEM_W(0, guest_dirs::FS_FILE_MAX);
        const size_t dir = mp2::FS + (size_t)(cached - base);
        const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
        auto in_rdram = [](uint32_t at, uint32_t size) { return at >= 0x80000000u && at + size <= 0x80800000u; };
        if (cached <= base || count == 0 || count > 0x1000 || !in_rdram(files, 4 * count)
            || dir + 4 + 4 * (size_t)count > mp2_rom_size || guest_dirs::be32(rom, dir) != count) {
            return;
        }
        for (uint32_t f = 0; f < count; f++) {
            MEM_W(4 * f, (gpr)(int32_t)files) = (int32_t)guest_dirs::be32(rom, dir + 4 + 4 * f);
        }
    }

    // Toad Bandstand's sticks those of the one who plays MP2's character `c`, in the ROM and, if that dir is the one kept,
    // in DataRead's table of it (stand_in_rom, which puts the ROM's back).
    void toad_bandstand_sticks(uint8_t* rdram, int c) {
        using namespace toad_bandstand;
        if (mp2_rom == nullptr || c < 0 || c >= mp2::CHARACTERS) {
            return;
        }
        const std::span<const uint8_t> rom(mp2_rom, mp2_rom_size);
        const uint32_t dir = guest_dirs::be32(rom, mp2::FS + 4 + 4 * DIR), table = mp2::FS + dir;
        const size_t whose = holder(stand_in[c], extra_in[c]);
        const bool kept = (uint32_t)MEM_W(0, mp2::FS_DIR) == (uint32_t)MEM_W(0, mp2::FS_BASE) + dir
            && (uint32_t)MEM_W(0, guest_dirs::FS_FILE_MAX) == guest_dirs::be32(rom, table);
        const gpr files = (gpr)(int32_t)MEM_W(0, mp2::FS_FILES);
        for (uint32_t i = 0; i < STICKS; i++) {
            const uint32_t at = sticks[whose][i] != 0 ? sticks[whose][i] : sticks[OWN][i], entry = table + 4 + 4 * (STICK + i);
            if (at == 0 || guest_dirs::be32(rom, entry) == at - table) {
                continue;
            }
            for (uint32_t b = 0; b < 4; b++) {
                mp2_rom_kept.writes(entry + b);
                rom_kept.push_back({ entry + b, mp2_rom[entry + b] });
                mp2_rom[entry + b] = (uint8_t)((at - table) >> (24 - 8 * b));
            }
            if (kept) {
                MEM_W(4 * (STICK + i), files) = (int32_t)(at - table);
            }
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
        static bool taken = false; // as MP2's
        if (!taken) {
            taken = true;
            recomp::register_game(entry);
            mp1_guest_dirs::take_mp3_files(); // on MP3's thread (combined_boot_guests), its ROM in place
            mp1_voices::take_mp3_waves();
        }
        recomp::slots::set_slot_game(mp1::SLOT, mp1_game_id, register_mp1);
        ultramodern::slots::set_frames_remaining(mp1::SLOT, mp2_frames_remaining);
        mp1_state = Guest::Booting;
        mark = std::chrono::steady_clock::now();
        switch_slot(rdram, mp1::SLOT, "MP1's boot");
    }
#endif

    // Whether a guest's minigame is paused, as its own check has it: bit 0 of its pause object's byte 0x4C.
    bool paused(uint8_t* rdram, gpr pause) {
        const gpr object = (int32_t)MEM_W(0, pause);
        return object != 0 && (MEM_BU(0x4C, object) & 1) != 0;
    }

    // Each picture a game shows (its osViSwapBuffer, on its scheduler's thread, once the picture is drawn).
    void frame_hook(uint8_t* rdram) {
        const int slot = ultramodern::slots::active();
        frames[slot]++;
        if (slot == 0 && frames[slot] == 300) {
            combined_launcher_start_went_well();
        }
        if (slot == 1) {
            guest_voices::apply(rdram);
            const int32_t overlay = (int32_t)MEM_W(0, mp2::OMOVL);
            if (mp2_state == Guest::Playing) {
                if (overlay == mp2::explanation(1) || overlay == mp2::explanation(30) || overlay == mp2::TYPE_CHOICE) {
                    combined_room_books::explanation_frame();
                } else {
                    combined_room_books::frame(rdram, overlay, paused(rdram, mp2::PAUSE));
                }
            }
        }
#if COMBINED_WITH_MP1
        if (slot == mp1::SLOT) {
            mp1_voices::apply(rdram);
            const int32_t overlay = (int32_t)MEM_W(0, mp1::OMOVL);
            if (mp1_state == Guest::Playing) {
                if (overlay == mp1::INSTRUCTIONS) {
                    combined_room_books::explanation_frame();
                } else {
                    combined_room_books::frame(rdram, overlay, paused(rdram, mp1::PAUSE));
                }
            }
        }
#endif
    }

    // Each buffer any game queues: the first after a switch silenced, MP3's music mixed into MP1's under its scenes,
    // then the switches' steps eased. False: not to be queued.
    bool audio_mix(int16_t* samples, size_t sample_count) {
#if COMBINED_WITH_MP1
        const bool in_mp3 = ultramodern::slots::active() == 0;
        const bool goes_on = in_mp3 && mp3_music::goes_on;
#else
        const bool goes_on = false;
#endif
        if (!sound_join::settle(samples, sample_count, goes_on)) {
            return false;
        }
#if COMBINED_WITH_MP1
        mp3_music::mix(samples, sample_count);
#endif
        sound_join::apply(samples, sample_count);
        return true;
    }

    bool guests_booted = false; // combined_boot_guests

    // The game starts over in the window it runs in, as an online match started from the mode select has it (the
    // engine's restart_into_match). The runtime has ended every game's threads and is back in MP3's slot
    // (runtime-patches/slots.patch); the guests boot again at MP3's first pad flush, so all they left goes: their
    // processes, and what this program changed of them or knows of what they play.
    void starts_over(uint8_t* rdram) {
        recomp_context ctx{};
        mp2_recomp_prc_reset(rdram, &ctx);
#if COMBINED_WITH_MP1
        mp1_recomp_prc_reset(rdram, &ctx);
#endif
        if (guests_booted) {
            fresh_start::put_back();
            guests_booted = false;
        }
        combined_online_starts_over();
        fprintf(stderr, "[combined] %.3f s: the game starts over: MP2 and MP1 boot again\n", seconds());
    }

    const bool hooked = [] {
        ultramodern::slots::set_frame_hook(frame_hook);
        recomp::slots::set_restart_hook(starts_over);
        ultramodern::slots::set_audio_mix(audio_mix);
#if COMBINED_WITH_MP1
        recomp::slots::set_switch_hook(mp3_music::switched);
#endif
        recomp::overlays::set_missing_function_handler(missing_function);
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

    // The look of Party Extras' character each of MP3's plays as, -1 none; COMBINED_EXTRAS' for a test.
    mp3_extra::Plays player_extras() {
        mp3_extra::Plays plays = combined_select_extras::playing();
        if (const char* looks = std::getenv("COMBINED_EXTRAS")) {
            for (int i = 0; i < 4 && looks[i] != '\0'; i++) {
                const int look = looks[i] - '0', character = minigame.players[i].character;
                if (look >= 0 && look < extra_guests::LOOKS && character >= 0 && character < (int)plays.size()) {
                    plays[character] = look;
                }
            }
        }
        return plays;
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

    // Whose each of a guest's players is after its opening's dice put them in their turn order (whole structs moved):
    // each one's character (no two have one, guest_characters) says whose, whose[n] the MP3 player now n-th. The
    // order for MP3's board to take: 0x2000 with whose[n] in bits 16 + 2n, 0 (and whose[n] n) where a character
    // matches none.
    int32_t guest_turn_order(uint8_t* rdram, gpr players, int size, int character_at, int whose[4], const char* name) {
        int characters[4];
        guest_characters(characters);
        unsigned seen = 0;
        for (int j = 0; j < 4; j++) {
            const int character = MEM_B(character_at, players + j * size);
            whose[j] = -1;
            for (int i = 0; i < 4 && whose[j] < 0; i++) {
                if (characters[i] == character && (seen & (1u << i)) == 0) {
                    whose[j] = i;
                    seen |= 1u << i;
                }
            }
        }
        int32_t order = 0;
        if (seen == 0xF) {
            order = 0x2000;
            for (int j = 0; j < 4; j++) order |= whose[j] << (16 + j * 2);
        }
        else {
            for (int j = 0; j < 4; j++) whose[j] = j;
        }
        fprintf(stderr, "[combined] %.3f s: %s's turn order: players %d %d %d %d%s\n", seconds(), name, whose[0] + 1,
            whose[1] + 1, whose[2] + 1, whose[3] + 1, seen == 0xF ? "" : " (its characters unknown)");
        return order;
    }

    void set_flag(uint8_t* rdram, gpr flags, int flag, bool on) {
        const uint8_t bit = 1 << (flag % 8);
        uint8_t& byte = (uint8_t&)MEM_B(flag / 8, flags);
        byte = on ? (byte | bit) : (byte & ~bit);
    }

    bool flag_set(uint8_t* rdram, gpr flags, int flag) {
        return ((uint8_t)MEM_B(flag / 8, flags) >> (flag % 8) & 1) != 0;
    }
}

// src/boards.cpp's: every costume's models in MP3's image of the ROMs (guest_dirs::board_costumes).
CombinedCostumeFiles combined_mp2_board_costumes(std::vector<uint8_t>& rom, uint32_t fs) {
    return guest_dirs::board_costumes(rom, fs);
}

// src/boards.cpp's: MP3's players in the costumes in its own minigames and scenes (party_costumes::append_mp3), once
// combined_mp2_board_costumes has made them (`files`, its answer).
void combined_mp3_party_costumes(std::vector<uint8_t>& rom, uint32_t fs, const CombinedCostumeFiles& files) {
    party_costumes::append_mp3(rom, fs, files);
}

// src/boards.cpp's: Waluigi's and Daisy's MP1 pot signs in MP3's image of the ROMs (mp1_guest_dirs::board_signs).
std::array<uint32_t, 2> combined_mp1_board_signs(std::vector<uint8_t>& rom, uint32_t fs) {
#if COMBINED_WITH_MP1
    return mp1_guest_dirs::board_signs(rom, fs);
#else
    (void)rom;
    (void)fs;
    return {};
#endif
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

// For src/logos.cpp, which runs MP2's picture decoder from MP3's thread: f run with MP2's code tables in place of MP3's
// (the slot switch's overlays alone, nothing else of MP2's), for a call the decoder makes through a pointer, which finds
// its function in the tables of the running game; false, and f not run, unless MP2 is parked.
bool combined_with_mp2_tables(const std::function<void()>& f) {
    if (mp2_state != Guest::Parked) {
        return false;
    }
    recomp::overlays::swap_slot(0, 1);
    f();
    recomp::overlays::swap_slot(1, 0);
    return true;
}

// MP2's engine (a newer pin than MP3's) applies its Input Lag setting (input_lag.cpp) through its runtime's present at
// the swap and its frontend's newest frame first, which MP3's runtime and RecompFrontend have no calls for yet. MP3's
// runtime and renderer run every game here, by MP3's settings, so MP2's calls do nothing; weak, as above.
namespace ultramodern {
    __attribute__((weak)) void set_present_at_swap(bool) {}
}
namespace recompui::renderer {
    __attribute__((weak)) void set_newest_frame_first(bool) {}
}

// The roulette's natives (mp3-patches/roulette.c). combined_roulette_mp2(kind): its pool of the kind's MP2 part, 0
// none, 1 MP2's with MP3's, 2 MP2's alone (COMBINED_MP2), none while MP2 is not there to play them, and none for a
// duel of Duel mode, which stays MP3's (mp3_kind).
extern "C" void combined_roulette_mp2(uint8_t* rdram, recomp_context* ctx) {
    constexpr int ROULETTE_DUEL = 5; // enums.h's MINIGAME_1V1
    const bool duel_mode = (int32_t)ctx->r4 == ROULETTE_DUEL && (MEM_B(0, mp3::PLAY_MODE) & 2) != 0;
    ctx->r2 = mp2_state == Guest::Off || duel_mode ? 0 : pools();
}

// combined_roulette_mp1(kind): its pool of the kind's MP1 part, as combined_roulette_mp2's (COMBINED_MP1), for a
// 4-player, 1 vs 3, 2 vs 2 or Item one (MP1 has no Battles or Duels) while MP1 is there to play them, and none while
// COMBINED_MP2=2 asks for MP2's alone.
extern "C" void combined_roulette_mp1(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int kind = (int32_t)ctx->r4; // enums.h's MINIGAME_4P, MINIGAME_1V3, MINIGAME_2V2, MINIGAME_ITEM
    ctx->r2 = mp1_state == Guest::Off || kind < 0 || kind > 3 || pools() == 2 ? 0 : mp1_pools();
}

// combined_roulette_test(i): COMBINED_ROULETTE's entry i, (game << 16) | (ID + 1), the ID + 1 0 for any of the game's;
// 0 for an entry it leaves to chance.
extern "C" void combined_roulette_test(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    static const std::vector<int32_t> entries = [] {
        std::vector<int32_t> out;
        for (const char* at = std::getenv("COMBINED_ROULETTE"); at != nullptr && *at != '\0';) {
            char* end = nullptr;
            const long game = std::strtol(at, &end, 0);
            long id = -1;
            if (*end == ':') {
                id = std::strtol(end + 1, &end, 0);
            }
            out.push_back(game >= 1 && game <= 3 ? (int32_t)((game << 16) | (id + 1)) : 0);
            at = *end == ',' || *end == '/' ? end + 1 : end;
            if (end == at && *at != '\0') {
                break; // not a number
            }
        }
        return out;
    }();
    const int32_t i = (int32_t)ctx->r4;
    ctx->r2 = i >= 0 && i < (int32_t)entries.size() ? entries[i] : 0;
}

// combined_rom_read(dst, src, size): size bytes of MP3's ROM at src, read to dst at once (mp3-patches/end_music.c): the
// thread's slot's, so MP3's too while it is parked (mp3_music::end_music).
extern "C" void combined_rom_read(uint8_t* rdram, recomp_context* ctx) {
    recomp::do_rom_read(rdram, ctx->r4, (uint32_t)ctx->r5 | recomp::rom_base, (uint32_t)ctx->r6);
}

// combined_item_coins(player): the coins an MP1 Item minigame left player to be paid (a loss below 0), and none from
// then on; 0 when it left none (mp3-patches/items.c pays them, the board back where it gives an Item minigame's item).
extern "C" void combined_item_coins(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int player = (int32_t)ctx->r4;
    ctx->r2 = 0;
    if (player == item_coins_player) {
        ctx->r2 = (gpr)(int32_t)item_coins;
        item_coins_player = -1;
        fprintf(stderr, "[combined] %.3f s: the board pays player %d the Item minigame's %d coins\n", seconds(),
            player + 1, item_coins);
    }
}

// combined_roulette_landed(game, id): the minigame it landed on, its game (2 MP2, 1 MP1) and ID, or 0 for MP3's.
extern "C" void combined_roulette_landed(uint8_t* rdram, recomp_context* ctx) {
    landed_game = (int32_t)ctx->r4;
    landed = landed_game != 0 ? (int32_t)ctx->r5 : 0;
    // The roulette's five entries, as roulette.c's picks: an MP3 ID, -(ID + 0x49) for MP1's (Memory Match's 0 as 1),
    // -(ID + 1) for MP2's. A run's log shows what each roulette held, not only where it stopped.
    std::string entries;
    for (int i = 0; i < 5; i++) {
        const int pick = (int8_t)MEM_B(i, mp3::ROULETTE_LIST);
        const int game = pick >= 0 ? 3 : -pick > 0x49 ? 1 : 2;
        const int id = game == 3 ? pick : game == 2 ? -pick - 1 : -pick - 0x49 == 1 ? 0 : -pick - 0x49;
        char entry[16];
        snprintf(entry, sizeof entry, "%sMP%d 0x%02X", i == 0 ? "" : ", ", game, id);
        entries += entry;
    }
    if (landed_game != 0) {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on MP%d's minigame 0x%02X (of %s)\n", seconds(),
            landed_game, landed, entries.c_str());
    } else {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on one of MP3's (of %s)\n", seconds(), entries.c_str());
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

// combined_bomb_walk_test(): COMBINED_BOMB_WALK's steps, 0 without it.
extern "C" void combined_bomb_walk_test(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    static const int32_t steps = [] {
        const char* value = std::getenv("COMBINED_BOMB_WALK");
        return value != nullptr ? std::clamp(std::atoi(value), 0, 1000) : 0;
    }();
    ctx->r2 = (gpr)(int64_t)steps;
}

// The guests' minigame records (mp1::RECORDS, mp2::RECORDS): each guest's are its own, its minigames comparing against
// them and setting them as in its own game, from a party or the Mini-Game Room. They are kept in a file beside the
// launcher's ROMs ("MP2 1 4950" a line: the game, the record's index in its GwCommon, the value), put in the guest's
// GwCommon before each of its minigames and read back after it, a changed one kept. One never set stays the guest's
// default (book() has them, for the room's books).
//
// In an online match these and the Mini-Game Room's played list are the host's (combined_use_own_files, below), for the
// rest of the run: none is written over the player's own file from then on, as the match plays on a save of its own. Only
// the minigames that come up in the match are added to the player's own list (minigame_found).
static bool own_files_online = false;
bool combined_room_online() { return own_files_online; }

uint8_t* combined_mp3_parked() { return recomp::slots::parked_rdram(0); }

bool combined_mp3_in_room(uint8_t* rdram) { return mp3_room::scene(rdram, (int32_t)MEM_W(0, mp3::OMOVL)); }

int combined_outfit_on(int chr) {
    int costume = -1;
    if (combined_mp3_parked() == nullptr) {
        costume = party_costumes::mp3_wears[chr];
    }
    else {
        for (const Player& p : minigame.players) {
            costume = p.character == chr ? p.costume : costume;
        }
    }
    return costume - party_costumes::MP2_COSTUMES >= 0 ? costume - party_costumes::MP2_COSTUMES : -1;
}

namespace records {
    struct Game {
        gpr at;
        int count;
    };
    const Game& game_of(int game) {
        static constexpr Game mp1_records{ mp1::RECORDS, mp1::RECORD_COUNT };
        static constexpr Game mp2_records{ mp2::RECORDS, mp2::RECORD_COUNT };
        return game == 1 ? mp1_records : mp2_records;
    }

    // What was put in before the guest's minigame (by game: 1 MP1, 2 MP2), and whether it was.
    uint16_t before[3][16];
    bool put[3];

    std::filesystem::path path() {
        return recomp::get_config_path() / "minigame_records.txt";
    }

    std::map<std::pair<int, int>, uint16_t>& kept() {
        static std::map<std::pair<int, int>, uint16_t> records = [] {
            std::map<std::pair<int, int>, uint16_t> read;
            std::ifstream in(path());
            std::string game;
            int index;
            long value;
            while (in >> game >> index >> value) {
                const int g = game == "MP1" ? 1 : game == "MP2" ? 2 : 0;
                if (g != 0 && index >= 0 && index < game_of(g).count && value >= 0 && value <= 0xFFFF) {
                    read[{ g, index }] = (uint16_t)value;
                }
            }
            return read;
        }();
        return records;
    }

    // This player's own, set aside while a match plays by the host's.
    std::map<std::pair<int, int>, uint16_t>& own() {
        static std::map<std::pair<int, int>, uint16_t> records;
        return records;
    }

    void save() {
        if (own_files_online) {
            return;
        }
        std::error_code ec;
        std::filesystem::create_directories(recomp::get_config_path(), ec);
        std::ofstream out(path(), std::ios::trunc);
        for (const auto& [key, value] : kept()) {
            out << "MP" << key.first << ' ' << key.second << ' ' << value << '\n';
        }
        if (!out) {
            fprintf(stderr, "[combined] the minigame records could not be written to %s\n", path().string().c_str());
        }
    }

    // In the guest's slot, as it leaves for its minigame: the kept records into its GwCommon.
    void put_in(uint8_t* rdram, int game) {
        const Game& g = game_of(game);
        for (int i = 0; i < g.count; i++) {
            const auto it = kept().find({ game, i });
            if (it != kept().end()) {
                MEM_H(i * 2, g.at) = (int16_t)it->second;
            }
            before[game][i] = (uint16_t)MEM_H(i * 2, g.at);
        }
        put[game] = true;
    }

    // In the guest's slot, its minigame over: what it changed, kept.
    void take_out(uint8_t* rdram, int game) {
        if (!put[game]) {
            return;
        }
        put[game] = false;
        const Game& g = game_of(game);
        bool changed = false;
        for (int i = 0; i < g.count; i++) {
            const uint16_t now = (uint16_t)MEM_H(i * 2, g.at);
            if (now != before[game][i]) {
                fprintf(stderr, "[combined] MP%d's record %d: %u (was %u)\n", game, i, now, before[game][i]);
                kept()[{ game, i }] = now;
                changed = true;
            }
        }
        if (changed) {
            save();
        }
    }

    // The room's minigames that keep one: its index, its default (the guest's own), and what it is, as its game shows
    // it: a time in frames; both games' Slot Car Derby's in thirtieths of a second (the race divides its record by 3,
    // then 10, where the other timed minigames divide theirs by 60); Mecha-Marathon's yards (the yards in the high
    // byte, the hundredths in the low); or Driver's Ed's time in digits, four of them, seconds and hundredths, a hex
    // digit each (0: none yet, which MP2 shows as a minute).
    enum class As { Frames, Thirtieths, Yards, Digits };
    struct Book {
        int game;
        int id;
        int index;
        uint16_t first;
        As as;
    };
    constexpr Book BOOKS[] = {
        { 1, 0x1D, 0, 0x4650, As::Frames }, // Bobsled Run
        { 1, 0x06, 1, 0x0E10, As::Thirtieths }, // Slot Car Derby's two tracks (mp1::SLOT_CAR_TRACKS)
        { 1, 0x08, 2, 0x0E10, As::Thirtieths },
        { 1, 0x2F, 3, 0x4650, As::Frames }, // Handcar Havoc
        { 1, 0x1B, 5, 0x0E10, As::Frames }, // Bumper Ball Maze 1
        { 1, 0x24, 6, 0x0E10, As::Frames }, // Bumper Ball Maze 2
        { 1, 0x35, 7, 0x0E10, As::Frames }, // Bumper Ball Maze 3
        { 2, 0x1B, 1, 0x1518, As::Frames }, // Bobsled Run
        { 2, 0x1C, 2, 0x0E10, As::Frames }, // Handcar Havoc
        { 2, 0x1F, 3, 0x1518, As::Frames }, // Sky Pilots
        { 2, 0x29, 4, 0x0000, As::Yards }, // Mecha-Marathon
        { 2, 0x35, 5, 0x04B0, As::Thirtieths }, // Slot Car Derby, its first course
        { 2, mp2::DRIVERS_ED_BOOK + 0, 8, 0x0000, As::Digits }, // Driver's Ed's courses
        { 2, mp2::DRIVERS_ED_BOOK + 1, 9, 0x0000, As::Digits },
        { 2, mp2::DRIVERS_ED_BOOK + 2, 10, 0x0000, As::Digits },
        { 2, mp2::DRIVERS_ED_BOOK + 3, 11, 0x0000, As::Digits },
        { 2, mp2::DRIVERS_ED_BOOK + 4, 12, 0x0000, As::Digits },
    };

    const Book* book(int game, int id) {
        for (const Book& b : BOOKS) {
            if (b.game == game && b.id == id) {
                return &b;
            }
        }
        return nullptr;
    }

    // The record as its game's records screen writes it, in MP3's text: a time M'SS"hh (MP3's ' and " are 0x5C and
    // 0x5B), or yards with MP3's . (0x85).
    std::string text(const Book& b) {
        const auto it = kept().find({ b.game, b.index });
        const uint16_t value = it != kept().end() ? it->second : b.first;
        char out[32];
        if (b.as == As::Yards) {
            const uint16_t v = value == 0 ? 0x1400 : value; // MP2 shows an unset one as 20.00
            std::snprintf(out, sizeof(out), "%d\x85%02d yards", v >> 8, v & 0xFF);
        }
        else if (b.as == As::Digits) {
            std::snprintf(out, sizeof(out), "%d\x5C%x%x\x5B%x%x", value == 0 ? 1 : 0, value >> 12, value >> 8 & 15,
                value >> 4 & 15, value & 15);
        }
        else {
            const int frames = ((int16_t)value < 0 ? 0x7FFF : (int16_t)value) * (b.as == As::Thirtieths ? 2 : 1);
            const int rest = frames % 3600;
            std::snprintf(out, sizeof(out), "%d\x5C%02d\x5B%02d", frames / 3600, rest / 60, rest % 60 * 100 / 60);
        }
        return out;
    }
}

// What a trip to MP2 changed in it for MP3's players, back as its own.
static void mp2_undress(uint8_t* rdram) {
    minigame_names(rdram, false);
    stand_in_rom(rdram, false);
    guest_voices::undress(rdram);
    guest_dirs::undress(rdram);
    records::take_out(rdram, 2);
    combined_room_books::end();
}

// MP2's omOvlGotoEx, at its start (its survey hook, renamed by tools/build.sh): where MP2 waits between minigames.
extern "C" void mp2_goto_hook(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    mp2_survey_goto(rdram, overlay, event, stat);
    const int32_t to = (int32_t)*overlay;
    const int32_t from = (int32_t)MEM_W(0, mp2::OMOVL);
    if (mp2_state == Guest::Booting) {
        fprintf(stderr, "[combined] %.3f s: MP2 booted in %.1f ms, %ld frames, its first trip to 0x%02X: parked there\n",
            seconds(), ms_since(mark), frames[1], to);
    }
    else if (mp2_state == Guest::Playing && minigame.kind == Kind::BowserSpace && from == mp2::BOWSER_SPACE &&
             to == mp2::CHANCE_TIME) {
        // Bowser's roulette landed on his Chance Time: the trip goes on to it, as MP2's board would, and ends with it.
        minigame.outcome = (int32_t)MEM_W(0, mp2::BOWSER_OUTCOME);
        mp2_playing = mp2::CHANCE_TIME;
        fprintf(stderr, "[combined] %.3f s: MP2's Bowser space (outcome %d) on to his Chance Time (0x%02X)\n", seconds(),
            minigame.outcome, to);
        return;
    }
    else if (mp2_state == Guest::Playing && minigame.kind == Kind::Ending && from == mp2_playing && to != from &&
             to != mp2::RESULTS) {
        // The party's end goes on past its bonus Stars (mp2::ENDING) to the board's story and its Superstar: the trip
        // follows, and ends where the Superstar leaves for its results.
        mp2_playing = to;
        fprintf(stderr, "[combined] %.3f s: MP2's party end: 0x%02X on to 0x%02X\n", seconds(), from, to);
        return;
    }
    else if (mp2_state == Guest::Playing && from == mp2::TYPE_CHOICE) {
        // The Mini-Game Room's choice of a type: on to the explanation with the one picked, as the trip would have
        // started, or B, and the trip is over with nothing played. The history is as it was before the choice: one
        // more entry a trip would fill its 12.
        MEM_H(0, mp2::OMOVLHISIDX) = (int16_t)minigame.history;
        if (to == mp2::explanation(minigame.id)) {
            minigame.type = (int16_t)MEM_H(0, mp2::MINIGAME_TYPE);
            *stat = mp2::EXPLANATION_STAT;
            fprintf(stderr, "[combined] %.3f s: MP2's minigame 0x%02X: type %d of %d picked\n", seconds(), minigame.id,
                minigame.type + 1, mp2::types(rdram, minigame.id));
            return;
        }
        minigame.cancelled = true;
        fprintf(stderr, "[combined] %.3f s: MP2's minigame 0x%02X: no type picked, on to 0x%02X\n", seconds(), minigame.id,
            to);
        mp2_undress(rdram);
    }
    else if (mp2_state == Guest::Playing && from == mp2_playing && to == mp2::explanation(minigame.id) &&
             flag_set(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_PRACTICE)) {
        // A practice, played out or quit: MP2 goes back to the explanation, where the minigame itself is started, so
        // the trip goes on. What the practice gave is taken back, as the trip started without any.
        for (int i = 0; i < 4; i++) {
            const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
            MEM_H(mp2::COINS_MG, player) = 0;
            MEM_H(mp2::COINS_MG_BONUS, player) = 0;
        }
        fprintf(stderr, "[combined] %.3f s: MP2's minigame %d (overlay 0x%02X) practiced, back to its explanation"
            " (0x%02X)\n", seconds(), minigame.id, from, to);
        return;
    }
    else if (mp2_state == Guest::Playing && from == mp2_playing) {
        // Its outcome, as MP2's own board would read it: a Battle's places and an Item minigame's item are in
        // coins_mg_bonus, the Battle's results (0x6F) not yet run; a Duel's winner is the duel's own.
        for (int i = 0; i < 4; i++) {
            const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
            Player& p = minigame.players[i];
            p.won = (int16_t)MEM_H(mp2::COINS_MG, player);
            p.bonus = (int16_t)MEM_H(mp2::COINS_MG_BONUS, player);
            p.place = p.bonus;
        }
        if (minigame.kind == Kind::Item && minigame.course < 0) { // Driver's Ed gives none
            const int item = minigame.players[minigame.player].bonus;
            minigame.item = item >= 0 && item < (int)Item::Count ? mp3::ITEMS[item] : -1;
            if (minigame.item >= 0 && (minigame.left_out >> minigame.item & 1) != 0) {
                // An item the board can't use, which item_sets leaves out of the prizes, should one come: a Mushroom.
                fprintf(stderr, "[combined] %.3f s: MP2's Item minigame gave item %d, which this board can't use: a Mushroom\n",
                    seconds(), minigame.item);
                minigame.item = 0;
            }
        }
        if (minigame.kind == Kind::BowserSpace) {
            if (from == mp2::BOWSER_SPACE) {
                minigame.outcome = (int32_t)MEM_W(0, mp2::BOWSER_OUTCOME);
            }
            minigame.appearing_act = MEM_H(0, mp2::APPEARING_ACT) != 0;
            MEM_H(0, mp2::APPEARING_ACT) = 0;
        }
        const bool last5 = minigame.kind == Kind::Scene && minigame.id == mp2::LAST5;
        if (minigame.kind == Kind::ChanceTime || minigame.kind == Kind::BowserSpace || minigame.kind == Kind::Ending ||
            last5) {
            for (int i = 0; i < 4; i++) {
                const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
                minigame.players[i].coins_after = (int16_t)MEM_H(mp2::COINS, player);
                minigame.players[i].stars_after = (int16_t)MEM_H(mp2::STARS, player);
            }
            set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOWSER_CHANCE_TIME, false);
        }
        if (minigame.kind == Kind::Scene && !last5) {
            // The opening (mp2::OPENING): the turn order its dice picked. Its 10 coins each are MP3's own start's to
            // give, so no coins or Stars come back.
            int whose[4];
            minigame.outcome = guest_turn_order(rdram, mp2::PLAYERS, mp2::PLAYER_SIZE, mp2::CHARACTER, whose,
                "MP2's opening");
            for (Player& p : minigame.players) {
                p.coins_after = p.coins;
                p.stars_after = p.stars;
            }
        }
        if (minigame.kind == Kind::Ending) {
            // The party's end, left for MP2's results as it faded to black: its song, playing on, which MP3's results
            // play on (end_music, combined_guest_ending).
            minigame.outcome = (int16_t)MEM_H(0, mp2::SONG);
            fprintf(stderr, "[combined] %.3f s: MP2's party end over, its song 0x%02X; Stars %d %d %d %d\n", seconds(),
                minigame.outcome, minigame.players[0].stars_after, minigame.players[1].stars_after,
                minigame.players[2].stars_after, minigame.players[3].stars_after);
        }
        if (minigame.kind == Kind::Bank) {
            // MP3 keeps the players' coins and Stars, and the bank's: the guest's own is as it was.
            fprintf(stderr, "[combined] %.3f s: MP2's bank counted up to %d\n", seconds(), (int32_t)MEM_W(0, mp2::BANK));
            MEM_W(0, mp2::BANK) = minigame.guest_bank;
            for (Player& p : minigame.players) {
                p.coins_after = p.coins;
                p.stars_after = p.stars;
            }
#if COMBINED_WITH_MP1
            mp3_music::stop();
#endif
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
        mp2_undress(rdram);
    }
    else {
        return;
    }

    if (mp2_state != Guest::Booting) mp2_silence(rdram);
    mp2_boot_sound_set = mp2_state == Guest::Booting;
    mp2_state = Guest::Parked;
    switch_slot(rdram, 0, "MP2 parked");

    // MP3 asked for a minigame: this trip goes to it instead, with MP3's players, as MP2's board would.
    mp2_state = Guest::Playing;
    guest_random(rdram, mp2::RND_SEED);
    if (mp2_boot_sound_set) {
        MEM_H(0, mp2::SOUND_SIZE_LOADED) = (int16_t)-1; // no overlay's: its change reloads (mp2_boot_sound_set)
    }
    const double resumed_ms = ms_since(mark); // since MP3 asked
    mark = std::chrono::steady_clock::now();
    mark_frame = frames[1];
    // The roulette's pools hold MP2's minigames of each kind alone: one of another kind is a wrong list there.
    const gpr row = mp2::MINIGAME_TABLE + (minigame.id - 1) * mp2::MINIGAME_SIZE;
    if (minigame.kind == Kind::ChanceTime) {
        mp2_playing = mp2::CHANCE_TIME;
    }
    else if (minigame.kind == Kind::BowserSpace) {
        mp2_playing = mp2::BOWSER_SPACE;
    }
    else if (minigame.kind == Kind::Scene) {
        mp2_playing = minigame.id == mp2::LAST5 ? mp2::LAST5 : mp2::OPENING;
    }
    else if (minigame.kind == Kind::Ending) {
        mp2_playing = mp2::ENDING;
    }
    else if (minigame.kind == Kind::Bank) {
        mp2_playing = mp2::RESULTS;
    }
    else if (minigame.id < 1 || minigame.id > 0x48 || mp2::kind(MEM_B(4, row)) != minigame.kind) {
        fprintf(stderr, "[combined] MP2's minigame 0x%02X is not a %s one: mp3-patches/roulette.c's pools are wrong\n",
            minigame.id, kind_names[(int)minigame.kind]);
        std::abort();
    }
    else {
        mp2_playing = (int32_t)MEM_W(0, row);
    }

    int characters[4];
    guest_characters(characters);
    const mp3_extra::Plays extras = player_extras();
    std::fill(std::begin(stand_in), std::end(stand_in), -1);
    std::fill(std::begin(extra_in), std::end(extra_in), -1);
    std::fill(std::begin(played), std::end(played), false);
    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        const int character = characters[i];
        if (character != p.character && character < mp2::CHARACTERS) {
            stand_in[character] = p.character;
            guest_dirs::dress(rdram, character, p.character);
        }
        if (character < mp2::CHARACTERS) {
            extra_in[character] = extras[p.character];
            played[character] = true;
        }
        guest_dirs::dress_extra(rdram, character, extras[p.character]);
        guest_voices::dress(character, p.character, extras[p.character]);
        const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
        MEM_B(mp2::GROUP, player) = p.group;
        MEM_B(mp2::CPU_DIFFICULTY, player) = p.difficulty;
        MEM_B(mp2::PORT, player) = p.port;
        MEM_B(mp2::CHARACTER, player) = character;
        // The bank takes in the players' coins alone, not the computers'; the program's has always taken all four's.
        MEM_H(mp2::FLAGS, player) = (MEM_H(mp2::FLAGS, player) & ~1) | (p.computer && minigame.kind != Kind::Bank ? 1 : 0);
        MEM_H(mp2::COINS, player) = (int16_t)p.coins;
        MEM_H(mp2::STARS, player) = (int16_t)p.stars;
        MEM_H(mp2::COINS_MG, player) = 0;
        MEM_H(mp2::COINS_MG_BONUS, player) = 0;
        MEM_B(mp2::ITEM, player) = (uint8_t)-1;
        // Its scenes' status panels in the colour MP3's are in on the board (mp2-patches/panels.c).
        // Grey in its opening, as in MP1's (below).
        MEM_B(mp2::SPACE_COLOR, player) =
            is_board_scene(minigame.kind) && minigame.id != mp2::OPENING ? p.color : 0;
    }
    minigame_names(rdram, true);
    stand_in_rom(rdram, true);
    guest_voices::apply(rdram);
    records::put_in(rdram, 2);
    if (is_minigame(minigame.kind)) {
        combined_room_books::begin(2, minigame.course < 0 ? minigame.id : mp2::DRIVERS_ED_BOOK + minigame.course,
            minigame.kind == Kind::Duel);
    }
    MEM_H(0, mp2::MINIGAME_TYPE) = (int16_t)(minigame.course >= 0 ? minigame.course : minigame.type);
    MEM_H(0, mp2::MINIGAME_INDEX) = (int16_t)minigame.id;
    MEM_B(0, mp2::SKIP_EXPLANATION) = minigame.skip_rules ? 1 : 0;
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
        *overlay = mp2_playing;
        *stat = mp2::DUEL_STAT;
        break;
    case Kind::ChanceTime:
        // No explanation: straight to the scene, Bowser hosting his own.
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOWSER_CHANCE_TIME, minigame.bowser);
        *overlay = mp2_playing;
        *stat = mp2::CHANCE_TIME_STAT;
        break;
    case Kind::BowserSpace:
        // His scene, for the one on the space, as MP2's board goes there.
        MEM_H(0, mp2::CURRENT_PLAYER) = (int16_t)minigame.player;
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOWSER_CHANCE_TIME, false);
        MEM_H(0, mp2::APPEARING_ACT) = 0;
        *overlay = mp2_playing;
        *stat = mp2::BOWSER_SPACE_STAT;
        break;
    case Kind::Scene:
        if (minigame.id == mp2::LAST5) {
            // Last 5 Turns, as its board's turn end calls it: the board, and the party's turns as MP2's own has them
            // there (its current turn already the next, its first player's).
            MEM_H(0, mp2::CURRENT_BOARD) = (int16_t)minigame.pot;
            MEM_H(0, mp2::TOTAL_TURNS) = (int16_t)(minigame.stake & 0xFF);
            MEM_H(0, mp2::CURRENT_TURN) = (int16_t)(minigame.stake >> 8);
            MEM_H(0, mp2::CURRENT_PLAYER) = 0;
            set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOWSER_CHANCE_TIME, false);
            *overlay = mp2::LAST5;
            *stat = mp2::LAST5_STAT;
            break;
        }
        // The opening, as a new party's board starts: by 0x3D, which has the board's event 1 set its players up
        // before it (mp2::BOARD_START). Its return is where the trip ends.
        MEM_H(0, mp2::CURRENT_BOARD) = (int16_t)minigame.pot;
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_RESUMED, false);
        // Start skips its logo and map from the first party on: MP2 asks for the board to have been played to its
        // results first, which a party here never tells it (#951).
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOARD_PLAYED + (int)minigame.pot, true);
        *overlay = mp2::BOARD_START;
        *stat = mp2::OPENING_STAT;
        break;
    case Kind::Ending:
        // The party's end, as its board's last turn pushes it: its board and turns, the bonus Stars' counts, and the
        // party's Bonus. Where it leaves for its results (mp2::ENDING) the trip ends.
        MEM_H(0, mp2::CURRENT_BOARD) = (int16_t)minigame.pot;
        MEM_H(0, mp2::TOTAL_TURNS) = (int16_t)(minigame.stake & 0xFF);
        MEM_H(0, mp2::CURRENT_TURN) = (int16_t)(minigame.stake >> 8);
        MEM_H(0, mp2::CURRENT_PLAYER) = 0;
        for (int i = 0; i < 4; i++) {
            const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
            MEM_H(mp2::COINS_TOTAL, player) = (int16_t)minigame.players[i].game_prize;
            MEM_H(mp2::COINS_MAX, player) = (int16_t)minigame.players[i].coin_prize;
            MEM_B(mp2::HAPPENINGS, player) = (uint8_t)minigame.players[i].happenings;
        }
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BONUS, minigame.bonus_stars);
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_BOWSER_CHANCE_TIME, false);
        *overlay = mp2::ENDING;
        *stat = mp2::ENDING_STAT;
        break;
    case Kind::Bank:
        // Its results, from the coin bank on (mp2-patches/bank.c): its board, for the picture behind them, the order the
        // players came in, no bonus Stars, as MP3 has added them, and the bank as it was before this party's. MP3's
        // Results' song plays on under it, as under MP1's: the scene starts none.
        MEM_H(0, mp2::CURRENT_BOARD) = (int16_t)minigame.pot;
        MEM_H(0, mp2::TOTAL_TURNS) = (int16_t)(minigame.stake & 0xFF);
        MEM_H(0, mp2::CURRENT_TURN) = (int16_t)(minigame.stake >> 8);
        MEM_H(0, mp2::CURRENT_PLAYER) = 0;
        for (int i = 0; i < 4; i++) {
            MEM_H(i * 2, mp2::RANKING) = (int16_t)minigame.ranking[i];
            MEM_H(i * 2, mp2::BONUS_STARS) = 0;
        }
        minigame.guest_bank = (int32_t)MEM_W(0, mp2::BANK);
        MEM_W(0, mp2::BANK) = minigame.bank;
        MEM_H(0, mp2::RESULTS_OVER) = 0;
#if COMBINED_WITH_MP1
        if ((int16_t)MEM_H(0, mp2::SONG) >= 0) {
            guest_sound(rdram, mp2_func_80079464_7A064); // its boot's, which would hold MP3's
        }
        mp3_music::start(false);
#endif
        *overlay = mp2::RESULTS;
        *stat = mp2::RESULTS_STAT;
        break;
    default:
        break;
    }
    if (minigame.kind != Kind::Duel && minigame.kind != Kind::ChanceTime && minigame.kind != Kind::BowserSpace &&
        minigame.kind != Kind::Scene && minigame.kind != Kind::Ending && minigame.kind != Kind::Bank) {
        *overlay = mp2::explanation(minigame.id);
        *stat = mp2::EXPLANATION_STAT;
        if (minigame.choose && mp2::types(rdram, minigame.id) > 1) {
            // Player 1 chooses, as in the room.
            MEM_H(0, mp2::CHOICE_PAD) = (int16_t)minigame.players[0].port;
            minigame.history = (int16_t)MEM_H(0, mp2::OMOVLHISIDX);
            *overlay = mp2::TYPE_CHOICE;
            *stat = mp2::TYPE_CHOICE_STAT;
        }
    }
    fprintf(stderr, "[combined] %.3f s: MP2 resumed %.1f ms after MP3 asked, for its %s minigame 0x%02X (overlay 0x%02X), to"
        " 0x%02X%s\n", seconds(), resumed_ms, kind_names[(int)minigame.kind], minigame.id, mp2_playing, (int)*overlay,
        minigame.skip_rules ? ", its rules hidden" : "");
}

#if COMBINED_WITH_MP1
// The picture of MP1's title to show after `last` (-1: the program's start), any of its seven but that one. Alone it is
// drawn by this PC's own chance. An online match compares the game's memory between its PCs, and a replay must show what
// was seen, so there it is drawn from the random numbers the game itself shares. COMBINED_TITLE_PICTURE=0 to 6 (a
// test's) picks the first, the ones after it going on in turn.
static int title_picture(uint8_t* rdram, int last) {
    static const int asked = env_or("COMBINED_TITLE_PICTURE", -1);
    const int others = last < 0 ? mp1::TITLE_PICTURES : mp1::TITLE_PICTURES - 1;
    if (asked >= 0) {
        return last < 0 ? asked % mp1::TITLE_PICTURES : (last + 1) % mp1::TITLE_PICTURES;
    }
    uint32_t draw;
    if (mp_netplay::playing()) {
        draw = ultramodern::slots::active() == 0 ? (uint32_t)MEM_W(0, mp3::RND_SEED) : (uint32_t)MEM_W(0, mp1::RND_SEED);
        draw = (draw ^ (draw >> 15)) * 0x85EBCA6B;
        draw ^= draw >> 13;
    } else {
        draw = std::random_device{}();
    }
    const int picture = (int)(draw % (uint32_t)others);
    return last >= 0 && picture >= last ? picture + 1 : picture;
}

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
    else if (mp1_state == Guest::Playing && minigame.kind == Kind::Ending) {
        // The party's end: the bonus Stars' return goes on to the Superstar, as MP1's board call pops it next; the
        // Superstar's (or NO_STARS') leaving for its results, the song playing on as it faded to black, ends the trip.
        if (to == from) {
            return;
        }
        if (from == mp1::BONUS) {
            *overlay = mp1::ENDING;
            *event = 0;
            *stat = mp1::SCENE_STAT;
            fprintf(stderr, "[combined] %.3f s: MP1's bonus Stars over, on to its Superstar (0x%02X)\n", seconds(),
                mp1::ENDING);
            return;
        }
        if (from != mp1::ENDING && from != mp1::NO_STARS) {
            fprintf(stderr, "[combined] %.3f s: MP1's party end: 0x%02X on to 0x%02X\n", seconds(), from, to);
            return;
        }
        for (int i = 0; i < 4; i++) {
            const gpr player = mp1::PLAYERS + i * mp1::PLAYER_SIZE;
            minigame.players[i].coins_after = (int16_t)MEM_H(mp1::COINS, player);
            minigame.players[i].stars_after = (int16_t)MEM_H(mp1::STARS, player);
        }
        minigame.outcome = (int16_t)MEM_H(0, mp1::SONG);
        fprintf(stderr, "[combined] %.3f s: MP1's party end over after %.1f s (0x%02X on to 0x%02X), its song 0x%02X;"
            " Stars %d %d %d %d\n", seconds(), ms_since(mark) / 1000, from, to, minigame.outcome,
            minigame.players[0].stars_after, minigame.players[1].stars_after, minigame.players[2].stars_after,
            minigame.players[3].stars_after);
        mp1_guest_dirs::undress(rdram);
        mp1_names::undress(rdram);
        mp1_voices::undress(rdram);
        records::take_out(rdram, 1);
    }
    else if (mp1_state == Guest::Playing && minigame.kind == Kind::Bank) {
        // The coins and Stars in the bank, and the screen black. MP3 keeps the players' and the bank's: the guest's own
        // is as it was.
        fprintf(stderr, "[combined] %.3f s: MP1's bank over after %.1f s (0x%02X on to 0x%02X), counted up to %d\n",
            seconds(), ms_since(mark) / 1000, from, to, (int32_t)MEM_W(0, mp1::BANK));
        if (minigame.special == combined_bank::CASINO_BOX) {
            // The bet (mp1-patches/bank.c), which the scene leaves out where no player has a coin: what it counted up to
            // past the party's own.
            int coins = 0;
            for (const Player& p : minigame.players) {
                coins += p.coins;
            }
            const int even = std::min(minigame.bank + coins + minigame.star_coins, 99999);
            combined_bank::bet(coins > 0 ? (int32_t)MEM_W(0, mp1::BANK) - even : 0);
        }
        MEM_W(0, mp1::BANK) = minigame.guest_bank;
        for (Player& p : minigame.players) {
            p.coins_after = p.coins;
            p.stars_after = p.stars;
        }
        mp1_guest_dirs::undress(rdram);
        mp1_names::undress(rdram);
        mp1_voices::undress(rdram);
        records::take_out(rdram, 1);
        mp3_music::stop();
    }
    else if (mp1_state == Guest::Playing && minigame.kind == Kind::Title) {
        // The title, left alone, goes on to MP1's opening without the logos before it, and the opening, over or cut
        // short, back to the title with another picture. Start on the title ends the trip.
        if (from == mp1::TITLE && to == mp1::TITLE_LOGOS) {
            *overlay = mp1::TITLE_OPENING;
            *event = 0;
            *stat = mp1::TITLE_STAT;
            fprintf(stderr, "[combined] %.3f s: MP1's title left alone for %.1f s: its opening\n", seconds(),
                ms_since(mark) / 1000);
            mark = std::chrono::steady_clock::now();
            return;
        }
        if (from != mp1::TITLE) {
            minigame.pot = title_picture(rdram, minigame.pot);
            MEM_B(0, mp1::TITLE_WINNER) = (int8_t)minigame.pot;
            *overlay = mp1::TITLE;
            *event = 0;
            *stat = mp1::TITLE_STAT;
            fprintf(stderr, "[combined] %.3f s: MP1's opening over after %.1f s (0x%02X on to 0x%02X): its title, picture"
                " %d\n", seconds(), ms_since(mark) / 1000, from, to, minigame.pot);
            mark = std::chrono::steady_clock::now();
            return;
        }
        MEM_B(0, mp1::TITLE_WINNER) = (int8_t)minigame.stake;
        fprintf(stderr, "[combined] %.3f s: Start on MP1's title after %.1f s (on to 0x%02X)\n", seconds(),
            ms_since(mark) / 1000, to);
    }
    else if (mp1_state == Guest::Playing && minigame.kind == Kind::Scene) {
        // One of its board scenes: on through what it goes to itself, the Bowser space's Chance Time and minigame (its
        // explanation, the minigame, and back to the Bowser space to pay out), over where it leaves for anything else,
        // its board (omOvlReturnEx's).
        if (from == mp1::INSTRUCTIONS || to == mp1::INSTRUCTIONS || to == mp1::CHANCE_TIME || to == mp1::BOWSER_SPACE) {
            if (to == mp1::CHANCE_TIME) minigame.outcome |= 0x200;
            if (to == mp1::INSTRUCTIONS) minigame.outcome |= 0x400 | ((int16_t)MEM_H(0, mp1::MINIGAME_ID) & 0xFF);
            // The board's costume is off for Bowser's minigame, from its explanation on, unless Costumes in Minigames
            // is On, and back on where it returns to him.
            if (to == mp1::INSTRUCTIONS && !party_costumes::on() && minigame.costumes()) {
                mp1_guest_dirs::undress_files(rdram, true);
                fprintf(stderr, "[combined] MP1: the players in their usual clothes for Bowser's minigame\n");
            }
            else if (to == mp1::BOWSER_SPACE && !mp1_guest_dirs::in_costume() && minigame.costumes()) {
                for (int i = 0; i < 4; i++) {
                    mp1_guest_dirs::dress_costume(rdram, MEM_B(mp1::CHARACTER, mp1::PLAYERS + i * mp1::PLAYER_SIZE),
                        minigame.players[i].character, minigame.players[i].costume);
                }
                fprintf(stderr, "[combined] MP1: the players in their costumes again\n");
            }
            fprintf(stderr, "[combined] %.3f s: MP1's scene 0x%02X: 0x%02X on to 0x%02X\n", seconds(), minigame.id, from,
                to);
            return;
        }
        // Whose each of MP1's players is: its own, but where the opening's dice put them in their turn order, each one's
        // character (no two have one) says whose, and the order goes back in the outcome (0x2000, and the MP3 player
        // now n-th in bits 16 + 2n).
        int whose[4] = { 0, 1, 2, 3 };
        if (minigame.id == mp1::BOARD_INTRO) {
            minigame.outcome |= guest_turn_order(rdram, mp1::PLAYERS, mp1::PLAYER_SIZE, mp1::CHARACTER, whose,
                "MP1's opening");
        }
        for (int j = 0; j < 4; j++) {
            const gpr player = mp1::PLAYERS + j * mp1::PLAYER_SIZE;
            Player& p = minigame.players[whose[j]];
            p.coins_after = (int16_t)MEM_H(mp1::COINS, player);
            p.stars_after = (int16_t)MEM_H(mp1::STARS, player);
        }
        if ((minigame.id == mp1::ROULETTE_COURSE || minigame.id == mp1::ROULETTE_FORK) &&
            (int16_t)MEM_H(0, mp1::ROULETTE_WON) != 0) {
            minigame.outcome |= 0x800;
        }
        if (minigame.id == mp1::STAR_ES && MEM_W(0, mp1::STAR_ES_MAP) != 0) minigame.outcome |= 0x1000;
        if (minigame.id == mp1::STAR && MEM_W(0, mp1::STAR_MAP) != 0) minigame.outcome |= 0x1000;
        if (minigame.id == mp1::BOO && MEM_W(0, mp1::BOO_MAP) != 0) {
            minigame.outcome |= 0x1000 | ((int32_t)MEM_W(0, mp1::BOO_MAP) & 0xFF); // the window it was asked from
        }
        if ((minigame.id == mp1::BOWSER_MARIO || minigame.id == mp1::HAPPENING_MARIO) &&
            (int16_t)MEM_H(0, mp1::CASTLE_TOP) != 0) {
            minigame.outcome |= 0x800; // the castle's top turned round to Bowser
        }
        if (minigame.id == mp1::BOWSER_MARIO && MEM_W(0, mp1::CASTLE_MAP) != 0) minigame.outcome |= 0x1000;
        if (minigame.id == mp1::PEACH_PLANT) {
            if (MEM_W(0, mp1::PEACH_MAP) != 0) minigame.outcome |= 0x1000;
            const int pot = (int16_t)MEM_H(0, mp1::PEACH_POT);
            if (pot >= 0 && pot < mp1::PEACH_POT_COUNT &&
                (int16_t)MEM_H(pot * 2, mp1::PEACH_POTS) == (int16_t)minigame.player) {
                minigame.outcome |= 0x800;
            }
        }
        if (minigame.id == mp1::LOTTERY_PEACH) {
            // The lottery as it left it, MP3's way (boards.c's PEACH_LOTTERY) in the low byte: the seeds taken in bits 0
            // to 3, Bowser's in bits 4 and 5, 0x40 drawn; and 0x800 where the seed taken was Bowser's.
            int state = 0x40 | (((int16_t)MEM_H(0, mp1::LOTTERY_WINNER) & 3) << 4);
            for (int i = 0; i < 4; i++) state |= (int16_t)MEM_H(i * 2, mp1::LOTTERY_SEEDS) != -1 ? 1 << i : 0;
            minigame.outcome |= state;
            if ((int16_t)MEM_H(0, mp1::LOTTERY_WON) != 0) minigame.outcome |= 0x800;
        }
        if (minigame.id == mp1::DOORS_LUIGI) {
            if (MEM_W(0, mp1::DOORS_MAP) != 0) minigame.outcome |= 0x1000;
            if ((int16_t)MEM_H(0, mp1::DOOR_PAID) == 1) minigame.outcome |= 0x800; // paid: the doors turn over
        }
        if (minigame.id == mp1::WHOMP_DK) {
            if (MEM_W(0, mp1::WHOMP_MAP) != 0) minigame.outcome |= 0x1000;
            const int whomp = minigame.opponent & 3;
            if (whomp < 3 && ((int16_t)MEM_H(whomp * 2, mp1::WHOMP_PLACES) & 1) != ((minigame.opponent >> 4) & 1)) {
                minigame.outcome |= 0x800; // paid: the Whomp's place turned
            }
        }
        if (minigame.id == mp1::FLY_GUY_WARIO) {
            const int32_t map = (int32_t)MEM_W(0, mp1::FLY_GUY_MAP);
            const int to = (int16_t)MEM_H(0, mp1::FLY_GUY_TO);
            if (map != 0) {
                minigame.outcome |= 0x1000 | (map & 0xFF); // the menu it was asked from
            } else if (to >= 0 && to <= 4) {
                minigame.outcome |= 0x800 | (to + 1); // paid: the player brought + 1, or 5 the ride
            }
        }
        if (minigame.id == mp1::THWOMP_YOSHI) {
            if (MEM_W(0, mp1::THWOMP_MAP) != 0) minigame.outcome |= 0x1000;
            if ((int16_t)MEM_H(0, mp1::THWOMP_PAID) != 0) {
                // Paid, with the Thwomp's toll now in the low byte.
                const int thwomp = minigame.opponent & 1;
                minigame.outcome |= 0x800 | ((int16_t)MEM_H(thwomp * 2, mp1::THWOMP_TOLLS) & 0xFF);
            }
        }
        set_flag(rdram, mp1::FEATURE_FLAGS, mp1::FLAG_BOWSER_CHANCE_TIME, false);
        fprintf(stderr, "[combined] %.3f s: MP1's scene 0x%02X over after %.1f s, %ld frames, on to 0x%02X\n", seconds(),
            minigame.id, ms_since(mark) / 1000, frames[mp1::SLOT] - mark_frame, to);
        // Its stand-ins undressed as a minigame's are: a slot dressed here and not on the next trip (another party's
        // players, whose own character it is) would be the stand-in still.
        mp1_guest_dirs::undress(rdram);
        mp1_names::undress(rdram);
        mp1_voices::undress(rdram);
        records::take_out(rdram, 1);
        // MP3's music back in its own hands. A scene that played its own song has MP3's board start its song over
        // (0x4000), as MP1's board does after it.
        if (mp3_music::on && mp3_music::held) minigame.outcome |= 0x4000;
        mp3_music::stop();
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
        mp1_guest_dirs::undress(rdram);
        mp1_names::undress(rdram);
        mp1_voices::undress(rdram);
        records::take_out(rdram, 1);
        combined_room_books::end();
    }
    else {
        return;
    }

    if (mp1_state != Guest::Booting) mp1_silence(rdram);
    mp1_boot_sound_set = mp1_state == Guest::Booting;
    mp1_state = Guest::Parked;
    switch_slot(rdram, 0, "MP1 parked");

    // MP3 asked for a minigame: this trip goes to its explanation instead, with MP3's players and the teams of its kind.
    mp1_state = Guest::Playing;
    guest_random(rdram, mp1::RND_SEED);
    if (mp1_boot_sound_set) {
        MEM_H(0, mp1::SOUND_SIZE_LOADED) = (int16_t)-1; // no overlay's: its change reloads (mp1_boot_sound_set)
    }
    const double resumed_ms = ms_since(mark);
    mark = std::chrono::steady_clock::now();
    mark_frame = frames[mp1::SLOT];
    if (minigame.kind == Kind::Title) {
        // The title, with no players: its picture (combined_mp1_title's draw), fading in from black.
        minigame.stake = (int8_t)MEM_B(0, mp1::TITLE_WINNER);
        MEM_B(0, mp1::TITLE_WINNER) = (int8_t)minigame.pot;
        for (int i = 0; i < 3; i++) MEM_B(i, mp1::WIPE_COLOUR) = 0;
        MEM_H(0, mp1::OMOVLHISIDX) = 0;
        MEM_W(0, mp1::OMOVLHIS) = mp1::TITLE;
        MEM_H(4, mp1::OMOVLHIS) = 0;
        MEM_H(6, mp1::OMOVLHIS) = mp1::TITLE_STAT;
        mp1_boot_sound_set = false; // the title's set, as the boot left it
        if ((int16_t)MEM_H(0, mp1::SONG) >= 0) {
            guest_sound(rdram, mp1_func_80060198);
        }
        MEM_H(0, mp1::MUSIC_LEVEL) = 0x7FFF;
        *overlay = mp1::TITLE;
        *event = 0;
        *stat = mp1::TITLE_STAT;
        fprintf(stderr, "[combined] %.3f s: MP1 resumed %.1f ms after MP3 asked, for its title, picture %d\n", seconds(),
            resumed_ms, minigame.pot);
        return;
    }
    int characters[4];
    guest_characters(characters);
    const mp3_extra::Plays extras = player_extras();
    const bool scene = minigame.kind == Kind::Scene || minigame.kind == Kind::Ending || minigame.kind == Kind::Bank;
    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        const gpr player = mp1::PLAYERS + i * mp1::PLAYER_SIZE;
        MEM_B(mp1::GROUP, player) = p.group;
        MEM_B(mp1::CPU_DIFFICULTY, player) = p.difficulty;
        MEM_B(mp1::CPU_DIFFICULTY_COPY, player) = p.difficulty;
        MEM_B(mp1::PORT, player) = p.port;
        if (characters[i] != p.character && characters[i] < mp1::CHARACTERS) {
            mp1_guest_dirs::dress(rdram, characters[i], p.character, scene);
            mp1_guest_dirs::dress_shared_motions(rdram, characters[i], p.character);
            if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::BOBSLED) {
                mp1_guest_dirs::dress_bobsled(rdram, characters[i], p.character);
            }
            if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::SHY_GUY_SAYS) {
                mp1_guest_dirs::dress_flags(rdram, characters[i], p.character);
            }
            if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::CRANE_GAME) {
                mp1_guest_dirs::dress_doll(rdram, characters[i], p.character);
            }
            if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::BANDSTAND) {
                mp1_guest_dirs::dress_staff_face(rdram, characters[i], p.character);
            }
            if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::HANDCAR_HAVOC) {
                mp1_guest_dirs::dress_handcar_head(rdram, characters[i], p.character);
            }
            if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::SLOT_CAR_DERBY) {
                mp1_guest_dirs::dress_slot_car(rdram, characters[i], p.character);
            }
            if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::BOWL_OVER) {
                mp1_guest_dirs::dress_pin(rdram, characters[i], p.character);
            }
            if (minigame.kind == Kind::Ending) {
                mp1_guest_dirs::dress_cannon(characters[i], p.character);
            }
            if (extras[p.character] < 0) {
                mp1_names::dress(rdram, characters[i], p.character);
            }
        }
        if (extras[p.character] >= 0) {
            mp1_names::dress(rdram, characters[i], EXTRA + extras[p.character]);
        }
        mp1_guest_dirs::dress_extra(rdram, characters[i], extras[p.character], scene);
        if (!scene) {
            mp1_guest_dirs::dress_pictures(rdram, characters[i], p.character, extras[p.character]);
        }
        if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::SLOT_CAR_DERBY) {
            mp1_guest_dirs::dress_slot_car_head(characters[i], extras[p.character]);
        }
        if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::TREASURE_DIVERS) {
            mp1_guest_dirs::dress_chest(characters[i], p.character, extras[p.character]);
        }
        if (minigame.kind != Kind::Scene && minigame.id == mp1_guest_dirs::GRAB_BAG && extras[p.character] < 0) {
            mp1_guest_dirs::dress_bag(rdram, characters[i], p.character);
        }
        mp1_voices::dress(characters[i], p.character, extras[p.character]);
        mp1_guest_dirs::dress_costume(rdram, characters[i], p.character, p.costume);
        MEM_B(mp1::CHARACTER, player) = characters[i];
        // All four's coins go into the bank, as MP2's (mp2_goto_hook).
        MEM_H(mp1::FLAGS, player) = (MEM_H(mp1::FLAGS, player) & ~1) | (p.computer && minigame.kind != Kind::Bank ? 1 : 0);
        MEM_H(mp1::COINS, player) = (int16_t)p.coins;
        MEM_H(mp1::COINS_MG, player) = 0;
        // Its scenes' status panels in the colour MP3's are in on the board (mp1-patches/panels.c).
        // Its opening's are grey: no turn has been played, and MP3 clears its own colours only as the board's first
        // turn starts, after it. Until then they are whatever the players had at the mode select, where the saved
        // game's players are read in, colours too: one left at 2 there is a red panel all through the opening.
        MEM_B(mp1::TURN_STATUS, player) =
            minigame.kind == Kind::Scene && minigame.id != mp1::BOARD_INTRO ? p.color : 0;
    }
    records::put_in(rdram, 1);
    if (is_minigame(minigame.kind)) {
        combined_room_books::begin(1, minigame.type < 0 ? minigame.id : mp1::SLOT_CAR_TRACKS[minigame.type], false);
    }
    if (minigame.kind == Kind::Ending) {
        // The party's end, as its board pushes it (mp1::BONUS, ENDING, NO_STARS): every Star and the bonus Stars'
        // counts, its board and turns, and the history the bonus Stars go back by (its board's entry under theirs).
        // Without the party's Bonus, straight to the Superstar.
        int stars = 0;
        for (int i = 0; i < 4; i++) {
            const gpr player = mp1::PLAYERS + i * mp1::PLAYER_SIZE;
            const Player& p = minigame.players[i];
            MEM_H(mp1::STARS, player) = (int16_t)p.stars;
            MEM_H(mp1::COINS_TOTAL, player) = (int16_t)p.game_prize;
            MEM_H(mp1::COINS_MAX, player) = (int16_t)p.coin_prize;
            MEM_B(mp1::HAPPENINGS, player) = (uint8_t)p.happenings;
            stars += p.stars;
        }
        const int32_t first = !minigame.bonus_stars ? mp1::ENDING : stars == 0 ? mp1::NO_STARS : mp1::BONUS;
        MEM_H(0, mp1::CURRENT_PLAYER) = 0;
        MEM_H(0, mp1::PARTY_MODE) = mp1::PARTY_MODE_PARTY;
        MEM_H(0, mp1::BOARD) = (int16_t)minigame.pot;
        MEM_H(0, mp1::MAX_TURNS) = (int16_t)(minigame.stake & 0xFF);
        MEM_H(0, mp1::CURRENT_TURN) = (int16_t)(minigame.stake >> 8);
        MEM_B(0, mp1::SKIP_EXPLANATION) = 0;
        set_flag(rdram, mp1::FEATURE_FLAGS, mp1::FLAG_BOWSER_CHANCE_TIME, false);
        MEM_H(0, mp1::OMOVLHISIDX) = 1;
        MEM_W(0, mp1::OMOVLHIS) = mp1::BOARD_FIRST + minigame.pot;
        MEM_H(4, mp1::OMOVLHIS) = 0;
        MEM_H(6, mp1::OMOVLHIS) = mp1::SCENE_STAT;
        MEM_W(mp1::OMOVLHIS_SIZE, mp1::OMOVLHIS) = first;
        MEM_H(mp1::OMOVLHIS_SIZE + 4, mp1::OMOVLHIS) = 0;
        MEM_H(mp1::OMOVLHIS_SIZE + 6, mp1::OMOVLHIS) = mp1::SCENE_STAT;
        if ((int16_t)MEM_H(0, mp1::SONG) >= 0) {
            guest_sound(rdram, mp1_func_80060198);
        }
        if (first == mp1::ENDING) {
            mp1_boot_sound_set = false; // the Superstar's scene is the title's set's, as the boot left it
            // MP1 always gives its bonus Stars, and their scene ranks the players for this one: without it all four
            // places are player 1. By MP3's Results' rule (mp3-patches/boards.c): Stars, coins, the lower number.
            int ranking[4] = { 0, 1, 2, 3 };
            std::stable_sort(ranking, ranking + 4, [&](int a, int b) {
                const Player& x = minigame.players[a];
                const Player& y = minigame.players[b];
                return x.stars != y.stars ? x.stars > y.stars : x.coins > y.coins;
            });
            for (int i = 0; i < 4; i++) MEM_H(i * 2, mp1::RANKING) = (int16_t)ranking[i];
        }
        *overlay = first;
        *event = 0;
        *stat = mp1::SCENE_STAT;
        fprintf(stderr, "[combined] %.3f s: MP1 resumed %.1f ms after MP3 asked, for its party end (0x%02X), board %d,"
            " turn %d of %d, bonus %d\n", seconds(), resumed_ms, first, minigame.pot, minigame.stake >> 8,
            minigame.stake & 0xFF, minigame.bonus_stars);
        return;
    }
    if (minigame.kind == Kind::Bank) {
        // Its results, from the coin bank on (mp1-patches/bank.c), as MP2's (mp2_goto_hook), with MP3's Results' song
        // playing on under it: MP1's own results play the one the Superstar's scene started, and start none.
        for (int i = 0; i < 4; i++) {
            MEM_H(mp1::STARS, mp1::PLAYERS + i * mp1::PLAYER_SIZE) = (int16_t)minigame.players[i].stars;
            MEM_H(i * 2, mp1::RANKING) = (int16_t)minigame.ranking[i];
            MEM_H(i * 2, mp1::BONUS_STARS) = 0;
        }
        MEM_H(0, mp1::CURRENT_PLAYER) = 0;
        MEM_H(0, mp1::PARTY_MODE) = mp1::PARTY_MODE_PARTY;
        MEM_H(0, mp1::BOARD) = (int16_t)minigame.pot;
        MEM_H(0, mp1::MAX_TURNS) = (int16_t)(minigame.stake & 0xFF);
        MEM_H(0, mp1::CURRENT_TURN) = (int16_t)(minigame.stake >> 8);
        MEM_B(0, mp1::SKIP_EXPLANATION) = 0;
        MEM_H(0, mp1::OMOVLHISIDX) = 1;
        MEM_W(0, mp1::OMOVLHIS) = mp1::BOARD_FIRST + minigame.pot;
        MEM_H(4, mp1::OMOVLHIS) = 0;
        MEM_H(6, mp1::OMOVLHIS) = mp1::SCENE_STAT;
        MEM_W(mp1::OMOVLHIS_SIZE, mp1::OMOVLHIS) = mp1::RESULTS;
        MEM_H(mp1::OMOVLHIS_SIZE + 4, mp1::OMOVLHIS) = 0;
        MEM_H(mp1::OMOVLHIS_SIZE + 6, mp1::OMOVLHIS) = mp1::RESULTS_STAT;
        minigame.guest_bank = (int32_t)MEM_W(0, mp1::BANK);
        MEM_W(0, mp1::BANK) = minigame.bank;
        MEM_B(0, mp1::BANK_FIRST) = 0;
        MEM_H(0, mp1::RESULTS_OVER) = 0;
        mp1_boot_sound_set = false; // the title's set, as the boot left it
        if ((int16_t)MEM_H(0, mp1::SONG) >= 0) {
            guest_sound(rdram, mp1_func_80060198); // else it would hold MP3's (below)
        }
        MEM_H(0, mp1::MUSIC_LEVEL) = 0x7FFF;
        mp3_music::start(false);
        *overlay = mp1::RESULTS;
        *event = 0;
        *stat = mp1::RESULTS_STAT;
        fprintf(stderr, "[combined] %.3f s: MP1 resumed %.1f ms after MP3 asked, for its bank, board %d, %d coins in it\n",
            seconds(), resumed_ms, minigame.pot, minigame.bank);
        return;
    }
    if (minigame.kind == Kind::Scene) {
        // One of its board scenes, as its board goes there: the one on the space MP1's current player, MP1's board
        // and turn for its look and its sums (Bowser's coins, Boo's), every Star, and the history the scene goes back
        // by (its own entry over its board's, which the Bowser space's minigame returns to as MP1's board does).
        for (int i = 0; i < 4; i++) {
            MEM_H(mp1::STARS, mp1::PLAYERS + i * mp1::PLAYER_SIZE) = (int16_t)minigame.players[i].stars;
        }
        MEM_H(0, mp1::CURRENT_PLAYER) = (int16_t)minigame.player;
        MEM_H(0, mp1::PARTY_MODE) = mp1::PARTY_MODE_PARTY;
        MEM_H(0, mp1::BOARD) = (int16_t)minigame.pot;
        MEM_H(0, mp1::MAX_TURNS) = (int16_t)(minigame.stake & 0xFF);
        MEM_H(0, mp1::CURRENT_TURN) = (int16_t)(minigame.stake >> 8);
        MEM_B(0, mp1::SKIP_EXPLANATION) = minigame.skip_rules ? 1 : 0; // the Bowser space's minigame's
        set_flag(rdram, mp1::FEATURE_FLAGS, mp1::FLAG_BOWSER_CHANCE_TIME, false);
        set_flag(rdram, mp1::FEATURE_FLAGS, mp1::FLAG_KOOPA_ALT, false);
        if (minigame.id == mp1::PEACH_PLANT || minigame.id == mp1::PEACH_STEAL) {
            // Its pot (opponent's low four bits) and the pot's owner (bits 4 to 6, the player + 1, 0 none).
            const int pot = minigame.opponent & 0xF;
            for (int i = 0; i < mp1::PEACH_POT_COUNT; i++) MEM_H(i * 2, mp1::PEACH_POTS) = (int16_t)-1;
            MEM_H(pot * 2, mp1::PEACH_POTS) = (int16_t)(((minigame.opponent >> 4) & 7) - 1);
            MEM_H(0, mp1::PEACH_POT) = (int16_t)pot;
        }
        else {
            MEM_H(0, mp1::START_PASSES) = (int16_t)minigame.opponent;
        }
        if (minigame.id == mp1::BOWSER_MARIO || minigame.id == mp1::HAPPENING_MARIO) {
            MEM_H(0, mp1::CASTLE_TOP) = (int16_t)(minigame.opponent & 1); // who is at the top: 1 Bowser, 0 Toad
        }
        if (minigame.id == mp1::STAR) {
            // The chain the player is on (opponent's low byte) and Toad's island (bit 8), for its backdrop.
            MEM_H(mp1::CHAIN, mp1::PLAYERS + minigame.player * mp1::PLAYER_SIZE) = (int16_t)(minigame.opponent & 0xFF);
            MEM_H(0, mp1::YOSHI_ISLAND) = (int16_t)((minigame.opponent >> 8) & 1);
        }
        if (minigame.id == mp1::ROULETTE_COURSE || minigame.id == mp1::ROULETTE_FORK) {
            MEM_H(0, mp1::ROULETTE_AT) = (int16_t)minigame.opponent;
            MEM_H(0, mp1::ROULETTE_WON) = 0;
        }
        if (minigame.id == mp1::WHOMP_DK) {
            // Its Whomp (opponent's low two bits) and the Whomp's place (bit 4).
            const int whomp = minigame.opponent & 3;
            MEM_H(0, mp1::WHOMP_AT) = (int16_t)whomp;
            if (whomp < 3) MEM_H(whomp * 2, mp1::WHOMP_PLACES) = (int16_t)((minigame.opponent >> 4) & 1);
        }
        if (minigame.id == mp1::LOTTERY_PEACH) {
            // The lottery as MP3 keeps it (opponent: the seeds taken in bits 0 to 3, Bowser's in bits 4 and 5, 0x40
            // drawn): undrawn, or with none or all taken, LOTTERY_LEFT 0, so the scene draws them again itself.
            const int state = minigame.opponent;
            int left = 4;
            for (int i = 0; i < 4; i++) {
                const bool taken = ((state >> i) & 1) != 0;
                left -= taken ? 1 : 0;
                MEM_H(i * 2, mp1::LOTTERY_SEEDS) = (int16_t)(taken ? minigame.player : -1);
            }
            MEM_H(0, mp1::LOTTERY_LEFT) = (int16_t)((state & 0x40) && left >= 1 && left <= 3 ? left : 0);
            MEM_H(0, mp1::LOTTERY_WINNER) = (int16_t)((state >> 4) & 3);
            MEM_H(0, mp1::LOTTERY_WON) = 0;
        }
        if (minigame.id == mp1::DOORS_LUIGI) {
            // The switch (opponent's bit 0), the doors' count (bits 1 and 2), the Star's place (bits 4 to 7) and the
            // steps left (bits 8 to 14), for its computer's answer; not paid yet.
            MEM_H(0, mp1::DOOR_SWITCH) = (int16_t)(minigame.opponent & 1);
            MEM_H(0, mp1::DOOR_COUNT) = (int16_t)((minigame.opponent >> 1) & 3);
            MEM_H(0, mp1::DOOR_PAID) = 0;
            MEM_H(0, mp1::STAR_PLACE) = 0;
            MEM_H(0, mp1::STAR_PLACES) = (int16_t)((minigame.opponent >> 4) & 0xF);
            MEM_B(minigame.player * mp1::PLAYER_STEPS, mp1::STEPS_LEFT) = (uint8_t)((minigame.opponent >> 8) & 0x7F);
        }
        if (minigame.id == mp1::THWOMP_YOSHI) {
            // Its Thwomp (opponent's bit 0) and both tolls (bits 1 to 6, 7 to 12).
            MEM_H(0, mp1::THWOMP_TOLLS) = (int16_t)((minigame.opponent >> 1) & 0x3F);
            MEM_H(2, mp1::THWOMP_TOLLS) = (int16_t)((minigame.opponent >> 7) & 0x3F);
            MEM_H(0, mp1::THWOMP_AT) = (int16_t)(minigame.opponent & 1);
            MEM_H(0, mp1::THWOMP_PAID) = 0;
        }
        if (minigame.id == mp1::HAPPENING_YOSHI) {
            MEM_H(0, mp1::YOSHI_ISLAND) = (int16_t)(minigame.opponent & 1); // Toad's island before the trick
        }
        if (minigame.id == mp1::CANNON_WARIO) {
            // The cannon (opponent's bits 0 and 1; the even ones' body is model 0xF) and the targets (bit 2).
            MEM_H(0, mp1::CANNON_AT) = (int16_t)(minigame.opponent & 3);
            MEM_H(0, mp1::CANNON_MODEL) = (int16_t)((minigame.opponent & 1) ? 0 : 1);
            MEM_H(0, mp1::CANNON_TARGETS) = (int16_t)((minigame.opponent >> 2) & 1);
        }
        if (minigame.id == mp1::SWAP_WARIO) {
            MEM_H(0, mp1::CANNON_TARGETS) = (int16_t)(minigame.opponent & 1); // the targets before the swap
        }
        if (minigame.id == mp1::FLY_GUY_WARIO) {
            // The targets (opponent's bit 0), the Star's place (bits 1 to 4), the steps left (bits 5 to 7), each player
            // on path 3 or not (bits 8 to 11), for its computer's choice; nothing chosen yet.
            MEM_H(0, mp1::CANNON_TARGETS) = (int16_t)(minigame.opponent & 1);
            MEM_H(0, mp1::STAR_PLACE) = 0;
            MEM_H(0, mp1::STAR_PLACES) = (int16_t)((minigame.opponent >> 1) & 0xF);
            MEM_B(minigame.player * mp1::PLAYER_STEPS, mp1::STEPS_LEFT) = (uint8_t)((minigame.opponent >> 5) & 7);
            for (int i = 0; i < 4; i++) {
                MEM_H(mp1::CHAIN, mp1::PLAYERS + i * mp1::PLAYER_SIZE) =
                    (minigame.opponent >> (8 + i)) & 1 ? mp1::FLY_GUY_PATH : 0;
            }
            MEM_H(0, mp1::FLY_GUY_TO) = -1;
        }
        MEM_H(0, mp1::OMOVLHISIDX) = 1;
        MEM_W(0, mp1::OMOVLHIS) = mp1::BOARD_FIRST + minigame.pot;
        MEM_H(4, mp1::OMOVLHIS) = 0;
        MEM_H(6, mp1::OMOVLHIS) = mp1::SCENE_STAT;
        MEM_W(mp1::OMOVLHIS_SIZE, mp1::OMOVLHIS) = minigame.id;
        MEM_H(mp1::OMOVLHIS_SIZE + 4, mp1::OMOVLHIS) = 0;
        MEM_H(mp1::OMOVLHIS_SIZE + 6, mp1::OMOVLHIS) = mp1::SCENE_STAT;
        // MP3's board song plays on under it (mp3_music), but the opening's, which MP1 plays before a board has a song.
        // A song MP1 still marks as playing (its boot's; a trip's is stopped as it ends, mp1_silence) would hold MP3's
        // for the whole scene, as a scene's own song does: MP1's music is stopped first, so only the scene's own song
        // holds MP3's.
        const int song_was = (int16_t)MEM_H(0, mp1::SONG);
        if (minigame.id != mp1::BOARD_INTRO) {
            if (song_was >= 0) {
                guest_sound(rdram, mp1_func_80060198);
            }
            // Its music's volume where its board has it, not where the last scene left it.
            MEM_H(0, mp1::MUSIC_LEVEL) = 0x7FFF;
            mp3_music::start(true);
        }
        *overlay = minigame.id;
        // The Fly Guy asked again after his second menu's map, at that menu (its event 2), as MP1's board asks him, and
        // Boo after his, at the window it was asked from (BOO_MAP), and Mario's castle's Toad after his (CASTLE_MAP).
        *event = minigame.id == mp1::BOO ? (int16_t)(minigame.opponent & 3) :
            minigame.id == mp1::BOWSER_MARIO ? (int16_t)((minigame.opponent >> 1) & 1) :
            minigame.id == mp1::FLY_GUY_WARIO && (minigame.opponent & 0x1000) ? 2 : 0;
        *stat = mp1::SCENE_STAT;
        fprintf(stderr, "[combined] %.3f s: MP1 resumed %.1f ms after MP3 asked, for its scene 0x%02X, board %d, turn %d"
            " of %d, MP1's song %d\n", seconds(), resumed_ms, minigame.id, minigame.pot, minigame.stake >> 8,
            minigame.stake & 0xFF, song_was);
        return;
    }
    MEM_H(0, mp1::MINIGAME_ID) = (int16_t)(minigame.type < 0 ? minigame.id : mp1::SLOT_CAR_TRACKS[minigame.type]);
    MEM_B(0, mp1::SKIP_EXPLANATION) = minigame.skip_rules ? 1 : 0;
    if (minigame.kind == Kind::Item) {
        // A 1-player one: the player alone in group 0 (its explanation's), and MP1's current player, as on its board.
        MEM_H(0, mp1::CURRENT_PLAYER) = (int16_t)minigame.player;
    }
    *overlay = mp1::INSTRUCTIONS;
    *event = 0;
    *stat = mp1::EXPLANATION_STAT;
    fprintf(stderr, "[combined] %.3f s: MP1 resumed %.1f ms after MP3 asked, for its %s minigame 0x%02X, to 0x%02X%s\n",
        seconds(), resumed_ms, kind_names[(int)minigame.kind], minigame.id, (int)*overlay,
        minigame.skip_rules ? ", its rules hidden" : "");
}
#endif

namespace {
    // MP3's players, into what crosses, and whether MP3 hides its minigames' explanations: the pause menu's setting in
    // a party, View Rules or Skip Rules in the Mini-Game Room, which sets the same one for the minigame picked.
    void mp3_players(uint8_t* rdram) {
        minigame.skip_rules = MEM_B(0, mp3::HIDE_EXPLANATIONS) == 1;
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
                .game_prize = (int16_t)MEM_H(mp3::GAME_PRIZE, player),
                .coin_prize = (int16_t)MEM_H(mp3::COIN_PRIZE, player),
                .happenings = (int8_t)MEM_B(mp3::HAPPENING_PRIZE, player),
                .items = { (int8_t)MEM_B(mp3::ITEM_NO, player), (int8_t)MEM_B(mp3::ITEM_NO + 1, player),
                    (int8_t)MEM_B(mp3::ITEM_NO + 2, player) },
                .color = (uint8_t)MEM_B(mp3::COLOR, player),
            };
        }
        if (const char* characters = std::getenv("COMBINED_CHARACTERS")) {
            for (int i = 0; i < 4 && characters[i] >= '0' && characters[i] < '0' + EXTRA; i++) {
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

// The Mini-Game Room's (mp3-patches/minigame_room.c).
namespace {
    // The guest's minigame picked in the room, until MP3 is back in the room or gone from it (0: none).
    int room_game = 0;
    int room_id = 0;
    // Its type, picked at its first play and the same at each "Play again", -1 not picked.
    int room_type = -1;

    // A line of the played list: "MP2 0x25", the game and its minigame's ID (MP3's its unlock bit); false for no such
    // minigame. MP3's bits are written into its memory and a list can be another player's, so none is past its table.
    using MinigameKey = std::pair<int, int>;
    bool played_line(const std::string& game, const std::string& id, MinigameKey& key) {
        const int g = game == "MP1" ? 1 : game == "MP2" ? 2 : game == "MP3" ? 3 : 0;
        if (g == 0 || id.empty()) {
            return false;
        }
        const long n = std::strtol(id.c_str(), nullptr, 0);
        if (n < 0 || n > 0xFF || (g == 3 && n >= mp3::MINIGAMES)) {
            return false;
        }
        key = { g, (int)n };
        return true;
    }

    // This player's list of the minigames that have come up in a party, open in the room, in a file beside the
    // launcher's ROMs: the guests', and MP3's that came up online (its others are in its save, which no match writes).
    std::filesystem::path played_path() {
        return recomp::get_config_path() / "played_minigames.txt";
    }

    std::set<MinigameKey>& own_played() {
        static std::set<MinigameKey> played = [] {
            std::set<MinigameKey> read;
            std::ifstream in(played_path());
            std::string game;
            std::string id;
            MinigameKey key;
            while (in >> game >> id) {
                if (played_line(game, id, key)) {
                    read.insert(key);
                }
            }
            return read;
        }();
        return played;
    }

    // The list the room goes by: this player's, or in an online match the host's, the same on every PC.
    std::set<MinigameKey>& played_minigames() {
        static std::set<MinigameKey> played = own_played();
        return played;
    }

    // The whole list's file again, after a rewind took a minigame off it.
    void save_played() {
        std::ofstream out(played_path(), std::ios::trunc);
        char line[16];
        for (const auto& [game, id] : own_played()) {
            std::snprintf(line, sizeof(line), "MP%d 0x%02X\n", game, id);
            out << line;
        }
        out.close();
        fprintf(stderr, "[combined] the Mini-Game Room's list put back with a rewind, %zu minigames%s\n",
            own_played().size(), out ? "" : ", but its file could not be written");
    }

    // A minigame that came up in a party, online too: in this player's own list from now on.
    void minigame_found(int game, int id) {
        if (!own_played().emplace(game, id).second) {
            return;
        }
        std::error_code ec;
        std::filesystem::create_directories(recomp::get_config_path(), ec);
        std::ofstream out(played_path(), std::ios::app);
        char line[16];
        std::snprintf(line, sizeof(line), "MP%d 0x%02X\n", game, id);
        out << line << std::flush;
        fprintf(stderr, "[combined] MP%d's minigame 0x%02X open in the Mini-Game Room from now on%s\n", game, id,
            out ? "" : ", but its file could not be written");
    }

    // A guest's minigame in a party.
    void minigame_played(int game, int id) {
        played_minigames().emplace(game, id);
        minigame_found(game, id);
    }

    // MP3 leaving for one of its own minigames' explanation, whose code sets its unlock bit. The save keeps that, but
    // an online match's save is a copy, so there it goes in this player's list. Not from the room (mgenter), where a
    // minigame is only picked, open on the host's save.
    void mp3_minigame_played(uint8_t* rdram, int32_t from, int32_t to) {
        const int index = (int8_t)MEM_B(0, mp3::MINIGAME_INDEX);
        if (own_files_online && to == mp3::INSTRUCTIONS && from != mp3::MGENTER && index >= 1 && index <= mp3::MINIGAMES) {
            minigame_found(3, index - 1);
        }
    }

    // MP3's minigames in the list (they came up online), open in MP3 as its own unlocks: its save has them from its next
    // write on. Every overlay change, as MP3 reads its save, or clears it, between two.
    void mp3_unlocks(uint8_t* rdram) {
        for (auto it = played_minigames().lower_bound({ 3, 0 }); it != played_minigames().end(); ++it) {
            const gpr at = mp3::MG_UNLOCK + it->second / 8;
            MEM_B(0, at) = (int8_t)((uint8_t)MEM_B(0, at) | 1 << it->second % 8);
        }
    }

    // MP3 back from a guest's minigame, its screen held closed by the wipe its board (or the room) left with, and what
    // comes next opens with WipeCreateIn(0xFF, ...), the type that wipe left. After a party's minigame that is the
    // board's Tumble stripes (type 0xA, its wipe to the explanation: ovl_80_shared_board's D_800D1380), whose closed hold
    // drew Tumble's outline on the black and whose opening wiped the results in through stripes with Tumble over them.
    // MP3's own minigames leave with a fade (mp3-patches/boards.c's WipeCreateOut, whatever wipe they ask for), so their
    // results fade in. A guest's minigame ends in its own fade to black, so MP3 holds black and opens with a fade too,
    // the type set here as an MP3 minigame's WipeCreateOut sets its.
    void mp3_wipe_after_guest(uint8_t* rdram) {
        MEM_B(0, mp3::WIPE_TYPE) = mp3::WIPE_FADE;
    }

    // The guest's minigame picked in the room, at mgenter's goto to the stand-in (its instructions or itself): played
    // with MP3's players, the teams the room's (its teams screen for 1 vs 3 and 2 vs 2; the first player alone for an
    // Item one, against the second for a Duel), then to mgenter's "Want to play again?" as after its own, which names it
    // (mp3-patches/play_again.c) and plays it again, coming here once more, or goes back to the room.
    void room_play(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
        const int game = room_game;
        const int id = room_id;
        const int index = (int8_t)MEM_B(0, mp3::MINIGAME_INDEX);
        const int type = index >= 1 ? MEM_B((index - 1) * mp3::MINIGAME_SIZE, mp3::MINIGAME_TABLE) : -1;
        const Kind kind = mp3::kind(type);
        const Guest state = game == 1 ? mp1_state : mp2_state;
        bool teams = true;
        if (kind == Kind::OneVsThree || kind == Kind::TwoVsTwo) {
            teams = mp3_kind(rdram, type) == kind;
        }
        if (kind == Kind::None || state != Guest::Parked || !teams) {
            fprintf(stderr, "[combined] %.3f s: the Mini-Game Room's MP%d minigame 0x%02X: %s; MP3's stand-in 0x%02X plays\n",
                seconds(), game, id, kind == Kind::None ? "no kind" : !teams ? "the teams not its kind's" : "the game not there",
                index);
            room_game = 0;
            room_id = 0;
            return;
        }
        const int course = game == 2 ? mp2::drivers_ed_course(id) : -1;
        const int track = game == 1 ? mp1::slot_car_track(id) : -1;
        if (track >= 0) room_type = track;
        minigame = Minigame{ .kind = kind, .game = game,
            .id = course >= 0 ? mp2::DRIVERS_ED : track >= 0 ? mp1::SLOT_CAR_DERBY : id, .player = 0, .opponent = 1,
            .course = course, .type = room_type,
            .choose = game == 2 && course < 0 && kind != Kind::Duel && room_type < 0 };
        mp3_players(rdram);
        for (Player& p : minigame.players) {
            p.costume = party_costumes::of_guest_minigame(rdram, game, minigame.id, p.character, true);
        }
        for (int i = 0; i < 4; i++) {
            switch (kind) {
            case Kind::Item:
                minigame.players[i].group = i == 0 ? 0 : 1;
                break;
            case Kind::Duel:
                minigame.players[i].group = i < 2 ? i : 2;
                break;
            case Kind::OneVsThree:
            case Kind::TwoVsTwo:
                break;
            default:
                minigame.players[i].group = i;
                break;
            }
        }
        fprintf(stderr, "[combined] %.3f s: the Mini-Game Room's %s minigame (MP3's 0x%02X standing in) -> MP%d's 0x%02X;"
            " teams %d%d%d%d, characters %d %d %d %d\n", seconds(), kind_names[(int)kind], index, game, id,
            minigame.players[0].group, minigame.players[1].group, minigame.players[2].group, minigame.players[3].group,
            minigame.players[0].character, minigame.players[1].character, minigame.players[2].character,
            minigame.players[3].character);
        mark = std::chrono::steady_clock::now();
        switch_slot(rdram, game == 1 ? mp1::SLOT : 1, "the Mini-Game Room's minigame");
        mp3_wipe_after_guest(rdram);
        room_type = minigame.type;

        // To mgenter's "Want to play again?", its entry in the history (mgenter's own as it left for the instructions), as
        // MP3's own minigames return; without one, or with no type picked (B), to the room's, which is under it.
        const auto entry_of = [&](int32_t ovl) {
            int16_t at = (int16_t)MEM_H(0, mp3::OMOVLHISIDX);
            while (at >= 0 && (int32_t)MEM_W(at * mp3::OMOVLHIS_SIZE, mp3::OMOVLHIS) != ovl) {
                at--;
            }
            return at;
        };
        int16_t top = minigame.cancelled ? -1 : entry_of(mp3::MGENTER);
        if (top < 0) {
            top = std::max<int16_t>(entry_of(mp3::MGMODE), 0);
            room_game = 0;
            room_id = 0;
        }
        const gpr entry = mp3::OMOVLHIS + top * mp3::OMOVLHIS_SIZE;
        if (room_game == 0 && (int32_t)MEM_W(0, entry) != mp3::MGMODE) {
            // Not in the history (none of MP3's own ways there): the room's own entry, as it sets it before leaving.
            MEM_W(0, entry) = mp3::MGMODE;
            MEM_H(4, entry) = 1;
            MEM_H(6, entry) = 0x84;
        }
        MEM_H(0, mp3::OMOVLHISIDX) = top;
        *overlay = (int32_t)MEM_W(0, entry);
        *event = (int16_t)MEM_H(4, entry);
        *stat = (uint16_t)MEM_H(6, entry);
        fprintf(stderr, "[combined] %.3f s: MP3 back to %s, 0x%02X (event %d, stat 0x%X)\n", seconds(),
            room_game != 0 ? "\"Want to play again?\"" : "the room", (int)*overlay, (int)*event, (int)*stat);
    }
}

// src/bank.cpp's: a minigame bought with the coin bank's coins, open as one that came up in a party is. MP3's own are
// put in its save's bits by the patch that sells them, and by mp3_unlocks from the list.
void combined_room_open(int game, int id) {
    minigame_played(game, id);
}

// combined_room_unlocked(game, id): a guest's minigame (2 MP2, 1 MP1, by its ID) open in the room (1: it has come up
// in a party, or every one with COMBINED_ROOM_ALL), not yet (0), or its game not there to play it (-1). MP2's Driver's
// Ed, which no party has, is open from the start. MP1's Slot Car Derby in a party opens both its tracks' books; one of
// them bought opens that one.
extern "C" void combined_room_unlocked(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int game = (int32_t)ctx->r4;
    const int id = (int32_t)ctx->r5;
    static const bool all = env_or("COMBINED_ROOM_ALL", 0) != 0;
    const Guest state = game == 1 ? mp1_state : game == 2 ? mp2_state : Guest::Off;
    if (state == Guest::Off) {
        ctx->r2 = -1;
        return;
    }
    const auto in_list = [&](int i) { return played_minigames().count({ game, i }) != 0; };
    bool open = all || (game == 2 && mp2::drivers_ed_course(id) >= 0) || in_list(id);
    if (game == 1 && mp1::slot_car_track(id) >= 0) {
        open = open || in_list(mp1::SLOT_CAR_DERBY);
    }
    else if (game == 1 && id == mp1::SLOT_CAR_DERBY) {
        open = open || in_list(mp1::SLOT_CAR_TRACKS[0]) || in_list(mp1::SLOT_CAR_TRACKS[1]); // known to the roulette
    }
    ctx->r2 = open ? 1 : 0;
}

// MP2's own ID of a minigame the room has by its own (src/room_books.cpp): Driver's Ed's courses.
int combined_room_mp2_minigame(int id) {
    return mp2::drivers_ed_course(id) < 0 ? id : mp2::DRIVERS_ED;
}

// And MP1's: Slot Car Derby's tracks.
int combined_room_mp1_minigame(int id) {
    return mp1::slot_car_track(id) < 0 ? id : mp1::SLOT_CAR_DERBY;
}

// MP2 and then MP1 boot, each parked before the next goes on, at MP3's first pad flush (src/online.cpp's
// __wrap_mp_netplay_flush, on MP3's main thread). The flush is what counts a match's frames, so every player's copy
// leaves for them at the same one. They booted at MP3's first two pictures (frame_hook), which its scheduler's thread
// shows when the graphics are done with them, in real time: one copy was often a match frame later than another, and
// the host had to repair it.
void combined_boot_guests(uint8_t* rdram) {
    if (guests_booted) {
        return;
    }
    guests_booted = true;
    combined_bank::offer_looks();
    combined_boards_map_roms(); // src/boards.cpp: the guests' ROMs in MP3's cartridge space, before MP2's boot
    fresh_start::take(); // for starts_over; after the mapping, which a program does once
    if (env_or("COMBINED_MP2", 1) != 0) {
        boot_mp2(rdram);
    }
#if COMBINED_WITH_MP1
    if (env_or("COMBINED_MP1", 1) != 0) {
        boot_mp1(rdram);
    }
#endif
}

// The main sound set put back in a guest's first frames after its boot's trip (mp1_boot_sound_set), at its pad flushes
// (src/online.cpp's __wrap_mp_netplay_flush): on the guest's main thread, on the same match frame on every PC. Done as
// a picture was shown, which is each PC's own time, it came a frame apart on two PCs (the checker saw them differ), and
// one whose picture came after the reload's call would have kept the title's sounds.
void combined_guest_sound_set(uint8_t* rdram, int slot) {
    if (slot == 1 && mp2_boot_sound_set && mp2_state == Guest::Playing && MEM_H(0, mp2::SOUND_SET) == 1) {
        // Nowhere MP2 goes for MP3 has the title's set.
        mp2_boot_sound_set = false;
        MEM_H(0, mp2::SOUND_SET) = 0;
        fprintf(stderr, "[combined] %.3f s: MP2's sounds the main set's, not the title's its boot set\n", seconds());
    }
#if COMBINED_WITH_MP1
    if (slot == mp1::SLOT && mp1_boot_sound_set && mp1_state == Guest::Playing && MEM_H(0, mp1::SOUND_SET) == 1) {
        // Where MP1 went from its boot's trip is the main set's: a scene or an explanation (the Superstar's
        // scene, the title's set's, clears mp1_boot_sound_set).
        mp1_boot_sound_set = false;
        MEM_H(0, mp1::SOUND_SET) = 0;
        fprintf(stderr, "[combined] %.3f s: MP1's sounds the main set's, not the title's its boot set\n", seconds());
    }
#endif
}

// MP3's party setup with the characters in what they were just given to wear, at each of MP3's pad flushes
// (src/online.cpp's __wrap_mp_netplay_flush): the choice and the star after it are one scene, which MP3 doesn't leave
// between them. On MP3's main thread, at the same match frame on every PC.
void combined_dress_setup(uint8_t* rdram) {
    if ((int32_t)MEM_W(0, mp3::OMOVL) == mp3::PARTY_SETUP) {
        party_costumes::dress_setup(rdram);
    }
}

// The program's own files a game reads, for an online match's save (src/online.cpp: the engine sends them after the
// host's save): the guests' minigame records ("R MP2 1 4950" a line) and the room's played list ("P MP2 0x25", MP3's
// found online too, which its save may not have yet), and the guest boards' records ("B mp2-horror-land 3 1 0 0 2 0 0 0 0",
// src/board_records.cpp), and the choice of minigames where it was changed ("T games 5", src/minigame_toggles.cpp), the
// party options that were ("O bomb 0", src/party_options.cpp), and the costumes each character wears of those bought ("C 3 2", src/bank.cpp).
// This player's own, after a match by another host's as well.
// in_match: the match's instead, as they are now, for one that goes on from its latest turn for a player who is back:
// what was picked in its party's setup is only there. No costume is bought or changed in a match: the host's.
static std::vector<uint8_t> files_text(bool in_match) {
    std::string text;
    char line[48];
    for (const auto& [key, value] : own_files_online && !in_match ? records::own() : records::kept()) {
        std::snprintf(line, sizeof(line), "R MP%d %d %u\n", key.first, key.second, (unsigned)value);
        text += line;
    }
    for (const auto& [game, id] : in_match ? played_minigames() : own_played()) {
        std::snprintf(line, sizeof(line), "P MP%d 0x%02X\n", game, id);
        text += line;
    }
    text += combined_board_records::own_lines(in_match);
    text += combined_minigame_toggles::own_lines(in_match);
    text += combined_party_options::own_lines(in_match);
    text += combined_bank::own_lines();
    return std::vector<uint8_t>(text.begin(), text.end());
}

std::vector<uint8_t> combined_own_files() { return files_text(false); }
std::vector<uint8_t> combined_match_files() { return files_text(true); }

void combined_boards_match_starts(); // src/boards.cpp: the board picked, the same on every PC

// Every player, the host too, as the match starts: the host's (empty for a new save), in place of this PC's own for the
// rest of the run, which are never written over from then on. The bytes are the host's, so only lines that read as one
// are taken, as the files are read.
void combined_use_own_files(const std::vector<uint8_t>& bytes) {
    if (!own_files_online) {
        records::own() = records::kept();
    }
    own_files_online = true;
    records::kept().clear();
    played_minigames().clear();
    combined_board_records::use_hosts();
    combined_boards_match_starts();
    combined_minigame_toggles::use_hosts();
    combined_party_options::use_hosts();
    combined_bank::use_hosts();
    std::istringstream in(std::string(bytes.begin(), bytes.end()));
    std::string line;
    int records_taken = 0, played_taken = 0, boards_taken = 0;
    while (std::getline(in, line)) {
        if (combined_board_records::use_line(line)) {
            boards_taken++;
            continue;
        }
        if (combined_minigame_toggles::use_line(line)) {
            fprintf(stderr, "[combined] the host's choice of minigames: %s\n", line.substr(2, 9).c_str());
            continue;
        }
        if (combined_party_options::use_line(line)) {
            fprintf(stderr, "[combined] the host's party options: %s\n", line.substr(2, 12).c_str());
            continue;
        }
        if (combined_bank::use_line(line)) {
            continue;
        }
        std::istringstream words(line);
        std::string kind, game, id;
        words >> kind >> game >> id;
        const int g = game == "MP1" ? 1 : game == "MP2" ? 2 : 0;
        MinigameKey key;
        if (kind == "R" && g != 0 && !id.empty()) {
            const int index = std::atoi(id.c_str());
            long value = -1;
            words >> value;
            if (index >= 0 && index < records::game_of(g).count && value >= 0 && value <= 0xFFFF) {
                records::kept()[{ g, index }] = (uint16_t)value;
                records_taken++;
            }
        }
        else if (kind == "P" && played_line(game, id, key)) {
            played_minigames().insert(key);
            played_taken++;
        }
    }
    fprintf(stderr, "[combined] online: the host's %d minigame records, %d played minigames and %d boards' records, for"
        " this run\n", records_taken, played_taken, boards_taken);
}

// combined_room_play(game, id): the guest's minigame picked in the room, played when MP3 leaves for its stand-in.
extern "C" void combined_room_play(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    room_game = (int32_t)ctx->r4;
    room_id = (int32_t)ctx->r5;
    room_type = -1;
    fprintf(stderr, "[combined] %.3f s: the Mini-Game Room picked MP%d's minigame 0x%02X\n", seconds(), room_game,
        room_id);
}

// combined_room_guest(): the guest's minigame mgenter's "Want to play again?" asks about, its game << 8 | its ID, 0 for
// one of MP3's own.
extern "C" void combined_room_guest(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = room_game != 0 ? (room_game << 8 | room_id) : 0;
}

// combined_room_record(game, id, text): the record of that guest's minigame, as its own game's records screen writes it
// (records::text), into text (32 bytes, MP3's text without its 0x0B), and 1; 0 for one that keeps none.
extern "C" void combined_room_record(uint8_t* rdram, recomp_context* ctx) {
    const records::Book* book = records::book((int32_t)ctx->r4, (int32_t)ctx->r5);
    const gpr text = ctx->r6;
    if (book == nullptr) {
        MEM_B(0, text) = 0;
        ctx->r2 = 0;
        return;
    }
    const std::string s = records::text(*book);
    for (size_t i = 0; i < s.size() && i < 31; i++) {
        MEM_B(i, text) = (int8_t)s[i];
    }
    MEM_B(s.size() < 31 ? s.size() : 31, text) = 0;
    ctx->r2 = 1;
}

// MP3's omOvlGotoEx, at its start (its survey hook, by the linker's --wrap): where a board's minigame goes to MP2 or MP1.
extern "C" void __wrap_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    __real_mp_survey_goto(rdram, overlay, event, stat);
    const int32_t from = (int32_t)MEM_W(0, mp3::OMOVL);
    static const bool trace = env_or("COMBINED_GOTO_TRACE", 0) != 0;
    if (trace) {
        fprintf(stderr, "[combined] %.3f s: MP3 0x%02X -> 0x%02X (event %d, stat 0x%X), history at %d\n", seconds(),
            (int)from, (int)*overlay, (int)*event, (int)*stat, (int16_t)MEM_H(0, mp3::OMOVLHISIDX));
    }
    mp3_unlocks(rdram);
#if COMBINED_WITH_MP1
    // MP3's movie is not played: the program opens with MP1's title, whose opening is the one shown when it is left
    // alone (combined_mp1_title). Its overlay's event 2, the movie, is 0 then, the title.
    if ((int32_t)*overlay == mp3::OPENING && (int32_t)*event == 2 && mp1_state == Guest::Parked) {
        *event = 0;
    }
#endif
    const auto dress = [&] {
        const int32_t to = (int32_t)*overlay;
        if (to == mp3::PARTY_SETUP) {
            party_costumes::dress_setup(rdram);
            return;
        }
        const bool room = mp3_room::scene(rdram, to);
        const bool party = !room && room_game == 0 && party_costumes::in_party(rdram, to);
        party_costumes::dress_mp3(rdram, false, [&](int character) {
            return room ? party_costumes::of_room(character, mp3::around_minigame(to))
                : party ? party_costumes::of_mp3_scene(rdram, to, character) : -1;
        });
    };
    dress();
    if (room_game != 0) {
        const int32_t to = (int32_t)*overlay;
        if (from == mp3::MGENTER && (to == mp3::INSTRUCTIONS || (to >= 0x01 && to <= 0x46))) {
            // Picked in the room, or again from "Want to play again?", which leaves for the stand-in itself.
            room_play(rdram, overlay, event, stat);
            dress(); // for where MP3 goes on, not for the stand-in
            return;
        }
        if (to == mp3::MGMODE || (from == mp3::MGENTER && to != mp3::MGENTER)) {
            room_game = 0; // back in the room, or gone from it (a reset)
        }
    }
    // A script's guest minigame: the survey (MP3's patches/survey.c) taking MP3 to one of its own 4-player, 1 vs 3 or
    // 2 vs 2 minigames (or a Battle, Duel or Item one, for MP2's), the stand-in, with the event 0x4D50GGII ("MP", the
    // game GG, 2 MP2 or 1 MP1, and its minigame's ID II, as roulette.c's pools have it). A Duel's or an Item one's
    // player is the survey's group 0 and a Duel's other one its group 1. The guest's is played in its place as one the
    // roulette landed on, then MP3 goes on to its results, so a play plan times the guests' minigames as MP3's (a
    // release's pace plan). Nothing but the survey sends that event, and the survey does nothing unless a script asks.
    const bool asked = ((uint32_t)*event >> 16) == 0x4D50 && (int32_t)*overlay >= 0x01 && (int32_t)*overlay <= 0x46;
    if (asked) {
        landed_game = (int)(((uint32_t)*event >> 8) & 0xFF);
        landed = (int)((uint32_t)*event & 0xFF);
        *event = 0;
    } else if ((int32_t)*overlay != mp3::INSTRUCTIONS || from != mp3::BOARDCALL) {
        mp3_minigame_played(rdram, from, (int32_t)*overlay);
        return;
    }
    const int index = (int8_t)MEM_B(0, mp3::MINIGAME_INDEX);
    const int type = index >= 1 ? MEM_B((index - 1) * mp3::MINIGAME_SIZE, mp3::MINIGAME_TABLE) : -1;
    if (asked && (mp3::kind(type) == Kind::Duel || mp3::kind(type) == Kind::Item)) {
        for (int i = 0; i < 4; i++) {
            const int group = MEM_B(mp3::GROUP, mp3::PLAYERS + i * mp3::PLAYER_SIZE) & 3;
            if (group == 0) {
                MEM_B(0, mp3::CURRENT_PLAYER) = (int8_t)i;
            } else if (group == 1) {
                MEM_H(0, mp3::DUEL_OPPONENT) = (int16_t)i;
            }
        }
    }
    const Kind kind = mp3_kind(rdram, type);
    // A guest's when the roulette landed on one of a guest's, MP3's first of the kind standing in for it as the
    // minigame_index.
    int id = landed;
    int game = landed_game;
    landed = 0;
    landed_game = 0;
    if (asked) {
#if COMBINED_WITH_MP1
        const Kind guest_kind = game == 1 ? mp1::kind(id) : game == 2 ? mp2::kind_of(id) : Kind::None;
#else
        const Kind guest_kind = game == 2 ? mp2::kind_of(id) : Kind::None;
#endif
        fprintf(stderr, "[combined] %.3f s: the survey asks for MP%d's minigame 0x%02X in MP3's 0x%02X's place%s\n",
            seconds(), game, id, index, guest_kind == kind && kind != Kind::None ? "" : ": not of its kind, MP3's plays");
        if (guest_kind != kind) {
            game = 0;
        }
    }
    const bool to_mp1 = game == 1;
    // MP2's ones for a test (COMBINED_MP2_MINIGAME), in turn, each for one of MP2's of its kind it landed on.
    static const std::vector<int> mp2_test = env_ids("COMBINED_MP2_MINIGAME");
    static size_t mp2_test_next = 0;
    for (size_t tried = 0; game == 2 && tried < mp2_test.size(); tried++) {
        const int test = mp2_test[mp2_test_next++ % mp2_test.size()];
        if (mp2::kind_of(test) == kind) {
            id = test;
            break;
        }
    }
#if COMBINED_WITH_MP1
    // MP1's for a test (COMBINED_MP1_MINIGAME), in turn, the next listed of the kind for one of MP1's it landed on.
    static const std::vector<int> mp1_test = env_ids("COMBINED_MP1_MINIGAME");
    static size_t mp1_test_next = 0;
    for (size_t tried = 0; to_mp1 && tried < mp1_test.size(); tried++) {
        const int test = mp1_test[mp1_test_next++ % mp1_test.size()];
        if (mp1::kind(test) == kind) {
            id = test;
            break;
        }
    }
#endif
    const Guest state = to_mp1 ? mp1_state : mp2_state;
    if (kind == Kind::None || game == 0 || state != Guest::Parked) {
        fprintf(stderr, "[combined] %.3f s: MP3's minigame 0x%02X, of type %d%s: MP3's own, %s\n", seconds(), index, type,
            game != 0 ? ", a guest's landed on but its teams or the guest not there" : "", memory().c_str());
        mp3_minigame_played(rdram, from, (int32_t)*overlay);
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
        .left_out = kind == Kind::Item ? combined_boards_item_mask(rdram) : 0,
    };
    mp3_players(rdram);
    for (Player& p : minigame.players) {
        p.costume = party_costumes::of_guest_minigame(rdram, minigame.game, id, p.character, false);
    }
    minigame_played(minigame.game, minigame.id);
    fprintf(stderr, "[combined] %.3f s: MP3's %s minigame 0x%02X (type %d) -> MP%d's 0x%02X; teams %d%d%d%d, characters"
        " %d %d %d %d, computers %d%d%d%d, player %d, opponent %d, pot %d, stake %d\n", seconds(), kind_names[(int)kind],
        index, type, minigame.game, minigame.id, minigame.players[0].group, minigame.players[1].group, minigame.players[2].group,
        minigame.players[3].group, minigame.players[0].character, minigame.players[1].character,
        minigame.players[2].character, minigame.players[3].character, minigame.players[0].computer,
        minigame.players[1].computer, minigame.players[2].computer, minigame.players[3].computer, minigame.player,
        minigame.opponent, minigame.pot, minigame.stake);

    mark = std::chrono::steady_clock::now();
    switch_slot(rdram, to_mp1 ? mp1::SLOT : 1, "MP3's minigame");
    mp3_wipe_after_guest(rdram);
    item_coins_player = -1;
    if (kind == Kind::Item && to_mp1) {
        // MP1's 1-player minigame pays its coins and no item (minigame.item stays -1): what MP1 gave or took, a loss
        // too (some cost 5 coins). MP3's board, after an Item minigame, only gives the item, so the coins wait for
        // the board, back, to pay them where it would give the item, as a space's coins are paid: the number over the
        // player and the coins counted onto the player's (mp3-patches/items.c, combined_item_coins). They go onto
        // the Minigame Star's count here, as MP3's results add a minigame's (a loss taken off).
        const gpr player = mp3::PLAYERS + minigame.player * mp3::PLAYER_SIZE;
        const int won = minigame.players[minigame.player].won;
        item_coins_player = minigame.player;
        item_coins = won;
        MEM_H(mp3::GAME_PRIZE, player) = (int16_t)((int16_t)MEM_H(mp3::GAME_PRIZE, player) + won);
        fprintf(stderr, "[combined] %.3f s: MP1's Item minigame 0x%02X: player %d won %d coins, paid on the board\n",
            seconds(), minigame.id, minigame.player + 1, won);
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
            // Its results add them to their coins, a loss taken off (mp3-patches/minigame_results.c).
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

// Plays one of MP2's own board scenes (Chance Time, the Bowser space) for player holder, with MP3's screen faded out,
// MP3's players, coins and Stars in, the scene's set up by mp2_goto_hook; or one of MP1's (scene.game 1, mp1_goto_hook). It leaves what the scene moved in changes,
// s16[8]: each player's coins, then each one's Stars, for MP3's board to give or take by its own rules. False if MP2 is
// not there to play it, and nothing changed.
static int16_t scene_battles[4] = { -1, -1, -1, -1 }; // the battle spaces of the party whose scene MP1 plays
static int scene_game_guy = -1; // and its Game Guy space
static bool play_guest_scene(uint8_t* rdram, Minigame scene, gpr changes, const char* name) {
    const int holder = scene.player;
    const bool mp1 = scene.game == 1;
    if ((mp1 ? mp1_state : mp2_state) != Guest::Parked || holder < 0 || holder > 3) {
        fprintf(stderr, "[combined] %.3f s: %s for player %d: %s not there\n", seconds(), name, holder + 1,
            mp1 ? "MP1" : "MP2");
        return false;
    }
    minigame = scene;
    mp3_players(rdram);
    // MP1's own scenes in the board's costume, as MP2's own have it from MP2, whatever Costumes in Minigames is.
    for (Player& p : minigame.players) {
        p.costume = mp1 ? party_costumes::of_board(rdram, p.character) : party_costumes::of_mp2_scene(rdram, p.character);
    }
    for (int i = 0; i < 4; i++) {
        minigame.players[i].group = i == holder ? 0 : 1;
    }
    fprintf(stderr, "[combined] %.3f s: %s for player %d; coins %d %d %d %d, Stars %d %d %d %d\n",
        seconds(), name, holder + 1, minigame.players[0].coins, minigame.players[1].coins, minigame.players[2].coins,
        minigame.players[3].coins, minigame.players[0].stars, minigame.players[1].stars, minigame.players[2].stars,
        minigame.players[3].stars);

    mark = std::chrono::steady_clock::now();
#if COMBINED_WITH_MP1
    // Its board's song plays on under one of MP1's scenes, and MP3's Results' under the bank's, MP1's or MP2's.
    mp3_music::wanted = scene.kind == Kind::Bank ||
        (mp1 && scene.kind == Kind::Scene && scene.id != mp1::BOARD_INTRO);
#endif
    if (mp1) {
        std::copy_n(combined_boards_mp1_battles(rdram), 4, scene_battles);
        scene_game_guy = combined_boards_mp1_game_guy(rdram);
    }
    switch_slot(rdram, mp1 ? mp1::SLOT : 1, name);
    std::fill_n(scene_battles, 4, (int16_t)-1);
    scene_game_guy = -1;

    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        if (p.used != -1) {
            // An item the scene used (combined_item_used): the ones left, first to last, as MBItemRemoveEmpty leaves them.
            for (int n = 0; n < 3; n++) {
                MEM_B(mp3::ITEM_NO + n, mp3::PLAYERS + i * mp3::PLAYER_SIZE) = p.items[n];
            }
            fprintf(stderr, "[combined] %.3f s: %s used player %d's item %d\n", seconds(), name, i + 1, p.used);
        }
        MEM_H(i * 2, changes) = (int16_t)(p.coins_after - p.coins);
        MEM_H(8 + i * 2, changes) = (int16_t)(p.stars_after - p.stars);
    }
    fprintf(stderr, "[combined] %.3f s: %s over: coins %+d %+d %+d %+d, Stars %+d %+d %+d %+d\n",
        seconds(), name, (int16_t)MEM_H(0, changes), (int16_t)MEM_H(2, changes), (int16_t)MEM_H(4, changes),
        (int16_t)MEM_H(6, changes), (int16_t)MEM_H(8, changes), (int16_t)MEM_H(10, changes),
        (int16_t)MEM_H(12, changes), (int16_t)MEM_H(14, changes));
    return true;
}

// mp3-patches/chance_time.c's native: an MP2 board's ! space's. combined_chance_time(player, changes, bowser): MP2's Chance Time, Bowser's (bowser 1,
// Bowser hosting) or its ! space's, player as the one on the space (play_guest_scene). 0 if it was not played.
extern "C" void combined_chance_time(uint8_t* rdram, recomp_context* ctx) {
    const bool bowser = (int32_t)ctx->r6 != 0;
    const Minigame scene{ .kind = Kind::ChanceTime, .player = (int32_t)ctx->r4, .bowser = bowser };
    ctx->r2 = play_guest_scene(rdram, scene, (gpr)(int32_t)ctx->r5, bowser ? "Bowser's Chance Time" : "Chance Time");
}

// mp3-patches/chance_time.c's native: an MP2 board's Bowser space. combined_bowser_space(player, changes): MP2's own
// scene of it (overlay 0x53), Bowser's welcome and roulette, and his Chance Time after it where it lands there, player
// as the one on the space (play_guest_scene). It returns 0 if it was not played, else 0x100 with the roulette's outcome
// (mp2::BOWSER_OUTCOME, 0xFF none) in the low byte, and 0x200 for the Appearing Act's Bowser at the turn's end.
extern "C" void combined_bowser_space(uint8_t* rdram, recomp_context* ctx) {
    const Minigame scene{ .kind = Kind::BowserSpace, .player = (int32_t)ctx->r4 };
    if (!play_guest_scene(rdram, scene, (gpr)(int32_t)ctx->r5, "Bowser space")) {
        ctx->r2 = 0;
        return;
    }
    fprintf(stderr, "[combined] Bowser space's outcome %d%s\n", minigame.outcome,
        minigame.appearing_act ? ", Bowser at the turn's end" : "");
    ctx->r2 = (gpr)(0x100 | (minigame.outcome & 0xFF) | (minigame.appearing_act ? 0x200 : 0));
}

// mp3-patches/chance_time.c's native: an MP2 board's opening, a new party's start. combined_mp2_opening(changes): MP2's
// own (mp2::OPENING, the land's story, the dice for the turn order), played in MP2 (play_guest_scene, mp2_goto_hook). 0
// if it was not played (no MP2, or not on an MP2 board), else 0x100, with 0x2000 and the turn order the dice picked in
// bits 16 + 2n (the MP3 player now n-th; guest_turn_order).
extern "C" void combined_mp2_opening(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
    const int board = combined_boards_mp2_board(rdram);
    if (board < 0) {
        fprintf(stderr, "[combined] %.3f s: MP2's opening: not on an MP2 board\n", seconds());
        return;
    }
    const Minigame scene{ .kind = Kind::Scene, .game = 2, .id = mp2::OPENING, .pot = board, .player = 0, .outcome = 0 };
    if (play_guest_scene(rdram, scene, (gpr)(int32_t)ctx->r4, "MP2's opening")) {
        ctx->r2 = (gpr)(0x100 | minigame.outcome);
    }
}

// mp3-patches/title.c's native: combined_mp1_title(), MP1's title in place of MP3's, with MP3's screen black: its seven
// pictures one at a time, its song, and its opening when nobody presses Start, played in MP1 (mp1_goto_hook) until
// somebody does. 0 if it was not played (no MP1), else 1.
extern "C" void combined_mp1_title(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
#if COMBINED_WITH_MP1
    if (mp1_state != Guest::Parked) {
        fprintf(stderr, "[combined] %.3f s: MP1's title: MP1 not there\n", seconds());
        return;
    }
    minigame = Minigame{ .kind = Kind::Title, .game = 1, .id = mp1::TITLE, .pot = title_picture(rdram, -1) };
    mp3_music::wanted = false;
    mark = std::chrono::steady_clock::now();
    switch_slot(rdram, mp1::SLOT, "MP1's title");
    minigame = Minigame{};
    ctx->r2 = 1;
#endif
}

// mp3-patches/last5.c's native: an MP2 board's Last 5 Turns, from MP3's (its overlay 0x51's start, with MP3's screen
// black). combined_mp2_last5(changes, turns): MP2's own (mp2::LAST5: the land's Toad, a guest's pick of the winner and
// a 10-coin present for that player), played in MP2 (play_guest_scene, mp2_goto_hook) with MP3's players, coins and
// Stars in; turns the party's (current turn << 8 | its turns). 0 if it was not played (no MP2, or not on an MP2 board),
// else 1, with each player's change of coins and Stars in changes.
extern "C" void combined_mp2_last5(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
    const int board = combined_boards_mp2_board(rdram);
    if (board < 0) {
        return;
    }
    if (env_or("COMBINED_MP3_LAST5", 0) != 0) {
        fprintf(stderr, "[combined] %.3f s: Last 5 Turns: MP3's own (COMBINED_MP3_LAST5)\n", seconds());
        return;
    }
    const Minigame scene{ .kind = Kind::Scene, .game = 2, .id = mp2::LAST5, .pot = board, .player = 0,
        .stake = (int32_t)ctx->r5 & 0xFFFF, .outcome = 0 };
    ctx->r2 = play_guest_scene(rdram, scene, (gpr)(int32_t)ctx->r4, "MP2's Last 5 Turns") ? 1 : 0;
}

// mp1-patches' and mp2-patches' natives, what a guest's scenes on a board draw MP3's status panels and items by
// (docs/decisions.md 60, 61), each answered for the game running. A guest's players are named by their characters, which
// no two share (guest_characters), as MP1's opening's dice move them around.
static Player* guest_player_of(int character) {
    int characters[4];
    guest_characters(characters);
    for (int i = 0; i < 4; i++) {
        if (characters[i] == character) {
            return &minigame.players[i];
        }
    }
    return nullptr;
}

static uint32_t guest_panel_file(uint32_t mp3) {
#if COMBINED_WITH_MP1
    if (ultramodern::slots::active() == mp1::SLOT) {
        return guest_dirs::panel_file(mp1_guest_dirs::panel_files, mp3);
    }
#endif
    return guest_dirs::panel_file(guest_dirs::panel_files, mp3);
}

// combined_panel_file(file): the number the guest reads MP3's file by, 0 if it has none.
extern "C" void combined_panel_file(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = (gpr)(int32_t)guest_panel_file((uint32_t)ctx->r4);
}

// combined_panel_face(character): that of MP3's face of the player who plays as the guest's character, MP3's own two
// and Party Extras' among them.
extern "C" void combined_panel_face(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const Player* p = guest_player_of((int32_t)ctx->r4);
    const int look = p != nullptr ? player_extras()[p->character] : -1;
    const uint32_t extra = look >= 0 ? guest_panel_file(guest_dirs::EXTRA_PANEL_FACE | (uint32_t)look) : 0;
    if (extra != 0) {
        ctx->r2 = (gpr)(int32_t)extra;
        return;
    }
    ctx->r2 = (gpr)(int32_t)guest_panel_file(
        guest_dirs::PANEL_FACE + (uint32_t)(p != nullptr ? p->character : (int32_t)ctx->r4));
}

// combined_stand_in(character): who that player is, 6 Waluigi or 7 Daisy, or one of Party Extras' characters by the
// body (extra_guests::body_of), 8 Toad's, 9 Baby Bowser's, 10 Belltop's, whoever's place they were picked in; 0 none of
// them (mp1-patches/slot_car.c, mp2-patches/lights_out.c).
extern "C" void combined_stand_in(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const Player* p = guest_player_of((int32_t)ctx->r4);
    const int look = p != nullptr ? player_extras()[p->character] : -1;
    ctx->r2 = (gpr)(int32_t)(look >= 0 ? 8 + extra_guests::body_of(look)
        : p != nullptr && p->character >= 6 ? p->character : 0);
}

// combined_toad_drummer(character): in Toad Bandstand, that player's own drumstick in the left hand, for what MP2 loads
// next (mp2-patches/toad_bandstand.c).
extern "C" void combined_toad_drummer(uint8_t* rdram, recomp_context* ctx) {
    toad_bandstand_sticks(rdram, (int32_t)ctx->r4);
}

#if COMBINED_WITH_MP1
// combined_groups_dealt(): MP1 has dealt a minigame's players their groups, which for a 4-player one is by chance, before
// its rules and the minigame load anyone (mp1-patches/groups.c). In Mario Bandstand the group is the instrument, so what
// each has in the left hand goes by it.
extern "C" void combined_groups_dealt(uint8_t* rdram, recomp_context* ctx) {
    (void)ctx;
    if (mp1_state != Guest::Playing || minigame.kind == Kind::Scene || minigame.id != mp1_guest_dirs::BANDSTAND) {
        return;
    }
    mp1_guest_dirs::undress_held(rdram);
    const mp3_extra::Plays extras = player_extras();
    for (int i = 0; i < 4; i++) {
        const gpr player = mp1::PLAYERS + i * mp1::PLAYER_SIZE;
        const int character = minigame.players[i].character;
        mp1_guest_dirs::dress_held(rdram, MEM_B(mp1::GROUP, player), MEM_B(mp1::CHARACTER, player), character, extras[character]);
    }
}
#endif

// combined_voice(sound): the sound that plays a player's line in MP2, itself but in Rock, Paper, Mario (pipe_characters;
// mp2-patches/voices.c).
extern "C" void combined_voice(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = (gpr)(int32_t)guest_voices::played((uint32_t)ctx->r4);
}

// combined_panel_item(character, n): the n-th (0 to 2) item that player holds, MP3's ID; -1 none, and everywhere but in
// a board's scene.
extern "C" void combined_panel_item(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const Player* p = is_board_scene(minigame.kind) ? guest_player_of((int32_t)ctx->r4) : nullptr;
    const int n = (int32_t)ctx->r5;
    ctx->r2 = (gpr)(int32_t)(p != nullptr && n >= 0 && n < 3 ? p->items[n] : -1);
}

#if COMBINED_WITH_MP1
// mp1-patches/battle_spaces.c's: combined_battle_space(n), the n-th battle space of the party whose scene this is; -1
// past its last, and outside one.
extern "C" void combined_battle_space(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int n = (int32_t)ctx->r4;
    ctx->r2 = (gpr)(int32_t)(n >= 0 && n < 4 ? scene_battles[n] : -1);
}

// And combined_game_guy_space(), that party's Game Guy space, -1 none.
extern "C" void combined_game_guy_space(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = (gpr)(int32_t)scene_game_guy;
}
#endif

// combined_game_guy_picture(pixels, map): a guest board's Game Guy space (mp3-patches/boards.c, and
// mp1-patches/battle_spaces.c for MP1's own scenes). At pixels is the guest's round green ? picture, 32x32 in RGBA32;
// MP3's Game Guy, whose own space is an octagon, goes over its ? and its green, inside its rim. With map the whole is
// made the map view's 8x8, from pixels on.
extern "C" void combined_game_guy_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr pixels = ctx->r4;
    const std::vector<uint8_t>& face = guest_dirs::game_guy_face;
    for (int y = 0; y < 32 && face.size() == guest_dirs::GAME_GUY_BYTES; y++) {
        for (int x = 0; x < 32; x++) {
            const float over = std::clamp(13.0f - std::hypot(x - 15.5f, y - 15.5f), 0.0f, 1.0f); // his, to 12 from the middle
            const size_t from = (size_t)(y * 16 + (x < 16 ? x : 31 - x)) * 4; // its right half is its left mirrored
            for (int c = 0; c < 3; c++) {
                const gpr at = pixels + (y * 32 + x) * 4 + c;
                MEM_BU(0, at) = (uint8_t)(face[from + c] * over + MEM_BU(0, at) * (1.0f - over));
            }
        }
    }
    for (int i = 0; i < 8 * 8 && (int32_t)ctx->r5 != 0; i++) {
        for (int c = 0; c < 4; c++) {
            int sum = 0;
            for (int j = 0; j < 4 * 4; j++) {
                sum += MEM_BU(0, pixels + ((i / 8 * 4 + j / 4) * 32 + i % 8 * 4 + j % 4) * 4 + c);
            }
            MEM_BU(0, pixels + i * 4 + c) = (uint8_t)(sum / 16);
        }
    }
}

// The picture behind the Event Block's scenes on MP2's and MP3's boards, where MP1 has none (combined_mp1_scene): one of
// the board's own game's, 320x240 RGBA5551, which mp1-patches/backdrop.c puts in place of MP1's, tile by tile. MP1's have
// one camera, and these are drawn from as good as the same one: 20 degrees across, 6 down. And behind MP2's coin bank
// after a party on MP3's boards (combined_bank_scene, mp2-patches/backdrop.c). Empty for the guest's own.
constexpr int BACKDROP_W = 320, BACKDROP_H = 240;
static std::vector<uint16_t> scene_backdrop;
std::vector<uint16_t> combined_background_picture(combined_roms::Game game, uint32_t index); // src/logos.cpp's

static void load_scene_backdrop(uint8_t* rdram) {
    static const uint8_t mp2_pictures[] = { 4, 12, 18, 26, 32, 39 }; // by board, MP2's numbers (combined_boards_mp2_board)
    static const uint8_t mp3_pictures[] = { 4, 7, 10, 13, 16, 19 };  // and MP3's
    const int mp2_board = combined_boards_mp2_board(rdram);
    const int mp3_board = (int)MEM_B(0, mp3::BOARD_INDEX);
    const char* test = std::getenv("COMBINED_BACKDROPS"); // a test's: others of that game's, one after another ("4,7,10")
    int picture = mp2_board >= 0 ? mp2_pictures[mp2_board] : mp3_board >= 0 && mp3_board < 6 ? mp3_pictures[mp3_board] : -1;
    if (test != nullptr) {
        static const char* next = nullptr;
        next = next == nullptr || *next == 0 ? test : next;
        char* end = nullptr;
        picture = (int)std::strtol(next, &end, 10);
        next = *end != 0 ? end + 1 : ""; // past the comma, or whatever parts them
    }
    if (picture >= 0) {
        scene_backdrop = combined_background_picture(mp2_board >= 0 ? combined_roms::MP2 : combined_roms::MP3, picture);
    }
    fprintf(stderr, "[combined] %.3f s: the scene's picture: %s\n", seconds(), scene_backdrop.empty() ? "the guest's own" :
        ((mp2_board >= 0 ? "MP2's " : "MP3's ") + std::to_string(picture)).c_str());
}

// combined_backdrop_tile(tile, out): the pixels of that tile of it at out, the guests' 64x48 ones from 1, in rows from
// the bottom up; 0, and nothing there, if the scene's picture is the guest's own.
extern "C" void combined_backdrop_tile(uint8_t* rdram, recomp_context* ctx) {
    constexpr int W = 64, H = 48, COLUMNS = BACKDROP_W / W, ROWS = BACKDROP_H / H;
    const int tile = (int)(int32_t)ctx->r4 - 1;
    const gpr out = ctx->r5;
    ctx->r2 = 0;
    if (scene_backdrop.empty() || tile < 0 || tile >= COLUMNS * ROWS) {
        return;
    }
    const uint16_t* from = &scene_backdrop[(size_t)(ROWS - 1 - tile / COLUMNS) * H * BACKDROP_W + (tile % COLUMNS) * W];
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            MEM_H(2 * (y * W + x), out) = (int16_t)from[y * BACKDROP_W + x];
        }
    }
    ctx->r2 = 1;
}

#if COMBINED_WITH_MP1
// combined_item_used(character, item): MP1's scene used that player's item; the ones after it move up. MP3's player loses
// it as the scene ends (play_guest_scene).
extern "C" void combined_item_used(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    Player* p = minigame.kind == Kind::Scene ? guest_player_of((int32_t)ctx->r4) : nullptr;
    for (int n = 0; p != nullptr && n < 3; n++) {
        if (p->items[n] == (int32_t)ctx->r5) {
            for (; n < 2; n++) {
                p->items[n] = p->items[n + 1];
            }
            p->items[2] = -1;
            p->used = (int32_t)ctx->r5;
            return;
        }
    }
}

// combined_mp3_sound(fx, stop): one of MP3's sound effects played in an MP1 board's scene, or the one of it playing
// stopped (mp3_music).
extern "C" void combined_mp3_sound(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    mp3_music::effect((int32_t)ctx->r4, (int32_t)ctx->r5 != 0);
}
#endif

// mp3-patches/chance_time.c's native: one of an MP1 board's own scenes, played in MP1 (play_guest_scene, mp1_goto_hook).
// combined_mp1_scene(scene, player, changes, turns): scene MP1's overlay (mp1::CHANCE_TIME, BOWSER_SPACE, BOO, KOOPA,
// BOWSER, KOOPA_START, BOWSER_DK, BOWSER_PEACH, BOWSER_YOSHI, BOWSER_WARIO, BOWSER_LUIGI, BOWSER_MAGMA, BOWSER_MARIO,
// ROULETTE_COURSE, ROULETTE_FORK, HAPPENING_ES, BOWSER_ES, STAR_ES, BOARD_INTRO, PEACH_PLANT, PEACH_STEAL,
// HAPPENING_MARIO, STAR, WHOMP_DK, DOORS_LUIGI, THWOMP_YOSHI, HAPPENING_YOSHI, LOTTERY_PEACH, CANNON_WARIO, SWAP_WARIO,
// FLY_GUY_WARIO, LAST5), player the one on the space (for LAST5, 1 where it was drawn and 0 where MP3's own was, which
// then plays: COMBINED_MP1_LAST5 is 1 or 0 for either), turns the turn << 8 | the party's turns, with the
// start's passes << 16 (KOOPA_START's count; for a roulette, its fork, ROULETTE_AT; for Peach's plants, the pot | its
// owner + 1 << 4; for Mario's castle's top and its happening, CASTLE_TOP before it, and for its top 1 << 1 to ask again
// after its map; for STAR, the player's chain |
// Toad's island << 8; for WHOMP_DK, the Whomp | its place << 4; for DOORS_LUIGI, the switch | the doors' count << 1 |
// the Star's place << 4 | the steps left << 8; for THWOMP_YOSHI, the Thwomp | its tolls << 1 and << 7; for
// HAPPENING_YOSHI, Toad's island, YOSHI_ISLAND; for LOTTERY_PEACH, the lottery as MP3 keeps it, the seeds taken |
// Bowser's << 4 | 0x40 drawn; for CANNON_WARIO, the cannon | the targets << 2; for SWAP_WARIO, the targets before it;
// for FLY_GUY_WARIO, the targets | the Star's place << 1 | the steps left << 5 | each player on path 3 << 8 | 1 << 12
// for its second menu; for BOO, 0, or the window to ask again from after its map, 1 to 3).
// 0 if
// it was not played (no MP1, or not on an MP1 board, but for the Event Block's three), else 0x100,
// with 0x200 where the Bowser space went on to Chance Time, 0x400 with the minigame's MP1 ID in the low byte where it went on to a minigame (LOTTERY_PEACH's low byte: the
// lottery as it left it, as it came in), 0x800 where a roulette's result
// was not 0 (ROULETTE_WON), a pot was planted (PEACH_PLANT), Mario's castle's scene left Bowser at its top (CASTLE_TOP
// after it), the Whomp was paid (its WHOMP_PLACES turned), the door switch was (DOOR_PAID) or a Thwomp (THWOMP_PAID,
// with its toll now in the low byte), the seed taken was Bowser's (LOTTERY_WON) or the Fly Guy was paid (FLY_GUY_TO +
// 1 in the low byte, 5 the ride), 0x1000 where Toad, Eternal Star's keeper, Peach's planting, the Whomp, the door
// switch, a Thwomp, the Fly Guy or Boo was asked for the map (STAR_MAP, CASTLE_MAP at Mario's castle's top,
// STAR_ES_MAP, PEACH_MAP, WHOMP_MAP, DOORS_MAP,
// THWOMP_MAP, FLY_GUY_MAP, its menu in the low byte, BOO_MAP, its window there), 0x4000
// where it played a song of its
// own (mp3_music's held), and
// 0x2000 with
// the turn order the opening's dice picked (BOARD_INTRO: in bits 16 + 2n the MP3 player now n-th; mp1_goto_hook).
extern "C" void combined_mp1_scene(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
#if COMBINED_WITH_MP1
    const int32_t overlay = (int32_t)ctx->r4;
    int board = combined_boards_mp1_board(rdram);
    // The Event Block's three, which are no board's own, are played from MP2's and MP3's boards too, where the party has
    // the block: as on MP1's first board, DK's Jungle Adventure, but for the picture behind them (scene_backdrop).
    if (board < 0 && (overlay == mp1::KOOPA || overlay == mp1::BOO || overlay == mp1::BOWSER)) {
        board = 0;
        load_scene_backdrop(rdram);
    }
    const char* name = overlay == mp1::CHANCE_TIME ? "MP1's Chance Time" : overlay == mp1::BOWSER_SPACE ?
        "MP1's Bowser space" : overlay == mp1::BOO ? "MP1's Boo" : overlay == mp1::KOOPA ? "MP1's Koopa" :
        overlay == mp1::BOWSER ? "MP1's Bowser" : overlay == mp1::KOOPA_START ? "MP1's Koopa at the start" :
        overlay == mp1::BOWSER_DK || overlay == mp1::BOWSER_PEACH || overlay == mp1::BOWSER_YOSHI ||
        overlay == mp1::BOWSER_WARIO || overlay == mp1::BOWSER_LUIGI || overlay == mp1::BOWSER_MAGMA ?
        "MP1's Bowser's visit" : overlay == mp1::BOWSER_MARIO ? "MP1's castle top" :
        overlay == mp1::ROULETTE_COURSE ? "MP1's course roulette" :
        overlay == mp1::ROULETTE_FORK ? "MP1's shortcut roulette" : overlay == mp1::BOWSER_ES ? "MP1's Bowser's visit" :
        overlay == mp1::HAPPENING_ES || overlay == mp1::HAPPENING_MARIO ? "MP1's happening" : overlay == mp1::STAR_ES ? "MP1's star keeper" :
        overlay == mp1::STAR ? "MP1's Star" :
        overlay == mp1::BOARD_INTRO ? "MP1's opening" : overlay == mp1::PEACH_PLANT ? "MP1's planting" :
        overlay == mp1::PEACH_STEAL ? "MP1's Piranha Plant" : overlay == mp1::WHOMP_DK ? "MP1's Whomp" :
        overlay == mp1::DOORS_LUIGI ? "MP1's door switch" : overlay == mp1::THWOMP_YOSHI ? "MP1's Thwomp" :
        overlay == mp1::HAPPENING_YOSHI || overlay == mp1::SWAP_WARIO ? "MP1's happening" :
        overlay == mp1::LOTTERY_PEACH ? "MP1's Flower Lottery" : overlay == mp1::CANNON_WARIO ? "MP1's cannon" :
        overlay == mp1::FLY_GUY_WARIO ? "MP1's Fly Guy" : overlay == mp1::LAST5 ? "MP1's Last 5 Turns" : nullptr;
    if (board < 0 || name == nullptr) {
        fprintf(stderr, "[combined] %.3f s: MP1's scene 0x%02X: not on an MP1 board (%d)\n", seconds(), overlay, board);
        return;
    }
    int32_t player = (int32_t)ctx->r5;
    if (overlay == mp1::LAST5) {
        const bool drawn = env_or("COMBINED_MP1_LAST5", player) != 0;
        fprintf(stderr, "[combined] %.3f s: Last 5 Turns on an MP1 board: %s\n", seconds(), drawn ? "MP1's" : "MP3's");
        if (!drawn) {
            return;
        }
        player = 0;
    }
    // Its board's number, the turns and the start's passes ride in pot, stake and opponent, which a scene has no other
    // use for.
    const Minigame scene{ .kind = Kind::Scene, .game = 1, .id = overlay, .pot = board, .player = player,
        .opponent = (int32_t)(ctx->r7 >> 16) & 0x7FFF, .stake = (int32_t)ctx->r7 & 0xFFFF, .outcome = 0 };
    if (play_guest_scene(rdram, scene, (gpr)(int32_t)ctx->r6, name)) {
        ctx->r2 = (gpr)(0x100 | minigame.outcome);
    }
    scene_backdrop.clear();
#else
    (void)rdram;
#endif
}

// mp3-patches/boards.c's native: a guest board's party end, its own game's, from MP3's (overlay 0x4F's start, with
// MP3's screen black). combined_guest_ending(changes, bonus, turns): MP2's (mp2::ENDING) or MP1's (mp1::BONUS, ENDING,
// NO_STARS) bonus Stars, given by the party's Bonus (bonus), and its Superstar, up to where it fades to black and
// leaves for its own results, played in the guest (play_guest_scene, mp2_goto_hook, mp1_goto_hook) with MP3's players,
// coins, Stars and bonus counts in; turns the party's (current turn << 8 | its turns). 0 if it was not played (no
// guest, not on a guest board, or MP1's without the Bonus where nobody has a Star, whose own end gives none), else
// 0x10000 with MP3's copy of the song the guest left on in the low half (s16, -1 none), which MP3's results play on
// (end_music has it playing already), and each player's change of coins and Stars in changes.
extern "C" void combined_guest_ending(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
    const bool bonus = (int32_t)ctx->r5 != 0;
    const int turns = (int32_t)ctx->r6 & 0xFFFF;
    int board = combined_boards_mp2_board(rdram);
    int game = 2;
#if COMBINED_WITH_MP1
    if (board < 0) {
        board = combined_boards_mp1_board(rdram);
        game = 1;
    }
#endif
    if (board < 0) {
        return;
    }
    if (env_or("COMBINED_MP3_ENDING", 0) != 0) {
        fprintf(stderr, "[combined] %.3f s: the party's end: MP3's own (COMBINED_MP3_ENDING)\n", seconds());
        return;
    }
    if (game == 1 && !bonus) {
        int stars = 0;
        for (int i = 0; i < 4; i++) stars += (int8_t)MEM_B(mp3::STAR, mp3::PLAYERS + i * mp3::PLAYER_SIZE);
        if (stars == 0) {
            fprintf(stderr, "[combined] %.3f s: the party's end: no Stars and no Bonus, MP3's own\n", seconds());
            return;
        }
    }
    const Minigame scene{ .kind = Kind::Ending, .game = game, .pot = board, .player = 0, .stake = turns, .outcome = -1,
        .bonus_stars = bonus };
    const gpr changes = (gpr)(int32_t)ctx->r4;
    if (!play_guest_scene(rdram, scene, changes, game == 1 ? "MP1's party end" : "MP2's party end")) {
        return;
    }
    int song = combined_boards_end_song(game, minigame.outcome);
    if (song < 0) { // left without it: its Superstar's
        song = combined_boards_end_song(game, game == 1 ? mp1::SUPERSTAR_SONG : mp2::SUPERSTAR_SONG);
    }
    ctx->r2 = (gpr)(0x10000 | (song & 0xFFFF));
    // The bonus Stars as the guest showed them given: each to every player with the most of its count, none where
    // that is 0 or all four have it ("all four players are Mini-Game Stars, so no Stars will be awarded", in both
    // games). Neither game has added them to its players' Stars as it leaves (its own results do), so they are
    // counted here, as MP3's own end would give them.
    bool given = false;
    for (int i = 0; i < 4; i++) given |= (int16_t)MEM_H(8 + i * 2, changes) != 0;
    if (bonus && !given) {
        int stars[4] = {};
        auto award = [&](int Player::* count) {
            int most = 0, with = 0;
            for (const Player& p : minigame.players) most = std::max(most, p.*count);
            for (const Player& p : minigame.players) with += p.*count == most ? 1 : 0;
            for (int i = 0; most > 0 && with < 4 && i < 4; i++) stars[i] += minigame.players[i].*count == most ? 1 : 0;
        };
        award(&Player::game_prize);
        award(&Player::coin_prize);
        award(&Player::happenings);
        for (int i = 0; i < 4; i++) MEM_H(8 + i * 2, changes) = (int16_t)stars[i];
        fprintf(stderr, "[combined] %.3f s: the party's end's bonus Stars %+d %+d %+d %+d\n", seconds(), stars[0],
            stars[1], stars[2], stars[3]);
    }
}

// mp3-patches/results.c's native: the coins and Stars the party kept going into the coin bank, the end of a guest's
// results (mp2::RESULTS, mp1::RESULTS), after MP3's own, with its screen black. combined_bank_scene(banked, changes,
// order): MP1's on MP1's boards and MP2's on the others, before MP3's own picture of the board on MP3's, which has no
// such scene; the bank counts up from what it held before the banked coins to what it holds now. With a special bank in
// use (src/bank.cpp) it is MP1's on every board, the only one that has them, before the board's own picture. changes is
// play_guest_scene's, all 0; order the players from first to fourth. 1, or 0 if it can't be played. banked 0 only asks.
extern "C" void combined_bank_scene(uint8_t* rdram, recomp_context* ctx) {
    ctx->r2 = 0;
    const int32_t banked = (int32_t)ctx->r4;
    const gpr changes = (gpr)(int32_t)ctx->r5, order = (gpr)(int32_t)ctx->r6;
    int board = combined_boards_mp2_board(rdram);
    int game = 2;
    bool mp3_board = false;
    if (board < 0) {
        board = combined_boards_mp1_board(rdram);
        game = 1;
    }
    if (board < 0) {
        board = 0;
        game = 2;
        mp3_board = true;
    }
    const int special = combined_bank::special();
    const bool elsewhere = special >= 0 && game == 2; // MP1's scene on another game's board
    if (elsewhere) {
        game = 1;
        board = 0; // DK's Jungle Adventure's, as the Event Block's scenes are there
    }
    if ((game == 1 ? mp1_state : mp2_state) != Guest::Parked || env_or("COMBINED_NO_BANK_SCENE", 0) != 0) {
        fprintf(stderr, "[combined] %.3f s: the coin bank's scene can't be played\n", seconds());
        return;
    }
    if (banked > 0) {
        Minigame scene{ .kind = Kind::Bank, .game = game, .id = game == 1 ? mp1::RESULTS : mp2::RESULTS, .pot = board,
            .player = 0, .stake = 0x0101, .bank = combined_bank::before(banked), .special = special,
            .extra = combined_bank::extra() };
        int coins = 0;
        for (int i = 0; i < 4; i++) {
            coins += (int16_t)MEM_H(i * mp3::PLAYER_SIZE + mp3::COIN, mp3::PLAYERS);
        }
        scene.star_coins = std::max(banked - scene.extra - coins, 0);
        for (int i = 0; i < 4; i++) {
            scene.ranking[i] = std::clamp<int>((int16_t)MEM_H(i * 2, order), 0, 3);
        }
        if (mp3_board || elsewhere) {
            load_scene_backdrop(rdram);
        }
        fprintf(stderr, "[combined] %.3f s: the coin bank: %d coins into MP%d's, which held %d\n", seconds(), banked, game,
            scene.bank);
        const bool played = play_guest_scene(rdram, scene, changes, "the coin bank");
        scene_backdrop.clear();
        if (!played) {
            return;
        }
    }
    ctx->r2 = 1;
}

// mp2-patches/bank.c's native: combined_music_level(level), MP2's coin bank's scene's level for MP3's Results' song, which
// plays on under it (mp3_music), times 256 as MP1's own is, 0x7FFF full.
extern "C" void combined_music_level(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
#if COMBINED_WITH_MP1
    mp3_music::scene_level((int32_t)ctx->r4);
#else
    (void)ctx;
#endif
}

// mp1-patches/bank.c's native: combined_bank_special_scene(what), of the scene playing: 0 the special bank in use, -1 none;
// 1 what the party's Stars are worth in coins; 2 what that bank gave.
extern "C" void combined_bank_special_scene(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int what = (int32_t)ctx->r4;
    ctx->r2 = what == 0 ? minigame.special : what == 1 ? minigame.star_coins : minigame.extra;
}

// What rewind puts back with the games (rewind_keep.h in MP3's engine): which game plays what for whom, what of a guest
// is changed for its stand-ins, the records its minigames made and the minigames open in the room. The sound
// queued across a switch goes on as it is (sound_join), as does what is only for the log. All but the records go back at a
// start over too (fresh_start in src/rewind_state.h).
namespace {
    fresh_start::Keep keep(mp2_state, mp2_boot_sound_set, mp2_playing, minigame, landed_game, landed, item_coins_player,
        item_coins, room_game, room_id, room_type, stand_in, mp2_names, rom_kept, ram_kept, guest_voices::pointed,
        guest_dirs::dressed, records::before, records::put);
    KeptRecords records_kept(records::kept, records::save);
    // The room's open minigames, as MP3's own are in its save, and as the coins that bought some are (src/bank.cpp).
    KeptRecords own_played_kept(own_played, save_played);
    KeptRecords<std::set<MinigameKey>> played_kept(played_minigames, [] {});
#if COMBINED_WITH_MP1
    fresh_start::Keep mp1_keep(mp1_state, mp1_boot_sound_set, mp1_guest_dirs::dressed, mp1_guest_dirs::faces,
        mp1_guest_dirs::riders, mp1_guest_dirs::rom_kept, mp1_guest_dirs::icon_entry, mp1_names::ram_kept,
        mp1_names::words_kept, mp1_names::rom_kept, mp1_voices::pointed);
    fresh_start::Keep music_keep(mp3_music::wanted, mp3_music::under, mp3_music::on, mp3_music::in_scene,
        mp3_music::held, mp3_music::goes_on, mp3_music::starts_over, mp3_music::finishing, mp3_music::quiet,
        mp3_music::song, mp3_music::made, mp3_music::effects, mp3_music::effect_voices,
        mp3_music::read_at, mp3_music::level, mp3_music::level_was, mp3_music::fade, mp3_music::end_music::playing,
        mp3_music::end_music::ready, mp3_music::end_music::guest, mp3_music::end_music::copy,
        mp3_music::end_music::frames);
#endif

    // Whose scene words a crash report reads: the game's put back, which may not be the one that ran.
    class KeptScenes final : public mp_rewind::Kept {
    public:
        KeptScenes() { fresh_start::add(this); }
        std::shared_ptr<const void> copy() const override {
            return std::make_shared<const int>(ultramodern::slots::active());
        }
        void put_back(const void* copy) override {
            report_scenes(*static_cast<const int*>(copy));
        }
    } scenes_kept;
}
