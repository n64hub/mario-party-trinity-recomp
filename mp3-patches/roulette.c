// The combined program's: MP3's minigame roulette, each kind's list (free-for-all, 1 vs 3, 2 vs 2, item, battle and
// duel) drawn from one pool of the kind, MP3's minigames of that kind, MP2's and MP1's, each by its own name, so the
// one it lands on is the one played (src/combined.cpp plays an MP2 or MP1 one). tools/build.sh adds this file to MP3's
// patches for the combined program only.
//
// The two functions are lib/marioparty3's (src/overlays/ovl_80_shared_board/F2910.c), as they are but for that:
// MBMgCallListCreate fills the list (up to 5, D_80102C08), each pick drawn again while it is one the list has already,
// one of the last ones played of its kind (MP3's history, D_800CC4A0's recentMinigames, as many as MP3 forbids) or
// one MP3 keeps out of the first turns; MBMgCallListExec turns the cursor, lands, adds the pick to the history and
// sets GwSystem's minigame_index (GWMgNoSet). A guest's minigame is negative in both (guest_pick): MP3's are 1 to
// 0x46 and an empty history entry -1, MP2's IDs (0x01 to 0x48) are -0x02 to -0x49 and MP1's (0x00 to 0x37) -0x4A to
// -0x80 (its 0x00 as its unused 0x01, guest_pick), so MP3's own rule keeps a recent one out as it does its own. On
// landing on one, the minigame_index is the first of MP3's own list of the kind, which its board and results read for
// the kind, and the natives tell combined.cpp which game's minigame to play.
//
// Each entry has its game's logo at its right, read from that game's ROM (src/logos.cpp's combined_logo): a sprite
// group of the list's own, each member following its entry's window as it opens, spins and lands (its centre and
// scale, each frame), killed with the list (MBMgCallClose, patched here for it).

#include "patches.h"
#include "game/board.h"
#include "overlays/ovl_80_shared_board/F2910.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/F5E80.h"
#include "overlays/ovl_80_shared_board/101840.h"
#include "overlays/ovl_80_shared_board/10C230.h"
#include "overlays/ovl_80_shared_board/105D50.h"

// The natives (src/combined.cpp), at addresses of their own past MP3's patches/syms.ld: the pools' MP2 and MP1 parts
// for a kind (0 none, 1 the game's with MP3's, 2 without MP3's, for a test) and the minigame landed on, its game (2
// MP2, 1 MP1, 0 MP3's) and that game's ID.
s32 combined_roulette_mp2(s32 kind);
s32 combined_roulette_mp1(s32 kind);
void combined_roulette_landed(s32 game, s32 id);
__asm__(".globl combined_roulette_mp2\n combined_roulette_mp2 = 0x8F000F00\n"
        ".globl combined_roulette_landed\n combined_roulette_landed = 0x8F000F04\n"
        ".globl combined_roulette_mp1\n combined_roulette_mp1 = 0x8F000F10\n");
// src/logos.cpp's: game's logo (1 MP1, 2 MP2, 3 MP3) fit in max_w x max_h pixels as a one-image sprite file at dst,
// its size (0 none; dst NULL the size alone).
s32 combined_logo(s32 game, void* dst, s32 max_w, s32 max_h);
__asm__(".globl combined_logo\n combined_logo = 0x8F000F14\n");
// combined.cpp's: for a test (COMBINED_ROULETTE), entry i's game and minigame, (game << 16) | (ID + 1), game as
// combined_logo numbers them, the ID + 1 0 for any of the game's; 0 for none.
s32 combined_roulette_test(s32 i);
__asm__(".globl combined_roulette_test\n combined_roulette_test = 0x8F000F58\n");
// combined.cpp's: a guest's minigame (2 MP2, 1 MP1, by its ID) has come up in a party (above 0), what opens it in the
// Mini-Game Room. In an online match by the host's list, the same on every PC.
s32 combined_room_unlocked(s32 game, s32 id);
__asm__(".globl combined_room_unlocked\n combined_room_unlocked = 0x8F000F80\n");
// MP3's native (its patches/syms.ld), told the row the cursor is on while the list spins: the engine unpairs each game
// frame the cursor moves in, so the hand and the green highlight are not slid between the rows, nor up the list at the
// wrap from the last name to the first, and the highlighted name stays in its bar (#218).
void recomp_hud_cursor_at(u32 key, s32 row);

// F2910.c's.
typedef struct ItemRect {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} ItemRect;

typedef struct ItemSlotEntry {
    /* 0x00 */ s16 obj;
    /* 0x02 */ s16 x;
    /* 0x04 */ s16 y;
    /* 0x06 */ s16 w;
    /* 0x08 */ s16 h;
} ItemSlotEntry; // sizeof 0xA

typedef struct UnkData_CD0A0 {
    s16 unk_00;
    char unk_02[6];
    s8 recentMinigames[MINIGAME_TYPE_END][10];
} UnkData_CD0A0;

typedef struct Unk800CC3DC {
    char unk_00[4];
    s8 unk_04[8];
} Unk800CC3DC;

extern u32 D_800D2094_main;
extern u32 D_80100EE8_shared_board;
extern ItemRect* D_801020B0_shared_board[6];
extern u8* D_801020C8_shared_board[6]; // each kind's minigames
extern u8* D_801020E0_shared_board[6]; // with flag 0x20
extern ItemSlotEntry D_80102BD0_shared_board[5];
extern s8 D_80102C08_shared_board[5];  // the list
extern s8 D_80102C0D_shared_board;     // its kind
extern u8 D_80100E18_shared_board[];   // its length, by kind
extern u8 D_80100EEC_shared_board[];   // D_801020C8's lengths
extern u8 D_80100EF4_shared_board[];   // D_801020E0's
extern u8 D_80100E20_shared_board[];   // how many of the last played the list leaves out
extern u8 D_80100E28_shared_board[];   // with flag 0x20
extern u8 D_80100E9B_shared_board[];
extern u8 D_80100E30_shared_board[][3];
extern Unk800CC3DC D_800CC3DC_main;
extern UnkData_CD0A0 D_800CC4A0_main;
extern omObjData* D_80102C04_shared_board;
extern s16 D_80102C0E_shared_board;
extern s16 D_80102C12_shared_board;
extern u8 D_80100E84_shared_board[];
extern u8 D_80100E8C_shared_board[];
extern s8 D_80100E94_shared_board[][2];
extern u16 D_80102BD4_shared_board;
extern s16 D_80102C10_shared_board;
extern s16 D_80102C14_shared_board;
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);

