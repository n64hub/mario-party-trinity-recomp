// The combined program's: a board from MP2 played in MP3 (src/boards.cpp is the program's side, which reads the board
// from MP2's ROM). MP3 plays it in Chilly Waters' overlay (its board 0), the host, whose setup is replaced here while a
// guest board is chosen: the guest's background and spaces in place of Chilly Waters', its stars, Toads, Boo and bank
// where the guest has them, and its paths' joins and forks as MP3 events. The party, its items, characters and rules
// are MP3's. tools/mp3_patches.sh adds this file to MP3's patches for the combined program only.
//
// MP2's ROM is in MP3's cartridge space past MP3's own (src/boards.cpp), so MP3's own reading of its files and
// backgrounds reads the guest's at the addresses combined_board_info gives.

#include "patches.h"
#include "game/board.h"
#include "game/data.h"
#include "game/hmfman.h"
#include "game/util.h"
#include "game/wipe.h"
#include "game/window.h"
#include "game/sprite.h"
#include "math.h"
#include "decode.h"
#include "malloc.h"
#include "mallocblock.h"
// Chilly Waters' own (its 31B9F0.c's).
#include "overlays/ovl_48_ChillyWaters/ChillyWaters.h"
#include "overlays/ovl_80_shared_board/FA250.h"
#include "overlays/ovl_80_shared_board/ECA50.h"
#include "overlays/ovl_80_shared_board/1006F0.h"
#include "overlays/ovl_80_shared_board/F5E80.h"
#include "overlays/ovl_80_shared_board/113750.h"
#include "overlays/ovl_80_shared_board/101840.h"
#include "overlays/ovl_80_shared_board/10C230.h"
#include "overlays/ovl_80_shared_board/105D50.h"
#include "overlays/ovl_80_shared_board/113520.h"
#include "overlays/ovl_80_shared_board/F5B90.h"
#include "overlays/ovl_80_shared_board/EC3B0.h"
#include "overlays/ovl_80_shared_board/EDDB0.h"
#include "overlays/ovl_80_shared_board/EB2F0.h"
#include "overlays/ovl_80_shared_board/EE660.h"
#include "overlays/ovl_80_shared_board/FFB10.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/F5070.h"
#include "overlays/ovl_80_shared_board/F9DE0.h"
#include "overlays/ovl_80_shared_board/EA790.h"
#include "overlays/ovl_80_shared_board/EAB00.h"

// The natives (src/boards.cpp): the guest board board select picked for a new party (0 none), and a guest board's data,
// in a GuestBoard.
s32 combined_board_guest(void);
s32 combined_board_info(void* out, s32 id);
void combined_board_trace(s32 what, s32 a, s32 b, s32 c);
__asm__(".globl combined_board_guest\n combined_board_guest = 0x8F000F40\n"
        ".globl combined_board_info\n combined_board_info = 0x8F000F44\n"
        ".globl combined_board_trace\n combined_board_trace = 0x8F000F48\n");

enum { MERGE = 1, SPLIT = 2, STAR = 3, BOO = 4, BANK = 5, SHOP = 6, OWN = 7, GATE = 8 };

typedef struct GuestEvent {
    /* 0x00 */ s16 space;
    /* 0x02 */ s16 kind;
    /* 0x04 */ s16 act;
    /* 0x06 */ s16 exec;
    /* 0x08 */ s16 a; // MERGE: the path joined; SPLIT: the left path; GATE: the path past it shut
    /* 0x0A */ s16 b; // MERGE: the space on it; SPLIT: the right path; GATE: the path through it
    /* 0x0C */ u32 fn;
} GuestEvent; // size 0x10

#define GUEST_EVENTS 96

typedef struct GuestBoard {
    /* 0x00 */ u32 hvq;        // the guest's backgrounds, in MP3's cartridge space
    /* 0x04 */ u32 fs;         // its file system
    /* 0x08 */ s16 bg;         // its board's background
    /* 0x0A */ s16 spacesDir;  // its board's file
    /* 0x0C */ s16 spacesFile;
    /* 0x0E */ s16 stars;
    /* 0x10 */ s16 starMasu[8];
    /* 0x20 */ s16 toadMasu[8];
    /* 0x30 */ s16 boos;
    /* 0x32 */ s16 booMasu[2];
    /* 0x36 */ s16 banks;
    /* 0x38 */ s16 bankMasu[2];
    /* 0x3C */ s16 bankCoinMasu[2];
    /* 0x40 */ s16 shops;
    /* 0x42 */ s16 shopMasu[2];
    /* 0x46 */ s16 events;
    /* 0x48 */ s16 music;
    /* 0x4A */ s16 testStart;  // a test's: every player starts the party one space before this one (-1 none), and
                               // with 0x4000 holding a Skeleton Key, 0x2000 40 coins, 0x1000 its blue spaces ? ones,
                               // 0x0800 the first player a Bowser Bomb (mp3-patches/bowser_bomb.c's item 20)
    /* 0x4C */ GuestEvent event[GUEST_EVENTS];
} GuestBoard;

// The host: Chilly Waters, its board file and background.
#define HOST_BOARD 0
#define HOST_SPACES ((0x13 << 16) | 0x23A)
#define HOST_BG 3

extern s16 mb1ev_StarGuideMasu[];
extern s16 D_8011D38C_ChillyWaters[8];
extern s16 D_8011D334_ChillyWaters[][2];
extern s16 D_8011D37C_ChillyWaters[];
extern s16 D_8011D39C_ChillyWaters[];
extern s16 D_8011D3A0_ChillyWaters[];
extern s16 D_800CE198_main;
extern LinkData* D_80105218_shared_board;
extern u16 D_80105212_shared_board;
extern u16 gTotalSpaces;
extern u32 D_80102DB0_shared_board;
extern s32 D_80102DB4_shared_board;
extern s32* D_80101240_shared_board;
extern u8* D_80102DCC_shared_board;
extern void* D_80101248_shared_board;

void func_800F8D6C_shared_board(s32);
void func_800EBDAC_shared_board(void);
void MB1Ev_StarMasu(void);
void dmaRead(u32 romAddr, u8* dest, s32 size);

static GuestBoard guest;
static s32 guest_read = -1; // the board guest holds (-1: none yet)

// Which board a party on the host plays is saved with it, in boardData's last byte (MP3 saves GwSystem with the party,
// and clears boardData at a new party's start before the board's MB1_SaveInit runs): GUEST_SAVED with the guest's
// number, GUEST_SAVED alone for Chilly Waters itself. 0 is a party MB1_SaveInit has not reached yet, or one saved
// before the guest was, which plays board select's pick. A guest board's own saved state takes the bytes below it.
#define GUEST_SAVE_BYTE 17
#define GUEST_SAVED 0x80

// The guest board this party plays, while MP3 is on its host, or NULL.
static GuestBoard* guest_board(void) {
    s32 id;

    if (GwSystem.current_board_index != HOST_BOARD) {
        return NULL;
    }
    id = (u8)GwSystem.boardData.bytes[GUEST_SAVE_BYTE];
    id = (id & GUEST_SAVED) ? (id & ~GUEST_SAVED) : combined_board_guest();
    if (id == 0) {
        return NULL;
    }
    if (guest_read != id) {
        if (!combined_board_info(&guest, id)) {
            return NULL;
        }
        guest_read = id;
    }
    return &guest;
}

static u32 rom_word(u32 rom) {
    u32 buf[4] __attribute__((aligned(8)));

    dmaRead(rom, (u8*)buf, 8);
    return buf[0];
}

// A file of the guest's file system, decoded as DataDecode does MP3's.
static void* guest_file(u32 fs, s32 dir, s32 file) {
    u32 buf[4] __attribute__((aligned(8)));
    u32 table = fs + rom_word(fs + 4 + dir * 4);
    u32 at = table + rom_word(table + 4 + file * 4);
    void* ret;

    dmaRead(at, (u8*)buf, 16);
    ret = HuMemMemoryAllocPerm((buf[0] + 1) & -2);
    if (ret != NULL) {
        DecodeData(at + 8, ret, buf[0], buf[1]);
    }
    return ret;
}

// ---- The guest's own models: its files by its data numbers, made as MP3's own are (MBModelCreate's table), for its
// board's own pieces (Western Land's train). A data number with GUEST_DATA set is the guest's.
#define GUEST_ROM 0x02000000          // MP2's ROM's place in MP3's cartridge space (src/boards.cpp)
#define GUEST_MODELS (GUEST_ROM + 0xCBD60) // MP2's board models' table: {data number, its shadow's, scale, shadow's}
#define GUEST_DATA 0x40000000
#define GUEST_PORTRAITS (GUEST_ROM + 0xCE798) // MP2's speakers' portraits, a data number each (MP3's D_800A25D0_main)

// ---- A guest speaker's portrait in a board window: window.c's func_8005B7B8_main, which puts a portrait (MP3's data
// number) in a window, puts the guest's instead while guest_portrait is one of its data numbers (guest_window).
static s32 guest_portrait = -1;

