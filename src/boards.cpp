// Boards from MP1 and MP2, played in MP3: the program's side (mp3-patches/boards.c is MP3's).
//
// A guest board is rebuilt in MP3: its map, spaces and paths are its own game's data, read from that game's ROM at run
// time, and its events run as MP3 code on MP3's rules. MP3 plays it in the overlay of one of its own boards (the host,
// Chilly Waters), whose setup the patches replace while a guest board is chosen.
//
// MP3 reads the guest's files with its own code: its DMA, its file system's decoder and its background streaming. So
// each guest game's ROM is mapped into MP3's cartridge space, after MP3's own, at its base (MP2's at 0x02000000, MP1's
// at 0x04000000), and a guest file's ROM address is the guest's own plus that.
//
// What MP3 needs of a guest board (its background, its board file, where its stars, Toad, Boos, banks and shop are,
// and its events: how its paths join and fork, and its own ones) is read here from the guest's board overlay, at the
// offsets each board's entry below gives (the same ones Party Planner 64 reads), and handed to the patches by
// combined_board_info.
//
// The guest boards' music (each board's own game's song, MP2's or MP1's: merge_music) and the sound effects their
// events play are merged into MP3's banks at the ROM's load (merge_sfx: only the effects board_sounds and mp1_board_sounds
// list and the castle's Sound Room's, src/music_room.cpp, for the room MP3's audio heap has, MP1's made MP3's effects from its own FX table; combined_board_sound gives an
// event MP3's number for MP2's or MP1's effect).
//
//   COMBINED_BOARD   a guest board for every new party, for a test: its name (mp2-western-land,
//                    mp1-dk-jungle-adventure, mp1-peachs-birthday-cake, mp1-yoshis-tropical-island,
//                    mp2-pirate-land, mp1-warios-battle-canyon, mp2-space-land, mp2-mystery-land,
//                    mp2-horror-land, mp1-luigis-engine-room, mp1-bowsers-magma-mountain,
//                    mp1-marios-rainbow-castle, mp1-eternal-star, mp2-bowser-land) or its number (1 to 14); a party
//                    resumed from a save
//                    plays the board it saved (mp3-patches/boards.c's GUEST_SAVE_BYTE)
//   COMBINED_BOARD_START  and a space of it (0x5E), for a test: every player starts the party one space before
//   COMBINED_BOARD_KEY    and with a Skeleton Key
//   COMBINED_BOARD_COINS  and with 40 coins
//   COMBINED_BOARD_HAPPEN and its blue spaces ? ones (the board's happening on each; on an MP1 board, of the start
//                         space's kind where it is a Mushroom, Chance Time or Bowser one; on an MP2 board, of the
//                         start space's type where it is a !, Battle or Bowser space)
//   COMBINED_BOARD_BOMB   and the first player with a Bowser Bomb (Bowser walks at the round's end; COMBINED_BOMB_WALK,
//                         src/combined.cpp, is a walk every round on any board)
//   COMBINED_BOARD_BONUS  and MP3's Bonus on, so the board's hidden blocks are there
//   COMBINED_BOARD_TOADS  and on an MP2 board, Bowser's Multiplying Toads' fake Toad at the start's Star place (with
//                         COMBINED_BOARD_START there), the Star at the next place in the order
//   COMBINED_BOARD_BABY   and on an MP2 board, Baby Bowser at the start's Star place (with COMBINED_BOARD_START there),
//                         the Star at the next place in the order
//   COMBINED_BOARD_NIGHT  and on Horror Land, the party started at night (its day's two rounds past)
//   COMBINED_BOARD_PARADE and on Bowser Land, Bowser's Parade at the first round's start (not the fifth's)
//   COMBINED_BOARD_TRAP   and on Space Land, the Snifit Patrol's speed trap set on both roads
//   COMBINED_BOARD_STARS  and on Eternal Star, six Stars won already, all but the first's (COMBINED_BOARD_START=85)
//   COMBINED_MP1_OPTIONS, COMBINED_EVENT_BLOCK, COMBINED_MP1_BLOCK  the party's MP1 options, on any board (mp1_options)

#include <algorithm>
#include <array>
#include <chrono>
#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <span>
#include <string>
#include <tuple>
#include <vector>

#include "recomp.h"
#include "librecomp/game.hpp"
#include "mainfs.h"
#include "panel_names.h"
#include "bank.h"
#include "costumes.h"
#include "board_records.h"
#include "music_room.h"
#include "party_options.h"
#include "room_books.h"
#include "roms.h"
#include "select_extras.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/same_math.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/engine_native.h"
#include "rewind_state.h"

#if defined(__linux__)
#include <csignal>
#include <execinfo.h>
#include <unistd.h>
#endif