void MBMgCallCursorFXPlay_000F2910(void);
void MBMgCallCursorSprCreate_000F36F4(void);
void MBMgCallListBgSprCreate_000F360C(void);
void MBMgCallListExec_000F295C(omObjData* arg0);

// MP2's minigames of each kind, by MP2's IDs (its GwSystem's chosenMinigameIndex), with their names in the games' text
// (a message's 0x0B to its 0: ' is 0x5C, - 0x3D, ! 0xC2, comma 0x82). The 4-player, 1 vs 3, 2 vs 2 and battle ones as
// its own board's roulette has them (its ROM's lists); its item and duel ones in its minigame table's order (type 4 and
// 7 there), as its board draws no list of them: a duel is its board's own (MP2's table of duel overlays by board, the
// minigame table's 0x3B to 0x40 in the same order).
//
// Every list is in ID order but for one minigame at the end of three of them, where the two games' own rooms have it
// (#718), and the Mini-Game Room, the choice of minigames and the records read these lists as they stand. MP2's rooms
// (overlays 0x5B and 0x5D, 0x801123A0 and 0x80107860 there) go through its minigame table by ID, pass over Rainbow Run
// and Dungeon Dash, and add those two after the rest. MP1's Mini-Game House has lists of its own (ROM 0xC5A14, each
// entry an ID plus 1), its 4-player one with Slot Car Derby last, a book for each of its two tracks (0x06 and 0x08).
typedef struct Mp2Minigame {
    s8 id;
    const char* name;
    u8 easy; // in the easy set too (MP3's flag 0x20)
} Mp2Minigame;

// The easy set: MP3's party setup and pause menu have a Mini-Game option, all of them or the easy ones (flag 0x20),
// and MP3 keeps a second, shorter list of each kind for it: 9 of its 20 4-player ones, 7 of 10 1 vs 3, 5 of 10 2 vs 2,
// 4 of 8 battle, 7 of 10 duel and every item one. MP2 and MP1 have no such option, so theirs are picked here (easy),
// about the same share of each kind, by what MP3's have in common: moving and at most one button, with a goal seen at
// once; left out are fast tapping, turning the stick, aiming, rhythm, long button orders and courses of jumps. MP1's
// 1-player ones are the Item kind's, and its mazes, towers, Limbo Dance and Pedal Power are left out.
static const Mp2Minigame mp2_4p[] = {
    { 0x25, "\x0BLava Tile Isle", TRUE },
    { 0x26, "\x0BHot Rope Jump", TRUE },
    { 0x27, "\x0BShell Shocked", FALSE },
    { 0x28, "\x0BToad in the Box", TRUE },
    { 0x29, "\x0BMecha\x3DMarathon", FALSE },
    { 0x2A, "\x0BRoll Call", TRUE },
    { 0x2B, "\x0B" "Abandon Ship", FALSE },
    { 0x2C, "\x0BPlatform Peril", FALSE },
    { 0x2D, "\x0BTotem Pole Pound", FALSE },
    { 0x2E, "\x0B" "Bumper Balls", TRUE },
    { 0x30, "\x0B" "Bombs Away", TRUE },
    { 0x31, "\x0BTipsy Tourney", FALSE },
    { 0x32, "\x0BHoneycomb Havoc", TRUE },
    { 0x33, "\x0BHexagon Heat", TRUE },
    { 0x34, "\x0BSkateboard Scamper", FALSE },
    { 0x35, "\x0BSlot Car Derby", FALSE },
    { 0x36, "\x0BShy Guy Says", TRUE },
    { 0x37, "\x0BSneak \x5Cn\x5C Snore", FALSE },
    { 0x45, "\x0B" "Dizzy Dancing", FALSE },
    { 0x46, "\x0BTile Driver", FALSE },
    { 0x48, "\x0B" "Deep Sea Salvage", FALSE },
};

static const Mp2Minigame mp2_1v3[] = {
    { 0x0F, "\x0B" "Bowl Over", TRUE },
    { 0x11, "\x0B" "Crane Game", TRUE },
    { 0x12, "\x0BMove to the Music", FALSE },
    { 0x13, "\x0B" "Bob\x3Domb Barrage", TRUE },
    { 0x14, "\x0BLook Away", TRUE },
    { 0x15, "\x0BShock Drop or Roll", TRUE },
    { 0x16, "\x0BLights Out", TRUE },
    { 0x17, "\x0B" "Filet Relay", FALSE },
    { 0x18, "\x0B" "Archer\x3Dival", FALSE },
    { 0x47, "\x0BQuicksand Cache", TRUE },
    { 0x10, "\x0BRainbow Run", FALSE },
};

static const Mp2Minigame mp2_2v2[] = {
    { 0x1A, "\x0BToad Bandstand", FALSE },
    { 0x1B, "\x0B" "Bobsled Run", TRUE },
    { 0x1C, "\x0BHandcar Havoc", FALSE },
    { 0x1E, "\x0B" "Balloon Burst", FALSE },
    { 0x1F, "\x0BSky Pilots", FALSE },
    { 0x20, "\x0BSpeed Hockey", TRUE },
    { 0x21, "\x0B" "Cake Factory", TRUE },
    { 0x24, "\x0BMagnet Carta", TRUE },
    { 0x42, "\x0BLooney Lumberjacks", TRUE },
    { 0x43, "\x0BTorpedo Targets", FALSE },
    { 0x44, "\x0B" "Destruction Duet", TRUE },
    { 0x23, "\x0B" "Dungeon Dash", FALSE },
};