RECOMP_PATCH s16 func_8005B7B8_main(s16 win_id, u32 spriteMainFsPair, s16 arg2, s16 arg3, u16 arg4) {
    TextWindow* window = &D_800CC69C_main[win_id];
    GuestBoard* g = guest_board();
    s16 spriteId;
    void* spriteBytes;
    s16 i;

    for (i = 4; i < ARRAY_COUNT(window->unk_6E); i++) {
        if (window->unk_6E[i] == -1) {
            break;
        }
    }
    if (i >= ARRAY_COUNT(window->unk_6E)) {
        return -1;
    }
    if (guest_portrait != -1 && g != NULL) {
        spriteBytes = guest_file(g->fs, (guest_portrait >> 16) & 0x3FFF, guest_portrait & 0xFFFF);
    } else {
        spriteBytes = DataRead(spriteMainFsPair);
    }
    spriteId = func_80055810_main(spriteBytes);
    window->unk_6E[i] = spriteId;
    HuMemMemoryFreePerm(spriteBytes);
    func_80055024_main(window->unk_6C, i, spriteId, arg4);
    func_80054904_main(window->unk_6C, i, arg2, arg3);
    func_800554C4_main(window->unk_6C, i, 0);
    return i;
}

RECOMP_PATCH u16 func_8000B108_main(s32 arg0, s32 arg1) {
    GuestBoard* g;

    if ((arg0 & GUEST_DATA) && (g = guest_board()) != NULL) {
        return Hu3DModelCreate(guest_file(g->fs, (arg0 >> 16) & 0x3FFF, arg0 & 0xFFFF), arg1);
    }
    return Hu3DModelCreate(DataRead(arg0), arg1);
}

// The guest's board model number index (MP2's func_80043510's), with no shadow.
static Object* guest_model(s32 index) {
    u32 e[4] __attribute__((aligned(8)));

    dmaRead(GUEST_MODELS + index * 16, (u8*)e, 16);
    return MBModelFileCreate(GUEST_DATA | e[0], -1, *(f32*)&e[2], 0.0f, NULL);
}

// MP2's space types are MP3's, but for a few MP3 hasn't or has as others: Toad's and Baby Bowser's places, MP2's
// black star (MP3's Game Guy) and MP2's other kinds, which are spaces of no kind here.
static void guest_space_types(u16* data) {
    u16* space = (u16*)((u8*)data + data[2]);
    s32 i;

    for (i = 0; i < data[0]; i++, space += 8) {
        switch (space[1]) {
            case 0: case 1: case 2: case 4: case 5: case 6: case 7: case 9: case 12: case 13: case 14:
                break;
            default:
                space[1] = 0;
                break;
        }
    }
}

// FA250.c's: the board's spaces and paths, read from the guest's board file in place of the host's while it plays
// (MP3's DataRead is hooked by MP3's own config, so the patch is here, around it).
extern void* D_801012C0_shared_board;
extern void* D_80105278_shared_board;
extern void* D_8010527C_shared_board;
extern void* D_80105280_shared_board;
extern void* D_80105284_shared_board;
extern SpaceData* D_80105214_shared_board;
extern u16 D_80105262_shared_board;
extern s16 D_801054B6_shared_board;
extern s16 D_801054F8_shared_board;
void MBMasuDraw_000FE314(Gfx** arg0, Mtx* arg1, s32 arg2);
u16* func_800EAE00_shared_board(u16* base, s32 offset);

RECOMP_PATCH s32 MBMasuCreate(s32 arg0, s32 arg1) {
    SpaceData* space;
    LinkData* link;
    GuestBoard* g;
    u16* data;
    u16* chains;
    s16* out;
    s32 i;
    s32 j;

    if (((arg0 << 16) | (arg1 & 0xFFFF)) == HOST_SPACES && (g = guest_board()) != NULL) {
        D_801012C0_shared_board = guest_file(g->fs, g->spacesDir, g->spacesFile);
        if (D_801012C0_shared_board != NULL) {
            guest_space_types(D_801012C0_shared_board);
        }
    } else {
        D_801012C0_shared_board = DataRead((arg0 << 0x10) | (arg1 << 0x10 >> 0x10));
    }
    if (D_801012C0_shared_board != NULL) {
        D_80105278_shared_board = 0;
        D_8010527C_shared_board = 0;
        D_80105280_shared_board = 0;
        D_80105284_shared_board = 0;
        data = D_801012C0_shared_board;
        gTotalSpaces = data[0];
        D_80105212_shared_board = data[1];
        D_80105214_shared_board = HuMemMemoryAllocTemp(gTotalSpaces * 0x24);
        data = func_800EAE00_shared_board(D_801012C0_shared_board, 4);
        space = D_80105214_shared_board;
        for (i = 0; i < gTotalSpaces; i++, space++) {
            space->unk_00 = 1;
            space->unk_02 = *data++;
            space->space_type = *data++;
            space->coords.x = ((f32*)data)[0] * 5.0f * MBBackMdlScaleGet();
            space->coords.y = ((f32*)data)[1] * 5.0f * MBBackMdlScaleGet();
            space->coords.z = ((f32*)data)[2] * 5.0f * MBBackMdlScaleGet();
            data += 6;
            space->rot.x = MBBackMdlScaleGet();
            space->rot.y = MBBackMdlScaleGet();
            space->rot.z = MBBackMdlScaleGet();
            space->event_list = NULL;
        }
        D_80105218_shared_board = HuMemMemoryAllocTemp(D_80105212_shared_board * 8);
        chains = func_800EAE00_shared_board(D_801012C0_shared_board, 6);
        link = D_80105218_shared_board;
        for (i = 0; i < D_80105212_shared_board; i++, link++) {
            data = func_800EAE00_shared_board(chains, i * 2);
            link->chainIndicies = *data++;
            link->spaces = HuMemMemoryAllocTemp(link->chainIndicies << 1);
            out = link->spaces;
            for (j = 0; j < link->chainIndicies; j++) {
                *out++ = *data++;
            }
        }
        DataClose(D_801012C0_shared_board);
        func_8001F95C_main(1, &MBMasuDraw_000FE314);
        D_80105262_shared_board = 1;
    }
    D_801054B6_shared_board = 0;
    D_801054F8_shared_board = 0;
    return 0;
}

// FA250.c's: the backgrounds' table, but for the host's board background, the guest's while it plays (an offset from
// MP3's backgrounds to the guest's, u32 arithmetic as MBBackCreate's own).
RECOMP_PATCH void func_800E6630_shared_board(u32 arg0) {
    u32 buf[4] __attribute__((aligned(8)));
    GuestBoard* g;

    D_80102DB0_shared_board = arg0;
    dmaRead(arg0, (u8*)buf, 8);
    D_80102DB4_shared_board = buf[0];
    D_80101240_shared_board = HuMemMemoryAllocTemp(D_80102DB4_shared_board * 4);
    dmaRead(arg0 + 4, (u8*)D_80101240_shared_board, D_80102DB4_shared_board * 4);
    D_80102DCC_shared_board = HuMemMemoryAllocTemp(0x300);
    D_80101248_shared_board = NULL;

    if ((g = guest_board()) != NULL && D_80102DB4_shared_board > HOST_BG) {
        D_80101240_shared_board[HOST_BG] = g->hvq + rom_word(g->hvq + 4 + g->bg * 4) - arg0;
    }
}

// ---- The guest's stars: Chilly Waters' star code, on as many as the guest has.

RECOMP_PATCH void MB1Ev_StarShuffle(void) {
    GuestBoard* g = guest_board();
    s32 count;
    s32 temp;
    s32 a;
    s32 b;
    s32 i;

    if (g == NULL) {
        for (i = 0; i < 60; i++) {
            a = rand8() % STAR_POSITIONS_TOTAL;
            b = rand8() % STAR_POSITIONS_TOTAL;
            if (a != b && a >= D_8011D290_ChillyWaters[b] && b >= D_8011D290_ChillyWaters[a]) {
                temp = D_8011D280_ChillyWaters[a];
                D_8011D280_ChillyWaters[a] = D_8011D280_ChillyWaters[b];
                D_8011D280_ChillyWaters[b] = temp;
                temp = D_8011D290_ChillyWaters[a];
                D_8011D290_ChillyWaters[a] = D_8011D290_ChillyWaters[b];
                D_8011D290_ChillyWaters[b] = temp;
            }
        }
        for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
            GwSystem.star_spawn_indices[i] = D_8011D280_ChillyWaters[i];
        }
        return;
    }

    count = g->stars;
    for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
        GwSystem.star_spawn_indices[i] = i < count ? i : 0;
    }
    for (i = count - 1; i > 0; i--) {
        a = rand8() % (i + 1);
        temp = GwSystem.star_spawn_indices[i];
        GwSystem.star_spawn_indices[i] = GwSystem.star_spawn_indices[a];
        GwSystem.star_spawn_indices[a] = temp;
    }
}

RECOMP_PATCH void MB1Ev_StarNextPos(void) {
    GuestBoard* g = guest_board();
    s32 count = g != NULL ? g->stars : STAR_POSITIONS_TOTAL;
    s32 last;

    if (++GwSystem.current_star_spawn >= count) {
        last = GwSystem.star_spawn_indices[count - 1];
        GwSystem.current_star_spawn = 0;
        GWBoardFlagSet(4);
        MB1Ev_StarShuffle();
        if (last == GwSystem.star_spawn_indices[0]) {
            GwSystem.star_spawn_indices[0] = GwSystem.star_spawn_indices[count - 1];
            GwSystem.star_spawn_indices[count - 1] = last;
        }
    }
}