// MP1's background decoder (its HVQ 2.0 tiles; MP3's boards' are HVQ-MPS, another), recompiled: its setup and a tile's
// decode (code, RGBA5551 out, the row's width in pixels, a work buffer). tools/build.sh names them so.
extern "C" void mp1_func_8007FAC0(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp1_func_8007F54C(uint8_t* rdram, recomp_context* ctx);

// src/combined.cpp's: Waluigi's and Daisy's MP1 pot signs, for the board view's pots, made in rom (MP3's image of the
// ROMs, MP1's file system at fs): their data numbers in fs, 0 for one not made.
std::array<uint32_t, 2> combined_mp1_board_signs(std::vector<uint8_t>& rom, uint32_t fs);
// Its other: every costume's models of the eight characters, those not in MP2's ROM made there, MP2's file system at fs.
CombinedCostumeFiles combined_mp2_board_costumes(std::vector<uint8_t>& rom, uint32_t fs);
bool combined_board_costumes_on(); // src/settings.cpp: Costumes on Boards in Game Options
void combined_mp3_party_costumes(std::vector<uint8_t>& rom, uint32_t fs, const CombinedCostumeFiles& files); // the same's

namespace {
    // A guest game (US): its ROM, its place in MP3's cartridge space, and where in it are its file system, its
    // backgrounds, its messages (a table of offsets in an uncompressed bank, each a size and its text), its board
    // models' table ({data number, its shadow's, scale, shadow's}, as MBModelCreate reads it) and its boards' files.
    struct Guest {
        combined_roms::Game game;
        const char* name;
        uint32_t base, mainfs, hvqfs, messages, models;
        uint16_t board_dir;
        std::vector<uint8_t> rom;
    };
    enum { G_MP2 = 0, G_MP1 = 1 };
    Guest guests[2] = {
        { combined_roms::MP2, "MP2", 0x02000000, 0x0041DD30, 0x01164160, 0x01142DD0, 0x000CBD60, 10, {} },
        { combined_roms::MP1, "MP1", 0x04000000, 0x0031C7E0, 0x00FE2310, 0x00FCB860, 0x000C4F50, 10, {} },
    };

    // What a guest event is to MP3 (mp3-patches/boards.c's GuestEvent's kind).
    enum Kind : int16_t {
        MERGE = 1,  // a path's end joins another: a, the path; b, the space on it
        SPLIT = 2,  // a fork: a, the left path; b, the right
        STAR = 3,
        BOO = 4,
        BANK = 5,
        SHOP = 6,
        OWN = 7,    // the board's own: fn, the guest's routine, its address
        GATE = 8,   // a gate a Skeleton Key opens: a, the path past it shut; b, the path through it
    };

    struct BoardEntry {
        const char* name;
        int game;                   // its game's place in guests[]
        uint32_t overlay_rom, overlay_vram;
        uint16_t board_file, bg;
        int16_t map_bg;             // its whole-board picture, its Board view's (in its game's backgrounds, as bg), -1 none
        uint32_t table_refs[4][2];  // where the overlay loads each event table's address (lui, addiu), {0, 0} none
        uint32_t stars_at, toads_at, star_count;
        uint32_t boos_at, boo_count, banks_at, bank_coins_at, bank_count, shops_at, shop_count;
        // The overlay's routines for the events every board has.
        uint32_t star_fn, boo_fn, bank_fn, shop_fn;
        uint16_t music;             // its game's song (its overlay's HuAudSeqPlay; MP1's, its song file's), 0xFFFF none
        // Its gates (Western Land's two), each its routine, the path it takes shut and the one through it open (MP2's
        // routine's own MBMoveNextMasuSet calls).
        uint32_t gate_fns[2];
        int16_t gate_shut[2], gate_open[2];
        // Its stars' spaces and their Toads', where its overlay keeps no list of them (stars_at, toads_at 0); none, {}.
        int16_t star_places[8], toad_places[8];
    };

    const BoardEntry boards[] = {
        { "mp2-western-land", G_MP2, 0x297AD0, 0x80102800, 64, 2, 8,
          { { 0x33EC, 0x33F4 }, { 0x33F8, 0x3400 }, { 0x3404, 0x340C }, { 0, 0 } },
          0xF184, 0xF194, 7, 0xF268, 2, 0xF388, 0xF26C, 2, 0xF38C, 1,
          0x80108E0C, 0x8010BA48, 0x8010964C, 0x80109B30, 8,
          { 0x80108424, 0x8010871C }, { 0x0E, 0x11 }, { 0x0F, 0x12 } },
        // MP1's overlay 0x36. Its event tables: its spaces', its Koopa's, its Boos' and its Bowser's. Its Boos stand
        // where its overlay draws them (D_800F998C). It has no bank or shop, as no MP1 board has.
        { "mp1-dk-jungle-adventure", G_MP1, 0x2418A0, 0x800F65E0, 69, 0, 4,
          { { 0x0BD0, 0x0BD8 }, { 0x0BEC, 0x0BF4 }, { 0x0C08, 0x0C10 }, { 0x0C24, 0x0C2C } },
          0x3320, 0x3330, 7, 0x33AC, 2, 0, 0, 0, 0, 0,
          0x800F96A8, 0x800F9798, 0, 0, 0x8,
          { 0, 0 }, { 0, 0 }, { 0, 0 } },
        // MP1's overlay after DK's. Its event tables: its spaces', its Koopa's and its Bowser's (its detour's). Its one star
        // is bought passing space 80, from Toad at 68 (where its routine turns the camera). It has no Boo, bank or shop.
        { "mp1-peachs-birthday-cake", G_MP1, 0x2455C0, 0x800F65E0, 70, 7, 14,
          { { 0x06F4, 0x06FC }, { 0x0710, 0x0718 }, { 0x072C, 0x0734 }, { 0, 0 } },
          0, 0, 1, 0, 0, 0, 0, 0, 0, 0,
          0x800F76FC, 0, 0, 0, 0x9,
          { 0, 0 }, { 0, 0 }, { 0, 0 }, { 80 }, { 68 } },
        // MP1's overlay 0x38. Its event tables: its spaces', its Koopa's and its Boo's (Bowser's is at its islands'
        // places, its spaces'). Its star has two places, one on each island (its overlay sets their types itself; none in a list), each
        // with Toad's or Bowser's stand beside it (D_800F8058). Its Boo stands where its overlay draws it (an immediate).
        { "mp1-yoshis-tropical-island", G_MP1, 0x246DF0, 0x800F65E0, 71, 18, 25,
          { { 0x078C, 0x0794 }, { 0x07A8, 0x07B0 }, { 0x07C4, 0x07CC }, { 0, 0 } },
          0, 0x1A78, 2, 0x0C1A, 1, 0, 0, 0, 0, 0,
          0, 0x800F7EF4, 0, 0, 0xA,
          { 0, 0 }, { 0, 0 }, { 0, 0 }, { 74, 76 } },
        // MP2's overlay 0x41. Its event tables: its spaces', its own events' and its Boo's. Its gates, as Western Land's.
        { "mp2-pirate-land", G_MP2, 0x2B10C0, 0x80102800, 65, 10, 15,
          { { 0x3438, 0x3440 }, { 0x3444, 0x344C }, { 0x3450, 0x3458 }, { 0, 0 } },
          0xE294, 0xE2A4, 7, 0xE364, 1, 0xE484, 0xE368, 2, 0xE488, 1,
          0x80107574, 0x8010A1B0, 0x80107DB4, 0x80108298, 9,
          { 0x80106C40, 0x80106F38 }, { 0x02, 0x04 }, { 0x0C, 0x08 } },
        // MP1's overlay 0x39. Its event tables: its spaces', its Koopa's and its Boo's. Its star's seven places
        // (D_800F9820) and their Toads (D_800F9830) are listed; its Boo stands at D_800F9870.
        { "mp1-warios-battle-canyon", G_MP1, 0x248F00, 0x800F65E0, 72, 27, 36,
          { { 0x0BE4, 0x0BEC }, { 0x0C00, 0x0C08 }, { 0x0C1C, 0x0C24 }, { 0, 0 } },
          0x3240, 0x3250, 7, 0x3290, 1, 0, 0, 0, 0, 0,
          0x800F9664, 0x800F93C8, 0, 0, 0xB,
          { 0, 0 }, { 0, 0 }, { 0, 0 } },
        // MP2's overlay 0x45. Its event tables: its spaces', its own events' and its Boos'. Its Boos, banks and shop
        // stand at the places its overlay draws them (D_80110E18, D_80110F38, D_80110F3C).
        { "mp2-space-land", G_MP2, 0x2E0F30, 0x80102800, 67, 24, 29,
          { { 0x34D4, 0x34DC }, { 0x34E0, 0x34E8 }, { 0x34EC, 0x34F4 }, { 0, 0 } },
          0xE534, 0xE544, 7, 0xE618, 2, 0xE738, 0xE61C, 2, 0xE73C, 1,
          0x80107AE0, 0x8010A724, 0x80108320, 0x8010880C, 0xA,
          { 0x80106EC8, 0x801072D8 }, { 0x05, 0x13 }, { 0x0B, 0x10 } },
        // MP2's overlay after Space Land's. Its event tables: its spaces', its own events' and its Boo's. Its Boo, banks
        // and shop stand at the places its overlay draws them. Its gates (spaces 107 and 110) open with a Skeleton Key.
        { "mp2-mystery-land", G_MP2, 0x2F7100, 0x80102800, 68, 30, 35,
          { { 0x3484, 0x348C }, { 0x3490, 0x3498 }, { 0x349C, 0x34A4 }, { 0, 0 } },
          0xE1B4, 0xE1C4, 7, 0xE28C, 1, 0xE3AC, 0xE290, 2, 0xE3B0, 1,
          0x80107930, 0x8010A56C, 0x80108170, 0x80108654, 0xC,
          { 0x80106EC0, 0x801071B8 }, { 0x0A, 0x0C }, { 0x04, 0x06 } },
        // MP2's overlay 0x43. Its event tables: its spaces', its own events', its day's (the Boo's places then) and
        // one of its night's two (the Boo's; the other, the night's dance, is its own code's: mp3-patches/boards.c).
        // Its Boo stands at its day's places (its night's are boards.c's), its banks and shop where its overlay draws
        // them. Its background is its day's (16; its night's, 21, is boards.c's). Its gates (spaces 3 and 20) open
        // with a Skeleton Key.
        { "mp2-horror-land", G_MP2, 0x2C7CF0, 0x80102800, 66, 16, 22,
          { { 0x3854, 0x385C }, { 0x3860, 0x3868 }, { 0x3884, 0x388C }, { 0x3898, 0x38A0 } },
          0x11308, 0x11318, 7, 0x11544, 2, 0x11510, 0x113F4, 2, 0x11514, 1,
          0x80107EFC, 0x8010FDE0, 0x8010873C, 0x80108C28, 0xB,
          { 0x801072C0, 0x801075B8 }, { 0x05, 0x0E }, { 0x04, 0x0D } },
        // MP1's overlay 0x3A. Its event tables: its spaces', its Koopa's (a coin bonus, which stays out, as DK's), its
        // Boo's and its Bowser's. Its Boo stands where its overlay draws it (D_800F9610). It has no bank or shop.
        { "mp1-luigis-engine-room", G_MP1, 0x24C390, 0x800F65E0, 73, 39, 44,
          { { 0x0BDC, 0x0BE4 }, { 0x0BF8, 0x0C00 }, { 0x0C14, 0x0C1C }, { 0x0C30, 0x0C38 } },
          0x2F60, 0x2F70, 7, 0x3030, 1, 0, 0, 0, 0, 0,
          0x800F8DA4, 0x800F8ADC, 0, 0, 0xC,
          { 0, 0 }, { 0, 0 }, { 0, 0 } },
        // MP1's overlay 0x3C. Its event tables: its spaces' (with its turn's two, the eruption's countdown, which
        // mp3-patches/boards.c does at the turn's start), its Koopa's and its Boo's. Its star's seven places
        // (D_800F8878) and their Toads (D_800F8888) are listed; its Boo stands at its Boo event's space (D_800F9150's
        // first). It has no bank or shop.
        { "mp1-bowsers-magma-mountain", G_MP1, 0x2518D0, 0x800F65E0, 75, 56, 64,
          { { 0x0AB0, 0x0AB8 }, { 0x0ACC, 0x0AD4 }, { 0x0AE8, 0x0AF0 }, { 0, 0 } },
          0x2298, 0x22A8, 7, 0x2B70, 1, 0, 0, 0, 0, 0,
          0x800F84FC, 0x800F84C8, 0, 0, 0xE,
          { 0, 0 }, { 0, 0 }, { 0, 0 } },
        // MP1's overlay 0x3B. Its event tables: its spaces', its Koopa's and its Boo's. Its one star is at the castle's
        // top (space 60, where its spaces' table runs its routine), with Toad's or Bowser's stand beside it (space 2).
        // Its Boo stands where its overlay draws it (D_800F7FA8). It has no bank or shop, as no MP1 board has.
        { "mp1-marios-rainbow-castle", G_MP1, 0x24FA80, 0x800F65E0, 74, 47, 53,
          { { 0x0690, 0x0698 }, { 0x06AC, 0x06B4 }, { 0x06C8, 0x06D0 }, { 0, 0 } },
          0, 0, 1, 0x19C8, 1, 0, 0, 0, 0, 0,
          0, 0x800F7E60, 0, 0, 0xD,
          { 0, 0 }, { 0, 0 }, { 0, 0 }, { 60 }, { 2 } },
        // MP1's overlay 0x3D. Its event tables: its spaces' and its Boo's. Its seven Stars are its own, each at a star
        // space with its keeper (mp3-patches/boards.c's), so MP3's one star place is the first keeper's (space 0x55, the
        // keeper at space 1), its figure hidden. Its Boo stands where its overlay draws it (D_800F8C34). It has no
        // Koopa, bank or shop.
        { "mp1-eternal-star", G_MP1, 0x254450, 0x800F65E0, 76, 68, 72,
          { { 0x09AC, 0x09B4 }, { 0x09C8, 0x09D0 }, { 0, 0 }, { 0, 0 } },
          0, 0, 1, 0x2654, 1, 0, 0, 0, 0, 0,
          0, 0x800F89FC, 0, 0, 0xF,
          { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0x55 }, { 1 } },
        // MP2's overlay 0x49. Its event tables: its spaces', its own events' (the offices, the Bowser Bank, Bowser's
        // Item Shop, the show and the ? spaces' pipes, mp3-patches/boards.c's) and its round start's (the parade's,
        // boards.c's from MP3's round start). Its Boo stands at its two places, its regular shop (space 140) is MP3's;
        // the Bowser Bank is its own, so MP3's bank is not used. Its gates (spaces 148 and 132) open with a Skeleton Key.
        { "mp2-bowser-land", G_MP2, 0x30CCB0, 0x80102800, 69, 37, 42,
          { { 0x381C, 0x3824 }, { 0x3828, 0x3830 }, { 0x3834, 0x383C }, { 0, 0 } },
          0x10458, 0x10468, 7, 0x10518, 2, 0, 0, 0, 0x1063C, 1,
          0x80107E10, 0x8010ABC0, 0, 0x80108CA8, 0xD,
          { 0x8010744C, 0x80107744 }, { 0x03, 0x10 }, { 0x05, 0x11 } },
    };
    constexpr int board_count = sizeof(boards) / sizeof(boards[0]);

    // The item shops an MP1 board has where its party asks for them (party setup's Item Shop, off at first), MP3's,
    // as no MP1 board has one: two on the three boards with the most spaces, one on the others. Each is passed at a
    // space with no event of its own, on a way most laps take, and its pad lies at a flat place of the board's picture
    // behind it (a smaller z), so its keeper faces the player and the camera: x, y and z in the units of the board's
    // file, as its spaces' are. The grown pad reaches about 64 to each side, so it lies further than that from each
    // place a star's Toad can stand: DK's first was 15 from one, who stood in the shop (#759).
    struct Mp1Shop {
        int16_t space; // -1 none
        float x, y, z;
    };
    const struct {
        const char* name;
        Mp1Shop shops[2];
    } mp1_shops[] = {
        { "mp1-dk-jungle-adventure", { { 19, 160, 0, 180 }, { 44, -197, 0, -232 } } },
        { "mp1-peachs-birthday-cake", { { 20, -151, 0, 116 }, { -1 } } },
        { "mp1-yoshis-tropical-island", { { 10, -184, 0, -224 }, { -1 } } },
        { "mp1-warios-battle-canyon", { { 55, -198, 0, 17 }, { 11, -246, 0, -334 } } },
        { "mp1-luigis-engine-room", { { 7, -56, 0, 158 }, { 36, -126, 0, -23 } } },
        { "mp1-bowsers-magma-mountain", { { 43, 274, 0, 91 }, { -1 } } },
        { "mp1-marios-rainbow-castle", { { 5, 165, 0, 144 }, { -1 } } },
        { "mp1-eternal-star", { { 61, 150, 0, 182 }, { -1 } } },
    };

    // The spaces of an MP1 board that are battle spaces where its party asks for them (party setup's Battle Spaces, off
    // at first), as MP2's boards have three to eight: three or four of its Mini-Game and Mushroom spaces, well apart,
    // with more than half of the two kinds left as they are.
    const struct {
        const char* name;
        int16_t spaces[4]; // -1 none
    } mp1_battles[] = {
        { "mp1-dk-jungle-adventure", { 18, 42, 55, 84 } },
        { "mp1-peachs-birthday-cake", { 5, 10, 35, -1 } },
        { "mp1-yoshis-tropical-island", { 9, 22, 36, -1 } },
        { "mp1-warios-battle-canyon", { 24, 31, 46, 50 } },
        { "mp1-luigis-engine-room", { 1, 21, 38, -1 } },
        { "mp1-bowsers-magma-mountain", { 19, 38, 52, -1 } },
        { "mp1-marios-rainbow-castle", { 30, 41, 47, -1 } },
        { "mp1-eternal-star", { 18, 30, 56, -1 } },
    };

    // The spaces of a guest board that are MP3's Game Guy spaces where its party asks for them (party setup's Game Guy
    // Spaces, off at first), as MP3's boards have one or two: one on an MP1 board, two far apart on an MP2 board, each a
    // plain blue space, with no event, item shop or battle space on it and no place of the Star's or a Toad's beside it.
    const struct {
        const char* name;
        int16_t spaces[2]; // -1 none
    } game_guys[] = {
        { "mp1-dk-jungle-adventure", { 41, -1 } },
        { "mp1-peachs-birthday-cake", { 57, -1 } },
        { "mp1-yoshis-tropical-island", { 28, -1 } },
        { "mp1-warios-battle-canyon", { 40, -1 } },
        { "mp1-luigis-engine-room", { 52, -1 } },
        { "mp1-bowsers-magma-mountain", { 13, -1 } },
        { "mp1-marios-rainbow-castle", { 12, -1 } },
        { "mp1-eternal-star", { 36, -1 } },
        { "mp2-western-land", { 65, 89 } },
        { "mp2-pirate-land", { 26, 71 } },
        { "mp2-space-land", { 27, 89 } },
        { "mp2-mystery-land", { 19, 52 } },
        { "mp2-horror-land", { 83, 67 } },
        { "mp2-bowser-land", { 6, 42 } },
    };

    const int16_t* game_guys_of(const char* board) {
        static const int16_t none[2] = { -1, -1 };
        for (const auto& added : game_guys) {
            if (std::strcmp(added.name, board) == 0) return added.spaces;
        }
        return none;
    }

    const int16_t* battles_of(const char* board) {
        static const int16_t none[4] = { -1, -1, -1, -1 };
        for (const auto& battles : mp1_battles) {
            if (std::strcmp(battles.name, board) == 0) return battles.spaces;
        }
        return none;
    }

    bool mapped = false;
    std::array<uint32_t, 2> mp1_signs{}; // Waluigi's and Daisy's MP1 pot signs in MP1's file system (combined_mp1_board_signs)
    CombinedCostumeFiles costume_files{}; // combined_mp2_board_costumes'
    int chosen = 0; // the guest board, 1-based (0: MP3's own)
    bool forced = false; // chosen by COMBINED_BOARD, which board select doesn't change

    // Board select's MP2 set (mp3-patches/board_select.c), in the order MP2 lists its boards in (its records and Sound
    // Room, messages 0x52E-0x533 and 0x677 on), not that of its board numbers: each board's name here and its MP2
    // message, its name, difficulty and story as MP2's board select shows them.
    // Each one's picture is MP2's board select's, its main file system's dir 9 file `picture`.
    struct Slot {
        const char* name;
        uint16_t message;
        uint16_t picture;
    };
    const Slot slots[6] = {
        { "mp2-pirate-land", 0xC6, 31 }, { "mp2-western-land", 0xC5, 30 }, { "mp2-space-land", 0xC7, 33 },
        { "mp2-mystery-land", 0xC8, 34 }, { "mp2-horror-land", 0xC9, 32 }, { "mp2-bowser-land", 0xCA, 35 },
    };

    // The game a board is from; a board is played only with its game's ROM here.
    const Guest& game_of(const BoardEntry& b) { return guests[b.game]; }
    bool playable(int guest) { return guest >= 1 && guest <= board_count && !game_of(boards[guest - 1]).rom.empty(); }

    // A board's Results picture, in its game's backgrounds as bg: the one its own game draws the standings over after a
    // minigame (MP2's overlay 0x70, its table at 0x801077A8, each board's background + 2; MP1's overlay 0x7C, which
    // func_8005049C loads from the table at 0x800C5270 by board, not 0x40's at 0x800FC09C, the end of the game's),
    // which MP3's own Results, Battle results and Last 5 Turns draw in place of Chilly's. -1 none. MP1 picks Peach's
    // and Wario's by the chain the player is on (Peach's 12 on chain 2; Wario's 30, 32, 29, 33 on chains 0-3 and 31 on
    // 8); a slot here holds one, the one its first chain gets.
    struct ResultsPicture {
        const char* name;
        int16_t bg;
    };
    constexpr ResultsPicture results_pictures[] = {
        { "mp2-western-land", 4 }, { "mp2-pirate-land", 12 }, { "mp2-horror-land", 18 }, { "mp2-space-land", 26 },
        { "mp2-mystery-land", 32 }, { "mp2-bowser-land", 39 },
        { "mp1-dk-jungle-adventure", 2 }, { "mp1-peachs-birthday-cake", 9 }, { "mp1-yoshis-tropical-island", 20 },
        { "mp1-warios-battle-canyon", 30 }, { "mp1-luigis-engine-room", 41 }, { "mp1-marios-rainbow-castle", 49 },
        { "mp1-bowsers-magma-mountain", 58 }, { "mp1-eternal-star", 71 },
    };
    int results_bg(const BoardEntry& b) {
        for (const ResultsPicture& r : results_pictures) {
            if (std::strcmp(b.name, r.name) == 0) return r.bg;
        }
        return -1;
    }

    // A board's logo, the one its own game's pause screen shows over the turn (its data number in its game's main file
    // system): MP2's from its table at 0x800CC640 (ROM 0xCD240, by board), MP1's from 51200.c's D_800C52D0 (ROM
    // 0xC5ED0, by board), which MP3's pause screen shows in place of Chilly's (mp3-patches/boards.c). 0 none.
    struct BoardLogo {
        const char* name;
        uint32_t logo;
    };
    constexpr BoardLogo board_logos[] = {
        { "mp2-western-land", 0xA017C }, { "mp2-pirate-land", 0xA017D }, { "mp2-horror-land", 0xA017E },
        { "mp2-space-land", 0xA017F }, { "mp2-mystery-land", 0xA0180 }, { "mp2-bowser-land", 0xA0181 },
        { "mp1-dk-jungle-adventure", 0xA0114 }, { "mp1-peachs-birthday-cake", 0xA0115 },
        { "mp1-yoshis-tropical-island", 0xA0116 }, { "mp1-warios-battle-canyon", 0xA0117 },
        { "mp1-luigis-engine-room", 0xA0118 }, { "mp1-marios-rainbow-castle", 0xA0119 },
        { "mp1-bowsers-magma-mountain", 0xA011A }, { "mp1-eternal-star", 0xA011B },
    };
    uint32_t board_logo(const BoardEntry& b) {
        for (const BoardLogo& l : board_logos) {
            if (std::strcmp(b.name, l.name) == 0) return l.logo;
        }
        return 0;
    }

    uint32_t word(const Guest& g, uint32_t at) {
        const auto& rom = g.rom;
        if (at + 4 > rom.size()) return 0;
        return (uint32_t(rom[at]) << 24) | (uint32_t(rom[at + 1]) << 16) | (uint32_t(rom[at + 2]) << 8) | rom[at + 3];
    }
    int16_t half(const Guest& g, uint32_t at) {
        if (at + 2 > g.rom.size()) return -1;
        return (int16_t)((g.rom[at] << 8) | g.rom[at + 1]);
    }

    // A guest's message id as MP3's window draws it (0x0B to 0x00). MP2's and MP3's window codes and fonts are one but
    // for a few bytes: MP2's icon code 0x18 and its argument, which MP3 hasn't; two colours MP3 hasn't or has as others;
    // and two glyphs MP3 has others at (MP2's blank 0xE4, and its 0xD4, a c). MP1's are MP2's but for its 0x11, which
    // is not MP3's insert (MP1 has it in a choice): left out, but where the caller asks for it (insert), where MP1's
    // own code puts a number there (sprintf, its window's insert), which is MP3's insert 0 then.
    std::string guest_message(const Guest& g, int id, bool insert = false) {
        std::string out;
        const uint32_t count = word(g, g.messages);
        if (id >= 0 && (uint32_t)id < count && count < 0x10000) {
            const uint32_t at = g.messages + word(g, g.messages + 4 + id * 4);
            const uint32_t size = (uint16_t)half(g, at);
            for (uint32_t i = 0; i < size && at + 2 + i < g.rom.size(); i++) {
                uint8_t c = g.rom[at + 2 + i];
                if (c == 0x00) break;
                switch (c) {
                    case 0x18: i++; continue;
                    case 0x04: c = 0x03; break;
                    case 0x06: c = 0x02; break;
                    case 0xD4: c = 'c'; break;
                    case 0xE4: continue;
                    case 0x11:
                        if (g.game == combined_roms::MP1 && !insert) continue;
                        break;
                    default: break;
                }
                out.push_back((char)c);
            }
        }
        if (out.empty()) out.push_back(0x0B);
        return out;
    }

    uint32_t be32_of(const std::vector<uint8_t>& d, size_t at) {
        return at + 4 > d.size() ? 0 : (uint32_t)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3];
    }
    uint16_t be16_of(const std::vector<uint8_t>& d, size_t at) {
        return at + 2 > d.size() ? 0 : (uint16_t)(d[at] << 8 | d[at + 1]);
    }

    // MP1's (US) boards on board select, in its own order: DK's Jungle Adventure, Peach's Birthday Cake, Yoshi's Tropical
    // Island, Wario's Battle Canyon, Luigi's Engine Room, Mario's Rainbow Castle, Bowser's Magma Mountain, Eternal Star.
    // Each one's text is MP1's board select's, its message (a table at MP1_MESSAGES as MP2's: u32 count, u32 offsets
    // from it, each a u16 size and its text); its picture is MP1's board select's, a model file (an IFF FORM) in dir 9
    // whose four 64x32 textures (BMP1, 8-bit, each with its palette, PAL1, of RGBA32 colours) are its picture's quarters
    // in their order, left to right and down.
    constexpr uint32_t MP1_MAINFS = 0x31C7E0;
    constexpr uint32_t MP1_MESSAGES = 0xFCB860;
    constexpr int MP1_BOARDS = 8;
    constexpr uint16_t mp1_messages[MP1_BOARDS] = { 652, 653, 654, 655, 656, 657, 658, 660 };
    constexpr uint16_t mp1_pictures[MP1_BOARDS] = { 17, 20, 18, 19, 21, 22, 23, 24 };
    // Each one's name as its BoardEntry has it (once it has one: a board not made yet is dimmed).
    constexpr const char* mp1_names[MP1_BOARDS] = { "mp1-dk-jungle-adventure", "mp1-peachs-birthday-cake",
        "mp1-yoshis-tropical-island", "mp1-warios-battle-canyon", "mp1-luigis-engine-room", "mp1-marios-rainbow-castle",
        "mp1-bowsers-magma-mountain", "mp1-eternal-star" };

    // MP3's look for a board's name in board select: green, set off (0x0F to 0x16), then back to the window's colour
    // (0x19); and for its difficulty, red, set off. Its stars are ';' (and '{' a colon), in MP2's font as in MP3's.
    const char NAME_START[] = "\x05\x0F";
    const char DIFFICULTY_START[] = "\x03\x0F";
    const char LOOK_END[] = "\x16\x19";

    // MP1's board text as MP3's board select shows its own: the name, its difficulty's stars beside it, and the blurb. MP1's own is the name (0x05 to 0x02, its colour's end), the blurb, and a fourth line, "Map
    // Difficulty" and its stars ('*', in 0x06's colour), which MP3's three-line window would leave on a page it doesn't
    // turn to. Their font and codes are otherwise one (0x10 a space in both).
    std::string mp1_text(const std::vector<uint8_t>& rom, int id) {
        std::string raw;
        const uint32_t count = be32_of(rom, MP1_MESSAGES);
        if (id >= 0 && (uint32_t)id < count && count < 0x10000) {
            const uint32_t at = MP1_MESSAGES + be32_of(rom, MP1_MESSAGES + 4 + id * 4);
            const uint32_t size = be16_of(rom, at);
            for (uint32_t i = 0; i < size && at + 2 + i < rom.size() && rom[at + 2 + i] != 0x00; i++) {
                raw.push_back((char)rom[at + 2 + i]);
            }
        }
        const size_t name = raw.find('\x05'), name_end = raw.find('\x02');
        const size_t blurb = raw.find('\x0A'), difficulty = raw.find('\x06');
        if (name == std::string::npos || name_end == std::string::npos || blurb == std::string::npos || blurb < name_end) {
            return raw.empty() ? std::string(1, '\x0B') : raw;
        }
        std::string out = "\x0B";
        out += NAME_START + raw.substr(name + 1, name_end - name - 1) + LOOK_END;
        if (difficulty != std::string::npos) {
            const size_t stars = std::count(raw.begin() + difficulty, raw.end(), '*');
            out += std::string("\x10\x10") + DIFFICULTY_START + std::string(stars, ';') + LOOK_END;
        }
        // The blurb, to the line that holds the difficulty.
        size_t blurb_end = difficulty != std::string::npos ? raw.rfind('\x0A', difficulty) : raw.size();
        if (blurb_end == std::string::npos || blurb_end < blurb) blurb_end = raw.size();
        out += raw.substr(blurb, blurb_end - blurb);
        return out;
    }

    std::vector<uint8_t> mp1_picture(const std::vector<uint8_t>& rom, int file) {
        const std::vector<uint8_t> form = mainfs::file(rom, MP1_MAINFS, 9, file);
        if (form.size() < 12 || std::memcmp(form.data(), "FORM", 4) != 0) return {};
        std::vector<std::pair<size_t, uint32_t>> bmps; // each texture's data and size
        std::map<uint16_t, size_t> palettes;           // each palette's data by its number
        for (size_t at = 12; at + 8 <= form.size();) {
            const uint32_t n = be32_of(form, at + 4);
            if (at + 8 + n > form.size()) break;
            if (std::memcmp(&form[at], "BMP1", 4) == 0) bmps.push_back({ at + 8, n });
            if (std::memcmp(&form[at], "PAL1", 4) == 0) palettes[be16_of(form, at + 8)] = at + 8;
            at += 8 + n + (n & 1);
        }
        constexpr int TW = 64, TH = 32, W = 2 * TW, H = 2 * TH;
        if (bmps.size() != 4) return {};
        std::vector<uint8_t> rgba((size_t)W * H * 4);
        for (int t = 0; t < 4; t++) {
            // A texture: u16 its number, u8 its format (1: 8-bit), ..., u16 width at +5, height at +7, palette at +9,
            // its pixels at +17.
            const size_t b = bmps[t].first;
            const auto pal = palettes.find(be16_of(form, b + 9));
            if (form[b + 2] != 1 || be16_of(form, b + 5) != TW || be16_of(form, b + 7) != TH || pal == palettes.end() ||
                bmps[t].second < 17 + TW * TH) {
                return {};
            }
            const size_t colours = pal->second + 4;
            const int x0 = (t % 2) * TW, y0 = (t / 2) * TH;
            for (int y = 0; y < TH; y++) {
                for (int x = 0; x < TW; x++) {
                    const size_t c = colours + 4 * form[b + 17 + y * TW + x];
                    if (c + 4 > form.size()) return {};
                    std::copy(form.begin() + c, form.begin() + c + 4, rgba.begin() + ((size_t)(y0 + y) * W + x0 + x) * 4);
                }
            }
        }
        return mainfs::sprite_file(W, H, rgba);
    }

    // MP1's boards' texts and pictures, read at their first use from its ROM as MP3's boot keeps it (combined_boards_map_roms:
    // not read again from where its boot reads it, a whole ROM on the game thread as board select opens).
    struct Mp1Boards {
        bool read = false;
        std::string text[MP1_BOARDS];
        std::vector<uint8_t> picture[MP1_BOARDS];
    };
    const Mp1Boards& mp1_boards() {
        static Mp1Boards mp1;
        static bool tried = false;
        if (!tried && mapped) {
            tried = true;
            const auto start = std::chrono::steady_clock::now();
            const std::vector<uint8_t>& rom = guests[G_MP1].rom;
            if (rom.empty()) {
                return mp1; // why in the log, from combined_boards_map_roms
            }
            mp1.read = true;
            for (int i = 0; i < MP1_BOARDS; i++) {
                mp1.text[i] = mp1_text(rom, mp1_messages[i]);
                mp1.picture[i] = mp1_picture(rom, mp1_pictures[i]);
                if (mp1.picture[i].empty()) {
                    fprintf(stderr, "[combined] boards: MP1's board picture %d could not be read\n", mp1_pictures[i]);
                }
            }
            fprintf(stderr, "[combined] boards: MP1's boards' texts and pictures read in %.1f ms\n",
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        return mp1;
    }

    struct Event {
        int16_t space, kind, act, exec, a, b;
        uint32_t fn;
    };

    // A path's end joining another (MP2's and MP1's, 9 words): li a0,-1; li a1,path; jal (next space); li a2,index |
    // move a2,zero. MP1 has it with the current player's index in a0 too (jal, nop, sll, sra for li a0,-1: Wario's
    // Battle Canyon's), three words longer.
    bool is_merge(const Guest& g, uint32_t at, int16_t& path, int16_t& index) {
        auto word = [&](uint32_t a) { return ::word(g, a); };
        if (word(at) != 0x27BDFFE8 || word(at + 0x04) != 0xAFBF0010) return false;
        uint32_t rest = at; // the words after a0's, less 0x0C
        if ((word(at + 0x08) >> 26) == 3 && word(at + 0x0C) == 0 && word(at + 0x10) == 0x00021400 &&
            word(at + 0x14) == 0x00022403) {
            rest = at + 0x0C;
        } else if (word(at + 0x08) != 0x2404FFFF) {
            return false;
        }
        const uint32_t a1 = word(rest + 0x0C), a2 = word(rest + 0x14);
        if ((word(rest + 0x10) >> 26) != 3 || word(rest + 0x18) != 0x8FBF0010 || word(rest + 0x1C) != 0x03E00008 ||
            word(rest + 0x20) != 0x27BD0018) {
            return false;
        }
        if ((a1 >> 16) == 0x2405) path = (int16_t)(a1 & 0xFFFF);
        else if (a1 == 0x00002821) path = 0;
        else return false;
        if ((a2 >> 16) == 0x2406) index = (int16_t)(a2 & 0xFFFF);
        else if (a2 == 0x00003021) index = 0;
        else return false;
        return true;
    }

    // A fork: the player's choice of two paths, li a1,left and li a1,right before the jal that sets the next path: MP2's
    // at +0xE8 and +0xEC; MP1's (Mario's Rainbow Castle's) at +0xD8 and +0xDC, the first in a j's delay slot.
    bool is_split(const Guest& g, uint32_t at, int16_t& left, int16_t& right) {
        auto word = [&](uint32_t a) { return ::word(g, a); };
        const uint32_t pick = g.game == combined_roms::MP2 ? 0xE8 : 0xD8;
        const uint32_t l = word(at + pick), r = word(at + pick + 4);
        if (word(at) != 0x27BDFFD8 || word(at + 0x14) != 0x2404FFFF || word(at + 0x18) != 0x2405FFFF ||
            (l >> 16) != 0x2405 || (r >> 16) != 0x2405 || (word(at + pick + 8) >> 26) != 3) {
            return false;
        }
        if (g.game != combined_roms::MP2 && (word(at + pick - 4) >> 26) != 2) return false;
        left = (int16_t)(l & 0xFFFF);
        right = (int16_t)(r & 0xFFFF);
        return true;
    }

    std::vector<Event> read_events(const BoardEntry& b) {
        const Guest& g = game_of(b);
        auto word = [&](uint32_t a) { return ::word(g, a); };
        auto half = [&](uint32_t a) { return ::half(g, a); };
        std::vector<Event> events;
        auto rom_of = [&](uint32_t vram) { return b.overlay_rom + (vram - b.overlay_vram); };
        for (const auto& ref : b.table_refs) {
            if (ref[0] == 0) continue;
            const uint32_t hi = word(b.overlay_rom + ref[0]) & 0xFFFF;
            const int32_t lo = (int16_t)(word(b.overlay_rom + ref[1]) & 0xFFFF);
            const uint32_t table = (hi << 16) + lo;
            for (uint32_t at = rom_of(table); events.size() < 96; at += 8) {
                const int16_t space = half(at);
                const uint32_t list = word(at + 4);
                if (list == 0) break;
                for (uint32_t e = rom_of(list); word(e + 4) != 0 && events.size() < 96; e += 8) {
                    Event ev{ space, OWN, half(e), half(e + 2), 0, 0, word(e + 4) };
                    if (ev.fn == b.star_fn) ev.kind = STAR;
                    else if (ev.fn == b.boo_fn) ev.kind = BOO;
                    else if (b.bank_fn != 0 && ev.fn == b.bank_fn) ev.kind = BANK;
                    else if (b.shop_fn != 0 && ev.fn == b.shop_fn) ev.kind = SHOP;
                    else if (b.gate_fns[0] != 0 && (ev.fn == b.gate_fns[0] || ev.fn == b.gate_fns[1])) {
                        const int g = ev.fn == b.gate_fns[0] ? 0 : 1;
                        ev.kind = GATE;
                        ev.a = b.gate_shut[g];
                        ev.b = b.gate_open[g];
                    }
                    else if (is_merge(g, rom_of(ev.fn), ev.a, ev.b)) ev.kind = MERGE;
                    else if (is_split(g, rom_of(ev.fn), ev.a, ev.b)) ev.kind = SPLIT;
                    events.push_back(ev);
                }
            }
        }
        return events;
    }

    bool tracing = false;
    // The program's start, near enough, for the time on a guest board's sound in the trace.
    const auto started = std::chrono::steady_clock::now();

#if defined(__linux__)
    // A crash's backtrace (COMBINED_BOARD_TRACE), with where the program is loaded, for addr2line or nm.
    void crashed(int sig, siginfo_t* info, void*) {
        char line[160];
        int n = snprintf(line, sizeof(line), "[combined] board trace: signal %d at %p\n", sig, info->si_addr);
        (void)!write(2, line, n);
        void* frames[48];
        backtrace_symbols_fd(frames, backtrace(frames, 48), 2);
        FILE* maps = fopen("/proc/self/maps", "r");
        if (maps != nullptr) {
            char map[512];
            for (int i = 0; i < 4 && fgets(map, sizeof(map), maps) != nullptr; i++) fputs(map, stderr);
            fclose(maps);
        }
        raise(sig);
    }
#endif

    std::vector<uint8_t> read_file(const char* path) {
        std::ifstream file(path, std::ios::binary);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    // The music. MP3's sequence player reads its songs from one music bank (MBF0, at MP3_MBF0): a table of songs, each
    // its MIDI and which of the bank file's instrument banks it plays with, then the bank file (B1, libaudio's
    // ALBankFile, offsets from its start) and the wave table its samples are in (in ROM, read as they play). Its table and
    // bank file are read once, as MP3 boots, and a song past the count it read then is never played (its play
    // returns -1). So the guest boards' songs are made MP3's own here, before that (combined_boards_map): MP3's bank
    // is remade in its place with each guest board's song added after MP3's (guest_songs), and a bank file of MP3's
    // instrument banks and the ones those songs play with. A guest song's MIDI and samples stay in the guest's ROM, at
    // offsets from MP3's bank and wave table; what no longer fits in place (the bank file, and the MIDIs the longer
    // table covers) goes past the end of the cartridge space.
    constexpr uint32_t MP3_MBF0 = 0x01881C40, MP2_MBF0 = 0x01750450;
    int16_t guest_songs[16]; // MP3's song of each board's (boards[]), -1 without
    // The songs a board's event plays besides the board's own, added after the boards' (guest_event_songs: MP3's, -1
    // without): MP2's Bowser Land's parade, 0x3E, which its overlay plays as the parade starts and swaps back for the
    // board's 0xD at its end.
    struct EventSong { const char* board; uint16_t song; };
    constexpr EventSong event_songs[] = { { "mp2-bowser-land", 0x3E } };
    int16_t guest_event_songs[16];
    // The songs a guest's party end leaves for its results on, each playing on under them, and MP3's of each
    // (guest_end_songs, -1 without), which MP3's results play on in its place (combined_boards_end_song): MP2's
    // Superstar's, MP1's Superstar's (its song 3 with the title's sound set, so of its second file), and the one MP1's
    // end without a Star (its overlay 0x43) starts.
    constexpr int G_MP1_2 = 2, MUSICS = 3; // GuestMusic's: numbered as Guest's are, MP1's second song file after them
    struct EndSong { int music; uint16_t song; };
    constexpr EndSong end_songs[] = { { G_MP2, 0x10 }, { G_MP1_2, 3 }, { G_MP1, 0x40 } };
    int16_t guest_end_songs[std::size(end_songs)];
    // The song a board's Star show plays (guest_star_songs: MP3's, -1 without; boards.c's MB1Ev_StarMapView): its
    // game's own, which every board's show plays in MP2 (its func_80102FFC) and in MP1 (its func_800F6CD8)
    // but on Eternal Star, whose own show (its func_800F6BD8) has its own.
    constexpr uint16_t star_songs[2] = { 0x11, 0x2B }; // by game: G_MP2, G_MP1
    constexpr uint16_t eternal_star_song = 0x30;
    int16_t guest_star_songs[16];

    uint32_t get32(const std::vector<uint8_t>& v, uint32_t at) {
        return (uint32_t(v[at]) << 24) | (uint32_t(v[at + 1]) << 16) | (uint32_t(v[at + 2]) << 8) | v[at + 3];
    }
    void put32(std::vector<uint8_t>& v, uint32_t at, uint32_t value) {
        v[at] = value >> 24; v[at + 1] = value >> 16; v[at + 2] = value >> 8; v[at + 3] = value;
    }

    // A guest's envelope (an ALEnvelope at at: attack, decay and release times in µs at 0, 4 and 8, attack and decay
    // volumes at 12 and 13) made to fade as it does in its own game. MP1's and MP2's driver (libaudio, aspMain) ramps
    // a voice's gain exponentially, MP3's (n_audio, n_aspMain) linearly; both square the envelope's volume into that
    // gain. A decay from attack to decay volume (gain from 1 to r, r the volumes' ratio squared) over T loses about
    // 30 dB/s from its start when exponential (a 127 to 4 fade over 2 s, MP1's Rainbow Castle intro roll) but hardly
    // any in its first half second when linear, so a guest song's fading instruments rang out loud. The decay time is
    // shortened to T' where the linear ramp, holding r after it as the other does, carries the exponential's energy:
    // T (1 - r^2) / (2 ln(1/r)) = T' (1 + r + r^2) / 3 + (T - T') r^2. For that roll T' is 0.22 T, and the two curves
    // stay within 1 dB through its first 9 dB (0.3 s).
    void linear_decay(std::vector<uint8_t>& v, uint32_t at) {
        const int32_t decay = (int32_t)get32(v, at + 4);
        const uint8_t attack_volume = v[at + 12], decay_volume = v[at + 13];
        if (decay <= 0 || decay_volume >= attack_volume) return;
        const double r = mp::same_math::pow(std::max<int>(decay_volume, 1) / (double)attack_volume, 2);
        const double energy = (1 - r * r) / (2 * mp::same_math::log(1 / r));
        const double scale = (energy - r * r) / ((1 + r + r * r) / 3 - r * r);
        put32(v, at + 4, (uint32_t)std::max<int64_t>(1, std::llround(decay * scale)));
    }

    // Instrument banks copied out of a bank file (from, in rom) into a new one (out), each object once, 16-aligned,
    // its offsets the new file's, and its samples' (offsets in a wave table) moved by wave_delta.
    struct BankCopy {
        const std::vector<uint8_t>& rom;
        uint32_t from;
        uint32_t wave_delta;
        std::vector<uint8_t>& out;
        bool guest; // its envelopes made to fade as in their own game (linear_decay)
        std::map<uint32_t, uint32_t> done;

        uint32_t r32(uint32_t off) const { return get32(rom, from + off); }
        uint32_t copy(uint32_t off, uint32_t size) {
            const auto it = done.find(off);
            if (it != done.end()) return it->second;
            const uint32_t at = (out.size() + 15) & ~15u;
            out.resize(at + size, 0);
            std::memcpy(out.data() + at, rom.data() + from + off, size);
            done[off] = at;
            return at;
        }
        uint32_t wave(uint32_t off) {
            if (done.count(off)) return done[off];
            const uint32_t at = copy(off, 20);
            put32(out, at, r32(off) + wave_delta);
            const uint8_t type = rom[from + off + 8];
            const uint32_t loop = r32(off + 12);
            if (type == 0) { // ADPCM: its loop and its codebook
                if (loop) put32(out, at + 12, copy(loop, 44));
                if (const uint32_t book = r32(off + 16)) put32(out, at + 16, copy(book, 8 + r32(book) * r32(book + 4) * 16));
            } else if (loop) { // raw
                put32(out, at + 12, copy(loop, 12));
            }
            return at;
        }
        uint32_t sound(uint32_t off) {
            if (done.count(off)) return done[off];
            const uint32_t at = copy(off, 16);
            if (const uint32_t env = r32(off)) {
                const bool again = done.count(env) != 0;
                put32(out, at, copy(env, 16));
                if (guest && !again) linear_decay(out, done[env]);
            }
            if (const uint32_t keymap = r32(off + 4)) put32(out, at + 4, copy(keymap, 8));
            if (const uint32_t w = r32(off + 8)) put32(out, at + 8, wave(w));
            return at;
        }
        uint32_t instrument(uint32_t off) {
            if (done.count(off)) return done[off];
            const uint32_t n = (uint16_t)(r32(off + 12) & 0xFFFF);
            const uint32_t at = copy(off, 16 + 4 * n);
            for (uint32_t i = 0; i < n; i++) {
                if (const uint32_t s = r32(off + 16 + 4 * i)) put32(out, at + 16 + 4 * i, sound(s));
            }
            return at;
        }
        uint32_t bank(uint32_t off) {
            const uint32_t n = r32(off) >> 16;
            const uint32_t at = copy(off, 12 + 4 * n);
            if (const uint32_t percussion = r32(off + 8)) put32(out, at + 8, instrument(percussion));
            for (uint32_t i = 0; i < n; i++) {
                if (const uint32_t inst = r32(off + 12 + 4 * i)) put32(out, at + 12 + 4 * i, instrument(inst));
            }
            return at;
        }
    };

    // A guest's songs, each as MP3's table has it: its first 8 bytes (its volume at 1, its instrument bank at 2, its bank
    // file at 3), its MIDI's place in the merged ROM and its size; and the bank file and wave table they play with.
    // MP2's are its music bank's (MBF0, laid out as MP3's). MP1's are its song file's (S2, at MP1_S2): "S2", the song
    // count, each song's MIDI's offset and size (from the file's start), then a 16-byte record each: its instrument
    // bank, its volume, and the offsets of the bank file and wave table it plays with. Its MIDIs are libaudio's
    // compressed ones and its bank file an ALBankFile, as MP3's; its song records leave out MP3's 7 at 4, which every
    // MP3 song has. MP1 has a second song file, at MP1_S2_2, with a bank file and wave table of its own: its title's
    // and mode select's songs and a few more, which only the castle's Sound Room and its party's end play here
    // (GuestMusic's G_MP1_2).
    constexpr uint32_t MP1_S2 = 0x015396A0, MP1_S2_2 = 0x01778BC0;
    struct GuestMusic {
        uint32_t b1 = 0, tbl = 0, count = 0; // b1 0: none
        struct Song { uint8_t head[8]; uint32_t midi, size; };
        std::vector<Song> songs;
    };

    GuestMusic guest_music(const std::vector<uint8_t>& rom, int from) {
        GuestMusic m;
        const Guest& guest = guests[from == G_MP2 ? G_MP2 : G_MP1];
        if (guest.rom.empty()) return m;
        const uint32_t at = guest.base + (from == G_MP2 ? MP2_MBF0 : from == G_MP1 ? MP1_S2 : MP1_S2_2);
        if (from == G_MP2) {
            if (get32(rom, at) != 0x4D424630) return m; // "MBF0"
            const uint32_t count = get32(rom, at + 4), files = at + 0x40 + 16 * count;
            for (uint32_t i = 0; i < count; i++) {
                const uint32_t e = at + 0x40 + 16 * i;
                if (rom[e + 3] != 0) return m; // one bank file, as MP3's
                GuestMusic::Song s;
                std::memcpy(s.head, rom.data() + e, 8);
                s.midi = at + get32(rom, e + 8);
                s.size = get32(rom, e + 12);
                m.songs.push_back(s);
            }
            m.b1 = at + get32(rom, files);
            m.tbl = at + get32(rom, files + 8);
        } else {
            if (rom[at] != 'S' || rom[at + 1] != '2') return m;
            const uint32_t count = (rom[at + 2] << 8) | rom[at + 3], records = at + 4 + 8 * count;
            for (uint32_t i = 0; i < count; i++) {
                const uint32_t r = records + 16 * i;
                const uint32_t b1 = at + get32(rom, r + 4), tbl = at + get32(rom, r + 12);
                if (i == 0) { m.b1 = b1; m.tbl = tbl; }
                if (b1 != m.b1 || tbl != m.tbl) { m.b1 = 0; return m; } // one bank file, as MP3's
                GuestMusic::Song s{ { 0, rom[r + 1], rom[r], 0, 7, 0, 0, 0 }, at + get32(rom, at + 4 + 8 * i),
                    get32(rom, at + 8 + 8 * i) };
                m.songs.push_back(s);
            }
        }
        if ((get32(rom, m.b1) >> 16) != 0x4231) m.b1 = 0; // "B1"
        return m;
    }

    void merge_music(std::vector<uint8_t>& rom) {
        for (auto& song : guest_songs) song = -1;
        for (auto& song : guest_event_songs) song = -1;
        for (auto& song : guest_end_songs) song = -1;
        for (auto& song : guest_star_songs) song = -1;
        for (int game = 1; game <= 2; game++) music_room::set(music_room::SONGS, game, {});
        if (guests[G_MP2].rom.empty() && guests[G_MP1].rom.empty()) return;
        const uint32_t host = MP3_MBF0;
        if (get32(rom, host) != 0x4D424630) { // "MBF0"
            fprintf(stderr, "[combined] boards: no music bank where MP3's should be, MP3's songs alone\n");
            return;
        }
        const GuestMusic music[MUSICS] = { guest_music(rom, G_MP2), guest_music(rom, G_MP1), guest_music(rom, G_MP1_2) };
        for (int g = 0; g < 2; g++) {
            if (!guests[g].rom.empty() && music[g].b1 == 0) {
                fprintf(stderr, "[combined] boards: no music where %s's should be, its boards play MP3's song\n", guests[g].name);
            }
        }
        const uint32_t host_count = get32(rom, host + 4);
        auto entry = [&](uint32_t bank, uint32_t i) { return bank + 0x40 + 16 * i; };
        for (uint32_t i = 0; i < host_count; i++) if (rom[entry(host, i) + 3] != 0) return; // one bank file, as MP2's
        const uint32_t host_files = entry(host, host_count);
        const uint32_t host_b1 = host + get32(rom, host_files), host_tbl = host + get32(rom, host_files + 8);
        const uint32_t host_b1_size = get32(rom, host_files + 4), host_tbl_size = get32(rom, host_files + 12);

        // The songs added, each board's once, and the guests' instrument banks they play with (game, bank).
        std::vector<std::pair<int, uint32_t>> songs, banks;
        auto add = [&](int game, uint32_t which) -> int16_t {
            const GuestMusic& m = music[game];
            const std::pair<int, uint32_t> song{ game, which };
            if (m.b1 == 0 || song.second >= m.songs.size()) return -1;
            auto at = std::find(songs.begin(), songs.end(), song);
            if (at == songs.end()) at = songs.insert(songs.end(), song);
            const std::pair<int, uint32_t> bank{ song.first, m.songs[song.second].head[2] };
            if (std::find(banks.begin(), banks.end(), bank) == banks.end()) banks.push_back(bank);
            return (int16_t)(host_count + (at - songs.begin()));
        };
        for (int i = 0; i < board_count; i++) guest_songs[i] = add(boards[i].game, boards[i].music);
        for (size_t i = 0; i < std::size(end_songs); i++) guest_end_songs[i] = add(end_songs[i].music, end_songs[i].song);
        for (int i = 0; i < board_count; i++) {
            const bool eternal_star = std::strcmp(boards[i].name, "mp1-eternal-star") == 0;
            guest_star_songs[i] = add(boards[i].game, eternal_star ? eternal_star_song : star_songs[boards[i].game]);
        }
        for (const EventSong& e : event_songs) {
            for (int i = 0; i < board_count; i++) {
                if (std::strcmp(boards[i].name, e.board) == 0) guest_event_songs[i] = add(boards[i].game, e.song);
            }
        }
        // And the castle's Sound Room's (src/music_room.cpp): a game's pages with every song of its list, or none.
        std::vector<int16_t> room[3];
        for (int game = 1; game <= 2; game++) {
            for (const uint16_t song : music_room::list(music_room::SONGS, game)) {
                const int from = game == 2 ? G_MP2 : song & music_room::FILE_2 ? G_MP1_2 : G_MP1;
                room[game].push_back(add(from, song & 0xFF));
            }
            if (std::find(room[game].begin(), room[game].end(), -1) != room[game].end()) room[game].clear();
        }
        if (songs.empty()) return;

        // The new bank file: MP3's banks, then the guests', past the end of the cartridge space.
        const uint32_t host_banks = get32(rom, host_b1) & 0xFFFF;
        if (host_banks + banks.size() > 0x100) { // a song names its bank in a byte
            fprintf(stderr, "[combined] boards: %zu instrument banks with the guests', too many, MP3's songs alone\n",
                host_banks + banks.size());
            for (auto& song : guest_songs) song = -1;
            for (auto& song : guest_event_songs) song = -1;
            for (auto& song : guest_end_songs) song = -1;
            for (auto& song : guest_star_songs) song = -1;
            return;
        }
        std::vector<uint8_t> b1(4 + 4 * (host_banks + banks.size()), 0);
        put32(b1, 0, 0x42310000 | (uint32_t)(host_banks + banks.size()));
        BankCopy host_copy{ rom, host_b1, 0, b1, false, {} };
        for (uint32_t i = 0; i < host_banks; i++) put32(b1, 4 + 4 * i, host_copy.bank(get32(rom, host_b1 + 4 + 4 * i)));
        BankCopy guest_copy[MUSICS] = { { rom, music[0].b1, music[0].tbl - host_tbl, b1, true, {} },
                                        { rom, music[1].b1, music[1].tbl - host_tbl, b1, true, {} },
                                        { rom, music[2].b1, music[2].tbl - host_tbl, b1, true, {} } };
        for (size_t i = 0; i < banks.size(); i++) {
            const auto [game, bank] = banks[i];
            put32(b1, 4 + 4 * (host_banks + i), guest_copy[game].bank(get32(rom, music[game].b1 + 4 + 4 * bank)));
        }

        // The table, longer by the songs added: MP3's MIDIs it would cover go past the end too.
        const uint32_t count = host_count + songs.size();
        const uint32_t old_end = host_files + 16, new_end = entry(host, count) + 16;
        uint32_t past = (rom.size() + 15) & ~15u;
        std::vector<uint8_t> table(new_end - host, 0);
        std::memcpy(table.data(), rom.data() + host, 0x40 + 16 * host_count);
        put32(table, 4, count);
        std::vector<std::pair<uint32_t, std::vector<uint8_t>>> moved;
        std::map<uint32_t, uint32_t> moved_to; // a MIDI several songs share (MP3's silent one: 47) moved once
        for (uint32_t i = 0; i < host_count; i++) {
            const uint32_t at = 0x40 + 16 * i, midi = get32(table, at + 8), size = get32(table, at + 12);
            if (midi == 0 || host + midi >= new_end || host + midi + size <= old_end) continue;
            if (!moved_to.count(midi)) {
                moved_to[midi] = past;
                moved.emplace_back(past, std::vector<uint8_t>(rom.begin() + host + midi, rom.begin() + host + midi + size));
                past = (past + size + 15) & ~15u;
            }
            put32(table, at + 8, moved_to[midi] - host);
        }
        for (size_t i = 0; i < songs.size(); i++) {
            const uint32_t at = 0x40 + 16 * (host_count + i);
            const GuestMusic::Song& song = music[songs[i].first].songs[songs[i].second];
            std::memcpy(table.data() + at, song.head, 8);
            const std::pair<int, uint32_t> bank{ songs[i].first, song.head[2] };
            table[at + 2] = (uint8_t)(host_banks + (std::find(banks.begin(), banks.end(), bank) - banks.begin()));
            put32(table, at + 8, song.midi - host);
            put32(table, at + 12, song.size);
        }
        const uint32_t b1_at = past;
        put32(table, new_end - host - 16, b1_at - host);
        put32(table, new_end - host - 12, b1.size());
        put32(table, new_end - host - 8, host_tbl - host);
        put32(table, new_end - host - 4, host_tbl_size);
        if (host_tbl < new_end || host_b1 < new_end) {
            fprintf(stderr, "[combined] boards: MP3's music bank isn't laid out as expected, MP3's songs alone\n");
            for (auto& song : guest_songs) song = -1;
            for (auto& song : guest_event_songs) song = -1;
            for (auto& song : guest_end_songs) song = -1;
            for (auto& song : guest_star_songs) song = -1;
            return;
        }

        rom.resize(b1_at + b1.size(), 0);
        for (const auto& [at, midi] : moved) std::memcpy(rom.data() + at, midi.data(), midi.size());
        std::memcpy(rom.data() + b1_at, b1.data(), b1.size());
        std::memcpy(rom.data() + host, table.data(), table.size());
        for (int game = 1; game <= 2; game++) music_room::set(music_room::SONGS, game, std::move(room[game]));
        fprintf(stderr, "[combined] boards: MP3's music with %zu of the guests' songs (%zu instrument banks, %zu MIDIs moved): "
            "a bank file of %zu bytes (MP3's %u)\n", songs.size(), banks.size(), moved.size(), b1.size(), host_b1_size);
    }

    // The sound effects. MP3's driver plays an effect from one bank (SBF0, at MP3_SBF0), which both games' is laid out
    // as: "SBF0", the effect count, and at 0x40 where its sections are (offsets from the bank's start). Its sounds
    // section starts with a 16-byte entry per sound (its envelope's and wave's offsets in the section, at 0 and 8),
    // then their records (libaudio's ALEnvelope, ALWaveTable, ALADPCMloop and ALADPCMBook); a wave's samples are at its
    // offset in the bank's wave section, in ROM, read as they play. Its effects section starts with an offset per
    // effect, then their records (a count of layers at 0 and, from 8, each layer's 8 bytes: a word and its script's
    // offset at 4) and scripts, bytecode whose 0x92 and 0x93 name a sound, 0xA3 a pitch curve of the bank's, and 0x83
    // and 0x84 jump and call (relative to the instruction). Both sections are read into MP3's audio heap when it boots,
    // after this. The merge was made when MP3's heap had little room left (0x2BD0 bytes of 0x80000), far from enough
    // for all of MP2's; mp3-patches/boards.c now gives the heap 1 MB, about 135 KB of it free with every merge in.
    // Still only the effects the guest boards' events and the castle's Sound Room play are made MP3's here: both
    // sections are remade past the end of the cartridge space with them after MP3's, MP2's (guest_sounds, each with
    // only the script it runs and the sounds those name, its waves read from MP2's wave section) and then MP1's
    // (mp1_sounds, MP1's FX IDs made MP3's effects by mp1_effects, their waves read from MP1's ROM). An event plays guest_sounds[i] as MP3's effect sfx_base
    // + i and mp1_sounds[i] as mp1_sfx_base + i (combined_board_sound).
    constexpr uint32_t MP3_SBF0 = 0x01A56870, MP2_SBF0 = 0x0190A090;
    // What the sections may grow by: more than twice the 0xD893 bytes both games' lists take, and still less than the
    // heap has free with every merge in.
    constexpr uint32_t SFX_ROOM = 0x20000;
    constexpr uint16_t board_sounds[] = {
        0x0C, 0x0D, // Western Land: the direction block's forward and back
        0x120, 0xE6, 0xEB, // an MP2 board's voices: Toad's "Whoa!", the Koopa bank's and shop's, Boo's (boards.c's guest_voices)
        0x11E, 0x332, 0x36C, // Toad's greeting (a Star he can sell; the fake's offer), Bowser's word on the fake, its smoke
        0x36D, 0x36E, 0x3AA, 0x3AB, 0x3AD, // Pirate Land: a Thwomp comes and goes, a cannon fires and hits, Sushi's splash
        // Space Land: the countdown ticks and runs out; Bowser holds his fire, fires, laughs; the beam charges and
        // fires; the police car's siren, the Snifit's chase
        0x3BF, 0x3CB, 0x125, 0x123, 0x122, 0x3C0, 0x3C1, 0x3BA, 0x3B9,
        // Mystery Land: a ? space's warp, the UFO's beam
        0x3EE, 0x3F4,
        0x408, 0x404, // Bowser Land: a pipe's jump in and out, an office's sign turning
        0x363, // Bowser Land: Baby Bowser's word as he starts the Star's show (boards.c's mp2_guides)
        0x3EF, // Mystery Land: the UFO stopping over the player
        // Horror Land: daybreak and nightfall, a Whomp's voice, Mr. I appearing, lifting off and going, the Darkness
        // Lamp lit, the ghosts' dance
        0x3D1, 0x3D2, 0xEA, 0x3D3, 0x3E1, 0x3DD, 0x379, 0x3E2,
        0x399, // Western Land: the engine's puff of smoke
        0x40F, 0x409, // Bowser Land: the parade's fanfare and its title's fireworks
        // The players' voices on every MP2 board, each line in MP2's six characters' voices (boards.c's guest_voice):
        // "Oh no!", the hurt cry, the cheer, and the jump
        0x0FC, 0x0FD, 0x0FE, 0x0FF, 0x100, 0x101, 0x111, 0x112, 0x113, 0x114, 0x115, 0x116,
        0x103, 0x104, 0x105, 0x106, 0x107, 0x108, 0x042, 0x043, 0x044, 0x045, 0x046, 0x047,
    };
    // A game's effects the merge takes: the boards' (from), then those of the castle's Sound Room's list
    // (src/music_room.cpp) that aren't among them.
    template <size_t N> std::vector<uint16_t> with_room(const uint16_t (&from)[N], int game) {
        std::vector<uint16_t> all(from, from + N);
        for (const uint16_t x : music_room::list(music_room::SOUNDS, game)) {
            if (std::find(all.begin(), all.end(), x) == all.end()) all.push_back(x);
        }
        return all;
    }
    std::vector<uint16_t> guest_sounds; // with_room's, made as merge_sfx starts
    int sfx_base = -1; // MP3's effect of guest_sounds[0], -1 without

    // The length of a script instruction's operands, by its opcode (the byte with its top bit set; without it, a
    // MIDI-style delay follows the byte first), -1 for none known. Read from the driver's jump table at 0x800A67E0.
    int sfx_operands(uint8_t op) {
        switch (op) {
        case 0x80: case 0x81: case 0x91: case 0xA5: case 0xC1: case 0xC3: case 0xC5: return 0;
        case 0x94: case 0x95: case 0x96: case 0x97: case 0x9B: case 0xB0: case 0xB1: case 0xD0: case 0xD8: case 0xD9:
        case 0xDA: return 1;
        case 0x90: case 0x92: case 0x93: case 0x99: case 0x9A: case 0xA1: case 0xA4: case 0xB5: return 2;
        case 0x82: case 0xA3: case 0xC0: case 0xC2: case 0xD1: case 0xD2: return 3;
        case 0x83: case 0x84: case 0xA0: case 0xB2: case 0xB3: case 0xB4: return 4;
        case 0xA2: case 0xC4: return 5;
        default: return -1;
        }
    }

    // MP1's sound effects (its FX IDs) the MP1 boards' events play (boards.c's mp1_sound), made MP3's effects by
    // mp1_effects with the Sound Room's after them: mp1_sounds[i] is MP3's effect mp1_sfx_base + i.
    constexpr uint16_t mp1_board_sounds[] = {
        0x432, // every MP1 board: the on-board Koopa's voice
        0x465, 0x6D, 0x44, // the Star's show: Toad's voice, the Star coming out, and it going down
        0x45F, 0x460, 0x461, 0x462, 0x463, 0x464, // a player's hurt cry, Mario's to DK's (boards.c's mp1_cry)
        0x7D, 0x7E, // the Plus and Minus Blocks appearing, on any board (boards.c's mp1_block_sound)
        // a Mushroom space without items (boards.c's mp1_mushroom_event): the Mushroom, the Poisonous one, a player's
        // cheer and moan, Mario's to DK's
        0xFF, 0x100, 0x451, 0x452, 0x453, 0x454, 0x455, 0x456, 0x44A, 0x44B, 0x44C, 0x44D, 0x44E, 0x44F,
        // DK's Jungle Adventure: a Whomp's voice; the boulder rolling (a loop), and its bound; a gate moving (a loop)
        // and stopping
        0x8F, 0x8B, 0x8D, 0x92, 0x93,
        // Wario's Battle Canyon: a cannon's word, the player's jump in, the drop, the barrel's clunk, the shot and the
        // flight; the target hopping and stopping; the Fly Guy carrying a player off
        0xCB, 0xC4, 0xC5, 0xC2, 0xBE, 0xC6, 0xC1, 0xC8, 0xCF,
        // Luigi's Engine Room: the doors moving and stopping, a door switch's word, the pipe, the steam
        0xD5, 0xD6, 0xDA, 0xD4, 0xDF,
        0xE5, // Mario's Rainbow Castle: Lakitu's ride down
        0xE8, 0xEE, 0xEB, 0xEC, 0xED, // Bowser's Magma Mountain: the eruption, Bowser's voice, the rocks (three)
        0x4D, 0x47, 0xF0, // Eternal Star: Bowser's laugh, a warp's smoke, its Star show's Baby Bowser
    };
    std::vector<uint16_t> mp1_sounds; // with_room's, made as merge_sfx starts
    int mp1_sfx_base = -1; // MP3's effect of mp1_sounds[0], -1 without

    // MP1's effects are no SBF0 bank: its driver plays an FX ID from its FX table ('T3' at FX, 8 bytes an ID), whose
    // entry names a sound (an ALSound in its blob, read as the descriptor after the table says: DESC's words are
    // offsets from FX, the blob at 4, the wave section at 12, the scripts at 20, a byte of reverb an ID at 28) and the
    // rate it plays at (6), and either its pan and volume (bytes 0 and 1) or, with byte 0's top bit, a script, which
    // changes that voice frame by frame and can start other IDs as voices of their own (func_8000DF98, its
    // interpreter func_8000F844). So each effect is run here as MP1's driver runs it, every voice made an MP3 layer
    // that plays it the same way (its sound with MP3's 0x93 and 0xB5 at MP1's rate, its pan, volume, reverb and
    // pitch, and what its script does to them when it does), to be laid out as MP3's effects (merge_sfx).
    namespace mp1_effects {
        constexpr uint32_t FX = 0x01832AE0, COUNT = 0x4AE, DESC = FX + 8 + 8 * COUNT;
        constexpr uint8_t JUMP = 0; // a jump back to the instruction to, forever (MP3's 0x83)

        // An instruction of an MP3 script: its opcode, operands and the frames it waits after them; a JUMP's, the
        // instruction it goes back to.
        struct Op {
            uint8_t op, n, arg[2];
            uint32_t wait;
            size_t to = 0;
            bool operator==(const Op& o) const {
                return op == o.op && n == o.n && arg[0] == o.arg[0] && arg[1] == o.arg[1] && wait == o.wait;
            }
        };
        using Layer = std::vector<Op>;

        // MP1's script instruction: its opcode, a big-endian halfword of frames it waits after it, and its operands,
        // their length by the opcode (its interpreter's jump table at 0x800CA608), -1 for none known.
        int operands(uint8_t op) {
            switch (op) {
            case 0x80: case 0x81: case 0x82: case 0xA6: return 0;
            case 0x90: case 0x91: case 0x98: case 0x99: case 0xA2: case 0xA8: return 1;
            case 0x83: case 0x85: case 0x89: case 0xA0: case 0xA1: case 0xA5: return 2;
            case 0x84: case 0x88: case 0x9A: return 3;
            case 0xA3: case 0xA4: return 5;
            default: return -1;
            }
        }

        // MP1's ROM where the image has it (guests[G_MP1].base), its reads 0 past the end, which bad tells.
        struct Mp1 {
            const std::vector<uint8_t>& rom;
            uint32_t base, scripts = 0, table = 0, curves = 0, extra = 0, blob = 0, waves = 0;
            mutable bool bad = false;
            uint8_t b(uint32_t at) const {
                if ((uint64_t)base + at >= rom.size()) { bad = true; return 0; }
                return rom[base + at];
            }
            uint16_t h(uint32_t at) const { return (uint16_t)((b(at) << 8) | b(at + 1)); }
            uint32_t w(uint32_t at) const { return ((uint32_t)h(at) << 16) | h(at + 2); }
        };

        // Runs effect fx as MP1's driver would, its voice from frame t0 to frame cap (-1: no end set) as its parent's
        // end stops it (MP1's 0x80 stops the voices its script started, 0x81 leaves them), into layers, one per
        // voice, and the sounds they play into sounds (MP1's number: the rate it is first played at). False when it
        // isn't as expected.
        bool run(const Mp1& m, uint16_t fx, int64_t t0, int64_t cap, std::vector<Layer>& layers,
                 std::map<uint16_t, uint16_t>& sounds) {
            if (fx >= COUNT || layers.size() >= 8) return false;
            const uint32_t e = FX + 4 + 8 * fx;
            const uint16_t sound = m.h(e + 4) & 0x1FFF, rate = m.h(e + 6);
            const bool scripted = m.b(e) & 0x80;
            sounds.emplace(sound, rate);
            Layer ops;
            auto put = [&](uint8_t op, uint8_t n, uint16_t arg) {
                ops.push_back(Op{ op, n, { (uint8_t)(n == 2 ? arg >> 8 : arg), (uint8_t)arg }, 0 });
                if (n < 2) ops.back().arg[1] = 0;
                if (n < 1) ops.back().arg[0] = 0;
            };
            if (t0 > 0) {
                put(0x81, 0, 0);
                ops.back().wait = (uint32_t)t0;
            }
            put(0x93, 2, sound); // made MP3's number by merge_sfx
            put(0xB5, 2, rate);
            put(0x99, 2, 0);
            put(0x96, 1, scripted ? 0x40 : m.b(e) & 0x7F);
            put(0x9B, 1, m.b(m.extra + 8 * fx));
            put(0x94, 1, scripted ? 0x7F : m.b(e + 1) & 0x7F);
            int64_t t = t0, stopped = -1;
            int16_t pitch = 0; // cents, as both drivers have it: the script's (MP1's 0xA0 and 0xA1)
            int16_t sounding = 0; // what the MP3 voice has
            bool on = false;
            // MP1's pitch curve (its 0xA4, func_80010148 at 0x80010558): steps of a table, one a frame, added to the
            // script's pitch, after a delay. A step is a count and a change (times the scale, 0xA5): a count below 0
            // adds the change each frame for that many, one above 0 holds the base plus the change for that many, -128
            // holds the sum forever, and 0 starts the table again.
            struct {
                bool on = false;
                uint32_t start = 0, at = 0;
                int16_t delay = 0, base = 0, count = 0, change = 0, sum = 0;
                float scale = 1;
            } curve;
            int16_t bent = 0; // the curve's part of the pitch this frame
            auto bend = [&] {
                if (!curve.on) return;
                if (curve.delay != 0) {
                    curve.delay--;
                    bent = 0;
                    return;
                }
                if (curve.count == 0) {
                    if (m.b(curve.at) == 0) curve.at = curve.start;
                    curve.count = (int8_t)m.b(curve.at);
                    curve.change = (int16_t)((float)(int16_t)m.h(curve.at + 1) * curve.scale);
                    curve.at += 3;
                }
                if (curve.count == -128) {
                } else if (curve.count > 0) {
                    curve.count--;
                    curve.sum = curve.change;
                } else {
                    curve.count++;
                    curve.sum = (int16_t)(curve.sum + curve.change);
                }
                bent = (int16_t)(curve.base + curve.sum);
            };
            // The voice made to sound at the script's pitch and the curve's, no higher than 1200 cents (MP1's cap):
            // its note started when the script first waits, with what it set before, a change of pitch after it.
            auto voice = [&] {
                const int16_t v = (int16_t)std::min(pitch + bent, 1200);
                if (!on) put(0x90, 2, (uint16_t)v);
                else if (v != sounding) put(0x9A, 2, (uint16_t)(v - sounding));
                on = true;
                sounding = v;
            };
            auto note = [&] {
                if (!on) voice();
            };
            // d frames on: with a curve, one at a time, each with its pitch.
            auto wait = [&](int64_t d) {
                if (d <= 0) return;
                if (cap >= 0 && t + d > cap) d = cap - t;
                if (!curve.on || d <= 0) {
                    voice();
                    ops.back().wait += (uint32_t)std::max<int64_t>(d, 0);
                    t += std::max<int64_t>(d, 0);
                    return;
                }
                for (int64_t i = 0; i < d; i++) {
                    bend();
                    voice();
                    ops.back().wait++;
                    t++;
                }
            };
            auto end = [&](bool stop) {
                voice();
                if (stop) put(0x91, 0, 0);
                put(0x80, 0, 0);
                if (stop) stopped = t;
            };
            std::vector<std::pair<int64_t, uint16_t>> started;
            if (!scripted) {
                if (cap >= 0) {
                    wait(cap - t);
                    end(true);
                } else {
                    end(false);
                }
            } else {
                const uint16_t k = (uint16_t)(((m.b(e) & 0x7F) << 8) | m.b(e + 1));
                uint32_t p = m.scripts + m.h(m.table + 2 * k);
                uint8_t loop = 0;
                for (int steps = 0;; steps++) {
                    if ((cap >= 0 && t >= cap) || steps > 5000 || m.bad) {
                        end(true);
                        break;
                    }
                    const uint8_t op = m.b(p);
                    const uint16_t delay = m.h(p + 1);
                    const int n = operands(op);
                    if (n < 0) return false;
                    const uint32_t a = p + 3;
                    uint32_t next = a + n;
                    bool done = false;
                    switch (op) {
                    case 0x98: put(0x96, 1, m.b(a)); break; // pan
                    case 0x99: put(0x97, 1, m.b(a)); break; // pan, by
                    case 0x90: put(0x94, 1, m.b(a)); break; // volume
                    case 0x91: put(0x95, 1, m.b(a)); break; // volume, by
                    case 0xA8: put(0x9B, 1, m.b(a)); break; // reverb
                    case 0xA0: pitch = (int16_t)m.h(a); break; // pitch, made the voice's as it waits (voice)
                    case 0xA1: pitch = (int16_t)(pitch + (int16_t)m.h(a)); break; // pitch, by
                    case 0xA4: // a pitch curve: its table, the delay, the base
                        curve.on = true;
                        curve.start = curve.at = m.curves + m.h(m.curves + 2 * m.b(a));
                        curve.delay = (int16_t)m.h(a + 1);
                        curve.base = (int16_t)m.h(a + 3);
                        curve.count = curve.sum = 0;
                        break;
                    case 0xA5: curve.scale = (float)(int16_t)m.h(a) / 100.0f; break; // the curve's scale, in percent
                    case 0xA6: curve.on = false, bent = 0; break; // the curve stopped
                    case 0x83: started.emplace_back(t, m.h(a)); break; // another ID, a voice of its own
                    case 0x84: // a loop: its count once more, back by the offset (as MP3's 0x82)
                        if (loop == 1) {
                            loop = 0;
                        } else if (loop != 0) {
                            loop--;
                            next = p + (int16_t)m.h(a + 1);
                        } else if (m.b(a) != 0) {
                            loop = m.b(a);
                            next = p + (int16_t)m.h(a + 1);
                        }
                        break;
                    case 0x85: // a jump: back to waits, to hold the voice until the game stops it
                        if (cap < 0) {
                            int64_t held = 0;
                            for (uint32_t q = p + (int16_t)m.h(a); q < p; q += 3) {
                                if (m.b(q) != 0x82) return false;
                                held += m.h(q + 1);
                            }
                            if (held <= 0) return false;
                            wait(delay);
                            note();
                            if (!curve.on) {
                                put(0x81, 0, 0);
                                ops.back().wait = (uint32_t)held;
                                put(JUMP, 0, 0);
                                ops.back().to = ops.size() - 2;
                                done = true;
                                break;
                            }
                            // Held under a curve: its frames played until it comes back to a frame it was at, and
                            // the frames since then looped, each its own instruction (a pitch change or none).
                            std::map<std::tuple<uint32_t, int16_t, int16_t, int16_t, int16_t>, size_t> seen;
                            for (int frames = 0;; frames++) {
                                const auto at = std::make_tuple(curve.at, curve.delay, curve.count, curve.sum, sounding);
                                if (auto s = seen.find(at); s != seen.end()) {
                                    put(JUMP, 0, 0);
                                    ops.back().to = s->second;
                                    break;
                                }
                                if (frames > 4096) return false;
                                seen.emplace(at, ops.size());
                                bend();
                                const int16_t was = sounding;
                                voice();
                                if (sounding == was) put(0x81, 0, 0);
                                ops.back().wait = 1;
                            }
                            done = true;
                        } else {
                            next = p + (int16_t)m.h(a);
                        }
                        break;
                    case 0x80: wait(delay); end(true); done = true; break;
                    case 0x81: wait(delay); end(false); done = true; break;
                    // 0x82 waits; the rest (0x88, 0x89, 0x9A, 0xA2, 0xA3) sway a voice's pitch or volume in other ways,
                    // left out: of the effects merged, only Magma Mountain's eruption has any (0xE9's 0x88 and 0xA2)
                    default: break;
                    }
                    if (done) break;
                    wait(delay);
                    p = next;
                }
            }
            if (m.bad) return false;
            layers.push_back(std::move(ops));
            for (const auto& [at, id] : started) {
                const int64_t until = stopped >= 0 && (cap < 0 || stopped < cap) ? stopped : cap;
                if (until >= 0 && at >= until) continue;
                if (!run(m, id, at, until, layers, sounds)) return false;
            }
            return true;
        }

        size_t size(const Op& o) {
            size_t n = 1 + o.n;
            for (uint32_t w = o.wait; w != 0; w >>= 7) n++;
            return n;
        }
        // An instruction: with a wait, its opcode without the top bit, then the wait, MIDI-style, then its operands.
        void put(std::vector<uint8_t>& out, const Op& o) {
            if (o.wait == 0) {
                out.push_back(o.op);
            } else {
                out.push_back(o.op & 0x7F);
                uint8_t v[5];
                int k = 0;
                for (uint32_t w = o.wait; w != 0; w >>= 7) v[k++] = w & 0x7F;
                while (k--) out.push_back(v[k] | (k ? 0x80 : 0));
            }
            out.insert(out.end(), o.arg, o.arg + o.n);
        }
        // A layer's script, a run of the same instructions again (MP1's loops, run out) made a loop of MP3's (0x82: a
        // count once more, back by the offset), the longest saving. What a JUMP goes back over is left as it is.
        std::vector<uint8_t> script(const Layer& ops) {
            std::vector<uint8_t> out;
            size_t held = ops.size();
            for (const Op& o : ops) {
                if (o.op == JUMP) held = std::min(held, o.to);
            }
            std::vector<size_t> at(ops.size());
            auto fixed = [&](size_t j) { return j >= held; };
            for (size_t i = 0; i < ops.size();) {
                at[i] = out.size();
                if (ops[i].op == JUMP) {
                    out.push_back(0x83);
                    const uint32_t back = (uint32_t)((int32_t)at[ops[i].to] - (int32_t)at[i]);
                    for (int s = 24; s >= 0; s -= 8) out.push_back((uint8_t)(back >> s));
                    i++;
                    continue;
                }
                size_t best_p = 0, best_k = 0, best_bytes = 0;
                long best_save = 0;
                for (size_t p = 1; p <= 6 && i + p <= ops.size(); p++) {
                    bool ok = true;
                    for (size_t j = i; j < i + p; j++) ok = ok && !fixed(j);
                    if (!ok) break;
                    size_t k = 1;
                    while (i + (k + 1) * p <= ops.size() && std::equal(ops.begin() + i, ops.begin() + i + p, ops.begin() + i + k * p)) {
                        bool free = true;
                        for (size_t j = i + k * p; j < i + (k + 1) * p; j++) free = free && !fixed(j);
                        if (!free) break;
                        k++;
                    }
                    size_t bytes = 0;
                    for (size_t j = i; j < i + p; j++) bytes += size(ops[j]);
                    const long save = (long)((k - 1) * bytes) - 4;
                    if (k > 1 && save > best_save) {
                        best_p = p, best_k = k, best_bytes = bytes, best_save = save;
                    }
                }
                if (best_p == 0) {
                    put(out, ops[i++]);
                    continue;
                }
                const size_t k = std::min<size_t>(best_k, 256);
                for (size_t j = i; j < i + best_p; j++) put(out, ops[j]);
                const uint16_t back = (uint16_t)-(int16_t)best_bytes;
                out.insert(out.end(), { 0x82, (uint8_t)(k - 1), (uint8_t)(back >> 8), (uint8_t)back });
                i += best_p * k;
            }
            return out;
        }
    }

    void merge_sfx(std::vector<uint8_t>& rom) {
        sfx_base = mp1_sfx_base = -1;
        guest_sounds = with_room(board_sounds, 2);
        mp1_sounds = with_room(mp1_board_sounds, 1);
        const int guest_sound_count = (int)guest_sounds.size(), mp1_sound_count = (int)mp1_sounds.size();
        for (int game = 1; game <= 2; game++) music_room::set(music_room::SOUNDS, game, {});
        const uint32_t host = MP3_SBF0, guest = guests[G_MP2].base + MP2_SBF0;
        if (get32(rom, host) != 0x53424630) { // "SBF0"
            fprintf(stderr, "[combined] boards: no sound bank where MP3's should be, MP3's sound effects alone\n");
            return;
        }
        struct Bank {
            uint32_t sounds, sound_at, sound_size, wave_at, effects, fx_at, fx_size, curves, curve_at;
        };
        auto read = [&](uint32_t at) {
            auto d = [&](int i) { return get32(rom, at + 0x40 + 4 * i); };
            return Bank{ d(1), at + d(2), d(3), at + d(5), d(7), at + d(8), d(9), d(10), at + d(11) };
        };
        const Bank h = read(host);

        // A bank's pitch curve (0xA3 plays one by number, from the table at curve_at): steps of a count and a
        // halfword's change, up to and with the count that starts it again (0) or holds it (0x80).
        auto pitch_curve = [&](const Bank& b, uint32_t i) {
            std::vector<uint8_t> steps;
            if (i >= b.curves) return steps;
            for (uint32_t at = b.curve_at + get32(rom, b.curve_at + 4 * i); at + 3 <= rom.size() && steps.size() < 0x300; at += 3) {
                steps.push_back(rom[at]);
                if (rom[at] == 0 || rom[at] == 0x80) return steps;
                steps.insert(steps.end(), { rom[at + 1], rom[at + 2] });
            }
            return std::vector<uint8_t>{};
        };

        // MP2's: the instructions its effects run (by their offset in its effects section, with their length), the
        // sounds those name, each its new number, and the pitch curves, each the number of the same curve in MP3's
        // bank, whose table stays the one in use. (Yoshi's cries are a 0.1 s wave under MP2's curve 2, MP3's 6: with
        // the number left as it was they went by MP3's 2, an arpeggio of 4 and 2 semitones up.)
        Bank g{};
        std::map<uint8_t, uint8_t> curves;
        std::map<uint32_t, uint32_t> code, code_to, sounds;
        std::vector<uint32_t> records;
        const bool mp2 = !guests[G_MP2].rom.empty() && [&] {
            if (get32(rom, guest) != 0x53424630) {
                fprintf(stderr, "[combined] boards: no sound bank where MP2's should be, none of its sound effects\n");
                return false;
            }
            g = read(guest);
            for (const uint16_t x : guest_sounds) {
                const uint32_t at = x < g.effects ? get32(rom, g.fx_at + 4 * x) : 0;
                if (at == 0 || at >= g.fx_size) {
                    fprintf(stderr, "[combined] boards: MP2 has no sound effect 0x%X, none of its sound effects\n", x);
                    return false;
                }
                if (std::find(records.begin(), records.end(), at) == records.end()) records.push_back(at);
                std::vector<uint32_t> todo;
                for (uint32_t layer = 0; layer < rom[g.fx_at + at]; layer++) todo.push_back(get32(rom, g.fx_at + at + 12 + 8 * layer));
                while (!todo.empty()) {
                    uint32_t p = todo.back();
                    todo.pop_back();
                    while (!code.count(p)) {
                        if (p >= g.fx_size) {
                            fprintf(stderr, "[combined] boards: MP2's sound effect 0x%X runs off its section, none of its sound effects\n", x);
                            return false;
                        }
                        const uint32_t from = g.fx_at + p;
                        uint32_t q = p + 1;
                        if (!(rom[from] & 0x80)) {
                            while (q < g.fx_size && (rom[g.fx_at + q] & 0x80)) q++;
                            q++;
                        }
                        const uint8_t op = rom[from] | 0x80;
                        const int n = sfx_operands(op);
                        if (n < 0 || q + n > g.fx_size) {
                            fprintf(stderr, "[combined] boards: MP2's sound effect 0x%X has an instruction 0x%02X not known, none of its sound effects\n", x, rom[from]);
                            return false;
                        }
                        code[p] = q + n - p;
                        if (op == 0x92 || op == 0x93) sounds.emplace(((rom[g.fx_at + q] << 8) | rom[g.fx_at + q + 1]) & 0x7FFF, 0);
                        if (const uint8_t c = rom[g.fx_at + q]; op == 0xA3 && !curves.count(c)) {
                            const std::vector<uint8_t> steps = pitch_curve(g, c);
                            uint32_t to = 0;
                            while (to < h.curves && pitch_curve(h, to) != steps) to++;
                            if (steps.empty() || to == h.curves) {
                                fprintf(stderr, "[combined] boards: MP2's sound effect 0x%X has a pitch curve %u MP3 hasn't, none of its sound effects\n", x, c);
                                return false;
                            }
                            curves[c] = (uint8_t)to;
                        }
                        if (op == 0x83 || op == 0x84) todo.push_back(p + get32(rom, g.fx_at + q));
                        if (op == 0x80 || op == 0x83) break;
                        p = q + n;
                    }
                }
            }
            for (const auto& [sound, to] : sounds) {
                if (sound >= g.sounds) {
                    fprintf(stderr, "[combined] boards: MP2's sound effects name a sound 0x%X it hasn't, none of its sound effects\n", sound);
                    return false;
                }
            }
            return true;
        }();
        if (!mp2) {
            code.clear();
            sounds.clear();
            records.clear();
        }

        // MP1's: each effect's layers (mp1_effects), and the sounds they play (MP1's number: its rate), each a number
        // of MP3's after MP2's.
        using mp1_effects::Mp1;
        Mp1 m{ rom, guests[G_MP1].base };
        std::vector<std::vector<mp1_effects::Layer>> mp1_layers(mp1_sound_count);
        std::map<uint16_t, uint16_t> mp1_rates;
        std::map<uint16_t, uint32_t> mp1_to;
        const bool mp1 = !guests[G_MP1].rom.empty() && [&] {
            using namespace mp1_effects;
            if (m.w(FX) != (0x54330000u | COUNT)) { // "T3"
                fprintf(stderr, "[combined] boards: MP1's FX table not found, none of its sound effects\n");
                return false;
            }
            const uint32_t nsounds = m.w(DESC), blob_size = m.w(DESC + 8);
            m.blob = FX + m.w(DESC + 4);
            m.waves = FX + m.w(DESC + 12);
            m.scripts = FX + m.w(DESC + 20);
            m.table = m.scripts + m.w(m.scripts);
            m.curves = m.scripts + m.w(m.scripts + 4);
            m.extra = FX + m.w(DESC + 28);
            for (int i = 0; i < mp1_sound_count; i++) {
                if (!run(m, mp1_sounds[i], 0, -1, mp1_layers[i], mp1_rates)) {
                    fprintf(stderr, "[combined] boards: MP1's sound effect 0x%X isn't as expected, none of its sound effects\n", mp1_sounds[i]);
                    return false;
                }
            }
            // Its sounds' records in its blob: an entry (an envelope's and a wave table's offsets in the blob, at 0 and
            // 8), its wave table's loop and codebook (12 and 16).
            for (const auto& [sound, rate] : mp1_rates) {
                const uint32_t entry = 16 * sound, envelope = m.w(m.blob + entry), wave = m.w(m.blob + entry + 8);
                const uint32_t loop = m.w(m.blob + wave + 12), book = m.w(m.blob + wave + 16);
                if (sound >= nsounds || envelope >= blob_size || wave == 0 || wave >= blob_size || loop >= blob_size ||
                    book >= blob_size || m.bad) {
                    fprintf(stderr, "[combined] boards: MP1's sound 0x%X isn't as expected, none of its sound effects\n", sound);
                    return false;
                }
            }
            return true;
        }();
        if (!mp1) mp1_rates.clear();

        // The sounds: MP3's entries and the guests' after them, then MP3's records where they were from its entries'
        // end, then the guests', each record once, their waves read from the guest's wave section.
        const uint32_t total_sounds = h.sounds + sounds.size() + mp1_rates.size();
        const uint32_t h_records = 16 * h.sounds, h_to = (16 * total_sounds + 15) & ~15u, h_moved = h_to - h_records;
        std::vector<uint8_t> snd(h_to + h.sound_size - h_records, 0);
        std::memcpy(snd.data(), rom.data() + h.sound_at, h_records);
        std::memcpy(snd.data() + h_to, rom.data() + h.sound_at + h_records, h.sound_size - h_records);
        std::vector<bool> host_waves(snd.size(), false);
        for (uint32_t i = 0; i < h.sounds; i++) {
            const uint32_t env = get32(snd, 16 * i), wave = get32(snd, 16 * i + 8);
            if (env) put32(snd, 16 * i, env + h_moved);
            if (!wave) continue;
            put32(snd, 16 * i + 8, wave + h_moved);
            const uint32_t at = wave + h_moved;
            if (host_waves[at]) continue;
            host_waves[at] = true;
            if (const uint32_t loop = get32(snd, at + 12)) put32(snd, at + 12, loop + h_moved);
            if (snd[at + 8] == 0) { // ADPCM: its codebook
                if (const uint32_t book = get32(snd, at + 16)) put32(snd, at + 16, book + h_moved);
            }
        }
        // A record (from, in the image) copied once.
        std::map<uint32_t, uint32_t> copied;
        auto copy = [&](uint32_t from, uint32_t size) {
            if (copied.count(from)) return copied[from];
            const uint32_t at = (snd.size() + 15) & ~15u;
            snd.resize(at + size, 0);
            std::memcpy(snd.data() + at, rom.data() + from, size);
            return copied[from] = at;
        };
        // A sound's entry (from) and records (their offsets from records), its samples at their offset from waves.
        auto add_sound = [&](uint32_t entry, uint32_t from, uint32_t records, uint32_t waves) {
            std::memcpy(snd.data() + entry, rom.data() + from, 16);
            if (const uint32_t env = get32(rom, from)) { // a guest's (both callers'), made to fade as in its game
                const bool again = copied.count(records + env) != 0;
                put32(snd, entry, copy(records + env, 16));
                if (!again) linear_decay(snd, copied[records + env]);
            }
            const uint32_t wave = get32(rom, from + 8);
            if (!wave) return;
            const bool again = copied.count(records + wave) != 0;
            const uint32_t at = copy(records + wave, 20);
            put32(snd, entry + 8, at);
            if (again) return;
            const uint32_t w = records + wave;
            put32(snd, at, get32(rom, w) + (waves - h.wave_at));
            if (const uint32_t loop = get32(rom, w + 12)) put32(snd, at + 12, copy(records + loop, rom[w + 8] == 0 ? 44 : 12));
            if (rom[w + 8] == 0) {
                if (const uint32_t book = get32(rom, w + 16)) {
                    put32(snd, at + 16, copy(records + book, 8 + get32(rom, records + book) * get32(rom, records + book + 4) * 16));
                }
            }
        };
        uint32_t next = h.sounds;
        for (auto& [sound, to] : sounds) {
            to = next++;
            add_sound(16 * to, g.sound_at + 16 * sound, g.sound_at, g.wave_at);
        }
        for (const auto& [sound, rate] : mp1_rates) {
            const uint32_t to = mp1_to[sound] = next++;
            add_sound(16 * to, m.base + m.blob + 16 * sound, m.base + m.blob, m.base + m.waves);
            put32(snd, 16 * to + 4, rate); // the rate MP3's 0x92 would play it at, where MP1's has none (0x93 here)
        }

        // The effects: MP3's offsets and the guests' after them, MP3's records and scripts where they were from its
        // offsets' end, then MP2's records and the instructions they run, in their order, their sounds and jumps made
        // the new ones, then MP1's records and their layers' scripts.
        const uint32_t mp1_first = h.effects + (mp2 ? guest_sound_count : 0);
        const uint32_t total_effects = mp1_first + (mp1 ? mp1_sound_count : 0);
        const uint32_t h_table = 4 * h.effects, fh_to = (4 * total_effects + 15) & ~15u, f_moved = fh_to - h_table;
        std::vector<uint8_t> fx(fh_to + h.fx_size - h_table, 0);
        std::memcpy(fx.data() + fh_to, rom.data() + h.fx_at + h_table, h.fx_size - h_table);
        std::vector<bool> host_records(fx.size(), false);
        for (uint32_t i = 0; i < h.effects; i++) {
            const uint32_t off = get32(rom, h.fx_at + 4 * i);
            if (!off) continue;
            const uint32_t at = off + f_moved;
            put32(fx, 4 * i, at);
            if (host_records[at]) continue;
            host_records[at] = true;
            for (uint32_t layer = 0; layer < fx[at]; layer++) put32(fx, at + 12 + 8 * layer, get32(fx, at + 12 + 8 * layer) + f_moved);
        }
        std::map<uint32_t, uint32_t> record_to;
        for (const uint32_t at : records) {
            const uint32_t size = 8 + 8 * rom[g.fx_at + at], to = (fx.size() + 15) & ~15u;
            fx.resize(to + size, 0);
            std::memcpy(fx.data() + to, rom.data() + g.fx_at + at, size);
            record_to[at] = to;
        }
        for (const auto& [p, size] : code) {
            code_to[p] = fx.size();
            fx.insert(fx.end(), rom.begin() + g.fx_at + p, rom.begin() + g.fx_at + p + size);
        }
        for (const auto& [p, size] : code) {
            const uint32_t at = code_to[p];
            uint32_t q = at + 1;
            if (!(fx[at] & 0x80)) {
                while (fx[q] & 0x80) q++;
                q++;
            }
            const uint8_t op = fx[at] | 0x80;
            if (op == 0x92 || op == 0x93) {
                const uint16_t sound = (fx[q] << 8) | fx[q + 1];
                const uint16_t now = (sound & 0x8000) | sounds[sound & 0x7FFF];
                fx[q] = now >> 8;
                fx[q + 1] = now & 0xFF;
            }
            if (op == 0xA3) fx[q] = curves[fx[q]];
            if (op == 0x83 || op == 0x84) put32(fx, q, code_to[p + get32(rom, g.fx_at + p + (q - at))] - at);
        }
        for (const auto& [at, to] : record_to) {
            for (uint32_t layer = 0; layer < fx[to]; layer++) put32(fx, to + 12 + 8 * layer, code_to[get32(fx, to + 12 + 8 * layer)]);
        }
        for (int i = 0; mp2 && i < guest_sound_count; i++) put32(fx, 4 * (h.effects + i), record_to[get32(rom, g.fx_at + 4 * guest_sounds[i])]);
        size_t mp1_layer_count = 0;
        for (int i = 0; mp1 && i < mp1_sound_count; i++) {
            auto& layers = mp1_layers[i];
            const uint32_t at = (fx.size() + 15) & ~15u;
            fx.resize(at + 8 + 8 * layers.size(), 0);
            fx[at] = (uint8_t)layers.size();
            // The priority most of MP3's effects have, and one over it for a loop an event holds till it stops it (DK's
            // boulder and gates), so a cry or a thud that finds its voices taken takes another short sound's.
            const bool held = std::any_of(layers.begin(), layers.end(), [](const mp1_effects::Layer& ops) {
                return !ops.empty() && ops.back().op == mp1_effects::JUMP;
            });
            fx[at + 1] = held ? 6 : 5;
            put32(fx, 4 * (mp1_first + i), at);
            for (size_t l = 0; l < layers.size(); l++) {
                for (mp1_effects::Op& o : layers[l]) {
                    if (o.op == 0x93) {
                        const uint32_t to = mp1_to[(uint16_t)((o.arg[0] << 8) | o.arg[1])];
                        o.arg[0] = (uint8_t)(to >> 8);
                        o.arg[1] = (uint8_t)to;
                    }
                }
                const std::vector<uint8_t> script = mp1_effects::script(layers[l]);
                // The voices it may take, no two layers' the same (the driver refuses the second), three for each of the
                // first two, as MP3's own effects have (0x150 and 0x2A0, say): with one, 4, for every effect's first
                // layer, a player's cry cut the boulder's roll and left its rumble (its second layer) playing.
                constexpr uint32_t VOICES[] = { 0x150, 0x2A0, 0x800, 0x2000, 0x400, 0x1000, 0x8, 0x4 };
                put32(fx, at + 8 + 8 * l, VOICES[l]);
                put32(fx, at + 12 + 8 * l, fx.size());
                fx.insert(fx.end(), script.begin(), script.end());
            }
            mp1_layer_count += layers.size();
        }

        const uint32_t grown = (snd.size() - h.sound_size) + (fx.size() - h.fx_size);
        if (grown > SFX_ROOM) {
            fprintf(stderr, "[combined] boards: the guests' sound effects would take 0x%X bytes of MP3's audio heap, more "
                "than its 0x%X, MP3's sound effects alone\n", grown, SFX_ROOM);
            return;
        }
        if (!mp2 && !mp1) return;

        // Both past the end of the cartridge space, and MP3's bank told where they are and how many.
        const uint32_t snd_at = (rom.size() + 15) & ~15u, fx_at = (snd_at + snd.size() + 15) & ~15u;
        rom.resize(fx_at + fx.size(), 0);
        std::memcpy(rom.data() + snd_at, snd.data(), snd.size());
        std::memcpy(rom.data() + fx_at, fx.data(), fx.size());
        put32(rom, host + 4, total_effects);
        put32(rom, host + 0x40 + 4 * 1, total_sounds);
        put32(rom, host + 0x40 + 4 * 2, snd_at - host);
        put32(rom, host + 0x40 + 4 * 3, snd.size());
        put32(rom, host + 0x40 + 4 * 7, total_effects);
        put32(rom, host + 0x40 + 4 * 8, fx_at - host);
        put32(rom, host + 0x40 + 4 * 9, fx.size());
        if (mp2) sfx_base = (int)h.effects;
        if (mp1) mp1_sfx_base = (int)mp1_first;
        for (int game = 1; game <= 2; game++) {
            const std::vector<uint16_t>& all = game == 2 ? guest_sounds : mp1_sounds;
            const int base = game == 2 ? sfx_base : mp1_sfx_base;
            std::vector<int16_t> room;
            for (const uint16_t x : music_room::list(music_room::SOUNDS, game)) {
                if (base >= 0) room.push_back((int16_t)(base + (std::find(all.begin(), all.end(), x) - all.begin())));
            }
            music_room::set(music_room::SOUNDS, game, std::move(room));
        }
        fprintf(stderr, "[combined] boards: MP3's sound effects with %d of MP2's from 0x%X (%zu sounds, %zu instructions) and "
            "%d of MP1's from 0x%X (%zu sounds, %zu layers): 0x%X bytes more of its audio heap\n", mp2 ? guest_sound_count : 0,
            h.effects, sounds.size(), code.size(), mp1 ? mp1_sound_count : 0, mp1_first, mp1_rates.size(), mp1_layer_count, grown);
    }
}

namespace {
    // An MP1 board's background, as MP3 draws it. MP1's tiles are HVQ 2.0, which MP3's decoder doesn't read, but MP3's
    // board also takes a tile as a compressed picture (FA250.c's func_800E6CF8: a tag other than "HVQS", a word, then
    // MP3's slide compression of its 64x48 RGBA5551 pixels). So each tile is decoded here, once, by MP1's own
    // recompiled decoder, which runs on a memory of its own (its globals are where MP3's code is in MP3's), and
    // written that way into a background directory of the board's own after the guest ROMs: MP1's file 0 (its size,
    // camera and tile counts, the format MP3's is), MP3's own HVQ-MPS tables (which its decoder sets up from whatever
    // tile is drawn), then the tiles in MP1's order, which is MP3's.
    uint32_t board_bg[sizeof(boards) / sizeof(boards[0])]; // a board's own background directory's file system, 0 none
    int8_t board_map_in_bg[sizeof(boards) / sizeof(boards[0])]; // and its Board view picture's directory in it, -1 none
    int8_t board_results_in_bg[sizeof(boards) / sizeof(boards[0])]; // and its Results picture's (results_bg), -1 none
    constexpr uint32_t MP3_HVQ_FS = 0x0128CC60; // MP3's hvq_data_ROM_START

    // MP3's slide compression of data (a back reference is 2 bytes: its length - 2 in 4 bits, or 0 and a byte of
    // length - 18, and its distance - 1 in 12; a word of 32 flags, the first the highest, 1 for a literal byte).
    std::vector<uint8_t> slide(const std::vector<uint8_t>& data) {
        std::vector<uint8_t> out;
        const size_t n = data.size();
        std::vector<int> head(1 << 12, -1), prev(n, -1);
        auto hash = [&](size_t i) { return ((data[i] << 8) ^ (data[i + 1] << 4) ^ data[i + 2]) & 0xFFF; };
        size_t flags_at = 0;
        int flag_bits = 0;
        uint32_t flags = 0;
        auto flag = [&](bool literal) {
            if (flag_bits == 0) {
                flags_at = out.size();
                out.insert(out.end(), 4, 0);
                flags = 0;
            }
            if (literal) flags |= 0x80000000u >> flag_bits;
            if (++flag_bits == 32) flag_bits = 0;
            for (int b = 0; b < 4; b++) out[flags_at + b] = (uint8_t)(flags >> (24 - 8 * b));
        };
        for (size_t i = 0; i < n;) {
            size_t best = 0, best_dist = 0;
            if (i + 3 <= n) {
                const size_t limit = std::min<size_t>(0x111, n - i);
                int tries = 64;
                for (int j = head[hash(i)]; j >= 0 && i - j <= 0x1000 && tries-- > 0; j = prev[j]) {
                    size_t len = 0;
                    while (len < limit && data[j + len] == data[i + len]) len++;
                    if (len > best) { best = len; best_dist = i - j; }
                    if (best == limit) break;
                }
            }
            const size_t step = best >= 3 ? best : 1;
            if (best >= 3) {
                flag(false);
                const uint32_t d = (uint32_t)best_dist - 1;
                if (best <= 17) {
                    out.push_back((uint8_t)(((best - 2) << 4) | (d >> 8)));
                    out.push_back((uint8_t)d);
                } else {
                    out.push_back((uint8_t)(d >> 8));
                    out.push_back((uint8_t)d);
                    out.push_back((uint8_t)(best - 0x12));
                }
            } else {
                flag(true);
                out.push_back(data[i]);
            }
            for (size_t k = 0; k < step; k++, i++) {
                if (i + 3 <= n) {
                    const int h = hash(i);
                    prev[i] = head[h];
                    head[h] = (int)i;
                }
            }
        }
        return out;
    }

    // MP1's board backgrounds, each into a directory of its own put at rom's end.
    void mp1_backgrounds(std::vector<uint8_t>& rom) {
        const Guest& g = guests[G_MP1];
        if (g.rom.empty()) return;
        auto w = [&](uint32_t at) { return word(g, at); };
        // MP1's decoder's memory, as the recompiled code reads it (0x80000000 at its start; words in the host's order).
        constexpr uint32_t K0 = 0x80000000, CODE = 0x80400000, PIC = 0x80500000, WORK = 0x80510000, STACK = 0x807FFF00;
        std::vector<uint8_t> mem(0x800000, 0);
        auto call = [&](void (*fn)(uint8_t*, recomp_context*), uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
            recomp_context ctx{};
            ctx.f_odd = &ctx.f0.u32h;
            ctx.r29 = (gpr)(int64_t)(int32_t)STACK;
            ctx.r4 = (gpr)(int64_t)(int32_t)a0;
            ctx.r5 = (gpr)(int64_t)(int32_t)a1;
            ctx.r6 = (gpr)(int64_t)(int32_t)a2;
            ctx.r7 = (gpr)(int64_t)(int32_t)a3;
            fn(mem.data(), &ctx);
        };
        call(mp1_func_8007FAC0, 0, 0, 0, 0);

        const uint32_t mps_dir = MP3_HVQ_FS + get32(rom, MP3_HVQ_FS + 4);
        const uint32_t mps = mps_dir + get32(rom, mps_dir + 8), mps_size = get32(rom, mps_dir + 12) - get32(rom, mps_dir + 8);
        if (get32(rom, mps) != 0x4856512D || mps_size > 0x10000) { // "HVQ-"
            fprintf(stderr, "[combined] boards: MP3's HVQ-MPS tables aren't where expected; MP1's backgrounds not drawn\n");
            return;
        }
        // One directory of MP3's kind (its metadata, MP3's HVQ-MPS tables, each tile decoded and slid) from MP1's
        // background bg; empty when it isn't MP1's kind.
        auto convert = [&](const BoardEntry& b, int bg, const char* what) {
            std::vector<std::vector<uint8_t>> files;
            const uint32_t dir = g.hvqfs + w(g.hvqfs + 4 + 4 * bg);
            const uint32_t meta = dir + w(dir + 4), meta_size = w(dir + 8) - w(dir + 4);
            const uint32_t tiles = w(meta + 8) * w(meta + 12);
            if (meta_size < 0x30 || meta_size > 0x100 || w(meta) != 64 || w(meta + 4) != 48 || tiles == 0 ||
                tiles > 1024 || w(dir) < tiles + 2) {
                fprintf(stderr, "[combined] boards: %s's %s isn't MP1's kind; not drawn\n", b.name, what);
                return files;
            }
            files.emplace_back(g.rom.begin() + meta, g.rom.begin() + meta + meta_size);
            files.emplace_back(rom.begin() + mps, rom.begin() + mps + mps_size);
            int odd = 0;
            for (uint32_t t = 0; t < tiles; t++) {
                const uint32_t at = dir + w(dir + 8 + 4 * t), size = w(dir + 12 + 4 * t) - w(dir + 8 + 4 * t);
                std::vector<uint8_t> pixels(0x1800, 0);
                if (size >= 0x40 && size < PIC - CODE && at + size <= g.rom.size() && w(at) == 0x48565120 && // "HVQ "
                    (w(at + 16) >> 16) == 64 && (w(at + 16) & 0xFFFF) == 48) {
                    for (uint32_t k = 0; k < size; k++) mem[(CODE - K0 + k) ^ 3] = g.rom[at + k];
                    call(mp1_func_8007F54C, CODE, PIC, 64, WORK);
                    for (uint32_t k = 0; k < 64 * 48; k++) {
                        // MP1 leaves the alpha bit clear (its background is drawn opaque); MP3's is set.
                        const uint16_t c = *(uint16_t*)&mem[(PIC - K0 + 2 * k) ^ 2] | 1;
                        pixels[2 * k] = (uint8_t)(c >> 8);
                        pixels[2 * k + 1] = (uint8_t)c;
                    }
                } else {
                    odd++;
                }
                std::vector<uint8_t> file = { 'S', 'L', 'I', 'D', 0, 0, 0x18, 0 };
                const auto packed = slide(pixels);
                file.insert(file.end(), packed.begin(), packed.end());
                files.push_back(std::move(file));
            }
            fprintf(stderr, "[combined] boards: %s's %s: %u tiles decoded (%d not MP1's kind)\n", b.name, what, tiles, odd);
            return files;
        };
        for (int i = 0; i < board_count; i++) {
            const BoardEntry& b = boards[i];
            if (b.game != G_MP1) continue;
            // Its directories: the board's background (0), then its Board view's picture (map_bg) and its Results
            // picture (results_bg), each where it converts.
            std::vector<std::vector<std::vector<uint8_t>>> dirs;
            dirs.push_back(convert(b, b.bg, "background"));
            if (dirs[0].empty()) continue;
            auto add = [&](int bg, const char* what) -> int8_t {
                if (bg < 0) return -1;
                auto files = convert(b, bg, what);
                if (files.empty()) return -1;
                dirs.push_back(std::move(files));
                return (int8_t)(dirs.size() - 1);
            };
            const int8_t map_dir = add(b.map_bg, "Board view picture");
            const int8_t results_dir = add(results_bg(b), "Results picture");
            // The file system (its count, each directory's offset), then each directory (its count, then each file's
            // offset from it and the end's, then the files).
            const uint32_t fs = (uint32_t)((rom.size() + 15) & ~size_t(15));
            uint32_t dir_at = (4 + 4 * (uint32_t)dirs.size() + 15) & ~15u;
            std::vector<uint32_t> dir_offsets;
            std::vector<std::vector<uint32_t>> file_offsets;
            for (const auto& files : dirs) {
                const uint32_t count = (uint32_t)files.size();
                uint32_t at = (4 + 4 * (count + 1) + 15) & ~15u;
                std::vector<uint32_t> offsets;
                for (const auto& f : files) {
                    offsets.push_back(at);
                    at = (at + (uint32_t)f.size() + 15) & ~15u;
                }
                offsets.push_back(at);
                dir_offsets.push_back(dir_at);
                file_offsets.push_back(std::move(offsets));
                dir_at += at;
            }
            rom.resize(fs + dir_at, 0);
            put32(rom, fs, (uint32_t)dirs.size());
            for (size_t d = 0; d < dirs.size(); d++) {
                const uint32_t at = fs + dir_offsets[d];
                const auto& files = dirs[d];
                const auto& offsets = file_offsets[d];
                put32(rom, fs + 4 + 4 * (uint32_t)d, dir_offsets[d]);
                put32(rom, at, (uint32_t)files.size() + 1); // as the games count: the files and the end
                for (size_t k = 0; k <= files.size(); k++) put32(rom, at + 4 + 4 * (uint32_t)k, offsets[k]);
                for (size_t k = 0; k < files.size(); k++) std::memcpy(rom.data() + at + offsets[k], files[k].data(), files[k].size());
            }
            board_bg[i] = fs;
            board_map_in_bg[i] = map_dir;
            board_results_in_bg[i] = results_dir;
            fprintf(stderr, "[combined] boards: %s's backgrounds: %zu, %u bytes at 0x%08X\n", b.name, dirs.size(), dir_at, fs);
        }
    }
}

// A guest's ROM as MP3's boot read it (combined_boards_map_roms), kept for board select's and the logos' reads; empty
// before that, or if it has none.
const std::vector<uint8_t>& combined_boards_guest_rom(combined_roms::Game game) {
    return guests[game == combined_roms::MP1 ? G_MP1 : G_MP2].rom;
}

// Maps MP2's and MP1's ROMs into MP3's cartridge space (on MP3's game thread, with MP3's slot in place, as it boots:
// combined_boards_map). A game whose ROM isn't here has no boards to play; the other's still play.
void combined_boards_map_roms() {
    if (mapped) return;
    mapped = true;
    mp_netplay::keep_rom_code(); // MP3's ROM alone, as a program just opened has it when it comes back to a match
    const auto own = recomp::get_rom();
    size_t end = own.size();
    for (int i = 0; i < 2; i++) {
        Guest& g = guests[i];
        std::string error;
        g.rom = combined_roms::read_guest(g.game, &error);
        const uint32_t room = i + 1 < 2 ? guests[i + 1].base - g.base : 0x04000000;
        if (g.rom.empty()) {
            fprintf(stderr, "[combined] boards: %s's boards not played: %s\n", g.name, error.c_str());
        } else if (own.size() > guests[0].base || g.rom.size() > room) {
            fprintf(stderr, "[combined] boards: %s's boards not played: a ROM larger than its place\n", g.name);
            g.rom.clear();
        } else {
            end = g.base + g.rom.size();
        }
    }
    if (guests[G_MP2].rom.empty() && guests[G_MP1].rom.empty()) return;
    std::vector<uint8_t> rom(end, 0);
    std::memcpy(rom.data(), own.data(), own.size());
    for (const Guest& g : guests) {
        if (!g.rom.empty()) std::memcpy(rom.data() + g.base, g.rom.data(), g.rom.size());
    }
    merge_music(rom);
    merge_sfx(rom);
    mp1_backgrounds(rom);
    if (!guests[G_MP1].rom.empty()) mp1_signs = combined_mp1_board_signs(rom, guests[G_MP1].base + guests[G_MP1].mainfs);
    if (!guests[G_MP2].rom.empty()) {
        costume_files = combined_mp2_board_costumes(rom, guests[G_MP2].base + guests[G_MP2].mainfs);
        combined_mp3_party_costumes(rom, guests[G_MP2].base + guests[G_MP2].mainfs, costume_files);
    }
    rom.shrink_to_fit(); // appending left it with up to half its size to spare, for the whole session
    recomp::set_rom_contents(std::move(rom));

    if (const char* board = std::getenv("COMBINED_BOARD")) {
        for (int i = 0; i < board_count; i++) {
            if (std::strcmp(board, boards[i].name) == 0 || std::atoi(board) == i + 1) chosen = i + 1;
        }
        if (!playable(chosen)) chosen = 0;
        forced = chosen != 0;
    }
    for (const Guest& g : guests) {
        if (!g.rom.empty()) fprintf(stderr, "[combined] boards: %s's ROM mapped at 0x%08X\n", g.name, g.base);
    }
    fprintf(stderr, "[combined] boards: the guest board: %s\n", chosen ? boards[chosen - 1].name : "none");
    tracing = std::getenv("COMBINED_BOARD_TRACE") != nullptr;
#if defined(__linux__)
    if (tracing) {
        struct sigaction sa{};
        sa.sa_sigaction = crashed;
        sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
        sigaction(SIGSEGV, &sa, nullptr);
        sigaction(SIGBUS, &sa, nullptr);
    }
#endif
}

// The guest board MP3 plays now, 1-based, read as mp3-patches/boards.c's guest_board() does (GwSystem's
// current_board_index, the host's, and boardData's GUEST_SAVE_BYTE, 0x80 with the guest's number (and NO_BOMB and
// NO_ITEMS), else
// board select's pick); 0 none, MP3's own board.
constexpr gpr CURRENT_BOARD = (gpr)(int32_t)0x800CD059; // s8, GwSystem's current_board_index
constexpr gpr GUEST_SAVE = (gpr)(int32_t)0x800CD0A7;    // GwSystem's boardData.bytes[17]
constexpr uint8_t NO_BOMB = 0x40;                       // in it, on MP3's own party boards too: the party's option
static int party_board(uint8_t* rdram) {
    if (MEM_B(0, CURRENT_BOARD) != 0) return 0;
    const uint8_t saved = (uint8_t)MEM_B(0, GUEST_SAVE);
    const int id = (saved & 0x80) ? (saved & 0x1F) : (playable(chosen) ? chosen : 0);
    return id < 1 || id > board_count ? 0 : id;
}

// The items (MP3's, a bit for each) the board MP3 plays now (party_board) can't use, as mp3-patches/boards.c's
// combined_item_mask has them: the Koopa Kard (15) with no bank, the Cellular Shopper (4) with no shop, the Skeleton Key
// (1) with no gate, the Lamps (9, 14) with one Star space. MP3's own boards can use them all. The Bowser Bomb (20) on any
// party board whose party has it off (NO_BOMB).
uint32_t combined_boards_item_mask(uint8_t* rdram) {
    const int id = party_board(rdram);
    uint32_t mask = MEM_B(0, CURRENT_BOARD) < 6 && (MEM_B(0, GUEST_SAVE) & NO_BOMB) != 0 ? 1u << 20 : 0;
    if (id == 0) return mask;
    const BoardEntry& b = boards[id - 1];
    if (b.bank_count == 0) mask |= 1u << 15;
    // An MP1 board's shops are its party's option (boardData.bytes[8], mp3-patches/boards.c's MP1_OPTIONS).
    const bool shops = b.shop_count != 0 || (b.game == G_MP1 && (MEM_B(0, (gpr)(int32_t)0x800CD09E) & 0x40) != 0);
    if (!shops) mask |= 1u << 4;
    if (b.gate_fns[0] == 0) mask |= 1u << 1;
    if (b.star_count <= 1) mask |= (1u << 9) | (1u << 14);
    return mask;
}

// The MP1 board MP3 plays now (party_board), in MP1's numbering (its GwSystem's curBoardIndex: 0 DK's Jungle Adventure
// to 7 Eternal Star), -1 none.
int combined_boards_mp1_board(uint8_t* rdram) {
    const int id = party_board(rdram);
    if (id == 0 || boards[id - 1].game != G_MP1) return -1;
    for (int i = 0; i < MP1_BOARDS; i++) {
        if (std::strcmp(boards[id - 1].name, mp1_names[i]) == 0) return i;
    }
    return -1;
}

// That board's battle spaces, four with -1 for none: none unless the party asked for them (boardData.bytes[8],
// mp3-patches/boards.c's MP1_OPTIONS and MP1_BATTLE_SPACES), for the scenes MP1 draws the board in.
const int16_t* combined_boards_mp1_battles(uint8_t* rdram) {
    const bool asked = combined_boards_mp1_board(rdram) >= 0 && (MEM_B(0, (gpr)(int32_t)0x800CD09E) & 0x80) != 0;
    return battles_of(asked ? boards[party_board(rdram) - 1].name : "");
}

// And its Game Guy space, -1 none (boardData.bytes[3], mp3-patches/boards.c's GUEST_OPTIONS and GUEST_GAME_GUY).
int combined_boards_mp1_game_guy(uint8_t* rdram) {
    const bool asked = combined_boards_mp1_board(rdram) >= 0 && (MEM_B(0, (gpr)(int32_t)0x800CD099) & 0x01) != 0;
    return game_guys_of(asked ? boards[party_board(rdram) - 1].name : "")[0];
}

// MP3's copy of the song a guest's party end leaves on (end_songs), by the guest (1 or 2, MP1 or MP2) and its own number.
int combined_boards_end_song(int game, int song) {
    for (size_t i = 0; i < std::size(end_songs); i++) {
        if ((end_songs[i].music == G_MP2) == (game == 2) && end_songs[i].song == song) return guest_end_songs[i];
    }
    return -1;
}

// The party's MP2 board, MP2's number (GwSystem's current_board_index: 0 Western Land, 1 Pirate Land, 2 Horror Land,
// 3 Space Land, 4 Mystery Land, 5 Bowser Land), -1 for none.
int combined_boards_mp2_board(uint8_t* rdram) {
    static const char* const mp2_numbers[] = { "mp2-western-land", "mp2-pirate-land", "mp2-horror-land",
        "mp2-space-land", "mp2-mystery-land", "mp2-bowser-land" };
    const int id = party_board(rdram);
    if (id == 0 || boards[id - 1].game != G_MP2) return -1;
    for (int i = 0; i < (int)(sizeof(mp2_numbers) / sizeof(mp2_numbers[0])); i++) {
        if (std::strcmp(boards[id - 1].name, mp2_numbers[i]) == 0) return i;
    }
    return -1;
}

// combined_boards_map(): combined_boards_map_roms, from MP3's boot (mp3-patches/boards.c), before its sound driver
// reads the music bank's and the effects' headers: what it reads then, the count of songs among them, is all it plays.
extern "C" void combined_boards_map(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    (void)ctx;
    combined_boards_map_roms();
}

// combined_board_trace(what, a, b, c): one line of the guest board's events on stderr, with COMBINED_BOARD_TRACE.
extern "C" void combined_board_trace(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    if (tracing) {
        fprintf(stderr, "[combined] board trace %d: %d %d %d\n", (int)(int32_t)ctx->r4, (int)(int32_t)ctx->r5,
            (int)(int32_t)ctx->r6, (int)(int32_t)ctx->r7);
        fflush(stderr);
    }
}

// combined_board_fast(): 1 when the Board Movement option is Fast (the engine's board_options.cpp), which hooks MBMain
// to walk at the pause menu's Fast whatever it says (mp3-patches/board_scale.c's MP1 walk follows it).
extern "C" int mp_board_movement_fast(void);
extern "C" void combined_board_fast(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = mp_board_movement_fast() ? 1 : 0;
}

// combined_slot_wrong(process, had, slot): one line on stderr, always, that a process's slot number (Process's dtor_idx)
// was wrong as it ended or set its destructor (mp3-patches/object_slots.c): the number it had and the slot that does
// hold it, -1 for none.
extern "C" void combined_slot_wrong(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    fprintf(stderr, "[combined] process %08X had slot number %d; its slot is %d\n", (unsigned)(uint32_t)ctx->r4,
        (int)(int16_t)ctx->r5, (int)(int32_t)ctx->r6);
    fflush(stderr);
}

// combined_board_guest(): the guest board this party plays (1-based), 0 for MP3's own.
extern "C" void combined_board_guest(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = playable(chosen) ? chosen : 0;
}

// lib/mario-party-engine's Character Models option (MP3's own models swap by it): whether it is High Detail.
namespace mp_character_models { bool high(); }

// The costume the players wear on a guest board (own_board_costume has MP3's), one of MP2's five in its own order (0
// Western Land's cowboy, 1 Pirate Land's pirate, 2 Horror Land's wizard, 3 Space Land's space suit, 4 Mystery Land's
// explorer), -1 for their usual clothes. The board, its game's scenes and the minigames all ask here. MP2 dresses its
// players so on its own five (Bowser Land has none); MP1 has no costumes, and six of its boards have the one that fits
// them (docs/decisions.md, 79), unless Costumes on Boards is Off. They are MP2's files, so without its ROM there are
// none.
static int board_costume(const BoardEntry& board) {
    static constexpr struct { const char* board; int costume; } worn[] = {
        { "mp2-western-land", 0 }, { "mp2-pirate-land", 1 }, { "mp2-horror-land", 2 }, { "mp2-space-land", 3 },
        { "mp2-mystery-land", 4 },
        { "mp1-warios-battle-canyon", 0 }, { "mp1-yoshis-tropical-island", 1 }, { "mp1-marios-rainbow-castle", 2 },
        { "mp1-eternal-star", 3 }, { "mp1-dk-jungle-adventure", 4 }, { "mp1-bowsers-magma-mountain", 4 },
    };
    if (guests[G_MP2].rom.empty()) return -1;
    if (board.game == G_MP1 && !combined_board_costumes_on()) return -1;
    for (const auto& w : worn) {
        if (std::strcmp(board.name, w.board) == 0) return w.costume;
    }
    return -1;
}

// Whether there are costumes to wear.
bool combined_boards_costumes() {
    return !guests[G_MP2].rom.empty();
}

// Whether MP1's scene of the coin bank can be played, for its special banks (src/bank.cpp).
bool combined_boards_mp1() {
    return !guests[G_MP1].rom.empty();
}

// The costume bought from the coin bank that MP3's character `chr` wears, in board_costume's numbers and after them the
// outfits' (5 to 9, src/costumes.h), -1 none: it goes over the board's own, on every board (docs/decisions.md, 82 and
// 103). None where a Party Extras character plays in their place: it is theirs, not the other's.
int combined_boards_bought_costume(int chr) {
    return combined_boards_costumes() && chr >= 0 && chr < 8 && combined_select_extras::playing()[chr] < 0
        ? combined_bank::worn(chr) : -1;
}

// The costume of one of MP3's own boards, by its current_board_index, in board_costume's numbers: the one of MP2's five
// that fits it, as on MP1's boards and by the same setting (docs/decisions.md, 84).
static int own_board_costume(int board) {
    static constexpr int worn[] = { -1, 1, 0, 4, 2, -1 }; // Chilly Waters, Deep Bloober Sea, Spiny Desert, Woody Woods,
                                                          // Creepy Cavern, Waluigi's Island
    if (board < 0 || board >= (int)std::size(worn) || !combined_boards_costumes() || !combined_board_costumes_on()) {
        return -1;
    }
    return worn[board];
}

// What MP3's character `chr` wears on the board MP3 plays now, a guest's (party_board) or one of its own: the bought one,
// or the board's; -1 none, as in Duel and Story Mode, whose boards are MP3's too.
int combined_boards_costume(uint8_t* rdram, int chr) {
    constexpr gpr PLAY_MODE = (gpr)(int32_t)0x800CD058; // GwSystem's, bit 1 Duel mode, bit 2 Story Mode
    if ((MEM_B(0, PLAY_MODE) & 6) != 0) return -1;
    const int bought = combined_boards_bought_costume(chr);
    if (bought >= 0) return bought;
    const int id = party_board(rdram);
    return id == 0 ? own_board_costume(MEM_B(1, PLAY_MODE)) : board_costume(boards[id - 1]); // current_board_index
}

// Whether that is a bought one, which MP2's own scenes have no other way to know of.
bool combined_boards_costume_bought(uint8_t* rdram, int chr) {
    return combined_boards_bought_costume(chr) >= 0 && combined_boards_costume(rdram, chr) >= 0;
}

// combined_board_costume(guest, chr): the MP2 data number (dir << 16 | file) of MP3's character chr's costume on guest
// board, 0 for none (mp3-patches/boards.c's player_costume): the bought one or board_costume's, a low and a high
// model each (costume_files), the high one where Character Models is High Detail, as MP2's own swap reads its
// costumes' (lib/mario-party-2-recomp's src/game/character_models.cpp). guest 0 is the board of MP3's own being played,
// where only having one says something: its pieces are the characters' own files.
extern "C" void combined_board_costume(uint8_t* rdram, recomp_context* ctx) {
    const int id = (int)(int32_t)ctx->r4;
    const int chr = (int)(int32_t)ctx->r5;
    ctx->r2 = 0;
    if ((id != 0 && !playable(id)) || chr < 0 || chr >= (int)costume_files.size()) return;
    const int bought = combined_boards_bought_costume(chr);
    const int costume = id == 0 ? combined_boards_costume(rdram, chr) : bought >= 0 ? bought : board_costume(boards[id - 1]);
    if (costume < 0) return;
    ctx->r2 = (gpr)(int32_t)costume_files[chr][2 * costume + (mp_character_models::high() ? 1 : 0)];
}

// combined_shop_costume(chr, costume, fs): the MP2 data number of the high model of MP3's character chr in a costume of the
// coin bank's (src/costumes.h's numbers), bought or not, and MP2's file system in *fs, for the shop's preview
// (mp3-patches/shop_preview.c); 0 where they wear none (combined_boards_bought_costume). The pictures of their face, read after it, are
// in a board's outfit too, until combined_shop_colour's -1.
extern "C" void combined_shop_costume(uint8_t* rdram, recomp_context* ctx) {
    const int chr = (int)(int32_t)ctx->r4, costume = (int)(int32_t)ctx->r5;
    const gpr fs = (gpr)(int32_t)ctx->r6;
    ctx->r2 = 0;
    if (!combined_boards_costumes() || chr < 0 || chr >= (int)costume_files.size() || costume < 0
        || 2 * costume + 1 >= (int)costume_files[chr].size() || combined_select_extras::playing()[chr] >= 0) return;
    MEM_W(0, fs) = guests[G_MP2].base + guests[G_MP2].mainfs;
    ctx->r2 = (gpr)(int32_t)costume_files[chr][2 * costume + 1];
    combined_bank::show_outfit(chr, costume >= COMBINED_MP2_COSTUMES ? costume - COMBINED_MP2_COSTUMES : -1);
}

// src/board_records.cpp's: a guest board's name in the program's files, by its number, and back.
const char* combined_board_file_name(int guest) {
    return guest >= 1 && guest <= board_count ? boards[guest - 1].name : nullptr;
}
int combined_board_by_file_name(const std::string& name) {
    for (int i = 0; i < board_count; i++) {
        if (name == boards[i].name) return i + 1;
    }
    return 0;
}

// combined_board_slot(game, slot, char text[256]): board select's board of a guest game (2 MP2, 1 MP1) in a slot (MP2's
// 0 to 5, MP1's 0 to 7, each game's own order), its text in text and its guest number (0: not made yet); -1, without
// that game's ROM or past its boards, for none.
extern "C" void combined_board_slot(uint8_t* rdram, recomp_context* ctx) {
    const int game = (int)(int32_t)ctx->r4;
    const int slot = (int)(int32_t)ctx->r5;
    const gpr text = ctx->r6;
    std::string s;
    int guest = 0;
    if (game == 2) {
        if (guests[G_MP2].rom.empty() || slot < 0 || slot >= 6) {
            ctx->r2 = (gpr)(int64_t)-1;
            return;
        }
        s = guest_message(guests[G_MP2], slots[slot].message);
        // Its name (in MP2's 0x06, which guest_message makes 0x02, to the last 0x19 before the difficulty: Bowser Land's
        // two words are each in it) and its difficulty (0x04, made 0x03, to the line's end, its stars past a 0x19) in
        // MP3's look.
        if (s.size() > 2 && s[1] == '\x02') {
            const size_t end = s.rfind('\x19', s.find('\x03'));
            if (end != std::string::npos) {
                std::string name = s.substr(2, end - 2);
                name.erase(std::remove_if(name.begin(), name.end(), [](char c) { return c == '\x02' || c == '\x19'; }), name.end());
                s = std::string("\x0B") + NAME_START + name + LOOK_END + s.substr(end + 1);
            }
        }
        const size_t difficulty = s.find('\x03');
        if (difficulty != std::string::npos) {
            size_t end = s.find('\x0A', difficulty);
            if (end == std::string::npos) end = s.size();
            std::string line = s.substr(difficulty + 1, end - difficulty - 1);
            line.erase(std::remove(line.begin(), line.end(), '\x19'), line.end());
            s = s.substr(0, difficulty) + DIFFICULTY_START + line + LOOK_END + s.substr(end);
        }
        for (int i = 0; i < board_count; i++) {
            if (std::strcmp(boards[i].name, slots[slot].name) == 0) guest = i + 1;
        }
    } else {
        const Mp1Boards& mp1 = mp1_boards();
        if (game != 1 || !mp1.read || slot < 0 || slot >= MP1_BOARDS) {
            ctx->r2 = (gpr)(int64_t)-1;
            return;
        }
        s = mp1.text[slot];
        for (int i = 0; i < board_count; i++) {
            if (std::strcmp(boards[i].name, mp1_names[slot]) == 0) guest = i + 1;
        }
    }
    if (s.size() > 255) s.resize(255);
    for (size_t i = 0; i < s.size(); i++) MEM_B(i, text) = (int8_t)s[i];
    MEM_B(s.size(), text) = 0;
    ctx->r2 = guest;
}

namespace {
    // The picture of a guest game's board (as combined_board_slot numbers them) as MP3's board select shows its own,
    // an MP3 sprite file of one image; null for none. MP2's is its own board select's (64x48, a sprite file MP3 reads
    // as it is), MP1's its own's (128x64, put together from its model's four textures).
    const std::vector<uint8_t>* board_picture_file(int game, int slot) {
        const std::vector<uint8_t>* file = nullptr;
        if (game == 2 && slot >= 0 && slot < 6) {
            static std::vector<uint8_t> mp2_pictures[6];
            static bool mp2_read[6];
            if (!mp2_read[slot] && !guests[G_MP2].rom.empty()) {
                mp2_read[slot] = true;
                mp2_pictures[slot] = mainfs::file(guests[G_MP2].rom, guests[G_MP2].mainfs, 9, slots[slot].picture);
                if (mp2_pictures[slot].size() < 0x30) {
                    fprintf(stderr, "[combined] boards: MP2's picture of %s could not be read\n", slots[slot].name);
                    mp2_pictures[slot].clear();
                }
            }
            file = &mp2_pictures[slot];
        } else if (game == 1 && slot >= 0 && slot < MP1_BOARDS) {
            file = &mp1_boards().picture[slot];
        }
        return file == nullptr || file->empty() ? nullptr : file;
    }

    // A sprite file's image (RGBA16, the MP2 pictures', or RGBA32, the MP1 ones') as RGBA32 bytes, its width and
    // height; empty for any other.
    std::vector<uint8_t> sprite_rgba(const std::vector<uint8_t>& f, int& w, int& h) {
        auto u16 = [&](size_t at) { return (uint32_t)(f[at] << 8 | f[at + 1]); };
        if (f.size() < 0x24) return {};
        w = (int)u16(0x14);
        h = (int)u16(0x16);
        const uint32_t format = u16(0x18), at = u16(0x20) << 16 | u16(0x22);
        const size_t n = (size_t)w * h;
        std::vector<uint8_t> out(n * 4);
        if (format == 0x20 && at + n * 4 <= f.size()) {
            std::copy(f.begin() + at, f.begin() + at + n * 4, out.begin());
        } else if (format == 0x10 && at + n * 2 <= f.size()) {
            for (size_t i = 0; i < n; i++) {
                const uint32_t c = u16(at + 2 * i);
                out[4 * i] = (uint8_t)((c >> 11 & 31) * 255 / 31);
                out[4 * i + 1] = (uint8_t)((c >> 6 & 31) * 255 / 31);
                out[4 * i + 2] = (uint8_t)((c >> 1 & 31) * 255 / 31);
                out[4 * i + 3] = (c & 1) ? 255 : 0;
            }
        } else {
            return {};
        }
        return out;
    }
}

// The Mini-Game Room's guest books read their words with these (src/room_books.h).
std::string combined_guest_message(int game, int id) {
    return guest_message(guests[game == 1 ? G_MP1 : G_MP2], id);
}
int combined_guest_half(int game, uint32_t at) {
    return half(guests[game == 1 ? G_MP1 : G_MP2], at);
}

// combined_board_picture(game, slot, dst): the picture of a guest game's board (as combined_board_slot numbers them) as
// MP3's board select shows its own (board_picture_file), an MP3 sprite file of one image written at dst; its size in
// bytes, 0 for none. dst 0: the size alone, to allocate.
extern "C" void combined_board_picture(uint8_t* rdram, recomp_context* ctx) {
    const std::vector<uint8_t>* file = board_picture_file((int)(int32_t)ctx->r4, (int)(int32_t)ctx->r5);
    const gpr dst = ctx->r6;
    if (file == nullptr) {
        ctx->r2 = 0;
        return;
    }
    ctx->r2 = (gpr)(int32_t)file->size();
    if ((uint32_t)dst != 0) {
        for (size_t i = 0; i < file->size(); i++) MEM_B(i, dst) = (int8_t)(*file)[i];
    }
}

// combined_results_picture(frame, dst): the thumbnail of the guest board MP3 plays (party_board) on MP3's end-of-game
// Results (mp3-patches/results.c), where an MP3 board shows its own: its board select picture (board_picture_file),
// cropped to fill, inside the 4 px rounded frame of MP3's thumbnail at frame (Chilly Waters', a CI8 sprite file as
// MP3's file has it), the frame's outer line in the board's game's colour (MP1's orange, MP2's green), its inner line
// light and the rest dark. An MP3 sprite file of MP3's thumbnail's size (100x46) written at dst; its size in bytes, 0
// with no guest board. dst 0: the size alone, to allocate.
extern "C" void combined_results_picture(uint8_t* rdram, recomp_context* ctx) {
    const int guest = party_board(rdram);
    const gpr frame = ctx->r4, dst = ctx->r5;
    ctx->r2 = 0;
    if (!playable(guest) || (uint32_t)frame == 0) return;
    const BoardEntry& board = boards[guest - 1];
    const bool mp1 = game_of(board).game == combined_roms::MP1;
    int slot = -1;
    if (mp1) {
        for (int i = 0; i < MP1_BOARDS; i++) {
            if (std::strcmp(board.name, mp1_names[i]) == 0) slot = i;
        }
    } else {
        for (int i = 0; i < 6; i++) {
            if (std::strcmp(board.name, slots[i].name) == 0) slot = i;
        }
    }
    const std::vector<uint8_t>* file = board_picture_file(mp1 ? 1 : 2, slot);
    int pw = 0, ph = 0;
    const std::vector<uint8_t> picture = file != nullptr ? sprite_rgba(*file, pw, ph) : std::vector<uint8_t>{};
    auto byte = [&](uint32_t at) { return (uint32_t)(uint8_t)MEM_B(at, frame); };
    auto half = [&](uint32_t at) { return byte(at) << 8 | byte(at + 1); };
    auto word = [&](uint32_t at) { return half(at) << 16 | half(at + 2); };
    const int w = (int)half(0x14), h = (int)half(0x16);
    if (picture.empty() || pw <= 0 || ph <= 0 || half(0x18) != 8 || w != 100 || h != 46) {
        fprintf(stderr, "[combined] boards: no Results picture for %s\n", board.name);
        return;
    }
    const uint32_t pixels = word(0x20), palette = word(0x0C);
    const uint8_t colour[3] = { (uint8_t)(mp1 ? 240 : 0), (uint8_t)(mp1 ? 120 : 170), (uint8_t)(mp1 ? 0 : 60) };
    constexpr int FRAME = 4;
    const int iw = w - 2 * FRAME, ih = h - 2 * FRAME;
    // The picture scaled to cover the inside, its middle kept (bilinear).
    const float scale = std::max((float)iw / pw, (float)ih / ph);
    const float left = (pw * scale - iw) / 2, top = (ph * scale - ih) / 2;
    std::vector<uint8_t> rgba((size_t)w * h * 4);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            uint8_t* o = &rgba[((size_t)y * w + x) * 4];
            const int ring = std::min({ x, y, w - 1 - x, h - 1 - y });
            if (ring >= FRAME) {
                const float sx = std::clamp((x - FRAME + left + 0.5f) / scale - 0.5f, 0.0f, (float)pw - 1);
                const float sy = std::clamp((y - FRAME + top + 0.5f) / scale - 0.5f, 0.0f, (float)ph - 1);
                const int x0 = (int)sx, y0 = (int)sy, x1 = std::min(x0 + 1, pw - 1), y1 = std::min(y0 + 1, ph - 1);
                const float fx = sx - x0, fy = sy - y0;
                for (int c = 0; c < 3; c++) {
                    auto at = [&](int px, int py) { return (float)picture[((size_t)py * pw + px) * 4 + c]; };
                    const float v = (at(x0, y0) * (1 - fx) + at(x1, y0) * fx) * (1 - fy) +
                                    (at(x0, y1) * (1 - fx) + at(x1, y1) * fx) * fy;
                    o[c] = (uint8_t)std::lround(v);
                }
                o[3] = 255;
                continue;
            }
            const uint32_t c = half(palette + 2 * byte(pixels + (uint32_t)(y * w + x)));
            if ((c & 1) == 0) continue; // outside the rounded corners
            for (int k = 0; k < 3; k++) {
                o[k] = ring == 0   ? colour[k]
                       : ring == 1 ? (uint8_t)std::min(255, colour[k] + 110)
                                   : (uint8_t)(colour[k] * 6 / 10);
            }
            o[3] = 255;
        }
    }
    const std::vector<uint8_t> out = mainfs::sprite_file(w, h, rgba);
    ctx->r2 = (gpr)(int32_t)out.size();
    if ((uint32_t)dst != 0) {
        for (size_t i = 0; i < out.size(); i++) MEM_B(i, dst) = (int8_t)out[i];
    }
}

// combined_board_name_picture(guest, dst): a guest board's name (its number, 1-based) as file select's Party Mode panel
// shows MP3's boards' (mp3-patches/file_select.c), in MP3's own letters (panel_names.h): an MP3 sprite file of one
// image, 76 wide and 8 high, or 17 with two lines, written at dst; its size in bytes, 0 for none. dst 0: the size
// alone, to allocate. The board's own ROM is not read: a party saved with it keeps its board's name without it.
extern "C" void combined_board_name_picture(uint8_t* rdram, recomp_context* ctx) {
    const int guest = (int)(int32_t)ctx->r4;
    const gpr dst = ctx->r5;
    ctx->r2 = 0;
    const char* name = guest >= 1 && guest <= board_count ? panel_names::name_of(boards[guest - 1].name) : nullptr;
    if (name == nullptr) return;
    const std::span<const uint8_t> rom = recomp::get_rom(); // MP3's, viewed where it is
    const std::vector<uint8_t> file = panel_names::picture([rom](size_t at, size_t n) {
        if (at >= rom.size()) return std::vector<uint8_t>{};
        return std::vector<uint8_t>(rom.begin() + at, rom.begin() + std::min(at + n, rom.size()));
    }, name);
    if (file.empty()) {
        fprintf(stderr, "[combined] boards: no file select name for %s\n", boards[guest - 1].name);
        return;
    }
    ctx->r2 = (gpr)(int32_t)file.size();
    if ((uint32_t)dst != 0) {
        for (size_t i = 0; i < file.size(); i++) MEM_B(i, dst) = (int8_t)file[i];
    }
}

// combined_board_message(id, char text[256]): the guest board's game's message id as MP3's window draws it, for its own
// events (a 0x11 in it is MP3's insert 0: the caller gives the player's name). 0, with no guest board. With 0x10000 in
// id, an MP1 message's 0x11 is kept, MP3's insert 0 too (the caller gives the number MP1's code puts there). The board
// is the party's (party_board), not board select's pick: a party continued after the program restarts has no pick, and
// every line of its board's events was empty then (issue 210: Pirate Land's Thwomp asked nothing and let nobody by).
// With 0x20000 the message is MP1's on any board, MP3's own too: the Event Block's words.
extern "C" void combined_board_message(uint8_t* rdram, recomp_context* ctx) {
    const int id = (int)(int32_t)ctx->r4 & 0xFFFF;
    const bool insert = ((int32_t)ctx->r4 & 0x10000) != 0;
    const gpr text = ctx->r5;
    const int party = party_board(rdram);
    const int board = party != 0 ? party : chosen;
    const bool mp1 = ((int32_t)ctx->r4 & 0x20000) != 0;
    if (mp1 ? guests[G_MP1].rom.empty() : !playable(board)) {
        MEM_B(0, text) = 0;
        ctx->r2 = 0;
        return;
    }
    std::string s = guest_message(mp1 ? guests[G_MP1] : game_of(boards[board - 1]), id, insert);
    if (s.size() > 255) s.resize(255);
    for (size_t i = 0; i < s.size(); i++) MEM_B(i, text) = (int8_t)s[i];
    MEM_B(s.size(), text) = 0;
    ctx->r2 = 1;
}

// combined_board_sound(fx): MP3's sound effect that plays MP2's effect fx, or MP1's FX ID fx & 0xFFFF with 0x10000 set,
// for a guest board's own events; -1, with no such ROM or an effect not in guest_sounds or mp1_sounds (merge_sfx).
// 0x10000 alone asks whether MP1's are there: 0 if so, -1 if not.
extern "C" void combined_board_sound(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int arg = (int)(int32_t)ctx->r4, fx = arg & 0xFFFF;
    const bool from_mp1 = (arg & 0x10000) != 0;
    if (arg == 0x10000) {
        ctx->r2 = (gpr)(int64_t)(mp1_sfx_base >= 0 ? 0 : -1);
        return;
    }
    const int base = from_mp1 ? mp1_sfx_base : sfx_base, count = (int)(from_mp1 ? mp1_sounds : guest_sounds).size();
    const std::vector<uint16_t>& list = from_mp1 ? mp1_sounds : guest_sounds;
    ctx->r2 = (gpr)(int64_t)-1;
    for (int i = 0; base >= 0 && i < count; i++) {
        if (list[i] == fx) ctx->r2 = base + i;
    }
    if ((int64_t)ctx->r2 < 0 && base >= 0) {
        fprintf(stderr, "[combined] boards: %s's sound effect 0x%X isn't one of src/boards.cpp's %s\n",
            from_mp1 ? "MP1" : "MP2", fx, from_mp1 ? "mp1_board_sounds" : "board_sounds");
    } else if (tracing) {
        const double at = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        fprintf(stderr, "[combined] %.3f s: board sound: %s's 0x%X as MP3's 0x%X\n", at, from_mp1 ? "MP1" : "MP2", fx,
            (int)(int64_t)ctx->r2);
        fflush(stderr);
    }
}

// combined_board_pick(guest): board select's pick, the guest board for the party (0: MP3's own), but for a test's.
extern "C" void combined_board_pick(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int guest = (int)(int32_t)ctx->r4;
    if (!forced && guest >= 0 && guest <= board_count) {
        chosen = guest;
        fprintf(stderr, "[combined] boards: picked %s\n", chosen ? boards[chosen - 1].name : "MP3's own");
    }
}

// The party's options, as party setup's rows set them, are kept in src/party_options.cpp.
using combined_party_options::BLOCK_BITS;
using combined_party_options::MP1_BOARD_BITS;
// The rows of the page (mp3-patches/party_options.c), a bit each: MP1's six blocks as their options' bits, then an MP1
// board's items, its item shops and battle spaces (the options' bits 6 and 7, one up), a guest board's Game Guy spaces,
// duels on any turn, the Bowser Bomb, and the party items.
constexpr int ITEMS_ROW = 0x40;
constexpr int GAME_GUY_ROW = 0x200;
constexpr int DUELS_ROW = 0x400;
constexpr int BOMB_ROW = 0x800;
constexpr int PARTY_ITEMS_SHIFT = 12;
constexpr int PARTY_ITEMS_ROWS = combined_party_options::PARTY_ITEM_BITS << PARTY_ITEMS_SHIFT;
constexpr int ROWS_SHIFT = 17; // the rows the board has, a bit each as the options', above them

static int rows_of(int options) {
    return (options & BLOCK_BITS) | (options & MP1_BOARD_BITS & ~BLOCK_BITS) << 1;
}

static int options_from(int rows) {
    return (rows & BLOCK_BITS) | (rows >> 1 & MP1_BOARD_BITS & ~BLOCK_BITS);
}

static fresh_start::Keep keep(chosen); // for rewind and a start over to put back (rewind_state.h)

// An online match starts (src/combined.cpp's combined_use_own_files, on every PC before its first frame): the board is as
// in a program just started. A match can start in one that has played a party already, and what that party left differs
// from PC to PC. Within the match everyone's presses set it alike.
void combined_boards_match_starts() {
    if (!forced) chosen = 0;
}

static bool mp1_board(int id) {
    return playable(id) && game_of(boards[id - 1]).game == combined_roms::MP1;
}

// Those of a board's kind: guest board id's (1-based), or MP3's own (0); and the options such a board can have.
static int options_of(int id) {
    const combined_party_options::Options& options = combined_party_options::now();
    return mp1_board(id) ? options.mp1 : options.others;
}

static int option_bits(int id) {
    return mp1_board(id) ? MP1_BOARD_BITS : BLOCK_BITS;
}

// combined_mp1_options(set): the options party setup shows for the board picked, set to set first where set is 0 or
// more, a bit for each of its rows (rows_of, ITEMS_ROW and the rest). The rows the board has are with them, from ROWS_SHIFT
// up: MP1's with its ROM, whose blocks they are, the Bomb's with MP2's, whose minigames hand it out, the Game Guy spaces'
// on a guest board, as MP3's have their own, and the duels' always. The party items' are always there too, and not among
// them, as 32 bits have no room. The shops' row and theirs are as they were chosen with the items off too: the page locks
// them.
extern "C" void combined_mp1_options(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int set = (int)(int32_t)ctx->r4;
    const int bits = guests[G_MP1].rom.empty() ? 0 : option_bits(chosen);
    const int items = bits != 0 && mp1_board(chosen) ? ITEMS_ROW : 0;
    const int bomb = guests[G_MP2].rom.empty() ? 0 : BOMB_ROW;
    const int game_guy = playable(chosen) ? GAME_GUY_ROW : 0;
    if (set >= 0) {
        combined_party_options::Options options = combined_party_options::now();
        int& own = mp1_board(chosen) ? options.mp1 : options.others;
        if (bits != 0) own = options_from(set) & bits;
        if (items != 0) options.items = (set & ITEMS_ROW) != 0;
        if (bomb != 0) options.bomb = (set & BOMB_ROW) != 0;
        if (game_guy != 0) options.game_guy = (set & GAME_GUY_ROW) != 0;
        options.duels = (set & DUELS_ROW) != 0;
        options.party_items = (set & PARTY_ITEMS_ROWS) >> PARTY_ITEMS_SHIFT;
        if (options != combined_party_options::now()) {
            fprintf(stderr, "[combined] boards: party setup's options: 0x%X on MP1's boards, 0x%X on MP2's and MP3's, the"
                " Bowser Bomb %s, MP1's boards' items %s, Game Guy spaces %s, duels on any turn %s, party items 0x%X\n",
                options.mp1, options.others, options.bomb ? "on" : "off", options.items ? "on" : "off",
                options.game_guy ? "on" : "off", options.duels ? "on" : "off", options.party_items);
            combined_party_options::set(options);
        }
    }
    const combined_party_options::Options& now = combined_party_options::now();
    const int on = rows_of(options_of(chosen) & bits) | (now.items ? items : 0) | (now.bomb ? bomb : 0) |
        (now.game_guy ? game_guy : 0) | (now.duels ? DUELS_ROW : 0) | now.party_items << PARTY_ITEMS_SHIFT;
    ctx->r2 = (gpr)(on | (rows_of(bits) | items | bomb | game_guy | DUELS_ROW) << ROWS_SHIFT);
}

// What party setup asks for on guest board id or MP3's own (0), a bit each: the options as src/party_options.cpp has
// them, whether an MP1 board has its items (ASKED_ITEMS, always there on the others), a guest board its Game Guy spaces,
// and any board duels on any turn and the party items. A test's COMBINED_MP1_OPTIONS, names among event, speed, slow, warp,
// plus, minus, shop, battle, items, gameguy, duels, and the party items dash, flower, pipe, superwarp and dicepick, each
// with a - before it to turn it off, changes them.
constexpr int SHOP_BIT = 0x40;
constexpr int ASKED_ITEMS = 0x100;
constexpr int ASKED_GAME_GUY = 0x200;
constexpr int ASKED_DUELS = 0x400;
constexpr int ASKED_PARTY_ITEMS_SHIFT = 11;
constexpr int ASKED_PARTY_ITEMS = combined_party_options::PARTY_ITEM_BITS << ASKED_PARTY_ITEMS_SHIFT;
static int asked_options(int id) {
    static const char* const names[] = { "event", "speed", "slow", "warp", "plus", "minus", "shop", "battle", "items",
        "gameguy", "duels", "dash", "flower", "pipe", "superwarp", "dicepick" };
    const combined_party_options::Options& now = combined_party_options::now();
    int options = options_of(id) | (now.items ? ASKED_ITEMS : 0) | (now.game_guy ? ASKED_GAME_GUY : 0) |
        (now.duels ? ASKED_DUELS : 0) | now.party_items << ASKED_PARTY_ITEMS_SHIFT;
    if (const char* test = std::getenv("COMBINED_MP1_OPTIONS")) {
        std::string list(test);
        size_t at = 0;
        while (at < list.size()) {
            size_t end = list.find_first_of(", ", at);
            if (end == std::string::npos) end = list.size();
            std::string name = list.substr(at, end - at);
            const bool off = !name.empty() && name[0] == '-';
            if (off) name.erase(0, 1);
            for (size_t i = 0; i < std::size(names); i++) {
                if (name == names[i]) options = off ? options & ~(1 << i) : options | (1 << i);
            }
            at = end + 1;
        }
    }
    if (!playable(id)) options &= ~ASKED_GAME_GUY;
    return mp1_board(id) ? options : (options & (option_bits(id) | ASKED_GAME_GUY | ASKED_DUELS | ASKED_PARTY_ITEMS)) |
        ASKED_ITEMS;
}

// The party's MP1 options, for guest board id or MP3's own (0), as mp3-patches/boards.c's MP1_OPTIONS: MP1's Event
// Block (0x01), its Speed (0x02) and Slow (0x04) blocks, Warp (0x08), Plus (0x10) and Minus (0x20) blocks, and on an
// MP1 board the item shops (0x40, mp1_shops) and battle spaces (0x80, mp1_battles), as party setup's rows have them
// (asked_options), and no shops while its items are off. A test's COMBINED_EVENT_BLOCK (koopa, boo or bowser) has the Event Block
// found at every landing, with that outcome (0x100, and the outcome's number, 1 to 3, at 0x200), and COMBINED_MP1_BLOCK (plus, minus, speed, slow or
// warp) makes every roll that block, where the options have it (its number, 1 to 5, at 0x800).
static int mp1_options(int id) {
    if (guests[G_MP1].rom.empty()) return 0;
    int options = asked_options(id);
    options &= options & ASKED_ITEMS ? MP1_BOARD_BITS : MP1_BOARD_BITS & ~SHOP_BIT;
    if (const char* test = std::getenv("COMBINED_EVENT_BLOCK")) {
        static const char* const outcomes[] = { "koopa", "boo", "bowser" };
        for (int i = 0; i < 3; i++) {
            if (std::string(test) == outcomes[i]) options |= 0x100 | ((i + 1) << 9);
        }
    }
    if (const char* test = std::getenv("COMBINED_MP1_BLOCK")) {
        static const char* const blocks[] = { "plus", "minus", "speed", "slow", "warp" };
        for (int i = 0; i < 5; i++) {
            if (std::string(test) == blocks[i]) options |= (i + 1) << 11;
        }
    }
    static int said = -1; // asked at every landing and roll: a line when they change
    if (options != said) {
        fprintf(stderr, "[combined] boards: MP1's options 0x%X\n", options);
        said = options;
    }
    return options;
}

// combined_mp1_blocks(what): what MP1's blocks need on any board, MP3's own too (mp3-patches/boards.c): 0 the party's
// options (mp1_options), a test's bits with them; 1 where MP1's own files are, 0 without its ROM; 2 whether party setup
// has the Bowser Bomb off, for the party begun now; 3 whether it has an MP1 board's items off, 4 a guest board's Game Guy
// spaces on and 5 duels on any turn on, for it too; 6 the party items it has on, a bit each.
extern "C" void combined_mp1_blocks(uint8_t* rdram, recomp_context* ctx) {
    const Guest& g = guests[G_MP1];
    if ((int32_t)ctx->r4 == 1) {
        ctx->r2 = g.rom.empty() ? 0 : (gpr)(int32_t)(g.base + g.mainfs);
        return;
    }
    if ((int32_t)ctx->r4 == 2) {
        ctx->r2 = combined_party_options::now().bomb ? 0 : 1;
        return;
    }
    if ((int32_t)ctx->r4 == 3) {
        ctx->r2 = asked_options(party_board(rdram)) & ASKED_ITEMS ? 0 : 1;
        return;
    }
    if ((int32_t)ctx->r4 == 4) {
        ctx->r2 = asked_options(party_board(rdram)) & ASKED_GAME_GUY ? 1 : 0;
        return;
    }
    if ((int32_t)ctx->r4 == 5) {
        ctx->r2 = asked_options(party_board(rdram)) & ASKED_DUELS ? 1 : 0;
        return;
    }
    if ((int32_t)ctx->r4 == 6) {
        ctx->r2 = (asked_options(party_board(rdram)) & ASKED_PARTY_ITEMS) >> ASKED_PARTY_ITEMS_SHIFT;
        return;
    }
    ctx->r2 = (gpr)mp1_options(party_board(rdram));
}

// combined_board_info(GuestBoard* out, guest): guest board guest's data (1-based, the one the party saved), in
// mp3-patches/boards.c's GuestBoard; 0, with no MP2 ROM or no such board.
extern "C" void combined_board_info(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    const int id = (int)(int32_t)ctx->r5;
    ctx->r2 = 0;
    if (!playable(id)) return;
    const BoardEntry& b = boards[id - 1];
    const Guest& g = game_of(b);
    auto h = [&](int offset, int16_t value) { MEM_H(offset, out) = value; };
    auto half = [&](uint32_t a) { return ::half(g, a); };

    const uint32_t own_bg = board_bg[id - 1];
    MEM_W(0x00, out) = own_bg != 0 ? own_bg : g.base + g.hvqfs;
    MEM_W(0x04, out) = g.base + g.mainfs;
    h(0x08, own_bg != 0 ? 0 : b.bg);
    h(0x658, own_bg != 0 ? board_map_in_bg[id - 1] : b.game == G_MP1 ? -1 : b.map_bg);
    h(0x65C, own_bg != 0 ? board_results_in_bg[id - 1] : b.game == G_MP1 ? -1 : results_bg(b));
    MEM_W(0x660, out) = board_logo(b);
    h(0x0A, g.board_dir);
    h(0x0C, b.board_file);
    h(0x0E, b.star_count);
    for (uint32_t i = 0; i < 8; i++) {
        h(0x10 + i * 2, i >= b.star_count ? -1 : b.stars_at != 0 ? half(b.overlay_rom + b.stars_at + i * 2) : b.star_places[i]);
        h(0x20 + i * 2, i >= b.star_count ? -1 : b.toads_at != 0 ? half(b.overlay_rom + b.toads_at + i * 2) : b.toad_places[i]);
    }
    h(0x30, b.boo_count);
    h(0x36, b.bank_count);
    h(0x40, b.shop_count);
    for (uint32_t i = 0; i < 2; i++) {
        h(0x32 + i * 2, i < b.boo_count ? half(b.overlay_rom + b.boos_at + i * 2) : -1);
        h(0x38 + i * 2, i < b.bank_count ? half(b.overlay_rom + b.banks_at + i * 2) : -1);
        h(0x3C + i * 2, i < b.bank_count ? half(b.overlay_rom + b.bank_coins_at + i * 2) : -1);
        h(0x42 + i * 2, i < b.shop_count ? half(b.overlay_rom + b.shops_at + i * 2) : -1);
    }
    h(0x48, guest_songs[id - 1]);
    h(0x65A, guest_event_songs[id - 1]);
    h(0x664, guest_star_songs[id - 1]);
    const char* start = std::getenv("COMBINED_BOARD_START"); // a test's: the players start one space before it
    const char* key = std::getenv("COMBINED_BOARD_KEY"); // and every player with a Skeleton Key
    const char* coins = std::getenv("COMBINED_BOARD_COINS"); // and 40 coins
    const char* happen = std::getenv("COMBINED_BOARD_HAPPEN"); // and its blue spaces ? ones
    const char* bomb = std::getenv("COMBINED_BOARD_BOMB"); // and the first player with a Bowser Bomb
    h(0x4A, start != nullptr ? (int16_t)((std::strtol(start, nullptr, 0) & 0x7FF) | (key != nullptr ? 0x4000 : 0) |
        (coins != nullptr ? 0x2000 : 0) | (happen != nullptr ? 0x1000 : 0) | (bomb != nullptr ? 0x0800 : 0)) : -1);

    auto events = read_events(b);
    h(0x670, 0);
    for (const auto& added : mp1_shops) {
        if (std::strcmp(added.name, b.name) != 0) continue;
        int n = 0;
        for (const auto& shop : added.shops) {
            if (shop.space < 0 || events.size() >= 96) continue; // boards.c's GUEST_EVENTS
            h(0x672 + n * 2, shop.space);
            const float at[3] = { shop.x, shop.y, shop.z };
            for (int k = 0; k < 3; k++) {
                uint32_t bits;
                std::memcpy(&bits, &at[k], 4);
                MEM_W(0x678 + n * 12 + k * 4, out) = bits;
            }
            Event e{};
            e.space = shop.space;
            e.kind = SHOP;
            events.push_back(e);
            n++;
        }
        h(0x670, (int16_t)n);
    }
    const bool mp2_pictures = !guests[G_MP2].rom.empty(); // a battle space's picture is MP2's
    for (int i = 0; i < 4; i++) h(0x690 + i * 2, battles_of(mp2_pictures ? b.name : "")[i]);
    for (int i = 0; i < 2; i++) h(0x69C + i * 2, game_guys_of(b.name)[i]);
    // MP2's files, for that picture and the players' costumes (combined_board_costume)
    MEM_W(0x698, out) = mp2_pictures ? guests[G_MP2].base + guests[G_MP2].mainfs : 0;
    h(0x46, (int16_t)events.size());
    int counts[9]{};
    for (size_t i = 0; i < events.size(); i++) {
        const Event& e = events[i];
        const gpr at = out + 0x4C + i * 16;
        MEM_H(0x00, at) = e.space;
        MEM_H(0x02, at) = e.kind;
        MEM_H(0x04, at) = e.act;
        MEM_H(0x06, at) = e.exec;
        MEM_H(0x08, at) = e.a;
        MEM_H(0x0A, at) = e.b;
        MEM_W(0x0C, at) = e.fn;
        counts[e.kind]++;
    }
    h(0x64C, g.game == combined_roms::MP1 ? 2 : 1);
    h(0x64E, (int16_t)((std::getenv("COMBINED_BOARD_BONUS") != nullptr ? 0x4000 : 0) | // a test's: MP3's Bonus on
        (std::getenv("COMBINED_BOARD_TOADS") != nullptr ? 0x8000 : 0) | // and MP2's fake Toad
        // and MP2's Baby Bowser
        (g.game != combined_roms::MP1 && std::getenv("COMBINED_BOARD_BABY") != nullptr ? 0x1000 : 0) |
        // and Horror Land's night, Bowser Land's parade at the first round or Space Land's speed traps
        (g.game != combined_roms::MP1 && (std::getenv("COMBINED_BOARD_NIGHT") != nullptr ||
            std::getenv("COMBINED_BOARD_PARADE") != nullptr || std::getenv("COMBINED_BOARD_TRAP") != nullptr) ?
            0x2000 : 0) |
        // and Eternal Star's six Stars won
        (std::strcmp(b.name, "mp1-eternal-star") == 0 && std::getenv("COMBINED_BOARD_STARS") != nullptr ? 0x2000 : 0)));
    MEM_W(0x650, out) = g.base;
    MEM_W(0x654, out) = g.base + g.models;
    MEM_W(0x668, out) = b.game == G_MP1 ? mp1_signs[0] : 0;
    MEM_W(0x66C, out) = b.game == G_MP1 ? mp1_signs[1] : 0;
    fprintf(stderr, "[combined] boards: %s: %zu events (%d joins, %d forks, %d stars, %d Boos, %d banks, %d shops, %d gates, %d its own)\n",
        b.name, events.size(), counts[MERGE], counts[SPLIT], counts[STAR], counts[BOO], counts[BANK], counts[SHOP],
        counts[GATE], counts[OWN]);
    // The spaces of its Boos, banks, shops and Stars, where a test starts the players (COMBINED_BOARD_START)
    std::string places;
    for (const Event& e : events) {
        if (e.kind == BOO || e.kind == BANK || e.kind == SHOP || e.kind == STAR) {
            places += std::string(places.empty() ? "" : ", ") +
                (e.kind == BOO ? "Boo " : e.kind == BANK ? "bank " : e.kind == SHOP ? "shop " : "Star ") +
                std::to_string(e.space);
        }
    }
    fprintf(stderr, "[combined] boards: %s: %s\n", b.name, places.empty() ? "no Boo, bank or shop" : places.c_str());
    ctx->r2 = 1;
}