// The last MP2_ROOM_ONLY are the Mini-Game Room's alone: Driver's Ed's five courses, a type of its own in MP2's table (5,
// one player, played from its Mini-Game modes), which no party of MP2's draws and so none here. Its one minigame, 0x39, is
// five books, as MP1's Bumper Ball Maze is three: 0x50 + the course, IDs past MP2's own, src/combined.cpp's to tell. The
// room has them on its ??? shelf (minigame_room.c's MP2_SECRET).
#define MP2_ROOM_ONLY 5
static const Mp2Minigame mp2_item[] = {
    { 0x01, "\x0B" "Bowser Slots", TRUE },
    { 0x02, "\x0BRoll Out the Barrels", TRUE },
    { 0x03, "\x0B" "Coffin Congestion", TRUE },
    { 0x04, "\x0BHammer Slammer", TRUE },
    { 0x05, "\x0BGive Me a Brake\xC2", TRUE },
    { 0x06, "\x0BMallet\x3DGo\x3DRound", TRUE },
    { 0x50, "\x0B" "Driver\x5Cs Ed 1", FALSE },
    { 0x51, "\x0B" "Driver\x5Cs Ed 2", FALSE },
    { 0x52, "\x0B" "Driver\x5Cs Ed 3", FALSE },
    { 0x53, "\x0B" "Driver\x5Cs Ed 4", FALSE },
    { 0x54, "\x0B" "Driver\x5Cs Ed 5", FALSE },
};

static const Mp2Minigame mp2_battle[] = {
    { 0x07, "\x0BGrab Bag", FALSE },
    { 0x08, "\x0B" "Bumper Balloon Cars", FALSE },
    { 0x09, "\x0BRakin\x5C \x5C" "em In", TRUE },
    { 0x0B, "\x0B" "Day at the Races", TRUE },
    { 0x0C, "\x0B" "Face Lift", FALSE },
    { 0x0D, "\x0B" "Crazy Cutters", FALSE },
    { 0x0E, "\x0BHot Bob\x3Domb", TRUE },
    { 0x41, "\x0B" "Bowser\x5Cs Big Blast", TRUE },
};

static const Mp2Minigame mp2_duel[] = {
    { 0x3B, "\x0BQuick Draw Corks", TRUE },
    { 0x3C, "\x0BSaber Slashes", FALSE },
    { 0x3D, "\x0BMushroom Brew", TRUE },
    { 0x3E, "\x0BTime Bomb", TRUE },
    { 0x3F, "\x0BPsychic Safari", FALSE },
    { 0x40, "\x0BRock\x82 Paper\x82 Mario", TRUE },
};

// MP2's of a kind that a party's roulette draws from.
static const Mp2Minigame* mp2_pool(s32 kind, s32* count) {
    switch (kind) {
        case MINIGAME_4P:
            *count = ARRAY_COUNT(mp2_4p);
            return mp2_4p;
        case MINIGAME_1V3:
            *count = ARRAY_COUNT(mp2_1v3);
            return mp2_1v3;
        case MINIGAME_2V2:
            *count = ARRAY_COUNT(mp2_2v2);
            return mp2_2v2;
        case MINIGAME_ITEM:
            *count = ARRAY_COUNT(mp2_item) - MP2_ROOM_ONLY;
            return mp2_item;
        case MINIGAME_BATTLE:
            *count = ARRAY_COUNT(mp2_battle);
            return mp2_battle;
        case MINIGAME_1V1:
            *count = ARRAY_COUNT(mp2_duel);
            return mp2_duel;
    }
    *count = 0;
    return NULL;
}

// And all of MP2's of a kind, the Mini-Game Room's own with them. Not static: mp3-patches/minigame_room.c fills the room's
// shelves from these, and mp3-patches/records.c finds its lines' names.
const Mp2Minigame* mp2_room_pool(s32 kind, s32* count) {
    const Mp2Minigame* pool = mp2_pool(kind, count);
    if (pool == mp2_item) {
        *count += MP2_ROOM_ONLY;
    }
    return pool;
}

// MP1's of the 4-player, 1 vs 3 and 2 vs 2 kinds, and its 1-player ones as Item minigames (one player plays, for MP1's
// coins and no item: src/combined.cpp's handover), by MP1's IDs (its GwSystem's unk_1E, src/combined.cpp's mp1::kind),
// with their names as MP1's own table spells them (ROM 0xFDBC00's table). The 18 MP2 remade are here as
// MP1's own, beside MP2's versions in MP2's pools: the two play differently, so each version is an entry of its own and
// a pick of its own (guest_pick), counting against repeats alone. Each is of MP1's kind, which for some is not MP2's
// (MP2's Battle Hot Bob-omb, Crazy Cutters, Face Lift and Grab Bag are MP1's 4-player ones). The kinds are the lists
// MP1's own boards draw from (ROM 0xC58D0, each entry an ID plus 1), with Bumper Ball Maze 1-3, which its boards never
// offer, among the 1-player ones.
#define MP1_4P \
    { 0x03, "\x0B" "Buried Treasure", TRUE }, \
    { 0x04, "\x0BTreasure Divers", FALSE }, \
    { 0x07, "\x0BHot Bob\x3Domb", TRUE }, \
    { 0x0B, "\x0BMusical Mushroom", TRUE }, \
    { 0x0D, "\x0B" "Crazy Cutter", FALSE }, \
    { 0x0E, "\x0B" "Face Lift", FALSE }, \
    { 0x13, "\x0B" "Balloon Burst", FALSE }, \
    { 0x14, "\x0B" "Coin Block Blitz", TRUE }, \
    { 0x16, "\x0BSkateboard Scamper", FALSE }, \
    { 0x17, "\x0B" "Box Mountain Mayhem", FALSE }, \
    { 0x18, "\x0BPlatform Peril", FALSE }, \
    { 0x1A, "\x0BMushroom Mix\x3DUp", TRUE }, \
    { 0x1C, "\x0BGrab Bag", FALSE }, \
    { 0x1E, "\x0B" "Bumper Balls", TRUE }, \
    { 0x21, "\x0BTipsy Tourney", FALSE }, \
    { 0x22, "\x0B" "Bombs Away", TRUE }, \
    { 0x26, "\x0BMario Bandstand", FALSE }, \
    { 0x28, "\x0BShy Guy Says", TRUE }, \
    { 0x2B, "\x0B" "Cast Aways", FALSE }, \
    { 0x2C, "\x0BKey\x3Dpa\x3DWay", FALSE }, \
    { 0x2D, "\x0BRunning of the Bulb", TRUE }, \
    { 0x2E, "\x0BHot Rope Jump", TRUE }, \
    { 0x37, "\x0BHammer Drop", TRUE },