// ---- The guest's paths: where a path's end joins another, and the forks.

static GuestEvent* guest_event(s16 space, s16 kind) {
    s32 i;

    for (i = 0; i < guest.events; i++) {
        if (guest.event[i].space == space && guest.event[i].kind == kind) {
            return &guest.event[i];
        }
    }
    return NULL;
}

static void GuestMerge(void) {
    GuestEvent* e = guest_event(MBMasuCurGet(), MERGE);

    combined_board_trace(1, MBMasuCurGet(), e != NULL ? e->a : -1, e != NULL ? e->b : -1);
    combined_board_trace(11, GwPlayer[GwSystem.current_player_index].clink, GwPlayer[GwSystem.current_player_index].cidx,
        GwPlayer[GwSystem.current_player_index].nidx);
    if (e != NULL) {
        MBMoveNextMasuSet(-1, e->a, e->b);
    }
}

// FA250.c's: the space a player is on is one byte in MP3's GW_SYSTEM (signed), which MP3's boards, under 128 spaces,
// never outgrow but a guest's can (MP2's have up to about 190). So it reads as unsigned, but for MP3's own negative
// ones (-1, none, and -2 to -5, the board's own event lists), which stay what they were.
RECOMP_PATCH s16 MBMasuCurGet(void) {
    s16 space = (u8)GwSystem.current_space_index;

    return space >= 0xF0 ? space - 0x100 : space;
}

// A space's events, for MBMasuEventCall (bowser_bomb.c's patch of it): read only when it is one of the board's, and
// none when what is read there is no list (traced as 7: space, activation, what was read), so a fault is traced, not a
// crash.
event_list_entry* board_space_events(s16 space, s16 activation) {
    event_list_entry* entry;

    if (space < 0 || space >= gTotalSpaces) {
        combined_board_trace(7, space, activation, -1);
        return NULL;
    }
    entry = MBMasuGet(space)->event_list;
    if (entry != NULL && (u32)entry < 0x80000400) {
        combined_board_trace(7, space, activation, (s32)entry);
        return NULL;
    }
    return entry;
}

// The fewest spaces from one to another along the guest's paths (forward), SPACES_MAX if it can't be reached.
#define FAR 0x7FFF
static s16 dist[0x200];
static s16 queue[0x200];

static s32 next_spaces(s16 space, s16* out) {
    LinkData* link;
    GuestEvent* e;
    s32 c;
    s32 i;

    for (c = 0; c < D_80105212_shared_board; c++) {
        link = &D_80105218_shared_board[c];
        for (i = 0; i < link->chainIndicies; i++) {
            if (link->spaces[i] != space) {
                continue;
            }
            if (i + 1 < link->chainIndicies) {
                out[0] = link->spaces[i + 1];
                return 1;
            }
            if ((e = guest_event(space, MERGE)) != NULL) {
                out[0] = MBMasuLinkMasuIdGet(e->a, e->b);
                return 1;
            }
            if ((e = guest_event(space, GATE)) != NULL) {
                out[0] = MBMasuLinkMasuIdGet(e->a, 0);
                return 1;
            }
            if ((e = guest_event(space, SPLIT)) != NULL) {
                out[0] = MBMasuLinkMasuIdGet(e->a, 0);
                out[1] = MBMasuLinkMasuIdGet(e->b, 0);
                return 2;
            }
            return 0;
        }
    }
    return 0;
}

static s32 distance(s16 from, s16 to) {
    s16 next[2];
    s32 head = 0;
    s32 tail = 0;
    s32 n;
    s32 i;
    s16 s;

    if (from < 0 || to < 0 || gTotalSpaces > 0x200) {
        return FAR;
    }
    for (i = 0; i < gTotalSpaces; i++) {
        dist[i] = FAR;
    }
    dist[from] = 0;
    queue[tail++] = from;
    while (head < tail) {
        s = queue[head++];
        if (s == to) {
            return dist[s];
        }
        n = next_spaces(s, next);
        for (i = 0; i < n; i++) {
            if (next[i] >= 0 && next[i] < gTotalSpaces && dist[next[i]] == FAR) {
                dist[next[i]] = dist[s] + 1;
                queue[tail++] = next[i];
            }
        }
    }
    return FAR;
}

// The computer's choice at a fork: the right path when it is the shorter way to the star.
static GuestEvent* fork;

static s32 GuestForkRightIsShorter(void) {
    s16 star = mb1ev_StarMasu[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]];

    return distance(MBMasuLinkMasuIdGet(fork->b, 0), star) < distance(MBMasuLinkMasuIdGet(fork->a, 0), star);
}

// MBComTreeExec's nodes: the chance it is followed by difficulty (7 bits each, easy first), and its answer (bit 28).
#define CHANCES ((70 << 0) | (85 << 7) | (95 << 14) | (100 << 21))
static DecisionTreeNonLeafNode fork_tree[2];
static DecisionTreeNonLeafNode* fork_trees[4];
static s16 fork_masu[4][3];
static BranchLink fork_links[4][2];

static void GuestFork(void) {
    s32 row;

    fork = guest_event(MBMasuCurGet(), SPLIT);
    combined_board_trace(2, MBMasuCurGet(), fork != NULL ? fork->a : -1, fork != NULL ? fork->b : -1);
    if (fork != NULL) {
        fork_tree[0].type = 6;
        fork_tree[0].node_data1.func = GuestForkRightIsShorter;
        fork_tree[0].node_data2.data = CHANCES | (1 << 28);
        fork_tree[1].type = 0;
        fork_tree[1].node_data1.data = 0;
        fork_tree[1].node_data2.data = CHANCES;
        // One choice, in every row MB1Ev_BranchMain may pick (it skips a row holding the space the player came from).
        for (row = 0; row < 4; row++) {
            fork_masu[row][0] = MBMasuLinkMasuIdGet(fork->a, 0);
            fork_masu[row][1] = MBMasuLinkMasuIdGet(fork->b, 0);
            fork_masu[row][2] = -1;
            fork_links[row][0].link = fork->a;
            fork_links[row][0].idx = 0;
            fork_links[row][0].rev = 0;
            fork_links[row][1].link = fork->b;
            fork_links[row][1].idx = 0;
            fork_links[row][1].rev = 0;
            fork_trees[row] = fork_tree;
        }
        MB1Ev_BranchMain(fork_masu, fork_links, fork_trees);
    }
    omDelPrcObj(NULL);
}

// A ? space: the guest's own happening where it is ported (its setup sets it), else nothing.
static void (*guest_happening)(void);

static void GuestHappening(void) {
    combined_board_trace(16, MBMasuCurGet(), GwSystem.current_player_index, guest_happening != NULL);
    if (guest_happening != NULL) {
        guest_happening();
    }
}

// MP3's bank, shop and Boo at the guest's: Chilly Waters' own events, each run with the guest's spaces in the places of
// Chilly's it knows (its bank, shop or Boo space, and where the bank, shopkeeper or Boo stands). Two spaces trade places
// whole for the event, so the board looks the same throughout; each guest one pairs with its nearest bank, shop or Boo.
void MB1Ev_BankMasu(void);
void MB1Ev_ShopMasu(void);
extern Object* D_8011FB0C_ChillyWaters[];
extern Object* D_8011FB08_ChillyWaters;
extern s16 D_8011D354_ChillyWaters[][2];

static Object* guest_boo2; // the guest's second Boo: Chilly Waters has one

static void masu_swap(s16 a, s16 b) {
    SpaceData t;

    if (a == b) {
        return;
    }
    t = *MBMasuGet(a);
    *MBMasuGet(a) = *MBMasuGet(b);
    *MBMasuGet(b) = t;
}

static s32 nearest(s16 masu, s16* list, s32 n) {
    Vec* at = &MBMasuGet(masu)->coords;
    f32 best = 0.0f;
    s32 found = 0;
    s32 i;

    for (i = 0; i < n; i++) {
        Vec* to = &MBMasuGet(list[i])->coords;
        f32 dx = to->x - at->x, dy = to->y - at->y, dz = to->z - at->z;
        f32 d = dx * dx + dy * dy + dz * dz;

        if (i == 0 || d < best) {
            best = d;
            found = i;
        }
    }
    return found;
}

// fn with the current space (cur) as host_masu and stand as host_stand.
static void host_event(s16 host_masu, s16 host_stand, s16 stand, void (*fn)(void)) {
    s16 cur = MBMasuCurGet();

    if (cur == host_stand || stand == host_masu || cur == stand) {
        combined_board_trace(6, cur, host_masu, stand); // the two pairs meet: no event rather than a wrong one
        return;
    }
    masu_swap(host_masu, cur);
    masu_swap(host_stand, stand);
    MBMasuCurSet(host_masu);
    fn();
    MBMasuCurSet(cur);
    masu_swap(host_stand, stand);
    masu_swap(host_masu, cur);
}

static void GuestBank(void) {
    GuestBoard* g = guest_board();
    s32 i = nearest(MBMasuCurGet(), g->bankMasu, g->banks);

    // Chilly's banks: space 0x37 with its bank at 0x71, 0x17 with 0x6F; their coins at D_8011D3A0's, the guest's.
    host_event(i == 0 ? 0x37 : 0x17, i == 0 ? 0x71 : 0x6F, g->bankMasu[i], MB1Ev_BankMasu);
}