static const Mp2Minigame mp1_4p[] = {
    MP1_4P
    { 0x25, "\x0BSlot Car Derby", FALSE },
};

// The Mini-Game Room's, as MP1's own Mini-Game House has them: a book for each of Slot Car Derby's two tracks, which a
// party draws by a coin.
static const Mp2Minigame mp1_room_4p[] = {
    MP1_4P
    { 0x06, "\x0BSlot Car Derby 1", FALSE },
    { 0x08, "\x0BSlot Car Derby 2", FALSE },
};

static const Mp2Minigame mp1_1v3[] = {
    { 0x09, "\x0BPipe Maze", TRUE },
    { 0x10, "\x0B" "Bash \x5Cn\x5C Cash", TRUE },
    { 0x11, "\x0B" "Bowl Over", TRUE },
    { 0x15, "\x0B" "Coin Block Bash", TRUE },
    { 0x1F, "\x0BTightRope Treachery", FALSE },
    { 0x23, "\x0B" "Crane Game", TRUE },
    { 0x32, "\x0BPiranha\x5Cs Pursuit", TRUE },
    { 0x33, "\x0BTug o\x5C War", FALSE },
    { 0x34, "\x0BPaddle Battle", FALSE },
    { 0x36, "\x0B" "Coin Shower Flower", TRUE },
};

static const Mp2Minigame mp1_2v2[] = {
    { 0x1D, "\x0B" "Bobsled Run", TRUE },
    { 0x27, "\x0B" "Desert Dash", FALSE },
    { 0x2A, "\x0B" "Bombsketball", TRUE },
    { 0x2F, "\x0BHandcar Havoc", FALSE },
    { 0x31, "\x0B" "Deep Sea Divers", TRUE },
};

// In ID order but for its last three, Bumper Ball Maze 1-3, which the room has on its ??? shelf (minigame_room.c's
// MP1_SECRET).
static const Mp2Minigame mp1_item[] = {
    { 0x00, "\x0BMemory Match", TRUE },
    { 0x02, "\x0BSlot Machine", TRUE },
    { 0x05, "\x0BShell Game", TRUE },
    { 0x0A, "\x0BGhost Guess", TRUE },
    { 0x0C, "\x0BPedal Power", FALSE },
    { 0x0F, "\x0BWhack\x3D" "a\x3DPlant", TRUE },
    { 0x12, "\x0BGround Pound", TRUE },
    { 0x19, "\x0BTeetering Towers", FALSE },
    { 0x20, "\x0BKnock Block Tower", FALSE },
    { 0x29, "\x0BLimbo Dance", FALSE },
    { 0x1B, "\x0B" "Bumper Ball Maze 1", FALSE },
    { 0x24, "\x0B" "Bumper Ball Maze 2", FALSE },
    { 0x35, "\x0B" "Bumper Ball Maze 3", FALSE },
};

// MP1's Bumper Ball Maze 1-3 (its overlay 0x34) has no computer play: it never reads whether its player is the
// computer, nor how well it plays, where every other MP1 minigame reads both, so a computer stands at the start while
// the clock runs. A computer's Item roulette leaves the three out (MBMgCallListCreate).
static s32 mp1_no_computer(s32 id) {
    return id == 0x1B || id == 0x24 || id == 0x35;
}

const Mp2Minigame* mp1_pool(s32 kind, s32* count) {
    switch (kind) {
        case MINIGAME_4P:
            *count = ARRAY_COUNT(mp1_4p);
            return mp1_4p;
        case MINIGAME_1V3:
            *count = ARRAY_COUNT(mp1_1v3);
            return mp1_1v3;
        case MINIGAME_2V2:
            *count = ARRAY_COUNT(mp1_2v2);
            return mp1_2v2;
        case MINIGAME_ITEM:
            *count = ARRAY_COUNT(mp1_item);
            return mp1_item;
    }
    *count = 0;
    return NULL;
}

// And the Mini-Game Room's (as mp2_room_pool).
const Mp2Minigame* mp1_room_pool(s32 kind, s32* count) {
    if (kind == MINIGAME_4P) {
        *count = ARRAY_COUNT(mp1_room_4p);
        return mp1_room_4p;
    }
    return mp1_pool(kind, count);
}

// A pick in the list and the history: MP3's own (its ID, 1 to 0x46), or a guest's, negative, below -1 (MP3's empty
// history entry): MP2's ID + 1, or MP1's + 0x49. MP1's 0x00 (Memory Match) would be MP2's 0x48 there, and below MP1's
// 0x37 the byte has no room: it is MP1's 0x01 instead, which is no minigame.
#define GAME_MP3 0
#define GAME_MP1 1
#define GAME_MP2 2
#define MP2_PICK_BASE 1
#define MP1_PICK_BASE 0x49
#define MP1_MEMORY_MATCH 0x00
#define MP1_UNUSED 0x01

static s8 guest_pick(s32 game, s32 id) {
    if (game == GAME_MP1 && id == MP1_MEMORY_MATCH) {
        id = MP1_UNUSED;
    }
    return -(id + (game == GAME_MP1 ? MP1_PICK_BASE : MP2_PICK_BASE));
}

static s32 pick_game(s32 pick) {
    if (pick >= 0) {
        return GAME_MP3;
    }
    return -pick > MP1_PICK_BASE ? GAME_MP1 : GAME_MP2;
}

static s32 pick_id(s32 pick) {
    switch (pick_game(pick)) {
        case GAME_MP1:
            return -pick - MP1_PICK_BASE == MP1_UNUSED ? MP1_MEMORY_MATCH : -pick - MP1_PICK_BASE;
        case GAME_MP2:
            return -pick - MP2_PICK_BASE;
    }
    return pick;
}

static const char* guest_name(s32 kind, s32 pick) {
    s32 count;
    const Mp2Minigame* pool = pick_game(pick) == GAME_MP1 ? mp1_pool(kind, &count) : mp2_pool(kind, &count);
    s32 id = pick_id(pick);
    s32 i;

    for (i = 0; i < count; i++) {
        if (pool[i].id == id) {
            return pool[i].name;
        }
    }
    return "\x0B?";
}

// MP3's own list of the kind and its length.
static u8* mp3_pool(s32 kind, s32* count) {
    if (_CheckFlag(0x20)) {
        *count = D_80100EF4_shared_board[kind];
        return D_801020E0_shared_board[kind];
    }
    *count = D_80100EEC_shared_board[kind];
    return D_801020C8_shared_board[kind];
}

// A list entry's name: MP3's "????" for one that has not come up in a party yet, any game's, until it is landed on (the
// one landed on is always named, as in MP3); else MP3's message for one of its own, a guest's own text for its.
static void roulette_name_set(s16 obj, s32 kind, s32 minigame, s32 landed) {
    s32 known = landed || (minigame < 0 ? combined_room_unlocked(pick_game(minigame), pick_id(minigame)) > 0
                                        : GWMgUnlockCheck(minigame - 1) != FALSE);

    if (!known) {
        func_8005B43C_main(obj, 0x4748, -2, 4);
    } else if (minigame < 0) {
        func_8005B43C_main(obj, (s32)(u32)guest_name(kind, minigame), -2, 4);
    } else {
        func_8005B43C_main(obj, minigame + FILE_FROM_OVL_ID(boardcall) - 1, -2, 4);
    }
}

// The logos: a display box at each entry's right (its left is where the cursor points), in the game's pixels, drawn
// from a picture LOGO_DETAIL times as fine, so they stay sharp at a high resolution. In front of the windows (0x2328 and 0x2710), behind the cursor (0x100).
#define LOGO_W 36
#define LOGO_H 13
#define LOGO_MARGIN 5
#define LOGO_DETAIL 3
#define LOGO_PRIORITY 0x2000
#define SPRITE_HIDDEN 0x8000

static s16 logo_group = -1;
static s16 logo_anims[3] = { -1, -1, -1 }; // MP1's, MP2's, MP3's
static s16 logo_widths[3];                  // their pictures' widths

// A pick's game, 1 to 3, as combined_logo numbers them.
static s32 logo_game(s32 pick) {
    switch (pick_game(pick)) {
        case GAME_MP1:
            return 1;
        case GAME_MP2:
            return 2;
    }
    return 3;
}

static s16 logo_anim(s32 game) {
    s16* anim = &logo_anims[game - 1];
    s32 size;
    u8* data;

    if (*anim == -1) {
        size = combined_logo(game, NULL, LOGO_W * LOGO_DETAIL, LOGO_H * LOGO_DETAIL);
        if (size == 0) {
            return -1;
        }
        data = HuMemMemoryAllocTemp(size);
        if (data == NULL) {
            return -1;
        }
        combined_logo(game, data, LOGO_W * LOGO_DETAIL, LOGO_H * LOGO_DETAIL);
        logo_widths[game - 1] = *(u16*)(data + 0x14);
        *anim = func_80055810_main(data);
        HuMemMemoryFreeTemp(data);
    }
    return *anim;
}

static void logos_create(s32 count) {
    s32 i;
    s16 anim;

    logo_group = HuSprGrpCreate(count, 0);
    if (logo_group == -1) {
        return;
    }
    for (i = 0; i < count; i++) {
        anim = logo_anim(logo_game(D_80102C08_shared_board[i]));
        if (anim == -1) {
            // None to draw (its ROM not there): another game's in its place, kept hidden, so the member has one.
            anim = logo_anims[0] != -1 ? logo_anims[0] : logo_anims[1] != -1 ? logo_anims[1] : logo_anims[2];
            if (anim == -1) {
                HuSprGrpKill(logo_group);
                logo_group = -1;
                return;
            }
        }
        func_80055024_main(logo_group, i, anim, 0);
        HuSprPriSet(logo_group, i, LOGO_PRIORITY);
        HuSprAttrSet(logo_group, i, SPRITE_HIDDEN);
    }
}

// Each logo at its entry's window's right, scaled as the window is, hidden until the list opens.
static void logos_place(omObjData* list) {
    s32 i;
    s32 game;
    ItemSlotEntry* entry;
    TextWindow* window;
    f32 sx;
    f32 sy;
    f32 w;

    if (logo_group == -1) {
        return;
    }
    for (i = 0; i < D_80100E18_shared_board[D_80102C0D_shared_board]; i++) {
        entry = &D_80102BD0_shared_board[i];
        game = logo_game(D_80102C08_shared_board[i]);
        if (list->work[0] == 3 || entry->obj == -1 || logo_anims[game - 1] == -1) {
            HuSprAttrSet(logo_group, i, SPRITE_HIDDEN);
            continue;
        }
        window = &D_800CC69C_main[entry->obj];
        sx = *(f32*)((u8*)window + 0xEC); // func_8005BB18_main's scale
        sy = *(f32*)((u8*)window + 0xF0);
        w = (f32)logo_widths[game - 1] / LOGO_DETAIL;
        func_80054904_main(logo_group, i, (s16)(window->unk3C + (entry->w / 2 - LOGO_MARGIN - w / 2) * sx),
            (s16)window->unk3E);
        HuSprScaleSet(logo_group, i, sx / LOGO_DETAIL, sy / LOGO_DETAIL);
        HuSprAttrReset(logo_group, i, SPRITE_HIDDEN);
    }
}

static void logos_kill(void) {
    s32 i;

    if (logo_group != -1) {
        HuSprGrpKill(logo_group);
        logo_group = -1;
    }
    for (i = 0; i < 3; i++) {
        if (logo_anims[i] != -1) {
            HuSprKill(logo_anims[i]);
            logo_anims[i] = -1;
        }
    }
}