static void GuestShop(void) {
    GuestBoard* g = guest_board();
    s32 i = nearest(MBMasuCurGet(), g->shopMasu, g->shops);

    // Chilly's shops: space 0x77 with its shopkeeper at 0x73, 0x7C with 0x6E.
    host_event(i == 0 ? 0x77 : 0x7C, i == 0 ? 0x73 : 0x6E, g->shopMasu[i], MB1Ev_ShopMasu);
}

static void GuestBoo(void) {
    GuestBoard* g = guest_board();
    s32 i = nearest(MBMasuCurGet(), g->booMasu, g->boos);
    Object* first = D_8011FB0C_ChillyWaters[0];

    // Chilly's Boo: space 0x92, the Boo at 0x6A (D_8011D39C's), its model D_8011FB0C's.
    if (i == 1 && guest_boo2 != NULL) {
        D_8011FB0C_ChillyWaters[0] = guest_boo2;
    }
    D_8011D39C_ChillyWaters[0] = 0x6A;
    host_event(0x92, 0x6A, g->booMasu[i], MB1Ev_Teresa);
    D_8011D39C_ChillyWaters[0] = g->booMasu[0];
    D_8011FB0C_ChillyWaters[0] = first;
}

// The guest's second Boo, as MB1_TeresaGuideCreate makes Chilly's.
static void guest_boo2_create(GuestBoard* g) {
    Object* boo;

    guest_boo2 = NULL;
    if (g->boos < 2 || D_8011FB08_ChillyWaters == NULL) {
        return;
    }
    boo = MBModelLinkCreate(D_8011FB08_ChillyWaters);
    MBModelDispOff(boo);
    boo->flags |= 2;
    boo->velocity.x = 15.0f;
    HuVecCopy3F(&boo->coords, &MBMasuGet(g->booMasu[1])->coords);
    func_800D771C_shared_board(0xA, boo, D_8011D354_ChillyWaters[0][0], D_8011D354_ChillyWaters[0][1]);
    guest_boo2 = boo;
}

// The guest's events, as MP3's event tables: each space's list, ended by an empty entry, and the table of spaces.
static event_list_entry guest_lists[GUEST_EVENTS * 3];
static event_table_entry guest_table[GUEST_EVENTS + 1];

// A gate a Skeleton Key opens (Western Land's two), as MP3's own (Chilly Waters' MB1Ev_KeyManMasu): with a key the
// player is asked, and opening it spends the key and takes the path through it; without, or keeping it, the path past it.
s32 MB1Ev_YesNoChoiceGet(DecisionTreeNonLeafNode* arg0, s32 arg1);
void MB1_MapScroll(void);

static void GuestGate(void) {
    GW_SYSTEM* system = &GwSystem;
    GuestEvent* e = guest_event(MBMasuCurGet(), GATE);
    UnkVibrateProcess* vib;
    Process* proc;
    s32 path;
    s32 ret;

    if (e == NULL) {
        omDelPrcObj(NULL);
        return;
    }
    path = e->a;
    combined_board_trace(12, MBMasuCurGet(), e->a, MBItemFind(system->current_player_index, ITEM_SKELETON_KEY));
    MBPlayerMotionSet(-1, -1, 2);
    if (MBItemFind(system->current_player_index, ITEM_SKELETON_KEY) != -1) {
        func_800DBEC0_shared_board(system->current_player_index);
        func_800ED20C_shared_board(-1, 8, MBMasuLinkMasuIdGet(e->b, 0));
        proc = HuPrcCurrentGet();
        HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
        HuPrcChildWait();
        MBPlayerVibrate(-1, 1);
        while (1) {
            MBDlgWinCreate(0x38, 0x4103);
            ret = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, 0);
            MBDlgWinClose();
            MBDlgWinKill();
            if (ret == 2) {
                MB1_MapScroll();
                continue;
            }
            break;
        }
        if (ret == 0) {
            MBDlgWinExec(0x38, 0x4104);
            GwPlayer[system->current_player_index].itemNo[MBItemFind(system->current_player_index, ITEM_SKELETON_KEY)] =
                ITEM_NONE;
            MBItemRemoveEmpty(system->current_player_index);
            MBStatusItemIconSprReinit(-1);
            path = e->b;
            vib = MBPlayerVibrateObjCreate(-1, 2, 5);
            HuPrcSleep(0x14);
            MBPlayerVibrateObjKill(vib);
        } else {
            MBDlgWinExec(0x38, 0x4105);
        }
        func_800DB884_shared_board(system->current_player_index);
        proc = HuPrcCurrentGet();
        HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
        HuPrcChildWait();
    } else {
        MBDlgWinExec(-1, 0x4106);
    }
    MBMoveNextMasuSet(-1, path, 0);
    omDelPrcObj(NULL);
}

static void (*guest_own_event(u32 fn))(void);

static void guest_events_add(GuestBoard* g) {
    event_list_entry* list = guest_lists;
    event_table_entry* table = guest_table;
    s32 i;
    s32 j;
    s32 n;

    for (i = 0; i < g->events; i++) {
        s16 space = g->event[i].space;

        // Each space once, its events in the guest's order.
        for (j = 0; j < i && g->event[j].space != space; j++) {
        }
        if (j < i) {
            continue;
        }
        table->space_index = space;
        table->event_list = list;
        n = 0;
        for (j = i; j < g->events; j++) {
            GuestEvent* e = &g->event[j];

            if (e->space != space) {
                continue;
            }
            switch (e->kind) {
                case MERGE:
                    // On arriving, and on stepping off it too: a path can end on the space a player starts the
                    // party on (MP2's start), which MP3 never arrives on.
                    list->activation_type = 1;
                    list->execution_type = 1;
                    list->event_fn = GuestMerge;
                    list++;
                    n++;
                    list->activation_type = 8;
                    list->execution_type = 1;
                    list->event_fn = GuestMerge;
                    break;
                case SPLIT:
                    list->activation_type = 1;
                    list->execution_type = 2;
                    list->event_fn = GuestFork;
                    break;
                case GATE:
                    list->activation_type = 1;
                    list->execution_type = 2;
                    list->event_fn = GuestGate;
                    break;
                case STAR:
                    list->activation_type = 1;
                    list->execution_type = 1;
                    list->event_fn = MB1Ev_StarMasu;
                    break;
                case BANK:
                case SHOP:
                case BOO:
                    list->activation_type = 1;
                    list->execution_type = 1;
                    list->event_fn = e->kind == BANK ? GuestBank : e->kind == SHOP ? GuestShop : GuestBoo;
                    break;
                case OWN:
                    // The guest's own, where it is ported: on MP2's activation, which is MP3's too.
                    list->event_fn = guest_own_event(e->fn);
                    if (list->event_fn == NULL) {
                        continue;
                    }
                    list->activation_type = e->act;
                    list->execution_type = 1;
                    break;
                default:
                    continue;
            }
            list++;
            n++;
        }
        if (n == 0) {
            continue;
        }
        list->activation_type = 0;
        list->execution_type = 0;
        list->event_fn = NULL;
        list++;
        table++;
    }
    table->space_index = -1;
    table->event_list = NULL;
    MBMasuEventTblAdd(guest_table);
}

// Hidden blocks: on the guest's blue spaces, as many as MP3 keeps (31 of them, spread over the board).
static s16 guest_blocks[32];

static void guest_blocks_set(void) {
    s32 blue = 0;
    s32 n = 0;
    s32 i;

    for (i = 0; i < gTotalSpaces; i++) {
        blue += MBMasuGet(i)->space_type == 1;
    }
    for (i = 0; i < gTotalSpaces && n < 31; i++) {
        if (MBMasuGet(i)->space_type == 1 && (blue <= 31 || (i % ((blue + 30) / 31)) == 0)) {
            guest_blocks[n++] = i;
        }
    }
    guest_blocks[n] = -1;
    MBMasuBlockTblSet(guest_blocks);
}

// ---- Western Land's own (MP2's overlay 0x3E, its board's): the train, at one of its three stations, and its events,
// MP2's as MP3 code on MP3's rules, their text MP2's own (src/boards.cpp reads it from MP2's ROM). Each station's track
// is a path the engine stands at the start of, facing along it, its car behind. Distances are MP2's in its units, five
// to MP3's on a guest board (MP3 places spaces at five times their file's coordinates, MP2 at once).
#define WESTERN_LAND 1
#define WL_UNIT 5.0f
#define WL_STOP ((u8)GwSystem.boardData.bytes[16] % 3) // the train's station (0 to 2): saved with the party, cleared at
                                                        // its start with the rest of boardData (Chilly uses [0] to [3])
#define WL_START 165                                    // the board's start (path 0's first space)
#define WL_STATION_SPEAKER 8                            // the speaker (portrait) MP2's stations' messages have
#define WL_HOOTENANNY_SPEAKER 0x16                      // and its Hootenanny's

s32 combined_board_message(s32 id, char* text);
__asm__(".globl combined_board_message\n combined_board_message = 0x8F000F54\n");