// F2910.c's, and the logos killed with the rest.
RECOMP_PATCH void MBMgCallClose(void) {
    ItemSlotEntry* entry;
    s32 i;

    for (i = 0; i < ARRAY_COUNT(D_80102BD0_shared_board); i++) {
        entry = &D_80102BD0_shared_board[i];
        if (entry->obj != -1) {
            func_8005F364_main(entry->obj);
            entry->obj = -1;
        }
    }
    if (D_80102C04_shared_board != NULL) {
        omDelObj(D_80102C04_shared_board);
        D_80102C04_shared_board = NULL;
    }
    if (D_80102C0E_shared_board != -1) {
        HuSprGrpKill(D_80102C0E_shared_board);
        D_80102C0E_shared_board = -1;
    }
    if (D_80102C10_shared_board != -1) {
        HuSprKill(D_80102C10_shared_board);
        D_80102C10_shared_board = -1;
    }
    if (D_80102C12_shared_board != -1) {
        HuSprGrpKill(D_80102C12_shared_board);
        D_80102C12_shared_board = -1;
    }
    if (D_80102C14_shared_board != -1) {
        HuSprKill(D_80102C14_shared_board);
        D_80102C14_shared_board = -1;
    }
    logos_kill();
}

// A name's letters have soft edges, 7 of its window's 16 colours (9 to 15), each a mix of its text's colour and the
// window's (func_8005FBF8_main: 30% and 70%). Only the row the cursor is on shows its window, so on the others the mix
// lay on the list's page as blue-grey specks round the letters (#981). The page is see-through over a moving board, so
// no colour mixes with it: they are clear there. func_8005FBF8_main makes them anew when the cursor comes to the row.
static void name_edges_hide(s16 winId) {
    TextWindow* win = &D_800CC69C_main[winId];
    u16* own = (u16*)win;
    u16* drawn = HuSprGet(win->unk_6C, 1)->unk_84->unk0C;
    s32 i;

    for (i = 9; i < 16; i++) {
        own[i] &= ~1;
        drawn[i] &= ~1;
    }
}

RECOMP_PATCH void MBMgCallListExec_000F295C(omObjData* arg0) {
    ItemSlotEntry* entry = NULL;
    s32 i;
    s16 new_var;
    s32 kind = D_80102C0D_shared_board;

    switch (arg0->work[0]) {
        case 3:
            break;
        case 0:
            if (arg0->work[1] == 0) {
                arg0->scale.y += 0.1f;
                if (arg0->scale.y > 1.0f) {
                    arg0->scale.y = 1.0f;
                }
                for (i = 0; i < D_80100E18_shared_board[kind]; i++) {
                    new_var = 0xE0;
                    entry = &D_80102BD0_shared_board[i];
                    func_8005BA90_main(entry->obj, (entry->x + (entry->w / 2)), (entry->y + ((entry->h / 2) - new_var)));
                    func_8005BB18_main(entry->obj, 0.0f, arg0->scale.y);
                }

                new_var = 0xE0;
                func_80054904_main(D_80102C0E_shared_board, 0, 0xA0,
                    (D_80102BD4_shared_board + (D_80100E84_shared_board[kind] - new_var)));

                HuSprScaleSet(D_80102C0E_shared_board, 0, sindf(arg0->scale.x), arg0->scale.y);
                if (arg0->scale.y >= 1.0f) {
                    arg0->work[0] = 4;
                    arg0->work[1] = 5;
                }
            } else {
                arg0->work[1] -= 1;
            }
            break;
        case 4:
            if (arg0->work[1] != 0) {
                arg0->work[1] -= 1;
                break;
            }

            arg0->scale.x += 10.0f;
            if (arg0->scale.x > 90.0f) {
                arg0->scale.x = 90.0f;
            }

            for (i = 0; i < D_80100E18_shared_board[kind]; i++) {
                new_var = 0xE0;
                entry = &D_80102BD0_shared_board[i];
                func_8005BA90_main(entry->obj, (entry->x + (entry->w / 2)), (entry->y + ((entry->h / 2) - new_var)));
                func_8005BB18_main(entry->obj, sindf(arg0->scale.x), arg0->scale.y);
            }

            new_var = 0xE0;
            func_80054904_main(D_80102C0E_shared_board, 0, 0xA0,
                (D_80102BD4_shared_board + (D_80100E84_shared_board[kind] - new_var)));

            HuSprScaleSet(D_80102C0E_shared_board, 0, sindf(arg0->scale.x), arg0->scale.y);

            if (arg0->scale.x >= 90.0f) {
                MBMgCallCursorFXPlay_000F2910();
                arg0->work[0] = 1;
                arg0->scale.x = 1.0f;
                arg0->scale.z = -1.0f;
                arg0->scale.y = 0.0f;
                arg0->work[1] = 0;
                arg0->work[2] = MBRand((f32)D_80100E18_shared_board[kind]);
                arg0->work[3] = 0;
                MBMgCallCursorSprCreate_000F36F4();
            }
            break;
        case 1:
            arg0->scale.z += arg0->scale.x;

            if (arg0->scale.z >= 1.0f) {
                if ((arg0->work[3] != 0) && (arg0->scale.x <= 0.08f)) {
                    arg0->work[3]--;
                }
                arg0->scale.z -= 1.0f;
                if (arg0->scale.y == 0.0f) {
                    arg0->work[1]++;
                    arg0->work[1] = arg0->work[1] % D_80100E18_shared_board[kind];
                } else {
                    arg0->work[1]--;
                    if (arg0->work[1] >= 0x80U) {
                        arg0->work[1] = D_80100E18_shared_board[kind] - 1;
                    }
                }
                MBMgCallCursorFXPlay_000F2910();
            }

            for (i = 0; i < D_80100E18_shared_board[kind]; i++) {
                entry = &D_80102BD0_shared_board[i];
                if (i == arg0->work[1]) {
                    func_8005FBF8_main(entry->obj, 0, 0xC8, 0);
                    func_8005BEE0_main(entry->obj, 0x100);
                    func_8005BE30_main(entry->obj, 0x2328);
                } else {
                    func_8005FBF8_main(entry->obj, 0x40, 0x40, 0x80);
                    func_8005BEE0_main(entry->obj, 0);
                    name_edges_hide(entry->obj);
                    func_8005BE30_main(entry->obj, 0x2710);
                }
            }

            if ((arg0->work[1] == arg0->work[2]) || (arg0->scale.x < 1.0f)) {
                arg0->scale.x -= 0.02;
            }

            if (arg0->scale.x <= 0.08f) {
                arg0->scale.x = 0.08f;
                if ((arg0->work[1] == arg0->work[2]) && (arg0->work[3] == 0) && ((arg0->scale.z + 0.08f) >= 1.0f)) {
                    if ((rand8() & 0xF) || (arg0->scale.y == 1.0f) || (arg0->work[1] == 0)) {
                        if ((GwSystem.show_minigame_explanations == FALSE) || (GwSystem.current_board_index == 6)) {
                            HuAudFXPlay(0x105);
                        } else {
                            HuAudFXPlay(0x112);
                        }

                        arg0->work[0] = 2;
                        arg0->work[3] = 0x3C;
                        func_8005D2D4_main(entry->obj);
                        func_8005D294_main(D_80102BD0_shared_board[arg0->work[1]].obj);
                        roulette_name_set(D_80102BD0_shared_board[arg0->work[1]].obj, kind,
                            D_80102C08_shared_board[arg0->work[1]], TRUE);
                        func_8005C02C_main(D_80102BD0_shared_board[arg0->work[1]].obj, 1);
                        func_8005C154_main(D_80102BD0_shared_board[arg0->work[1]].obj, 0xA0, 0xA0, 0xA0);
                        func_8005FBF8_main(D_80102BD0_shared_board[arg0->work[1]].obj, 0xFE, 0xFF, 0xD0);
                        func_8005BDFC_main(D_80102BD0_shared_board[arg0->work[1]].obj, 0);
                    } else {
                        arg0->scale.y = 1.0f;
                        arg0->work[2]--;
                        if (arg0->work[2] >= 128) {
                            arg0->work[2] = D_80100E18_shared_board[kind] - 1;
                        }
                    }
                }
            }
            break;
        case 2:
            if (arg0->work[3] != 0) {
                arg0->work[3]--;
            } else {
                s32 pick = D_80102C08_shared_board[arg0->work[2]];

                D_800CC4A0_main.recentMinigames[kind][D_800CC3DC_main.unk_04[kind]] = pick;
                D_800CC3DC_main.unk_04[kind]++;

                if (_CheckFlag(0x20) != 0) {
                    D_800CC3DC_main.unk_04[kind] = (D_800CC3DC_main.unk_04[kind] % (s32)D_80100E28_shared_board[kind]);
                } else {
                    D_800CC3DC_main.unk_04[kind] = (D_800CC3DC_main.unk_04[kind] % (s32)D_80100E20_shared_board[kind]);
                }
                // A guest's: MP3's first of the kind stands in for it here, and combined.cpp plays the guest's.
                combined_roulette_landed(pick_game(pick), pick < 0 ? pick_id(pick) : 0);
                GWMgNoSet(pick < 0 ? D_801020C8_shared_board[kind][0] : pick);
                if (GwSystem.current_board_index != 6) {
                    MBTelopMgTypeKill();
                    MBMgCallClose();
                }
            }
            arg0->rot.z += 1.0f;
            if (arg0->rot.z >= 13.0f) {
                arg0->rot.z -= 13.0f;
            }
            break;
    }
    if (D_80102C12_shared_board != -1) {
        for (i = 0; !(arg0->rot.z < (f32)*D_80100E94_shared_board[i]); i++) {
        }

        func_80054904_main(D_80102C12_shared_board, 0, (D_80100E94_shared_board[i][1] + 50),
            (D_80100E8C_shared_board[kind] + (arg0->work[1] * 20)));
    }
    if (arg0->work[0] == 1) {
        recomp_hud_cursor_at((u32)arg0, arg0->work[1]);
    }
    logos_place(arg0);
}