static const s8 wl_tracks[3] = { 19, 20, 21 };
static const s16 wl_stations[3] = { 174, 176, 178 };  // beside each stop, and where a rider gets off: path, place
static const s8 wl_station_at[3][2] = { { 2, 5 }, { 3, 4 }, { 6, 3 } };
static const s16 wl_faces[3] = { 29, 4, 13 };         // what a player at a station turns to (the engine's space)
// The spaces each leg runs past: a player on one when the train comes is knocked off to the start.
static const s16 wl_hits0[] = { 45, 52, 53, 54, 55, 56, 57, 58, 59, 61, 62, 63, 64, 65 };
static const s16 wl_hits1[] = { 68, 69, 70, 72, 73, 74, 75, 76, 77, 78, 79, 80, 82 };
static const s16 wl_hits2[] = { 85, 86, 87, 88, 89, 90, 91, 93, 94, 95, 96, 97, 101, 92, 103, 114, 125 };
static const s16* const wl_hits[3] = { wl_hits0, wl_hits1, wl_hits2 };
static const s8 wl_hit_count[3] = { ARRAY_COUNT(wl_hits0), ARRAY_COUNT(wl_hits1), ARRAY_COUNT(wl_hits2) };
static const s8 wl_back_end[3][2] = { { 20, 0 }, { 0, 20 }, { -20, 0 } }; // a backward run's end, past its stop (x, z)

static Object* wl_engine;
static Object* wl_car;
static char wl_text[256] __attribute__((aligned(8)));

static Vec* wl_space(s16 space) {
    return &MBMasuGet(space)->coords;
}

static void wl_train_place(void) {
    s32 track = wl_tracks[WL_STOP];
    Vec* at = wl_space(MBMasuLinkMasuIdGet(track, 0));
    Vec* next = wl_space(MBMasuLinkMasuIdGet(track, 1));
    f32 d = HuVecDistance(next, at);
    f32 back = (d > 0.0f) ? 24.0f * WL_UNIT / d : 0.0f;

    HuVecCopy3F(&wl_engine->coords, at);
    MBVecDirGet(next, at, &wl_engine->rot);
    wl_car->coords.x = at->x - (next->x - at->x) * back;
    wl_car->coords.y = at->y - (next->y - at->y) * back;
    wl_car->coords.z = at->z - (next->z - at->z) * back;
    HuVecCopy3F(&wl_car->rot, &wl_engine->rot);
}

// MP2's message in a board window, the current player's name its insert (MP2's 0x11), with MP2's speaker's portrait
// (speaker as MP2's code passes it, -1 none), and the answer when it asks (0 yes, 1 no, 2 the map; cpu, a computer
// player's). MP3's window is made for its speaker 0, which only sizes it for a portrait, and shows the guest's
// (func_8005B7B8_main above).
static void wl_window(s32 speaker, s32 id) {
    combined_board_message(id, wl_text);
    guest_portrait = speaker >= 0 ? (s32)rom_word(GUEST_PORTRAITS + speaker * 4) : -1;
    MBDlgWinInsertCreate(speaker >= 0 ? 0 : -1, (s32)wl_text, GwPlayer[GwSystem.current_player_index].chr + 0x1C00, 0,
                         0, 0, 0);
    guest_portrait = -1;
}

static void wl_say(s32 speaker, s32 id) {
    wl_window(speaker, id);
    func_800EC9DC_shared_board();
    MBDlgWinClose();
    MBDlgWinKill();
}

static s32 wl_ask(s32 speaker, s32 id, s32 cpu) {
    s32 ret;

    while (1) {
        wl_window(speaker, id);
        ret = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, cpu);
        MBDlgWinClose();
        MBDlgWinKill();
        if (ret != 2) {
            return ret;
        }
        MB1_MapScroll();
    }
}

static void wl_fade_out(void) {
    WipeCreateOut(0, 16);
    HuPrcSleep(17);
}

static void wl_fade_in(void) {
    WipeCreateIn(0, 16);
    HuPrcSleep(17);
}

// The camera back on the current player, as MP3's own events leave it.
static void wl_camera_back(void) {
    MBCameraFocusModeSet(1);
    MBCameraPos3DSet(&GwPlayer[GwSystem.current_player_index].player_obj->coords);
    HuPrcSleep(5);
}

// A model's jump to a place over some frames, an arc of some height.
static void wl_jump(Object* o, Vec* to, s32 frames, f32 height) {
    Vec from;
    s32 k;

    HuVecCopy3F(&from, &o->coords);
    MBVecDirGet(to, &from, &o->rot);
    for (k = 1; k <= frames; k++) {
        f32 t = (f32)k / frames;

        o->coords.x = from.x + (to->x - from.x) * t;
        o->coords.y = from.y + (to->y - from.y) * t + 4.0f * t * (1.0f - t) * height;
        o->coords.z = from.z + (to->z - from.z) * t;
        HuPrcVSleep();
    }
}

static void wl_player_shown(s32 p, s32 shown) {
    if (shown) {
        MBModelDispOn(GwPlayer[p].player_obj);
    } else {
        MBModelDispOff(GwPlayer[p].player_obj);
    }
}

// The train's run, one leg: forward from its stop to the next, or backward to the one before. The rider (a player, or
// -1) sits on the car; skip is a player the train passes by (the station's rider). Returns the players knocked off.
#define WL_TRAIL 12
static Vec wl_trail_at[WL_TRAIL];
static Vec wl_trail_dir[WL_TRAIL];
static Vec wl_fly_from[4];
static Vec wl_fly_to[4];
static s8 wl_fly_frame[4];

static void wl_fly_step(void) {
    s32 p;

    for (p = 0; p < 4; p++) {
        Object* o = GwPlayer[p].player_obj;
        f32 t;

        if (wl_fly_frame[p] <= 0) {
            continue;
        }
        t = (30 - --wl_fly_frame[p]) / 30.0f;
        o->coords.x = wl_fly_from[p].x + (wl_fly_to[p].x - wl_fly_from[p].x) * t;
        o->coords.y = wl_fly_from[p].y + 4.0f * t * (1.0f - t) * 40.0f * WL_UNIT;
        o->coords.z = wl_fly_from[p].z + (wl_fly_to[p].z - wl_fly_from[p].z) * t;
        if (wl_fly_frame[p] == 0) {
            wl_player_shown(p, 0);
        }
    }
}

static u32 wl_train_run(s32 forward, s32 rider, s32 skip) {
    s32 stop = WL_STOP;
    s32 leg = forward ? stop : (stop + 2) % 3;
    s32 track = wl_tracks[leg];
    s32 n = D_80105218_shared_board[track].chainIndicies;
    Object* lead = forward ? wl_engine : wl_car;
    Object* follow = forward ? wl_car : wl_engine;
    f32 radius = (forward ? 20.0f : 15.0f) * WL_UNIT;
    u32 mask = 0;
    s32 ring = 0;
    s32 i;
    s32 j;
    s32 k;
    s32 p;

    // The follower's trail, from it to the lead, so it keeps its place behind.
    for (j = 0; j < WL_TRAIL; j++) {
        f32 t = (f32)j / WL_TRAIL;

        wl_trail_at[j].x = follow->coords.x + (lead->coords.x - follow->coords.x) * t;
        wl_trail_at[j].y = follow->coords.y + (lead->coords.y - follow->coords.y) * t;
        wl_trail_at[j].z = follow->coords.z + (lead->coords.z - follow->coords.z) * t;
        HuVecCopy3F(&wl_trail_dir[j], &follow->rot);
    }
    for (p = 0; p < 4; p++) {
        wl_fly_frame[p] = 0;
    }
    for (i = 1; i < n; i++) {
        s16 to = MBMasuLinkMasuIdGet(track, forward ? i : n - 1 - i);
        Vec from;
        Vec end;
        s32 steps;

        HuVecCopy3F(&from, &lead->coords);
        HuVecCopy3F(&end, wl_space(to));
        if (!forward && i == n - 1) {
            end.x += wl_back_end[leg][0] * WL_UNIT;
            end.z += wl_back_end[leg][1] * WL_UNIT;
        }
        steps = (s32)(HuVecDistance(&end, &from) / (2.0f * WL_UNIT));
        if (steps < 1) {
            steps = 1;
        }
        MBVecDirGet(&end, &from, &lead->rot);
        for (k = 1; k <= steps; k++) {
            f32 t = (f32)k / steps;

            lead->coords.x = from.x + (end.x - from.x) * t;
            lead->coords.y = from.y + (end.y - from.y) * t;
            lead->coords.z = from.z + (end.z - from.z) * t;
            HuVecCopy3F(&follow->coords, &wl_trail_at[ring]);
            HuVecCopy3F(&follow->rot, &wl_trail_dir[ring]);
            HuVecCopy3F(&wl_trail_at[ring], &lead->coords);
            HuVecCopy3F(&wl_trail_dir[ring], &lead->rot);
            ring = (ring + 1) % WL_TRAIL;

            for (j = 0; j < wl_hit_count[leg]; j++) {
                s16 space = wl_hits[leg][j];

                if (HuVecDistance(&lead->coords, wl_space(space)) >= radius) {
                    continue;
                }
                for (p = 0; p < 4; p++) {
                    Object* o = GwPlayer[p].player_obj;
                    f32 dx;
                    f32 dz;
                    f32 d;

                    if (p == skip || (mask & (1 << p)) ||
                        MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx) != space) {
                        continue;
                    }
                    mask |= 1 << p;
                    MBPlayerVibrate(p, 3);
                    // Knocked away from the train, then gone until it is over; sent to the start.
                    dx = o->coords.x - lead->coords.x;
                    dz = o->coords.z - lead->coords.z;
                    d = sqrtf(dx * dx + dz * dz);
                    if (d < 1.0f) {
                        dx = 1.0f;
                        dz = 0.0f;
                        d = 1.0f;
                    }
                    HuVecCopy3F(&wl_fly_from[p], &o->coords);
                    wl_fly_to[p].x = o->coords.x + dx / d * 100.0f * WL_UNIT;
                    wl_fly_to[p].y = o->coords.y;
                    wl_fly_to[p].z = o->coords.z + dz / d * 100.0f * WL_UNIT;
                    wl_fly_frame[p] = 30;
                    MBMoveMasuSet(p, 0, 0);
                }
            }
            wl_fly_step();
            if (rider >= 0) {
                Object* o = GwPlayer[rider].player_obj;

                o->coords.x = wl_car->coords.x;
                o->coords.y = wl_car->coords.y + 7.0f * WL_UNIT;
                o->coords.z = wl_car->coords.z;
                HuVecCopy3F(&o->rot, &wl_car->rot);
            }
            HuPrcVSleep();
        }
    }
    GwSystem.boardData.bytes[16] = forward ? (stop + 1) % 3 : leg;
    for (k = 0; k < 30; k++) {
        wl_fly_step();
        HuPrcVSleep();
    }
    return mask;
}