// mp3-patches/minigame_toggles.c's: the player's choice of minigames read, and whether it lets a game's (1 to 3) be
// drawn, under Easy Play or not.
void minigame_choices_read(void);
s32 minigame_allowed(s32 game, s32 id, s32 easy);
s32 minigame_games(s32 easy); // the games it still draws any from, a bit each

s32 guest_items_off(void); // mp3-patches/boards.c's: an MP1 board's party plays without items

#define ALL_GAMES 7
#define MP1_ALONE 1
#define PICKS_MAX 96 // the kind with the most, 4-player, has about 60

// The minigames a list of the kind draws from, as its entries (guest_pick): MP3's, MP2's and MP1's, those the party's
// choice lets it (chosen), or the option's own, MP3's list and the guests' of the same set, of these games. How many.
static s32 picks_make(s32 kind, s32 chosen, s32 games, s8* picks) {
    s32 easy = _CheckFlag(0x20) != 0;
    s32 mp2 = combined_roulette_mp2(kind);
    s32 mp1 = combined_roulette_mp1(kind);
    // MP1's three Bumper Ball Mazes are not a computer's (mp1_no_computer).
    s32 computer = kind == MINIGAME_ITEM && MBPlayerComCheck(-1) != 0;
    s32 mp3_count;
    s32 mp2_count;
    s32 mp1_count;
    const u8* mp3_list = mp3_pool(kind, &mp3_count);
    const Mp2Minigame* mp2_list = mp2_pool(kind, &mp2_count);
    const Mp2Minigame* mp1_list = mp1_pool(kind, &mp1_count);
    s32 n = 0;
    s32 i;

    if (chosen) { // all of MP3's, not its easy ones: the choice says which
        mp3_count = D_80100EEC_shared_board[kind];
        mp3_list = D_801020C8_shared_board[kind];
    }
    if (mp2 == 0 || !(games & 2)) {
        mp2_count = 0;
    }
    if (mp1 == 0 || !(games & 1)) {
        mp1_count = 0;
    }
    if (!(games & 4)) {
        mp3_count = 0;
    }
    // MP3's left out for a test (a guest's pool 2) while a guest has some of the kind.
    if ((mp2 == 2 || mp1 == 2) && mp2_count + mp1_count > 0) {
        mp3_count = 0;
    }
    for (i = 0; i < mp3_count && n < PICKS_MAX; i++) {
        if (!chosen || minigame_allowed(3, mp3_list[i], easy)) {
            picks[n++] = (s8)mp3_list[i];
        }
    }
    for (i = 0; i < mp2_count && n < PICKS_MAX; i++) {
        if (chosen ? minigame_allowed(2, mp2_list[i].id, easy) : !easy || mp2_list[i].easy) {
            picks[n++] = guest_pick(GAME_MP2, mp2_list[i].id);
        }
    }
    for (i = 0; i < mp1_count && n < PICKS_MAX; i++) {
        if ((chosen ? minigame_allowed(1, mp1_list[i].id, easy) : !easy || mp1_list[i].easy) &&
            !(computer && mp1_no_computer(mp1_list[i].id))) {
            picks[n++] = guest_pick(GAME_MP1, mp1_list[i].id);
        }
    }
    return n;
}

RECOMP_PATCH void MBMgCallListCreate(s32 arg0) {
    ItemSlotEntry* entry;
    omObjData* obj;
    s32 category;
    s32 minigame;
    s32 forbidCount;
    s32 i;
    s32 j;
    s32 k;
    s8 picks[PICKS_MAX];
    s32 pick_count = 0;
    s32 tries;
    s32 test;

    switch (arg0) {
        case -1:
            category = func_800F52C4_shared_board();
            if (category == -1) {
                category = 3;
            }
            break;
        case 0:
        default:
            category = 3;
            break;
        case 1:
            category = 4;
            break;
        case 2:
            category = 5;
            break;
    }

    D_80102C0D_shared_board = category;

    // The pool: those of the kind the player's choice at party setup lets a party draw. Where it lets none, every one the
    // option has in the games it still draws from, and where those have none (MP1 has no Battle or Duel ones), and outside
    // a party (Story Mode, a duel), in all three. An MP1 board without items has MP1's 1-player ones alone, which pay
    // coins, in place of the Item ones: those the choice lets it, else every one.
    if (category == MINIGAME_ITEM && guest_items_off()) {
        minigame_choices_read();
        pick_count = picks_make(category, TRUE, MP1_ALONE, picks);
        if (pick_count == 0) {
            pick_count = picks_make(category, FALSE, MP1_ALONE, picks);
        }
    } else if (!(GwSystem.playMode & (2 | 4))) {
        minigame_choices_read();
        pick_count = picks_make(category, TRUE, ALL_GAMES, picks);
        if (pick_count == 0) {
            pick_count = picks_make(category, FALSE, minigame_games(_CheckFlag(0x20) != 0), picks);
        }
    }
    if (pick_count == 0) {
        pick_count = picks_make(category, FALSE, ALL_GAMES, picks);
    }

    for (i = 0; i < D_80100E18_shared_board[category]; i++) {
        entry = &D_80102BD0_shared_board[i];

        entry->x = D_801020B0_shared_board[category][i].x;
        entry->y = D_801020B0_shared_board[category][i].y;
        entry->w = D_801020B0_shared_board[category][i].w;
        entry->h = D_801020B0_shared_board[category][i].h;

        entry->obj = func_8005A968_main((entry->x + (entry->w / 2)), (entry->y + (entry->h / 2)), entry->w, entry->h, 0, 4);
        func_8005BE30_main(entry->obj, 0x2328);
        func_80060144_main(entry->obj);
        func_8005BCA4_main(entry->obj, entry->w / 2, entry->h / 2);
        func_8005BEE0_main(entry->obj, 0);

        // A pool too small for all of it lets one that was played lately in after a while, and then one in twice.
        for (tries = 0;; tries++) {
            D_80102C08_shared_board[i] = picks[MBRand((f32)pick_count)];
            if (tries >= 400) {
                break;
            }

            test = combined_roulette_test(i);
            if (test != 0 && (test & 0xFFFF) != 0) {
                minigame = (test & 0xFFFF) - 1;
                D_80102C08_shared_board[i] =
                    (test >> 16) == 3 ? (s8)minigame : guest_pick((test >> 16) == 1 ? GAME_MP1 : GAME_MP2, minigame);
                break;
            }
            if (test != 0 && logo_game(D_80102C08_shared_board[i]) != (test >> 16)) {
                continue;
            }
            for (j = 0; j < i; j++) {
                if (D_80102C08_shared_board[j] == D_80102C08_shared_board[i]) {
                    break;
                }
            }

            if (j != i) {
                continue;
            }
            if (tries >= 200) {
                break;
            }

            forbidCount = _CheckFlag(0x20) ? D_80100E28_shared_board[category] : D_80100E20_shared_board[category];
            for (k = 0; k < forbidCount; k++) {
                if (D_80102C08_shared_board[i] == D_800CC4A0_main.recentMinigames[category][k]) {
                    break;
                }
            }

            if (k != forbidCount) {
                continue;
            }

            if (BoardGetTurnTier(CUR_TURN) == TURN_TIER_EARLY_GAME) {
                minigame = D_80102C08_shared_board[i];
                if (minigame == puddle_paddle) {
                    continue;
                }

                if (minigame == ((minigame >= etch_n_catch) ? parasol_plummet : river_raiders)) {
                    continue;
                }
            }
            break;
        }

        func_8005D2D4_main(entry->obj);
        minigame = D_80102C08_shared_board[i];
        roulette_name_set(entry->obj, category, minigame, FALSE);
        func_8005C02C_main(entry->obj, D_80100E9B_shared_board[minigame > 0 ? minigame : D_801020C8_shared_board[category][0]]);
        func_8005BDFC_main(entry->obj, 0);
        name_edges_hide(entry->obj);
    }

    // Forgotten, not killed, should a list not have been closed: what they named may be gone, and taken again.
    logo_group = -1;
    logo_anims[0] = logo_anims[1] = logo_anims[2] = -1;
    logos_create(D_80100E18_shared_board[category]);

    obj = omAddObj(-0x8000, 0, 0, -1, MBMgCallListExec_000F295C);
    D_80102C04_shared_board = obj;
    obj->work[0] = 3;
    obj->work[1] = 5;
    obj->trans.y = 0.0f;
    obj->scale.x = 10.0f;
    obj->scale.y = 0.0f;
    obj->rot.z = 0.0f;
    MBMgCallListBgSprCreate_000F360C();

    func_80055420_main(D_80102C0E_shared_board, 0, D_80100E30_shared_board[D_80102C0D_shared_board][0],
        D_80100E30_shared_board[D_80102C0D_shared_board][1], D_80100E30_shared_board[D_80102C0D_shared_board][2]);
}