// The players the train knocked off, at the start: shown falling onto it, then the camera back.
static void wl_show_hits(u32 mask) {
    Vec* start = wl_space(WL_START);
    s32 p;
    s32 k;

    wl_fade_out();
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(start);
    MBCameraPos3DSet(start);
    HuPrcSleep(5);
    // Each where MP3 lays out players sharing the start, shown above it, and dropped onto it.
    for (p = 0; p < 4; p++) {
        if (mask & (1 << p)) {
            Object* o = GwPlayer[p].player_obj;

            MBPlayerPosFixSet(p, 0);
            HuVecCopy3F(&wl_fly_to[p], &o->coords);
            o->coords.y += 120.0f * WL_UNIT;
            wl_player_shown(p, 1);
        }
    }
    wl_fade_in();
    for (k = 1; k <= 80; k++) {
        f32 fall = k < 20 ? 1.0f - k / 20.0f : 0.0f;

        for (p = 0; p < 4; p++) {
            if (mask & (1 << p)) {
                Object* o = GwPlayer[p].player_obj;

                o->coords.x = wl_fly_to[p].x;
                o->coords.y = wl_fly_to[p].y + 120.0f * WL_UNIT * fall * fall;
                o->coords.z = wl_fly_to[p].z;
                if (k == 1 || k == 40) {
                    combined_board_trace(20, p * 100 + k, (s32)(o->coords.x - start->x), (s32)(o->coords.z - start->z));
                    combined_board_trace(21, p, o->flags, (s32)(o->coords.y - start->y));
                }
            }
        }
        HuPrcVSleep();
    }
    wl_fade_out();
    for (p = 0; p < 4; p++) {
        if (mask & (1 << p)) {
            MBPlayerPosFixSet(p, 0);
        }
    }
    wl_camera_back();
    wl_fade_in();
}

// The direction block, MP2's (its func_80048860's): MP3's own block over the player (EE660.c's star block, the model
// MP2's), hit as MP3's is, with A or at once by a computer, which shows the way the train goes over the player's head
// with MP2's sound for it: back one time in six, as MP2 has it, else forward. Returns 1 for forward; the way stays
// shown until wl_direction_shown(-1, 0).
#define WL_BLOCK (GUEST_DATA | 0x000A0193)
#define WL_FORWARD_SIGN 0x000A0198 // MP2's data numbers
#define WL_BACK_SIGN 0x000A0199
#define WL_FORWARD_SOUND 0xC       // MP2's sound effects
#define WL_BACK_SOUND 0xD

void func_800DAAAC_shared_board_000EE6CC(omObjData* arg0);
extern u8 D_80105700_shared_board; // the dice block: whether it has been hit
extern f32 D_80105708_shared_board; // its height over the player
extern u8 D_8010570F_shared_board; // the kind of block (2, a star or direction block: no number)
s32 combined_board_sound(s32 fx);
__asm__(".globl combined_board_sound\n combined_board_sound = 0x8F000F5C\n");

static s16 wl_sign = -1;
static s16 wl_sign_sprite = -1;

// MP2's sound effect fx, played as MP3's (src/boards.cpp's merge_sfx); none without MP2's.
static void guest_sound(s32 fx) {
    s32 id = combined_board_sound(fx);

    if (id >= 0) {
        HuAudFXPlay(id);
    }
}

// EE660.c's func_800DC718_shared_board for a guest's model (MP3's DataRead reads MP3's files only), with no motions.
static void guest_block_create(s32 p, s32 model) {
    UnkDiceRelated* entry = &D_800CDBD0_main[p];
    GuestBoard* g = guest_board();
    omObjData* dice;
    s32 i;

    if (entry->unk_16 != -1 || g == NULL) {
        return;
    }
    D_80105708_shared_board = 25.0f;
    func_800DBEC0_shared_board(p);
    entry->unk_0A = 0;
    entry->unk_16 = Hu3DModelCreate(guest_file(g->fs, (model >> 16) & 0x3FFF, model & 0xFFFF), 0x6A9);
    func_8001C8A8_main(entry->unk_16, 1);
    Hu3DModelScaleSet(entry->unk_16, 0.0f, 0.0f, 0.0f);
    func_8001C2FC_main(entry->unk_16, 0x20000, 0x20000);
    entry->unk_2C = NULL;
    for (i = 0; i < 6; i++) {
        entry->unk_1A[i] = -1;
    }
    func_8001C448_main(entry->unk_16);
    func_8001C954_main(entry->unk_16);
    D_80105700_shared_board = 0;
    dice = omAddObj(-0x8000, 1, 1, -1, func_800DAAAC_shared_board_000EE6CC);
    entry->dice = dice;
    dice->model[0] = entry->unk_16;
    omSetStatBit(dice, 0xA0);
    dice->trans.x = GwPlayer[p].player_obj->coords.x;
    dice->trans.y = GwPlayer[p].player_obj->coords.y + D_80105708_shared_board;
    dice->trans.z = GwPlayer[p].player_obj->coords.z;
    dice->rot.y = -90.0f;
    dice->scale.z = dice->scale.y = dice->scale.x = dice->rot.x = dice->rot.z = 0.0f;
    dice->work[0] = 0;
    dice->work[1] = 0x87;
    dice->work[2] = 0;
    dice->work[3] = p;
    entry->unk48 = 1.0f;
    entry->unk40 = 0.0f;
    entry->unk44 = 1.0f;
    HuAudFXPlay(0x10E);
    D_8010570F_shared_board = 2; // a block of no number, as the star block (func_800DC9F8_shared_board)
}

// The way shown over player p's head (MP2's sign for it), or taken down with -1.
static void wl_direction_shown(s32 p, s32 forward) {
    GuestBoard* g = guest_board();
    s32 sign = forward ? WL_FORWARD_SIGN : WL_BACK_SIGN;
    void* data;
    Vec pos;
    f32 pos2d[2];

    if (wl_sign != -1) {
        HuSprGrpKill(wl_sign);
        HuSprKill(wl_sign_sprite);
        wl_sign = wl_sign_sprite = -1;
    }
    if (p < 0 || g == NULL || (data = guest_file(g->fs, (sign >> 16) & 0x3FFF, sign & 0xFFFF)) == NULL) {
        return;
    }
    wl_sign_sprite = func_80055810_main(data);
    DataClose(data);
    wl_sign = HuSprGrpCreate(1, 5);
    func_80055024_main(wl_sign, 0, wl_sign_sprite, 0);
    HuSprPriSet(wl_sign, 0, 0x4000);
    HuSprAttrSet(wl_sign, 0, 0x1000);
    func_800550F4_main(wl_sign, 0, 1);
    pos.x = GwPlayer[p].player_obj->coords.x;
    pos.y = GwPlayer[p].player_obj->coords.y + D_80105708_shared_board;
    pos.z = GwPlayer[p].player_obj->coords.z;
    MBCamera3Dto2D(&pos, pos2d);
    func_80054904_main(wl_sign, 0, pos2d[0], pos2d[1]);
}

static s32 wl_direction_block(s32 p) {
    GW_PLAYER* me = &GwPlayer[p];
    s32 forward = (rand8() % 6) != 0;
    s32 i;

    guest_block_create(p, WL_BLOCK);
    HuPrcSleep(20);
    while (!(me->stat & 1) && !(D_800D5558_main[me->pad] & 0x8000)) {
        HuPrcVSleep();
    }
    MBPlayerMotionSet(p, 2, 0);
    func_800EE688_shared_board(me->player_obj, 2.0f, -0.3f);
    HuPrcSleep(5);
    func_800DCBCC_shared_board(p);
    func_800F2388_shared_board(p, -1, 0, 10, 2);
    // The block bursts (its object's state 2) and func_800DCA64_shared_board takes it down; no Star's hit
    // (func_800DDBC8_shared_board, which gives one) follows, as none follows a coin block's (func_800DDE3C).
    for (i = 0; i < 60 && D_800CDBD0_main[p].unk_16 != -1; i++) {
        HuPrcVSleep();
    }
    combined_board_trace(22, p, i, D_800CDBD0_main[p].unk_16);
    D_8010570F_shared_board = 0;
    guest_sound(forward ? WL_FORWARD_SOUND : WL_BACK_SOUND);
    wl_direction_shown(p, forward);
    HuPrcSleep(30);
    combined_board_trace(20, p, forward, combined_board_sound(forward ? WL_FORWARD_SOUND : WL_BACK_SOUND));
    return forward;
}

// A station (spaces 174, 176, 178), passed with the train there: 5 coins to ride one leg, forward or back, off at the
// station beside its new stop, the walk going on from there. The train runs over who stands on its track.
static void WlStation(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 stop = WL_STOP;
    Process* proc;
    Vec to;
    s32 forward;
    u32 mask;

    if (cur >= 4 || space != wl_stations[stop]) {
        return;
    }
    func_800DBEC0_shared_board(cur);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, wl_faces[stop]);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    if (me->coin < 5) {
        wl_say(WL_STATION_SPEAKER, 0x675);
    } else if (wl_ask(WL_STATION_SPEAKER, 0x66F, me->coin < 25) != 0) {
        wl_say(WL_STATION_SPEAKER, 0x670);
    } else {
        MBCoinChangeCreate(cur, -5);
        MBCoinTakeCreate(cur, -5);
        HuPrcSleep(30);
        to.x = wl_car->coords.x;
        to.y = wl_car->coords.y + 7.0f * WL_UNIT;
        to.z = wl_car->coords.z;
        wl_jump(me->player_obj, &to, 20, 15.0f * WL_UNIT);
        HuPrcSleep(10);
        wl_say(WL_STATION_SPEAKER, 0x671);
        forward = wl_direction_block(cur);
        wl_say(WL_STATION_SPEAKER, forward ? 0x672 : 0x673);
        wl_direction_shown(-1, 0);
        mask = wl_train_run(forward, cur, cur);
        combined_board_trace(17, stop, forward, mask);
        if (mask != 0) {
            wl_show_hits(mask);
        }
        wl_say(WL_STATION_SPEAKER, 0x674);
        stop = WL_STOP;
        wl_jump(me->player_obj, wl_space(wl_stations[stop]), 20, 15.0f * WL_UNIT);
        MBMoveMasuSet(cur, wl_station_at[stop][0], wl_station_at[stop][1]);
    }
    func_800DB884_shared_board(cur);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// The happening (its ? spaces): the train runs on a leg, over anyone on its track, the lander too.
static void wl_happening(void) {
    u32 mask;

    wl_fade_out();
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(&wl_engine->coords);
    MBCameraPos3DSet(&wl_engine->coords);
    HuPrcSleep(5);
    wl_fade_in();
    mask = wl_train_run(1, -1, -1);
    combined_board_trace(18, WL_STOP, 1, mask);
    if (mask != 0) {
        wl_show_hits(mask);
    } else {
        wl_fade_out();
        wl_camera_back();
        wl_fade_in();
    }
}

// The Hootenanny (space 171, passed): 20 coins to bring every other player to it.
static void WlHootenanny(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    Process* proc;
    s32 p;

    if (cur >= 4) {
        return;
    }
    func_800DBEC0_shared_board(cur);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, 152);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    if (me->coin < 20) {
        wl_say(WL_HOOTENANNY_SPEAKER, 0xF0);
    } else if (wl_ask(WL_HOOTENANNY_SPEAKER, 0xEF, 0) != 0) {
        wl_say(WL_HOOTENANNY_SPEAKER, 0xF1);
    } else {
        MBCoinChangeCreate(cur, -20);
        MBCoinTakeCreate(cur, -20);
        HuPrcSleep(30);
        wl_say(WL_HOOTENANNY_SPEAKER, 0xF2);
        wl_fade_out();
        // Everyone on the space, laid out as MP3 lays out players who share one.
        for (p = 0; p < 4; p++) {
            if (p != cur) {
                MBMoveMasuSet(p, me->clink, me->cidx);
            }
        }
        for (p = 0; p < 4; p++) {
            if (p != cur) {
                MBPlayerPosFixSet(p, 0);
            }
        }
        wl_fade_in();
        combined_board_trace(19, cur, me->clink, me->cidx);
        wl_say(WL_HOOTENANNY_SPEAKER, 0xF3);
        HuPrcSleep(30);
    }
    func_800DB884_shared_board(cur);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// The guest's own events that are ported, by the guest's routine's address: MP3's in their place.
static void (*guest_own_event(u32 fn))(void) {
    if (guest_read == WESTERN_LAND) {
        switch (fn) {
            case 0x80110794:
                return WlStation;
            case 0x8010FD84:
                return WlHootenanny;
        }
    }
    return NULL;
}

static void western_land_setup(GuestBoard* g) {
    wl_engine = guest_model(0x74);
    wl_car = guest_model(0x75);
    wl_train_place();
    guest_happening = wl_happening;
    combined_board_trace(13, WL_STOP, MBMasuLinkMasuIdGet(wl_tracks[WL_STOP], 0), wl_car != NULL);
}

// ---- Chilly Waters' setup, the guest's while it plays.

// A test's start (COMBINED_BOARD_START): every player one space before the guest's space testStart on its path, so the
// first move passes it. Set at the party's start (MB1_SaveInit), placed at the board's first setup, its spaces read.
static s32 test_start_pending;

// Where a space is: its path (link) and its place on it, the first path it is on; 0 when it is on none.
static s32 space_place(s16 space, s32* link, s32* i) {
    for (*link = 0; *link < D_80105212_shared_board; (*link)++) {
        for (*i = 0; *i < D_80105218_shared_board[*link].chainIndicies; (*i)++) {
            if (MBMasuLinkMasuIdGet(*link, *i) == space) {
                return 1;
            }
        }
    }
    return 0;
}

// Baby Bowser's space, where the Bowser Bomb's Bowser walks from (mp3-patches/bowser_bomb.c), on every MP2 board alike:
// MP2 keeps Baby Bowser at one of Toad's places, and moves him to Toad's last one each time a Star is bought. Here,
// the place of the Star before this one in the party's order of Stars (at the party's first Star, its last), passing
// any that is this Star's own: its Star space, the path beside his place that Bowser walks from. -1 with no guest
// board (MP1's and MP3's boards: Bowser's Chance Time instead).
s16 combined_baby_bowser_space(void) {
    GuestBoard* g = guest_board();
    s16 now;
    s16 at;
    s32 i;

    if (g == NULL) {
        return -1;
    }
    now = mb1ev_StarMasu[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]];
    for (i = 1; i < STAR_POSITIONS_TOTAL; i++) {
        at = mb1ev_StarMasu[GwSystem.star_spawn_indices[(GwSystem.current_star_spawn - i + STAR_POSITIONS_TOTAL) %
            STAR_POSITIONS_TOTAL]];
        if (at != now) {
            return at;
        }
    }
    return -1;
}

static void test_start(GuestBoard* g) {
    s32 link;
    s32 i;
    s32 p;
    s32 j;

    if (!test_start_pending || g->testStart < 0) {
        return;
    }
    test_start_pending = 0;
    if (g->testStart & 0x4000) {
        for (p = 0; p < 4; p++) {
            GwPlayer[p].itemNo[MBItemFindEmpty(p)] = ITEM_SKELETON_KEY;
        }
    }
    if (g->testStart & 0x1000) {
        for (j = 0; j < gTotalSpaces; j++) {
            if (MBMasuGet(j)->space_type == 1) {
                MBMasuGet(j)->space_type = 4;
            }
        }
    }
    if (g->testStart & 0x2000) {
        for (p = 0; p < 4; p++) {
            GwPlayer[p].coin = 40;
        }
    }
    if (g->testStart & 0x0800) {
        GwPlayer[0].itemNo[MBItemFindEmpty(0)] = 20;
    }
    if (!space_place(g->testStart & 0x7FF, &link, &i)) {
        return;
    }
    if (i > 0) {
        i--;
    } else {
        // A path's first space: the space before it is the end of a path joined to it (MERGE), if one is.
        for (j = 0; j < g->events; j++) {
            if (g->event[j].kind == MERGE && g->event[j].a == link && g->event[j].b == 0) {
                space_place(g->event[j].space, &link, &i);
                break;
            }
        }
    }
    for (p = 0; p < 4; p++) {
        MBMoveMasuSet(p, link, i);
    }
}

RECOMP_PATCH void MB1_SaveInit(void) {
    GwSystem.boardData.bytes[GUEST_SAVE_BYTE] = GUEST_SAVED | combined_board_guest(); // the party's board, saved
    omInitObjMan(0xA, 0);
    MBMoveMasuSet(0, 0, 0);
    MBMoveMasuSet(1, 0, 0);
    MBMoveMasuSet(2, 0, 0);
    MBMoveMasuSet(3, 0, 0);
    test_start_pending = 1;
    GWBoardFlagSet(3);
    MB1Ev_StarShuffle();
    GWBoardFlagClear(0x12);
    GwSystem.bank_coins = 0;
    GwSystem.slow_dice_flags = 0;
    GwSystem.forceShopHost = 0;
    GwSystem.boardData.halfWordBytes[1] = 0;
    omOvlReturnEx(1);
}

static void item_hooks_set(void) {
    MBItemHookSet(0, &MB1Ev_Teresa);
    MBItemHookSet(1, &MB1Ev_ItemMajinLamp);
    MBItemHookSet(9, &MB1Ev_ItemMajinLampStar);
    MBItemHookSet(2, &MB1Ev_ItemWarpBlock);
    MBItemHookSet(3, &MB1Ev_ItemRobBox);
    MBItemHookSet(4, &MB1Ev_KSuitStart);
    MBItemHookSet(5, &MB1Ev_KSuitEnd);
    MBItemHookSet(6, &MB1Ev_ItemKinoko);
    MBItemHookSet(7, &MB1Ev_ItemShake);
    MBItemHookSet(8, &MB1Ev_ItemPhoneMove);
    MBItemHookSet(0xA, &MB1Ev_ItemNKinoko);
    MBItemHookSet(0xB, &MB1Ev_ItemRKinoko);
    MBItemHookSet(0xE, &MB1Ev_ItemShopPhone);
    MBItemHookSet(0xF, &MB1Ev_ItemKoopaPhone);
    MBItemHookSet(0x10, &MB1Ev_ItemStarYoke);
    MBItemHookSet(0x11, &MB1Ev_ItemKeyManUse);
    MBItemHookSet(0x12, &MB1Ev_ItemNullUse);
    MBItemHookSet(0x13, &MB1Ev_ItemExchangeBox);
    MBItemHookSet(0x14, &MB1Ev_ItemGambleCoin);
    MBItemHookSet(0x15, &MB1Ev_ItemAfter5);
    MBItemHookSet(0xC, &MB1Ev_ItemKoopaNKinoko);
    MBItemHookSet(0xD, &MB1Ev_ItemKoopaRKinoko);
    MBComItemDecideHookSet(&MB1_ComItemDecide);
}

// The board camera's near and far (FA250.c's func_800E9358): its eye's distance from what it looks at, less and more
// 1000. MP2's backgrounds look from about five times as far as MP3's (11130 for Western Land, 2121 for Chilly Waters),
// and there 2 near far / (far - near), a term of the projection, is past the 32767 a matrix's 16.16 holds: every
// model in that camera (players, spaces, the board's own) drew nowhere. Half the distance for near keeps it in.
extern Vec D_80103420_shared_board;
extern Vec D_8010342C_shared_board;

static void guest_clip_set(void) {
    f32 d = HuVecDistance(&D_80103420_shared_board, &D_8010342C_shared_board);

    if ((d - 1000.0f) * (d + 1000.0f) / 1000.0f > 30000.0f) {
        func_800E9344_shared_board(d * 0.5f, d + 1000.0f);
    }
}

static void guest_object_setup(GuestBoard* g) {
    s32 last = g->stars - 1;
    s32 i;

    omInitObjMan(0xA0, 0x28);
    HmfLightColorSet(1, 0xFF, 0xFF, 0xFF);
    HmfLightColorSet(2, 0xC8, 0xC8, 0xC8);
    MBObjectSetup(HOST_BG, 0x23A, 5, 0);
    guest_clip_set();
    guest_blocks_set();
    item_hooks_set();

    // The guest's stars and their Toads in Chilly Waters' tables, the places past its last its last's.
    for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
        mb1ev_StarMasu[i] = g->starMasu[i < g->stars ? i : last];
        mb1ev_StarGuideMasu[i] = g->toadMasu[i < g->stars ? i : last];
        D_8011D37C_ChillyWaters[i] = mb1ev_StarGuideMasu[i];
        D_8011D334_ChillyWaters[i][0] = 0;
        D_8011D334_ChillyWaters[i][1] = 0;
        MBMasuTypeSet(mb1ev_StarMasu[i], 0);
    }
    if (g->boos > 0) {
        D_8011D39C_ChillyWaters[0] = g->booMasu[0];
    }
    for (i = 0; i < 2; i++) {
        D_8011D3A0_ChillyWaters[i] = g->bankCoinMasu[i < g->banks ? i : 0];
    }

    for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
        MBMasuStarSet(i, mb1ev_StarGuideMasu[i]);
    }
    if (GWBoardFlagCheck(0xE) != 0) {
        GWBoardFlagClear(0xE);
        MB1Ev_StarNextPos();
    }
    MB1Ev_StarMasuInit();
    MB1_StarGuideCreateAll();
    if (g->boos > 0) {
        MB1_TeresaGuideCreateAll();
        guest_boo2_create(g);
    }
    if (g->banks > 0) {
        MB1_BankCoinCreateAll();
    }
    guest_happening = NULL;
    if (guest_read == WESTERN_LAND) {
        western_land_setup(g);
    }
    test_start(g);
    func_800EBDAC_shared_board();
    guest_events_add(g);
    combined_board_trace(3, D_80105212_shared_board, D_80105218_shared_board[0].chainIndicies,
        MBMasuLinkMasuIdGet(0, 0));
    combined_board_trace(4, MBMasuLinkMasuIdGet(0, D_80105218_shared_board[0].chainIndicies - 1),
        guest_event(MBMasuLinkMasuIdGet(0, 0), MERGE) != NULL, guest_event(MBMasuLinkMasuIdGet(0, 0), SPLIT) != NULL);
}

RECOMP_PATCH void MB1_ObjectSetup(void) {
    Vec sp10;
    SpaceData* space;
    GuestBoard* g = guest_board();
    s32 i;

    if (g != NULL) {
        guest_object_setup(g);
        return;
    }

    omInitObjMan(0xA0, 0x28);
    HmfLightColorSet(1, 0xFF, 0xFF, 0xFF);
    HmfLightColorSet(2, 0xC8, 0xC8, 0xC8);
    MBObjectSetup(3, 0x23A, 5, 0);
    MBMasuBlockTblExtSet(&D_8011D31C_ChillyWaters);
    MBMasuBlockTblSet(D_8011D320_ChillyWaters);
    space = MBMasuGet(0x77);
    MBVecDirGet(&space->coords, &MBMasuGet(0x73)->coords, &sp10);
    MBMasuArrowAngleAdd(MBVecAngleGet(&sp10) + 180.0f);
    space = MBMasuGet(0x7C);
    MBVecDirGet(&space->coords, &MBMasuGet(0x6E)->coords, &sp10);
    MBMasuArrowAngleAdd(MBVecAngleGet(&sp10) + 180.0f);
    space = MBMasuGet(0x8F);
    MBVecDirGet(&space->coords, &MBMasuGet(0x80)->coords, &sp10);
    MBMasuArrowAngleAdd(MBVecAngleGet(&sp10) + 180.0f);
    item_hooks_set();

    for (i = 0; i < 8; i++) {
        MBMasuStarSet(i, mb1ev_StarGuideMasu[i]);
    }
    if (GWBoardFlagCheck(0xE) != 0) {
        GWBoardFlagClear(0xE);
        MB1Ev_StarNextPos();
    }
    MB1Ev_StarMasuInit();
    MB1_StarGuideCreateAll();
    MB1_TeresaGuideCreateAll();
    MB1_BankCoinCreateAll();
    func_801088B4_ChillyWaters();
    func_80108B24_ChillyWaters();
    func_80108BA4_ChillyWaters();
    func_80116AA0_ChillyWaters();
    func_800EBDAC_shared_board();
    omAddPrcObj(MB1Ev_SnowmanObjMain, 0x4800, 0, 0);
}

extern event_table_entry mb1_SpecialEventTbl[];
extern event_table_entry mb1_TeresaEventTbl[];
extern event_table_entry mb1_TurnStatusEventTbl[];

RECOMP_PATCH void MB1_Create(void) {
    GuestBoard* g = guest_board();
    // A guest board plays its own song, added after MP3's in MP3's music bank (src/boards.cpp).
    s16 song = (g != NULL && g->music >= 0) ? g->music : 0x18;

    HuAudSeqPlay(song);
    D_800CE198_main = song;
    func_800F8D6C_shared_board(song);
    Hu3DCamInit(2);
    MB1_ObjectSetup();
    if (g != NULL) {
        // Chilly Waters' own events stay out: its snowmen, its Boo, bank and shop at its spaces (the guest's at its own).
        MBHatenaFuncSet(&GuestHappening);
        MBMasuEventTblAdd(mb1_TurnStatusEventTbl); // the Mushrooms' at each turn's start, as on any board
        MBStart(0);
        return;
    }
    MBMasuEventTblAdd(mb1_CommonEventTbl);
    MBMasuEventTblAdd(mb1_SpecialEventTbl);
    MBHatenaFuncSet(&MB1Ev_SnowmanStart);
    MBMasuEventTblAdd(mb1_TeresaEventTbl);
    MBMasuEventTblAdd(mb1_TurnStatusEventTbl);
    MBStart(0);
}
