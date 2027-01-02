// The combined program's: a board from MP2 or MP1 played in MP3 (src/boards.cpp is the program's side, which reads the
// board from its game's ROM). MP3 plays it in Chilly Waters' overlay (its board 0), the host, whose setup is replaced here while a
// guest board is chosen: the guest's background and spaces in place of Chilly Waters', its stars, Toads, Boo and bank
// where the guest has them, and its paths' joins and forks as MP3 events. The party, its items, characters and rules
// are MP3's. tools/mp3_patches.sh adds this file to MP3's patches for the combined program only.
//
// MP2's and MP1's ROMs are in MP3's cartridge space past MP3's own (src/boards.cpp), so MP3's own reading of its files
// and backgrounds reads the guest's at the addresses combined_board_info gives.

#include "patches.h"
#include "game/board.h"
#include "game/data.h"
#include "game/hmfman.h"
#include "game/util.h"
#include "game/wipe.h"
#include "game/audio.h"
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
#include "overlays/ovl_80_shared_board/1063F0.h"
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
s32 combined_board_costume(s32 id, s32 chr);
__asm__(".globl combined_board_costume\n combined_board_costume = 0x8F000F98\n");

// A player's motion, whoever's turn it is (p, or -1 for the current player): MP3's MBPlayerMotionSet plays it on the
// current player alone (and on the Koopa Kid's suit they may wear) and does nothing to anyone else, so a player Pirate
// Land's cannon or Western Land's train hit on another's turn stood upright and stiff through the whole flight and
// at the start, the others stood frozen through the Hootenanny, and those on Horror Land's Mr. I's way slid ahead
// of him upright. MP2 sets their motion on their model (its cannon's
// 80044494(player's model, 4, 2), the train's 80106F94, the Hootenanny's 8011027C and 80110358), as MP3's own
// boards do for a player not on their turn (w06's MBMotionSet(player's model, 4, 2)).
static void guest_player_motion(s32 p, s16 motion, u16 flags) {
    if ((p < 0) || (p == GwSystem.current_player_index)) {
        MBPlayerMotionSet(p, motion, flags);
    } else {
        MBMotionSet(GwPlayer[p].player_obj, motion, flags);
    }
}

// The sound driver's settings copied from its defaults (0x6C bytes), as MP3's boot (lib/marioparty3's src/gameman.c)
// does just before it starts the driver (func_800007FC_main), with combined_boards_map first: the guest ROMs mapped and
// their boards' songs merged into MP3's music bank (src/boards.cpp) before the driver reads the bank's header, whose
// count of songs is the most it ever plays.
void combined_boards_map(void);
__asm__(".globl combined_boards_map\n combined_boards_map = 0x8F000F74\n");
u32* func_80000E9C_main(void);

RECOMP_PATCH void func_80000EA8_main(str800D5298* arg0) {
    u32* from;
    s32 i;

    combined_boards_map();
    from = func_80000E9C_main();
    for (i = 0; i < 0x6C / 4; i++) {
        ((u32*)arg0)[i] = from[i];
    }
}

// libaudio's alHeapInit, which only the sound driver's start calls: its heap, which MP3 gives 512 KB at 0x802E0000
// with little of it left once MP3's own banks are in, moved to 1 MB at 0x80400000 (MP3, a 4 MB game, never uses RDRAM
// past it, and each game's slot keeps its own), so the guest boards' instrument banks and effects fit beside MP3's.
#define AUDIO_HEAP 0x80400000
#define AUDIO_HEAP_SIZE 0x100000

// MP3's permanent heap (lib/marioparty3's src/mallocperm.c), which main gives 1.6 MB at 0x80140000, up to the sound
// heap's place at 0x802E0000: grown into that place's 512 KB, which the sound heap's move above leaves unused. A guest
// board fills the 1.6 MB more than MP3's own boards do (Wario's Battle Canyon's setup, background tiles and minigame
// roulette left 50 KB free, in holes of 10 KB at most), and MP3's allocations never check for NULL: as the roulette
// closed on Totem Pole Pound, the sprite drawing's 16 KB buffer (HuMemAlloc(0x4000)) got none, and HuMemAllocTag wrote
// its header at 0x4010, a crash (issue #285).
#define PERM_HEAP 0x80140000
#define PERM_HEAP_SIZE 0x1A0000
#define PERM_HEAP_GROWN (0x80360000 - PERM_HEAP)

extern HeapNode* perm_heap_addr;

RECOMP_PATCH HeapNode* HuMemHeapInitPerm(void* ptr, u32 size) {
    if ((u32)ptr == PERM_HEAP && size == PERM_HEAP_SIZE) {
        size = PERM_HEAP_GROWN;
    }
    perm_heap_addr = (HeapNode*)HuMemHeapInit(ptr, size);
    return perm_heap_addr;
}

RECOMP_PATCH void func_80077250_main(u32* heap, u8* base, s32 len) {
    if ((u32)base == 0x802E0000 && len == 0x80000) {
        base = (u8*)AUDIO_HEAP;
        len = AUDIO_HEAP_SIZE;
    }
    if (((u32)base & 0xF) != 0) {
        base += 0x10 - ((u32)base & 0xF);
    }
    heap[0] = (u32)base; // base
    heap[2] = len;
    heap[3] = 0; // count
    heap[1] = (u32)base; // cur
}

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
    /* 0x64C */ s16 game;      // its game: GAME_MP2 or GAME_MP1
    /* 0x64E */ s16 options;   // a test's bits only (TEST_BONUS, TEST_TOADS, TEST_BABY, TEST_NIGHT): the party's MP1
                               // options are asked for apart (mp1_options, below), as MP3's own boards have them too
    /* 0x650 */ u32 rom;       // its game's ROM's place in MP3's cartridge space
    /* 0x654 */ u32 models;    // its game's board models' table: {data number, its shadow's, scale, shadow's}
    /* 0x658 */ s16 mapBg;     // its board's whole-board picture, the Board view's (in hvq, as bg), -1 none
    /* 0x65A */ s16 eventSong; // the song its event plays besides its own (Bowser Land's parade), -1 none
    /* 0x65C */ s16 resultsBg; // its game's Results picture of its board, after a minigame (in hvq, as bg), -1 none
    /* 0x660 */ u32 logo;      // its board's logo, its own pause screen's (its data number in fs, dir << 16 | file), 0 none
    /* 0x664 */ s16 starSong; // the song its Star show plays (MB1Ev_StarMapView), -1 none
    /* 0x668 */ u32 signs[2];  // an MP1 board's Piranha Plant pot signs of Waluigi and Daisy (MP1 has neither), its sign
                               // model 0x1D's with their face: data numbers in fs, 0 none (peach_spot_show)
    /* 0x670 */ s16 addedShops;       // the item shops an MP1 board has while the party's Item Shop option is on
                                      // (MP1_ITEM_SHOP): MBMasuCreate puts them in shops and shopMasu then
    /* 0x672 */ s16 addedShopSpace[2]; // each one's space, where a player passes it (its SHOP event's)
    /* 0x678 */ Vec addedShopAt[2];    // and where it stands, in the units of the board's file
    /* 0x690 */ s16 battleSpaces[4];   // an MP1 board's Mini-Game and Mushroom spaces that are battle spaces while the
                                       // party's Battle Spaces option is on (MP1_BATTLE_SPACES), -1 none
    /* 0x698 */ u32 mp2Fs; // MP2's file system, whichever game's the board is, 0 without MP2: the players' costumes'
                           // (COSTUME_DATA), and an MP1 board's battle spaces' picture's
    /* 0x69C */ s16 gameGuys[2]; // its blue spaces that are Game Guy spaces while the party's Game Guy Spaces option is
                                 // on (GUEST_GAME_GUY), one on an MP1 board, two on an MP2 board, -1 none
} GuestBoard; // size 0x6A0

#define GAME_MP2 1
#define GAME_MP1 2

// The party's MP1 options, saved with it (MP1's Event Block, below, has the rest of them).
static s32 mp1_options(void);
#define MP1_OPTIONS mp1_options()
#define MP1_ITEM_SHOP 0x40 // an MP1 board's only: it has item shops (addedShops), which MP1 never gave it, if asked for
#define MP1_BATTLE_SPACES 0x80 // an MP1 board's only too: a few of its spaces are battle spaces (battleSpaces), as MP2's

// The host: Chilly Waters, its board file and background.
#define HOST_BOARD 0
#define HOST_SPACES ((0x13 << 16) | 0x23A)
#define HOST_BG 3
#define HOST_MAP_BG 5 // Chilly's Board view picture (MBObjectSetup's, which MBMapFullMain loads)
#define HOST_RESULTS_BG 4 // Chilly's Results picture: its minigame's and Battle's results and Last 5 Turns are drawn over it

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
// NO_BOMB is in it too, on every party board, MP3's own others with it alone: the party's Bowser Bomb option off, so a
// party saved before the option was there has the Bomb on, as it had it; and NO_ITEMS, an MP1 board's items off
// (guest_items_off), the same way.
#define GUEST_SAVE_BYTE 17
#define GUEST_SAVED 0x80
#define GUEST_ID 0x1F
#define NO_BOMB 0x40
#define NO_ITEMS 0x20
// A guest board's more options, in a byte of boardData's that Chilly Waters' code clears at a party's start and no other
// reads on a guest: its Game Guy spaces, and duels on any turn (MP3's own boards' is OWN_DUELS). Both are off in a party
// saved before they were there.
#define GUEST_OPTIONS (GwSystem.boardData.bytes[3])
#define GUEST_GAME_GUY 0x01
#define GUEST_DUELS 0x02

// The guest board this party plays, while MP3 is on its host, or NULL.
static GuestBoard* guest_board(void) {
    s32 id;

    if (GwSystem.current_board_index != HOST_BOARD) {
        return NULL;
    }
    id = (u8)GwSystem.boardData.bytes[GUEST_SAVE_BYTE];
    id = (id & GUEST_SAVED) ? (id & GUEST_ID) : combined_board_guest();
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

// ---- Names in MP3's text windows: blue ones set off by an outline.
//
// The code 0x0F sets a word off with an outline: the letter is stamped four times in the outline's colour, a pixel up,
// down, right and left of its place, then once in its own. The letters are MP3's, holes filled and all. In a dialogue
// window (func_80060880_main) the outline is a dark grey, and MP2's lines name Toad and Baby Bowser in the text's own
// blue, (0, 0, 255), as dark as the outline: the two ran together. So there an outlined word in the text's blue is
// NAME_BLUE.
//
// The window's picture has 4 bits a pixel, and its 16 colours are all spoken for: 1 the shadow, 2 to 8 the seven
// colours of a text (8 the outline's there), 9 to 15 the same ones' soft edges. Blue itself is every other word's. So
// the name borrows magenta's two in that window (no line of the three games has both), and gives them back when a
// later line there writes in magenta.
#define LETTER_W 10
#define LETTER_H 12
#define LETTER_BYTES (LETTER_H * LETTER_W / 2)
#define LETTER_SOLID 0xF
#define WINDOW_LETTERS_OUTLINED 0x20000
#define TEXT_BLUE 1
#define TEXT_MAGENTA 3
#define NAME_BLUE 0x3BFF      // (57, 123, 255)
#define NAME_BLUE_SOFT 0x19DF // half of it, as the game's soft edges are

extern u8* D_800D1FE4_main;   // the font: its letters, from 0x30 on, at the offset in its third word
extern u8 gLanguageIndex;     // 1 (Japanese): every letter 10 pixels wide
extern u8 D_800A2194_main[];  // each letter's width
u8* func_8005DAA4_main(s16 winId);                                         // the window's picture, 4 bits a pixel
void func_8005DD14_main(s16 winId);
void func_8005D83C_main(s16 winId, s16 x, s16 y, s16 width, s16 color);

static u16 magentas[WINDOWS_MAX][2]; // a window's own magenta and its soft edge, while a name has them

// A text colour's two entries in one window: in its own palette (its first 32 bytes) and in the one it is drawn with,
// where func_8005C060_main sets them too.
static void window_color(TextWindow* win, u8 color, u16 solid, u16 soft) {
    u16* own = (u16*)win;
    u16* drawn = HuSprGet(win->unk_6C, 1)->unk_84->unk0C;

    own[color + 1] = drawn[color + 1] = solid;
    own[color + 8] = drawn[color + 8] = soft;
}

// The colour a letter is stamped in.
static u8 letter_color(s16 winId, u8 color) {
    TextWindow* win = &D_800CC69C_main[winId];
    u16* own = (u16*)win;
    s32 lent = own[TEXT_MAGENTA + 1] == NAME_BLUE;

    if (color == TEXT_BLUE && (win->unk_38 & WINDOW_LETTERS_OUTLINED) && *((u8*)win + 0x23) == TEXT_BLUE) {
        if (!lent) {
            magentas[winId][0] = own[TEXT_MAGENTA + 1];
            magentas[winId][1] = own[TEXT_MAGENTA + 8];
            window_color(win, TEXT_MAGENTA, NAME_BLUE, NAME_BLUE_SOFT);
        }
        return TEXT_MAGENTA;
    }
    if (color == TEXT_MAGENTA && lent) {
        window_color(win, TEXT_MAGENTA, magentas[winId][0], magentas[winId][1]);
    }
    return color;
}

// window.c's stamp of one letter at x, y (not in the decomp: what its code does), in letter_color's colour.
RECOMP_PATCH void func_8005D30C_main(s16 winId, u8 ch, u8 color, s16 x, s16 y) {
    TextWindow* win = &D_800CC69C_main[winId];
    u8 outline = *((u8*)win + 0x33);
    s16 stride = *(s16*)((u8*)win + 0x44);
    const u8* glyph;
    u8* pixels;
    s32 width;
    s32 i;
    s32 j;

    color = letter_color(winId, color);
    func_8005DD14_main(winId);
    if (y < 0) {
        y = 0;
    }
    if (x < 0) {
        x = 0;
    }
    pixels = func_8005DAA4_main(winId);
    glyph = D_800D1FE4_main + ((s32*)D_800D1FE4_main)[2] + (ch - 0x30) * LETTER_BYTES;
    width = gLanguageIndex == 1 || (win->unk_38 & 0x80000) ? LETTER_W : D_800A2194_main[ch];
    *((u8*)win + 0x34) = width;
    if ((win->unk_38 & 4) && ch != 0x80 && ch != 0x81 && color == 0) {
        func_8005D83C_main(winId, x - 1, y - 2, width + *((u8*)win + 0x29) + 3, 0xE);
    }
    // A solid pixel is the colour (its number + 1); a soft one its lighter shade (+ 8), over neither black nor the
    // outline, and none for black.
    for (i = 0; i < LETTER_H; i++) {
        for (j = 0; j < (width & ~1); j++) {
            u8 v = glyph[i * (LETTER_W / 2) + j / 2];
            s32 at = x + j;
            u8* p = pixels + (y * stride + x) / 2 + i * (stride / 2) + ((x & 1) + j) / 2;
            u8 was = at & 1 ? *p & 0xF : *p >> 4;

            v = j & 1 ? v & 0xF : v >> 4;
            if (v == LETTER_SOLID) {
                v = color + 1;
            } else if (v != 0 && color != 0 && was != 1 && was != (u8)(outline + 1)) {
                v = color + 8;
            } else {
                continue;
            }
            *p = at & 1 ? (*p & 0xF0) | v : (*p & 0xF) | v << 4;
        }
    }
}

static u32 rom_word(u32 rom) {
    u32 buf[4] __attribute__((aligned(8)));

    dmaRead(rom, (u8*)buf, 8);
    return buf[0];
}

// A file of the guest's file system, decoded as DataDecode does MP3's (mp3-patches/shop_preview.c's costumes too).
void* guest_file(u32 fs, s32 dir, s32 file) {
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
// board's own pieces (Western Land's train, DK's Whomps). A data number with GUEST_DATA set is the guest's; with
// COSTUME_DATA too, a player's costume's, in MP2's file system whichever game's the board is.
#define GUEST_DATA 0x40000000
#define COSTUME_DATA 0x20000000
#define MP2_PORTRAITS 0xCE798 // MP2's speakers' portraits in its ROM, a data number each (as MP3's D_800A25D0_main)

// MP3's DataRead, whose file number may be a guest's too: the Board view reads its marks' pictures by it
// (guest_map_marks). MP3 has no directory that high, and gives none for one. Its own files go through
// mp3_data_read_file, which its hook on DataRead calls: a patched function's hooks are dropped here
// (tools/mp3_patches.sh).
s32 mp3_data_read_file(s32 dirAndFile);

#define MAP_GLOW 0x1301D3   // the glow over a Star's mark on the Board view, a number in MBMapFullMain's code
static s32 map_glow_guest; // the guest's own, while its marks are up (guest_map_marks); 0, MP3's

RECOMP_PATCH void* DataRead(s32 dirAndFile) {
    GuestBoard* g;
    u32 dir, file;

    if (dirAndFile == MAP_GLOW && map_glow_guest != 0) {
        dirAndFile = map_glow_guest;
    }
    if (dirAndFile > 0 && (dirAndFile & GUEST_DATA) && (g = guest_board()) != NULL) {
        return guest_file((dirAndFile & COSTUME_DATA) ? g->mp2Fs : g->fs, (dirAndFile >> 16) & 0x1FFF,
                          dirAndFile & 0xFFFF);
    }
    dirAndFile = mp3_data_read_file(dirAndFile);
    dir = (u32)dirAndFile >> 16;
    file = dirAndFile & 0xFFFF;
    if (dir < DataDirMax) {
        DataDirInit(ARCHIVE_DIRECT, dir);
        if (file < DataFileMax) {
            return DataDecode(ARCHIVE_CACHED, file);
        }
    }
    return NULL;
}

// ---- A guest speaker's portrait in a board window: window.c's func_8005B7B8_main, which puts a portrait (MP3's data
// number) in a window, puts the guest's instead when guest_portrait is one of its data numbers (guest_window). It is
// that one picture's: the loader clears it as it takes it. A message's own caller clears it only once its window has
// grown in, which it never does when the party is quit meanwhile, and then the hub's and the setup's windows, whose
// backgrounds are pictures loaded here too, were drawn as the last speaker's portrait (issue 973).
static s32 guest_portrait = -1;

// MP2's portraits are 16-bit pictures (RGBA16); MP3's are all 8-bit ones with a palette (CI8), and MP3's sprites draw
// a 16-bit picture garbled while it is scaled, as a window's portrait is while it grows in (issue 81: Toad's and the
// shop's). So a guest's 16-bit sprite file is made an 8-bit one in place before MP3 loads it: its colours a palette
// (at most 256: past that, each colour's lowest bits are dropped until they fit), each pixel its colour's number. The
// numbers take the pixels' first half and the palette follows them. Header (MP3's HuSprFileHeader, big-endian): the
// images' table at 0, the pixels at 8, the palette at 12, the images' count at 16, the bits at 24, the palette's
// count at 26 (0 for 256); an image is 12 bytes, its width at 4 and height at 6.
#define SPR_RD16(p) (((p)[0] << 8) | (p)[1])
#define SPR_RD32(p) (((u32)(p)[0] << 24) | ((p)[1] << 16) | ((p)[2] << 8) | (p)[3])

static void guest_sprite_ci8(u8* file) {
    static const u16 masks[4] = { 0xFFFF, 0xF7BD, 0xE739, 0xC631 }; // all 5 bits of each colour, then 4, 3, 2
    // Not on the stack: this is inlined into func_8005B7B8_main, which every board window's portrait goes through (MP3's
    // own boards too), and 512 bytes there took its frame from 0x30 to 0x248. A board event's process has a 2 KB stack
    // just above its Process (HuPrcCreate), and the deepest call chain under a Woody Woods ? space's window reaches
    // 0x908 bytes with it, 0x708 without. In play nothing was seen written past the stack (the least room left on
    // entering this function, in a Woody Woods party of computer players, was 0x62C), but the room is the game's.
    static u16 pal[256];
    u8* images;
    u8* pixels;
    s32 n = 0;
    s32 count;
    s32 used = 0;
    s32 m;
    s32 i;
    s32 j;
    u32 at;

    if (file == NULL || SPR_RD16(file + 24) != 16) {
        return;
    }
    images = file + SPR_RD32(file + 0);
    pixels = file + SPR_RD32(file + 8);
    count = SPR_RD16(file + 16);
    for (i = 0; i < count; i++) {
        n += SPR_RD16(images + i * 12 + 4) * SPR_RD16(images + i * 12 + 6);
    }
    if (n < 512) {
        return; // no room for the palette after the numbers
    }
    for (m = 0; m < 4; m++) {
        used = 0;
        for (i = 0; i < n && used <= 256; i++) {
            u16 c = SPR_RD16(pixels + i * 2) & masks[m];

            for (j = 0; j < used && pal[j] != c; j++) {
            }
            if (j == used) {
                if (used == 256) {
                    used = 257;
                    break;
                }
                pal[used++] = c;
            }
        }
        if (used <= 256) {
            break;
        }
    }
    combined_board_trace(100, n, used, m);
    for (i = 0; i < n; i++) {
        u16 c = SPR_RD16(pixels + i * 2) & masks[m];

        for (j = 0; j < used && pal[j] != c; j++) {
        }
        pixels[i] = j; // byte i is written after bytes 2i and 2i + 1 are read
    }
    for (j = 0; j < used; j++) {
        pixels[n + j * 2] = pal[j] >> 8;
        pixels[n + j * 2 + 1] = pal[j] & 0xFF;
    }
    at = SPR_RD32(file + 8) + n;
    file[12] = at >> 24;
    file[13] = at >> 16;
    file[14] = at >> 8;
    file[15] = at;
    file[24] = 0;
    file[25] = 8;
    file[26] = used == 256 ? 0 : used;
}

RECOMP_PATCH s16 func_8005B7B8_main(s16 win_id, u32 spriteMainFsPair, s16 arg2, s16 arg3, u16 arg4) {
    TextWindow* window = &D_800CC69C_main[win_id];
    GuestBoard* g = guest_board();
    s32 portrait = guest_portrait;
    s16 spriteId;
    void* spriteBytes;
    s16 i;

    guest_portrait = -1;
    for (i = 4; i < ARRAY_COUNT(window->unk_6E); i++) {
        if (window->unk_6E[i] == -1) {
            break;
        }
    }
    if (i >= ARRAY_COUNT(window->unk_6E)) {
        return -1;
    }
    if (portrait != -1 && g != NULL) {
        spriteBytes = guest_file(g->fs, (portrait >> 16) & 0x3FFF, portrait & 0xFFFF);
        guest_sprite_ci8(spriteBytes);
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

// The setup screens' backdrop (msetup's), a model whose colours each game's page of board select turns to its own.
#define MENU_BACKDROP 0x140004
void combined_menu_colour(s32 game, void* form);
// MP3's own patch of this function (its patches/backdrops.c: a minigame's ground or sky drawn out past a wide window's
// sides as it loads), renamed for the combined build by tools/mp3_patches.sh: MP3's other files go through it.
u16 mp3_func_8000B108_main(s32 arg0, s32 arg1);
// mp3-patches/story.c's: the file a Story Mode scene loads for the character playing a part there, and the model made.
s32 combined_story_file(s32 file);
void combined_story_model(s32 asked, s32 loaded, s32 model);
// The pad an MP1 board's item shop is (shop_pad_model, below): no file of any game's has this number.
#define SHOP_PAD_DATA 0x138157

static u16 shop_pad_model(s32 arg1);

RECOMP_PATCH u16 func_8000B108_main(s32 arg0, s32 arg1) {
    GuestBoard* g;
    u8* data;
    u16 model;

    if (arg0 == SHOP_PAD_DATA) {
        return shop_pad_model(arg1);
    }
    if ((arg0 & GUEST_DATA) && (g = guest_board()) != NULL) {
        return Hu3DModelCreate(guest_file((arg0 & COSTUME_DATA) ? g->mp2Fs : g->fs, (arg0 >> 16) & 0x1FFF,
                                          arg0 & 0xFFFF), arg1);
    }
    if (arg0 != MENU_BACKDROP) {
        s32 file = combined_story_file(arg0);

        model = mp3_func_8000B108_main(file, arg1);
        combined_story_model(arg0, file, model);
        return model;
    }
    data = DataRead(arg0);
    combined_menu_colour(0, data); // its palettes read before the loader makes them its own
    model = Hu3DModelCreate(data, arg1);
    combined_menu_colour(3, NULL); // MP3's own colours until a page says otherwise
    return model;
}

// MP3's guide Toad (MBGuideCreate's: the party's opening, the Star's map) stands at the origin of a camera of its own,
// 120 in front of it, but it is a board model, drawn at the board's scale (MBBackMdlScaleGet): 0.1 on MP3's and MP2's
// boards, 1.0 on MP1's, whose world is ten times as big. On an MP1 board the guide came out ten times its size, the
// camera inside it, and its insides filled the opening as big flat red blocks. On a guest board the guide's camera
// stands back by the board's scale over MP3's, which draws MP3's picture; MP3's own boards are as they were.
#define MP3_BACK_SCALE 0.1f

// How much bigger than MP3's the board this party plays is drawn: MBBackMdlScaleGet over MP3's 0.1 on a guest board (10
// on MP1's, 1 on MP2's), 1 on MP3's own. A size or distance MP3 wrote for its 0.1 (the dice block, the guide's camera)
// is multiplied by it (mp3-patches/board_scale.c).
f32 combined_board_scale(void) {
    return guest_board() != NULL ? MBBackMdlScaleGet() / MP3_BACK_SCALE : 1.0f;
}

// Where a 3D point is on the screen, for a sprite put on it (a coin count or a sign over a player): MBCamera3Dto2D, with
// the camera's zoom (MBCameraZoomGet) on a guest board. MP3 draws the board's 3D on a viewport the zoom scales from the
// screen's corner (func_800E9358_shared_board's CameraViewportSet, its place and size both times the zoom), which
// MBCamera3Dto2D leaves out but for a shift: the point stands where that gives, moved away from the screen's middle
// by the zoom, exactly. At zoom 1 that is nothing (MP3's own boards are left as MP3 has them, and a guest board's turn
// at 1 is unchanged: Bowser Land's parade). A guest board's events zoom in (1.6 at a space's event, 1.3 after it),
// where the sprite stood at 1/zoom of the point's distance from the middle, short of it toward the middle: Pirate
// Land's cannon bursts, off the players they hit; Mr. I's fee, on the player's head instead of over it.
static void zoomed_3d_to_2d(Vec* pos, f32 pos2d[2]) {
    MBCamera3Dto2D(pos, pos2d);
    pos2d[0] = 160.0f + (pos2d[0] - 160.0f) * MBCameraZoomGet();
    pos2d[1] = 120.0f + (pos2d[1] - 120.0f) * MBCameraZoomGet();
}

void combined_board_3d_to_2d(Vec* pos, f32 pos2d[2]) {
    if (guest_board() != NULL) {
        zoomed_3d_to_2d(pos, pos2d);
    } else {
        MBCamera3Dto2D(pos, pos2d);
    }
}

extern Vec D_80102D60_shared_board; // the guide camera's eye, where it looks, its up, its viewport
extern Vec D_80102D6C_shared_board;
extern Vec D_80102D78_shared_board;
extern Vec D_80102D84_shared_board;
extern Vec D_80102D90_shared_board;

// (A static of F5E80.c's, whose name the symbols give with its ROM address.)
RECOMP_PATCH void MBGuideCameraCreate_000F9960(void) {
    f32 k = combined_board_scale();
    Vec eye, at;

    eye.x = D_80102D60_shared_board.x * k;
    eye.y = D_80102D60_shared_board.y * k;
    eye.z = D_80102D60_shared_board.z * k;
    at.x = D_80102D6C_shared_board.x * k;
    at.y = D_80102D6C_shared_board.y * k;
    at.z = D_80102D6C_shared_board.z * k;
    Hu3DCamSetPerspective(1, 40.0f, 80.0f * k, 8000.0f * k);
    Hu3DCamSetPositionOrientation(1, &eye, &at, &D_80102D78_shared_board);
    Hu3DCamUpdateMtx(1);
    CameraViewportSet(1, &D_80102D84_shared_board, &D_80102D90_shared_board);
}

// MP2's board models whose own motion MP2 plays from the moment it makes them: its boards' and their events' overlays
// call func_80043DAC (MP3's MBModelTempAllocFree, the same routine) right after func_80043510 on these, and on no
// other. Toad (0x17) idles, as MP2's does at a Star's place; Baby Bowser (0x1D) and his puff (0x6); the Thwomps (0xB),
// the coins' piles (0x6C), the train (0x74, 0x75), the parade's floats (0x91 to 0x9B; its 0x7B, whose motions are files of their own: bl_koopa_make), the Snifits (0x84), the
// police car (0x85), the beam (0x88), the signs (0x90), and 0x18 and 0xA4. MP2's Boo (0x8) is not one of them. And the
// Skeleton Key gates (0x73, 0x7C, 0x80 to 0x83, a board's own each), whose number MP2's shared gate code reads from a
// table by the board (guest_gates), its motion paused shut until the gate opens.
static const u8 mp2_moving[] = { 0x06, 0x0B, 0x17, 0x18, 0x1D, 0x6C, 0x73, 0x74, 0x75, 0x7C, 0x80, 0x81, 0x82,
                                 0x83, 0x84, 0x85, 0x88, 0x90, 0xA4 };

// MP1's board models whose own motion MP1 plays from the moment it makes them, here so far Yoshi's Tropical Island's
// own pieces and Eternal Star's keeper: their overlays call func_8003E174 (MP3's MBModelTempAllocFree again) right
// after MBModelCreate on the two Yoshis (0x72, 0x73), the whirlpools (0x75) and the keeper (0x79).
static const u8 mp1_moving[] = { 0x72, 0x73, 0x75, 0x79 };

static s32 guest_moving(s32 index) {
    u32 i;

    if (guest.game == GAME_MP1) {
        for (i = 0; i < ARRAY_COUNT(mp1_moving); i++) {
            if (mp1_moving[i] == index) {
                return 1;
            }
        }
        return 0;
    }
    if (guest.game != GAME_MP2) {
        return 0;
    }
    if (index >= 0x91 && index <= 0x9B) {
        return 1;
    }
    for (i = 0; i < ARRAY_COUNT(mp2_moving); i++) {
        if (mp2_moving[i] == index) {
            return 1;
        }
    }
    return 0;
}

// MP1's motions, every track of them played: MP3 (8002DFF8, as MP2) passes over a track whose half-word at 4, the file's
// own, is negative, and MP1 (its 800350AC) never looks at it. Two of MP1's models have it so, in all their tracks: Peach's
// Piranha Plant (0xA00A6), which stood frozen, and the Warp Block (0xA0001), which kept one size, their motions running
// all the while (#496).
typedef struct MotionTrack {
    /* 0x00 */ char unk00[4];
    /* 0x04 */ s16 off;
} MotionTrack;

typedef struct Motion {
    /* 0x00 */ u8 trackCount;
    /* 0x01 */ char unk01[7];
    /* 0x08 */ MotionTrack** tracks;
    /* 0x0C */ char unk0C[0xC];
} Motion; // MP3's D_800CCF58_main_Struct, 0x18
extern D_800CCF58_main_Struct* D_800CCF58_main;

static void mp1_motion_whole(s16 model) {
    u8 motion = HmfModelData[model].unk02;
    Motion* m;
    s32 i;

    if (motion == 0xFF) { // the model has none
        return;
    }
    m = &((Motion*)D_800CCF58_main)[motion];
    for (i = 0; i < m->trackCount; i++) {
        if (m->tracks[i]->off < 0) {
            m->tracks[i]->off = 0;
        }
    }
}

// The MP1 board's own Bowser (its model 0x3B, made by guest_model), who stands by his space: NULL where there is none.
// Hidden while the Bowser Bomb's Bowser is out (combined_board_bowser_show).
#define MP1_BOWSER_MODEL 0x3B
static Object* mp1_bowser;

// The guest's board model number index (MP2's func_80043510's, MP1's MBModelCreate's), with no shadow; its own motion
// playing if its game plays it (guest_moving). guest_model_as: the model of data number `data` (the guest's), made as
// index's is (its scale, its motion); 0 index's own.
static Object* guest_model_as(s32 index, u32 data) {
    u32 e[4] __attribute__((aligned(8)));
    Object* o;

    dmaRead(guest.models + index * 16, (u8*)e, 16);
    o = MBModelFileCreate(GUEST_DATA | (data != 0 ? data : e[0]), -1, *(f32*)&e[2], 0.0f, NULL);
    if (o != NULL && guest.game == GAME_MP1) {
        mp1_motion_whole(o->omObj1->model[0]);
        if (index == MP1_BOWSER_MODEL) {
            mp1_bowser = o;
        }
    }
    if (o != NULL && guest_moving(index)) {
        MBModelTempAllocFree(o);
    }
    return o;
}

static Object* guest_model(s32 index) {
    return guest_model_as(index, 0);
}

// A player's piece on the board (MP3's shared board, 105D50.c): on a guest board with costumes, the players wear the
// board's (combined_board_costume): on MP2's as in MP2, which puts its players in them for the whole party, and on six
// of MP1's the one of MP2's five that fits it, both by Costumes on Boards, or on any the player's own from the coin bank. MP3 made them in MP3's own models.
// The costume models share the character's skeleton, so MP3's motions (arg1) play on them; made as MP3's piece is (its
// row of the board models' table, D_80100850, for the shadow and scales). Waluigi's and Daisy's and the outfits are made
// on the PC (src/costumes.cpp). The Bowser Suit's pieces (arg2 1 and 2) are MP3's.
typedef struct BoardModelRow {
    s32 data;
    s32 shadow;
    f32 scale;
    f32 shadowScale;
} BoardModelRow;
extern BoardModelRow D_80100850_shared_board[];
extern u8 D_80101754_shared_board[];
extern u8 D_8010175C_shared_board[];
void func_800F248C_shared_board_001060AC(void);

// MP3's patches' (its src/game/character_mods.cpp): the place of what stands in for a file of MP3's, 0 for its own.
u32 mp3_mod_file(u32 dir, u32 file);

// Player chr's costume on the board, 0 for none. On MP3's own boards that only says there is one: the characters' own
// files are its models there (src/combined.cpp's dress_mp3). None where the character's model isn't MP3's own: a Party
// Extras character, or a skin, plays in chr's place, and the costume would show chr instead (issue 634).
static s32 player_costume(u8 chr) {
    s32 own = D_80100850_shared_board[D_80101754_shared_board[chr]].data;

    if (mp3_mod_file(own >> 16, own & 0xFFFF) != 0) {
        return 0;
    }
    return combined_board_costume(guest_board() != NULL ? guest_read : 0, chr);
}

RECOMP_PATCH void MBPlayerModelCreate(s16 playerNo, u32* arg1, s32 arg2) {
    GW_PLAYER* player = MBPlayerGet(playerNo);
    Process* proc;
    BoardModelRow* row;
    u8 chr;
    s32 costume;

    player->turn = playerNo;
    chr = player->chr;

    switch (arg2) {
        case 0:
            costume = guest_board() != NULL ? player_costume(chr) : 0;
            if (costume != 0) {
                row = &D_80100850_shared_board[D_80101754_shared_board[chr]];
                player->player_obj = MBModelFileCreate(GUEST_DATA | COSTUME_DATA | costume, row->shadow, row->scale,
                                                       row->shadowScale, arg1);
                player->player_obj->unk8 = D_80101754_shared_board[chr];
            } else {
                player->player_obj = MBModelCreate(D_80101754_shared_board[chr], arg1);
            }
            break;
        case 1:
        case 2:
            player->player_obj = MBModelCreate(D_8010175C_shared_board[chr], arg1);
            break;
    }

    proc = omAddPrcObj(func_800F248C_shared_board_001060AC, 0x5000, 0, 0);
    player->unk_20 = proc;
    proc->user_data = player;
}

// The players in View Map and the shows that look at the board from as far (MP3's shared board, 113750.c;
// func_80100130 puts the pieces back). MP3 swaps each piece for a flat picture of the character (D_80101EF0, and
// D_80101F10 in the Bowser Suit), in their usual clothes, so a costume came off there (issue #570). With one on the
// board, the four stand there as their pieces' own models instead, at the scale the pictures were taken at; a player in
// the Bowser Suit, which hides the costume, keeps its picture.
//
// Each stands at its player's space, looked up by number (MBPlayerPosFixSet). From a shop, bank or Boo of a guest's
// (host_event, below) that number holds one of the host's spaces, often a blank one at the board's middle, and the
// player stood there on the map (issue #962), so then each stands where its player's own piece does.
extern Object* D_801056D8_shared_board[];
extern s32 D_80101EF0_shared_board[];
extern s32 D_80101F10_shared_board[];
extern f32 D_80101E90_shared_board[];
extern Object* D_801011FC_shared_board;
static s32 borrowed_count;

RECOMP_PATCH void func_800FFF44_shared_board(void) {
    GW_PLAYER* player;
    Object* piece;
    s32 dressed = FALSE;
    s32 costume;
    s32 file;
    s32 i;
    u8 chr;

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        dressed |= player_costume(MBPlayerGet(i)->chr) != 0;
    }

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        chr = MBPlayerGet(i)->chr;
        if (GwPlayer[i].itemTurn != 0) {
            file = D_80101F10_shared_board[chr];
        } else if (!dressed) {
            file = D_80101EF0_shared_board[chr];
        } else {
            costume = guest_board() != NULL ? player_costume(chr) : 0;
            file = costume != 0 ? GUEST_DATA | COSTUME_DATA | costume
                                : D_80100850_shared_board[D_80101754_shared_board[chr]].data;
        }
        piece = MBModelFileCreate(file, 9, 1.0f, D_80101E90_shared_board[chr], NULL);
        D_801056D8_shared_board[i] = piece;

        Hu3DModelScaleSet(piece->omObj1->model[0], 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(piece->omObj2->model[0], 0.0f, 0.0f, 0.0f);
    }

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        player = MBPlayerGet(i);
        piece = player->player_obj;
        player->player_obj = D_801056D8_shared_board[i];
        D_801056D8_shared_board[i] = piece;
    }

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        if (borrowed_count != 0) {
            HuVecCopy3F(&MBPlayerGet(i)->player_obj->coords, &D_801056D8_shared_board[i]->coords);
        } else {
            MBPlayerPosFixSet(i, 1);
        }
    }

    HuPrcVSleep();

    if (D_801011FC_shared_board != NULL) {
        MBModelDispOff(D_801011FC_shared_board);
    }

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        MBModelDispOff(D_801056D8_shared_board[i]);
    }
}

// MP2's space types are MP3's, but for a few MP3 hasn't or has as others: Toad's and Baby Bowser's places, MP2's
// black star (MP3's Game Guy) and MP2's other kinds, which are spaces of no kind here.
//
// MP1's board file has a longer header (12 bytes: its spaces' count, its paths' count at 4, the offsets of its spaces at
// 6 and of its paths at 10), made MP3's (8: count, paths, spaces' offset, paths') here; its spaces and paths are MP3's.
// Its space types are its own: blue, red and the happening are MP3's; its star space MP3's; its start a space of no
// kind, as MP2's is. Its Mini-Game spaces are MP3's Item spaces (where MP1's 1-player minigames play, roulette.c). Its
// Mushroom, Chance Time and Bowser spaces are ? spaces marked with their MP1 kind in guest_marks, which GuestHappening
// answers: a Mushroom with MP3's Mushroom or Poison Mushroom item (guest_mushroom); a Chance Time or Bowser space with
// MP1's own (guest_mp1_space), not MP3's, which an MP1 board doesn't have. While the party has battle spaces
// (MP1_BATTLE_SPACES), a few of its Mini-Game and Mushroom spaces are MP3's battle spaces instead (guest_battle). While
// it plays without items (guest_items_off), a Mini-Game space is marked too, and plays a 1-player minigame of MP1's
// always (guest_mini_game).
static const s8 mp1_space_types[10] = { 0, 1, 2, 6, 4, 14, 4, 0, 4, 4 };
#define MP1_MINI_GAME 3
#define MP1_CHANCE 6
#define MP1_MUSHROOM 8
#define MP1_BOWSER 9
static u8 guest_marks[512]; // a space's MP1 kind where it isn't what MP3's type says: a Mushroom, Chance or Bowser one,
                            // or a Mini-Game one without items

static s32 guest_mark(s32 masu) {
    return masu >= 0 && masu < 512 ? guest_marks[masu] : 0;
}

// Whether the party plays an MP1 board without items, by its setup's Enable Mario Party 1 items: no Item minigames, none
// of MP3's item boxes, no item shops (MP1_ITEM_SHOP is off with it), and MP1's own event on its Mushroom spaces
// (mp1_mushroom_event), which give no item.
s32 guest_items_off(void) {
    GuestBoard* g = guest_board();

    return g != NULL && g->game == GAME_MP1 && (GwSystem.boardData.bytes[GUEST_SAVE_BYTE] & NO_ITEMS) != 0;
}

static s32 guest_battle(GuestBoard* g, s32 masu) {
    s32 i;

    for (i = 0; (MP1_OPTIONS & MP1_BATTLE_SPACES) && i < ARRAY_COUNT(g->battleSpaces); i++) {
        if (g->battleSpaces[i] == masu) {
            return TRUE;
        }
    }
    return FALSE;
}

// Whether a space is one of the guest board's Game Guy spaces, which its party asked for (#1101).
static s32 guest_game_guy(GuestBoard* g, s32 masu) {
    return (GUEST_OPTIONS & GUEST_GAME_GUY) && (g->gameGuys[0] == masu || g->gameGuys[1] == masu);
}

static void guest_space_types(GuestBoard* g, u16* data) {
    u16* space;
    s32 i;

    for (i = 0; i < 512; i++) {
        guest_marks[i] = 0;
    }
    if (g->game == GAME_MP1) {
        data[1] = data[2];
        data[2] = data[3];
        data[3] = data[5];
        space = (u16*)((u8*)data + data[2]);
        for (i = 0; i < data[0]; i++, space += 8) {
            if (guest_battle(g, i)) {
                space[1] = SPACE_BATTLE;
                combined_board_trace(122, i, 0, 0);
                continue;
            }
            if (space[1] == SPACE_BLUE && guest_game_guy(g, i)) {
                space[1] = SPACE_GAME_GUY;
                combined_board_trace(139, i, 0, 0);
                continue;
            }
            if ((space[1] == MP1_MUSHROOM || space[1] == MP1_CHANCE || space[1] == MP1_BOWSER ||
                 (space[1] == MP1_MINI_GAME && guest_items_off())) &&
                i < 512) {
                guest_marks[i] = space[1];
            }
            space[1] = space[1] < 10 ? mp1_space_types[space[1]] : 0;
        }
        return;
    }
    space = (u16*)((u8*)data + data[2]);
    for (i = 0; i < data[0]; i++, space += 8) {
        if (space[1] == SPACE_BLUE && guest_game_guy(g, i)) {
            space[1] = SPACE_GAME_GUY;
            combined_board_trace(139, i, 0, 0);
            continue;
        }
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

#define HOST_BORROWED (0x92 + 1) // Chilly's highest space host_event borrows (the Boo's), plus one

// ---- A guest board's spaces drawn as its own game draws them: its own pictures (MP2's and MP1's round ones, read from
// its ROM, dir 0x0A), at its own size, in place of MP3's MBMasuDraw and its octagons. Each space's picture is by its
// type now, so a space MP3 changes mid-party (a ? space, the star's) changes picture: MP2's types are MP3's, MP1's are
// MP3's turned back (mp1_space_types) and its marks (guest_marks: a Mushroom, Chance Time or Bowser space). A type the
// guest has no picture for (MP3's bank or arrow on an MP1 board) keeps MP3's; an MP1 board's battle spaces have MP2's
// (MP1_BATTLE), round as MP1's are, and a guest board's Game Guy spaces MP3's Game Guy on the guest's own round green one
// (GAME_GUY_PIC). The two sets are MP3's
// (D_80105260_shared_board): 0 the board's own 32x32 pictures, 1 the map view's 8x8 ones (func_800EA6B0_shared_board),
// each the guest's own same set: MP2's tables at its 800CC284 and 800CC2CC, MP1's at its 800C4FD4 and 800C4FFC. Both
// draw a picture whole, unmirrored and clamped, on a quad half the size of MP3's (MP3's vertices, D_101358 and D_101398,
// +-100 on a side) at their own boards' scale: MP2's at 2.0 its boards' 0.1, MP1's at 1.0 its boards' 1.0. So an MP2
// space is MP3's size, an MP1 one half of it.
// MP2's tables have two more, 16 and 17, which are no space's type but the round pads its boards stand Toad and Baby
// Bowser on (guest_pads_draw): on the board only, none on the map view.
#define GUEST_TYPES 16 // the pictures a space's type picks
#define GUEST_PICS 20
#define GAME_GUY_PIC 19 // no kind of either's: its ? space in 32x32, which combined_game_guy_picture makes Game Guy's
static const u8 guest_pic_files[2][2][GUEST_PICS] = {
    { { 0, 0x33, 0x34, 0, 0x36, 0x3C, 0x37, 0x3A, 0, 0x35, 0, 0, 0x3B, 0x3F, 0x38, 0x39, 0x3D, 0x3E, 0x36, 0x36 },
      { 0, 0x51, 0x52, 0, 0x54, 0x55, 0x5A, 0x59, 0, 0x53, 0, 0, 0x58, 0x5B, 0x56, 0x57, 0, 0, 0x36, 0x36 } },
    { { 0, 0x3D, 0x3E, 0x3F, 0x40, 0x42, 0x41, 0, 0x43, 0x44, 0x35, 0x37, [GAME_GUY_PIC] = 0x40 },
      { 0, 0x54, 0x55, 0x56, 0x57, 0x59, 0x58, 0, 0x5A, 0x5B, 0x53, 0x37, [GAME_GUY_PIC] = 0x40 } },
};
#define MP1_BATTLE 10 // no kind of MP1's: MP2's picture of it
#define MP1_SHOP 11   // nor this, no space's type at all: MP2's Item space, whose chest marks a shop's space (guest_shop_marks_draw)
#define MP2_DOCK 18   // nor this on MP2's: its ? space, whose ? marks Pirate Land's docks (guest_dock_marks_draw)
#define GUEST_PIC_DIR 0x0A
static u8* guest_pics[GUEST_PICS];
static s16 guest_pics_set = -1; // the set guest_pics holds, -1 none
static u32 guest_pics_fs;       // and whose (its game's file system)

// src/combined.cpp's: the round green ? picture at pixels (32x32, RGBA32) with MP3's Game Guy in place of its ?, made
// the map view's 8x8 where map is set.
void combined_game_guy_picture(u8* pixels, s32 map);
__asm__(".globl combined_game_guy_picture\n combined_game_guy_picture = 0x8F000F24\n");

extern s16 D_80105260_shared_board;
extern u8* D_80105220_shared_board[];
extern u8 D_80101308_shared_board[];
extern u8 (*D_801012C4_shared_board)[SPACES_MAX];
extern Gfx D_801013D8_shared_board[];
extern s32 D_801052B0_shared_board;
extern f32 D_80105290_shared_board[];
extern s16 MTXBufNum;
extern Mtx* MTXBuf;
void func_80017CD0_main(Mtx*, f32, f32, f32);
void func_80089980_main(Mtx*, Mtx*);
#define MASU_VERTS_BOARD ((Vtx*)0x00101358) // MP3's space quads (FA250.c's D_101358, D_101398)
#define MASU_VERTS_MAP ((Vtx*)0x00101398)

static void guest_pics_free(void) {
    s32 i;

    for (i = 0; i < GUEST_PICS; i++) {
        if (guest_pics[i] != NULL) {
            HuMemMemoryFreePerm(guest_pics[i]);
        }
        guest_pics[i] = NULL;
    }
    guest_pics_set = -1;
}

// A space's picture in the guest's set by its type now, 0 none.
static s32 guest_pic(GuestBoard* g, s32 masu, s32 type) {
    if (type == SPACE_GAME_GUY) {
        return GAME_GUY_PIC;
    }
    if (g->game != GAME_MP1) {
        return type < GUEST_TYPES ? type : 0;
    }
    switch (type) {
        case 1: return 1;
        case 2: return 2;
        case 6: return 3;
        case 4: return guest_mark(masu) != 0 ? guest_mark(masu) : 4;
        case 14: return 5;
        case 5: return MP1_CHANCE;
        case SPACE_BATTLE: return MP1_BATTLE;
        case 12: return MP1_BOWSER;
    }
    return 0;
}

static void guest_masu_quad(Gfx** gfx, Mtx* view, SpaceData* space, f32 size, Vtx* verts, f32* arrow) {
    Mtx m;
    Mtx* out;

    func_80089980_main(&m, &view[1]);
    func_80017C10_main(&m, space->coords.x, space->coords.y, space->coords.z);
    if (arrow != NULL) {
        func_800185A4_main(&m, *arrow);
    }
    func_80017CD0_main(&m, space->rot.x * size, 1.0f, space->rot.z * size);
    out = &MTXBuf[MTXBufNum++];
    func_800898F0_main(&m, out);
    gSPMatrix((*gfx)++, OS_K0_TO_PHYSICAL(out), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gSPVertex((*gfx)++, verts, 4, 0);
    gSP1Quadrangle((*gfx)++, 0, 1, 2, 3, 0);
}

static void guest_pads_draw(Gfx** gfx, Mtx* view, f32 size);
static void guest_shop_marks_draw(GuestBoard* g, Gfx** gfx, Mtx* view, f32 size);
static void guest_dock_marks_draw(Gfx** gfx, Mtx* view, f32 size);
static s32 baby_bowser_place(void);

// Baby Bowser's Star space: MP2 sets its type 15 there (its star setup 80102B54), the black star, as it sets the
// Star's 14. Here it keeps type 0, a space of no kind (15 is MP3's Game Guy), and is drawn with MP2's picture 15.
#define MP2_BLACK_STAR 15
static s32 guest_black_star(GuestBoard* g) {
    s32 at = g->game != GAME_MP1 ? baby_bowser_place() : -1;

    return at >= 0 ? mb1ev_StarMasu[at] : -1;
}

// The spaces a host event has borrowed (host_event, below), in the order it swapped them: two of the host's numbers,
// each with the guest space whose whole entry it holds until the event is over.
static s16 borrowed[2][2];

// The guest's own space `masu`, wherever its entry is now, for the drawing. The arrows' turns are kept in their spaces'
// order and a pad is drawn at its place's number, so read by number alone during an event an arrow took another's turn
// (Horror Land and Bowser Land's Item Shops) and a Toad's yellow pad was drawn at the shop (Pirate Land's).
static SpaceData* guest_masu(s16 masu) {
    s32 i;

    for (i = 0; i < borrowed_count; i++) {
        if (masu == borrowed[i][0]) {
            masu = borrowed[i][1];
        } else if (masu == borrowed[i][1]) {
            masu = borrowed[i][0];
        }
    }
    return MBMasuGet(masu);
}

// FA250.c's swell of a space as it is stepped on, on the guest's own space wherever its entry is, looked up each frame.
// MP3 looks it up once, by number, a frame after the step: by then a space passed with a bank or an item shop
// (host_event, below) had traded its entry for one of Chilly's, and the space that lay there swelled instead (#620).
RECOMP_PATCH void func_800EB8BC_shared_board_000FF4DC(void) {
    s16 masu = (s16)(s32)HuPrcCurrentGet()->user_data;
    f32 rest = guest_masu(masu)->rot.x;
    f32 size = rest + 0.03f;

    if (D_801012C0_shared_board != NULL) {
        do {
            SpaceData* space;

            HuPrcVSleep();
            size -= 0.005f;
            if (size <= rest) {
                size = rest;
            }
            space = guest_masu(masu);
            space->rot.x = size;
            space->rot.z = size;
        } while (size > rest && D_801012C0_shared_board != NULL);
    }
    omDelPrcObj(NULL);
}

// ---- An MP1 board's item shops, marked on the spaces they are passed at (#543): the white chest of MP2's Item space, cut
// out of its green, over the space's own picture, as MP1's own marks are white on a disc. The space stays what it is (a
// blue one, red while Bowser's Magma Mountain has them so), its colour showing around the chest. Both sets have the 32x32
// one, as of the map view's 8x8 one no chest is left to see.
#define SHOP_MARK_SIZE 0.75f // of the space's
#define MARK_WHITE 0x50      // the green's red and blue are under it, the edge's of the chest (or ?) over it

// MP2's green picture turned into its chest (or its ?) alone: white, as solid as the pixel is white.
static void green_mark_cut(u8* pixel) {
    s32 i;

    for (i = 0; i < 32 * 32; i++, pixel += 4) {
        u8 white = pixel[0] < pixel[2] ? pixel[0] : pixel[2];

        pixel[0] = pixel[1] = pixel[2] = 0xFF;
        pixel[3] = pixel[3] != 0 && white >= MARK_WHITE ? white : 0;
    }
}

static void guest_shop_marks_draw(GuestBoard* g, Gfx** gfx, Mtx* view, f32 size) {
    s32 i;

    if (g->game != GAME_MP1 || g->shops <= 0 || guest_pics[MP1_SHOP] == NULL) {
        return;
    }
    gDPLoadTextureBlock((*gfx)++, guest_pics[MP1_SHOP] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0,
        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    for (i = 0; i < g->shops; i++) {
        guest_masu_quad(gfx, view, guest_masu(g->addedShopSpace[i]), size * SHOP_MARK_SIZE, MASU_VERTS_BOARD, NULL);
    }
}

// ---- Pirate Land's three docks, where Sushi's ride starts and ends, marked with the white ? of MP2's ? space, cut out of
// its green, over their blue (#579): MP2 has them plain blue, so nothing says the ride is there. A picture only: they
// stay blue spaces (type 1), with a blue space's 3 coins, minigame team and count. Both sets have the 32x32 one, as the
// shops' chest.
#define PIRATE_LAND 5 // its boards[] number (src/boards.cpp)
static const s16 pl_ride_from[3] = { 3, 20, 29 }; // MP2's 8010F448's

static void guest_dock_marks_draw(Gfx** gfx, Mtx* view, f32 size) {
    s32 i;

    if (guest_read != PIRATE_LAND || guest_pics[MP2_DOCK] == NULL) {
        return;
    }
    gDPLoadTextureBlock((*gfx)++, guest_pics[MP2_DOCK] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0,
        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    for (i = 0; i < ARRAY_COUNT(pl_ride_from); i++) {
        SpaceData* space = guest_masu(pl_ride_from[i]);

        if (space->space_type == 1) { // not a test's ? space (COMBINED_BOARD_HAPPEN), which has its own
            guest_masu_quad(gfx, view, space, size, MASU_VERTS_BOARD, NULL);
        }
    }
}

// MBMasuDraw's place on a guest board (its arguments, its fog, its camera and its arrows' turns).
static void guest_masu_draw(Gfx** gfx, Mtx* view, s32 arg2) {
    GuestBoard* g = guest_board();
    SpaceData* space;
    Vtx* verts;
    f32 size;
    s32 game;
    s32 set;
    s32 big;
    s32 arrow;
    s32 loaded;
    s32 black;
    s32 pic;
    s32 i;
    s32 j;
    u16 fog;

    if ((arg2 & 0xFF) || D_80105262_shared_board == 0 || D_801012C4_shared_board == NULL || g == NULL) {
        return;
    }
    game = g->game == GAME_MP1 ? 1 : 0;
    set = D_80105260_shared_board == 1 ? 1 : 0;
    if (guest_pics_set != set || guest_pics_fs != g->fs) {
        guest_pics_free();
        for (i = 0; i < GUEST_PICS; i++) {
            u32 fs = g->fs;

            if (game == 1 && i == MP1_BATTLE) {
                fs = MP1_OPTIONS & MP1_BATTLE_SPACES ? g->mp2Fs : 0;
            } else if (game == 1 && i == MP1_SHOP) {
                fs = g->shops > 0 ? g->mp2Fs : 0;
            } else if (game == 0 && i == MP2_DOCK) {
                fs = guest_read == PIRATE_LAND ? g->fs : 0;
            } else if (i == GAME_GUY_PIC) {
                fs = GUEST_OPTIONS & GUEST_GAME_GUY ? g->fs : 0;
            }

            if (guest_pic_files[game][set][i] != 0 && fs != 0) {
                guest_pics[i] = guest_file(fs, GUEST_PIC_DIR, guest_pic_files[game][set][i]);
            }
        }
        if (game == 1 && guest_pics[MP1_SHOP] != NULL) {
            green_mark_cut(guest_pics[MP1_SHOP] + 0x10);
        }
        if (game == 0 && guest_pics[MP2_DOCK] != NULL) {
            green_mark_cut(guest_pics[MP2_DOCK] + 0x10);
        }
        if (guest_pics[GAME_GUY_PIC] != NULL) {
            combined_game_guy_picture(guest_pics[GAME_GUY_PIC] + 0x10, set);
        }
        guest_pics_set = set;
        guest_pics_fs = g->fs;
    }
    big = set == 0;
    verts = big ? MASU_VERTS_BOARD : MASU_VERTS_MAP;
    size = game == 1 ? 0.5f : 1.0f;
    fog = func_8004D6AC_main(0xC8, 0xC8, 0xC8);
    gSPDisplayList((*gfx)++, D_801013D8_shared_board);
    func_80012640_main(0, gfx);
    func_800127C4_main(0, gfx);
    black = guest_black_star(g);
    // The guest's pictures.
    for (i = 1; i < GUEST_PICS; i++) {
        if (guest_pics[i] == NULL) {
            continue;
        }
        loaded = FALSE;
        arrow = 0;
        for (j = 0; j < gTotalSpaces; j++) {
            space = guest_masu(j);
            pic = j == black && space->space_type == 0 ? MP2_BLACK_STAR : guest_pic(g, j, space->space_type);
            if (pic != i) {
                continue;
            }
            if (!loaded) {
                gDPLoadTextureBlock((*gfx)++, guest_pics[i] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, big ? 32 : 8, big ? 32 : 8,
                    0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                    G_TX_NOLOD);
                loaded = TRUE;
            }
            guest_masu_quad(gfx, view, space, size, verts,
                space->space_type == 0xD && arrow < D_801052B0_shared_board ? &D_80105290_shared_board[arrow++] : NULL);
        }
    }
    guest_pads_draw(gfx, view, size);
    guest_shop_marks_draw(g, gfx, view, size);
    guest_dock_marks_draw(gfx, view, size);
    // MP3's own, as MBMasuDraw draws them, for a type the guest has no picture for.
    for (i = 0; i < 16; i++) {
        if (D_80105220_shared_board[i] == NULL) {
            continue;
        }
        loaded = FALSE;
        arrow = 0;
        for (j = 0; j < gTotalSpaces; j++) {
            space = guest_masu(j);
            if (space->space_type != i) {
                continue;
            }
            pic = guest_pic(g, j, i);
            if (pic != 0 && guest_pics[pic] != NULL) {
                continue;
            }
            if (!loaded) {
                if (!big) {
                    gDPLoadTextureBlock((*gfx)++, D_80105220_shared_board[i] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, 8, 8,
                        0, G_TX_MIRROR | G_TX_WRAP, G_TX_MIRROR | G_TX_WRAP, 4, 4, G_TX_NOLOD, G_TX_NOLOD);
                } else if (D_80101308_shared_board[i] == 1) {
                    gDPLoadTextureBlock((*gfx)++, D_80105220_shared_board[i] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, 16, 32,
                        0, G_TX_MIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 4, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                } else if (D_80101308_shared_board[i] == 2) {
                    gDPLoadTextureBlock((*gfx)++, D_80105220_shared_board[i] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, 16, 16,
                        0, G_TX_MIRROR | G_TX_WRAP, G_TX_MIRROR | G_TX_WRAP, 4, 4, G_TX_NOLOD, G_TX_NOLOD);
                } else {
                    gDPLoadTextureBlock((*gfx)++, D_80105220_shared_board[i] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32,
                        0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                        G_TX_NOLOD);
                }
                loaded = TRUE;
            }
            guest_masu_quad(gfx, view, space, size, verts,
                i == 0xD && arrow < D_801052B0_shared_board ? &D_80105290_shared_board[arrow++] : NULL);
        }
    }
    func_8004D6E8_main(fog);
}

// MP3's space pictures closed at the board's end (FA250.c's MBMasuBmpKill), and the guest's with them.
RECOMP_PATCH void func_800EA694_shared_board(void) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (D_80105220_shared_board[i] != NULL) {
            DataClose(D_80105220_shared_board[i]);
        }
        D_80105220_shared_board[i] = NULL;
    }
    guest_pics_free();
}

// The first space past the board's own and those host_event borrows: the first of the item shops' places.
static s32 guest_added_spaces(void) {
    return gTotalSpaces > HOST_BORROWED ? gTotalSpaces : HOST_BORROWED;
}

// An MP1 board's item shops, by the party's Item Shop option: the board has them (shops) or not, and each one's place
// is a space of no kind past the board's own, made as those are.
static void guest_shops_set(GuestBoard* g) {
    s32 i;

    if (g->game != GAME_MP1) {
        return;
    }
    g->shops = (MP1_OPTIONS & MP1_ITEM_SHOP) ? g->addedShops : 0;
    for (i = 0; i < g->shops; i++) {
        SpaceData* space = &D_80105214_shared_board[guest_added_spaces() + i];
        f32 scale = MBBackMdlScaleGet();

        g->shopMasu[i] = guest_added_spaces() + i;
        space->unk_00 = 1;
        space->coords.x = g->addedShopAt[i].x * 5.0f * scale;
        space->coords.y = g->addedShopAt[i].y * 5.0f * scale;
        space->coords.z = g->addedShopAt[i].z * 5.0f * scale;
        space->rot.x = space->rot.y = space->rot.z = scale;
    }
}

RECOMP_PATCH s32 MBMasuCreate(s32 arg0, s32 arg1) {
    SpaceData* space;
    LinkData* link;
    GuestBoard* g;
    u16* data;
    u16* chains;
    s16* out;
    s32 i;
    s32 j;

    g = ((arg0 << 16) | (arg1 & 0xFFFF)) == HOST_SPACES ? guest_board() : NULL;
    if (g != NULL) {
        D_801012C0_shared_board = guest_file(g->fs, g->spacesDir, g->spacesFile);
        if (D_801012C0_shared_board != NULL) {
            guest_space_types(g, D_801012C0_shared_board);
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
        // Room for Chilly's spaces that the bank, shop and Boo borrow by number (host_event) too, past a smaller
        // board's own: Mystery Land's 113 spaces end before the bank's 0x71 and the Boo's 0x92. The spaces past the
        // board's are blank, of no kind, and nothing reads them but a swap.
        // Then room for the places of the item shops an MP1 board has by the party's option, which its file has no
        // spaces for (guest_shops_set).
        j = guest_added_spaces() + ARRAY_COUNT(g->shopMasu);
        D_80105214_shared_board = HuMemMemoryAllocTemp(j * 0x24);
        for (i = gTotalSpaces; i < j; i++) {
            u8* blank = (u8*)&D_80105214_shared_board[i];
            s32 k;

            for (k = 0; k < 0x24; k++) {
                blank[k] = 0;
            }
        }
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
        if (g != NULL) {
            guest_shops_set(g);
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
        func_8001F95C_main(1, guest_board() != NULL && ((arg0 << 16) | (arg1 & 0xFFFF)) == HOST_SPACES
            ? (void*)&guest_masu_draw : (void*)&MBMasuDraw_000FE314);
        D_80105262_shared_board = 1;
    }
    D_801054B6_shared_board = 0;
    D_801054F8_shared_board = 0;
    return 0;
}

// The guest's board background and its Board view's picture (Horror Land's: MP2's night ones at night).
#define HORROR_LAND 9 // its boards[] number (src/boards.cpp)
static s32 guest_bg(GuestBoard* g);
static s32 guest_map_bg(GuestBoard* g);

// The backgrounds' table's entries for Chilly's board background, Board view picture and Results picture, the
// guest's (offsets from base, MP3's backgrounds, to the guest's, u32 arithmetic as MBBackCreate's own). A guest
// without a picture of its own keeps Chilly's.
static u32 host_results_bg; // MP3's own entry for Chilly's Results picture (results_camera_set), 0 when the guest has none

static void guest_backs_set(GuestBoard* g, u32 base) {
    host_results_bg = 0;
    if (D_80102DB4_shared_board > HOST_BG) {
        D_80101240_shared_board[HOST_BG] = g->hvq + rom_word(g->hvq + 4 + guest_bg(g) * 4) - base;
    }
    if (D_80102DB4_shared_board > HOST_MAP_BG && guest_map_bg(g) >= 0) {
        D_80101240_shared_board[HOST_MAP_BG] = g->hvq + rom_word(g->hvq + 4 + guest_map_bg(g) * 4) - base;
    }
    if (D_80102DB4_shared_board > HOST_RESULTS_BG && g->resultsBg >= 0) {
        host_results_bg = D_80101240_shared_board[HOST_RESULTS_BG];
        D_80101240_shared_board[HOST_RESULTS_BG] = g->hvq + rom_word(g->hvq + 4 + g->resultsBg * 4) - base;
    }
}

static void guest_clip_set(void);
static void guest_map_marks(s32 on);
static void guest_bank_off(void);
void combined_banks_hold(s32 hold);

// A background's header (FA250.c's UnkModelStruct, the first file of its archive): its picture's tiles, then the 3D
// frame it was drawn in, which the models over it are drawn in: the fov, the scale of a board model
// (MBBackMdlScaleGet), the camera's eye and where it looks (five times these once loaded), and its up.
typedef struct BackHeader {
    s32 tiles[4];
    f32 fov;
    f32 scale;
    Vec eye;
    Vec at;
    Vec up;
} BackHeader;

extern Vec D_80103420_shared_board; // the board camera's eye, where it looks and its up (func_800E9358 draws by them)
extern Vec D_8010342C_shared_board;
extern Vec D_80103438_shared_board;
extern Vec D_80103450_shared_board; // the background's eye as it is in its file

// The Results picture's scenes (the minigame's and Battle's results, Last 5 Turns' guest and its prediction) are MP3's,
// their models made and placed for MP3's Results picture's camera (its eye at 820, looking at 0). A guest's Results
// picture (guest_backs_set) came with its own game's camera: MP1's eye stands at 500, so on an MP1 board the Last 5
// Turns guest (Bowser, the Millennium Star, ...) was seen from much nearer, too big and cut off by the screen. The
// guest's picture is kept, drawn in MP3's frame: its header's frame is MP3's own Results picture's, as MBBackCreate and
// its camera (func_800E90BC) take it; the picture's tiles stay the guest's.
static void results_camera_set(void) {
    u32 at = D_80102DB0_shared_board + host_results_bg;
    u32 head[2] __attribute__((aligned(8)));
    BackHeader mp3 __attribute__((aligned(8)));
    BackHeader* back = (BackHeader*)D_80101248_shared_board;

    dmaRead(at, (u8*)head, 8); // the archive's count, then its files' offsets
    dmaRead(at + head[1], (u8*)&mp3, sizeof(BackHeader));
    D_80103450_shared_board = mp3.eye;
    back->fov = mp3.fov;
    back->scale = mp3.scale;
    HuVecMulScalar(&back->eye, 5.0f, &mp3.eye); // (out, scale, in)
    HuVecMulScalar(&back->at, 5.0f, &mp3.at);
    back->up = mp3.up;
    D_80103420_shared_board = back->eye;
    D_8010342C_shared_board = back->at;
    D_80103438_shared_board = back->up;
    Hu3DCamSetPerspective(0, back->fov, 10.0f, 200.0f);
    Hu3DCamSetPositionOrientation(0, &D_80103420_shared_board, &D_8010342C_shared_board, &D_80103438_shared_board);
    Hu3DCamUpdateMtx(0);
}

// MBBackLoad, and on a guest board the camera's near and far for the guest's background (guest_clip_set): the Board
// view (MBMapFullMain) loads its picture, and back the board's, by it. The guest's own marks (guest_map_marks) are the
// Board view's alone: it loads the picture with the screen wiped, its camera set, just before it places the marks.
RECOMP_PATCH void MBBackLoad(s32 arg0) {
    guest_bank_off(); // the banks (guest_banks_start) only once the board's picture is back
    MBBackCreate(arg0, 1);
    if (guest_board() != NULL && arg0 == HOST_RESULTS_BG && host_results_bg != 0) {
        results_camera_set();
    }
    if (guest_board() != NULL) {
        guest_clip_set();
    }
    guest_map_marks(guest_board() != NULL && arg0 == HOST_MAP_BG);
}

// MP2's background loader (its 80050B20, at 80050C58): a background whose eye, once five times its file's, stands 5000
// or higher has its eye and its board model scale (MBBackMdlScaleGet) a 1.2th smaller, which MP3's (MBBackCreate) never
// does. MP2's spaces (its 8005485C), players and models are placed and drawn at that scale, while its speeds stay in
// world units (the UFO's 2 a frame), so without it every move on such a board took 1.2 times as long: Mystery Land's
// UFO flight 204 frames against MP2's 170. MBBackCreate calls this between the five times and setting the camera by
// the eye; so does MP3's own code later, when the eye is no longer its file's five times, and then nothing is done.
extern s32 D_80104070_shared_board;
static s32 guest_mp2_board(void);

RECOMP_PATCH void func_800E6FBC_shared_board(void) {
    BackHeader* back = (BackHeader*)D_80101248_shared_board;

    D_80104070_shared_board = 3;
    if (guest_mp2_board() && back != NULL && back->eye.y == D_80103450_shared_board.y * 5.0f && back->eye.y >= 5000.0f) {
        back->eye.x /= 1.2f;
        back->eye.y /= 1.2f;
        back->eye.z /= 1.2f;
        back->scale /= 1.2f;
    }
}

// FA250.c's: the backgrounds' table, but for the host's board background and Board view picture, the guest's while it
// plays (guest_backs_set).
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

    if ((g = guest_board()) != NULL) {
        guest_backs_set(g, arg0);
    }
}

// ---- The board pause screen (101840.c's MBPauseTurnNumCreate): the game's length, the turn, and over them the board's
// logo, which MP3 reads by board (D_801014D0_shared_board), so Chilly's on a guest board. A guest's is its own game's
// logo of its board, from its file system (GuestBoard's logo), Chilly's where it has none.
extern s32 D_801014F0_shared_board;
extern u8 D_801014F4_shared_board[][3];
extern s32 D_801014D0_shared_board[];
extern s32 D_80101504_shared_board[];
UnkBoard8* func_800F2C48_shared_board(s16 arg0, s16 arg1);

// The sprite group's member at x, y, made from the sprite file data: frame frame, MP3's priority and attributes for
// the pause screen, and the game length's colour where colour.
static void pause_sprite(UnkBoard8* p, s16 member, void* data, s32 frame, s16 x, s16 y, s32 attr, s32 colour) {
    p->model[member] = func_80055810_main(data);
    func_80055024_main(p->spriteGroup, member, p->model[member], frame);
    HuSprPriSet(p->spriteGroup, member, 7);
    HuSprAttrSet(p->spriteGroup, member, attr);
    func_80054904_main(p->spriteGroup, member, x, y);
    if (colour) {
        func_80055420_main(p->spriteGroup, member, D_801014F4_shared_board[D_801014F0_shared_board][0],
            D_801014F4_shared_board[D_801014F0_shared_board][1], D_801014F4_shared_board[D_801014F0_shared_board][2]);
    }
}

// A number's two digits from member on, 14 pixels apart from x (func_800EF208_shared_board's).
static void pause_number(UnkBoard8* p, s16 member, s16 number, s16 x, s16 y) {
    void* digits = DataRead(0x13008A);
    char text[4];
    s32 i;

    sprintf(text, "%2d", number);
    for (i = 0; i < 2; i++, member++, x += 0xE) {
        pause_sprite(p, member, digits, text[i] != ' ' ? text[i] - '0' : 0xA, x, y, 0x01001000, 1);
    }
    DataClose(digits);
}

RECOMP_PATCH UnkBoard8* MBPauseTurnNumCreate_00102FDC(void) {
    UnkBoard8* p = func_800F2C48_shared_board(0x10, 0);
    GuestBoard* g = guest_board();
    void* data;

    D_801014F0_shared_board = GwSystem.current_game_length;
    if (GwSystem.playMode & 4) {
        data = DataRead(0x13008B);
        D_801014F0_shared_board = 4;
    } else {
        data = DataRead(D_80101504_shared_board[GwSystem.current_game_length]);
    }
    pause_sprite(p, 0, data, 0, 0xA0, 0x73, 0x1000, 1);
    DataClose(data);
    data = DataRead(0x130088);
    pause_sprite(p, 1, data, 0, 0xA0, 0x90, 0x1000, 1);
    DataClose(data);
    pause_number(p, 2, GwSystem.total_turns, 0xCB, 0x90);
    pause_number(p, 4, GwSystem.current_turn, 0xA1, 0x90);
    if (g != NULL && g->logo != 0 && (data = guest_file(g->fs, g->logo >> 16, g->logo & 0xFFFF)) != NULL) {
        // Centred where MP3's is, but MP1's logos are up to 88 high (MP3's 50), so a tall one is lifted to end at
        // y 97, clear of the game length's box below (its top at about 104). Its height is its sprite file's at 0x16.
        s16 y = 97 - ((u16*)data)[0x16 / 2] / 2;
        pause_sprite(p, 6, data, 0, 0xA0, y < 0x3C ? y : 0x3C, 0x1000, 0);
        HuMemMemoryFreePerm(data);
    } else {
        data = DataRead(D_801014D0_shared_board[GwSystem.current_board_index]);
        pause_sprite(p, 6, data, 0, 0xA0, 0x3C, 0x1000, 0);
        DataClose(data);
    }
    return p;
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

#define YOSHI_ISLAND 4 // its boards[] number (src/boards.cpp)

RECOMP_PATCH void MB1Ev_StarNextPos(void) {
    GuestBoard* g = guest_board();
    s32 count = g != NULL ? g->stars : STAR_POSITIONS_TOTAL;
    s32 last;

    if (g != NULL && g->game == GAME_MP2) {
        GwSystem.boardData.bytes[9] = 0; // MP2's Multiplying Toads' fake Toad (FAKE_TOAD), gone with the Star bought
    }                                    // (an MP1 board's byte 9 is MP1_POISONED)
    if (g != NULL && guest_read == YOSHI_ISLAND) {
        return; // MP1's: its star stays where it is when bought, and moves only with the swap
    }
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

// ---- A guest board's Toad, and an MP2 board's Boo: the guest's models where Chilly's star and Boo stand.
//
// Chilly's Star place shows MP3's star figure (model 0x3A, floating on a bob process); a guest board's shows its own
// game's Toad, whom MP1's and MP2's boards make at the Star's place and leave standing (MP2's model 0x17, as its
// func_80105DDC does; MP1's 0x3A, "kinopio" in its model table), the same Object in Chilly's tables (D_8011FA70,
// D_8011FA78), so MB1Ev_StarMasu and the items that reach it find it. MP2's Toad plays his own idle motion, as MP2
// starts it (guest_model), MP1's none. No motion of MP3's plays on it: the star event
// hides and shows it, and the item that sends the Star away spins it. Its bob (D_8011FA98) stays empty, which MP3's
// code checks before it stops one.
// Boo: MB1Ev_Teresa makes the Boo it shows as a link of Chilly's first (D_8011FB08), and plays its default motion
// (-1), so MP2's Boo (model 0x8) stands in for MP3's (0xA).
#define MP2_TOAD_MODEL 0x17
#define MP1_TOAD_MODEL 0x3A
#define MP2_BOO_MODEL 0x8

extern Object* D_8011FA70_ChillyWaters;
extern Object* D_8011FA78_ChillyWaters[];
extern Process* D_8011FA98_ChillyWaters[8];
extern Object* D_8011FB0C_ChillyWaters[];
extern Object* D_8011FB08_ChillyWaters;
extern s16 D_8011D354_ChillyWaters[][2];

static s32 guest_mp2_board(void) {
    GuestBoard* g = guest_board();

    return g != NULL && g->game == GAME_MP2;
}

static s32 guest_mp1_board(void) {
    GuestBoard* g = guest_board();

    return g != NULL && g->game == GAME_MP1;
}

// Whether the party is on a guest board: for board_scale.c's Game Guy, and for a hook of MBMain's (hooks.toml), which has
// a computer's Game Guy minigame played there whatever the pause menu says of the computers' minigames (#1147). Where
// they are skipped MP3 rolls what it wins out of sight, up to 64 times its coins.
s32 combined_board_is_guest(void) {
    return guest_board() != NULL;
}

s32 combined_board_mp1(void) { // for board_scale.c
    return guest_mp1_board();
}

// The board's view closed and opened at a turn's change (1063F0.c: MBMain closes it before the camera cuts to the next
// player and opens it after). Mario Party 3 wipes it sideways, the scissor's left edge 32 pixels a frame across the
// console's border (16..304) to close it, then its right edge to open it. Mario Party 2 closes it from the top and
// bottom to a line across the middle and opens it from there, 18 lines a frame for 6 frames each way (the N64's own
// play of Pirate Land's cannon, issue 210), and Mario Party 1 the same way 12 lines a frame for 9 frames (its
// func_8005313C and func_80053214), so on their boards the scissor's sides stay at the border's and its top and bottom
// move. A scissor at the border's sides is drawn to the window's edges (camera_view_scissor), so in a wide
// window the band crosses the whole window, where the sideways wipe left a black bar at its right while it opened.
extern RectF D_80101770_shared_board;

#define MP1_BAND_FRAMES 9
#define MP2_BAND_FRAMES 6

static void board_view_band(s32 open) {
    s32 frames = guest_mp1_board() ? MP1_BAND_FRAMES : MP2_BAND_FRAMES;
    f32 step = (open ? -108.0f : 108.0f) / frames; // from the border (12..228) to its middle
    s32 i;

    D_80101770_shared_board.x1 = 16.0f;
    D_80101770_shared_board.x2 = 304.0f;
    D_80101770_shared_board.y1 = open ? 120.0f : 12.0f;
    D_80101770_shared_board.y2 = open ? 120.0f : 228.0f;
    for (i = 0; i < frames; i++) {
        HuPrcVSleep();
        D_80101770_shared_board.y1 += step;
        D_80101770_shared_board.y2 -= step;
        CameraScissorSet(0, &D_80101770_shared_board);
    }
    omDelPrcObj(NULL);
}

static void board_view_band_close(void) {
    board_view_band(0);
}

static void board_view_band_open(void) {
    board_view_band(1);
}

// Mario Party 3's own (func_800F288C_shared_board, func_800F2958_shared_board).
static void board_view_sweep(s32 open) {
    s32 i;

    D_80101770_shared_board.x1 = 16.0f;
    D_80101770_shared_board.x2 = open ? 16.0f : 304.0f;
    for (i = 0; i < 9; i++) {
        HuPrcVSleep();
        if (open) {
            D_80101770_shared_board.x2 += 32.0f;
        } else {
            D_80101770_shared_board.x1 += 32.0f;
        }
        CameraScissorSet(0, &D_80101770_shared_board);
    }
    omDelPrcObj(NULL);
}

static void board_view_sweep_close(void) {
    board_view_sweep(0);
}

static void board_view_sweep_open(void) {
    board_view_sweep(1);
}

RECOMP_PATCH Process* func_800F292C_shared_board(void) {
    return omAddPrcObj(guest_board() != NULL ? board_view_band_close : board_view_sweep_close, 0x1002, 0, 0);
}

RECOMP_PATCH Process* func_800F29EC_shared_board(void) {
    return omAddPrcObj(guest_board() != NULL ? board_view_band_open : board_view_sweep_open, 0x1002, 0, 0);
}

// The guest's Toad for a Star's place; NULL, MP3's star (no guest board, or its model not read).
static Object* guest_toad(void) {
    if (guest_mp2_board()) {
        return guest_model(MP2_TOAD_MODEL);
    }
    return guest_mp1_board() ? guest_model(MP1_TOAD_MODEL) : NULL;
}

// MP1's and MP2's Toad turned to the board camera and tilted back towards it, as their boards make him (MP1's
// func_8004CDCC, MP2's func_80056754, before he is put at his place, so from the board's origin: every Toad of a board
// the same; on MP2's boards Baby Bowser and the fake Toad too, baby_bowser_stand: Western Land's func_80105C50 for the
// Star's Toad, func_80105DDC for Baby Bowser or the fake Toad), which shows his face and front under the board's high
// camera; standing upright, only his cap showed and MP2's looked squashed (issue 81). MP3's func_800ECC54_shared_board
// is the same function (its own star's, MB1Ev_StarGuideIn), and MP3's board camera, as MP1's and MP2's, stays where it
// is (the board scrolls under it).
static void guest_toad_face(Object* toad) {
    if (guest_mp1_board() || guest_mp2_board()) {
        HuVecCopyXYZ(&toad->coords, 0.0f, 0.0f, 0.0f);
        func_800ECC54_shared_board(toad);
    }
}

RECOMP_PATCH void MB1_StarGuideCreate(s16 i) {
    Object* o;
    s32 toad;

    if (D_8011FA78_ChillyWaters[i] != NULL) {
        return;
    }
    o = guest_toad();
    toad = o != NULL;
    if (o == NULL) {
        o = MBModelCreate(0x3A, NULL);
        func_800461B4_main(o->omObj1->model[0]);
    }
    if (D_8011FA70_ChillyWaters == NULL) {
        D_8011FA70_ChillyWaters = o;
    }
    D_8011FA78_ChillyWaters[i] = o;
    o->flags |= 2;
    o->velocity.x = 10.0f;
    if (toad) {
        // On the ground, as MP2's Toad stands (MP2's func_80105C50 leaves his height over the place, MP3's velocity.x,
        // at 0): MP3's star floats 10 over its place, and Toad held there, tilted to the camera, stood behind his pad
        // (issue 82).
        o->velocity.x = 0.0f;
        guest_toad_face(o);
        D_8011FA98_ChillyWaters[i] = NULL;
    } else {
        HuVecCopyXYZ(&o->scale, 0.6f, 0.6f, 0.6f);
        D_8011FA98_ChillyWaters[i] = func_800EDB98_shared_board(o, 6.0f, 2.0f);
    }
    HuVecCopy3F(&o->coords, &MBMasuGet(D_8011D37C_ChillyWaters[i])->coords);
    func_800D771C_shared_board(0xB, o, D_8011D334_ChillyWaters[i][0], D_8011D334_ChillyWaters[i][1]);
}

// The next Star's show (MB1Ev_StarMapView, after a Star is bought: MP3's guide Toad points the camera at the Star's
// next place): MP3's star figure appears there in a light, grows, spins and settles. On a guest board its own Toad
// appears there in its place, as MP1's and MP2's show him at the Star's new place: he grows from nothing to his size
// in the same light (at the board's scale), and stands. MP3's star is still made, unseen, as D_8011FABC, which the
// show's end takes down (its vertex process, func_80046558_main, which MP3's star has and Toad's model hasn't); Toad
// goes with the board as it leaves.
extern Process* D_8011FAB8_ChillyWaters;
extern Object* D_8011FABC_ChillyWaters;

static void star_show_toad(Object* toad, Vec* at, s16 light) {
    f32 k = combined_board_scale();
    f32 size = toad->scale.x;
    f32 s;
    s32 i;

    HuVecCopy3F(&toad->coords, at);
    toad->flags |= 2;
    func_8000CFA4_main(light, at->x, at->y + 30.0f * k, at->z);
    for (i = 0; i <= 12; i++) {
        s = size * (i <= 8 ? i * 0.15f : 1.2f - (i - 8) * 0.05f);
        HuVecCopyXYZ(&toad->scale, s, s, s);
        func_8000D018_main(light, (i <= 8 ? i : 8) * 4.0f * k);
        HuPrcVSleep();
    }
    HuPrcSleep(10);
    for (i = 8; i >= 0; i--) {
        func_8000D018_main(light, i * 4.0f * k);
        HuPrcVSleep();
    }
}

RECOMP_PATCH void MB1Ev_StarGuideIn(void) {
    SpaceData* space = HuPrcCurrentGet()->user_data;
    Object* toad = guest_toad();
    Object* star;
    s16 light;
    f32 scale;
    f32 angle;
    s32 i;

    HuAudFXPlay(0x11B);
    star = D_8011FABC_ChillyWaters = MBModelCreate(0x3A, NULL);
    func_800461B4_main(star->omObj1->model[0]);
    star->flags |= 4;
    func_800ECC54_shared_board(star);
    HuVecCopy3F(&star->coords, &space->coords);
    star->velocity.x = 50.0f;

    light = func_8000CED8_main(0xB0004, 0xAA9);
    func_8000CD00_main(light, 2.0f, 20.0f, 1.0f);
    func_8000D018_main(light, 30.0f);
    func_8000CFA4_main(light, star->coords.x, star->coords.y + star->velocity.x, star->coords.z);
    func_8001C8A8_main(light, 1);

    if (toad != NULL) {
        MBModelDispOff(star);
        guest_toad_face(toad);
        star_show_toad(toad, &space->coords, light);
        func_8000D044_main(light);
        D_8011FAB8_ChillyWaters = NULL;
        omDelPrcObj(NULL);
        return;
    }

    scale = 0.0f;
    for (i = 0; i < 6; i++) {
        HuVecCopyXYZ(&star->scale, scale, scale, scale);
        scale += 0.5f;
        func_8000D018_main(light, scale * 30.0f);
        HuPrcVSleep();
    }
    for (i = 0; i < 3; i++) {
        HuVecCopyXYZ(&star->scale, scale, scale, scale);
        scale -= 0.4f;
        func_8000D018_main(light, scale * 30.0f);
        HuPrcVSleep();
    }
    func_8000D018_main(light, scale * 30.0f);

    HuPrcSleep(30);
    HuAudFXPlay(0x132);

    angle = 0.0f;
    while (1) {
        func_8008A2A0_main(HmfModelData[star->omObj1->model[0]].mtx, angle);
        angle += 20.0f;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
        if (scale > 0.6f) {
            scale -= 0.04f;
        }
        HuVecCopyXYZ(&star->scale, scale, scale, scale);
        if (star->velocity.x > 10.0f) {
            star->velocity.x -= 1.2f;
        }
        func_8000D018_main(light, scale * 30.0f);
        func_8000CFA4_main(light, star->coords.x, star->coords.y + star->velocity.x, star->coords.z);
        if ((star->velocity.x <= 10.0f) && (scale <= 0.6f) && (angle == 0.0f)) {
            break;
        }
        HuPrcVSleep();
    }

    func_8008A2A0_main(HmfModelData[star->omObj1->model[0]].mtx, 0.0f);
    func_8000D044_main(light);
    D_8011FAB8_ChillyWaters = NULL;
    omDelPrcObj(NULL);
}

// ---- MP2's Bowser's Multiplying Toads (his Bowser space roulette's outcome 5): as MP2's, the Stars' order is shuffled,
// the Star at the first place in it (MP2's star history's first) and a fake Toad at its last (Baby Bowser's), always
// another; both stand on a Star space, and the map shows both. Bowser says there are now two (0x27A). The real Toad says
// "Are you calling me a fake?" (0x22C) before his offer while the fake is out; the fake says it too, and offers his Star
// for 20 coins (0x227): paid, he says "here's your Star" (0x22D) and goes up in smoke as MP2's Baby Bowser (its model
// 0x1D, in his own motion), who says he tricked them (0x22E, his speaker 5), and gives no Star. He stays standing at
// the place, his own (baby_bowser_stand), as MP2's smoke makes him again there (its func_80108C0C). Buying the real
// Star clears the fake (MB1Ev_StarNextPos), as MP2's. One fake at a time; a second Multiplying Toads moves both again. boardData's byte 9 on a guest board: the
// fake's place + 1, 0 none, saved with the party. Traced (45: the fake's place, the Star's, the answer).
#define FAKE_TOAD (GwSystem.boardData.bytes[9])
#define MP2_MULTIPLYING_TOADS 5
#define MP2_BABY_BOWSER_MODEL 0x1D
#define MP2_BABY_BOWSER_SPEAKER 5

// The map's marks (EB2F0.c's UnkBoard6, func_800D771C_shared_board's): a Star's is its figure's.
typedef struct {
    s8 kind; // -1 none (func_800D7770_shared_board)
    Object* obj;
    s32 unk8;
    s16 unkC;
    s16 unkE;
    Vec unk10;
} MapMark;
extern MapMark D_80102708_shared_board[32];
extern s16 D_80102704_shared_board;
extern s16 D_8011D38C_ChillyWaters[8];
void MB1_StarGuideKill(void);
void MBKinokoEffKillHookSet(void (*arg0)());
void MB1Ev_StarMasuInit(void);

static s32 fake_toad_place(void) {
    return guest_mp2_board() && FAKE_TOAD != 0 ? FAKE_TOAD - 1 : -1;
}

// Place i's figure gone, and its mark from the map.
static void star_figure_kill(s32 i) {
    Object* o = D_8011FA78_ChillyWaters[i];
    s32 k;

    if (o == NULL) {
        return;
    }
    for (k = 0; k < D_80102704_shared_board && k < 32; k++) {
        if (D_80102708_shared_board[k].obj == o) {
            D_80102708_shared_board[k].kind = -1;
        }
    }
    if (D_8011FA98_ChillyWaters[i] != NULL) {
        omDelPrcObj(D_8011FA98_ChillyWaters[i]);
        D_8011FA98_ChillyWaters[i] = NULL;
    }
    MBModelKill(o);
    D_8011FA78_ChillyWaters[i] = NULL;
    if (D_8011FA70_ChillyWaters == o) {
        D_8011FA70_ChillyWaters = NULL;
    }
}

// ---- MP2's Baby Bowser at his place. Every MP2 board's setup makes him (Western Land's func_80105DDC, its other
// boards' alike): MP2's model 0x1D in his own motion, standing where Toad stands at a Star's place, the place in
// 0x800F93C4, which is the order's last at the party's start (func_80102A44) and each bought Star's place after
// (func_80102AB0). While the Multiplying Toads' fake is out the figure at that place is the fake Toad instead (its flag
// 0x800F8D12), and Baby Bowser again once the fake is found out. Here: the place combined_baby_bowser_space() is on
// (the Star's before the current one in the party's order), made with the board's Stars (MB1_StarGuideCreateAll), so a
// bought Star's place has him at the board's next setup; not while the fake stands there. The Bowser Bomb's Bowser
// comes out of him (mp3-patches/bowser_bomb.c, combined_board_bowser_show): hidden while Bowser is out. MP2 marks him
// on its map too (guest_map_marks).
static Object* baby_bowser;

// A picture of the guest's, as the one sprite of a group of its own (HuSprGrpCreate's priority); -1, it hasn't it.
typedef struct {
    s16 group;
    s16 sprite;
} GuestSprite;

static s32 guest_sprite_make(GuestSprite* it, s32 data_num, u16 prio) {
    GuestBoard* g = guest_board();
    void* data = g != NULL ? guest_file(g->fs, (data_num >> 16) & 0x3FFF, data_num & 0xFFFF) : NULL;

    it->group = -1;
    if (data == NULL) {
        return 0;
    }
    it->sprite = func_80055810_main(data);
    DataClose(data);
    it->group = HuSprGrpCreate(1, prio);
    func_80055024_main(it->group, 0, it->sprite, 0);
    return 1;
}

static void guest_sprite_kill(GuestSprite* it) {
    if (it->group >= 0) {
        HuSprGrpKill(it->group);
        HuSprKill(it->sprite);
        it->group = -1;
    }
}

// Baby Bowser's place, an index in the Stars' tables (mb1ev_StarMasu's, D_8011D37C's), or -1 (no MP2 board, or no
// place but the current Star's).
static s32 baby_bowser_place(void) {
    GuestBoard* g = guest_board();
    s16 now;
    s32 at;
    s32 i;

    if (g == NULL || g->game == GAME_MP1) {
        return -1;
    }
    now = mb1ev_StarMasu[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]];
    for (i = 1; i < g->stars; i++) { // the board's Stars' order (MB1Ev_StarShuffle's), the slots past it not in it
        at = GwSystem.star_spawn_indices[(GwSystem.current_star_spawn - i + g->stars) % g->stars];
        if (mb1ev_StarMasu[at] != now) {
            return at;
        }
    }
    return -1;
}

// A Star place while neither the Star nor a Toad is there: on an MP2 board the blue space MP2's board file has at every
// one of them, but at Baby Bowser's a space of no kind (guest_black_star). An MP1 board's with a Star that travels are
// mp1_star_places_set's; else none.
static void star_place_clear(s32 at) {
    MBMasuTypeSet(mb1ev_StarMasu[at], guest_mp2_board() && at != baby_bowser_place() ? 1 : 0);
}

static void baby_bowser_kill(void) {
    if (baby_bowser != NULL) {
        MBModelKill(baby_bowser);
        baby_bowser = NULL;
    }
}

// Made at his place, unless the fake Toad stands there. The board's setup's (the old one went with the board's last).
static void baby_bowser_stand(void) {
    s32 at = baby_bowser_place();
    Object* o;

    baby_bowser = NULL;
    if (!guest_mp2_board() || at < 0 || at == fake_toad_place()) {
        return;
    }
    o = guest_model(MP2_BABY_BOWSER_MODEL);
    if (o == NULL) {
        return;
    }
    o->flags |= 2;
    guest_toad_face(o);
    HuVecCopy3F(&o->coords, &MBMasuGet(D_8011D37C_ChillyWaters[at])->coords);
    baby_bowser = o;
    combined_board_trace(36, at, D_8011D37C_ChillyWaters[at], 1);
}

// ---- MP2's pads: a round picture under the Star's Toad (yellow, MP2's picture 16) and under Baby Bowser or the fake Toad
// at his place (purple, 17), which MP2's space drawing (func_800542FC) draws at those places after the spaces, at 1.5
// where a space is 2.0 (its 800CC3E0), as no space's type: Toad's places are spaces of no kind (MP2's 10, 0 here).
// Here each under its figure: the Star's Toad at each place that has one but the fake's, the purple one where the fake
// or Baby Bowser stands. Drawn with the spaces (guest_masu_draw), on the board only (MP2's map view has none).
#define MP2_TOAD_PAD 16
#define MP2_BABY_BOWSER_PAD 17

static void guest_pad_draw(Gfx** gfx, Mtx* view, s32 pic, s32 at, f32 size) {
    if (at < 0 || guest_pics[pic] == NULL) {
        return;
    }
    gDPLoadTextureBlock((*gfx)++, guest_pics[pic] + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0,
        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    guest_masu_quad(gfx, view, guest_masu(D_8011D37C_ChillyWaters[at]), size * 0.75f, MASU_VERTS_BOARD, NULL);
}

static void guest_pads_draw(Gfx** gfx, Mtx* view, f32 size) {
    s32 fake = fake_toad_place();
    s32 i;

    if (!guest_mp2_board() || guest_pics_set != 0) {
        return;
    }
    for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
        if (D_8011FA78_ChillyWaters[i] != NULL && i != fake) {
            guest_pad_draw(gfx, view, MP2_TOAD_PAD, i, size);
        }
    }
    guest_pad_draw(gfx, view, MP2_BABY_BOWSER_PAD,
        fake >= 0 && D_8011FA78_ChillyWaters[fake] != NULL ? fake : baby_bowser != NULL ? baby_bowser_place() : -1, size);
}

// Chilly's, and the fake Toad where one is out: on a Star space of its own, after the real one's (D_8011FA70, the one
// MP3's star code and items reach, stays the real Toad). On an MP2 board, Baby Bowser at his place (baby_bowser_stand).
RECOMP_PATCH void MB1_StarGuideCreateAll(void) {
    s32 fake = fake_toad_place();
    s32 i;

    D_8011FA70_ChillyWaters = NULL;
    for (i = 0; i < ARRAY_COUNT(D_8011D38C_ChillyWaters); i++) {
        D_8011FA78_ChillyWaters[i] = NULL;
        D_8011FA98_ChillyWaters[i] = NULL;
        MBKinokoEffKillHookSet(&MB1_StarGuideKill);
        if (GWBoardFlagCheck(D_8011D38C_ChillyWaters[i]) == 0) {
            MB1_StarGuideCreate(i);
        }
    }
    if (fake >= 0 && D_8011FA78_ChillyWaters[fake] == NULL) {
        MBMasuTypeSet(mb1ev_StarMasu[fake], 0xE);
        MB1_StarGuideCreate(fake);
    }
    baby_bowser_stand();
}

// The Stars' places made again where they are now, on the board as it plays: every figure and Star space gone, then
// the current Star's and the fake's.
static void stars_rebuild(void) {
    s32 i;

    for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
        star_figure_kill(i);
        star_place_clear(i);
    }
    baby_bowser_kill();
    MB1Ev_StarMasuInit();
    MB1_StarGuideCreateAll();
    func_800EBDAC_shared_board(); // the spaces drawn by their types again
}

// MP3's Boo is two models (omObj1 and omObj2) and its fades set both; MP2's Boo is one, so a
// fade sets omObj2 only when there is one.
static void teresa_alpha(Object* o, s32 a) {
    func_8001F9E4_main(o->omObj1->model[0], a);
    if (o->omObj2 != NULL) {
        func_8001F9E4_main(o->omObj2->model[0], a);
    }
}

RECOMP_PATCH void func_8010C914_ChillyWaters(Object* arg0) {
    s32 i;

    MBModelDispOn(arg0);
    for (i = 0; i < 256; i += 12, HuPrcVSleep()) {
        teresa_alpha(arg0, i);
    }
    teresa_alpha(arg0, 0xFF);
}

RECOMP_PATCH void func_8010C9B4_ChillyWaters(Object* arg0) {
    s32 i;

    for (i = 255; i >= 0; i -= 12, HuPrcVSleep()) {
        teresa_alpha(arg0, i);
    }
    teresa_alpha(arg0, 0);
    MBModelDispOff(arg0);
}

RECOMP_PATCH void MB1_TeresaGuideCreate(s16 i) {
    Object* teresa;

    if (D_8011FB0C_ChillyWaters[i] != NULL) {
        return;
    }
    if (D_8011FB08_ChillyWaters == NULL) {
        teresa = guest_mp2_board() ? guest_model(MP2_BOO_MODEL) : NULL;
        if (teresa != NULL) {
            func_8001FA68_main(teresa->omObj1->model[0]);
        } else {
            teresa = MBModelCreate(0xA, NULL);
            func_8001FA68_main(teresa->omObj1->model[0]);
            func_8001FA68_main(teresa->omObj2->model[0]);
        }
        D_8011FB08_ChillyWaters = teresa;
    } else {
        teresa = MBModelLinkCreate(D_8011FB08_ChillyWaters);
    }
    MBModelDispOff(teresa);
    D_8011FB0C_ChillyWaters[i] = teresa;
    teresa->flags |= 2;
    teresa->velocity.x = 15.0f;
    HuVecCopy3F(&teresa->coords, &MBMasuGet(D_8011D39C_ChillyWaters[i])->coords);
    func_800D771C_shared_board(0xA, teresa, D_8011D354_ChillyWaters[i][0], D_8011D354_ChillyWaters[i][1]);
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

#define MAGMA_MOUNTAIN 11 // its boards[] number (src/boards.cpp)
#define ETERNAL_STAR 13   // its boards[] number (src/boards.cpp)
#define BOWSER_LAND 14    // its boards[] number (src/boards.cpp)
static s32 es_next(s16 space, s16* out);
static s32 sent_next(s16 space, s16* out);
static s32 es_star_distance(s16 from);

typedef struct {
    s8 link;
    s8 idx;
} GuestPlace;

#define FORK_WAYS 4 // the most ways a board's own fork sends a player (Space Land's hub)
static s32 guest_fork_ways(s16 space, GuestPlace* out);
static s32 guest_barred_way(s32 link);

// Where a player goes on from a space, up to NEXT_WAYS: at a board's own fork (guest_fork_ways) the ways its event may
// set but those barred now (guest_barred_way), else where its event sends them (sent_next), else on along each path it
// is on that a walk goes along there, or by the event at that path's end. With barred_too, the barred ways as well, and
// a gate's. A path no walk comes to counts only where no other holds the space (walk_from; a party's start; DK's
// boulder's is most of another's spaces, but not the Star's place on it, 127).
#define NEXT_WAYS (FORK_WAYS + 4)
#define MAX_PATHS 64
static s32 barred_too;
static s16 walk_from[MAX_PATHS]; // where a walk first comes onto each path (guest_paths_entered), as the board is made

static s32 next_add(s16* out, s32 n, s16 space) {
    s32 i;

    for (i = 0; i < n && out[i] != space; i++) {
    }
    if (i == n && n < NEXT_WAYS) {
        out[n++] = space;
    }
    return n;
}

static s32 next_spaces(s16 space, s16* out) {
    GuestPlace way[FORK_WAYS];
    LinkData* link;
    GuestEvent* e;
    s32 ways = guest_fork_ways(space, way);
    s32 n = 0;
    s32 c;
    s32 i;

    for (i = 0; i < ways; i++) {
        if (barred_too || !guest_barred_way(way[i].link)) {
            n = next_add(out, n, MBMasuLinkMasuIdGet(way[i].link, way[i].idx));
        }
    }
    if (n != 0 && !barred_too) {
        return n;
    }
    if (n == 0 && (i = sent_next(space, out)) != 0) {
        return i;
    }
    for (c = 0; c < D_80105212_shared_board * 2 && (c < D_80105212_shared_board || n == 0); c++) {
        link = &D_80105218_shared_board[c % D_80105212_shared_board];
        i = c < D_80105212_shared_board && c < MAX_PATHS ? walk_from[c] : 0;
        while (i < link->chainIndicies && link->spaces[i] != space) {
            i++;
        }
        if (i >= link->chainIndicies) {
            continue;
        }
        if (i + 1 < link->chainIndicies) {
            n = next_add(out, n, link->spaces[i + 1]);
        } else if ((e = guest_event(space, MERGE)) != NULL) {
            n = next_add(out, n, MBMasuLinkMasuIdGet(e->a, e->b));
        } else if ((e = guest_event(space, GATE)) != NULL) {
            n = next_add(out, n, MBMasuLinkMasuIdGet(e->a, 0));
            if (barred_too) {
                n = next_add(out, n, MBMasuLinkMasuIdGet(e->b, 0));
            }
        } else if ((e = guest_event(space, SPLIT)) != NULL) {
            n = next_add(out, n, MBMasuLinkMasuIdGet(e->a, 0));
            n = next_add(out, n, MBMasuLinkMasuIdGet(e->b, 0));
        } else if (n == 0 && guest_read == ETERNAL_STAR) { // its warps and Bowser: its forks are above
            n = es_next(space, out);
        }
    }
    return n;
}

static s32 distance_open(s16 from, s16 to) {
    s16 next[NEXT_WAYS];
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

// The same by the ways open now; where none of them leads there, through those barred too (a toll's, a shut door's),
// longer than any open one (BARRED_FAR more).
#define BARRED_FAR 0x1000
static s32 distance(s16 from, s16 to) {
    s32 d = distance_open(from, to);

    if (d == FAR) {
        barred_too = 1;
        d = distance_open(from, to);
        barred_too = 0;
        if (d != FAR) {
            d += BARRED_FAR;
        }
    }
    return d;
}

// The computer's choice at a fork: the one its event gives (fork_pick, guest_choose_cpu) or MP1's own rule for the fork
// (mp1_fork_pick), else the right path when it
// is the shorter way to the star (on Eternal Star, to the nearest of its Stars not won yet).
static s32 fork_pick = -1;
static s16 fork_left;
static s16 fork_right;
static s16 fork_left_at;
static s16 fork_right_at;

// That pick, for the Bowser Bomb's Bowser (bowser_bomb.c's MBComTreeExec, which takes any other fork at random).
s32 combined_fork_pick(void) {
    return fork_pick;
}

static s32 GuestForkRightIsShorter(void) {
    if (fork_pick >= 0) {
        return fork_pick;
    }
    s16 star = mb1ev_StarMasu[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]];

    if (guest_read == ETERNAL_STAR) {
        return es_star_distance(MBMasuLinkMasuIdGet(fork_right, fork_right_at)) <
               es_star_distance(MBMasuLinkMasuIdGet(fork_left, fork_left_at));
    }
    return distance(MBMasuLinkMasuIdGet(fork_right, fork_right_at), star) <
           distance(MBMasuLinkMasuIdGet(fork_left, fork_left_at), star);
}

// MBComTreeExec's nodes: the chance it is followed by difficulty (7 bits each, easy first), and its answer (bit 28).
#define CHANCES ((70 << 0) | (85 << 7) | (95 << 14) | (100 << 21))
#define CERTAIN ((100 << 0) | (100 << 7) | (100 << 14) | (100 << 21))
static DecisionTreeNonLeafNode fork_tree[2];
static DecisionTreeNonLeafNode* fork_trees[4];
static s16 fork_masu[4][3];
static BranchLink fork_links[4][2];

static s32 mp1_fork_pick(s16 left, s16 right);

// The current player's choice of two paths (each from a space of it: its index), as MP3's forks ask it, walking on
// backward after the left when rev's bit 0 is set, the right when its bit 1 is (a Reverse Mushroom's walk's,
// guest_reverse_walk); returns the path taken, which is the player's next too.
static s32 guest_choose_way(s16 left, s16 left_at, s16 right, s16 right_at, s32 rev) {
    s32 given = fork_pick;
    s32 chances;
    s32 row;

    if (given < 0 && !rev) {
        fork_pick = mp1_fork_pick(left, right);
    }
    chances = fork_pick >= 0 ? CERTAIN : CHANCES;
    fork_left = left;
    fork_right = right;
    fork_left_at = left_at;
    fork_right_at = right_at;
    fork_tree[0].type = 6;
    fork_tree[0].node_data1.func = GuestForkRightIsShorter;
    fork_tree[0].node_data2.data = chances | (1 << 28);
    fork_tree[1].type = 0;
    fork_tree[1].node_data1.data = 0;
    fork_tree[1].node_data2.data = chances;
    // One choice, in every row MB1Ev_BranchMain may pick (it skips a row holding the space the player came from).
    for (row = 0; row < 4; row++) {
        fork_masu[row][0] = MBMasuLinkMasuIdGet(left, left_at);
        fork_masu[row][1] = MBMasuLinkMasuIdGet(right, right_at);
        fork_masu[row][2] = -1;
        fork_links[row][0].link = left;
        fork_links[row][0].idx = left_at;
        fork_links[row][0].rev = rev & 1;
        fork_links[row][1].link = right;
        fork_links[row][1].idx = right_at;
        fork_links[row][1].rev = (rev >> 1) & 1;
        fork_trees[row] = fork_tree;
    }
    MB1Ev_BranchMain(fork_masu, fork_links, fork_trees);
    fork_pick = given;
    return GwPlayer[GwSystem.current_player_index].nlink;
}

static s32 guest_choose_at(s16 left, s16 left_at, s16 right, s16 right_at) {
    return guest_choose_way(left, left_at, right, right_at, 0);
}

// The same, each path from its first space.
static s32 guest_choose(s16 left, s16 right) {
    return guest_choose_at(left, 0, right, 0);
}

// The same, a computer taking the path its event's own rule picks (0 the left, 1 the right), with no chance of its own.
static s32 guest_choose_cpu(s16 left, s16 right, s32 pick) {
    s32 ret;

    fork_pick = pick;
    ret = guest_choose(left, right);
    fork_pick = -1;
    return ret;
}

static void GuestFork(void) {
    GuestEvent* fork = guest_event(MBMasuCurGet(), SPLIT);

    combined_board_trace(2, MBMasuCurGet(), fork != NULL ? fork->a : -1, fork != NULL ? fork->b : -1);
    if (fork != NULL) {
        guest_choose(fork->a, fork->b);
    }
    omDelPrcObj(NULL);
}

// An MP1 Mushroom space, MP3's way: MP3's Mushroom or Poison Mushroom item, one or the other at even
// odds as MP1's two chests are, handed over as Toad hands an item space's (shared board's func_800F76A4, its item
// list D_80105630 ended at one). What it says there, 0x3C0D, is "You got a <name>, a very rare item!", with names for
// MP3's four rare items alone: guest_line gives it mushroom_line instead, that line's start with the mushroom named and
// coloured as MP3's lines have it (0x3A06). A full hand gets MP3's item space's "no room" message. MP3 counted the
// landing for the ? space star, as a ? space; it is not one, so the count is taken back.
extern s32 D_80105630_shared_board[3];
void func_800F76A4_shared_board(s32 arg0);
void MBDlgResultWinExec(s32 arg0);
static void mp1_mushroom_event(s32 p); // MP1's own, without items
static const char* mushroom_line; // what 0x3C0D says while a Mushroom space hands its item over, else NULL

static void guest_mushroom(void) {
    s32 p = GwSystem.current_player_index;
    s32 item;

    if (GwPlayer[p].stats.prize.hatenaPrize > 0) {
        GwPlayer[p].stats.prize.hatenaPrize--;
    }
    if (guest_items_off()) {
        mp1_mushroom_event(p);
        return;
    }
    item = MBRand(2.0f) == 0 ? ITEM_MUSHROOM : ITEM_POISON_MUSHROOM;
    combined_board_trace(26, MBMasuCurGet(), p, MBItemFindEmpty(p) == -1 ? -1 : item);
    if (MBItemFindEmpty(p) == -1) {
        MBDlgResultWinExec(0x3C00);
        return;
    }
    D_80105630_shared_board[0] = item;
    D_80105630_shared_board[1] = -1;
    mushroom_line = item == ITEM_MUSHROOM ? "\x0BYou\x10" "got\x10" "a\x10" "\x05\x0FMushroom\x16\x19\xC2\x19\xFF"
                                          : "\x0BYou\x10" "got\x10" "a\x10" "\x03\x0FPoison\x10Mushroom\x16\x19\xC2\x19\xFF";
    func_800F76A4_shared_board(1);
    mushroom_line = NULL;
}

// An MP1 Chance Time or Bowser space: MP1's own Chance Time or Bowser space scene (its overlay 0x01 or 0x46), played
// in MP1 as its minigames are (mp3-patches/chance_time.c), not MP3's. MP1's Bowser space is all of MP1's: his
// roulette of coins, a Star, Bowser's Chance Time, and his minigame, whose losers pay him. Traced (27: the space, the
// player, its MP1 kind << 12 | what the scene returned, 0 if MP1 was not there and nothing happened). MP3 counted it
// for the ? space star, as a ? space; it is not one, so the count is taken back and goes to its own kind's, MP3's !
// or Bowser spaces, which the results screen shows.
s32 combined_mp1_play(s32 overlay, s32 player);
#define MP1_SCENE_CHANCE_TIME 0x01
#define MP1_SCENE_BOWSER_SPACE 0x46
#define MP1_SCENE_BOO 0x65
#define MP1_SCENE_KOOPA 0x60
#define MP1_SCENE_BOWSER 0x45

static void guest_mp1_space(s32 kind) {
    s32 p = GwSystem.current_player_index;
    s32 played;

    if (GwPlayer[p].stats.prize.hatenaPrize > 0) {
        GwPlayer[p].stats.prize.hatenaPrize--;
    }
    if (kind == MP1_CHANCE) {
        GwPlayer[p].stats.prize.eventPrize++;
    } else {
        GwPlayer[p].stats.prize.kupaPrize++;
    }
    played = combined_mp1_play(kind == MP1_CHANCE ? MP1_SCENE_CHANCE_TIME : MP1_SCENE_BOWSER_SPACE, p);
    combined_board_trace(27, MBMasuCurGet(), p, (kind << 12) | played);
}

// An MP1 Mini-Game space without items: MP3's Item space (10C230.c, MBMain) with its minigame alone, one of MP1's
// 1-player ones (roulette.c), which pay coins. No Toad's or Baby Bowser's box, and it plays on the last turn and with a
// full hand too, as there is no item to win. It is an Item space until its lander's panel is coloured, so MP3 counts it
// as one and has a duel there first; then a ? space (MBPlayerMasuColorSet), which brings MBMain here, and an Item space
// again. The board, back from the minigame, pays the coins and ends the turn (mbGameMode 0x11, items.c's
// MBItemFindEmpty). A computer's, where the party skips theirs, is won by MP3's chances for its Item minigame (by its
// level), for what most of MP1's pay. Traced (135: the space, the player, 0 played, 1 a computer's lost, 2 won).
#define MINI_GAME_COINS 10
extern u16 D_80101C24_shared_board[]; // the chances, of 100
Process* func_800E0F84_shared_board(void); // the Item minigames' roulette
extern s16 D_80105664_shared_board;
extern s16 D_80105666_shared_board;
extern s16 D_800D1380_main;
static s32 duel_over; // MBMain asks for a duel after a ? space; a Mini-Game space had its own before

static void guest_mini_game(void) {
    s32 cur = GwSystem.current_player_index;
    s32 won;
    s32 i;

    MBMasuGet(MBMasuCurGet())->space_type = SPACE_ITEM;
    mbItemBtnF = 0;
    HuPrcSleep(8);
    if (MBPlayerComCheck(-1) != 0 && GwSystem.show_com_minigames != 0) {
        WipeCreateOut(6, 0x10);
        HuPrcSleep(0x16);
        WipeCreateIn(6, 0x10);
        HuPrcSleep(0x11);
        won = MBRand(100.0f) < D_80101C24_shared_board[GwPlayer[cur].cpu_difficulty];
        combined_board_trace(135, MBMasuCurGet(), cur, 1 + won);
        if (won) {
            MBCoinChangeCreate(cur, MINI_GAME_COINS);
            MBCoinTakeCreate(cur, MINI_GAME_COINS);
            HuPrcSleep(0x1E);
        } else {
            // MP3's own (0x3C32), which names an Item Mini-Game, with coins instead.
            MBDlgResultWinExec((s32)"\x0BLook\x10" "who\x10" "didn\\t\x10" "get\x10" "any\x10" "coins\n"
                                    "in\x10" "a\x10" "Mini=Game\xC2\x19\xFF");
        }
        duel_over = 1;
        return;
    }
    combined_board_trace(135, MBMasuCurGet(), cur, 0);
    func_800F7108_shared_board();
    for (i = 0; i < 4; i++) {
        GwPlayer[i].group = i != cur;
    }
    HuPrcChildLink(HuPrcCurrentGet(), func_800E0F84_shared_board());
    HuPrcChildWait();
    mbGameMode = 0x11;
    D_80105664_shared_board = 2;
    D_80105666_shared_board = 1;
    D_800D1380_main = 6;
    HuPrcSleep(-1); // the board goes
}

// Whether the party has a duel on any turn, where a player lands on another's space (party setup's Same-Space Duels).
static s32 same_space_duels(void);

// The players on the space the one whose turn it is stands on, a bit each, for a duel in the last five turns, or on any
// where the party has it so: MP3's (10C230.c), but for none after a Mini-Game space without items.
RECOMP_PATCH s32 MBKettouPlayerBitGet(s32 vibrate) {
    s32 cur = MBPlayerGet(CUR_PLAYER)->turn;
    s32 at;
    s32 bits = 0;
    s32 i;

    if (duel_over) {
        duel_over = 0;
        return 0;
    }
    if (GwSystem.total_turns - GwSystem.current_turn >= 5 && !same_space_duels()) {
        return 0;
    }
    at = MBMasuLinkMasuIdGet(MBPlayerGet(CUR_PLAYER)->clink, MBPlayerGet(CUR_PLAYER)->cidx);
    for (i = 0; i < 4; i++) {
        if (i != cur && at == MBMasuLinkMasuIdGet(MBPlayerGet(i)->clink, MBPlayerGet(i)->cidx)) {
            bits |= 1 << i;
            if (vibrate != 0) {
                MBPlayerVibrate(i, 3);
            }
        }
    }
    return bits;
}

// A ? space: the guest's own happening where it is ported (its setup sets it), else nothing. An MP1 Mushroom, Chance
// Time or Bowser space is one too, for its own, and a Mini-Game space without items as it is landed on.
static void (*guest_happening)(void);
static s32 happening_over; // an MP1 ? space's event is done, so its lander's panel takes its colour (MBPlayerMasuColorSet)

// MP1 plays a ? space's event before it colours the lander's panel and pays them, and then goes by the space they stand
// on (its 0x80057B88): moved to a blue space, as by DK's boulder, Luigi's steam and Eternal Star's warp, they get its
// coins and its blue (#764). MP2 and MP3 go by the space landed on. Traced (127: the space landed on, the space after,
// its type).
static void mp1_happening_end(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* player = MBPlayerGet(cur);
    s32 at = MBMasuLinkMasuIdGet(player->clink, player->cidx);
    s32 type = MBMasuGet(at)->space_type;
    s32 coins;

    combined_board_trace(127, MBMasuCurGet(), at, type);
    if (at != MBMasuCurGet()) {
        HuPrcSleep(30);
    }
    happening_over = 1;
    MBPlayerMasuColorSet(-1, type);
    happening_over = 0;
    MBStatusColorSet(cur, player->color);
    if (at != MBMasuCurGet() && guest_mark(at) == 0 && (type == SPACE_BLUE || type == SPACE_RED)) {
        coins = GWBoardFlagCheck(2) != 0 ? 6 : 3; // the last five turns'
        if (type == SPACE_RED) {
            coins = -coins;
        }
        MBCoinChangeCreate(cur, coins);
        MBCoinTakeCreate(cur, coins);
        HuPrcSleep(30);
    }
}

static void GuestHappening(void) {
    s32 mark = guest_mark(MBMasuCurGet());

    combined_board_trace(16, MBMasuCurGet(), GwSystem.current_player_index, guest_happening != NULL);
    if (mark == MP1_MUSHROOM) {
        guest_mushroom();
        return;
    }
    if (mark == MP1_MINI_GAME) {
        guest_mini_game();
        return;
    }
    if (mark != 0) {
        guest_mp1_space(mark);
        return;
    }
    if (guest_happening != NULL) {
        guest_happening();
        if (guest_board() != NULL && guest_board()->game == GAME_MP1) {
            mp1_happening_end();
        }
    }
}

// The colour of a player's panel by the space landed on (1 blue, 2 red, 4 green), which picks the sides of the round's
// minigame. MP3's (1006F0.c), and on an MP1 board MP1's (its SetPlayerLandedSpaceType, 4D770.c): a Bowser space is red
// and a Mini-Game, Mushroom or Chance Time one blue, where MP3's is green for the ? and Item spaces they are here.
// An MP1 board's own ? space gives none until its event is over (mp1_happening_end). MBMain asks for the colour just
// before it goes by the space's type, so a Mini-Game space without items is made a ? space here (guest_mini_game).
RECOMP_PATCH void MBPlayerMasuColorSet(s16 playerNo, s16 spaceType) {
    GW_PLAYER* player = MBPlayerGet(playerNo);
    GuestBoard* g = guest_board();
    s32 mark;

    if (g != NULL && g->game == GAME_MP1) {
        mark = guest_mark(MBMasuLinkMasuIdGet(player->clink, player->cidx));
        if (mark == MP1_BOWSER) {
            player->color = 2;
            return;
        }
        if (mark == MP1_MINI_GAME && spaceType == SPACE_ITEM && playerNo == CUR_PLAYER) {
            MBMasuGet(MBMasuCurGet())->space_type = SPACE_HAPPENING;
        }
        if (mark != 0 || spaceType == SPACE_ITEM) {
            player->color = 1;
            return;
        }
        if (spaceType == SPACE_HAPPENING && guest_happening != NULL && !happening_over) {
            player->color = 0;
            return;
        }
    }
    switch (spaceType) {
        case SPACE_BLUE:
            player->color = 1;
            break;
        case SPACE_RED:
        case SPACE_BOWSER:
            player->color = 2;
            break;
        case SPACE_NONE:
        case SPACE_HAPPENING:
        case SPACE_CHANCE_TIME:
        case SPACE_ITEM:
        case SPACE_BANK:
        case SPACE_BATTLE:
        case SPACE_GAME_GUY:
            player->color = 4;
            break;
        default:
            player->color = 0;
            break;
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

// fn with the current space (cur) as a host pair's space and stand as its stand: the pair `first` of Chilly's two
// (pairs[i] = { space, stand }), or the other where that one's numbers meet the guest's. Pirate Land's shop is passed on
// its space 115, the first shop pair's stand (0x73), so it takes the second; a guest's numbers meeting both would play
// no event rather than a wrong one.
static void host_event(const s16 pairs[2][2], s32 first, s16 stand, void (*fn)(void)) {
    s16 cur = MBMasuCurGet();
    s16 host_masu = 0, host_stand = 0;
    s32 k;

    for (k = 0; k < 2; k++) {
        host_masu = pairs[(first + k) & 1][0];
        host_stand = pairs[(first + k) & 1][1];
        if (cur != host_stand && stand != host_masu && cur != stand) break;
    }
    if (k == 2) {
        combined_board_trace(6, cur, host_masu, stand);
        return;
    }
    masu_swap(host_masu, cur);
    masu_swap(host_stand, stand);
    borrowed[0][0] = host_masu;
    borrowed[0][1] = cur;
    borrowed[1][0] = host_stand;
    borrowed[1][1] = stand;
    borrowed_count = 2;
    MBMasuCurSet(host_masu);
    fn();
    MBMasuCurSet(cur);
    borrowed_count = 0;
    masu_swap(host_stand, stand);
    masu_swap(host_masu, cur);
}

// Which of Chilly's events plays on a guest board, so that on an MP2 board it says MP2's lines (guest_line, below).
static s32 boo_lines_on;
static s32 star_lines_on;
static s32 bank_lines_on;
static s32 shop_lines_on;

// The options Quick Bank, Quick Shop, Quick Boo, Quick Game Guy and Quick Doors (MP3's patches/skips.c): whether the
// bank passed is paid with no event, whether the shop reached is walked past, whether a message's box is left out, and
// the shorter words a message gets (itself where it has none). MP3 hooks its own boards' events and the three functions
// that open a box; the ones replaced here ask themselves.
s32 quick_bank(void);
s32 quick_shop(void);
s32 quick_message(s32 message);
s32 quick_words(s32 message);

// Chilly's bank event's own (MB1Ev_BankMasu's) helpers and data.
extern DecisionTreeNonLeafNode D_8011E058_ChillyWaters; // the Koopa Kard's yes/no
extern const char D_8011F8D4_ChillyWaters[];            // "%d"
void func_80112FA8_ChillyWaters(void);                  // the Koopa Kard: the bank's coins to the player
void func_800EC6A8_shared_board(void);
void MB1_BankCoinHide(void);
s32 MB1Ev_YesNoChoiceGet(DecisionTreeNonLeafNode* arg0, s32 arg1);
void MB1_MapScroll(void);

// The Koopa Bank on an MP2 board: MB1Ev_BankMasu's port without its two models. MP3's grows its shell house (0x32)
// with a Koopa carrying the coins (0x35) at the bank and shrinks it away after; MP2 draws no figure at its bank, its
// Koopa speaks with his portrait only, so here the camera goes to the board's own bank and he speaks. The rules, the
// Koopa Kard and the lines are MB1Ev_BankMasu's (MP2's text through guest_line).
static void mp2_bank_event(void) {
    s32 cur = GwSystem.current_player_index;
    s32 passing = func_800DCD9C_shared_board(cur) > 0;
    s16 masu = MBMasuCurGet();
    s32 useItem = 0;
    char sp20[16];
    char sp30[16];
    s32 ret;
    s32 idx;
    s16 coin;

    if (!passing) {
        MBPlayerVibrate(-1, 3);
    }
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, masu == 0x37 ? 0x71 : 0x6F);
    HuPrcSleep(8);
    if (passing) {
        func_800DBEC0_shared_board(cur);
    }
    HuPrcSleep(20);

    if (MBItemFind(-1, 0xF) != -1) {
        for (;;) {
            MBDlgWinInsertCreate(-1, 0x3A1D, 0, 0, 0, 0, 0);
            ret = MB1Ev_YesNoChoiceGet(&D_8011E058_ChillyWaters, 0);
            MBDlgWinClose();
            MBDlgWinKill();
            if (ret != 2) {
                break;
            }
            MB1_MapScroll();
        }
        useItem = ret == 0;
    }
    HuAudFXPlay(0x259); // the Koopa's voice (MP2's 0xE6, HuAudFXPlay)

    if (useItem) {
        sprintf(sp20, D_8011F8D4_ChillyWaters, GwSystem.bank_coins);
        if (GwSystem.bank_coins != 0) {
            MBDlgWinInsertCreate(2, 0x3A1E, (s32)sp20, 0, 0, 0, 0);
        } else {
            MBDlgWinInsertCreate(2, 0x3A1F, 0, 0, 0, 0, 0);
        }
        func_800EC9DC_shared_board();
        MBDlgWinClose();
        MBDlgWinKill();
        if (GwSystem.bank_coins != 0) {
            mbItemBtnF = 0;
            func_80112FA8_ChillyWaters();
            mbItemBtnF = 1;
        } else {
            MBDlgWinInsertCreate(2, 0x3A21, 0, 0, 0, 0, 0);
            func_800EC9DC_shared_board();
            MBDlgWinClose();
            MBDlgWinKill();
            idx = MBItemFind(-1, 0xF);
            GwPlayer[cur].itemNo[idx] = -1;
            MBItemRemoveEmpty(cur);
            MBStatusItemIconSprReinit(cur);
        }
        if (passing) {
            func_800DB884_shared_board(cur);
        }
    } else if (passing) {
        coin = GwPlayer[cur].coin;
        if ((coin != 0) & (coin < 5)) {
            sprintf(sp20, D_8011F8D4_ChillyWaters, coin);
            sprintf(sp30, D_8011F8D4_ChillyWaters, GwSystem.bank_coins + coin);
            MBDlgWinInsertCreate(2, 0x1201, (s32)sp20, (s32)sp30, 0, 0, 0);
            MBDlgWinClose();
            GwSystem.bank_coins += coin;
            MB1_BankCoinHide();
            MBCoinChangeCreate(cur, -coin);
            MBCoinTakeCreate(cur, -coin);
            HuPrcSleep(30);
            func_800EC6A8_shared_board();
        } else if (coin == 0) {
            sprintf(sp20, D_8011F8D4_ChillyWaters, GwSystem.bank_coins);
            MBDlgWinInsertCreate(2, 0x1202, (s32)sp20, 0, 0, 0, 0);
        } else {
            sprintf(sp20, D_8011F8D4_ChillyWaters, GwSystem.bank_coins + 5);
            MBDlgWinInsertCreate(2, 0x1200, (s32)sp20, 0, 0, 0, 0);
            MBDlgWinClose();
            GwSystem.bank_coins += 5;
            MB1_BankCoinHide();
            MBCoinChangeCreate(cur, -5);
            MBCoinTakeCreate(cur, -5);
            HuPrcSleep(30);
            func_800EC6A8_shared_board();
        }
        func_800EC9DC_shared_board();
        MBDlgWinClose();
        MBDlgWinKill();
        func_800DB884_shared_board(cur);
        HuPrcSleep(10);
    } else if (GwSystem.bank_coins != 0) {
        sprintf(sp20, D_8011F8D4_ChillyWaters, GwSystem.bank_coins);
        // MP2's line (0x19) has two pages where MP3's has three: the bonus, then, with the coins paid, "Congratulations!".
        MBDlgWinInsertCreate(2, 0x1203, (s32)sp20, 0, 0, 0, 0);
        MBDlgWinClose();
        MBCoinChangeCreate(cur, GwSystem.bank_coins);
        MBCoinTakeCreate(cur, GwSystem.bank_coins);
        GwSystem.bank_coins = 0;
        MB1_BankCoinHide();
        MBVecForwardSet(&MBPlayerGet(-1)->player_obj->rot);
        MBPlayerMotionSet(-1, 5, 0);
        func_8004ACE0_main(0x274, cur);
        HuPrcSleep(30);
        MBPlayerMotionSet(-1, -1, 2);
        func_800EC6A8_shared_board();
        func_800EC9DC_shared_board();
        MBDlgWinClose();
        MBDlgWinKill();
    } else {
        MBDlgWinExec(2, 0x1204);
    }
    // MB1Ev_BankMasu ends with Chilly's own turn of a reversed walk at its space 0x17 (func_80109EF8): not a guest's.
    combined_board_trace(39, cur, masu, GwSystem.bank_coins);
}

// Chilly's banks: space 0x37 with its bank at 0x71, 0x17 with 0x6F; their coins at D_8011D3A0's, the guest's.
static const s16 chilly_banks[2][2] = { { 0x37, 0x71 }, { 0x17, 0x6F } };

static void GuestBank(void) {
    GuestBoard* g = guest_board();
    s32 i = nearest(MBMasuCurGet(), g->bankMasu, g->banks);

    if (quick_bank()) {
        MB1_BankCoinHide();
        return;
    }
    // An MP2 board's (all guest banks are MP2's) without MP3's shell house and Koopa (mp2_bank_event).
    bank_lines_on = 1;
    host_event(chilly_banks, i, g->bankMasu[i], guest_mp2_board() ? mp2_bank_event : MB1Ev_BankMasu);
    bank_lines_on = 0;
}

// Who keeps the shop (GwSystem.forceShopHost, 0 a roll of MB1Ev_ShopMasu's).
#define SHOP_KOOPA 1
#define SHOP_BABY_BOWSER 2

// The board's own item shop, as MP2 plays its shops (Western Land's func_80109B30): the camera goes to the shop, its
// keeper greets in his voice and speaks with his portrait, and no figure is drawn. MB1Ev_ShopMasu turns to the shop,
// grows its house and keeper there and has him greet only where it finds the player on one of Chilly's two shop
// spaces, by the number on their path: no guest's shop has either number, so the rest of it plays alone (the lines,
// MP2's, the items and the coins), and the turn and the greeting are here. The keeper is rolled here as it rolls him,
// so he who greets is he who speaks. Chilly's shops: space 0x77 with its keeper at 0x73, 0x7C with 0x6E.
static const s16 chilly_shops[2][2] = { { 0x77, 0x73 }, { 0x7C, 0x6E } };

// An MP1 board has no shop of its own, so its item shops are MP3's, without the mushroom house, which hid the board
// behind it (#845): as a player passes one, a blue pad grows out of nothing there and turns its keeper's colour (Toad's
// orange, Baby Bowser's purple), and he spins in on it in a flash of light, as a player comes out of a warp. It is hidden
// while nobody is at the shop (#879), whose space has a chest on it. MB1Ev_ShopMasu would make its house and keeper where
// it finds one of Chilly's shop spaces on the player's path, so it is not to find one, as on MP2's boards: it sells, with
// MP3's lines, and the turn, the pad, the keeper and his greeting are here.
//
// The pad is the floor of MP3's own house (data 0x130157), the octagon its two halves shut over and open from: the file
// is read with the halves left off its root, whose children it names, so nothing is drawn but the floor. Its colour is
// its material's, which is read each time a model that takes an alpha is drawn (func_8001FA68), so it can turn in place.
// The file's own colours light it too, and its orange has no blue in it, so they are all made white.
//
// The keeper stands at MP3's 1.2, which beside the players on an MP1 board is a third taller than Luigi (Toad), and
// Baby Bowser as tall and twice as wide (#571), so he is made at two thirds, which makes both about Mario's height.
#define SHOP_HOUSE_DATA 0x130157
#define SHOP_FLOOR_NAME 2           // the floor's joint, by its name in the file (item-obj4_group)
#define SHOP_PAD_FRAMES 12          // growing and shrinking, as MP3's house takes
#define SHOP_IN_FRAMES 10           // the keeper's spin in and out: a whole turn, as a warp's (ES_SPIN_FRAMES)
#define SHOP_IN_AT 9                // he starts in as the pad has all but grown
#define SHOP_GROW_SOUND 0x114
#define SHOP_SHRINK_SOUND 0x115
#define SHOP_KEEPER_SIZE (1.2f * 2.0f / 3.0f)
#define MAP_MARK_PAD 9 // one of the Board view's marks (D_801007A0) MP3 has and never puts up: its shops are in its pictures

typedef struct {
    u8 model;         // the board models' table's
    u32 motions[2];   // the greeting he is made with, as MB1Ev_ShopMasu has it: how many, and its file
    f32 colour[3];    // his pad's
} ShopKeeper;

static ShopKeeper shop_keepers[2] = {
    { 0x1B, { 1, 0xA0017 }, { 254.0f, 127.0f, 0.0f } },   // Toad
    { 0x39, { 1, 0xA00F0 }, { 176.0f, 0.0f, 200.0f } },   // Baby Bowser
};
static const f32 shop_pad_blue[3] = { 40.0f, 110.0f, 254.0f };
static Object* shop_pad[2];
static s32 shop_pad_on; // MB1Ev_ShopMasu sells for one of these (MB1_ComShopEnterChoice)
static s32 mp1_sound_or(s32 fx, s32 mp3);

// A model's materials, as Hmfload keeps them (HmfData's 0x88, 0x1E of them): the drawing takes the second colour.
typedef struct {
    u8 id;
    u8 ambient[4];
    u8 diffuse[4];
    u8 flags;
    u8 alpha;
} ModelMaterial;

// The next of a model file's parts of this name from at.
static u8* model_part(u8* at, u32 name) {
    while (SPR_RD32(at) != name) {
        s32 size = SPR_RD32(at + 4);

        at += 8 + size + (size & 1);
    }
    return at;
}

static u16 shop_pad_model(s32 arg1) {
    u8* form = DataRead(SHOP_HOUSE_DATA);
    u8* objects = model_part(form + 12, 0x4F424A31); // OBJ1
    u8* colours = model_part(objects, 0x434F4C31);   // COL1: their count (2), then red, green, blue and alpha of each
    u8* root = objects + 12; // its length (2), its kind, its name (2), its children's count (2) and names (2 each), the rest
    s32 names = ((root[5] << 8) | root[6]) * 2;
    s32 rest = 2 + ((root[0] << 8) | root[1]) - 7 - names;
    s32 i;

    root[5] = 0;
    root[6] = 1;
    root[7] = 0;
    root[8] = SHOP_FLOOR_NAME;
    for (i = 0; i < rest; i++) {
        root[9 + i] = root[7 + names + i];
    }
    for (i = 0; i < ((colours[8] << 8) | colours[9]) * 4; i++) {
        colours[10 + i] = 0xFF;
    }
    return Hu3DModelCreate(form, arg1);
}

// The pad at t from blue (0) to its keeper's colour (1), by way of a lighter one, as blue and orange make a brown between
// them; grown is its size, from none, when it is hidden, to its full one (1), and a little past it.
static void shop_pad_set(Object* pad, const f32* colour, f32 t, f32 grown) {
    HmfData* hmf;
    ModelMaterial* material;
    s32 i;
    s32 k;

    if (pad == NULL) {
        return;
    }
    if (grown <= 0.0f) {
        MBModelDispOff(pad);
        return;
    }
    MBModelDispOn(pad);
    HuVecCopyXYZ(&pad->scale, grown, grown, grown);
    hmf = HmfModelData[pad->omObj1->model[0]].hmf;
    material = *(ModelMaterial**)hmf->unk88;
    for (i = 0; i < *(s16*)((u8*)hmf + 0x1E); i++) {
        for (k = 0; k < 3; k++) {
            f32 c = shop_pad_blue[k] + (colour[k] - shop_pad_blue[k]) * t;

            material[i].diffuse[k] = c + (255.0f - c) * 2.4f * t * (1.0f - t);
        }
    }
}

static void mp1_shop_pads(GuestBoard* g) {
    s32 i;

    shop_pad[0] = shop_pad[1] = NULL;
    shop_pad_on = 0;
    if (g->game != GAME_MP1) {
        return;
    }
    for (i = 0; i < g->shops; i++) {
        Object* pad = MBModelFileCreate(SHOP_PAD_DATA, -1, 1.0f, 0.0f, NULL);
        Vec* at = &MBMasuGet(g->shopMasu[i])->coords;
        Vec dir;

        if (pad == NULL) {
            continue;
        }
        HuVecSubtract(&dir, &MBMasuGet(g->addedShopSpace[i])->coords, at);
        MBVecNormalize(&dir);
        HuVecCopy3F(&pad->rot, &dir);
        HuVecCopy3F(&pad->coords, at);
        func_8001FA68_main(pad->omObj1->model[0]);
        func_8001F9E4_main(pad->omObj1->model[0], 255);
        shop_pad_set(pad, shop_pad_blue, 0.0f, 0.0f);
        shop_pad[i] = pad;
        func_800D771C_shared_board(MAP_MARK_PAD, pad, 0, 0); // on the Board view, whose picture has no shop
    }
    combined_board_trace(121, g->shops, shop_pad[0] != NULL, shop_pad[1] != NULL);
}

// The others on a shop's space while it plays. As a player comes to them they step to 7 behind it (MBPlayerPosFixSet, 70
// on an MP1 board), which is toward the shop, as each stands behind its space, 125 to 220 off: the keeper came out
// inside whoever was there, and they stood in the shopper too (#806). They stand clear of both, 11 from the shopper: the
// first two at their sides, a little away from the shop, the third across from it. Places are in the direction to the
// shop and across it.
#define SHOP_ASIDE 11.0f
#define SHOP_ASIDE_FRAMES 8
static const f32 shop_aside[3][2] = { { -0.26f, 0.97f }, { -0.26f, -0.97f }, { -1.0f, 0.0f } };
extern Vec D_80105680_shared_board[]; // where MBPlayerPosFixSet's glide takes each player

static void mp1_shop_aside(s16 space, s16 shop) {
    Vec* at = &MBMasuGet(space)->coords;
    f32 k = SHOP_ASIDE * combined_board_scale();
    Vec dir;
    s32 n = 0;
    s32 p;

    HuVecSubtract(&dir, &MBMasuGet(shop)->coords, at);
    dir.y = 0.0f;
    MBVecNormalize(&dir);
    for (p = 0; p < MB_MAX_PLAYERS; p++) {
        GW_PLAYER* player = MBPlayerGet(p);
        Vec* to = &D_80105680_shared_board[p];
        const f32* place;

        if (p == GwSystem.current_player_index || MBMasuLinkMasuIdGet(player->clink, player->cidx) != space) {
            continue;
        }
        place = shop_aside[n++];
        HuVecCopyXYZ(to, at->x + (dir.x * place[0] - dir.z * place[1]) * k, at->y,
                     at->z + (dir.z * place[0] + dir.x * place[1]) * k);
        MBPlayerPosMoveCreate(&player->player_obj->coords, to, &player->player_obj->coords, SHOP_ASIDE_FRAMES);
    }
    if (n != 0) {
        HuPrcSleep(SHOP_ASIDE_FRAMES + 1);
    }
}

// The keeper at frame k (1 to SHOP_IN_FRAMES) of his spin in, or out: a whole turn as he grows to his size, or shrinks
// away, in a light that swells to the middle of it and is gone at its end, as the next Star's Toad has.
static void shop_keeper_spin(Object* keeper, s16 light, s32 k, s32 in) {
    f32 t = (f32)k / SHOP_IN_FRAMES;
    f32 size = SHOP_KEEPER_SIZE * (in ? t : 1.0f - t);

    MBVecRotateY(&keeper->rot, 360.0f / SHOP_IN_FRAMES);
    HuVecCopyXYZ(&keeper->scale, size, size, size);
    func_8000D018_main(light, 4.0f * t * (1.0f - t) * 24.0f * combined_board_scale());
}

static s16 shop_keeper_light(Object* keeper) {
    s16 light = func_8000CED8_main(0xB0004, 0xAA9);

    func_8000CD00_main(light, 2.0f, 20.0f, 1.0f);
    func_8001C8A8_main(light, 1);
    func_8000CFA4_main(light, keeper->coords.x, keeper->coords.y + 14.0f * combined_board_scale(), keeper->coords.z);
    func_8000D018_main(light, 0.0f);
    return light;
}

// The pad grows, past its size and back as MP3's house does, and its keeper spins in on it.
static Object* shop_keeper_in(Object* pad, const ShopKeeper* who, Vec* at, Vec* dir) {
    Object* keeper = MBModelCreate(who->model, (u32*)who->motions);
    f32 full = sindf(50.0f);
    s16 light;
    s32 k;

    MBModelTempAllocFree(keeper);
    HuVecCopy3F(&keeper->rot, dir);
    HuVecCopy3F(&keeper->coords, at);
    HuVecCopyXYZ(&keeper->scale, 0.0f, 0.0f, 0.0f);
    MBModelDispOff(keeper);
    light = shop_keeper_light(keeper);
    HuAudFXPlay(SHOP_GROW_SOUND);
    for (k = 1; k <= SHOP_IN_AT + SHOP_IN_FRAMES; k++) {
        if (k <= SHOP_PAD_FRAMES) {
            f32 turn = k <= 8 ? k * 11.25f : 90.0f - (k - 8) * 10.0f; // to 90 and back to 50, where it is whole

            shop_pad_set(pad, who->colour, (f32)k / SHOP_PAD_FRAMES, sindf(turn) / full);
        }
        if (k > SHOP_IN_AT) {
            if (k == SHOP_IN_AT + 1) {
                func_800D9A40_shared_board(keeper);
                mp1_sound_or(0x47, 0xB2);
            }
            shop_keeper_spin(keeper, light, k - SHOP_IN_AT, 1);
        }
        HuPrcVSleep();
    }
    func_8000D044_main(light);
    HuVecCopy3F(&keeper->rot, dir);
    return keeper;
}

static void shop_keeper_out(Object* pad, const ShopKeeper* who, Object* keeper) {
    s16 light = shop_keeper_light(keeper);
    s32 k;

    mp1_sound_or(0x47, 0xB2);
    for (k = 1; k <= SHOP_IN_FRAMES; k++) {
        shop_keeper_spin(keeper, light, k, 0);
        HuPrcVSleep();
    }
    func_8000D044_main(light);
    MBModelKill(keeper);
    HuAudFXPlay(SHOP_SHRINK_SOUND);
    for (k = SHOP_PAD_FRAMES - 1; k >= 0; k--) {
        f32 t = (f32)k / SHOP_PAD_FRAMES;

        shop_pad_set(pad, who->colour, t, t * t * (3.0f - 2.0f * t));
        HuPrcVSleep();
    }
}

static void mp1_shop_visit(GuestBoard* g, s32 i) {
    s32 cur = GwSystem.current_player_index;
    UnkDiceRelated* steps = &D_800CDBD0_main[cur];
    s8* left = &steps->rollValue[steps->rollValueIdx];
    s8 left_was;
    const ShopKeeper* who = &shop_keepers[GwSystem.forceShopHost == SHOP_BABY_BOWSER];
    Object* keeper;
    s16 space = MBMasuCurGet();
    Vec* at = &MBMasuGet(g->shopMasu[i])->coords;
    Vec dir;
    s32 k;

    mp1_shop_aside(space, g->shopMasu[i]);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, g->shopMasu[i]);
    HuPrcSleep(8);
    func_800DBEC0_shared_board(cur);
    HuVecSubtract(&dir, &MBMasuGet(space)->coords, at);
    MBVecNormalize(&dir);
    keeper = shop_keeper_in(shop_pad[i], who, at, &dir);
    MBMotionSet(keeper, 0, 0);
    if (GwSystem.forceShopHost == SHOP_BABY_BOWSER) {
        HuAudFXPlay(0x2A0);
    } else { // as MB1Ev_ShopMasu greets: gladly where he can sell
        HuAudFXPlay(GwPlayer[cur].coin >= 5 && MBItemFindEmpty(cur) != -1 &&
                            GwSystem.current_turn != GwSystem.total_turns ? 0x298 : 0x29A);
    }
    while (!MBMotionCheck(keeper)) {
        HuPrcVSleep();
    }
    MBMotionSet(keeper, -1, 2);
    // MB1Ev_ShopMasu ends by putting the steps left back over the player, which is for once the keeper has gone.
    left_was = *left;
    *left = 0;
    shop_pad_on = 1;
    host_event(chilly_shops, i, g->shopMasu[i], MB1Ev_ShopMasu);
    shop_pad_on = 0;
    shop_keeper_out(shop_pad[i], who, keeper);
    *left = left_was;
    func_800DB884_shared_board(cur);
    for (k = 0; k < MB_MAX_PLAYERS; k++) { // back beside the shopper
        if (k != cur && MBMasuLinkMasuIdGet(MBPlayerGet(k)->clink, MBPlayerGet(k)->cidx) == space) {
            MBPlayerPosFixSet(k, SHOP_ASIDE_FRAMES);
        }
    }
    HuPrcSleep(SHOP_ASIDE_FRAMES + 1);
    combined_board_trace(35, g->shopMasu[i], GwSystem.forceShopHost, GwPlayer[cur].coin);
}

static void GuestShop(void) {
    GuestBoard* g = guest_board();
    s32 i = nearest(MBMasuCurGet(), g->shopMasu, g->shops);
    s16 asked = GwSystem.forceShopHost;
    s16 keeper;

    // Asked here too: MB1Ev_ShopMasu's hook takes a keeper chosen beforehand for the Cellular Shopper's.
    if (quick_shop()) {
        return;
    }
    keeper = asked != 0 ? asked : MBRandCheck100(66) ? SHOP_KOOPA : SHOP_BABY_BOWSER;
    if (g->game == GAME_MP1) {
        for (i = 0; i < g->shops - 1 && g->addedShopSpace[i] != MBMasuCurGet(); i++) {
        }
        GwSystem.forceShopHost = keeper;
        mp1_shop_visit(g, i);
        GwSystem.forceShopHost = asked;
        return;
    }
    shop_lines_on = 1;
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, g->shopMasu[i]);
    HuPrcSleep(8);
    HuAudFXPlay(keeper == SHOP_KOOPA ? 0x298 : 0x2A0); // the Koopa's is MP2's 0xE6 on an MP2 board (HuAudFXPlay)
    GwSystem.forceShopHost = keeper;
    host_event(chilly_shops, i, g->shopMasu[i], MB1Ev_ShopMasu);
    GwSystem.forceShopHost = asked;
    shop_lines_on = 0;
    combined_board_trace(35, g->shopMasu[i], keeper, GwPlayer[GwSystem.current_player_index].coin);
}

// The shop's first menu (buy, nothing, the map), as MP3 has it.
static s32 shop_enter_choice(void) {
    s32 cur = GwSystem.current_player_index;
    s32 presses = 0;
    s16 keys[MB_MAX_PLAYERS];
    s32 i;

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        s16* key = &keys[GwPlayer[i].pad];

        if (i != cur) {
            *key = 0;
        } else if (GwPlayer[i].stat & 1) {
            presses = func_8011D1F8_ChillyWaters();
            *key = 0x400;
        } else {
            func_8005FE54_main(mbDlgWinId, 1 << GwPlayer[i].pad);
            *key = -1;
        }
    }
    if (presses != 0) {
        func_8005B63C_main(mbDlgWinId, 2, 2);
        for (i = 0; presses != 0; i++) {
            if (--presses == 0) {
                keys[GwPlayer[cur].pad] = -0x8000;
            }
            func_8005F698_main(keys[0], keys[1], keys[2], keys[3], i == 0 ? func_800EDC40_shared_board() : 5);
        }
    } else {
        func_8005F744_main(keys[0], keys[1], keys[2], keys[3]);
    }
    return func_8005E1D8_main(mbDlgWinId, 0, 1);
}

// The map from a guest board's shop (MP2's and MP1's both) is shown here, and the event never told of it. It takes a
// player whose path has neither of Chilly's shop spaces for one who opened the shop with the Cellular Shopper, on whose
// map it opens a map the item menu left live and pauses the board again for that menu to resume. Walked past, no item
// menu is there: the map closed as it opened, and the board's processes, its camera's among them, stayed paused after
// the shop (issues 420 and 421). The Shopper itself, on any board, still goes that way.
RECOMP_PATCH s32 MB1_ComShopEnterChoice(void) {
    s32 choice = shop_enter_choice();

    while ((shop_lines_on || shop_pad_on) && choice == 2) {
        MBDlgWinClose();
        MBDlgWinKill();
        MB1_MapScroll();
        if (GwSystem.forceShopHost == SHOP_BABY_BOWSER) {
            MBDlgWinCreate(5, 0x3D00);
        } else {
            MBDlgWinCreate(3, 0x3B00);
        }
        choice = shop_enter_choice();
    }
    return choice;
}

static s32 star_fake_line; // the real Toad's "calling me a fake?" due, while a fake is out (HuAudFXPlay, his voice)
static void fake_toad_event(s32 fake);
static void baby_bowser_event(s32 at);
static s32 mp1_star_scene(void);

// The board's exit MP3's star event asks for when a Star is bought, for the next star's show (the board's event 4):
// func_800EDA58_shared_board's 8 in D_80105664_shared_board (func_800FF7C4_shared_board's), and func_800FF7F0's
// D_800D530C_main. The board's watcher (func_800F93A4_shared_board) leaves at the next frame where either is set.
extern u16 D_800D530C_main;
extern s16 D_80105664_shared_board;

// Where MP1 puts Koopa and Bowser on each board (mp1_figures), and where a player who meets one turns to; -1 none.
static const s16 mp1_koopa_at[15] = { -1, -1, 0x5D, 0x3A, 0x37, -1, 0x3D, -1, -1, -1, 0x46, 0x39, 0, -1, -1 };
static const s16 mp1_bowser_at[15] = { -1, -1, 0x70, 0x43, -1, -1, -1, -1, -1, -1, 0x48, -1, -1, -1, -1 };

// Whether this is an MP1 board whose Star stays where it was bought: Peach's Birthday Cake's and Mario's Rainbow
// Castle's one place, and Yoshi's Tropical Island's, which moves only with the swap (MB1Ev_StarNextPos). MP1 shows
// where the next Star is on none of them, and MP3's show would only point at the same place again. Eternal Star's
// keepers have their own event.
static s32 mp1_star_stays(void) {
    GuestBoard* g = guest_board();

    return g != NULL && g->game == GAME_MP1 && (g->stars == 1 || guest_read == YOSHI_ISLAND);
}

// An MP1 board whose Star goes round its places: DK's, Wario's, Luigi's and Magma Mountain.
static s32 mp1_star_travels(GuestBoard* g) {
    return g != NULL && g->game == GAME_MP1 && !mp1_star_stays() && guest_read != ETERNAL_STAR;
}

// Whether the board stays closed after Toad's scene where it gave a Star: the board's exit to the show of where the
// next one is follows at once, as in MP1, which goes from Toad to that show (guest_scene_play).
s32 mp1_star_moves_on(void) {
    return !mp1_star_stays();
}

// The current player turned to the figure at a space over 8 frames, as MP1's boards do asking for a scene (their
// 8004D2A4), while the board closes. guest_scene_play stops the walk's motion first.
static void mp1_face(s16 space) {
    if (GwSystem.current_player_index < 4 && space >= 0) {
        func_800ED20C_shared_board(-1, 8, space);
    }
}

// The Star's Toad: MP1's own scene on an MP1 board (mp1_star_scene); else Chilly's (MB1Ev_StarMasu), at the guest's
// Toad; MP2's fake one's own (Multiplying Toads); MP2's Baby Bowser's at his place (baby_bowser_event). A Star bought
// where it stays (mp1_star_stays) drops the board's exit to MP3's next-star show that both ask for, so the walk goes on
// at once, as in MP1. The background's banks are held meanwhile (star_event).
static void star_event(void) {
    s32 fake = fake_toad_place();
    s32 cur = GwSystem.current_player_index;
    s32 stars = GwPlayer[cur].star;

    if (fake >= 0 && MBMasuCurGet() == mb1ev_StarMasu[fake] &&
        fake != GwSystem.star_spawn_indices[GwSystem.current_star_spawn]) {
        fake_toad_event(fake);
        return;
    }
    if (baby_bowser != NULL && baby_bowser_place() >= 0 && MBMasuCurGet() == mb1ev_StarMasu[baby_bowser_place()]) {
        baby_bowser_event(baby_bowser_place());
        return;
    }
    if (!mp1_star_scene()) {
        star_fake_line = fake >= 0;
        star_lines_on = 1;
        MB1Ev_StarMasu();
        star_lines_on = 0;
        star_fake_line = 0;
    }
    if (GwPlayer[cur].star > stars && mp1_star_stays()) {
        D_800D530C_main = 0;
        D_80105664_shared_board = -1;
    }
}

// MP2's walk holds the banks while a Star's Toad or Baby Bowser is passed (its 80065C7C to 80065EEC, and 80065F2C to
// 80066194), up to where his place moves on (its 80064DA8).
static void GuestStar(void) {
    combined_banks_hold(1);
    star_event();
    combined_banks_hold(0);
}

static s32 hl_boo(void);

static void mp2_boo_event(Object* boo, s16 place);

// Boo's event at the guest's Boo nearest the player (mp2_boo_event, below), with MP2's lines.
static void GuestBoo(void) {
    GuestBoard* g = guest_board();
    s32 i = nearest(MBMasuCurGet(), g->booMasu, g->boos);
    Object* boo = i == 1 && guest_boo2 != NULL ? guest_boo2 : D_8011FB0C_ChillyWaters[0];

    if (hl_boo()) {
        return; // Horror Land's Boo isn't here at this time
    }
    boo_lines_on = 1;
    mp2_boo_event(boo, g->booMasu[i]);
    boo_lines_on = 0;
}

// MP1's Boo, at an MP1 board's Boo place, as a player passes: MP1's own Boo scene (its overlay 0x65, which its boards'
// Boo events go to), played in MP1 (mp3-patches/chance_time.c): Boo's own offer, to steal coins from a rival or, for 50
// coins, a Star, MP1's way. Its See Map, on his offer or on whom to steal from, shows MP3's map and he asks again from
// the same window, as MP1's boards do. combined_mp1_play_passes's value, 0 if it was not played (no MP1).
#define MP1_BOO_MAP 0x1000 // combined_mp1_scene's: he was asked for the map, the low byte the window
s32 combined_mp1_play_passes(s32 overlay, s32 player, s32 passes);
void scene_map(void);

static s32 mp1_boo_scene(s32 player) {
    s32 again = 0;
    s32 played;

    while (1) {
        played = combined_mp1_play_passes(MP1_SCENE_BOO, player, again);
        if (!(played & MP1_BOO_MAP)) {
            return played;
        }
        again = played & 0xFF;
        scene_map();
    }
}

// That scene as a player passes. Traced (46: the space, the player, what the scene returned, 0 if MP1 was not there and
// nothing happened).
static void GuestMp1Boo(void) {
    GuestBoard* g = guest_board();
    s32 p = GwSystem.current_player_index;

    mp1_face(g->booMasu[nearest(MBMasuCurGet(), g->booMasu, g->boos)]);
    combined_board_trace(46, MBMasuCurGet(), p, mp1_boo_scene(p));
}

// The Boo Bell on an MP1 board with a Boo (MBItemHookSet's item 0, guest_object_setup): MP1's own Boo scene, as at its
// places, for the player who rang it. Traced (49: the space, the player, what the scene returned).
static void GuestMp1BooBell(void) {
    s32 p = GwSystem.current_player_index;

    combined_board_trace(49, MBMasuCurGet(), p, mp1_boo_scene(p));
}

// MP1's Bowser's visits, as a player passes his place (DK's, its space 130; Peach's, 85 on the lottery's detour; Yoshi's,
// the island's place the star isn't at, YtiPlace; Wario's, his cannon at 94, WbcBowser; Luigi's, its space 96;
// Mario's castle's top while he stands there, which MrcTop plays itself): MP1's own scene of each (its overlay 0x48,
// 0x49, 0x4F, 0x53, 0x54 or 0x57), played in MP1 (mp3-patches/chance_time.c), MP1's way: he takes 10 coins (DK's), 20
// (Peach's, Wario's and Luigi's), 30 (Yoshi's) or 40 (Mario's), all of them where the player has fewer, none where none.
// Nothing where MP1 isn't there. Traced (48: the space, the player, the
// scene << 12 | what it returned).
#define MP1_SCENE_BOWSER_DK 0x48
#define MP1_SCENE_BOWSER_PEACH 0x49
#define MP1_SCENE_BOWSER_YOSHI 0x4F
#define MP1_SCENE_BOWSER_WARIO 0x53
#define MP1_SCENE_BOWSER_LUIGI 0x54
#define MP1_SCENE_TOP_MARIO 0x57 // Mario's castle's top: Bowser's visit or Toad's Star, by the passes (MrcTop)

static s32 mp1_bowser_visit(s32 scene) {
    s32 p = GwSystem.current_player_index;
    s32 played = p < 4 ? combined_mp1_play(scene, p) : 0; // none for the Bowser Bomb's Bowser

    combined_board_trace(48, MBMasuCurGet(), p, (scene << 12) | played);
    return played;
}

static void GuestMp1BowserDk(void) {
    mp1_face(mp1_bowser_at[guest_read]);
    mp1_bowser_visit(MP1_SCENE_BOWSER_DK);
}

static void GuestMp1BowserPeach(void) {
    mp1_face(mp1_bowser_at[guest_read]);
    mp1_bowser_visit(MP1_SCENE_BOWSER_PEACH);
}

static void GuestMp1BowserLuigi(void) {
    mp1_face(mp1_bowser_at[guest_read]);
    mp1_bowser_visit(MP1_SCENE_BOWSER_LUIGI);
}

// ---- MP2's lines on an MP2 board, for what MP3's code plays there with MP2's rules: Boo and the duel.
//
// Boo: its rules are MP3's, which are MP2's (5 coins to steal coins from a rival, 50 to steal a Star, the rival
// pressing ! to pull Boo away), so MP3's event plays it (mp2_boo_event, MB1Ev_Teresa's port), with MP2's lines and Boo's
// portrait, and MP2's Boo model (MB1_TeresaGuideCreate, above).
// The duel: MP3's board starts one as MP2's does, in the last five turns (or any, same_space_duels), when a player stops
// on a space (not a happening one) another is on (10C230.c's MBKettouPlayerBitGet), for coins the player picks; it says
// MP2's lines.
//
// Neither is decompiled where it shows its windows, so the messages are swapped where MP3's board windows take them:
// the four window functions below, FFB10.c's. Each MP3 message with an MP2 counterpart; MP3's others stay, where MP2
// has none (Boo: no rival with coins or Stars, "Here I go", a rival's Boo Repellent, the weird gas; the duel: the tie)
// or shows it its own way (picking the rival, the wager, the winner, which MBKettouExec draws itself). Boo's menu has
// MP2's choices in MP3's order (coins, a Star, decline, the map), so the answer reads the same.
#define BOO_SPEAKER 7 // Boo's portrait: speaker 7 in both games

static const u16 boo_lines[][2] = {
    { 0x6200, 0x6B5 }, // what shall I steal: the menu
    { 0x6201, 0x6B6 }, // the player has no coins
    { 0x6203, 0x6B7 }, // declined
    { 0x6205, 0x6B9 }, // a Star stolen
    { 0x620E, 0x6BA }, // to the rival: Boo has come, press ! to pull him away
    { 0x6210, 0x6BB }, // coins stolen, from few to the most (MP3's five and MP2's five, in the same order)
    { 0x6211, 0x6BC },
    { 0x6212, 0x6BD },
    { 0x6213, 0x6BE },
    { 0x6214, 0x6BF },
};
static const u16 duel_lines[][2] = {
    { 0x4000, 0x20F }, // time for a duel
    { 0x4001, 0x210 }, // the player has no coins: no duel
    { 0x4002, 0x211 }, // the others have none
    { 0x4004, 0x214 }, // here we go
};
// The Star's Toad: MP3's rules are MP2's (a Star for 20 coins). MP3's 0x4805 (an item used this turn) stays: MP2 has
// none. The offer's choices are MP2's in MP3's order (yes, no, the map).
static const u16 star_lines[][2] = {
    { 0x4800, 0x227 }, // a Star for 20 coins?
    { 0x4801, 0x228 }, // not enough coins
    { 0x4802, 0x229 }, // here's your Star
    { 0x4803, 0x22A }, // declined
    { 0x4804, 0x22B }, // no room for another Star
};
// MP1's Toad, his Star's lines in its own game's words (a Star for 20 coins too; its offer's choices yes, no, the map,
// in MP3's order). MP3's 0x4805 stays: MP1 has no items.
static const u16 mp1_star_lines[][2] = {
    { 0x4800, 0x119 }, // a Star for 20 coins?
    { 0x4801, 0x118 }, // not enough coins
    { 0x4802, 0x11B }, // here's your Star
    { 0x4803, 0x11A }, // declined
    { 0x4804, 0x11D }, // no room for another Star
};
// Koopa Bank: MP3's rules are MP2's (5 coins in passing, all of them for landing), its inserts the same (the coins
// put in, the bank's total). MP3's Koopa Kard lines stay: MP2 has no Koopa Kard.
static const u16 bank_lines[][2] = {
    { 0x1200, 0x16 }, // passing: 5 coins in, the bank's total
    { 0x1201, 0x17 }, // passing with fewer: all the player's, the total
    { 0x1202, 0x18 }, // passing with none
    { 0x1203, 0x19 }, // landing: all the bank's coins
    { 0x1204, 0x1A }, // landing on an empty bank
};
// The item shop: MP3's (its shared code, w06's 39AD50.c), whose welcome has MP2's choices in MP3's order (buy, nothing,
// the map). MP3's full-items line (0x3B02) stays: MP2's says one item only, MP3's rules give three. Its lists of items
// and prices (0x3B05 on) stay MP3's, which name the items this party sells, but for those the board can't use
// (combined_shop_menu).
static const u16 shop_lines[][2] = {
    { 0x3B00, 0x1EE }, // welcome: buy, nothing, the map
    { 0x3B01, 0x1EF }, // not enough coins
    { 0x3B03, 0x1F9 }, // closed: the last turn
    { 0x3B04, 0x1F1 }, // nothing bought
};
#define MP3_TOAD_SPEAKER 0x16 // the Star's Toad: MP3's speaker 0x16, MP2's 3
#define MP2_TOAD_SPEAKER 3
#define MP3_TOAD_PORTRAIT 3 // MP3's own Toad (CHAR_TOAD), who stands in for MP1's
#define MP3_SHOP_SPEAKER 3    // the shopkeeper: MP3's speaker 3, MP2's 1
#define MP2_SHOP_SPEAKER 1
static char line_text[256] __attribute__((aligned(8)));
static s32 line_swapped; // the window being made says MP2's line (its speaker gets MP2's portrait)

s32 combined_board_message(s32 id, char* text);
s32 combined_shop_menu(s32 msg); // mp3-patches/items.c's

static s32 table_line(const u16 (*lines)[2], s32 count, s32 msg) {
    s32 i;

    for (i = 0; i < count; i++) {
        if (msg == lines[i][0] && combined_board_message(lines[i][1], line_text)) {
            line_swapped = 1;
            return (s32)line_text;
        }
    }
    return msg;
}

static s32 guest_line(s32 msg) {
    GuestBoard* g = guest_board();

    line_swapped = 0;
    if (msg == 0x3C0D && mushroom_line != NULL) {
        return (s32)mushroom_line;
    }
    if (g != NULL && g->game == GAME_MP1 && star_lines_on) {
        return table_line(mp1_star_lines, ARRAY_COUNT(mp1_star_lines), msg);
    }
    if (g != NULL) {
        msg = combined_shop_menu(msg);
    }
    if (g == NULL || g->game != GAME_MP2) {
        return msg;
    }
    if (boo_lines_on) {
        msg = table_line(boo_lines, ARRAY_COUNT(boo_lines), msg);
    } else if (star_lines_on) {
        msg = table_line(star_lines, ARRAY_COUNT(star_lines), msg);
    } else if (bank_lines_on) {
        msg = table_line(bank_lines, ARRAY_COUNT(bank_lines), msg);
    } else if (shop_lines_on) {
        msg = table_line(shop_lines, ARRAY_COUNT(shop_lines), msg);
    }
    return line_swapped ? msg : table_line(duel_lines, ARRAY_COUNT(duel_lines), msg);
}

// The speaker's MP2 portrait for a window guest_line swapped, and for all of Boo's, Toad's and the shopkeeper's (one
// face throughout); -1, MP3's.
static s32 line_portrait(s16 speaker) {
    GuestBoard* g = guest_board();

    if (star_lines_on && speaker == MP3_TOAD_SPEAKER) {
        speaker = MP2_TOAD_SPEAKER;
    } else if (shop_lines_on && speaker == MP3_SHOP_SPEAKER) {
        speaker = MP2_SHOP_SPEAKER;
    } else if (g == NULL || speaker < 0 || !(line_swapped || (boo_lines_on && speaker == BOO_SPEAKER))) {
        return -1;
    }
    if (g == NULL || g->game != GAME_MP2) {
        return -1;
    }
    return (s32)rom_word(g->rom + MP2_PORTRAITS + speaker * 4);
}

// The speaker MP3's window is made for: on an MP1 board, the Star's Toad is MP3's Toad (CHARACTER_IMAGES' 3), MP1's
// windows having no portraits (decision 34), not the Millennium Star.
static s16 line_speaker(s16 speaker) {
    if (star_lines_on && speaker == MP3_TOAD_SPEAKER && guest_mp1_board()) {
        return MP3_TOAD_PORTRAIT;
    }
    return speaker;
}

// The room a portrait takes at the start of each line: MP3's and MP2's lines for a window with a portrait begin every
// line with four 0x1A (MP2's bank's "<0B><1A><1A><1A><1A>This is Koopa Bank"), and the window (window.c's
// func_80061188_main) puts the portrait over them, its text starting at its edge either way. MP1's lines have none,
// MP1's windows having no portraits, and nor have MP2's few that its own windows show without one, such as the duel's
// "OK! Here we go!" (0x214), which MP3's shows with Goomba's (issue 179). So on a guest board a window that shows a
// portrait (line_speaker's, an MP1 board's speakers' in mp1_say and wl_window, MP2's in guest_line's swapped lines)
// with its game's text (a text, not an id: above 0x80000000, as window.c tells them) gets it here, at the text's
// start, each line's (after 0x0A) and each page's (after 0xFF, past its 0x0B), where a line hasn't it already.
// Without it the portrait covers each line's first letters. A few of MP2's lines have it after a colour or an outline
// (Baby Bowser's "<03><1A><1A><1A><1A><19>here are 5 Coins!", 0x424), which take no room themselves: those have it too,
// and given it twice they started far to the right (issue 516).
#define PORTRAIT_ROOM 4
static char room_text[256 + 64] __attribute__((aligned(8)));

// Whether a line has its portrait's room already: a 0x1A first, past its colours (0x01 to 0x08, and 0x19, their end)
// and its outline's start and end (0x0F, 0x16).
static s32 line_has_room(const u8* c) {
    while ((*c >= 0x01 && *c <= 0x08) || *c == 0x0F || *c == 0x16 || *c == 0x19) {
        c++;
    }
    return *c == 0x1A;
}

static s32 portrait_room(s16 speaker, s32 msg) {
    const u8* in = (const u8*)msg;
    u8* out = (u8*)room_text;
    u32 n = 0;
    s32 line_start = 1;
    s32 i;

    if (speaker == -1 || (u32)msg <= 0x80000000 || guest_board() == NULL) {
        return msg;
    }
    for (; *in != 0 && n < sizeof(room_text) - PORTRAIT_ROOM - 1; in++) {
        if (line_start && *in != 0x0B) {
            if (!line_has_room(in)) {
                for (i = 0; i < PORTRAIT_ROOM; i++) {
                    out[n++] = 0x1A;
                }
            }
            line_start = 0;
        }
        out[n++] = *in;
        line_start |= *in == 0x0A || *in == 0xFF;
    }
    out[n] = 0;
    return (s32)room_text;
}

extern s16 D_80101480_shared_board;
extern s16 D_80101482_shared_board;
s16 MBWinCreate(s16 arg0, s16* arg1, s16 arg2);
void func_800EDC58_shared_board(s32 arg0, s32 arg1);
void func_800EDC74_shared_board(s32 arg0, s32 arg1);
void func_800EE2A4_shared_board(s32 arg0);
void func_800EE2C0_shared_board(s32 arg0);

// FFB10.c's func_800EBEF0_shared_board and func_800EBF48_shared_board (static there).
static void boo_win_wait(s16 win) {
    if (GwSystem.current_player_index == 4 || D_80101482_shared_board != 0) {
        func_800EE2A4_shared_board(win);
        return;
    }
    func_800EDC58_shared_board(win, GwSystem.current_player_index);
}

static void boo_win_choice(s16 win, s32 player) {
    if (GwSystem.current_player_index == 4 || D_80101482_shared_board != 0) {
        func_800EE2C0_shared_board(win);
        return;
    }
    func_800EDC74_shared_board(win, player);
}

RECOMP_PATCH void MBWinInsertOpen(s32 arg0, char* arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5) {
    s16 sp18[2];
    s16 temp_v0;

    arg0 = guest_line(arg0);
    if (arg1 != NULL) {
        func_8006022C_main((u32)arg1, 0);
    }
    if (arg2 != 0) {
        func_8006022C_main(arg2, 1);
    }
    if (arg3 != 0) {
        func_8006022C_main(arg3, 2);
    }
    if (arg4 != 0) {
        func_8006022C_main(arg4, 3);
    }
    if (arg5 != 0) {
        func_8006022C_main(arg5, 4);
    }
    func_80060394_main(1, sp18, arg0);
    temp_v0 = func_80061188_main(-1, 0, 0, sp18[0], sp18[1], 2);
    mbWinId = temp_v0;
    if (D_800CB99C_main == 0) {
        func_8005B63C_main(temp_v0, 0x40, 0x40);
    }
    if (arg1 != NULL) {
        func_8005B6BC_main(temp_v0, (u32)arg1, 0);
    }
    if (arg2 != 0) {
        func_8005B6BC_main(temp_v0, arg2, 1);
    }
    if (arg3 != 0) {
        func_8005B6BC_main(temp_v0, arg3, 2);
    }
    if (arg4 != 0) {
        func_8005B6BC_main(temp_v0, arg4, 3);
    }
    if (arg5 != 0) {
        func_8005B6BC_main(temp_v0, arg5, 4);
    }
    func_8005B43C_main(temp_v0, arg0, -1, -1);
    func_80061388_main(temp_v0);
}

RECOMP_PATCH void MBDlgWinExecY(s16 arg0, s32 arg1, s32 arg2) {
    s16 sp10[2];
    s16 temp_v0;

    if (quick_message(arg1)) {
        return;
    }
    arg1 = portrait_room(line_speaker(arg0), guest_line(quick_words(arg1)));
    func_80060394_main(1, sp10, arg1);
    guest_portrait = line_portrait(arg0);
    temp_v0 = MBWinCreate(line_speaker(arg0), sp10, arg2);
    guest_portrait = -1;
    mbDlgWinId = temp_v0;
    func_8005B43C_main(temp_v0, arg1, -1, -1);
    func_80061388_main(temp_v0);
    boo_win_wait(temp_v0);
    func_80061A5C_main(temp_v0, 0);
    func_8005F364_main(temp_v0);
}

RECOMP_PATCH void MBDlgWinCreate(s32 arg0, s32 arg1) {
    s16 sp10[2];
    s16 temp_v0;

    if (quick_message(arg1)) {
        return;
    }
    arg1 = portrait_room(line_speaker(arg0), guest_line(quick_words(arg1)));
    func_80060394_main(1, sp10, arg1);
    guest_portrait = line_portrait(arg0);
    temp_v0 = MBWinCreate(line_speaker(arg0), sp10, -1);
    guest_portrait = -1;
    mbDlgWinId = temp_v0;
    func_8005B43C_main(temp_v0, arg1, -1, -1);
    func_80061388_main(temp_v0);
}

RECOMP_PATCH void MBDlgWinInsertCreateY(s16 arg0, s32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5, u32 arg6,
                                        s16 arg7) {
    s16 sp10[2];
    s16 temp_v0;

    if (quick_message(arg1)) {
        return;
    }
    arg1 = portrait_room(line_speaker(arg0), guest_line(quick_words(arg1)));
    if (arg2 != 0) {
        func_8006022C_main(arg2, 0);
    }
    if (arg3 != 0) {
        func_8006022C_main(arg3, 1);
    }
    if (arg4 != 0) {
        func_8006022C_main(arg4, 2);
    }
    if (arg5 != 0) {
        func_8006022C_main(arg5, 3);
    }
    if (arg6 != 0) {
        func_8006022C_main(arg6, 4);
    }
    func_80060394_main(1, sp10, arg1);
    if (guest_portrait == -1) { // wl_window's own is set already
        guest_portrait = line_portrait(arg0);
        temp_v0 = MBWinCreate(line_speaker(arg0), sp10, arg7);
        guest_portrait = -1;
    } else {
        temp_v0 = MBWinCreate(line_speaker(arg0), sp10, arg7);
    }
    mbDlgWinId = temp_v0;
    if (arg2 != 0) {
        func_8005B6BC_main(temp_v0, arg2, 0);
    }
    if (arg3 != 0) {
        func_8005B6BC_main(temp_v0, arg3, 1);
    }
    if (arg4 != 0) {
        func_8005B6BC_main(temp_v0, arg4, 2);
    }
    if (arg5 != 0) {
        func_8005B6BC_main(temp_v0, arg5, 3);
    }
    if (arg6 != 0) {
        func_8005B6BC_main(temp_v0, arg6, 4);
    }
    if (D_80101480_shared_board != 0) {
        func_8005E1A8_main(temp_v0, D_80101480_shared_board);
    }
    func_8005B43C_main(temp_v0, arg1, -1, -1);
    func_80061388_main(temp_v0);
    boo_win_choice(temp_v0, GwSystem.current_player_index);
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
static void guest_gate_open(s16 space);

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
            guest_gate_open(MBMasuCurGet());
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

// Whether the guest board has MP3's Boo at its own: an MP2 board's Boos are MP3's, an MP1 board's MP1's own
// (GuestMp1Boo, and the Boo Bell's GuestMp1BooBell).
s32 MBItemNullExec(void);

static s32 guest_mp3_boo(GuestBoard* g) {
    return g->game != GAME_MP1 && g->boos > 0;
}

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
                    list->event_fn = GuestStar;
                    break;
                case BOO:
                    if (g->game == GAME_MP1) {
                        // MP1's own Boo, as a player passes it, as MP3's.
                        list->activation_type = 1;
                        list->execution_type = 1;
                        list->event_fn = GuestMp1Boo;
                        break;
                    }
                    if (!guest_mp3_boo(g)) {
                        continue;
                    }
                    // fallthrough
                case BANK:
                case SHOP:
                    if (e->kind == SHOP && g->shops == 0) {
                        continue; // an MP1 board's, its party's option off
                    }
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

// Hidden blocks are the board's own game's. An MP2 board's are MP2's two, 20 coins and a Star, each on a blue space
// while Bonus is on: MP3's coin and Star blocks, which MP3 hides only then (10C230.c's MBBlockMasuUpdate, under board
// flag 0xF, Bonus), and not its Item block, MP3's own. An MP1 board's is MP1's Event Block (mp1_event_block_land),
// not MP3's; the others have it beside their own where the party's setup turned it on. MBBlockMasuUpdate places a
// block where its space is -1 (none yet) or another block's, and MBMain finds one where a player lands on its space: a block the board hasn't is given a space no board has, each its own, so it is
// never placed and never found.
//
// The blocks MP3 places go on any of the guest's blue spaces. MBMasuBlockTblSet's table is the spaces MP3 keeps them
// off (MBMasuBlockGet counts the blue spaces less those, and picks one of the rest): on an MP2 board its Star places, as
// each of MP2's boards has it (its 80055980's table), on an MP1 board none. With all its blue spaces listed there, a
// board of 31 or fewer would have nowhere left to hide one.
#define NO_COIN_BLOCK 0x7FFD
#define NO_STAR_BLOCK 0x7FFE
#define NO_ITEM_BLOCK 0x7FFF
static s16 guest_blocks[STAR_POSITIONS_TOTAL + 1];

#define TEST_BONUS 0x4000 // GuestBoard's options: a test's Bonus on (COMBINED_BOARD_BONUS): the hidden blocks there
#define TEST_TOADS 0x8000 // and a test's fake Toad (COMBINED_BOARD_TOADS) at the test's start (test_star)
#define TEST_BABY 0x1000  // and on an MP2 board, a test's Baby Bowser (COMBINED_BOARD_BABY) at the test's start (test_star)
#define TEST_NIGHT 0x2000 // and on an MP2 board, a test's night on Horror Land (COMBINED_BOARD_NIGHT), Bowser Land's
                          // parade (COMBINED_BOARD_PARADE) or Space Land's speed traps (COMBINED_BOARD_TRAP);
                          // on Eternal Star, a test's six Stars won already (COMBINED_BOARD_STARS)

static void guest_blocks_set(GuestBoard* g) {
    s32 n = 0;

    while (g->game == GAME_MP2 && n < g->stars && n < STAR_POSITIONS_TOTAL) {
        guest_blocks[n] = g->starMasu[n];
        n++;
    }
    guest_blocks[n] = -1;
    MBMasuBlockTblSet(guest_blocks);
    kakusiMasuItem = NO_ITEM_BLOCK;
    if (g->game == GAME_MP1) {
        kakusiMasuCoin = NO_COIN_BLOCK;
        kakusiMasuStar = NO_STAR_BLOCK;
    }
}

// The items (a bit for each) the board played can't use (mp3-patches/items.c): MP3's own boards all of them; a
// guest board the Koopa Kard without a bank, the Cellular Shopper without a shop, the Skeleton Key without a gate a key
// opens, the Lamps where its Star doesn't move, and the Reverse Mushroom for now (decision 142: the walk it makes is
// still here, guest_reverse_walk). MP2's Bowser Bomb (20, mp3-patches/bowser_bomb.c) goes off on every board, so none
// leaves it out; what hands it out is MP2's alone (its Item minigames, Bowser Land's shop).
#define ITEM_BIT(i) (1u << (i))

void combined_items_setup(void); // mp3-patches/items.c's

u32 combined_item_mask(void) {
    GuestBoard* g = guest_board();
    u32 mask = ITEM_BIT(ITEM_REVERSE_MUSHROOM);
    s32 i;

    if (g == NULL) {
        return 0;
    }
    if (g->banks == 0) {
        mask |= ITEM_BIT(ITEM_KOOPA_KARD);
    }
    if (g->shops == 0) {
        mask |= ITEM_BIT(ITEM_CELLULAR_SHOPPER);
    }
    for (i = 0; i < g->events && g->event[i].kind != GATE; i++) {
    }
    if (i == g->events) {
        mask |= ITEM_BIT(ITEM_SKELETON_KEY);
    }
    if (g->stars <= 1) {
        mask |= ITEM_BIT(ITEM_LUCKY_LAMP) | ITEM_BIT(ITEM_MAGIC_LAMP);
    }
    return mask;
}

// ---- Western Land's own (MP2's overlay 0x3E, its board's): the train, at one of its three stations, and its events,
// MP2's as MP3 code on MP3's rules, their text MP2's own (src/boards.cpp reads it from MP2's ROM). Each station's track
// is a path the engine stands at the start of, facing along it, its car behind. Distances are MP2's as they are: MP2
// places a board's spaces as MP3 does on a guest board, at five times their file's coordinates and the board's scale
// (MP2's 8005485C, MP3's MBMasuCreate; MP1's LoadBoardSpaces at five times, on its boards drawn at 1.0), so an MP2 or
// MP1 board's own events need no unit of their own.
#define WESTERN_LAND 1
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

// A model faced to a yaw in degrees, the way MP1 and MP2 turn theirs (rot.y): an MP3 board object's rot is the way it
// faces (MBVecAngleGet's x and z, 0 along +z, 90 along +x), not angles, so writing rot.y alone turns nothing.
// MBVecRotateY turns +z to (sin, 0, cos) of the yaw.
static void guest_face(Object* o, f32 yaw) {
    o->rot.x = 0.0f;
    o->rot.y = 0.0f;
    o->rot.z = 1.0f;
    MBVecRotateY(&o->rot, yaw);
}

f32 atan2df(f32 y, f32 x);

// The yaw a facing (an MP3 board object's rot, or a way from MBVecDirGet) points along, guest_face's degrees.
static f32 guest_yaw(Vec* dir) {
    return atan2df(dir->x, dir->z); // MBVecRotateY's: +z turned by the yaw is (sin, 0, cos)
}

// A model faced to a place: its rot the way from the model to it (MBVecDirGet(a, b) is from a to b). The other order
// turns it away, its back to the place: a closed model is drawn backwards, a shell made to be seen from the front only
// as scraps (#108).
static void face_to(Object* o, Vec* place) {
    MBVecDirGet(&o->coords, place, &o->rot);
}

static void wl_train_place(void) {
    s32 track = wl_tracks[WL_STOP];
    Vec* at = wl_space(MBMasuLinkMasuIdGet(track, 0));
    Vec* next = wl_space(MBMasuLinkMasuIdGet(track, 1));
    f32 d = HuVecDistance(next, at);
    f32 back = (d > 0.0f) ? 24.0f / d : 0.0f;

    HuVecCopy3F(&wl_engine->coords, at);
    MBVecDirGet(at, next, &wl_engine->rot);
    wl_car->coords.x = at->x - (next->x - at->x) * back;
    wl_car->coords.y = at->y - (next->y - at->y) * back;
    wl_car->coords.z = at->z - (next->z - at->z) * back;
    HuVecCopy3F(&wl_car->rot, &wl_engine->rot);
}

// A computer player's answer as MP2's events give it (their func_80044800 tables): the first of an event's rows whose
// test passes holds an answer and its chance in 100, an easy computer's beside the others', drawn as MP2's
// func_8005694C does, (rand8() * 99 >> 8) < chance; the other answer when the draw fails (0 yes, 1 no).
static s32 mp2_cpu(s32 answer, s32 chance, s32 easy) {
    s32 c = GwPlayer[GwSystem.current_player_index].cpu_difficulty == 0 ? easy : chance;

    return (rand8() * 99 >> 8) < c ? answer : !answer;
}

s32 func_800DCD9C_shared_board(s32 arg0); // the current walk's steps left: 0 or less, landed

// Whether the Star is at one of the places in mask (a bit each, by the guest's own numbers): MP2's computers read it
// from its flags 0x46 on, one a place, all set but the Star's.
static s32 star_at(u32 mask) {
    return mask >> GwSystem.star_spawn_indices[GwSystem.current_star_spawn] & 1;
}

// The current player's steps left, read at a passed space as MP2's computers read its D_80100028 there, and whether
// they are one of those in mask (bit n - 1 for n steps, MP2's test 3).
static s32 steps_left(void) {
    return func_800DCD9C_shared_board(GwSystem.current_player_index);
}

static s32 steps_in(u32 mask) {
    s32 n = steps_left();

    return n >= 1 && n <= 32 && (mask >> (n - 1) & 1);
}

// MP1's computers, in their boards' own events: a draw of 0 to 99; a table's leaf, its answer at its chance in 100 (an
// easy computer's beside the others'), the other answer when the draw fails; the same by the player's place; and the
// place itself, 0 the leader, else how many are ahead by stars, then coins.
static s32 mp1_roll(void) {
    return rand8() * 100 >> 8;
}

static s32 mp1_cpu(s32 answer, s32 chance, s32 easy) {
    s32 c = GwPlayer[GwSystem.current_player_index].cpu_difficulty == 0 ? easy : chance;

    return mp1_roll() < c ? answer : !answer;
}

static s32 mp1_rank(s32 p) {
    s32 me = GwPlayer[p].star * 1000 + GwPlayer[p].coin;
    s32 n = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        n += GwPlayer[i].star * 1000 + GwPlayer[i].coin > me;
    }
    return n;
}

// chances: each place's (0 to 3), the others' then an easy computer's.
static s32 mp1_cpu_by_rank(s32 answer, const u8* chances) {
    s32 r = mp1_rank(GwSystem.current_player_index);

    return mp1_cpu(answer, chances[r * 2], chances[r * 2 + 1]);
}

// The Star's place as MP1's computers number it, 1 for the board's first.
static s32 mp1_star(void) {
    return GwSystem.star_spawn_indices[GwSystem.current_star_spawn] + 1;
}

// MP2's message in a board window, the current player's name its insert (MP2's 0x11), with MP2's speaker's portrait
// (speaker as MP2's code passes it, -1 none), and the answer when it asks (0 yes, 1 no, 2 the map; cpu, a computer
// player's). MP3's window is made for its speaker 0, which only sizes it for a portrait, and shows the guest's
// (func_8005B7B8_main above). On an MP1 board, whose windows have no portraits of MP1's own, speaker is MP3's portrait
// of the same character (CHARACTER_IMAGES: a Whomp's, a Thwomp's), shown as MP3's own.
static void wl_window(s32 speaker, s32 id) {
    GuestBoard* g = guest_board();

    combined_board_message(id, wl_text);
    if (g != NULL && g->game == GAME_MP1) {
        MBDlgWinInsertCreate(speaker, (s32)wl_text, GwPlayer[GwSystem.current_player_index].chr + 0x1C00, 0, 0, 0, 0);
        return;
    }
    guest_portrait = speaker >= 0 && g != NULL ? (s32)rom_word(g->rom + MP2_PORTRAITS + speaker * 4) : -1;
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

void MBStatusHideAll(void); // the players' panels hidden, and shown again
void MBStatusShowAll(void);

static void wl_fade_out(void) {
    WipeCreateOut(0, 16);
    HuPrcSleep(17);
}

static void wl_fade_in(void) {
    WipeCreateIn(0, 16);
    HuPrcSleep(17);
}

// Those, or a guest's own wipe through its picture pic (guest_wipe's), where pic is one (>= 0).
void guest_wipe(s32 pic, s32 out, s32 frames);

// MP2's wipe pictures (its data directory 0, file 20 + its wipe type: chance_time.c's MP2_WIPE), for its boards' events.
#define MP2_WIPE_CIRCLE 21    // type 1
#define MP2_WIPE_WHAT 24      // type 4, a ? space's happening's question mark
#define MP2_WIPE_SHYGUY_HAT 32 // type 12, the Shy Guy's curse's

static void wl_wipe_out(s32 pic) {
    if (pic < 0) {
        wl_fade_out();
    } else {
        guest_wipe(pic, 1, 16);
    }
}

static void wl_wipe_in(s32 pic) {
    if (pic < 0) {
        wl_fade_in();
    } else {
        guest_wipe(pic, 0, 16);
    }
}

// The camera back on the current player, as MP3's own events leave it.
static void wl_camera_back(void) {
    MBCameraFocusModeSet(1);
    MBCameraPos3DSet(&GwPlayer[GwSystem.current_player_index].player_obj->coords);
    HuPrcSleep(5);
}

// The camera eased from one place to another over some frames (focus mode 2), held there: MP2's events glide their
// camera between their places (its 80056B78, and 80053980's speed) where MP3's stripes cut; setting its place once is a cut.
static void wl_pan(Vec* from, Vec* to, s32 frames) {
    Vec at;
    s32 k;

    MBCameraFocusModeSet(2);
    for (k = 1; k <= frames; k++) {
        f32 t = (f32)k / frames;

        t = t * t * (3.0f - 2.0f * t);
        at.x = from->x + (to->x - from->x) * t;
        at.y = from->y + (to->y - from->y) * t;
        at.z = from->z + (to->z - from->z) * t;
        MBCameraFocusStaticPosSet(&at);
        HuPrcVSleep();
    }
}

// The camera eased from a place back onto the current player (wl_pan), following them again.
static void wl_pan_back(Vec* from, s32 frames) {
    Vec to;

    HuVecCopy3F(&to, &GwPlayer[GwSystem.current_player_index].player_obj->coords);
    wl_pan(from, &to, frames);
    wl_camera_back();
}

// The camera's glide between an event's places, MP2's (about half a second in the reporter's N64 clips).
#define WL_PAN 15

// A model's place t (0 to 1) of the way along an arc of some height.
static void wl_arc_at(Object* o, const Vec* from, const Vec* to, f32 t, f32 height) {
    o->coords.x = from->x + (to->x - from->x) * t;
    o->coords.y = from->y + (to->y - from->y) * t + 4.0f * t * (1.0f - t) * height;
    o->coords.z = from->z + (to->z - from->z) * t;
}

// The players waiting on the board, each put where they stand by who shares their space now, over some frames (0 or 1 at
// once): as MP3's walk does with every step (MBMain), so that whoever is on the space the player comes to is out of the
// middle before they are there. MBPlayerPosFixSet places one player only, so an event that sets a player on a space
// itself calls this too: without it the player stood inside whoever was there until the next turn began (#971).
static void guest_make_room(s32 frames) {
    s32 p;

    for (p = 0; p < 4; p++) {
        if (p != GwSystem.current_player_index) {
            MBPlayerPosFixSet(p, frames);
        }
    }
}

// The current player's space set, as an event brings them there: the others make room over the frames it still takes.
// Their model is the caller's to bring there.
static void guest_arrive(s32 link, s32 at, s32 frames) {
    MBMoveMasuSet(GwSystem.current_player_index, link, at);
    guest_make_room(frames);
}

// A model's jump to a place over some frames, an arc of some height, facing where it jumps (MBVecDirGet(a, b): from a
// to b).
static void wl_jump(Object* o, Vec* to, s32 frames, f32 height) {
    Vec from;
    s32 k;

    HuVecCopy3F(&from, &o->coords);
    MBVecDirGet(&from, to, &o->rot);
    for (k = 1; k <= frames; k++) {
        wl_arc_at(o, &from, to, (f32)k / frames, height);
        HuPrcVSleep();
    }
}

// The way round from one yaw to another, the shorter one: -180 to 180.
static f32 yaw_turn(f32 from, f32 to) {
    f32 by = to - from;

    while (by > 180.0f) {
        by -= 360.0f;
    }
    while (by < -180.0f) {
        by += 360.0f;
    }
    return by;
}

static void guest_voice(s32 line, s32 player);

// The current player's leap onto and off a ride, MP2's (the train's, 801109AC and 80110DB4; Sushi's, 8010F8A0; the
// pipes', 8010ECC4): the jump's motion (2) and voice, moved straight to the place over 20 frames while MP3's own jump
// (its velocity, MP2's 5.5 up and pull a frame down) lifts them some 27 over it, and turned over the first frames to
// face the way they are to stand there; then the standing motion.
#define MP2_LEAP 20
#define MP2_LEAP_PULL (-0.5f)
static void mp2_leap(s32 p, const Vec* to, Vec* face, s32 turn, f32 pull) {
    Object* o = GwPlayer[p].player_obj;
    f32 yaw = guest_yaw(&o->rot);
    f32 by = yaw_turn(yaw, guest_yaw(face));
    Vec from;
    s32 k;

    HuVecCopy3F(&from, &o->coords);
    MBPlayerMotionSet(p, 2, 0);
    func_800EE688_shared_board(o, 5.5f, pull);
    guest_voice(0x42, p);
    for (k = 1; k <= MP2_LEAP; k++) {
        wl_arc_at(o, &from, to, (f32)k / MP2_LEAP, 0.0f);
        if (k <= turn) {
            guest_face(o, yaw + by * k / turn);
        }
        HuPrcVSleep();
    }
    MBPlayerMotionSet(p, -1, 2);
}

// A player hidden, or shown again. In the Bowser Suit (MP3's: the player whose turn it is, itemTurn), the piece seen is
// the suit's own model, put where the player's is each frame, and the player's stays hidden until the suit comes off.
static void wl_player_shown(s32 p, s32 shown) {
    Object* o = GwPlayer[p].player_obj;

    if (p == GwSystem.current_player_index && GwPlayer[p].itemTurn != 0 && D_801011FC_shared_board != NULL) {
        o = D_801011FC_shared_board;
    }
    if (shown) {
        MBModelDispOn(o);
    } else {
        MBModelDispOff(o);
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

static void guest_sound(s32 fx);

// The engine's smoke, MP2's (its 8010C484, from both ways' runs, 80106FE0 and 801075F8): a puff of model 0xA015C out of
// the stack, 35 over the engine and 10 ahead of it, at the start of each stretch of track, with sound 0x399. It stays
// where it was made, grows by 0.3 a frame and fades from whole by 8, and is gone once faded (32 frames).
#define WL_PUFF_MODEL 0x000A015C
#define WL_PUFFS 6
static Object* wl_puff[WL_PUFFS];
static s16 wl_puff_alpha[WL_PUFFS];

static void wl_puff_make(void) {
    Object* o;
    f32 dx = wl_engine->coords.x - wl_car->coords.x;
    f32 dz = wl_engine->coords.z - wl_car->coords.z;
    f32 d = sqrtf(dx * dx + dz * dz);
    s32 i;

    for (i = 0; i < WL_PUFFS && wl_puff[i] != NULL; i++) {
    }
    if (i == WL_PUFFS || (o = MBModelFileCreate(GUEST_DATA | WL_PUFF_MODEL, -1, 1.0f, 0.0f, NULL)) == NULL) {
        return;
    }
    // Ahead of the engine: away from the car behind it, whichever way the train runs.
    if (d < 1.0f) {
        dx = 0.0f;
        dz = 1.0f;
        d = 1.0f;
    }
    o->coords.x = wl_engine->coords.x + dx / d * 10.0f;
    o->coords.y = wl_engine->coords.y + 35.0f;
    o->coords.z = wl_engine->coords.z + dz / d * 10.0f;
    // Its materials take an alpha, as MP2's do (func_8002D124, then func_8002D0A0 at 255): without it the puff stays
    // solid white as it fades.
    func_8001FA68_main(o->omObj1->model[0]);
    func_8001F9E4_main(o->omObj1->model[0], 255);
    wl_puff[i] = o;
    wl_puff_alpha[i] = 255;
    guest_sound(0x399);
}

// Each puff a frame on; all = 1 takes them all down (the run's end).
static void wl_puffs_step(s32 all) {
    s32 i;

    for (i = 0; i < WL_PUFFS; i++) {
        Object* o = wl_puff[i];

        if (o == NULL) {
            continue;
        }
        wl_puff_alpha[i] -= 8;
        if (all || wl_puff_alpha[i] < 0) {
            MBModelKill(o);
            wl_puff[i] = NULL;
            continue;
        }
        o->scale.x += 0.3f;
        o->scale.y += 0.3f;
        o->scale.z += 0.3f;
        func_8001F9E4_main(o->omObj1->model[0], wl_puff_alpha[i]);
    }
}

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
        o->coords.y = wl_fly_from[p].y + 4.0f * t * (1.0f - t) * 40.0f;
        o->coords.z = wl_fly_from[p].z + (wl_fly_to[p].z - wl_fly_from[p].z) * t;
        if (wl_fly_frame[p] == 0) {
            wl_player_shown(p, 0);
        }
    }
}

// A player the train or Pirate Land's cannon hits is left dazed, MP2's board motion 4 looped (80106F94, 8010FC54),
// as it flies and as it lands at the start (guest_show_hits), until the camera goes back.
#define WL_HIT_MOTION 4

static u32 wl_train_run(s32 forward, s32 rider, s32 skip) {
    s32 stop = WL_STOP;
    s32 leg = forward ? stop : (stop + 2) % 3;
    s32 track = wl_tracks[leg];
    s32 n = D_80105218_shared_board[track].chainIndicies;
    Object* lead = forward ? wl_engine : wl_car;
    Object* follow = forward ? wl_car : wl_engine;
    f32 radius = (forward ? 20.0f : 15.0f);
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
            end.x += wl_back_end[leg][0];
            end.z += wl_back_end[leg][1];
        }
        steps = (s32)(HuVecDistance(&end, &from) / 2.0f);
        if (steps < 1) {
            steps = 1;
        }
        MBVecDirGet(&from, &end, &lead->rot);
        wl_puff_make();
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
                    guest_voice(0x111, p);
                    guest_player_motion(p, WL_HIT_MOTION, 2);
                    // and the current player (the rider, or who landed on the ? space) cheers once, MP2's 80106FB4
                    MBPlayerMotionSet(-1, 5, 0);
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
                    wl_fly_to[p].x = o->coords.x + dx / d * 100.0f;
                    wl_fly_to[p].y = o->coords.y;
                    wl_fly_to[p].z = o->coords.z + dz / d * 100.0f;
                    wl_fly_frame[p] = 30;
                    MBMoveMasuSet(p, 0, 0);
                }
            }
            wl_fly_step();
            wl_puffs_step(0);
            if (rider >= 0) {
                Object* o = GwPlayer[rider].player_obj;

                o->coords.x = wl_car->coords.x;
                o->coords.y = wl_car->coords.y + 7.0f;
                o->coords.z = wl_car->coords.z;
                HuVecCopy3F(&o->rot, &wl_car->rot);
            }
            HuPrcVSleep();
        }
    }
    GwSystem.boardData.bytes[16] = forward ? (stop + 1) % 3 : leg;
    for (k = 0; k < 30; k++) {
        wl_fly_step();
        wl_puffs_step(0);
        HuPrcVSleep();
    }
    wl_puffs_step(1);
    return mask;
}

// The players knocked off (the train's, Pirate Land's cannon's), at the start (a space): shown falling onto it, each
// crying MP2's line (a guest_voice line, 0 for none) as it lands, then the camera back. A hit player (hit) is dazed
// (WL_HIT_MOTION) until then, as MP2 leaves it; Space Land's riders let off aren't. It wipes to the start through the
// guest's picture wipe (wl_wipe_out's: MP2's own, or MP3's stripes for none), and glides back.
static void guest_show_hits(u32 mask, s16 at, s32 cry, s32 hit, s32 wipe) {
    Vec* start = wl_space(at);
    s32 p;
    s32 k;

    wl_wipe_out(wipe);
    MBStatusShowAll(); // MP2 has them back at the start, hidden before it for the train, the cannon and the police car
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(start);
    MBCameraPos3DSet(start);
    HuPrcSleep(5);
    // Each where MP3 lays out players sharing the start, shown above it, and dropped onto it, beside any there already.
    guest_make_room(0);
    for (p = 0; p < 4; p++) {
        if (mask & (1 << p)) {
            Object* o = GwPlayer[p].player_obj;

            MBPlayerPosFixSet(p, 0);
            HuVecCopy3F(&wl_fly_to[p], &o->coords);
            o->coords.y += 120.0f;
            wl_player_shown(p, 1);
            if (hit) {
                guest_player_motion(p, WL_HIT_MOTION, 2);
            }
        }
    }
    wl_wipe_in(wipe);
    for (k = 1; k <= 80; k++) {
        f32 fall = k < 20 ? 1.0f - k / 20.0f : 0.0f;

        for (p = 0; p < 4; p++) {
            if (mask & (1 << p)) {
                Object* o = GwPlayer[p].player_obj;

                o->coords.x = wl_fly_to[p].x;
                o->coords.y = wl_fly_to[p].y + 120.0f * fall * fall;
                o->coords.z = wl_fly_to[p].z;
                if (k == 20 && cry != 0) {
                    guest_voice(cry, p);
                }
                if (k == 1 || k == 40) {
                    combined_board_trace(20, p * 100 + k, (s32)(o->coords.x - start->x), (s32)(o->coords.z - start->z));
                    combined_board_trace(21, p, o->flags, (s32)(o->coords.y - start->y));
                }
            }
        }
        HuPrcVSleep();
    }
    for (p = 0; p < 4; p++) {
        if (mask & (1 << p)) {
            MBPlayerPosFixSet(p, 0);
            if (hit) {
                guest_player_motion(p, -1, 2);
            }
        }
    }
    // Back to the current player with no wipe: MP2's train, cannon and police car end on the start (the reporter's
    // N64 clips), where a second wipe here crossed the screen again.
    wl_pan_back(start, WL_PAN);
}

// The train's, through MP2's wipe for it: its circle on a ride (80110794), its question mark on a ? space (80110F78).
static void wl_show_hits(u32 mask, s32 wipe) {
    guest_show_hits(mask, WL_START, 0xFC, 1, wipe);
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

// MP1's sound effect fx (its FX ID), played as MP3's (src/boards.cpp's merge_sfx, its mp1_board_sounds), where an MP1 board's
// event plays it in MP1: what HuAudFXPlay returns (for HuAudFXStop), or -1 without MP1's sounds. mp1_sound_or plays
// MP3's sound mp3 instead without them, and mp3_sound MP3's alone, where MP1 plays nothing.
#define MP1_FX 0x10000
static s32 mp1_sound(s32 fx) {
    s32 id = combined_board_sound(MP1_FX | fx);

    return id >= 0 ? HuAudFXPlay(id) : -1;
}

static s32 mp1_sound_or(s32 fx, s32 mp3) {
    s32 handle = mp1_sound(fx);

    return handle >= 0 ? handle : HuAudFXPlay(mp3);
}

static void mp3_sound(s32 mp3) {
    if (combined_board_sound(MP1_FX) < 0) {
        HuAudFXPlay(mp3);
    }
}

// MP3's sound driver (its state, at D_800A97BC): its voices, 0xFC bytes each, of which only these are read.
typedef struct {
    u8 pad0[4];
    s32 state; // under 2 free or stopping, 3 asked for, 4 playing
    u8 pad8[6];
    s16 fx;    // the effect it plays
    s32 start; // which start this is
    u8 pad14[0xA];
    u8 layer; // which of the effect's layers, 0 the first
    u8 pad1F;
    s32 first;       // a further layer's: the voice of the first,
    s32 first_start; // and its start
    u8 pad28[0xFC - 0x28];
} AudioVoice;

typedef struct {
    u8 pad0[8];
    AudioVoice* voices;
    u8 padC[8];
    s32 count;
} AudioDriver;

extern AudioDriver* D_800A97BC_main;
void func_80006CD4_main(s32 voice, s32 code, s32 value); // a message to the sound thread; code 0xB stops the voice

// Stops the MP1 sound effect fx that mp1_sound gave handle for, and clears it. HuAudFXStop stops the effect's first
// voice and the layers that voice knows, but nothing once another sound has taken the first voice: the further layers
// are then nobody's, and a loop's play on (the boulder's rumble did, into the next player's turn). So the layers of fx
// whose first voice is gone are stopped here. handle is a stand-in (MP3's patches/frame_facts.c), the same on every PC
// online; the voices are this PC's own, so they are stopped by the sound thread's message, not by HuAudFXStop.
static void mp1_sound_stop(s32* handle, s32 fx) {
    s32 id = combined_board_sound(MP1_FX | fx);
    s32 i;

    if (*handle >= 0 && id >= 0) {
        HuAudFXStop(*handle);
        for (i = 0; i < D_800A97BC_main->count; i++) {
            AudioVoice* v = &D_800A97BC_main->voices[i];
            AudioVoice* first;

            if (v->state < 2 || v->fx != id || v->layer == 0) {
                continue;
            }
            first = &D_800A97BC_main->voices[v->first];
            if (first->state < 2 || first->start != v->first_start) {
                func_80006CD4_main(i, 0xB, 0);
                v->state = 1;
            }
        }
    }
    *handle = -1;
}

// Boo's event on an MP2 board, at the board's own Boo by its house (D_8011FB0C's, MB1_TeresaGuideCreate's, at the
// guest's Boo place), not through Chilly's: MB1Ev_Teresa finds its Boo by the space the player's path is on, not the
// one host_event swaps in, so on a guest board it took the guest's own space for one with no Boo, made a new Boo where
// that space's swapped data put it (elsewhere on the board), and never moved the camera there: nobody saw a Boo. This
// is MP3's event (the decompiled w06's func_8010F20C_w06, Chilly's line for line, with Chilly's helpers) with MP2's
// coming and going (its 8010BA48): no house door of MP3's (model 0x33), Boo's MP2 sound as he fades in, a turn to the
// player over 10 frames, the camera to him over 8, a wait of 10 and the zoom in; at the end, out of sight as he came,
// the camera back and the zoom out. The lines are MP2's where MP2 has them (boo_lines). Traced (37: his place, the
// player's space, the coins; 38: the choice (0 coins, 1 a Star, 2 declined, -1 none), the player robbed, the coins or
// Star taken, -2 for none).
void func_800D9F5C_shared_board(Object* obj, Vec* at, s32 frames);
s32 MB1_ComTeresaTypeChoice(u8* choices);
s32 MB1_ComTeresaPlayerChoice(u8* choices);
void MB1_MapScrollCancel(void);
void MB1_MapScroll(void);
void MB1Ev_TeresaCoinCreate(Object* boo);
s32 MB1Ev_TeresaSteal(s32 victim);
s32 func_8010CA54_ChillyWaters(s32 victim);
void func_80106EEC_ChillyWaters(Object* boo);
extern Object* D_8011FB58_ChillyWaters;
extern s32 D_8011D308_ChillyWaters;

static const u8 boo_turns[6][3] = { { 1, 5, 15 }, { 6, 15, 25 }, { 16, 25, 27 }, { 26, 35, 30 }, { 36, 45, 32 }, { 46, 50, 35 } };
static const u8 boo_short[4] = { 9, 7, 4, 1 };
static const s32 boo_odds[3] = { 50, 80, 100 };

static void mp2_boo_event(Object* boo, s16 place) {
    s32 cur = GwSystem.current_player_index;
    char inserts[4][16];
    u8 choices[8];
    s32 ranked[3];
    s32 camera = func_800DBEC0_shared_board(cur);
    s32 result = 0;
    s32 estimate = 0;
    s32 cpu = 0;
    s16 menu = 0;
    s16 target = -1;
    s32 taken = -2;
    s32 i;
    s32 j;
    s32 n;
    f32 rate;
    f32 due;
    UnkVibrateProcess* shake;
    Process* proc;

    combined_board_trace(37, place, MBMasuCurGet(), GwPlayer[cur].coin);
    MBPlayerMotionSet(-1, -1, 2);
    guest_sound(0xEB);
    func_8010C914_ChillyWaters(boo);
    func_800D9F5C_shared_board(boo, &MBMasuGet(MBMasuCurGet())->coords, 10);
    func_800ED20C_shared_board(-1, 8, place);
    HuPrcSleep(10);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();

    if (GwPlayer[cur].coin < 5) {
        MBDlgWinExec(BOO_SPEAKER, 0x6201);
        goto finish;
    }
again:
    for (i = 0; i < 4; i++) {
        if (i != cur && (GwPlayer[i].coin != 0 || GwPlayer[i].star != 0)) {
            break;
        }
    }
    if (i >= 4) {
        MBDlgWinExec(BOO_SPEAKER, 0x6202);
        goto finish;
    }
    for (i = 0; i < 4 && (i == cur || GwPlayer[i].coin == 0); i++) {
    }
    // Greyed or not: a choice's color, then a code that shows nothing (0x16, an outline's end). MP3's text writer
    // (func_8005C190) lets a color that ends its insert hold past the next two color codes, and MP2's line has two ends
    // of a color (0x19) around "Decline" after it: that and the map stayed gray, though both can always be chosen.
    inserts[0][0] = i == 4 ? 1 : 8;
    choices[0] = i != 4;
    inserts[0][1] = 0x16;
    inserts[0][2] = 0;
    for (i = 0; i < 4 && (i == cur || GwPlayer[i].star == 0); i++) {
    }
    choices[1] = i != 4 && GwPlayer[cur].coin >= 50 && GwPlayer[cur].star < 99;
    inserts[1][0] = choices[1] ? 8 : 1;
    inserts[1][1] = 0x16;
    inserts[1][2] = 0;
    choices[2] = 1;
    choices[3] = 1;
    MBDlgWinInsertCreate(BOO_SPEAKER, 0x6200, (s32)inserts[0], (s32)inserts[1], 0, 0, 0);
    menu = MB1_ComTeresaTypeChoice(choices);
    MBDlgWinClose();
    MBDlgWinKill();
    if (menu == 2) {
        func_8010C9B4_ChillyWaters(boo);
        MBDlgWinExec(BOO_SPEAKER, 0x6203);
        goto finish;
    }
    if (menu == 3) {
        MB1_MapScroll();
        goto again;
    }
    if (menu != 0 && menu != 1) {
        goto finish;
    }
    while (1) {
        for (i = 0; i < 4; i++) {
            choices[i] = i != cur && (menu == 0 ? GwPlayer[i].coin : GwPlayer[i].star) != 0;
            inserts[i][0] = choices[i] ? 8 : 1;
            func_800E2260_shared_board(i, &inserts[i][1]);
        }
        choices[4] = 1;
        choices[5] = 1;
        MBDlgWinInsertCreate(BOO_SPEAKER, 0x5C02, (s32)inserts[0], (s32)inserts[1], (s32)inserts[2], (s32)inserts[3], 0);
        target = MB1_ComTeresaPlayerChoice(choices);
        MBDlgWinClose();
        MBDlgWinKill();
        if (target != 5) {
            break;
        }
        MB1_MapScroll();
    }
    if (target == -1) {
        goto again;
    }
    if (target == 4) { // the computer's pick: by rank, the leaders likelier
        for (i = 0, n = 0; i < 4; i++) {
            for (j = 0; j < 4; j++) {
                if (i == BoardPlayerRankCalc(j) && j != cur) {
                    ranked[n++] = j;
                }
            }
        }
        j = MBRand(100.0f);
        for (i = 0; i < 2 && j >= boo_odds[i]; i++) {
        }
        if (menu != 0) {
            while (i > 0 && GwPlayer[ranked[i]].star == 0) {
                i--;
            }
        } else {
            for (i = 2; i > 0 && GwPlayer[ranked[i]].coin == 0; i--) {
            }
        }
        target = ranked[i];
        cpu = 1;
    }
    MBCoinChangeCreate(cur, menu == 0 ? -5 : -50);
    MBCoinTakeCreate(cur, menu == 0 ? -5 : -50);
    HuPrcSleep(30);
    if (menu == 1) {
        if (cpu) {
            MBDlgWinExec(BOO_SPEAKER, 0x6206);
        }
    } else {
        for (i = 0; i < 5 && !(GwSystem.current_turn >= boo_turns[i][0] && GwSystem.current_turn <= boo_turns[i][1]);
             i++) {
        }
        estimate = boo_turns[i][2];
        MBDlgWinExec(BOO_SPEAKER, cpu ? 0x620D : 0x6207 + MBRand(6.0f));
    }
    func_8010C9B4_ChillyWaters(boo);
    if (menu == 0) {
        result = MB1Ev_TeresaSteal(target);
        func_8010C914_ChillyWaters(boo);
        if (result != -2) {
            if (result == -1) {
                result = GwPlayer[target].coin;
                sprintf(inserts[0], "%d", result);
                MBDlgWinInsertCreate(BOO_SPEAKER, 0x6214, (s32)inserts[0], 0, 0, 0, 0);
            } else {
                sprintf(inserts[0], "%d", result);
                for (i = 0; i < 4 && estimate - result < boo_short[i]; i++) {
                }
                MBDlgWinInsertCreate(BOO_SPEAKER, 0x6210 + i, (s32)inserts[0], 0, 0, 0, 0);
            }
            MBDlgWinClose();
            MBDlgWinKill();
            taken = result;
            mbItemBtnF = 0;
            rate = (f32)result / 90.0f;
            due = 0.0f;
            D_8011FB58_ChillyWaters = MBModelCreate(0x19, NULL); // the coins flying from Boo to the player
            MBModelTempAllocFree(D_8011FB58_ChillyWaters);
            MBModelDispOff(D_8011FB58_ChillyWaters);
            shake = MBPlayerVibrateObjCreate(target, 3, 5);
            while (result != 0) {
                due += rate;
                if (due >= 1.0f) {
                    due -= 1.0f;
                    MB1Ev_TeresaCoinCreate(boo);
                    MBCoinTakeCreate(cur, 1);
                    MBCoinTakeCreateSound(target, -1, 0);
                    result--;
                }
                HuPrcVSleep();
            }
            MBPlayerVibrateObjKill(shake);
            HuPrcSleep(20);
            MBModelKill(D_8011FB58_ChillyWaters);
            MBVecForwardSet(&MBPlayerGet(-1)->player_obj->rot);
            MBPlayerMotionSet(-1, 5, 0);
            HuPrcSleep(5);
            func_8004ACE0_main(0x274, cur);
            HuPrcSleep(45);
            mbItemBtnF = 1;
        }
    } else if (func_8010CA54_ChillyWaters(target) != 0) {
        func_8010C914_ChillyWaters(boo);
        MBDlgWinExec(BOO_SPEAKER, 0x6205);
        D_8011D308_ChillyWaters = 1;
        func_80106EEC_ChillyWaters(boo);
        D_8011D308_ChillyWaters = 0;
        taken = 1;
    } else {
        func_8010C914_ChillyWaters(boo);
        result = -2;
    }
    if (result == -2) {
        HuPrcSleep(30);
        MBDlgWinExec(BOO_SPEAKER, 0x6215);
    }
finish:
    combined_board_trace(38, target >= 0 ? menu : menu == 2 ? 2 : -1, target, taken);
    if (menu != 2) {
        func_8010C9B4_ChillyWaters(boo);
    }
    MBVecForwardSet(&boo->rot);
    if (camera != 0) {
        func_800DB884_shared_board(cur);
    }
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// Whether a player's character is one of Party Extras', who speaks with its own voice wherever MP3 plays a line of the
// one it plays as (mp3-patches/extra_names.c, as each effect starts).
extern s32 combined_extra_voice(s32 id, s32* pitch);
s32 is_extra(s32 chr) {
    s32 pitch;
    s32 cry = 0x286 + chr + 1;

    return combined_extra_voice(cry, &pitch) != cry;
}

// A player's voice where MP2's event plays one (its 0x800797DC: the line's Mario's sound plus the character). MP2's
// six play MP2's own sound, the line plus the character (merged with the board's effects: src/boards.cpp's
// board_sounds), as the minigames do. Waluigi and Daisy, who have no MP2 voice, and Party Extras' characters play MP3's
// nearest line in their own (MP3's CharFXPlay: the line plus the character plus 1): 0x111, a hurt cry, as 0x286, 0x103,
// a cheer, as 0x2BD, and 0xFC, MP2's "Oh no!", which MP3 hasn't (its 0x26B, which the minigames' stand-ins play for it,
// is "I lost!"), as the short cry 0x286. 0x42 is the boards' own: not a voice but the character's jump, MP2's as its
// player leaves the ground, MP3's 0x3A as its board walk's jump does (10C230.c). Without MP2's sounds everyone plays
// MP3's.
static void guest_voice(s32 line, s32 player) {
    static const s16 lines[][2] = { { 0x0FC, 0x286 }, { 0x111, 0x286 }, { 0x103, 0x2BD }, { 0x042, 0x03A } };
    s32 chr = GwPlayer[player].chr;
    s32 i, id;

    for (i = 0; i < ARRAY_COUNT(lines); i++) {
        if (lines[i][0] == line) {
            id = chr < 6 && (line == 0x042 || !is_extra(chr)) ? combined_board_sound(line + chr) : -1;
            if (id < 0) {
                id = lines[i][1] + chr + 1;
            }
            HuAudFXPlay(id);
            combined_board_trace(77, line, player, id);
            return;
        }
    }
}

// A player's hurt cry on an MP1 board: MP1's own (its func_80060618: 0x45F, Mario's, plus the character), and
// guest_voice's for Waluigi, Daisy and Party Extras' characters, who have none there, or without MP1's sounds.
static void mp1_cry(s32 player) {
    s32 chr = GwPlayer[player].chr;

    if (chr >= 6 || is_extra(chr) || mp1_sound(0x45F + chr) < 0) {
        guest_voice(0x111, player);
    }
}

// The voices of Chilly's Toad, bank, shopkeeper and Boo, MP2's on an MP2 board: what MP3's character says as a
// window opens, as MP2's says it (MP2's Western Land plays Toad's in its Star's event, mp2_toad_voice; 0xE6 as its
// Koopa bank and its Koopa shop greet, 0xEB in Boo's). Only the voice: the coins, the Star's fanfare and the rest stay
// MP3's.
static const s16 guest_voices[][3] = { // the event, MP3's effect, MP2's (0: mp2_toad_voice)
    { 0, 0x159, 0 },     // the Star: MP3's star, MP2's Toad
    { 1, 0x259, 0xE6 },  // the bank's Koopa
    { 2, 0x298, 0xE6 },  // the Koopa shopkeeper (0x2A0, Baby Bowser's Joint's, stays: MP3's shop is his a third of the time)
    { 2, 0x29A, 0xE6 },
    { 3, 0x257, 0xEB },  // Boo
};

// An MP1 board's Toad greets with MP3's own Toad's voice (his shop's welcome, 10AD50.c's), as he has MP3's Toad's
// portrait (line_speaker): MP1's sounds are not MP3's to play.
#define MP3_TOAD_VOICE 0x298

// MP2's Toad at a Star, as Western Land's Star event (0x80108E0C) picks him: 0x11E, his greeting, when the player
// can buy one (20 coins and fewer than 99 Stars, its two checks), else 0x120, his "Whoa!" (too few coins, or no room).
static s32 mp2_toad_voice(void) {
    GW_PLAYER* me = &GwPlayer[GwSystem.current_player_index];

    return me->coin >= 20 && me->star < STARS_MAX ? 0x11E : 0x120;
}

extern u16 D_800A1902_main;
s32 func_80007064_main(s32);

// audio.c's, with a guest board's event voices swapped (guest_voices, MP3_TOAD_VOICE).
RECOMP_PATCH s16 HuAudFXPlay(s16 seId) {
    s32 on[4] = { star_lines_on, bank_lines_on, shop_lines_on, boo_lines_on };
    s32 id;
    s32 i;

    if (D_800A1902_main == 0) {
        return 0;
    }
    if (seId == 0) {
        return 0;
    }
    if (star_lines_on && seId == 0x159 && guest_mp1_board()) {
        seId = MP3_TOAD_VOICE;
    }
    if ((on[0] | on[1] | on[2] | on[3]) && guest_mp2_board()) {
        if (star_fake_line && seId == 0x159) { // the real Toad greets (MB1Ev_StarMasu): his word on the fake first
            star_fake_line = 0;
            id = combined_board_sound(mp2_toad_voice());
            id = func_80007064_main(id >= 0 ? id : seId);
            wl_say(MP2_TOAD_SPEAKER, 0x22C);
            return id;
        }
        for (i = 0; i < ARRAY_COUNT(guest_voices); i++) {
            if (on[guest_voices[i][0]] && seId == guest_voices[i][1]) {
                if ((id = combined_board_sound(guest_voices[i][2] ? guest_voices[i][2] : mp2_toad_voice())) >= 0) {
                    seId = id;
                }
                break;
            }
        }
    }
    return func_80007064_main(seId);
}

// MP2's fake Toad (Multiplying Toads, above): the lander at his place, as MP2's func_8010599C has it.
static void fake_toad_event(s32 fake) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    Object* toad;
    Object* baby = NULL;
    Process* proc;
    s32 answer = -1;

    func_800DBEC0_shared_board(cur);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, D_8011D37C_ChillyWaters[fake]);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    guest_sound(0x120);
    wl_say(MP2_TOAD_SPEAKER, 0x22C);
    if (me->star >= STARS_MAX) {
        wl_say(MP2_TOAD_SPEAKER, 0x22B);
    } else if (me->coin < 20) {
        guest_sound(0x120);
        wl_say(MP2_TOAD_SPEAKER, 0x228);
    } else {
        guest_sound(0x11E);
        answer = wl_ask(MP2_TOAD_SPEAKER, 0x227, 0);
        if (answer != 0) {
            wl_say(MP2_TOAD_SPEAKER, 0x22A);
        } else {
            MBCoinChangeCreate(cur, -20);
            MBCoinTakeCreate(cur, -20);
            HuPrcSleep(30);
            wl_say(MP2_TOAD_SPEAKER, 0x22D);
            toad = D_8011FA78_ChillyWaters[fake];
            baby = guest_model(MP2_BABY_BOWSER_MODEL);
            if (baby != NULL) {
                HuVecCopy3F(&baby->coords, toad != NULL ? &toad->coords : wl_space(D_8011D37C_ChillyWaters[fake]));
                if (toad != NULL) {
                    HuVecCopy3F(&baby->rot, &toad->rot);
                }
            }
            guest_sound(0x36C);
            star_figure_kill(fake);
            FAKE_TOAD = 0;
            star_place_clear(fake);
            func_800EBDAC_shared_board();
            HuPrcSleep(20);
            wl_say(MP2_BABY_BOWSER_SPEAKER, 0x22E);
        }
    }
    combined_board_trace(45, fake, GwSystem.star_spawn_indices[GwSystem.current_star_spawn], answer);
    func_800DB884_shared_board(cur);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
    if (baby != NULL && baby_bowser_place() == fake) { // found out, he stays at his place (baby_bowser_stand)
        baby_bowser_kill();
        baby_bowser = baby;
    } else if (baby != NULL) {
        MBModelKill(baby);
    }
}

// ---- MP2's Baby Bowser's event: a player passing his place is stopped there, as by Western Land's func_80108E0C (its
// other boards' alike): the camera on him (sound 0x363 unless the fake Toad is out), then with no coins "You ruined my
// fun!" (0x422); else he says who he is (0x421) and hops twice (MP2's func_80059120, 2.0 up and -0.5 a frame, here
// MP3's func_800EE688_shared_board, the same), and by the player's place (func_80059FD0's, mp1_rank's: Stars, then
// coins) he gives 5 coins instead, 2, 5, 15 or 20 times in 100 for 1st to 4th (his 801122A4), and asks them not to tell
// (0x424); else takes 5 coins (0x423), or all a player with fewer has (0x425). What he takes is his pile (MP2's
// 800F8D18): a player in the Bowser Suit (bl_suit) is given it, "I stole these for you" (0x426), or 20 coins when it is
// empty (0x427). His pile on a guest board is boardData's halfword 2 (MP1's Koopa's on an MP1 board), saved with the
// party. Traced (103: his place, the roll, what he did: 0 nothing, 1 gave, 2 took, 3 the suit's).
#define BABY_BOWSER_PILE (GwSystem.boardData.halfWordBytes[2])
static const u8 baby_bowser_gives[4] = { 2, 5, 15, 20 };
static void pl_say(s32 speaker, s32 id, s32 n);
static s32 bl_suit(s32 p);

static void baby_bowser_coins(s32 cur, s32 n) {
    MBCoinChangeCreate(cur, n);
    MBCoinTakeCreate(cur, n);
    HuPrcSleep(30);
}

static void baby_bowser_hop(void) {
    func_800EE688_shared_board(baby_bowser, 2.0f, -0.5f);
    HuPrcVSleep();
    while (baby_bowser->velocity.z != 0.0f) {
        HuPrcVSleep();
    }
}

static void baby_bowser_event(s32 at) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    Process* proc;
    s32 roll = -1;
    s32 did = 0;
    s32 n;

    func_800DBEC0_shared_board(cur);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, D_8011D37C_ChillyWaters[at]);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    if (fake_toad_place() < 0) {
        guest_sound(0x363);
    }
    if (bl_suit(cur)) {
        n = (u16)BABY_BOWSER_PILE;
        if (n == 0) {
            wl_say(MP2_BABY_BOWSER_SPEAKER, 0x427);
            baby_bowser_coins(cur, 20);
        } else {
            pl_say(MP2_BABY_BOWSER_SPEAKER, 0x426, n);
            baby_bowser_coins(cur, n);
            BABY_BOWSER_PILE = 0;
        }
        did = 3;
    } else if (me->coin == 0) {
        wl_say(MP2_BABY_BOWSER_SPEAKER, 0x422);
    } else {
        wl_say(MP2_BABY_BOWSER_SPEAKER, 0x421);
        baby_bowser_hop();
        baby_bowser_hop();
        roll = MBRand(100.0f);
        if (roll < baby_bowser_gives[mp1_rank(cur)]) {
            wl_window(MP2_BABY_BOWSER_SPEAKER, 0x424); // he gives as its first page closes, then the second
            MBDlgWinClose();
            baby_bowser_coins(cur, 5);
            func_800EC6A8_shared_board();
            func_800EC9DC_shared_board();
            MBDlgWinClose();
            MBDlgWinKill();
            did = 1;
        } else {
            n = me->coin < 5 ? me->coin : 5;
            if (n < 5) {
                pl_say(MP2_BABY_BOWSER_SPEAKER, 0x425, n);
            } else {
                wl_say(MP2_BABY_BOWSER_SPEAKER, 0x423);
            }
            BABY_BOWSER_PILE = (s16)((u16)BABY_BOWSER_PILE + n);
            baby_bowser_coins(cur, -n);
            did = 2;
        }
    }
    combined_board_trace(103, at, roll, did);
    func_800DB884_shared_board(cur);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// Bowser's Multiplying Toads landed (guest_scene): the Stars' order shuffled, the Star at its first place and the fake
// Toad at its last, and Bowser's word on it.
static void multiply_toads(GuestBoard* g) {
    s32 fake;

    if (g->stars < 2) {
        return;
    }
    MB1Ev_StarShuffle();
    GwSystem.current_star_spawn = 0;
    fake = GwSystem.star_spawn_indices[g->stars - 1];
    FAKE_TOAD = fake + 1;
    stars_rebuild();
    combined_board_trace(45, fake, GwSystem.star_spawn_indices[0], -2);
    guest_sound(0x332);
    wl_say(-1, 0x27A);
}

// EE660.c's func_800DC718_shared_board for a model's data (MP3's DataRead reads MP3's files only), with no motions, and
// the pictures its texture <face> goes through (<faces>, or NULL for none), which the block then owns. They come before
// func_8001C448_main, as in MP3: it builds the model's drawing, and a texture animated after it stays as it was (#1058).
static void block_create_faces(s32 p, void* data, void* faces, char* face) {
    UnkDiceRelated* entry = &D_800CDBD0_main[p];
    omObjData* dice;
    s32 i;

    if (entry->unk_16 != -1 || data == NULL) {
        return;
    }
    D_80105708_shared_board = 25.0f * combined_board_scale(); // as board_scale.c's plain block's
    func_800DBEC0_shared_board(p);
    entry->unk_0A = 0;
    entry->unk_16 = Hu3DModelCreate(data, 0x6A9);
    func_8001C8A8_main(entry->unk_16, 1);
    Hu3DModelScaleSet(entry->unk_16, 0.0f, 0.0f, 0.0f);
    func_8001C2FC_main(entry->unk_16, 0x20000, 0x20000);
    entry->unk_2C = faces;
    for (i = 0; i < 6; i++) {
        entry->unk_1A[i] = -1;
    }
    if (faces != NULL) {
        entry->unk_1A[0] = HmfAnimCreate(HmfModelData[entry->unk_16].hmf, faces, 0, face);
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

static void block_create(s32 p, void* data) {
    block_create_faces(p, data, NULL, NULL);
}

// A block of the guest's model over player p's head.
static void guest_block_create(s32 p, s32 model) {
    GuestBoard* g = guest_board();

    if (g != NULL && D_800CDBD0_main[p].unk_16 == -1) {
        block_create(p, guest_file(g->fs, (model >> 16) & 0x3FFF, model & 0xFFFF));
    }
}

// The picture shown (sign_shown) put over player p's head.
static void sign_placed(s32 p) {
    Vec pos;
    f32 pos2d[2];

    pos.x = GwPlayer[p].player_obj->coords.x;
    pos.y = GwPlayer[p].player_obj->coords.y + D_80105708_shared_board;
    pos.z = GwPlayer[p].player_obj->coords.z;
    zoomed_3d_to_2d(&pos, pos2d);
    func_80054904_main(wl_sign, 0, pos2d[0], pos2d[1]);
}

// A picture's file shown over player p's head, or the one there taken down with NULL.
static void sign_shown(s32 p, void* data) {
    if (wl_sign != -1) {
        HuSprGrpKill(wl_sign);
        HuSprKill(wl_sign_sprite);
        wl_sign = wl_sign_sprite = -1;
    }
    if (data == NULL) {
        return;
    }
    wl_sign_sprite = func_80055810_main(data);
    DataClose(data);
    wl_sign = HuSprGrpCreate(1, 5);
    func_80055024_main(wl_sign, 0, wl_sign_sprite, 0);
    HuSprPriSet(wl_sign, 0, 0x4000);
    HuSprAttrSet(wl_sign, 0, 0x1000);
    func_800550F4_main(wl_sign, 0, 1);
    sign_placed(p);
}

// The guest's picture (its data number) there, or taken down with -1.
static void guest_sign_shown(s32 p, s32 sign) {
    GuestBoard* g = guest_board();

    sign_shown(p, p < 0 || g == NULL ? NULL : guest_file(g->fs, (sign >> 16) & 0x3FFF, sign & 0xFFFF));
}

// The way shown over player p's head (MP2's sign for it), or taken down with -1.
static void wl_direction_shown(s32 p, s32 forward) {
    guest_sign_shown(p, forward ? WL_FORWARD_SIGN : WL_BACK_SIGN);
}

extern s32 D_80100F20_shared_board[]; // F5B90.c's lines of help under a scene: each one's message
#define HELP_HIT_DICE 2

// MP2's line of help while its direction block waits (its 8004CC7C(0x13, 0xA0, 1)), the A button and its words. MP3
// has none for a block that isn't the dice's, so it is shown in the place of that one ("Hit Dice Block").
static char wl_hit_block[] __attribute__((aligned(8))) = "\x0B!\x85\x85\x85" "Hit Block";

static s32 wl_direction_block(s32 p) {
    GW_PLAYER* me = &GwPlayer[p];
    s32 forward = (rand8() % 6) != 0;
    s32 dice_line = D_80100F20_shared_board[HELP_HIT_DICE];
    f32 swing = 1.0f;
    f32 angle = 271.0f;
    f32 size;
    Unk3* help;
    s32 i;

    D_80100F20_shared_board[HELP_HIT_DICE] = (s32)wl_hit_block;
    help = func_800E210C_shared_board(HELP_HIT_DICE, 0xA0, 1);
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
    // The way comes out of the block as it bursts: from nothing to half its size again, and back to its own in 20 frames
    // (MP2's 80045F54), over the player as they hop. MP2's driver speaks 30 frames after the burst (its 80048860's 20,
    // and 10 more in the train's own code). Meanwhile func_800DCA64_shared_board takes the block down; no Star's hit
    // (func_800DDBC8_shared_board, which gives one) follows, as none follows a coin block's (func_800DDE3C).
    guest_sound(forward ? WL_FORWARD_SOUND : WL_BACK_SOUND);
    wl_direction_shown(p, forward);
    for (i = 0; i < 30 || (i < 60 && D_800CDBD0_main[p].unk_16 != -1); i++) {
        if (wl_sign != -1) {
            size = swing > 0.0f ? sindf(angle) * swing + 1.0f : 1.0f;
            HuSprScaleSet(wl_sign, 0, size, size);
            sign_placed(p);
        }
        swing -= 0.05f;
        angle += 20.0f;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
        HuPrcVSleep();
    }
    combined_board_trace(22, p, i, D_800CDBD0_main[p].unk_16);
    D_8010570F_shared_board = 0;
    MBHelpWinKill(help);
    D_80100F20_shared_board[HELP_HIT_DICE] = dice_line;
    combined_board_trace(20, p, forward, combined_board_sound(forward ? WL_FORWARD_SOUND : WL_BACK_SOUND));
    return forward;
}

// ---- MP1's Event Block, a hidden block on any board when the party has it (MP1_EVENT_BLOCK, decision 36): hidden on
// one of the board's blue or red spaces, hidden again elsewhere once found, and found where a player lands on its
// space, after the space's own events (MBMasuEventCall, bowser_bomb.c's, calls mp1_event_block_land at a landing), as
// MP1's. Its die, a third each, as MP1's, each MP1's own scene played in MP1 (combined_mp1_play): Koopa gives the
// player 20 coins (its overlay 0x60), Boo steals coins or a Star for the player (0x65, as at its places), Bowser takes
// 20 coins, all of them where the player has fewer, and nothing where none (0x45). Where MP1 isn't there to play one,
// it is played here with MP1's words: Koopa's and Bowser's the same, Boo a stand-in that steals up to 10 coins. The
// block is MP3's hidden block.
//
// The party's MP1 options are saved with it in boardData, and so is the Event Block's space, plus one (0 none yet): on
// a guest board in its byte 8 (kept at MB1_SaveInit) and its half word 3; on MP3's own boards, which keep things of
// their own there (its first five half words), in its byte 14 and its half word 6. MP3's boards each have a SaveInit
// of their own, so theirs are kept at the party's first turn (mp1_turn_start), OWN_OPTIONS_KEPT with them.
#define OWN_OPTIONS (GwSystem.boardData.bytes[14])
#define OWN_OPTIONS_KEPT 0x80
#define OWN_DUELS 0x40 // no option of MP1's: duels on any turn there (a guest board's are GUEST_DUELS)
#define OWN_BOARDS 6 // MP3's party boards, by current_board_index; the Duel maps follow
#define MP1_EVENT_SPACE (GwSystem.boardData.halfWordBytes[guest_board() != NULL ? 3 : 6])
#define MP1_EVENT_BLOCK 0x01
#define MP1_SPEED_BLOCK 0x02
#define MP1_SLOW_BLOCK 0x04
#define MP1_WARP_BLOCK 0x08
#define MP1_PLUS_BLOCK 0x10
#define MP1_MINUS_BLOCK 0x20
#define MP1_DICE_BLOCKS (MP1_SPEED_BLOCK | MP1_SLOW_BLOCK | MP1_WARP_BLOCK | MP1_PLUS_BLOCK | MP1_MINUS_BLOCK)
#define MP1_TEST_ANY 0x100 // a test's (COMBINED_EVENT_BLOCK): the Event Block found at every landing, with this outcome
#define MP1_TEST_OUTCOME(o) (((o) >> 9) & 3) // 1 Koopa, 2 Boo, 3 Bowser; 0 the die's
#define MP3_HIDDEN_BLOCK 0x1301FB // MP3's hidden block's model (EE660.c's func_800DC9F8_shared_board)
#define MP1_BLOCKS_DIR 0xA // MP1's files of these: its blocks' models and pictures
#define MP1_EVENT_BLOCK_MODEL 0x3 // its Event Block (its func_80041F24's)
#define MP1_EVENT_PICTURE(what) ((what) == 1 ? 0xE : (what) == 0 ? 0xF : 0x10) // and what it gave, over the player: Boo's, Koopa's, Bowser's shell
#define MP1_EVENT_FOUND 0x180 // MP1's messages: the block found; Koopa's 20 coins and after; Bowser's
#define MP1_KOOPA 0x382
#define MP1_KOOPA_AFTER 0x383
#define MP1_BOWSER_20 0x182
#define MP1_BOWSER_ALL 0x184
#define MP1_BOWSER_NONE 0x185

// The native (src/boards.cpp), at an address of its own past MP3's patches/syms.ld: 0 the party's MP1 options as set
// at its setup, a test's bits (MP1_TEST_ANY and on) with them; 1 where MP1's own files are, 0 without its ROM; 2 whether
// the setup has the Bowser Bomb off (NO_BOMB); 3 whether it has an MP1 board's items off (NO_ITEMS); 4 whether it has a
// guest board's Game Guy spaces on, and 5 duels on any turn.
s32 combined_mp1_blocks(s32 what);
__asm__(".globl combined_mp1_blocks\n combined_mp1_blocks = 0x8F000FE8\n");
#define MP1_FS ((u32)combined_mp1_blocks(1))

static s32 mp1_options(void) {
    if (MP1_FS == 0) {
        return 0; // a party saved with them, continued without MP1's ROM
    }
    if (guest_board() != NULL) {
        return (u8)GwSystem.boardData.bytes[8];
    }
    return GwSystem.current_board_index < OWN_BOARDS ? (u8)OWN_OPTIONS & ~(OWN_OPTIONS_KEPT | OWN_DUELS) : 0;
}

static s32 same_space_duels(void) {
    if (guest_board() != NULL) {
        return (GUEST_OPTIONS & GUEST_DUELS) != 0;
    }
    return GwSystem.current_board_index < OWN_BOARDS && (OWN_OPTIONS & OWN_DUELS) != 0;
}

// One of MP1's files of the blocks, whichever game's board is played; NULL where it can't be read.
static void* mp1_block_file(s32 file) {
    u32 fs = MP1_FS;

    return fs != 0 ? guest_file(fs, MP1_BLOCKS_DIR, file) : NULL;
}

// MP1's message in a board window, with MP3's speaker's portrait (CHARACTER_IMAGES, -1 none).
#define MP1_MESSAGE 0x20000 // combined_board_message's: MP1's on any board
static void mp1_say(s32 speaker, s32 id) {
    combined_board_message(MP1_MESSAGE | id, wl_text);
    MBDlgWinInsertCreate(speaker, (s32)wl_text, GwPlayer[GwSystem.current_player_index].chr + 0x1C00, 0, 0, 0, 0);
    func_800EC9DC_shared_board();
    MBDlgWinClose();
    MBDlgWinKill();
}

// A space it can be hidden on: a blue or red one without one of MP3's hidden blocks, and no Star place, which is blue
// only while the Star is elsewhere (mp1_star_places_set, star_place_clear).
static s32 mp1_event_space(s32 space) {
    s32 type = MBMasuGet(space)->space_type;
    s32 i;

    for (i = 0; (mp1_star_travels(guest_board()) || guest_mp2_board()) && i < STAR_POSITIONS_TOTAL; i++) {
        if (mb1ev_StarMasu[i] == space) {
            return FALSE;
        }
    }
    return (type == 1 || type == 2) && space != kakusiMasuCoin && space != kakusiMasuStar && space != kakusiMasuItem;
}

// The Event Block hidden on another of the board's blue or red spaces than not (-1 any).
static void mp1_event_block_place(s32 not) {
    s32 n = 0;
    s32 j;
    s32 k;

    for (j = 0; j < gTotalSpaces; j++) {
        n += j != not && mp1_event_space(j);
    }
    MP1_EVENT_SPACE = 0;
    if (n == 0) {
        return;
    }
    k = MBRand((f32)n);
    for (j = 0; j < gTotalSpaces; j++) {
        if (j != not && mp1_event_space(j) && k-- == 0) {
            MP1_EVENT_SPACE = j + 1;
            break;
        }
    }
    combined_board_trace(30, MP1_EVENT_SPACE - 1, n, not);
}

static void mp1_coins(s32 p, s32 n) {
    MBCoinChangeCreate(p, n);
    MBCoinTakeCreate(p, n);
    HuPrcSleep(30);
}

// ---- MP1's Koopa at an MP1 board's start (its Koopa event, guest_own_event's), as MP1's: every pass counts (MP1's
// boardWork[31], everyone's passes, kept in boardData's half word 2 with MP1_KOOPA_SHOWN once its scene was played),
// and the first pass and every tenth go to MP1's own Koopa scene (its overlay 0x5F, played in MP1 with the count: 10
// coins, or at a tenth pass 10 for every ten passes, at most 50). The others, and every pass in the last five turns,
// are Koopa's on the board, with MP1's words: 10 coins, 20 in the last five turns. Where MP1 isn't there to play the
// scene, it is the board's 10. Traced (47: the passes, the player, what the scene returned, 0 on the board).
s32 combined_mp1_play_passes(s32 overlay, s32 player, s32 passes);
#define MP1_KOOPA_PASSES (GwSystem.boardData.halfWordBytes[2])
#define MP1_KOOPA_SHOWN 0x8000
#define MP1_SCENE_KOOPA_START 0x5F
#define MP1_KOOPA_10 0x239 // MP1's on-board Koopa's words: 10 coins; 20, in the last five turns
#define MP1_KOOPA_LAST 0x23A

static void GuestMp1Koopa(void) {
    s32 p = GwSystem.current_player_index;
    s32 last = GwSystem.total_turns - GwSystem.current_turn < 5;
    u16 had = (u16)MP1_KOOPA_PASSES;
    s32 passes = (had & 0x7FFF) + 1;
    s32 played = 0;

    if (p >= 4) { // the Bowser Bomb's Bowser is no player: no coins for him, no scene, no pass counted
        return;
    }
    MBPlayerMotionSet(-1, -1, 2);
    mp1_face(mp1_koopa_at[guest_read]);
    MP1_KOOPA_PASSES = (s16)((had & MP1_KOOPA_SHOWN) | (passes & 0x7FFF));
    if (!last && (passes % 10 == 0 || !(had & MP1_KOOPA_SHOWN))) {
        MP1_KOOPA_PASSES = (s16)((u16)MP1_KOOPA_PASSES | MP1_KOOPA_SHOWN);
        played = combined_mp1_play_passes(MP1_SCENE_KOOPA_START, p, passes);
    }
    combined_board_trace(47, passes, p, played);
    if (!played) {
        mp1_sound(0x432);
        mp1_say(CHAR_RED_KOOPA, last ? MP1_KOOPA_LAST : MP1_KOOPA_10);
        mp1_coins(p, last ? 20 : 10);
    }
}

// The Event Block's Boo where MP1's own can't play (MP1 not there): Boo takes up to 10 coins from a rival with coins,
// picked at random, for the player, free. MP3's Boo event (MB1Ev_Teresa) can't stand in: it moves the board's Boo, a
// model only MP3's and MP2's boards make (guest_mp3_boo), and crashes on MP1's without it.
#define MP1_BOO_COINS 10
static void mp1_event_boo(s32 cur) {
    s32 n = 0;
    s32 k;
    s32 p;
    s32 take;

    for (p = 0; p < 4; p++) {
        n += p != cur && GwPlayer[p].coin > 0;
    }
    if (n == 0) {
        combined_board_trace(34, cur, -1, 0);
        return;
    }
    k = MBRand((f32)n);
    for (p = 0; p < 4; p++) {
        if (p != cur && GwPlayer[p].coin > 0 && k-- == 0) {
            break;
        }
    }
    take = GwPlayer[p].coin < MP1_BOO_COINS ? GwPlayer[p].coin : MP1_BOO_COINS;
    combined_board_trace(34, cur, p, take);
    mp1_coins(p, -take);
    mp1_coins(cur, take);
}

void mp1_event_block_land(s16 space) {
    s32 test;
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    Process* proc = HuPrcCurrentGet();
    s32 what;
    s32 i;

    if (cur >= 4 || !(MP1_OPTIONS & MP1_EVENT_BLOCK)) {
        return;
    }
    test = combined_mp1_blocks(0);
    if (!(test & MP1_TEST_ANY) && MP1_EVENT_SPACE != space + 1) {
        return;
    }
    what = MP1_TEST_OUTCOME(test) != 0 ? MP1_TEST_OUTCOME(test) - 1 : MBRand(3.0f);
    combined_board_trace(31, cur, space, what);

    // Found, as MP3's hidden blocks are (10C230.c's MBMain): the block over the player, who jumps and hits it.
    MBPlayerVibrate(-1, 5);
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    if (D_800CDBD0_main[cur].unk_16 == -1) {
        block_create(cur, mp1_block_file(MP1_EVENT_BLOCK_MODEL));
    }
    if (D_800CDBD0_main[cur].unk_16 == -1) {
        block_create(cur, DataRead(MP3_HIDDEN_BLOCK)); // MP1's file not read
    }
    HuPrcSleep(20);
    MBPlayerMotionSet(cur, 2, 0);
    func_800EE688_shared_board(me->player_obj, 2.0f, -0.3f);
    HuPrcSleep(5);
    func_800DCBCC_shared_board(cur);
    func_800F2388_shared_board(cur, -1, 0, 10, 2);
    for (i = 0; i < 60 && D_800CDBD0_main[cur].unk_16 != -1; i++) {
        HuPrcVSleep();
    }
    D_8010570F_shared_board = 0;
    sign_shown(cur, mp1_block_file(MP1_EVENT_PICTURE(what))); // what it gave, as MP1 shows it where the block was
    MBPlayerMotionSet(cur, -1, 2);
    HuPrcSleep(30);
    mp1_say(-1, MP1_EVENT_FOUND);
    sign_shown(-1, NULL);

    if (what == 1 ? mp1_boo_scene(cur) : combined_mp1_play(what == 0 ? MP1_SCENE_KOOPA : MP1_SCENE_BOWSER, cur)) {
        what = -1; // played in MP1
    }
    switch (what) {
        case -1:
            break;
        case 0:
            mp1_say(CHAR_RED_KOOPA, MP1_KOOPA);
            mp1_coins(cur, 20);
            mp1_say(CHAR_RED_KOOPA, MP1_KOOPA_AFTER);
            break;
        case 1:
            mp1_event_boo(cur);
            break;
        default:
            if (me->coin == 0) {
                mp1_say(CHAR_BOWSER, MP1_BOWSER_NONE);
            } else if (me->coin < 20) {
                mp1_say(CHAR_BOWSER, MP1_BOWSER_ALL);
                mp1_coins(cur, -me->coin);
            } else {
                mp1_say(CHAR_BOWSER, MP1_BOWSER_20);
                mp1_coins(cur, -20);
            }
            break;
    }
    mp1_event_block_place(space);
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// ---- MP1's dice blocks, when the party has them: a roll is one of them, a 1 in 32 chance each (of those the party has,
// none if they are off), as MP1's own roll (decision 37; MP1's code, where they are blocks that come at random, not
// dice a player picks). Speed rolls 8 to 10, Slow 1 to 3; Plus gives the player as many coins as the roll, and Minus
// takes as many (all where fewer); Warp swaps the player with another at random on another space (MP3's Warp Block's
// swap, until MP1's own), and the player doesn't move after it. MP1's Warp refuses where there is nobody on another
// space, and is a die's roll then. The roll is the die's (EE660.c's func_800DBC2C_shared_board, patched below), and
// what it does after is done after the roll, before the walk (MBMain's MBMasuEventCall(space, 9), mp1_block_after).
enum { MP1_PLUS, MP1_MINUS, MP1_SPEED, MP1_SLOW, MP1_WARP };
#define MP1_TEST_BLOCK(o) (((o) >> 11) & 7) // a test's (COMBINED_MP1_BLOCK): every roll that block (1 Plus to 5 Warp)
static const u8 mp1_block_bits[] = { MP1_PLUS_BLOCK, MP1_MINUS_BLOCK, MP1_SPEED_BLOCK, MP1_SLOW_BLOCK, MP1_WARP_BLOCK };
static s32 mp1_block = -1; // this turn's roll's block, -1 a die's
static s32 mp1_turn;       // in a player's turn before the walk, whose plain roll can be one: not a board's own dice,
                           // rolled in its events (Waluigi's Island's) or for the turn order
static s32 mp1_warp_to = -1; // the Warp's: who the player swaps with

static s16 mp1_player_space(s32 p) {
    return MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx);
}

// Who a Warp swaps the player with: one of the others at random, on another space; -1 none (MP1's Warp is a die's
// roll then).
static s32 mp1_warp_target(s32 p) {
    s32 start = rand8() & 3;
    s32 i;
    s32 o;

    for (i = 0; i < 4; i++) {
        o = (start + i) & 3;
        if (o != p && mp1_player_space(o) != mp1_player_space(p)) {
            return o;
        }
    }
    return -1;
}

// Which block player p's roll is, chosen as the block is made, as MP1 chooses it (its func_80040780): the player sees
// its kind before hitting it. Made again in the same turn (after the map), it is the same block, as MP1's.
static s32 mp1_block_shown = -1; // the block over the player: its kind, -1 a die
static s32 mp1_block_turn = -1;  // the turn and player it was chosen for (turn << 2 | player), -1 none

static s32 mp1_block_choose(s32 p) {
    s32 key = GwSystem.current_turn << 2 | p;
    s32 options = MP1_OPTIONS;
    s32 test;
    s32 kind;

    // None of them, nothing drawn: a party without them rolls as its board's own game does.
    if (!mp1_turn || p >= 4 || p != GwSystem.current_player_index || !(options & MP1_DICE_BLOCKS)) {
        return -1;
    }
    if (mp1_block_turn == key) {
        return mp1_block_shown;
    }
    mp1_block_turn = key;
    mp1_block_shown = -1;
    test = combined_mp1_blocks(0);
    kind = MP1_TEST_BLOCK(test) != 0 ? MP1_TEST_BLOCK(test) - 1 : rand8() & 0x1F;
    if (kind > MP1_WARP || !(options & mp1_block_bits[kind])) {
        return -1;
    }
    if (kind == MP1_WARP && (mp1_warp_to = mp1_warp_target(p)) < 0) {
        return -1;
    }
    return mp1_block_shown = kind;
}

static void mp1_block_roll(s32 p, UnkDiceRelated* entry) {
    s8* roll = &entry->rollValue[entry->rollValueIdx];
    s32 kind = mp1_block_choose(p);

    mp1_block_turn = -1; // hit: the next block is chosen anew
    mp1_block = kind;
    if (kind < 0) {
        return;
    }
    if (kind == MP1_SPEED) {
        *roll = rand8() % 3 + 8;
    } else if (kind == MP1_SLOW) {
        *roll = rand8() % 3 + 1;
    } else if (kind == MP1_WARP) {
        *roll = 0;
    }
    combined_board_trace(32, p, kind, *roll);
}

// MP1's block, its own model (its files 0xA0000, the Warp's 0xA0001) with its kind's numbers (a tile animation each,
// 0xA0004 the plain one's, then Plus's, Minus's, Speed's and Slow's), as MP1's func_80040780 makes it: MP3's maker's
// work (EE660.c's func_800DC128_shared_board, below) on MP1's files, its motions the same. A plain die is MP1's on an
// MP1 board alone, and MP3's on the others. 0 if it was not made. mp1_block_made is the kind made, -1 a die or none of
// MP1's.
static s32 mp1_block_made = -1;

static s32 mp1_block_model(s32 p, UnkDiceRelated* entry) {
    GuestBoard* g = guest_board();
    s32 kind;
    s32 tile;
    s32 rot;
    s32 i;
    void* data;

    if (p >= 4 || entry->unk_0A != 0) {
        return 0;
    }
    kind = mp1_block_choose(p) + 1; // MP1's: 0 a die, 1 Plus, 2 Minus, 3 Speed, 4 Slow, 5 Warp
    if (kind == 0 && (g == NULL || g->game != GAME_MP1)) {
        return 0;
    }
    if ((data = mp1_block_file(kind == 5 ? 1 : 0)) == NULL) {
        return 0;
    }
    entry->unk_16 = Hu3DModelCreate(data, 0x6A9);
    mp1_motion_whole(entry->unk_16);
    func_8001C8A8_main(entry->unk_16, 1);
    Hu3DModelScaleSet(entry->unk_16, 0.0f, 0.0f, 0.0f);
    func_8001C2FC_main(entry->unk_16, 0x20000, 0x20000);
    entry->unk_2C = kind != 5 ? mp1_block_file(4 + kind) : NULL;
    if (entry->unk_2C != NULL) {
        entry->unk_1A[0] = HmfAnimCreate(HmfModelData[entry->unk_16].hmf, entry->unk_2C, 0, "tile01_DEF");
        entry->unk_1A[1] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile02_DEF");
        entry->unk_1A[2] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile03_DEF");
        entry->unk_1A[3] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile04_DEF");
        entry->unk_1A[4] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile06_DEF");
        entry->unk_1A[5] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile10_DEF");
        tile = rand8() % 10;
        rot = rand8() & 3;
        for (i = 0; i < 6; i++) {
            if (kind < 3) {
                func_80032FF8_main(entry->unk_1A[i], rot);
            }
            func_8003302C_main(entry->unk_1A[i], tile);
        }
    } else {
        for (i = 0; i < 6; i++) {
            entry->unk_1A[i] = -1;
        }
        func_8001C814_main(entry->unk_16, 0, 2);
    }
    mp1_block_made = kind - 1;
    combined_board_trace(36, p, kind, 0);
    return 1;
}

// The sound MP1's block kind appears with, as MP1's maker plays each its own (0x7D Plus, 0x7E Minus, 0x7B Speed, 0x7C
// Slow, 0x7A Warp; the die 0x34, which is MP3's 0x102). MP3 has the last three, for blocks of its own that do the same.
// The handle played: MP3's Warp Block item makes the next block during its own scene, and stops its sound.
static s32 mp1_block_sound(s32 kind) {
    switch (kind) {
        case MP1_PLUS:
            return mp1_sound_or(0x7D, 0x102);
        case MP1_MINUS:
            return mp1_sound_or(0x7E, 0x102);
        case MP1_SPEED:
            return HuAudFXPlay(0x110);
        case MP1_SLOW:
            return HuAudFXPlay(0x111);
        case MP1_WARP:
            return HuAudFXPlay(0x10F);
        default:
            return -1;
    }
}

// A die's roll loop started for the block that hangs, if it has none: MP3's Warp Block item ends with it, the next
// block made and settled during its scene. MP3's next is never its own Warp Block, whose roll is silent,
// but MP1's can be (as func_800DAAAC_shared_board_000EE6CC, its kind 5 has none).
RECOMP_PATCH void func_800DAA40_shared_board(s32 p) {
    UnkDiceRelated* entry = &D_800CDBD0_main[p];

    if (entry->unk28 == -1 && entry->unk_0A != 5 && entry->dice->work[0] == 1) {
        entry->unk28 = HuAudFXPlay(0x100);
    }
}

extern u8 D_800CC0C0_main;
extern u8 D_8010570E_shared_board;
extern s32 D_80100D60_shared_board[6]; // the block models, by MP3's kind
extern s32 D_80100D78_shared_board[6]; // their tile animations
extern s32 D_80100D90_shared_board;    // a block made before: its sound plays

RECOMP_PATCH s16 func_800DC128_shared_board(s32 arg0) {
    UnkDiceRelated* entry;
    omObjData* dice;
    f32 chance;
    s8 val;
    s32 rot;
    s32 tile;
    s32 i;
    s16 ret;

    D_80105700_shared_board = 0;
    entry = &D_800CDBD0_main[arg0];

    if (entry->unk_16 != -1) {
        return -1;
    }

    if (entry->rollValueIdx == 0) {
        func_800DBEC0_shared_board(arg0);
    }

    if (entry->unk_09 != -1) {
        entry->unk_0A = entry->unk_09;
        entry->unk_09 = -1;
    } else {
        entry->unk_0A = 0;
        if (GWBoardFlagCheck(0x10) != 0) {
            entry->unk_0A = 3;
            GWBoardFlagClear(0x10);
        }
        if (D_8010570E_shared_board == 2) {
            entry->unk_0A = 2;
        } else if (D_8010570E_shared_board == 3) {
            entry->unk_0A = 4;
            if (entry->rollValueIdx == 0) {
                if (D_800CC0C0_main != 0) {
                    chance = 6.0f;
                } else {
                    chance = 10.0f;
                }
                if (MBRand(chance) == 0) {
                    val = (rand8() % 10) + 1;
                    entry->predecidedRollValue[1] = val;
                    entry->predecidedRollValue[0] = val;
                    D_80105700_shared_board = 1;
                }
            }
        }
        if (GWBoardFlagCheck(0x11) != 0) {
            entry->unk_0A = 5;
        }
    }

    mp1_block_made = -1;
    if (mp1_block_model(arg0, entry)) {
        if (mp1_block_made == MP1_WARP) {
            // MP3's kind for its own Warp Block, whose sounds are MP1's too: none as it hangs, where a die's roll loops
            // (func_800DAAAC_shared_board_000EE6CC, func_800DE8D8_shared_board), and its own at the hit
            // (func_800DCBCC_shared_board).
            entry->unk_0A = 5;
        }
    } else {
        entry->unk_16 = Hu3DModelCreate(DataRead(D_80100D60_shared_board[entry->unk_0A]), 0x6A9);
        func_8001C8A8_main(entry->unk_16, 1);
        Hu3DModelScaleSet(entry->unk_16, 0.0f, 0.0f, 0.0f);
        func_8001C2FC_main(entry->unk_16, 0x20000, 0x20000);

        if (entry->unk_0A != 5) {
            entry->unk_2C = DataRead(D_80100D78_shared_board[entry->unk_0A]);
            entry->unk_1A[0] = HmfAnimCreate(HmfModelData[entry->unk_16].hmf, entry->unk_2C, 0, "tile01_DEF");
            entry->unk_1A[1] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile02_DEF");
            entry->unk_1A[2] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile03_DEF");
            entry->unk_1A[3] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile04_DEF");
            entry->unk_1A[4] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile06_DEF");
            entry->unk_1A[5] = func_80032694_main(HmfModelData[entry->unk_16].hmf, entry->unk_1A[0], 0, "tile10_DEF");

            tile = rand8() % 10;
            rot = rand8() & 3;
            for (i = 0; i < 6; i++) {
                if (entry->unk_0A < 3 && entry->unk_0A >= 0) {
                    func_80032FF8_main(entry->unk_1A[i], rot);
                }
                func_8003302C_main(entry->unk_1A[i], tile);
            }
        } else {
            entry->unk_2C = NULL;
            for (i = 0; i < 6; i++) {
                entry->unk_1A[i] = -1;
            }
            func_8001C814_main(entry->unk_16, 0, 2);
        }
    }

    func_8001C448_main(entry->unk_16);
    func_8001C954_main(entry->unk_16);

    dice = omAddObj(-0x8000, 1, 1, -1, func_800DAAAC_shared_board_000EE6CC);
    entry->dice = dice;
    *dice->model = entry->unk_16;
    omSetStatBit(dice, 0xA0);

    dice->trans.x = GwPlayer[arg0].player_obj->coords.x;
    dice->trans.y = GwPlayer[arg0].player_obj->coords.y + D_80105708_shared_board;
    dice->trans.z = GwPlayer[arg0].player_obj->coords.z;

    if (D_80105700_shared_board == 0) {
        dice->rot.y = -90.0f;
    } else {
        dice->rot.y = 90.0f;
    }
    dice->scale.z = dice->scale.y = dice->scale.x = dice->rot.x = dice->rot.z = 0.0f;
    dice->work[0] = 0;
    dice->work[1] = 0x87;
    dice->work[2] = 0;
    dice->work[3] = arg0;

    entry->unk48 = 1.0f;
    entry->unk40 = 0.0f;
    entry->unk44 = 1.0f;

    D_8010570F_shared_board = 0;
    ret = -1;
    if (D_80100D90_shared_board != 0 && mp1_block_made >= 0) {
        ret = mp1_block_sound(mp1_block_made);
    } else if (D_80100D90_shared_board != 0) {
        switch (entry->unk_0A) {
            case 0:
                ret = HuAudFXPlay(0x102); // (D_8010570F_shared_board is 0 here: MP3's other sound is never played)
                break;
            case 1:
            case 3:
                HuAudFXPlay(0x102);
                break;
            case 2:
                HuAudFXPlay(0x111);
                break;
            case 4:
                HuAudFXPlay(0x110);
                break;
            case 5:
                HuAudFXPlay(0x10F);
                break;
            default:
                HuAudFXPlay(0x10E);
                break;
        }
    }

    D_80100D90_shared_board = 1;
    return ret;
}

RECOMP_PATCH void func_800DBC2C_shared_board_000EF84C(s32 arg0) {
    UnkDiceRelated* entry = &D_800CDBD0_main[arg0];
    s8 forcedRoll;
    s32 i;

    if (entry->unk_0B == 0 && entry->rollValueIdx == 0) {
        func_800DBEC0_shared_board(arg0);
    }
    entry->unk_0B = 0;
    if (D_8010570F_shared_board == 1) {
        do {
            if (entry->predecidedRollValue[entry->rollValueIdx] != 0) {
                entry->rollValue[entry->rollValueIdx] = entry->predecidedRollValue[entry->rollValueIdx];
                entry->predecidedRollValue[entry->rollValueIdx] = 0;
            } else {
                entry->rollValue[entry->rollValueIdx] = (rand8() % 10) + 1;
            }
            for (i = 0; i < 5; i++) {
                if (i == arg0) {
                    continue;
                }
                if (D_800CDBD0_main[i].rollValue[D_800CDBD0_main[i].rollValueIdx] ==
                    entry->rollValue[entry->rollValueIdx]) {
                    break;
                }
            }
        } while (i != 5);
    } else {
        switch (mp1_block_made == MP1_WARP ? 0 : entry->unk_0A) { // MP1's Warp is a plain roll's block (mp1_block_roll)
            case 0:
            case 1:
            case 2:
            case 4:
                forcedRoll = entry->predecidedRollValue[entry->rollValueIdx];
                if (forcedRoll != 0) {
                    entry->rollValue[entry->rollValueIdx] = forcedRoll;
                    entry->predecidedRollValue[entry->rollValueIdx] = 0;
                } else {
                    entry->rollValue[entry->rollValueIdx] = (rand8() % 10) + 1;
                    if (entry->unk_0A == 0 || mp1_block_made == MP1_WARP) {
                        mp1_block_roll(arg0, entry); // a plain die's roll, not a Mushroom's, a Slow's or a forced one
                    }
                }
                // Three alike pay the roller coins, and the Bowser Bomb's Bowser has none to be paid: never his roll.
                while (arg0 == 4 && entry->rollValueIdx == 2 && entry->rollValue[0] == entry->rollValue[1] &&
                       entry->rollValue[0] == entry->rollValue[2]) {
                    entry->rollValue[2] = (rand8() % 10) + 1;
                }
                break;
            case 3:
                entry->rollValue[entry->rollValueIdx] = (rand8() % 3) + 1;
                break;
            case 5:
                entry->rollValue[entry->rollValueIdx] = 0;
                break;
        }
    }
    func_800DB884_shared_board(arg0);
}

// ---- An MP1 Mushroom space without items: MP1's own event (its func_8005727C's case 8, 80057EC0). A Mushroom Block
// comes over the player, who hits it with A (a computer at once), and it is a Mushroom two times in three, which gives
// the player another roll at once, or a Poisonous Mushroom, which costs them their next turn. The block, its pictures,
// sounds and words are MP1's, and the prompt under it.
#define MP1_MUSHROOM_BLOCK 0x2 // its model, and the pictures its faces go through
#define MP1_MUSHROOM_FACES 0xA
#define MP1_MUSHROOM_PICTURE 0xC
#define MP1_POISON_PICTURE 0xD
#define MP1_MUSHROOM_FOUND 0xFF // its sounds
#define MP1_POISON_FOUND 0x100
#define MP1_CHEER 0x451 // Mario's; the others' follow
#define MP1_MOAN 0x44A
#define MP1_POISON_TEXT 0x17B // "You picked a Poisonous Mushroom!"
#define MP1_STILL_SICK 0x17C  // "You're still sick from the Poisonous Mushroom."
// Who misses their next turn, a bit a player, on an MP1 board alone: an MP2 board's byte 9 is FAKE_TOAD.
#define MP1_POISONED (GwSystem.boardData.bytes[9])

extern s32 D_80100F20_shared_board[]; // MP3's prompts' texts: message numbers, or texts
extern void MBMain_0011069C(void);
#define PROMPT_ROLL 2

// The turn goes on from another place of MBMain's: its loop, begun again by a new process as MP3 begins it when the
// board comes back from a minigame, in place of the one running, whose children (the caller, where it is one) go too.
#define TURN_ROLL 0xA // the prompts and the roll
#define TURN_END 7    // the turn's end: the round's minigame, or the next player
static void turn_go_on(Process* main, s32 mode) {
    mbGameMode = mode;
    omAddPrcObj(MBMain_0011069C, 0xEFFF, 0x3000, 0);
    omDelPrcObj(main);
    HuPrcVSleep(); // the caller ends here
}

// A player's voice as MP1 plays its line, MP3's nearest for one who has none there (mp1_cry's way).
static void mp1_voice(s32 player, s32 line, s32 mp3) {
    s32 chr = GwPlayer[player].chr;

    if (chr >= 6 || is_extra(chr) || mp1_sound(line + chr) < 0) {
        HuAudFXPlay(mp3 + chr + 1);
    }
}

// The picture where the block was, as MP1 brings it in: it swings between large and small, less each frame, and rests
// (its 8003F7FC: from 270 degrees, 20 a frame, three times its size, 0.15 less a frame).
static void mp1_picture_in(s32 p, s32 file) {
    f32 angle = 270.0f;
    f32 swing = 3.0f;
    f32 scale;

    sign_shown(p, mp1_block_file(file));
    if (wl_sign == -1) {
        return;
    }
    while (swing > 0.0f) {
        scale = 1.0f + swing * sinf(angle * 0.017453292f);
        HuSprScaleSet(wl_sign, 0, scale, scale);
        angle += 20.0f;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
        swing -= 0.15f;
        HuPrcVSleep();
    }
    HuSprScaleSet(wl_sign, 0, 1.0f, 1.0f);
}

static void mp1_mushroom_block(s32 p) {
    UnkDiceRelated* entry = &D_800CDBD0_main[p];

    void* faces = mp1_block_file(MP1_MUSHROOM_FACES); // the Red and the Poisonous Mushroom, turning, over its star

    block_create_faces(p, mp1_block_file(MP1_MUSHROOM_BLOCK), faces, "starxi_DEF");
    if (faces != NULL && entry->unk_2C != faces) {
        DataClose(faces); // no block made of them
    }
    if (entry->unk_16 == -1) {
        block_create(p, DataRead(MP3_HIDDEN_BLOCK)); // MP1's file not read
    }
}

static void mp1_mushroom_event(s32 p) {
    GW_PLAYER* me = &GwPlayer[p];
    Unk3* prompt;
    s32 roll_text = D_80100F20_shared_board[PROMPT_ROLL];
    s32 poison;
    s32 i;

    if (MP1_POISONED & (1 << p)) {
        return; // MP1's: nothing for one who misses their next turn already
    }
    D_80100F20_shared_board[PROMPT_ROLL] = (s32)"\x21\x10" "Block"; // the A button's picture
    prompt = func_800E210C_shared_board(PROMPT_ROLL, 0xA0, 1);
    mp1_mushroom_block(p);
    HuPrcSleep(20);
    while (!(me->stat & 1) && !(D_800D5558_main[me->pad] & 0x8000)) {
        HuPrcVSleep();
    }
    MBPlayerMotionSet(p, 2, 0);
    func_800EE688_shared_board(me->player_obj, 2.0f, -0.3f);
    HuPrcSleep(5);
    func_800DCBCC_shared_board(p);
    func_800F2388_shared_board(p, -1, 0, 10, 2);
    poison = rand8() % 3 == 0;
    combined_board_trace(137, MBMasuCurGet(), p, poison);
    mp1_sound(poison ? MP1_POISON_FOUND : MP1_MUSHROOM_FOUND);
    if (poison) {
        MBPlayerVibrate(p, 6);
    }
    mp1_picture_in(p, poison ? MP1_POISON_PICTURE : MP1_MUSHROOM_PICTURE);
    for (i = 0; i < 60 && D_800CDBD0_main[p].unk_16 != -1; i++) {
        HuPrcVSleep();
    }
    D_8010570F_shared_board = 0;
    MBHelpWinKill(prompt);
    D_80100F20_shared_board[PROMPT_ROLL] = roll_text;

    if (poison) {
        mp1_say(-1, MP1_POISON_TEXT);
        func_800F2388_shared_board(p, 3, 0, 6, 0);
        HuPrcSleep(9);
        mp1_voice(p, MP1_MOAN, 0x26B);
        MP1_POISONED |= 1 << p;
        sign_shown(-1, NULL);
        HuPrcSleep(40);
        return;
    }
    func_800F2388_shared_board(p, 5, 0, 6, 0);
    HuPrcSleep(12);
    mp1_voice(p, MP1_CHEER, 0x2BD);
    HuPrcSleep(30);
    sign_shown(-1, NULL);
    mp1_turn = 1; // MP1's dice blocks can come on this roll too
    turn_go_on(HuPrcCurrentGet()->relative, TURN_ROLL);
}

// A player who had a Poisonous Mushroom misses this turn: MP1's message, their panel in the colour of the space they
// stand on, for the round's minigame, and the turn ends. In MBMain's own process.
static void mp1_poisoned_turn(void) {
    s32 p = GwSystem.current_player_index;
    GW_PLAYER* me;

    if (!guest_mp1_board() || p >= 4 || !(MP1_POISONED & (1 << p))) {
        return;
    }
    MP1_POISONED &= ~(1 << p);
    combined_board_trace(138, MBMasuCurGet(), p, MP1_POISONED);
    mp1_sound(MP1_POISON_FOUND);
    mp1_say(-1, MP1_STILL_SICK);
    me = MBPlayerGet(p);
    happening_over = 1;
    MBPlayerMasuColorSet(-1, MBMasuGet(MBMasuCurGet())->space_type);
    happening_over = 0;
    MBStatusColorSet(p, me->color);
    turn_go_on(HuPrcCurrentGet(), TURN_END);
}

// A player's turn begins (MBMain's MBMasuEventCall(-5, 7)), before the roll. The first on one of MP3's own boards keeps
// the options with the party: none in Story Mode, whose setup has no rows, or in a party begun before they were there.
// The Event Block is hidden here where it isn't yet, the board's own hidden blocks placed by now.
void mp1_turn_start(void) {
    s32 options = 0;

    mp1_turn = 1;
    if (guest_board() == NULL) {
        if (GwSystem.current_board_index >= OWN_BOARDS) {
            return;
        }
        if (!((u8)OWN_OPTIONS & OWN_OPTIONS_KEPT)) {
            if (GwSystem.current_turn <= 1 && !(GwSystem.playMode & 4)) {
                options = combined_mp1_blocks(0) & (MP1_EVENT_BLOCK | MP1_DICE_BLOCKS);
                if (combined_mp1_blocks(2)) {
                    GwSystem.boardData.bytes[GUEST_SAVE_BYTE] |= NO_BOMB;
                }
                if (combined_mp1_blocks(5)) {
                    options |= OWN_DUELS;
                }
            }
            OWN_OPTIONS = OWN_OPTIONS_KEPT | options;
            MP1_EVENT_SPACE = 0;
            mp1_block_turn = -1;
        }
    }
    if ((MP1_OPTIONS & MP1_EVENT_BLOCK) && MP1_EVENT_SPACE <= 0) {
        mp1_event_block_place(-1);
    }
    mp1_poisoned_turn();
}

// Put on the space of an MP1 board's item shop by a Warp, which ends the turn there, the player gets the shop, then the
// space's own effect, as where a walk ends on it (#770): no step passes it, which is what the shop's event waits for.
static void mp1_warp_shop(s16 space) {
    GuestBoard* g = guest_board();
    s16 before = MBMasuCurGet();
    s32 i;

    if (g == NULL || g->game != GAME_MP1) {
        return;
    }
    for (i = 0; i < g->shops; i++) {
        if (g->addedShopSpace[i] == space) {
            MBMasuCurSet(space);
            GuestShop();
            MBMasuCurSet(before);
            return;
        }
    }
}

// Returns the space a Warp put the player on, -1 none.
s16 mp1_block_after(void) {
    s32 cur = GwSystem.current_player_index;
    s32 kind = mp1_block;
    s16 space;

    mp1_turn = 0;
    mp1_block = -1;
    if (kind < 0 || cur >= 4) {
        return -1;
    }
    combined_board_trace(33, cur, kind, mbWalkNum);
    if (kind == MP1_PLUS) {
        mp1_coins(cur, mbWalkNum);
    } else if (kind == MP1_MINUS && GwPlayer[cur].coin > 0) {
        mp1_coins(cur, -(mbWalkNum < GwPlayer[cur].coin ? mbWalkNum : GwPlayer[cur].coin));
    } else if (kind == MP1_WARP && mp1_warp_to >= 0) {
        mbWalkNum = 0; // MP1's: the player doesn't move after the Warp
        MBItemWarpBlockSwapInit(); // MP3's Warp Block's swap (F5E80.c), as its item's (MB1Ev_ItemWarpBlock)
        MBItemWarpBlockSwapPlayerSet(mp1_warp_to);
        MBItemWarpBlockSwapCreate();
        mp1_warp_to = -1;
        space = mp1_player_space(cur);
        mp1_warp_shop(space);
        return space;
    }
    return -1;
}

// A computer's answer at a station, MP2's (its 801104E0, by the station: 80112780, 801127A4, 801127C8): no with under
// 25 coins; else it rides with the Star at some places (1, 3, 5 or 6 from the first station, 0, 2, 4, 5 or 6 from the
// second, 0 from the third), certain or 7 times in 10 for an easy one; stays with it at others (0; 3; 5 or 6), certain
// or 9 times in 10; and else rides one time in 2.
static s32 wl_station_cpu(s32 stop) {
    static const u8 ride[3] = { 0x6A, 0x75, 0x01 };
    static const u8 stay[3] = { 0x01, 0x08, 0x60 };

    if (GwPlayer[GwSystem.current_player_index].coin < 25) {
        return 1;
    }
    return star_at(ride[stop]) ? mp2_cpu(0, 100, 70) : star_at(stay[stop]) ? mp2_cpu(1, 100, 90) : mp2_cpu(0, 50, 50);
}

// A station (spaces 174, 176, 178), passed with the train there: 5 coins to ride one leg, forward or back, off at the
// station beside its new stop, the walk going on from there. The train runs over who stands on its track. A computer's
// answer is MP2's (wl_station_cpu).
static void WlStation(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 stop = WL_STOP;
    Process* proc;
    Vec to;
    Vec face = { 0.0f, 0.0f, 1.0f }; // the camera's way, whichever way the track runs: MP2's (its 8005670C)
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
    } else if (wl_ask(WL_STATION_SPEAKER, 0x66F, wl_station_cpu(stop)) != 0) {
        wl_say(WL_STATION_SPEAKER, 0x670);
    } else {
        MBCoinChangeCreate(cur, -5);
        MBCoinTakeCreate(cur, -5);
        HuPrcSleep(30);
        to.x = wl_car->coords.x;
        to.y = wl_car->coords.y + 7.0f;
        to.z = wl_car->coords.z;
        mp2_leap(cur, &to, &face, MP2_LEAP, MP2_LEAP_PULL);
        HuPrcSleep(10);
        wl_say(WL_STATION_SPEAKER, 0x671);
        MBStatusHideAll(); // MP2 hides the players' panels for the ride (its 80110AD8 to 80110DB4)
        forward = wl_direction_block(cur);
        wl_say(WL_STATION_SPEAKER, forward ? 0x672 : 0x673);
        wl_direction_shown(-1, 0);
        mask = wl_train_run(forward, cur, cur);
        combined_board_trace(17, stop, forward, mask);
        if (mask != 0) {
            wl_show_hits(mask, MP2_WIPE_CIRCLE);
        }
        wl_say(WL_STATION_SPEAKER, 0x674);
        MBStatusShowAll();
        stop = WL_STOP;
        MBVecDirGet(&me->player_obj->coords, wl_space(wl_stations[stop]), &face);
        guest_arrive(wl_station_at[stop][0], wl_station_at[stop][1], 20);
        mp2_leap(cur, wl_space(wl_stations[stop]), &face, MP2_LEAP, MP2_LEAP_PULL);
    }
    func_800DB884_shared_board(cur);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// The happening (its ? spaces): the train runs on a leg, over anyone on its track, the lander too. MP2 closes on its
// question mark and opens on the train with it (its 80110F78's wipe type 4), where MP3's stripes crossed it in bands.
static void wl_happening(void) {
    u32 mask;

    wl_wipe_out(MP2_WIPE_WHAT);
    MBStatusHideAll(); // MP2 hides the players' panels for the ride (its 80110FF4 to 801110A4)
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(&wl_engine->coords);
    MBCameraPos3DSet(&wl_engine->coords);
    HuPrcSleep(5);
    wl_wipe_in(MP2_WIPE_WHAT);
    mask = wl_train_run(1, -1, -1);
    combined_board_trace(18, WL_STOP, 1, mask);
    if (mask != 0) {
        wl_show_hits(mask, MP2_WIPE_WHAT);
    } else {
        wl_wipe_out(MP2_WIPE_WHAT);
        MBStatusShowAll();
        wl_camera_back();
        wl_wipe_in(MP2_WIPE_WHAT);
    }
}

// The Hootenanny (space 171, passed): 20 coins to bring every other player to it. A computer pays as MP2's does (its
// 8010FB50's 801126BC): with the Star at place 3 an easy one one time in 10, another never; else one time in 5, or 1 in
// 20. MP2's table would have it pay more often with another player near the Star, but its test for that (its 0xE) never
// passes, so those rows are left out.
// The Hootenanny's guests walking up, MP2's (8010FF80 to 80110184), where MP3's stripes cut to them on the space: the
// others set down at space 76, up the road from the bar, each at its own corner of it (MP2's 8011271C, 7 off on x and
// z), and walked over 60 frames to the same corner of the payer's space, the payer to its first corner over 10.
#define WL_HOOTENANNY_FROM 76
static const f32 wl_hootenanny_off[4][2] = { { -7.0f, 7.0f }, { -7.0f, -7.0f }, { 7.0f, -7.0f }, { 7.0f, 7.0f } };

static void wl_hootenanny_gather(s32 cur) {
    Vec from[4];
    Vec to[4];
    s32 frames[4];
    Vec* here = wl_space(MBMasuLinkMasuIdGet(GwPlayer[cur].clink, GwPlayer[cur].cidx));
    Vec* there = wl_space(WL_HOOTENANNY_FROM);
    s32 corner = 1;
    s32 p;
    s32 k;

    for (p = 0; p < 4; p++) {
        Object* o = GwPlayer[p].player_obj;
        s32 c = p == cur ? 0 : corner++;

        if (p == cur) {
            HuVecCopy3F(&from[p], &o->coords);
        } else {
            HuVecCopy3F(&from[p], there);
            from[p].x += wl_hootenanny_off[c][0];
            from[p].z += wl_hootenanny_off[c][1];
            HuVecCopy3F(&o->coords, &from[p]);
        }
        HuVecCopy3F(&to[p], here);
        to[p].x += wl_hootenanny_off[c][0];
        to[p].z += wl_hootenanny_off[c][1];
        frames[p] = p == cur ? 10 : 60;
        MBVecDirGet(&from[p], &to[p], &o->rot);
        guest_player_motion(p, 1, 2);
    }
    for (k = 1; k <= 60; k++) {
        for (p = 0; p < 4; p++) {
            Object* o = GwPlayer[p].player_obj;
            f32 t;

            if (k > frames[p]) {
                continue;
            }
            t = (f32)k / frames[p];
            o->coords.x = from[p].x + (to[p].x - from[p].x) * t;
            o->coords.y = from[p].y + (to[p].y - from[p].y) * t;
            o->coords.z = from[p].z + (to[p].z - from[p].z) * t;
            if (k == frames[p]) {
                guest_player_motion(p, 0, 2);
            }
        }
        HuPrcVSleep();
    }
    HuPrcSleep(10);
}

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
    } else if (wl_ask(WL_HOOTENANNY_SPEAKER, 0xEF, star_at(0x08) ? mp2_cpu(0, 0, 10) : mp2_cpu(0, 5, 20)) != 0) {
        wl_say(WL_HOOTENANNY_SPEAKER, 0xF1);
    } else {
        MBCoinChangeCreate(cur, -20);
        MBCoinTakeCreate(cur, -20);
        HuPrcSleep(30);
        wl_say(WL_HOOTENANNY_SPEAKER, 0xF2);
        wl_hootenanny_gather(cur);
        combined_board_trace(19, cur, me->clink, me->cidx);
        wl_say(WL_HOOTENANNY_SPEAKER, 0xF3);
        // MP2's (its 8011025C on): everyone cheers; its circle closes (801102C0), the others are put on the space
        // before the payer's, headed for it, standing, laid out as MP3 lays out players who share one (801102F4), and
        // it opens (801103CC) on the one who paid alone on the space, sat dazed (motion 4).
        for (p = 0; p < 4; p++) {
            guest_player_motion(p, 5, 2);
            guest_voice(0x103, p);
        }
        HuPrcSleep(60);
        wl_wipe_out(MP2_WIPE_CIRCLE);
        for (p = 0; p < 4; p++) {
            if (p != cur) {
                MBMoveMasuSet(p, me->clink, me->cidx > 0 ? me->cidx - 1 : me->cidx);
            }
        }
        for (p = 0; p < 4; p++) {
            MBPlayerPosFixSet(p, 0);
            guest_player_motion(p, p == cur ? 4 : -1, 2);
        }
        HuPrcSleep(15);
        wl_wipe_in(MP2_WIPE_CIRCLE);
        guest_voice(0xFC, cur);
        HuPrcSleep(60);
        MBPlayerMotionSet(cur, -1, 2);
    }
    func_800DB884_shared_board(cur);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// ---- DK's Jungle Adventure's own (MP1's overlay at 0x2418A0, its board's): three Whomps, each blocking one of a fork's
// two paths, which a player passes for 10 coins; two gates a player with 20 coins opens; and the boulder (its ? spaces),
// which runs down whoever stands on its path. MP1's as MP3 code on MP3's rules, their text MP1's own. Its Koopa (a
// coin bonus at the start, GuestMp1Koopa) and Bowser's visit (GuestMp1BowserDk) are MP1's own.
#define DK_JUNGLE 2
#define DK_WHOMPS ((u8)GwSystem.boardData.bytes[16]) // each Whomp's place (bit w): 1 blocking its fork's right path

static const s16 dk_whomp_at[3] = { 116, 126, 133 };                // its fork's space, which it faces
static const s8 dk_whomp_paths[3][2] = { { 1, 3 }, { 14, 15 }, { 5, 6 } };
static const s16 dk_whomp_place[3][2] = { { 0x68, 0x65 }, { 0x66, 0x6C }, { 0x67, 0x5E } }; // blocking left, right
// Passing a path's first space: the Whomp moves to block it (space, Whomp, place).
static const s16 dk_whomp_pass[6][3] = { { 69, 0, 1 }, { 72, 0, 0 }, { 56, 1, 1 }, { 66, 1, 0 }, { 26, 2, 1 }, { 37, 2, 0 } };

static const s16 dk_gate_at[2] = { 122, 123 };                      // the space before it
static const s8 dk_gate_paths[2][2] = { { 0xB, 0xA }, { 8, 0x10 } }; // through it, past it
static const s16 dk_gate_stand[2] = { 0x64, 0x63 };

#define DK_BOULDER_PATH 17 // the boulder's path, past the ? spaces it is on, to its end (space 73)
#define DK_BOULDER_TRACK 12 // where it rolls (spaces 0 to 7), above that path

static Object* dk_whomp[3];
static Object* dk_gate[2];
static f32 dk_gate_full[2];
static f32 dk_gate_to[2];
static s32 dk_gate_sound[2] = { -1, -1 }; // a moving gate's MP1 sound (a loop, mp1_sound), -1 none
static s32 dk_moving;

// A guest model at a scale of its own (MP1 sets its pieces' after making them); dk_model_as as guest_model_as.
static Object* dk_model_as(s32 index, u32 data, f32 scale) {
    Object* o = guest_model_as(index, data);

    if (o != NULL) {
        o->scale.x *= scale;
        o->scale.y *= scale;
        o->scale.z *= scale;
    }
    return o;
}

static Object* dk_model(s32 index, f32 scale) {
    return dk_model_as(index, 0, scale);
}

static Vec* dk_whomp_to(s32 w) {
    return wl_space(dk_whomp_place[w][(DK_WHOMPS >> w) & 1]);
}

s32 func_8001F1FC_main(void*, s32);
void func_8002D4B8_main(s16);
#define DK_WHOMP_WALK 0x00000068 // the Whomp's walk: model 0xA's motion list at MP1's 0x800F9984 ({1, 0x68})
#define DK_WHOMP_TURN 10         // MP1's move (0x800F8114): a turn to its place, the walk there, a turn back to its fork
#define DK_WHOMP_STEPS 25

static s8 dk_whomp_phase[3]; // 0 still, 1 turning to its place, 2 walking there, 3 turning to its fork
static s8 dk_whomp_frame[3];
static Vec dk_whomp_from[3];
static Vec dk_whomp_dest[3];
static f32 dk_whomp_yaw[3];  // the turn's start
static f32 dk_whomp_turn[3]; // and its size, the short way
static s16 dk_whomp_motion[3] = { -1, -1, -1 };

static void dk_whomp_turn_to(s32 w, Vec* place) {
    Object* o = dk_whomp[w];
    Vec dir;
    f32 turn;

    MBVecDirGet(&o->coords, place, &dir);
    dk_whomp_yaw[w] = guest_yaw(&o->rot);
    turn = guest_yaw(&dir) - dk_whomp_yaw[w];
    while (turn > 180.0f) {
        turn -= 360.0f;
    }
    while (turn < -180.0f) {
        turn += 360.0f;
    }
    dk_whomp_turn[w] = turn;
}

// A motion of the guest's own (id: its dir << 16 | file) put on a board model, looped, as its games' MBMotionSet(model,
// 0, 2) of a model made with that motion does: read from the guest's file, whose load lets it go, as magma_erupt's.
// Returns it for guest_motion_end, -1 for none.
static s16 guest_motion_start(Object* o, s32 id) {
    GuestBoard* g = guest_board();
    void* file = g != NULL ? guest_file(g->fs, (id >> 16) & 0x3FFF, id & 0xFFFF) : NULL;
    s16 model = o->omObj1->model[0];
    s16 motion;

    if (file == NULL) {
        return -1;
    }
    motion = func_8001F1FC_main(file, 8);
    func_8001F304_main(model, motion);
    func_8001C814_main(model, -1, 2);
    return motion;
}

// The model's own motion again, and that one let go.
static void guest_motion_end(Object* o, s16 motion) {
    if (motion < 0) {
        return;
    }
    if (o->unk44 >= 0) {
        MBMotionSet(o, -1, 2);
    } else {
        func_8001F304_main(o->omObj1->model[0], 0xFF);
    }
    func_8002D4B8_main(motion);
}

static void dk_whomp_walk(s32 w, s32 on) {
    if (on) {
        dk_whomp_motion[w] = guest_motion_start(dk_whomp[w], DK_WHOMP_WALK);
    } else {
        guest_motion_end(dk_whomp[w], dk_whomp_motion[w]);
        dk_whomp_motion[w] = -1;
    }
}

// A Whomp's move to its place, MP1's (0x800F8114): its walk, turning to the place over 10 frames, walking there in a
// line over 25, turning back to its fork over 10. Returns 1 while it moves.
static s32 dk_whomp_step(s32 w) {
    Object* o = dk_whomp[w];
    Vec* fork = wl_space(dk_whomp_at[w]);
    f32 t;

    switch (dk_whomp_phase[w]) {
    case 0:
        if (HuVecDistance(dk_whomp_to(w), &o->coords) <= 0.5f) {
            face_to(o, fork);
            return 0;
        }
        HuVecCopy3F(&dk_whomp_from[w], &o->coords);
        HuVecCopy3F(&dk_whomp_dest[w], dk_whomp_to(w));
        dk_whomp_turn_to(w, &dk_whomp_dest[w]);
        dk_whomp_walk(w, 1);
        dk_whomp_phase[w] = 1;
        dk_whomp_frame[w] = 0;
        return 1;
    case 1:
    case 3:
        t = (f32)++dk_whomp_frame[w] / DK_WHOMP_TURN;
        guest_face(o, dk_whomp_yaw[w] + dk_whomp_turn[w] * t);
        if (dk_whomp_frame[w] < DK_WHOMP_TURN) {
            return 1;
        }
        dk_whomp_frame[w] = 0;
        if (dk_whomp_phase[w] == 1) {
            dk_whomp_phase[w] = 2;
            return 1;
        }
        face_to(o, fork);
        dk_whomp_walk(w, 0);
        dk_whomp_phase[w] = 0;
        return HuVecDistance(dk_whomp_to(w), &o->coords) > 0.5f; // sent elsewhere meanwhile: again
    default:
        t = (f32)++dk_whomp_frame[w] / DK_WHOMP_STEPS;
        o->coords.x = dk_whomp_from[w].x + (dk_whomp_dest[w].x - dk_whomp_from[w].x) * t;
        o->coords.y = dk_whomp_from[w].y + (dk_whomp_dest[w].y - dk_whomp_from[w].y) * t;
        o->coords.z = dk_whomp_from[w].z + (dk_whomp_dest[w].z - dk_whomp_from[w].z) * t;
        if (dk_whomp_frame[w] == DK_WHOMP_STEPS) {
            dk_whomp_turn_to(w, fork);
            dk_whomp_phase[w] = 3;
            dk_whomp_frame[w] = 0;
        }
        return 1;
    }
}

// The board's moving pieces: each Whomp walks to its place, then faces its fork; each gate rises or sinks to its height.
static void dk_mover(void) {
    s32 busy = 1;
    s32 w;

    while (busy) {
        busy = 0;
        for (w = 0; w < 3; w++) {
            if (dk_whomp[w] != NULL && dk_whomp_step(w)) {
                busy = 1;
            }
        }
        for (w = 0; w < 2; w++) {
            Object* o = dk_gate[w];
            f32 step = dk_gate_full[w] * 0.05f;

            if (o == NULL || o->scale.y == dk_gate_to[w]) {
                continue;
            }
            if (o->scale.y < dk_gate_to[w]) {
                o->scale.y = o->scale.y + step < dk_gate_to[w] ? o->scale.y + step : dk_gate_to[w];
            } else {
                o->scale.y = o->scale.y - step > dk_gate_to[w] ? o->scale.y - step : dk_gate_to[w];
            }
            if (o->scale.y == dk_gate_to[w]) { // MP1's gate stops with 0x93 (its move's 0x92 loops till then)
                mp1_sound_stop(&dk_gate_sound[w], 0x92);
                mp1_sound(0x93);
            }
            busy = 1;
        }
        HuPrcVSleep();
    }
    dk_moving = 0;
    omDelPrcObj(NULL);
}

static void dk_move(void) {
    if (!dk_moving) {
        dk_moving = 1;
        omAddPrcObj(dk_mover, 0x4800, 0, 0);
    }
}

static void dk_move_wait(void) {
    dk_move();
    while (dk_moving) {
        HuPrcVSleep();
    }
}

static void dk_turn_to(s16 space) {
    Process* proc;

    func_800DBEC0_shared_board(GwSystem.current_player_index);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, space);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
}

static void dk_turn_back(void) {
    Process* proc;

    func_800DB884_shared_board(GwSystem.current_player_index);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// A computer player's way at a Whomp's fork, MP1's (its tables at 0x800F8ADC, 0x800F8C74 and 0x800F8D7C): by where the
// Whomp stands, where the Star is (by its place's number), their coins and the steps left; the answer is MP1's way, 0
// or 1, which for the third Whomp is dk_whomp_paths' other. Taking the blocked way, it pays, as MP1's do.
static s32 dk_whomp_cpu(s32 w) {
    s32 coins = GwPlayer[GwSystem.current_player_index].coin;
    s32 right = (DK_WHOMPS >> w) & 1;

    if (w == 0) {
        if (!right) {
            if (star_at(0x7E)) {
                return mp1_cpu(1, 100, 90);
            }
            if (coins >= 30) {
                return mp1_cpu(0, 95, 80);
            }
            if (coins >= 20) {
                return steps_in(0xF) ? mp1_cpu(0, 95, 80) : mp1_cpu(0, 60, 60);
            }
            return steps_in(0xF) ? mp1_cpu(0, 70, 70) : mp1_cpu(0, 20, 40);
        }
        if (star_at(0x01)) {
            return mp1_cpu(0, 100, 80);
        }
        if (star_at(0x02)) {
            if (coins >= 40) {
                return mp1_cpu(1, 100, 80);
            }
            if (coins >= 30) {
                return mp1_cpu(1, 95, 70);
            }
            if (coins >= 20) {
                return steps_in(0x3F) ? mp1_cpu(1, 80, 60) : mp1_cpu(1, 30, 50);
            }
            return steps_in(0x3F) ? mp1_cpu(1, 70, 50) : mp1_cpu(1, 30, 40);
        }
        if (star_at(0x04)) {
            if (coins >= 40) {
                return mp1_cpu(1, 100, 90);
            }
            if (coins >= 30) {
                return mp1_cpu(1, 95, 80);
            }
            if (coins >= 20) {
                return steps_in(0x1F) ? mp1_cpu(1, 80, 60) : mp1_cpu(1, 40, 50);
            }
            return steps_in(0x1F) ? mp1_cpu(1, 70, 50) : mp1_cpu(1, 30, 50);
        }
        return coins >= 20 ? mp1_cpu(1, 95, 70) : mp1_cpu(1, 80, 60);
    }
    if (w == 1) {
        if (right) {
            if (star_at(0x04)) {
                if (coins >= 30) {
                    return steps_in(0x18) ? mp1_cpu(1, 20, 30) : mp1_cpu(1, 100, 80);
                }
                return steps_in(0x7) ? mp1_cpu(1, 95, 80) : mp1_cpu(1, 30, 40);
            }
            if (star_at(0x02)) {
                return mp1_cpu(0, 100, 80);
            }
            if (star_at(0x01)) {
                return steps_in(0x118) ? mp1_cpu(1, 50, 50) : mp1_cpu(1, 0, 40);
            }
            return steps_in(0x200) ? mp1_cpu(1, 70, 60) : mp1_cpu(1, 0, 40);
        }
        if (star_at(0x04)) {
            if (coins >= 20) {
                return mp1_cpu(1, 100, 80);
            }
            return steps_in(0x7) ? mp1_cpu(1, 100, 80) : mp1_cpu(1, 40, 70);
        }
        if (star_at(0x02)) {
            if (coins >= 30) {
                return mp1_cpu(0, 100, 80);
            }
            if (coins >= 20) {
                return steps_in(0xF) ? mp1_cpu(0, 100, 70) : mp1_cpu(0, 40, 60);
            }
            return steps_in(0xF) ? mp1_cpu(0, 90, 70) : mp1_cpu(0, 30, 50);
        }
        if (star_at(0x01)) {
            return steps_in(0x1FF) ? mp1_cpu(0, 5, 20) : mp1_cpu(0, 50, 50);
        }
        return steps_in(0x118) ? mp1_cpu(0, 80, 70) : mp1_cpu(0, 5, 20);
    }
    if (!right) {
        if (star_at(0x20)) {
            return mp1_cpu(0, 95, 80);
        }
        if (star_at(0x40)) {
            if (coins >= 30) {
                return mp1_cpu(1, 100, 80);
            }
            if (coins >= 20) {
                return steps_in(0x7F) ? mp1_cpu(1, 100, 80) : mp1_cpu(1, 30, 50);
            }
            return steps_in(0x7F) ? mp1_cpu(1, 100, 80) : mp1_cpu(1, 20, 40);
        }
        return coins >= 55 ? mp1_cpu(1, 70, 60) : coins >= 30 ? mp1_cpu(1, 50, 40) : mp1_cpu(1, 20, 30);
    }
    if (star_at(0x20)) {
        if (coins >= 30) {
            return mp1_cpu(0, 100, 80);
        }
        if (coins >= 20) {
            return steps_in(0x3) ? mp1_cpu(0, 100, 80) : mp1_cpu(0, 20, 40);
        }
        return steps_in(0x3) ? mp1_cpu(0, 95, 80) : mp1_cpu(0, 10, 30);
    }
    return star_at(0x40) ? mp1_cpu(1, 95, 80) : mp1_cpu(0, 20, 40);
}

// MP1's own scene for a Whomp in the way (combined_mp1_play_passes, the Whomp's index | its place << 4, MP1's
// boardWork[15] and boardWork[w]): close up on the Whomp, who asks 10 coins to step aside and takes them (MP1's 0x47,
// which its board plays with 10 coins and the blocked path picked). Its View map shows MP3's map and it asks again, as
// MP1's.
#define MP1_SCENE_WHOMP_DK 0x47
#define MP1_WHOMP_PAID 0x800 // combined_mp1_scene's: the Whomp was paid (its place, MP1's boardWork[w], turned)
#define MP1_WHOMP_MAP 0x1000 // and: it was asked for the map
void scene_map(void);

// That scene for Whomp w: combined_mp1_play_passes's value, 0 if it was not played (no MP1).
static s32 dk_whomp_scene(s32 w) {
    s32 played;

    while (1) {
        played = combined_mp1_play_passes(MP1_SCENE_WHOMP_DK, GwSystem.current_player_index,
                                          w | ((DK_WHOMPS >> w) & 1) << 4);
        if (!(played & MP1_WHOMP_MAP)) {
            return played;
        }
        scene_map();
    }
}

// A Whomp's fork (passed): its free path, or with 10 coins the path it blocks, paid for, the Whomp stepping aside.
// The asking is MP1's own scene where MP1 is there (dk_whomp_scene), else the Whomp's window on the board.
static void DkWhomp(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 w;
    s32 blocked;
    s32 free;
    s32 path;
    s32 played;

    for (w = 0; w < 3 && dk_whomp_at[w] != space; w++) {
    }
    if (w == 3 || cur >= 4) {
        return;
    }
    blocked = dk_whomp_paths[w][(DK_WHOMPS >> w) & 1];
    free = dk_whomp_paths[w][((DK_WHOMPS >> w) & 1) ^ 1];
    combined_board_trace(22, space, blocked, me->coin);
    if (me->coin < 10) {
        dk_turn_to(dk_whomp_place[w][(DK_WHOMPS >> w) & 1]);
        mp1_sound(0x8F);
        wl_say(CHAR_WHOMP, 0x18B);
        dk_turn_back();
        MBMoveNextMasuSet(-1, free, 0);
        return;
    }
    path = guest_choose_cpu(dk_whomp_paths[w][0], dk_whomp_paths[w][1],
                            me->stat & 1 ? dk_whomp_cpu(w) ^ (w == 2) : 0);
    if (path != blocked) {
        return;
    }
    dk_turn_to(dk_whomp_place[w][(DK_WHOMPS >> w) & 1]);
    if ((played = dk_whomp_scene(w)) != 0) {
        combined_board_trace(22, space, played, me->coin);
        if (played & MP1_WHOMP_PAID) {
            GwSystem.boardData.bytes[16] = DK_WHOMPS ^ (1 << w);
            dk_move_wait();
            MBMoveNextMasuSet(-1, blocked, 0);
        } else {
            MBMoveNextMasuSet(-1, free, 0);
        }
    } else if (wl_ask(CHAR_WHOMP, 0x187, 0) == 0) {
        MBCoinChangeCreate(cur, -10);
        MBCoinTakeCreate(cur, -10);
        HuPrcSleep(30);
        wl_say(CHAR_WHOMP, 0x188);
        GwSystem.boardData.bytes[16] = DK_WHOMPS ^ (1 << w);
        dk_move_wait();
        MBMoveNextMasuSet(-1, blocked, 0);
    } else {
        wl_say(CHAR_WHOMP, 0x189);
        MBMoveNextMasuSet(-1, free, 0);
    }
    dk_turn_back();
}

// A path's first space past a Whomp's fork (passed): the Whomp moves behind the player, to block that path.
static void DkWhompPass(void) {
    s16 space = MBMasuCurGet();
    s32 i;

    for (i = 0; i < 6; i++) {
        if (dk_whomp_pass[i][0] == space) {
            s32 w = dk_whomp_pass[i][1];

            GwSystem.boardData.bytes[16] = (DK_WHOMPS & ~(1 << w)) | (dk_whomp_pass[i][2] << w);
            dk_move();
            return;
        }
    }
}

// A gate's move to its height: MP1's sound for it, 5 frames in, as MP1's (0x800F8DC8, 0x800F8EBC).
static void dk_gate_move(s32 g, f32 to) {
    HuPrcSleep(5);
    mp1_sound_stop(&dk_gate_sound[g], 0x92);
    dk_gate_sound[g] = mp1_sound(0x92);
    dk_gate_to[g] = to;
}

// A gate (the space before it, passed): with 20 coins it opens and the player picks a way, through it or past it;
// without, the way past it. Nothing is paid.
static void DkGate(void) {
    GW_PLAYER* me = &GwPlayer[GwSystem.current_player_index];
    s16 space = MBMasuCurGet();
    s32 g = space == dk_gate_at[1];

    combined_board_trace(23, space, g, me->coin);
    if (GwSystem.current_player_index >= 4) {
        return;
    }
    if (me->coin < 20) {
        dk_turn_to(dk_gate_stand[g]);
        wl_say(-1, 0x186);
        dk_turn_back();
        MBMoveNextMasuSet(-1, dk_gate_paths[g][1], 0);
        return;
    }
    dk_gate_move(g, 0.0f);
    dk_move_wait();
    guest_choose(dk_gate_paths[g][0], dk_gate_paths[g][1]);
    dk_gate_move(g, dk_gate_full[g]);
    dk_move();
}

// The boulder (every ? space's, landed on), MP1's own (its overlay's func_800F8A00 and the run, func_800F869C): it
// rolls down its track at 20 a frame, faced down it, and bounds once in place at its sixth space, turning there to its
// last stretch; it doesn't spin, MP1 turns it about nothing but its yaw. Each player on its path faces it until it
// comes within 310 of their space, then cries and runs ahead of it at 20 a frame, faced the way they run, along the
// path: a jump from space 124 to 125, a stop at 36 to look back at it, and past the path's end on over the bridge to
// the next space on path 9 (63, dk_bridge), where they stand. A player other than the current one runs beside the
// path, at MP1's place for them (dk_beside). With nobody on the path, nothing happens. Every player on it runs
// (guest_player_motion): MP1's SetPlayerAnimation animates the current player alone, its others small stiff figures
// there, and MP3's full models slid along the path standing.
#define DK_SPEED 20.0f
#define DK_DROP 13       // frames into the fade in that the boulder starts to roll: MP1 counts 30 from the event's start,
                         // its camera's process fading out (16) and in meanwhile, so it is off before the fade is done
#define DK_JUMP_FROM 124 // the space the run jumps from, to the next
#define DK_LOOK_BACK 36  // the space the run stops at, turned to the boulder

static Vec dk_zero;
static const s8 dk_beside[4][2] = { { -60, -60 }, { 60, -60 }, { -60, 60 }, { 60, 60 } }; // x, z
static struct {
    s8 at;     // where on the path, -1 off it
    s8 state;  // 0 waiting, 1 running, 2 looking back, 3 there
    s8 wait;   // a look back's frames left
    s8 air;    // in a jump
    f32 v;     // a jump's speed up
    f32 h;     // and height
} dk_run[4];

// A face turned from where it faces to the way from a to b, on the ground (rot's y kept 0).
static void dk_face(Object* o, Vec* a, Vec* b) {
    Vec from = *a;
    Vec to = *b;

    from.y = to.y = 0.0f;
    if (HuVecDistance(&from, &to) > 0.01f) {
        MBVecDirGet(&from, &to, &o->rot);
    }
}

// Where the run ends, over the bridge: the space after the path's last on path 9 (MP1's chain 9, its 73, 63 and 52:
// 63), or the path's last where path 9 has none after it.
static s16 dk_bridge(void) {
    s32 n = D_80105218_shared_board[DK_BOULDER_PATH].chainIndicies;
    s16 last = MBMasuLinkMasuIdGet(DK_BOULDER_PATH, n - 1);
    s32 i;

    for (i = 0; i + 1 < D_80105218_shared_board[9].chainIndicies; i++) {
        if (MBMasuLinkMasuIdGet(9, i) == last) {
            return MBMasuLinkMasuIdGet(9, i + 1);
        }
    }
    return last;
}

// Where a runner runs next: the path's next space, or after its last, path 9's second; beside it for all but the
// current player. 0 at the end.
static s32 dk_run_to(s32 p, Vec* to) {
    s32 n = D_80105218_shared_board[DK_BOULDER_PATH].chainIndicies;
    s16 space;

    if (dk_run[p].at + 1 < n) {
        space = MBMasuLinkMasuIdGet(DK_BOULDER_PATH, dk_run[p].at + 1);
    } else if (dk_run[p].at + 1 == n) {
        space = dk_bridge();
    } else {
        return 0;
    }
    HuVecCopy3F(to, wl_space(space));
    if (p != GwSystem.current_player_index) {
        to->x += dk_beside[p][0];
        to->z += dk_beside[p][1];
    }
    return 1;
}

static s16 dk_run_space(s32 p) {
    return MBMasuLinkMasuIdGet(DK_BOULDER_PATH, dk_run[p].at);
}

// One frame of each runner: the waiting ones faced to the boulder, the running ones on.
static void dk_run_step(u32 mask, Object* boulder) {
    s32 n = D_80105218_shared_board[DK_BOULDER_PATH].chainIndicies;
    s32 p;

    for (p = 0; p < 4; p++) {
        Object* o = GwPlayer[p].player_obj;
        Vec at;
        Vec to;
        f32 d;

        if (!(mask & (1 << p))) {
            continue;
        }
        if (dk_run[p].state == 0) {
            if (boulder == NULL) {
                continue;
            }
            dk_face(o, &o->coords, &boulder->coords);
            if (HuVecDistance(&boulder->coords, wl_space(dk_run_space(p))) < 310.0f) {
                dk_run[p].state = 1;
                mp1_cry(p); // as the boulder nears
                MBPlayerVibrate(p, 3);
                guest_player_motion(p, 1, 2);
            }
            continue;
        }
        if (dk_run[p].state == 2) {
            // MP1's look back: idle, turned to the boulder over 8 frames, 30 more, then on.
            if (dk_run[p].wait > 30 && boulder != NULL) {
                Vec want;
                Vec here = o->coords;
                Vec there = boulder->coords;
                f32 t = 1.0f / (dk_run[p].wait - 30);

                here.y = there.y = 0.0f;
                if (HuVecDistance(&here, &there) > 0.01f) {
                    MBVecDirGet(&here, &there, &want);
                    want.x = o->rot.x + (want.x - o->rot.x) * t;
                    want.z = o->rot.z + (want.z - o->rot.z) * t;
                    dk_face(o, &dk_zero, &want);
                }
            }
            if (--dk_run[p].wait <= 0) {
                dk_run[p].state = 1;
                guest_player_motion(p, 1, 2);
            }
            continue;
        }
        if (dk_run[p].state != 1 || !dk_run_to(p, &to)) {
            continue;
        }
        HuVecCopy3F(&at, &o->coords);
        at.y -= dk_run[p].h;
        dk_face(o, &at, &to);
        d = HuVecDistance(&to, &at);
        if (d < DK_SPEED) {
            HuVecCopy3F(&at, &to);
            dk_run[p].at++;
            if (dk_run[p].at >= n) {
                dk_run[p].state = 3;
                guest_player_motion(p, -1, 2);
            } else if (dk_run_space(p) == DK_JUMP_FROM) {
                dk_run[p].air = 1;
                dk_run[p].v = 40.0f;
                guest_player_motion(p, 2, 0);
            } else if (dk_run_space(p) == DK_LOOK_BACK) {
                dk_run[p].state = 2;
                dk_run[p].wait = 38;
                guest_player_motion(p, -1, 2);
            }
        } else {
            at.x += (to.x - at.x) * DK_SPEED / d;
            at.y += (to.y - at.y) * DK_SPEED / d;
            at.z += (to.z - at.z) * DK_SPEED / d;
        }
        if (dk_run[p].air) {
            dk_run[p].v -= 5.0f;
            dk_run[p].h += dk_run[p].v;
            if (dk_run[p].h < 0.0f) {
                dk_run[p].h = dk_run[p].v = 0.0f;
                dk_run[p].air = 0;
                guest_player_motion(p, 1, 2);
            }
        }
        at.y += dk_run[p].h;
        HuVecCopy3F(&o->coords, &at);
    }
}

static void dk_happening(void) {
    s16 space = MBMasuCurGet();
    s32 n = D_80105218_shared_board[DK_BOULDER_PATH].chainIndicies;
    Object* boulder;
    u32 mask = 0;
    s32 roll;
    s32 left;
    s32 i;
    s32 k;
    s32 p;

    for (p = 0; p < 4; p++) {
        s16 at = MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx);

        dk_run[p].at = -1;
        dk_run[p].state = 0;
        dk_run[p].air = 0;
        dk_run[p].v = dk_run[p].h = 0.0f;
        for (i = 0; i < n; i++) {
            if (MBMasuLinkMasuIdGet(DK_BOULDER_PATH, i) == at) {
                dk_run[p].at = i;
                mask |= 1 << p;
                break;
            }
        }
    }
    combined_board_trace(24, space, mask, 0);
    if (mask == 0) {
        wl_say(-1, 0x194);
        return;
    }
    boulder = dk_model(0x26, 0.8f);
    if (boulder == NULL) {
        return;
    }
    HuVecCopy3F(&boulder->coords, wl_space(MBMasuLinkMasuIdGet(DK_BOULDER_TRACK, 0)));
    dk_face(boulder, &boulder->coords, wl_space(MBMasuLinkMasuIdGet(DK_BOULDER_TRACK, 1)));
    wl_fade_out();
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(&boulder->coords);
    MBCameraPos3DSet(&boulder->coords);
    HuPrcSleep(5);
    WipeCreateIn(0, 16);
    for (k = 0; k < DK_DROP; k++) {
        dk_run_step(mask, boulder);
        HuPrcVSleep();
    }
    roll = mp1_sound(0x8B); // MP1's roll, a loop, cut while it bounds (0x8D as it leaves the ground and lands)
    left = D_80105218_shared_board[DK_BOULDER_TRACK].chainIndicies;
    for (i = 1; i < left; i++) {
        Vec* to = wl_space(MBMasuLinkMasuIdGet(DK_BOULDER_TRACK, i));

        dk_face(boulder, &boulder->coords, to);
        for (;;) {
            f32 d = HuVecDistance(to, &boulder->coords);

            if (d < DK_SPEED) {
                HuVecCopy3F(&boulder->coords, to);
            } else {
                boulder->coords.x += (to->x - boulder->coords.x) * DK_SPEED / d;
                boulder->coords.y += (to->y - boulder->coords.y) * DK_SPEED / d;
                boulder->coords.z += (to->z - boulder->coords.z) * DK_SPEED / d;
            }
            dk_run_step(mask, boulder);
            HuPrcVSleep();
            if (d < DK_SPEED) {
                break;
            }
        }
        if (i == 6 && i + 1 < left) {
            // MP1's bound at its sixth space, in place (up at 38, down at 2 a frame, 38 frames), turning meanwhile
            // over 20 frames to its last stretch.
            Vec ground = boulder->coords;
            Vec face0 = boulder->rot;
            Vec face1;
            f32 v = 38.0f;
            f32 h = 0.0f;

            dk_face(boulder, &ground, wl_space(MBMasuLinkMasuIdGet(DK_BOULDER_TRACK, i + 1)));
            face1 = boulder->rot;
            mp1_sound(0x8D);
            mp1_sound_stop(&roll, 0x8B);
            for (k = 1;; k++) {
                if (k <= 20) {
                    Vec mid;

                    mid.x = face0.x + (face1.x - face0.x) * k / 20.0f;
                    mid.y = 0.0f;
                    mid.z = face0.z + (face1.z - face0.z) * k / 20.0f;
                    dk_face(boulder, &dk_zero, &mid);
                }
                v -= 2.0f;
                h += v;
                if (h < 0.0f) {
                    h = 0.0f;
                }
                boulder->coords.y = ground.y + h;
                dk_run_step(mask, boulder);
                HuPrcVSleep();
                if (h <= 0.0f) {
                    break;
                }
            }
            boulder->rot = face1;
            mp1_sound(0x8D);
            roll = mp1_sound(0x8B);
        }
    }
    mp1_sound_stop(&roll, 0x8B);
    MBModelKill(boulder);
    // Whoever it hasn't reached runs too, and all on to path 9's second space.
    for (p = 0; p < 4; p++) {
        if ((mask & (1 << p)) && dk_run[p].state == 0) {
            dk_run[p].state = 1;
            guest_player_motion(p, 1, 2);
        }
    }
    for (k = 0; k < 600; k++) {
        s32 busy = 0;

        dk_run_step(mask, NULL);
        for (p = 0; p < 4; p++) {
            busy |= (mask & (1 << p)) && dk_run[p].state != 3;
        }
        HuPrcVSleep();
        if (!busy && k >= 30) {
            break;
        }
    }
    wl_fade_out();
    for (p = 0; p < 4; p++) {
        if (mask & (1 << p)) {
            guest_player_motion(p, -1, 2);
            for (i = 0; i < D_80105218_shared_board[9].chainIndicies; i++) {
                if (MBMasuLinkMasuIdGet(9, i) == dk_bridge()) {
                    MBMoveMasuSet(p, 9, i);
                    break;
                }
            }
        }
    }
    for (p = 0; p < 4; p++) {
        if (mask & (1 << p)) {
            MBPlayerPosFixSet(p, 0);
        }
    }
    guest_make_room(0); // and any on the bridge's space already
    combined_board_trace(25, space, mask, dk_bridge());
    wl_camera_back();
    wl_fade_in();
}

static void dk_setup(GuestBoard* g) {
    s32 w;

    for (w = 0; w < 3; w++) {
        dk_whomp[w] = dk_model(0xA, 0.8f);
        dk_whomp_phase[w] = 0;
        dk_whomp_motion[w] = -1;
        if (dk_whomp[w] != NULL) {
            HuVecCopy3F(&dk_whomp[w]->coords, dk_whomp_to(w));
            face_to(dk_whomp[w], wl_space(dk_whomp_at[w]));
        }
    }
    for (w = 0; w < 2; w++) {
        dk_gate[w] = guest_model(0x29);
        dk_gate_full[w] = dk_gate_to[w] = dk_gate[w] != NULL ? dk_gate[w]->scale.y : 0.0f;
        dk_gate_sound[w] = -1;
        if (dk_gate[w] != NULL) {
            HuVecCopy3F(&dk_gate[w]->coords, wl_space(dk_gate_stand[w]));
            face_to(dk_gate[w], wl_space(dk_gate_at[w]));
        }
    }
    dk_moving = 0;
    guest_happening = dk_happening;
    combined_board_trace(13, DK_WHOMPS, dk_whomp[0] != NULL, dk_gate[0] != NULL);
}

// ---- Yoshi's Tropical Island's own (MP1's overlay at 0x246DF0, its board's): two islands, the star's place on one, Toad
// beside it, and Bowser's on the other; two Thwomps, each at the bridge to the other island, which a player crosses
// paying more than its toll (the toll then what was paid); and the swap (its ? spaces), Toad and Bowser trading islands,
// which is the only way the star moves (MP1's: buying it leaves it where it is). MP1's as MP3 code on MP3's rules, their
// text MP1's own. Its Koopa (a coin bonus at the start, GuestMp1Koopa), its Boo and Bowser's place are MP1's own. (YOSHI_ISLAND, its guest_read, is defined at MB1Ev_StarNextPos.)
// The star's place (0: the left island's, space 74; 1: the right's, 76), MP1's island state, which starts at 1: kept
// flipped in boardData (cleared at the party's start; Chilly uses [0] to [3], GUEST_OPTIONS the last, Western Land [16], DK [17]).
#define YTI_STAR ((GwSystem.boardData.bytes[14] & 1) ^ 1)
#define YTI_TOLL(t) ((u8)GwSystem.boardData.bytes[12 + (t)]) // each Thwomp's toll, MP1's boardWork[0] and [1]
#define YTI_TOLL_MAX 50                                       // MP1's most a player pays

static const s16 yti_fork[2] = { 72, 77 };              // each Thwomp's fork: the end of a path, passed
static const s8 yti_paths[2][2] = { { 1, 0 }, { 3, 2 } }; // its free path (the same island), its bridge's
static const s16 yti_thwomp_at[2] = { 56, 57 };
static const s16 yti_bridge[2] = { 50, 37 };            // each bridge's path's first space
static const s16 yti_place[2] = { 74, 76 };             // the star's or Bowser's place on each island
static const s16 yti_stand[2] = { 58, 59 };             // Toad's or Bowser's stand beside it (D_800F8058)
static const s16 yti_cheeps[7] = { 0x43, 0x42, 0x45, 0x40, 0x41, 0x44, 0x46 }; // model 0x75's, D_800F8068
static const f32 yti_cheep_yaw[7] = { 16.0f, 70.0f, 130.0f, 50.0f, 270.0f, 300.0f, 200.0f };   // D_800F8078

extern Object* D_8011FA70_ChillyWaters; // the star's Toad (MB1_StarGuideCreate's)

static Object* yti_thwomp[2];
static f32 yti_thwomp_to[2];   // its height over its space: up while a player crosses its bridge
static f32 yti_thwomp_fall[2]; // its speed down
static Object* yti_bowser;
static s32 yti_moving;

// MP1's Thwomp up over its bridge: 200 (its units, 1000 here) over its space. MP1's toll scene (0x4D) raises it 10 a
// frame for 20 frames, and its bridge's first space (0x800F7B4C) drops it, from still, 10 a frame faster each frame (a
// slam of six frames): 50 here, MP1's units being a fifth of these.
#define YTI_THWOMP_UP 1000.0f
#define YTI_THWOMP_RISE 50.0f
#define YTI_THWOMP_PULL 50.0f

static void yti_mover(void) {
    s32 busy = 1;
    s32 t;

    while (busy) {
        busy = 0;
        for (t = 0; t < 2; t++) {
            Object* o = yti_thwomp[t];
            f32 to;

            if (o == NULL) {
                continue;
            }
            to = wl_space(yti_thwomp_at[t])->y + yti_thwomp_to[t];
            if (o->coords.y < to) {
                o->coords.y = o->coords.y + YTI_THWOMP_RISE < to ? o->coords.y + YTI_THWOMP_RISE : to;
                yti_thwomp_fall[t] = 0.0f;
                busy = 1;
            } else if (o->coords.y > to) {
                yti_thwomp_fall[t] += YTI_THWOMP_PULL;
                o->coords.y = o->coords.y - yti_thwomp_fall[t] > to ? o->coords.y - yti_thwomp_fall[t] : to;
                busy = 1;
            } else {
                yti_thwomp_fall[t] = 0.0f;
            }
        }
        HuPrcVSleep();
    }
    yti_moving = 0;
    omDelPrcObj(NULL);
}

static void yti_move_wait(s32 wait) {
    if (!yti_moving) {
        yti_moving = 1;
        omAddPrcObj(yti_mover, 0x4800, 0, 0);
    }
    while (wait && yti_moving) {
        HuPrcVSleep();
    }
}

// MP1's message with its number (a toll) where MP1's code puts one (its 0x11, MP3's insert 0).
static char yti_number[16];

static void yti_window(s32 id, s32 n) {
    combined_board_message(id | 0x10000, wl_text);
    sprintf(yti_number, "%d", (int)n);
    MBDlgWinInsertCreate(CHAR_THWOMP, (s32)wl_text, (s32)yti_number, 0, 0, 0, 0);
}

// A computer player's way at a Thwomp's fork (0 the free path, 1 the bridge), MP1's (its tables at 0x800F83A0 and
// 0x800F84C0): by the steps left, the Star's island, their coins over the toll and their place. Each row of chances is
// by place, the others' then an easy computer's.
#define YTI_LEFT(n) (1u << ((n) - 1))
#define YTI_BY(answer, ...) mp1_cpu_by_rank(answer, (const u8[]){ __VA_ARGS__ })

static s32 yti_thwomp_cpu(s32 t) {
    s32 over = GwPlayer[GwSystem.current_player_index].coin - YTI_TOLL(t);
    s32 star = YTI_STAR;

    if (t == 1) {
        if (steps_in(YTI_LEFT(5))) {
            return star != 0 ? YTI_BY(0, 50, 70, 60, 70, 70, 70, 80, 70) : YTI_BY(0, 40, 30, 50, 40, 70, 60, 80, 60);
        }
        if (star != 0) {
            return mp1_cpu(0, 95, 95);
        }
        return over >= 10 ? YTI_BY(1, 95, 90, 90, 90, 80, 90, 70, 90) : YTI_BY(1, 95, 90, 90, 90, 70, 90, 60, 90);
    }
    if (steps_in(YTI_LEFT(2))) {
        return star == 0 ? mp1_cpu(0, 10, 30) : YTI_BY(0, 50, 30, 60, 40, 90, 60, 100, 70);
    }
    if (steps_in(YTI_LEFT(4))) {
        return star != 0 ? YTI_BY(0, 20, 30, 10, 20, 0, 10, 0, 10) : YTI_BY(0, 50, 50, 40, 50, 30, 50, 30, 50);
    }
    if (steps_in(YTI_LEFT(6))) {
        if (star != 0) {
            return YTI_BY(0, 60, 50, 70, 60, 90, 70, 100, 90);
        }
        return over >= 20   ? YTI_BY(1, 70, 60, 80, 70, 90, 70, 100, 80)
               : over >= 10 ? YTI_BY(1, 60, 80, 70, 60, 70, 70, 80, 70)
                            : YTI_BY(1, 60, 60, 60, 50, 50, 50, 50, 50);
    }
    if (steps_in(YTI_LEFT(10))) {
        if (star == 0) {
            return YTI_BY(0, 85, 85, 90, 90, 95, 90, 100, 95);
        }
        return over >= 40   ? YTI_BY(1, 90, 90, 80, 80, 70, 70, 65, 70)
               : over >= 20 ? YTI_BY(1, 90, 90, 80, 80, 60, 60, 50, 60)
               : over >= 10 ? YTI_BY(1, 80, 80, 70, 70, 60, 60, 50, 60)
                            : YTI_BY(1, 70, 60, 50, 40, 40, 30, 45, 30);
    }
    if (star == 0) {
        return mp1_cpu(0, 100, 100);
    }
    return over >= 20   ? YTI_BY(1, 95, 95, 100, 90, 100, 100, 100, 100)
           : over >= 10 ? YTI_BY(1, 90, 90, 95, 90, 95, 90, 95, 90)
                        : YTI_BY(1, 90, 90, 90, 90, 90, 90, 95, 90);
}

// What a computer player pays to cross, MP1's (overlay 0x4D's): the toll and 1 to 4 more, more the more coins it has
// over the toll, an easy computer less; 50 at most, and no more than it has.
static s32 yti_pay_cpu(s32 t) {
    s32 toll = YTI_TOLL(t);
    s32 coins = GwPlayer[GwSystem.current_player_index].coin;
    s32 r = mp1_roll();
    s32 pay;

    if (GwPlayer[GwSystem.current_player_index].cpu_difficulty == 0) {
        pay = coins > toll + 20 ? (r < 80 ? 1 : r < 95 ? 2 : 3) : 1;
    } else if (coins > toll + 40) {
        pay = r < 60 ? 1 : r < 80 ? 2 : r < 90 ? 3 : 4;
    } else if (coins > toll + 20) {
        pay = r < 70 ? 1 : r < 90 ? 2 : 3;
    } else {
        pay = r < 80 ? 1 : r < 95 ? 2 : 3;
    }
    pay += toll;
    pay = pay < YTI_TOLL_MAX ? pay : YTI_TOLL_MAX;
    return pay < coins ? pay : coins;
}

// MP1's own scene for a Thwomp's toll (combined_mp1_play_passes, the Thwomp | its tolls << 1 and << 7, MP1's
// boardWork[2], [0] and [1]): close up on the Thwomp, who asks more than its toll, has the player pick how much (50 at
// most; a computer player's MP1's own) and takes it (MP1's 0x4D, which its board plays with the bridge picked and the
// coins for it). Its See Map shows MP3's map and it asks again, as MP1's.
#define MP1_SCENE_THWOMP_YOSHI 0x4D
#define MP1_THWOMP_PAID 0x800 // combined_mp1_scene's: the Thwomp was paid, its toll now in the low byte
#define MP1_THWOMP_MAP 0x1000 // and: it was asked for the map
// And its ? spaces' happening (MP1's 0x4E, YOSHI_ISLAND its island before it): Bubba's trick, Toad and Bowser trading
// islands, told in MP1's own words before the island Toad leaves.
#define MP1_SCENE_HAPPENING_YOSHI 0x4E

static s32 yti_asking; // the Thwomp whose scene is playing, for yti_scene_over

// That scene for Thwomp t: combined_mp1_play_passes's value, 0 if it was not played (no MP1).
static s32 yti_thwomp_scene(s32 t) {
    s32 played;

    yti_asking = t;
    while (1) {
        played = combined_mp1_play_passes(MP1_SCENE_THWOMP_YOSHI, GwSystem.current_player_index,
                                          t | YTI_TOLL(0) << 1 | YTI_TOLL(1) << 7);
        if (!(played & MP1_THWOMP_MAP)) {
            return played;
        }
        scene_map();
    }
}

// A Thwomp's fork (passed): its free path, or with more coins than its toll, its bridge, paid for. The asking is MP1's
// own scene where MP1 is there (yti_thwomp_scene), the toll then what was paid. Else it is the Thwomp's window on the
// board: MP1 has the player pick how much (more than the toll, 50 at most), and the toll is that from then on; MP3 has
// no such picker, so the least is paid, the toll one more each crossing (MP1's 50 its most). A computer player picks
// its way as MP1's do (yti_thwomp_cpu), and on the board its amount (yti_pay_cpu).
static void YtiThwomp(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 t = space == yti_fork[1];
    s32 pay;
    s32 ret;
    s32 played;

    if ((!t && space != yti_fork[0]) || cur >= 4) {
        return;
    }
    pay = YTI_TOLL(t) + 1 < YTI_TOLL_MAX ? YTI_TOLL(t) + 1 : YTI_TOLL_MAX;
    combined_board_trace(28, space, pay, me->coin);
    if (me->coin < pay) {
        dk_turn_to(yti_thwomp_at[t]);
        yti_window(pay == YTI_TOLL_MAX ? 0x1B8 : 0x1B5, pay);
        func_800EC9DC_shared_board();
        MBDlgWinClose();
        MBDlgWinKill();
        dk_turn_back();
        MBMoveNextMasuSet(-1, yti_paths[t][0], 0);
        return;
    }
    if (guest_choose_cpu(yti_paths[t][0], yti_paths[t][1], me->stat & 1 ? yti_thwomp_cpu(t) != 0 : 0) !=
        yti_paths[t][1]) {
        return;
    }
    dk_turn_to(yti_thwomp_at[t]);
    if ((played = yti_thwomp_scene(t)) != 0) {
        combined_board_trace(28, space, played, me->coin);
        if (played & MP1_THWOMP_PAID) {
            pay = played & 0xFF;
            GwSystem.boardData.bytes[12 + t] = pay < YTI_TOLL_MAX ? pay : YTI_TOLL_MAX - 1;
            MBMoveNextMasuSet(-1, yti_paths[t][1], 0); // the Thwomp up already (yti_scene_over)
        } else {
            MBMoveNextMasuSet(-1, yti_paths[t][0], 0);
        }
        dk_turn_back();
        return;
    }
    if (me->stat & 1) {
        pay = yti_pay_cpu(t);
    }
    while (1) {
        yti_window(pay == YTI_TOLL_MAX ? 0x1B7 : 0x1AF, pay);
        ret = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, 0);
        MBDlgWinClose();
        MBDlgWinKill();
        if (ret != 2) {
            break;
        }
        MB1_MapScroll();
    }
    if (ret == 0) {
        MBCoinChangeCreate(cur, -pay);
        MBCoinTakeCreate(cur, -pay);
        HuPrcSleep(30);
        wl_say(CHAR_THWOMP, 0x1B1);
        GwSystem.boardData.bytes[12 + t] = pay < YTI_TOLL_MAX ? pay : YTI_TOLL_MAX - 1;
        yti_thwomp_to[t] = YTI_THWOMP_UP;
        yti_move_wait(1);
        MBMoveNextMasuSet(-1, yti_paths[t][1], 0);
    } else {
        wl_say(CHAR_THWOMP, 0x1B3);
        MBMoveNextMasuSet(-1, yti_paths[t][0], 0);
    }
    combined_board_trace(28, space, ret, YTI_TOLL(t));
    dk_turn_back();
}

// A bridge's first space (passed): the Thwomp comes down behind the player.
static void YtiThwompClose(void) {
    s16 space = MBMasuCurGet();
    s32 t;

    for (t = 0; t < 2; t++) {
        if (yti_bridge[t] == space && yti_thwomp_to[t] != 0.0f) {
            yti_thwomp_to[t] = 0.0f;
            yti_move_wait(0);
        }
    }
}

// An island's place (passed): the star's, Toad's Star there (GuestStar); else Bowser's visit, MP1's own
// (mp1_bowser_visit).
static void YtiPlace(void) {
    s16 space = MBMasuCurGet();

    if (space == yti_place[YTI_STAR]) {
        GuestStar();
        return;
    }
    mp1_face(yti_stand[YTI_STAR ^ 1]);
    mp1_bowser_visit(MP1_SCENE_BOWSER_YOSHI);
}

// The star at its island's place, as Chilly Waters' star code reads it: the stars' order is the places', the current
// the island's (MB1Ev_StarNextPos leaves it be on this board).
static void yti_star_set(void) {
    s32 i;

    for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
        GwSystem.star_spawn_indices[i] = i < 2 ? i : 1;
    }
    GwSystem.current_star_spawn = YTI_STAR;
}

// A model turned to face a space, as MP1 turns its own. The island's two Yoshis (0x72, 0x73) are low shells made to be
// seen from the front only: turned away, MP3 culls their back faces and they drew as scraps of colour (#108).
static void yti_face(Object* o, s16 space) {
    face_to(o, wl_space(space));
}

// Toad and Bowser traded (the star from island from): the star's place on Toad's island now, and the two at each
// other's stand if snap (else there already), Bowser facing its place and Toad the screen, as he was made: his tilt
// back towards the camera (guest_toad_face) is his model's own, which his facing doesn't turn, so Toad turned to the
// place lay on his side (#228).
static void yti_swap(s32 from, s32 snap) {
    Object* toad = D_8011FA70_ChillyWaters;

    GwSystem.boardData.bytes[14] ^= 1;
    MBMasuTypeSet(yti_place[from], 0);
    yti_star_set();
    MB1Ev_StarMasuInit();
    func_800EBDAC_shared_board(); // the spaces drawn by their types again: the star's where it is now
    if (toad != NULL) {
        if (snap) {
            HuVecCopy3F(&toad->coords, wl_space(yti_stand[from ^ 1]));
        }
        guest_face(toad, 0.0f);
    }
    if (yti_bowser != NULL) {
        if (snap) {
            HuVecCopy3F(&yti_bowser->coords, wl_space(yti_stand[from]));
        }
        yti_face(yti_bowser, yti_place[from]);
    }
}

// MP1's scene over (chance_time.c's guest_scene_play), before the board opens again: as MP1's board comes back, a
// Thwomp paid is up over its bridge, and after the trick Toad and Bowser are on each other's island.
void yti_scene_over(s32 scene, s32 played) {
    if (scene == MP1_SCENE_HAPPENING_YOSHI) {
        yti_swap(YTI_STAR, 1);
        return;
    }
    if (scene == MP1_SCENE_THWOMP_YOSHI && (played & MP1_THWOMP_PAID)) {
        yti_thwomp_to[yti_asking] = YTI_THWOMP_UP;
        if (yti_thwomp[yti_asking] != NULL) {
            yti_thwomp[yti_asking]->coords.y = wl_space(yti_thwomp_at[yti_asking])->y + YTI_THWOMP_UP;
        }
    }
}

// The swap (every ? space's, landed on): Toad and Bowser trade islands, and the star moves to Toad's island. It is
// MP1's own scene where MP1 is there (its 0x4E, yti_scene_over making the trade). Else they fly over the sea to each
// other's stand: MP1 has a Cheep Cheep carry Toad; here they leap. Toad is the star's guide MP3 puts at its stand
// (MB1_StarGuideCreate's, its first in D_8011FA70).
static void yti_happening(void) {
    s32 from = YTI_STAR;
    Object* toad = D_8011FA70_ChillyWaters;
    Vec toad_at;
    Vec bowser_at;
    Vec* toad_to = wl_space(yti_stand[from ^ 1]);
    Vec* bowser_to = wl_space(yti_stand[from]);
    s32 k;

    combined_board_trace(29, MBMasuCurGet(), from, toad != NULL);
    if (combined_mp1_play_passes(MP1_SCENE_HAPPENING_YOSHI, GwSystem.current_player_index, from) != 0) {
        combined_board_trace(29, MBMasuCurGet(), YTI_STAR, GwSystem.current_star_spawn);
        return;
    }
    wl_fade_out();
    if (toad != NULL) {
        MBCameraFocusModeSet(4);
        MBCameraFocusVecSet(&toad->coords);
        MBCameraPos3DSet(&toad->coords);
    }
    HuPrcSleep(5);
    wl_fade_in();
    HuPrcSleep(20);
    HuAudFXPlay(0xB2);
    if (toad != NULL) {
        HuVecCopy3F(&toad_at, &toad->coords); // he leaps facing the screen, tilted as he stands (yti_swap)
    }
    if (yti_bowser != NULL) {
        HuVecCopy3F(&bowser_at, &yti_bowser->coords);
        MBVecDirGet(&bowser_at, bowser_to, &yti_bowser->rot);
    }
    for (k = 1; k <= 90; k++) {
        f32 t = k / 90.0f;
        f32 hop = 4.0f * t * (1.0f - t) * 150.0f;

        if (toad != NULL) {
            toad->coords.x = toad_at.x + (toad_to->x - toad_at.x) * t;
            toad->coords.y = toad_at.y + (toad_to->y - toad_at.y) * t + hop;
            toad->coords.z = toad_at.z + (toad_to->z - toad_at.z) * t;
        }
        if (yti_bowser != NULL) {
            yti_bowser->coords.x = bowser_at.x + (bowser_to->x - bowser_at.x) * t;
            yti_bowser->coords.y = bowser_at.y + (bowser_to->y - bowser_at.y) * t + hop;
            yti_bowser->coords.z = bowser_at.z + (bowser_to->z - bowser_at.z) * t;
        }
        HuPrcVSleep();
    }
    HuAudFXPlay(0xAC);
    yti_swap(from, 0);
    HuPrcSleep(20);
    wl_say(-1, 0x1C3);
    wl_fade_out();
    wl_camera_back();
    wl_fade_in();
    combined_board_trace(29, MBMasuCurGet(), YTI_STAR, GwSystem.current_star_spawn);
}

static void yoshi_island_setup(GuestBoard* g) {
    Object* o;
    s32 i;

    for (i = 0; i < 2; i++) {
        yti_thwomp[i] = guest_model(0xD);
        yti_thwomp_to[i] = 0.0f;
        if (yti_thwomp[i] != NULL) {
            HuVecCopy3F(&yti_thwomp[i]->coords, wl_space(yti_thwomp_at[i]));
        }
    }
    yti_bowser = guest_model(0x3B);
    if (yti_bowser != NULL) {
        HuVecCopy3F(&yti_bowser->coords, wl_space(yti_stand[YTI_STAR ^ 1]));
        yti_face(yti_bowser, yti_place[YTI_STAR ^ 1]);
    }
    // The islands' own pieces, where MP1 places them.
    if ((o = guest_model(0x72)) != NULL) {
        HuVecCopy3F(&o->coords, wl_space(0x3D));
        yti_face(o, 0x3C);
    }
    if ((o = guest_model(0x73)) != NULL) {
        HuVecCopy3F(&o->coords, wl_space(0x3C));
        yti_face(o, 0x3D);
    }
    for (i = 0; i < 7; i++) {
        if ((o = guest_model(0x75)) != NULL) {
            HuVecCopy3F(&o->coords, wl_space(yti_cheeps[i]));
            guest_face(o, yti_cheep_yaw[i]);
        }
    }
    yti_moving = 0;
    guest_happening = yti_happening;
    combined_board_trace(13, YTI_STAR, YTI_TOLL(0) | YTI_TOLL(1) << 8, yti_thwomp[0] != NULL && yti_bowser != NULL);
}

// ---- Peach's Birthday Cake's own (MP1's overlay at 0x2455C0, its board's): its fourteen ? spaces, each a Piranha
// Plant's spot, which a player landing on plants for 30 coins and which then takes a star from whoever else lands
// there; and the Flower Lottery at its fork (space 81), a Goomba's four seeds, one a winner, which sends a player on to
// Toad (a loser) or on the detour (the winner). MP1's as MP3 code on MP3's rules, their text MP1's own. Its Koopa (a
// coin bonus at the start, GuestMp1Koopa) and Bowser's visit on the detour (GuestMp1BowserPeach) are MP1's own.
//
// What it keeps between turns is boardData's (saved with the party and cleared at its start): each spot's owner, 3 bits
// (the player's index + 1, 0 none) from bit 3 * spot of bytes 10 to 15, and the lottery in byte 16. Chilly Waters' own
// use [0] to [3], GUEST_SAVE_BYTE is 17, and Western Land's and DK's byte 16 is free here, as one guest board plays a
// party.
#define PEACH_CAKE 3
#define PEACH_SPOTS 14
#define PEACH_LOTTERY_AT 81
#define PEACH_GOOMBA_AT 69
#define PEACH_LOTTERY ((u8)GwSystem.boardData.bytes[16]) // its seeds taken (bits 0 to 3), the winner (4, 5), and 0x40
                                                          // once drawn

static const s16 peach_spot_at[PEACH_SPOTS] = { 22, 33, 55, 56, 2, 3, 6, 7, 12, 13, 14, 15, 18, 19 };
static const s16 peach_pot_at[PEACH_SPOTS] = { 70, 71, 72, 73, 74, 75, 59, 60, 61, 62, 63, 64, 65, 66 };
static const s8 peach_plant_x[PEACH_SPOTS] = { -80, -80, -80, -80, -80, -80, 80, 80, 70, 80, 80, 80, 80, 80 };
// Each sign's lean to a side in degrees, MP1's table (0x800F7BB8 in its overlay).
static const s8 peach_plant_lean[PEACH_SPOTS] = { 15, 6, 10, 15, 10, 13, -10, -15, -10, -15, -10, -10, 10, -10 };
// Each player's plant, by MP3's character: MP1's six (its models 0x1D to 0x22, the sign on each its character's face).
// Waluigi's and Daisy's are their own signs (guest.signs, made from Mario's, src/combined.cpp's board_signs) made as
// Wario's and Peach's are, or those two's as they are where theirs could not be made.
static const u8 peach_plant_model[8] = { 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x21, 0x1F };

static Object* peach_flower[PEACH_SPOTS];
// The frame each spot's flower starts its rocking at, MP1's (its table at 0x800F7AE4, which func_800F6FBC gives its
// 80025CA8, MP3's func_8001C6A8_main), so the plants of a board don't rock in step.
static const u8 peach_flower_start[PEACH_SPOTS] = { 0, 60, 100, 20, 40, 10, 50, 110, 30, 50, 20, 70, 90, 10 };
static Object* peach_plant[PEACH_SPOTS];
static Object* peach_goomba;

static s32 peach_owner(s32 spot) {
    s32 owner = 0;
    s32 i;

    for (i = 0; i < 3; i++) {
        s32 bit = spot * 3 + i;
        owner |= ((u8)GwSystem.boardData.bytes[10 + bit / 8] >> (bit % 8) & 1) << i;
    }
    return owner - 1;
}

static void peach_owner_set(s32 spot, s32 p) {
    s32 i;

    for (i = 0; i < 3; i++) {
        s32 bit = spot * 3 + i;
        u8* b = (u8*)&GwSystem.boardData.bytes[10 + bit / 8];

        *b = (*b & ~(1 << (bit % 8))) | (((p + 1) >> i & 1) << (bit % 8));
    }
}

// A spot's flower (MP1's 0x23) in its place, and its owner's sign beside it, as MP1 stands it (0x800F7178 in its
// overlay): towards the camera wherever the ? space is, leaned back 30 degrees and to its side. The sign is made to be
// seen from the front only, so one turned to a ? space behind it wasn't there to see (#481).
static void peach_spot_show(s32 spot) {
    s32 owner = peach_owner(spot);
    Vec* pot = wl_space(peach_pot_at[spot]);
    Object* o;
    s32 chr;

    if (owner < 0 || owner >= 4) {
        return;
    }
    chr = GwPlayer[owner].chr & 7;
    if (peach_flower[spot] == NULL && (o = dk_model(0x23, 0.8f)) != NULL) {
        HuVecCopy3F(&o->coords, pot);
        func_8001C6A8_main(o->omObj1->model[0], peach_flower_start[spot]);
        peach_flower[spot] = o;
    }
    if (peach_plant[spot] == NULL
        && (o = dk_model_as(peach_plant_model[chr], chr >= 6 ? guest.signs[chr - 6] : 0, 0.8f)) != NULL) {
        o->coords.x = pot->x + peach_plant_x[spot];
        o->coords.y = pot->y;
        o->coords.z = pot->z + 70.0f;
        guest_face(o, 0.0f);
        o->omObj1->rot.x = -30.0f; // MP3's update of a board model sets only y, from its facing
        o->omObj1->rot.z = peach_plant_lean[spot];
        peach_plant[spot] = o;
    }
}

// A Piranha Plant's spot (a ? space, landed on): with no plant, 30 coins plant one; on another's, it takes a star.
// A computer player's answer at a free spot (0 plants, 1 not), MP1's (overlay 0x4A's): two turns or more from the
// end, by the player's place, where the spot is and their coins; on the second-last turn, only when the richest rival
// is 40 coins behind or 50 ahead; on the last, never.
static const u8 peach_plant_chance[2][18] = {
    { 60, 70, 70, 95, 80, 80, 60, 70, 80, 60, 70, 70, 70, 80, 80, 60, 70, 80 }, // an easy computer's
    { 70, 85, 95, 50, 60, 70, 80, 90, 100, 80, 90, 100, 70, 80, 90, 85, 95, 100 },
};

static s32 peach_plant_cpu(s32 spot) {
    s32 cur = GwSystem.current_player_index;
    s32 coins = GwPlayer[cur].coin;
    s32 left = GwSystem.total_turns - GwSystem.current_turn;
    s32 rank;
    s32 rich = 0;
    s32 i;

    if (left >= 2) {
        rank = mp1_rank(cur);
        i = (rank == 0 ? 0 : rank <= 2 ? 1 : 2) + (spot < 5 ? 0 : spot < 9 ? 3 : 6) + (coins >= 60 ? 9 : 0);
        return mp1_roll() < peach_plant_chance[GwPlayer[cur].cpu_difficulty != 0][i] ? 0 : 1;
    }
    if (left == 1) {
        for (i = 0; i < 4; i++) {
            if (i != cur && GwPlayer[i].coin > rich) {
                rich = GwPlayer[i].coin;
            }
        }
        return rich <= coins - 40 || rich >= coins + 50 ? 0 : 1;
    }
    return 1;
}

// MP1's own scenes for a pot (combined_mp1_play_passes, its pot's index and owner + 1 << 4): its planting, where the
// plant grows (its See Map answer shows MP3's map and it asks again, as MP1's), and its robbing, where the owner's plant
// bites the one on the space for a Star. Each pot's index is MP1's (boardWork[14]).
#define MP1_SCENE_PEACH_PLANT 0x4A
#define MP1_SCENE_PEACH_STEAL 0x4C
#define MP1_PEACH_PLANTED 0x800 // combined_mp1_scene's: the pot was planted
#define MP1_PEACH_MAP 0x1000    // and: the planting was asked for the map
void scene_map(void);


// One of them for the one on the space at spot, owner the pot's (-1 none): combined_mp1_play_passes's value, 0 if it
// was not played.
static s32 peach_scene(s32 scene, s32 spot, s32 owner) {
    s32 played;

    while (1) {
        played = combined_mp1_play_passes(scene, GwSystem.current_player_index, spot | (owner + 1) << 4);
        if (!(played & MP1_PEACH_MAP) || scene != MP1_SCENE_PEACH_PLANT) {
            return played;
        }
        scene_map();
    }
}

static void peach_happening(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 spot;
    s32 owner;
    s32 played;

    for (spot = 0; spot < PEACH_SPOTS && peach_spot_at[spot] != space; spot++) {
    }
    owner = spot < PEACH_SPOTS ? peach_owner(spot) : -1;
    combined_board_trace(28, space, spot, owner);
    if (spot == PEACH_SPOTS || cur >= 4) {
        wl_say(-1, 0x1A4);
        return;
    }
    dk_turn_to(peach_pot_at[spot]);
    if (owner < 0) {
        if (me->coin < 30) {
            wl_say(-1, 0x1A4);
        } else if ((played = peach_scene(MP1_SCENE_PEACH_PLANT, spot, -1)) != 0) {
            if (played & MP1_PEACH_PLANTED) {
                peach_owner_set(spot, cur);
                peach_spot_show(spot);
            }
            combined_board_trace(37, space, played, spot);
        } else if (wl_ask(-1, 0x1A3, me->stat & 1 ? peach_plant_cpu(spot) : 0) == 0) {
            MBCoinChangeCreate(cur, -30);
            MBCoinTakeCreate(cur, -30);
            HuPrcSleep(30);
            peach_owner_set(spot, cur);
            peach_spot_show(spot);
            if (peach_plant[spot] != NULL) {
                f32 full = peach_plant[spot]->scale.y;
                s32 k;

                for (k = 1; k <= 20; k++) {
                    peach_plant[spot]->scale.y = full * k / 20;
                    HuPrcVSleep();
                }
            }
            wl_say(-1, 0x198);
            wl_say(-1, 0x199);
        } else {
            wl_say(-1, 0x197);
        }
    } else if (owner == cur) {
        wl_say(-1, 0x1A6);
    } else if (me->star <= 0) {
        wl_say(-1, 0x1A5);
    } else if ((played = peach_scene(MP1_SCENE_PEACH_STEAL, spot, owner)) != 0) {
        combined_board_trace(29, space, played, owner);
    } else {
        // Without MP1, on the board: the plant snaps at the player and the star is its owner's.
        Object* o = peach_plant[spot];

        if (o != NULL) {
            Vec home;
            Vec* at = &me->player_obj->coords;
            Vec to;

            HuVecCopy3F(&home, &o->coords);
            to.x = home.x + (at->x - home.x) * 0.6f;
            to.y = home.y;
            to.z = home.z + (at->z - home.z) * 0.6f;
            wl_jump(o, &to, 12, 20.0f);
            MBPlayerVibrate(cur, 3);
            MBPlayerMotionSet(-1, 1, 2);
            HuPrcSleep(20);
            wl_jump(o, &home, 12, 20.0f);
            guest_face(o, 0.0f);
            MBPlayerMotionSet(-1, -1, 2);
        }
        me->star--;
        if (GwPlayer[owner].star < 99) {
            GwPlayer[owner].star++;
        }
        combined_board_trace(29, space, cur, owner);
        HuPrcSleep(30);
    }
    dk_turn_back();
}

// The Flower Lottery's seeds as MP1's window asks (its message 0x1A8), less the ones taken: the window lists the rest,
// for its cursor has no way to skip one. MP1's 0x12 to 0x15, a seed's place in its own window, are left out.
static void peach_seeds_text(u32 taken) {
    char* in;
    char* out;
    s32 seed = -1;
    s32 skip = 0;

    combined_board_message(0x1A8, wl_text);
    for (in = out = wl_text; *in != 0; in++) {
        u8 c = *in;

        if (c == 0x0A && in[1] == 0x0E && in[2] == 0x0C) {
            seed++;
            skip = (taken >> seed) & 1;
        }
        if (c >= 0x12 && c <= 0x15) {
            continue;
        }
        if (!skip) {
            *out++ = c;
        }
    }
    *out = 0;
}

// MP1's 0x1AD, the fee when a player has under 10 coins: its count (MP1's insert, which MP3's window hasn't) put in.
static void peach_fee_text(s32 coins) {
    char tail[64];
    char* at = NULL;
    char* s;
    s32 n;

    combined_board_message(0x1AD, wl_text);
    for (s = wl_text; *s != 0; s++) {
        if (s[0] == 0x03 && s[1] == 0x10 && s[2] == 'C') {
            at = s + 1;
        }
    }
    if (at == NULL || coins < 1 || coins > 9) {
        return;
    }
    for (n = 0; at[n] != 0 && n < 63; n++) {
        tail[n] = at[n];
    }
    tail[n] = 0;
    at[0] = '0' + coins;
    for (n = 0; tail[n] != 0 && at + 1 + n < wl_text + sizeof(wl_text) - 1; n++) {
        at[1 + n] = tail[n];
    }
    at[1 + n] = 0;
}

static s32 peach_window_ask(s32 cpu) {
    s32 ret;

    MBDlgWinInsertCreate(CHAR_GOOMBA, (s32)wl_text, GwPlayer[GwSystem.current_player_index].chr + 0x1C00, 0, 0, 0, 0);
    ret = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, cpu);
    MBDlgWinClose();
    MBDlgWinKill();
    return ret;
}

static void peach_window_say(void) {
    MBDlgWinInsertCreate(CHAR_GOOMBA, (s32)wl_text, GwPlayer[GwSystem.current_player_index].chr + 0x1C00, 0, 0, 0, 0);
    func_800EC9DC_shared_board();
    MBDlgWinClose();
    MBDlgWinKill();
}

// MP1's own scene for the Flower Lottery (combined_mp1_play_passes, PEACH_LOTTERY, MP1's boardWork[18..23]): close up
// on the Goomba and its seeds, the fee taken and a seed picked (MP1's 0x4B, which its board plays as the lottery's
// fork is passed). It gives back the lottery as it left it in the low byte, PEACH_LOTTERY's way, and
// MP1_LOTTERY_WON where the seed was Bowser's.
#define MP1_SCENE_PEACH_LOTTERY 0x4B
#define MP1_LOTTERY_WON 0x800 // combined_mp1_scene's: the seed taken was the winner (MP1's boardWork[24])

// The Flower Lottery (its fork, passed): the fee (10 coins, or all a player has, or free with none), a seed of the ones
// left, and the way the seed says: the detour for the winner (path 2), Toad's for a loser (path 0). Its seeds are drawn
// again, the winner among them, once all are taken. It is MP1's own scene where MP1 is there, else the Goomba's window
// on the board.
static void PeachLottery(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    u32 state = PEACH_LOTTERY;
    u32 taken;
    s32 left[4];
    s32 n = 0;
    s32 pick;
    s32 seed;
    s32 won;
    s32 i;
    s32 played;
    Object* shown;

    if (cur >= 4) {
        return;
    }
    if (!(state & 0x40) || (state & 0xF) == 0xF) {
        state = 0x40 | ((rand8() & 3) << 4);
    }
    if ((played = combined_mp1_play_passes(MP1_SCENE_PEACH_LOTTERY, cur, state)) != 0) {
        state = played & 0x7F;
        GwSystem.boardData.bytes[16] = state;
        won = (played & MP1_LOTTERY_WON) != 0;
        combined_board_trace(30, played, won, state);
        MBMoveNextMasuSet(-1, won ? 2 : 0, 0);
        return;
    }
    taken = state & 0xF;
    for (i = 0; i < 4; i++) {
        if (!((taken >> i) & 1)) {
            left[n++] = i;
        }
    }
    dk_turn_to(PEACH_GOOMBA_AT);
    if (me->coin <= 0) {
        wl_say(CHAR_GOOMBA, 0x1AE);
    } else if (me->coin < 10) {
        s32 fee = me->coin;

        peach_fee_text(fee);
        peach_window_say();
        MBCoinChangeCreate(cur, -fee);
        MBCoinTakeCreate(cur, -fee);
        HuPrcSleep(30);
    } else {
        wl_say(CHAR_GOOMBA, 0x1A7);
        MBCoinChangeCreate(cur, -10);
        MBCoinTakeCreate(cur, -10);
        HuPrcSleep(30);
    }
    peach_seeds_text(taken);
    pick = peach_window_ask(rand8() % n);
    if (pick < 0 || pick >= n) {
        pick = 0;
    }
    seed = left[pick];
    state |= 1 << seed;
    GwSystem.boardData.bytes[16] = state;
    won = seed == ((state >> 4) & 3);
    combined_board_trace(30, seed, won, state);
    wl_say(CHAR_GOOMBA, 0x1A9);
    shown = guest_model(won ? 0x82 : 0x81);
    if (shown != NULL) {
        HuVecCopy3F(&shown->coords, peach_goomba != NULL ? &peach_goomba->coords : wl_space(PEACH_GOOMBA_AT));
        shown->coords.y += 60.0f;
    }
    HuPrcSleep(30);
    wl_say(CHAR_GOOMBA, won ? 0x1AB : 0x1AC);
    if (shown != NULL) {
        MBModelKill(shown);
    }
    dk_turn_back();
    MBMoveNextMasuSet(-1, won ? 2 : 0, 0);
}

static void peach_setup(GuestBoard* g) {
    s32 spot;

    for (spot = 0; spot < PEACH_SPOTS; spot++) {
        peach_flower[spot] = NULL;
        peach_plant[spot] = NULL;
        peach_spot_show(spot);
    }
    peach_goomba = dk_model(0xB, 0.8f);
    if (peach_goomba != NULL) {
        HuVecCopy3F(&peach_goomba->coords, wl_space(PEACH_GOOMBA_AT));
        face_to(peach_goomba, wl_space(PEACH_LOTTERY_AT));
    }
    guest_happening = peach_happening;
    combined_board_trace(13, PEACH_LOTTERY, peach_owner(0), peach_goomba != NULL);
}

// ---- Wario's Battle Canyon's own (MP1's overlay at 0x248F00, its board's): five plateaus, four with a cannon at a
// path's end that fires whoever passes it to another plateau, where the player sets the target, a space there, and
// walks on from it; Bowser's plateau, whose cannon at its path's end fires to one of the four at random; the Fly Guy,
// who for 10 coins carries the player to Bowser's plateau or brings another player here; and the swap (its ? spaces),
// every cannon turning to another plateau. MP1's as MP3 code on MP3's rules, their text MP1's own. The party's first
// cannon firing, the swap and the Fly Guy are MP1's own scenes where MP1 is there (its 0x50, 0x51 and 0x52), as are
// Bowser's visit (0x53), its Boo and its Chance Time and Bowser spaces; a cannon's shot is MP1's (wbc_fire),
// the Fly Guy's ride the board's, the camera gliding with the player.
#define WARIO_CANYON 6 // its boards[] number (src/boards.cpp)
// bit 0, the cannons' targets (MP1's GwCommon 0x72: 0 as at the start, 1 swapped); bit 1, a cannon fired this party
// (MP1's flag 0x4F, its first firing's longer order). Cleared at the party's start with the rest of boardData.
#define WBC_STATE ((u8)GwSystem.boardData.bytes[16])
#define WBC_SET (WBC_STATE & 1)
#define WBC_FIRED 2
#define WBC_BOWSER_PLATEAU 4
#define WBC_BOWSER_STAND 0x43 // Bowser's place, beside his cannon (space 94)
#define WBC_FLY_GUY_STAND 0x3E
#define WBC_FLY_GUY_FEE 10
#define WBC_SHOT_SOUND 0x143
#define WBC_JUMP_SOUND 0xB2
#define WBC_LAND_SOUND 0xAC
#define WBC_PAN_FRAMES 30 // the swap's camera from one cannon to the next
#define WBC_ZOOM 1.3f // the board's walking zoom, the target's too: MP1's board has but the one
#define WBC_BOWSER_HOLD 20 // Bowser's plateau held, the player gone, as the board opens after his visit
#define WBC_FLIGHT_PAN 45 // the camera from his plateau to the one the player is shot to
#define WBC_LAND_PAN 15 // the camera from the plateau's middle onto the player landed
#define WBC_SHOT_SCROLL 40 // the camera from a cannon (or Bowser's plateau) to the plateau it fired to, MP1's even scroll
#define WBC_IN_MODEL 0x45 // MP1's player looking out of a cannon, Mario's (0x45 + the character, to DK's 0x4A)
#define WBC_SMOKE_MODEL 0x67 // a shot's puff of smoke
#define WBC_SMOKES 16
// MP1's own scenes (combined_mp1_play_passes; wbc_scene_over as each ends, before the board opens again): the party's
// first firing (the cannon | the targets << 2), the swap (the targets before it) and the Fly Guy (wbc_fly_guy_scene).
#define MP1_SCENE_CANNON_WARIO 0x50
#define MP1_SCENE_SWAP_WARIO 0x51
#define MP1_SCENE_FLY_GUY_WARIO 0x52
#define MP1_FLY_GUY_PAID 0x800 // combined_mp1_scene's: the Fly Guy was paid, the low byte the player brought + 1
#define MP1_FLY_GUY_RIDE 5     // or this, the ride to Bowser's plateau
#define MP1_FLY_GUY_MAP 0x1000 // and: he was asked for the map, the low byte the menu (2 the second)

extern u16 D_800C9520_main[]; // each pad's buttons pressed this frame

#define WBC_BOWSER_AT 94 // Bowser's own cannon's space (WbcBowser)
static const s16 wbc_cannon_at[4] = { 101, 90, 107, 103 };        // passing it fires that cannon
static const s16 wbc_cannon_stand[4] = { 0x50, 0x3F, 0x56, 0x52 }; // its body (model 0xF, 0xE), D_800F9884
static const s16 wbc_load[4] = { 0x4E, 0x4F, 0x4D, 0x4C };         // where a player climbs in, D_800F987C
static const s16 wbc_barrel_at[4] = { 0x47, 0x49, 0x45, 0x46 };    // its barrel (model 0x43), D_800F988C
static const s8 wbc_targets[2][4] = { { 1, 2, 3, 0 }, { 3, 0, 1, 2 } }; // the plateau each fires to
static const s8 wbc_plateau_path[5] = { 2, 3, 8, 1, 0 };           // D_800F98A8, D_800F98B0
static const s8 wbc_plateau_not[5] = { 4, 5, 6, 7, -1 };           // a path whose spaces it never lands on, D_800F98B4
static const s16 wbc_plateau_mid[5] = { 97, 98, 95, 96, 100 };     // what the barrels aim at, D_800F98BC

static Object* wbc_barrel[4];
static Object* wbc_fly_guy;
static Vec wbc_fly_guy_home;
static Vec wbc_from;
static s32 wbc_cannon_now; // the cannon whose scene is playing, for wbc_scene_over

static s32 wbc_on_path(s16 space, s32 path) {
    s32 i;

    if (path < 0) {
        return 0;
    }
    for (i = 0; i < D_80105218_shared_board[path].chainIndicies; i++) {
        if (MBMasuLinkMasuIdGet(path, i) == space) {
            return 1;
        }
    }
    return 0;
}

// A space a shot lands on: a blue, red or ? space of the plateau's path (MP1's types 1 to 3), off the path it avoids.
static s32 wbc_landing(s32 plateau, s32 i) {
    s16 space = MBMasuLinkMasuIdGet(wbc_plateau_path[plateau], i);
    s32 type = MBMasuGet(space)->space_type;

    return (type == 1 || type == 2 || type == 6) && !wbc_on_path(space, wbc_plateau_not[plateau]);
}

// The engine's (src/model_ids.cpp): the model in this slot was put elsewhere since it was last drawn, not moved there, so
// the frames the renderer draws between the game's own don't show it on the way.
void recomp_model_leapt(s32 slot);
__asm__(".globl recomp_model_leapt\n recomp_model_leapt = 0x8F000FA8\n");

// The target (MP1's 0x7DCC): a marker hops among the plateau's landing spaces until the player presses A (a computer
// player, after half a second), then flashes where it stopped. Returns that space's place on the plateau's path.
static s32 wbc_target(s32 plateau) {
    s32 cur = GwSystem.current_player_index;
    s32 path = wbc_plateau_path[plateau];
    s32 n = D_80105218_shared_board[path].chainIndicies;
    s32 com = MBPlayerComCheck(cur);
    s8 ok[64];
    s32 count = 0;
    s32 at;
    s32 next;
    s32 k;
    Object* marker;
    Vec scale;

    for (k = 0; k < n && count < 64; k++) {
        if (wbc_landing(plateau, k)) {
            ok[count++] = k;
        }
    }
    if (count == 0) {
        return 0;
    }
    marker = guest_model(0x4B);
    at = MBRand((f32)count);
    // On its first space before the window opens: the window takes a frame, which would draw the marker at the board's
    // middle, and the frames after it on its way from there.
    if (marker != NULL) {
        HuVecCopy3F(&marker->coords, wl_space(MBMasuLinkMasuIdGet(path, ok[at])));
    }
    wl_window(-1, 0x1CD);
    mp1_sound(0xC1);
    for (k = 0;; k++) {
        if (k > 0 && k % 3 == 0 && count > 1) {
            next = MBRand((f32)(count - 1));
            at = next >= at ? next + 1 : next;
            mp1_sound(0xC1); // MP1's at each hop of the target
            if (marker != NULL) {
                recomp_model_leapt(marker->omObj1->model[0]);
            }
        }
        if (marker != NULL) {
            HuVecCopy3F(&marker->coords, wl_space(MBMasuLinkMasuIdGet(path, ok[at])));
        }
        if (k > 10 && (com ? k >= 30 : (D_800C9520_main[GwPlayer[cur].pad] & 0x8000) != 0)) {
            break;
        }
        HuPrcVSleep();
    }
    MBDlgWinClose();
    MBDlgWinKill();
    mp1_sound_or(0xC8, WBC_JUMP_SOUND);
    if (marker != NULL) {
        HuVecCopy3F(&scale, &marker->scale);
        for (k = 0; k < 40; k++) {
            f32 s = (k & 4) ? 1.3f : 1.0f;

            marker->scale.x = scale.x * s;
            marker->scale.y = scale.y * s;
            marker->scale.z = scale.z * s;
            HuPrcVSleep();
        }
        MBModelKill(marker);
    }
    return ok[at];
}

// A cannon's shot, MP1's boom and the flight's whoosh (0x800F88A0's).
static void wbc_shot(void) {
    if (mp1_sound(0xBE) < 0) {
        HuAudFXPlay(WBC_SHOT_SOUND);
        return;
    }
    mp1_sound(0xC6);
}

static void wbc_land(s32 plateau, Object* carrier);

// The camera eased from one place to another over some frames (focus mode 2): setting its place once is a cut. Its
// zoom eases to the board's with it (from an event's close-up, dk_turn_to's), and rider (the player flying, or NULL)
// keeps its place over the camera's, so it goes along.
static void wbc_glide(Vec* from, Vec* to, s32 frames, Object* rider, Object* carrier) {
    f32 zoom = MBCameraZoomGet();
    Vec over;
    Vec at;
    s32 k;

    if (rider != NULL) {
        over.x = rider->coords.x - from->x;
        over.y = rider->coords.y - from->y;
        over.z = rider->coords.z - from->z;
    }
    MBCameraFocusModeSet(2);
    for (k = 1; k <= frames; k++) {
        f32 t = (f32)k / frames;

        t = t * t * (3.0f - 2.0f * t);
        at.x = from->x + (to->x - from->x) * t;
        at.y = from->y + (to->y - from->y) * t;
        at.z = from->z + (to->z - from->z) * t;
        MBCameraFocusStaticPosSet(&at);
        MBCameraZoomSet(zoom + (WBC_ZOOM - zoom) * t);
        if (rider != NULL) {
            rider->coords.x = at.x + over.x;
            rider->coords.y = at.y + over.y;
            rider->coords.z = at.z + over.z;
            if (carrier != NULL) {
                HuVecCopy3F(&carrier->coords, &rider->coords);
                carrier->coords.y += 25.0f;
            }
        }
        HuPrcVSleep();
    }
}

// The player in a cannon, MP1's (0x800F86A8's): their piece hidden in its barrel, and MP1's own model of them looking
// out of it (0x45 and on, Mario's to DK's; MP1 has none of Waluigi or Daisy, who stay hidden in it) 210 over the barrel
// and 110 ahead along its aim, turned as the barrel is; the camera cut onto the barrel at the board's zoom, as MP1's is
// (no close-up). Its smoke (wbc_smoke_make) comes out where that model is.
static const f32 wbc_sin30[12] = { 0.0f, 0.5f, 0.8660254f, 1.0f, 0.8660254f, 0.5f,
                                   0.0f, -0.5f, -0.8660254f, -1.0f, -0.8660254f, -0.5f }; // sin of 30i degrees
static Object* wbc_in;
static Vec wbc_muzzle;
static f32 wbc_aim_x; // the barrel's aim along the ground, a unit vector
static f32 wbc_aim_z;
static Object* wbc_smoke[WBC_SMOKES];
static Vec wbc_smoke_way[WBC_SMOKES];
static s8 wbc_smoke_age[WBC_SMOKES];

// The camera's zoom at a step of a shot (trace 29: the space, 0x5700 + the step, the zoom in thousandths).
static void wbc_zoom_trace(s32 step) {
    combined_board_trace(29, MBMasuCurGet(), 0x5700 + step, (s32)(MBCameraZoomGet() * 1000.0f));
}

static void wbc_load_in(s32 c) {
    s32 cur = GwSystem.current_player_index;
    s32 chr = GwPlayer[cur].chr & 7;
    Vec* at = wbc_barrel[c] != NULL ? &wbc_barrel[c]->coords : wl_space(wbc_barrel_at[c]);
    Vec* to = wl_space(wbc_plateau_mid[wbc_targets[WBC_SET][c]]);
    f32 dx = to->x - at->x;
    f32 dz = to->z - at->z;
    f32 d = sqrtf(dx * dx + dz * dz);

    HuVecCopy3F(&GwPlayer[cur].player_obj->coords, at);
    wl_player_shown(cur, 0);
    if (d < 1.0f) {
        dx = 0.0f;
        dz = 1.0f;
        d = 1.0f;
    }
    wbc_aim_x = dx / d;
    wbc_aim_z = dz / d;
    wbc_muzzle.x = at->x + wbc_aim_x * 110.0f;
    wbc_muzzle.y = at->y + 210.0f;
    wbc_muzzle.z = at->z + wbc_aim_z * 110.0f;
    if (wbc_in != NULL) {
        MBModelKill(wbc_in);
        wbc_in = NULL;
    }
    if (chr < 6 && (wbc_in = dk_model(WBC_IN_MODEL + chr, 0.8f)) != NULL) {
        HuVecCopy3F(&wbc_in->coords, &wbc_muzzle);
        if (wbc_barrel[c] != NULL) {
            HuVecCopy3F(&wbc_in->rot, &wbc_barrel[c]->rot);
        } else {
            face_to(wbc_in, to);
        }
    }
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(at);
    MBCameraPos3DSet(at);
    MBCameraZoomSet(WBC_ZOOM);
}

// A puff of the shot's smoke, MP1's (0x800F8314's, model 0x67) out of the muzzle: its way (x, y, z) in the barrel's
// own frame, z along it, tilted up 45 degrees as the barrel is and turned to its aim, times speed.
static void wbc_smoke_make(f32 x, f32 y, f32 z, f32 speed) {
    f32 up = (y + z) * 0.70710678f;
    f32 on = (z - y) * 0.70710678f;
    Object* o;
    s32 i;

    for (i = 0; i < WBC_SMOKES && wbc_smoke[i] != NULL; i++) {
    }
    if (i == WBC_SMOKES || (o = guest_model(WBC_SMOKE_MODEL)) == NULL) {
        return;
    }
    HuVecCopy3F(&o->coords, &wbc_muzzle);
    func_8001FA68_main(o->omObj1->model[0]);
    func_8001F9E4_main(o->omObj1->model[0], 255);
    wbc_smoke_way[i].x = (x * wbc_aim_z + on * wbc_aim_x) * speed;
    wbc_smoke_way[i].y = up * speed;
    wbc_smoke_way[i].z = (on * wbc_aim_z - x * wbc_aim_x) * speed;
    wbc_smoke_age[i] = 0;
    wbc_smoke[i] = o;
}

// Each puff a frame on, MP1's (0x800F8164's): on by its way over 1 + 1.3 a frame of its age, so it slows, fading from
// whole by 20 a frame (235 its first frame drawn, 15 its 12th), gone on the 13th: 255 - 20 * 13 is below 0, and
// func_8001F9E4_main keeps a byte of it, 251, so a puff given it flashed back near whole for a frame before it went
// (the round puff by the muzzle as the smoke faded out). all = 1 takes them all down.
static void wbc_smoke_step(s32 all) {
    s32 i;

    for (i = 0; i < WBC_SMOKES; i++) {
        Object* o = wbc_smoke[i];
        f32 d;

        if (o == NULL) {
            continue;
        }
        if (all || wbc_smoke_age[i] >= 12) {
            MBModelKill(o);
            wbc_smoke[i] = NULL;
            continue;
        }
        d = 1.0f + 1.3f * wbc_smoke_age[i];
        o->coords.x += wbc_smoke_way[i].x / d;
        o->coords.y += wbc_smoke_way[i].y / d;
        o->coords.z += wbc_smoke_way[i].z / d;
        wbc_smoke_age[i]++;
        func_8001F9E4_main(o->omObj1->model[0], 255 - 20 * wbc_smoke_age[i]);
    }
}

// The camera scrolled from one place to another at an even speed (focus mode 2), its zoom left as it is: MP1's after a
// shot, at the board's zoom all the way. Any smoke goes on as it scrolls.
static void wbc_scroll(Vec* from, Vec* to, s32 frames) {
    Vec at;
    s32 k;

    MBCameraFocusModeSet(2);
    for (k = 1; k <= frames; k++) {
        f32 t = (f32)k / frames;

        at.x = from->x + (to->x - from->x) * t;
        at.y = from->y + (to->y - from->y) * t;
        at.z = from->z + (to->z - from->z) * t;
        MBCameraFocusStaticPosSet(&at);
        wbc_smoke_step(0);
        HuPrcVSleep();
    }
    wbc_smoke_step(1);
}

// Cannon c's shot, the player in it (wbc_load_in), MP1's (0x800F88A0's): 15 frames on, its smoke out of the muzzle (12
// puffs at once around the barrel's line, then one a frame for 4 more along it, a little off it) and MP1's model of the
// player gone with it; 2 frames on, the boom and a rumble. The player is never seen in the air: the camera holds on the
// barrel 12 frames more, then scrolls to the plateau it is aimed at, where they drop onto the target (wbc_land).
static void wbc_fire(s32 c) {
    s32 cur = GwSystem.current_player_index;
    s32 plateau = wbc_targets[WBC_SET][c];
    s32 k;

    wbc_zoom_trace(1);
    HuPrcSleep(15);
    for (k = 0; k < 12; k++) {
        wbc_smoke_make(wbc_sin30[k], wbc_sin30[(k + 3) % 12], 0.6f, 56.0f);
    }
    if (wbc_in != NULL) {
        MBModelKill(wbc_in);
        wbc_in = NULL;
    }
    for (k = 0; k < 14; k++) {
        if (k >= 1 && k <= 4) {
            wbc_smoke_make(((s32)(rand8() % 200) - 100) * 0.0015f, ((s32)(rand8() % 200) - 100) * 0.0015f, 1.0f,
                           72.0f);
        }
        if (k == 2) {
            wbc_shot();
            MBPlayerVibrate(cur, 3);
        }
        wbc_smoke_step(0);
        HuPrcVSleep();
    }
    wbc_scroll(wbc_barrel[c] != NULL ? &wbc_barrel[c]->coords : wl_space(wbc_barrel_at[c]),
               wl_space(wbc_plateau_mid[plateau]), WBC_SHOT_SCROLL);
    wbc_land(plateau, NULL);
}

// The current player's flight to a plateau: up from where they are (a stand) with carrier (the Fly Guy, or NULL) above
// them, the camera gliding from look (where the event had it) to the plateau's middle with them; then down onto it
// (wbc_land). The Fly Guy's ride, and Bowser's shot where MP1 isn't there to play his scene; a cannon's is wbc_fire.
static void wbc_fly(s32 plateau, Object* carrier, Vec* look) {
    s32 cur = GwSystem.current_player_index;
    Object* o = GwPlayer[cur].player_obj;
    s32 k;

    HuVecCopy3F(&wbc_from, &o->coords);
    wl_player_shown(cur, 1);
    for (k = 1; k <= 20; k++) {
        o->coords.y = wbc_from.y + k * (carrier != NULL ? 4.0f : 12.0f);
        if (carrier != NULL) {
            HuVecCopy3F(&carrier->coords, &o->coords);
            carrier->coords.y += 25.0f;
        }
        HuPrcVSleep();
    }
    wbc_glide(look, wl_space(wbc_plateau_mid[plateau]), WBC_FLIGHT_PAN, o, carrier);
    wl_player_shown(cur, 0);
    if (carrier != NULL) {
        MBModelDispOff(carrier);
    }
    wbc_land(plateau, carrier);
}

// The player's way down onto a plateau, the camera on its middle and the player (and carrier) hidden there: the target
// set, and down onto it. Shot there (carrier NULL), MP1's drop (0x800F856C's): from 1000 over the space, falling 10 a
// frame faster each frame, down in 14, the camera moving on from the plateau's middle onto the space as they fall; a
// short rumble as they land, and no sound, and 15 frames held there. With the Fly Guy, he brings them down from 150 over
// it and flies off, the camera easing onto them. Their walk goes on from there, the camera on them at the board's zoom.
static void wbc_land(s32 plateau, Object* carrier) {
    s32 cur = GwSystem.current_player_index;
    Object* o = GwPlayer[cur].player_obj;
    s32 path = wbc_plateau_path[plateau];
    Vec* mid = wl_space(wbc_plateau_mid[plateau]);
    Vec* to;
    Vec at;
    s32 i;
    s32 k;

    wbc_zoom_trace(2);
    i = wbc_target(plateau);
    wbc_zoom_trace(3);
    if (carrier != NULL) {
        mp1_sound(0xCF); // MP1's as the Fly Guy brings the player down to Bowser's plateau
    }
    to = wl_space(MBMasuLinkMasuIdGet(path, i));
    guest_arrive(path, i, carrier == NULL ? 14 : 25);
    if (carrier == NULL) {
        f32 h = 1000.0f;
        f32 v = 0.0f;

        HuVecCopy3F(&o->coords, to);
        o->coords.y += h;
        wl_player_shown(cur, 1);
        MBCameraFocusModeSet(2);
        for (k = 1; h > 0.0f; k++) {
            f32 t = k < 14 ? k / 14.0f : 1.0f;

            v += 10.0f;
            h = h > v ? h - v : 0.0f;
            o->coords.y = to->y + h;
            at.x = mid->x + (to->x - mid->x) * t;
            at.y = mid->y + (to->y - mid->y) * t;
            at.z = mid->z + (to->z - mid->z) * t;
            MBCameraFocusStaticPosSet(&at);
            HuPrcVSleep();
        }
        MBCameraFocusStaticPosSet(to);
        MBPlayerVibrate(cur, 1);
        combined_board_trace(28, plateau, MBMasuLinkMasuIdGet(path, i), cur);
        HuPrcSleep(15);
        wbc_zoom_trace(4);
        MBCameraFocusModeSet(1);
        return;
    }
    wl_player_shown(cur, 1);
    MBModelDispOn(carrier);
    for (k = 0; k <= 25; k++) {
        f32 t = k / 25.0f;

        o->coords.x = to->x;
        o->coords.y = to->y + (1.0f - t * t) * 150.0f;
        o->coords.z = to->z;
        HuVecCopy3F(&carrier->coords, &o->coords);
        carrier->coords.y += 25.0f;
        HuPrcVSleep();
    }
    HuAudFXPlay(WBC_LAND_SOUND);
    MBPlayerVibrate(cur, 3);
    for (k = 1; k <= 20; k++) {
        carrier->coords.y += 8.0f;
        HuPrcVSleep();
    }
    HuVecCopy3F(&carrier->coords, &wbc_fly_guy_home);
    combined_board_trace(28, plateau, MBMasuLinkMasuIdGet(path, i), cur);
    // The camera eases from the plateau's middle onto the player, with no fade: MP1's stays on the plateau.
    wbc_glide(mid, &o->coords, WBC_LAND_PAN, NULL, NULL);
    MBCameraFocusModeSet(1);
}

// A cannon (its path's end, or space 101, passed): the player is put in it, fired to its plateau (wbc_fire) and sets
// the target there. The party's first firing is MP1's own scene where MP1 is there (its 0x50: Wario's longer order,
// 0x1CC, and the climb in; wbc_scene_over puts the player in the barrel as the screen is black), as MP1's board plays
// it; else that order is said on the board, and the screen fades out and back in on them in it, as MP1's does. Later
// ones are the board's, with its shorter 0x1CE. The player turns to the cannon with no close-up: MP1's has none.
static void WbcCannon(void) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s32 c;

    for (c = 0; c < 4 && wbc_cannon_at[c] != space; c++) {
    }
    if (c == 4 || cur >= 4) {
        return;
    }
    func_800DBEC0_shared_board(cur);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, wbc_cannon_stand[c]);
    wbc_cannon_now = c;
    if ((WBC_STATE & WBC_FIRED) ||
        combined_mp1_play_passes(MP1_SCENE_CANNON_WARIO, cur, c | WBC_SET << 2) == 0) {
        if (WBC_STATE & WBC_FIRED) {
            mp1_sound(0xCB);
        }
        wl_say(-1, (WBC_STATE & WBC_FIRED) ? 0x1CE : 0x1CC);
        mp1_sound_or(0xC4, WBC_JUMP_SOUND);
        wl_fade_out();
        wbc_load_in(c);
        WipeCreateIn(0, 16);
        HuPrcSleep(15);
        mp1_sound(0xC5);
        HuPrcSleep(2);
    }
    mp1_sound(0xC2);
    GwSystem.boardData.bytes[16] = WBC_STATE | WBC_FIRED;
    wbc_fire(c);
    dk_turn_back();
    wbc_zoom_trace(5);
}

// Bowser's visit (MP1's 0x53) ends with the player shot from his cannon, its "Blast Off!": the board opens again on
// his plateau with them gone, as MP1's does. The screen is black: guest_scene_play (mp3-patches/chance_time.c) calls
// it before it opens the board.
void wbc_bowser_back(void) {
    func_800DBEC0_shared_board(GwSystem.current_player_index); // the steps left over them, hidden as they fly
    wl_player_shown(GwSystem.current_player_index, 0);
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(wl_space(wbc_plateau_mid[WBC_BOWSER_PLATEAU]));
    MBCameraPos3DSet(wl_space(wbc_plateau_mid[WBC_BOWSER_PLATEAU]));
    MBCameraZoomSet(WBC_ZOOM);
}

// Bowser's cannon (space 94, passed): MP1's Bowser takes his fare there first, his visit (mp1_bowser_visit, MP1's
// overlay 0x53: 20 coins), and fires the player to one of the other four plateaus, at random. His scene shows the shot:
// the board opens after it with the player gone (wbc_bowser_back), and the camera scrolls to that plateau, where they
// drop onto the target, as a cannon's shot does. Where MP1 isn't there to play it, his line and the shot are MP3's.
static void WbcBowser(void) {
    s32 cur = GwSystem.current_player_index;
    s32 plateau;

    if (cur >= 4) {
        return;
    }
    mp1_face(WBC_BOWSER_STAND);
    if (mp1_bowser_visit(MP1_SCENE_BOWSER_WARIO)) {
        plateau = rand8() & 3;
        HuPrcSleep(WBC_BOWSER_HOLD);
        wbc_scroll(wl_space(wbc_plateau_mid[WBC_BOWSER_PLATEAU]), wl_space(wbc_plateau_mid[plateau]), WBC_SHOT_SCROLL);
        wbc_land(plateau, NULL);
        func_800DB884_shared_board(cur); // the steps left shown again, over them where they landed
        return;
    }
    dk_turn_to(WBC_BOWSER_STAND);
    mp1_say(CHAR_BOWSER, 0x1D4);
    wbc_shot();
    MBPlayerVibrate(cur, 3);
    wbc_fly(rand8() & 3, NULL, wl_space(WBC_BOWSER_STAND));
    dk_turn_back();
}

// MP1's message with its choices (each after 0x0A 0x0E 0x0C), those not in keep left out, and MP1's 0x11 to 0x15 in
// them (its choices' own marks, by which it greys one out) too.
static void wbc_choices_text(s32 id, u32 keep) {
    char* in;
    char* out;
    s32 choice = -1;
    s32 skip = 0;

    combined_board_message(id, wl_text);
    for (in = out = wl_text; *in != 0; in++) {
        u8 c = *in;

        if (c == 0x0A && in[1] == 0x0E && in[2] == 0x0C) {
            choice++;
            skip = !((keep >> choice) & 1);
        }
        if (c >= 0x11 && c <= 0x15) {
            continue;
        }
        if (!skip) {
            *out++ = c;
        }
    }
    *out = 0;
}

static s32 wbc_ask(s32 cpu, s32 ins0, s32 ins1, s32 ins2) {
    s32 ret;

    MBDlgWinInsertCreate(-1, (s32)wl_text, ins0, ins1, ins2, 0, 0);
    ret = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, cpu);
    MBDlgWinClose();
    MBDlgWinKill();
    return ret;
}

// A computer player's choice at the Fly Guy, MP1's (overlay 0x52's): 0 the ride, 1 a player brought (*who), 2 nothing.
// By the cannons' targets, where the Star is (by its place's number), its coins, its place and the steps left. A player
// brought is one of the place it aims at (the next lower one with anybody in it), drawn among them, and only one on
// path 3; else it takes nothing. (MP1 divides by none when the only player of that place is itself; nothing here.)
static const u8 wbc_bring_chance[2][2][4][4] = {
    { // an easy computer's: with 40 coins or more, with 20 or more; each place's
        { { 0, 20, 90, 0 }, { 0, 20, 100, 0 }, { 0, 10, 90, 100 }, { 0, 10, 90, 100 } },
        { { 0, 20, 100, 0 }, { 0, 20, 100, 0 }, { 0, 10, 90, 100 }, { 0, 10, 90, 100 } },
    },
    {
        { { 0, 40, 90, 0 }, { 0, 40, 100, 0 }, { 0, 30, 90, 100 }, { 0, 30, 90, 100 } },
        { { 0, 30, 100, 0 }, { 0, 30, 100, 0 }, { 0, 20, 90, 100 }, { 0, 20, 90, 100 } },
    },
};
static const u8 wbc_ride_rich[2][4] = { { 80, 90, 90, 100 }, { 100, 100, 100, 100 } }; // with 40 coins or more
static const u8 wbc_ride[2][4][2] = { { { 70, 50 }, { 60, 20 }, { 60, 20 }, { 40, 0 } },  // with 20 or more: under
                                      { { 80, 40 }, { 70, 10 }, { 70, 10 }, { 30, 0 } } }; // 3 steps left, 3 or more

static s32 wbc_fly_guy_cpu(s32* who) {
    s32 cur = GwSystem.current_player_index;
    s32 coins = GwPlayer[cur].coin;
    s32 hard = GwPlayer[cur].cpu_difficulty != 0;
    s32 star = mp1_star();
    s32 rank = mp1_rank(cur);
    s32 aim = -1;
    const u8* b;
    s32 r;
    s32 n;
    s32 p;
    s32 k;

    if (coins < 20) {
        return 2;
    }
    if (star == 7) {
        if (coins >= 40) {
            return mp1_roll() < wbc_ride_rich[hard][rank] ? 0 : 2;
        }
        return mp1_roll() < wbc_ride[hard][rank][steps_left() >= 3] ? 0 : 2;
    }
    if (WBC_SET ? star != 1 : star != 2 && star != 4) {
        return 2;
    }
    b = wbc_bring_chance[hard][coins < 40][rank];
    r = mp1_roll();
    if (r < b[0]) {
        return 0;
    }
    if (r >= b[1]) {
        return 2;
    }
    r = mp1_roll();
    aim = r < b[2] ? (rank == 0 ? 1 : 0) : r < b[3] ? 2 : -1;
    if (aim < 0) {
        return 2;
    }
    for (;; aim--) {
        for (n = p = 0; p < 4; p++) {
            n += mp1_rank(p) == aim;
        }
        if (n != 0 || aim == 0) {
            break;
        }
    }
    n -= rank == aim;
    if (n <= 0) {
        return 2;
    }
    k = rand8() % n;
    for (p = 0; p < 4; p++) {
        if (p != cur && mp1_rank(p) == aim && k-- == 0) {
            break;
        }
    }
    if (p == 4 || GwPlayer[p].clink != 3) {
        return 2;
    }
    *who = p;
    return 1;
}

// MP1's own scene for the Fly Guy (its 0x52, which its board plays at space 89): his menu, the coins taken and the
// player brought or the ride begun, a computer player's choice its own. Played with the targets, the Star's place, the
// steps left (7 at most: its computer reads 3 or more) and who is on path 3 (the only ones it brings). Its See Map
// shows MP3's map and it asks again, at the menu it was asked from (its event 2 for the second), as MP1's board does.
// combined_mp1_play_passes's value, 0 if it was not played (no MP1).
static s32 wbc_fly_guy_scene(void) {
    s32 left = steps_left();
    s32 on3 = 0;
    s32 again = 0;
    s32 played;
    s32 p;

    left = left < 0 ? 0 : left > 7 ? 7 : left;
    for (p = 0; p < 4; p++) {
        on3 |= (GwPlayer[p].clink == 3) << p;
    }
    while (1) {
        played = combined_mp1_play_passes(MP1_SCENE_FLY_GUY_WARIO, GwSystem.current_player_index,
                                          WBC_SET | ((mp1_star() - 1) & 0xF) << 1 | left << 5 | on3 << 8 |
                                              again << 12);
        if (!(played & MP1_FLY_GUY_MAP)) {
            return played;
        }
        again = (played & 0xFF) == 2;
        scene_map();
    }
}

// MP1's scene over (chance_time.c's guest_scene_play), before the board opens again, as MP1's board comes back: after
// the first firing, the player in the cannon (wbc_load_in); after the swap, every barrel turned to its new target; after
// the Fly Guy's ride, the camera on Bowser's plateau with the player and the Fly Guy still above it, or the player
// brought at the space before this one.
void wbc_scene_over(s32 scene, s32 played) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s32 c = wbc_cannon_now;
    s32 who;

    if (scene == MP1_SCENE_CANNON_WARIO) {
        wbc_load_in(c);
        return;
    }
    if (scene == MP1_SCENE_SWAP_WARIO) {
        for (c = 0; c < 4; c++) {
            if (wbc_barrel[c] != NULL) {
                face_to(wbc_barrel[c], wl_space(wbc_plateau_mid[wbc_targets[WBC_SET][c]]));
            }
        }
        return;
    }
    if (scene != MP1_SCENE_FLY_GUY_WARIO || (played & MP1_FLY_GUY_MAP) || !(played & MP1_FLY_GUY_PAID)) {
        return;
    }
    if ((played & 0xFF) == MP1_FLY_GUY_RIDE) {
        wl_player_shown(cur, 0);
        if (wbc_fly_guy != NULL) {
            MBModelDispOff(wbc_fly_guy);
        }
        MBCameraFocusModeSet(2);
        MBCameraFocusStaticPosSet(wl_space(wbc_plateau_mid[WBC_BOWSER_PLATEAU]));
        MBCameraPos3DSet(wl_space(wbc_plateau_mid[WBC_BOWSER_PLATEAU]));
        MBCameraZoomSet(WBC_ZOOM);
        return;
    }
    who = (played & 0xFF) - 1;
    if (who >= 0 && who < 4 && who != cur) {
        MBMoveMasuSet(who, me->clink, me->cidx > 0 ? me->cidx - 1 : 0);
        guest_make_room(0);
    }
}

// The Fly Guy (space 89, passed): for 10 coins, a ride to Bowser's plateau, set down where the player sets the target,
// or another player brought to the space before this one. It is MP1's own scene where MP1 is there
// (wbc_fly_guy_scene, wbc_scene_over), the ride's way down the board's after it. Else his window is on the board: MP3's
// can't grey a choice out, so without 10 coins the paid ones are left out of the list. A computer player chooses as
// MP1's do (wbc_fly_guy_cpu).
static void WbcFlyGuy(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s32 paid = me->coin >= WBC_FLY_GUY_FEE;
    s32 nothing = paid ? 2 : 0;
    s32 others[3];
    s32 n = 0;
    s32 ret;
    s32 who = -1;
    s32 cpu = nothing;
    s32 p;

    if (cur >= 4) {
        return;
    }
    dk_turn_to(WBC_FLY_GUY_STAND);
    if ((ret = wbc_fly_guy_scene()) != 0) {
        who = (ret & MP1_FLY_GUY_PAID) ? (ret & 0xFF) : 0;
        combined_board_trace(35, MBMasuCurGet(), who, me->coin);
        if (who == MP1_FLY_GUY_RIDE) {
            wbc_land(WBC_BOWSER_PLATEAU, wbc_fly_guy);
        } else if (who > 0) {
            combined_board_trace(35, who - 1, me->clink, me->cidx);
            HuPrcSleep(20);
        }
        dk_turn_back();
        return;
    }
    if ((me->stat & 1) && paid) {
        cpu = wbc_fly_guy_cpu(&who);
    }
    while (1) {
        wbc_choices_text(0x1C7, paid ? 0xF : 0xC);
        ret = wbc_ask(cpu, me->chr + 0x1C00, 0, 0);
        if (ret != nothing + 1) {
            break;
        }
        MB1_MapScroll();
    }
    combined_board_trace(35, MBMasuCurGet(), paid ? ret : ret + 2, me->coin);
    if (ret == nothing || ret < 0 || ret > nothing) {
        wl_say(-1, 0x1CB);
        dk_turn_back();
        return;
    }
    if (ret == 0) {
        mp1_coins(cur, -WBC_FLY_GUY_FEE);
        wl_say(-1, 0x1C8);
        if (wbc_fly_guy != NULL) {
            Vec above;

            HuVecCopy3F(&above, &me->player_obj->coords);
            above.y += 25.0f;
            wl_jump(wbc_fly_guy, &above, 20, 10.0f);
        }
        wbc_fly(WBC_BOWSER_PLATEAU, wbc_fly_guy, wl_space(WBC_FLY_GUY_STAND));
        dk_turn_back();
        return;
    }
    for (p = 0; p < 4; p++) {
        if (p != cur) {
            cpu = p == who ? n : cpu;
            others[n++] = p;
        }
    }
    cpu = who >= 0 ? cpu : rand8() % 3;
    while (1) {
        combined_board_message(0x1C9 | 0x10000, wl_text);
        who = wbc_ask(cpu, GwPlayer[others[0]].chr + 0x1C00, GwPlayer[others[1]].chr + 0x1C00,
                      GwPlayer[others[2]].chr + 0x1C00);
        if (who != 3) {
            break;
        }
        MB1_MapScroll();
    }
    if (who < 0 || who > 2) {
        who = 0;
    }
    who = others[who];
    mp1_coins(cur, -WBC_FLY_GUY_FEE);
    wl_say(-1, 0x1CA);
    if (wbc_fly_guy != NULL) {
        for (p = 1; p <= 20; p++) {
            wbc_fly_guy->coords.y += 8.0f;
            HuPrcVSleep();
        }
    }
    wl_fade_out();
    MBMoveMasuSet(who, me->clink, me->cidx > 0 ? me->cidx - 1 : 0);
    guest_make_room(0);
    if (wbc_fly_guy != NULL) {
        HuVecCopy3F(&wbc_fly_guy->coords, &wbc_fly_guy_home);
    }
    HuPrcSleep(10);
    wl_fade_in();
    combined_board_trace(35, who, me->clink, me->cidx);
    HuPrcSleep(20);
    dk_turn_back();
}

// The swap (its ? spaces): the cannons turn to their other targets. It is MP1's own scene where MP1 is there (overlay
// 0x51, wbc_scene_over turning the barrels as the board opens again): a cannon close up, "New orders!" (0x1C4), its
// barrel turning to its new target over 30 frames, then another cannon, "Don't be unprepared!" (0x1C5), the same. Else
// the camera goes to each of the four in turn, at MP3's own zoom, the first two with those orders, and each turns there.
static void wbc_happening(void) {
    Vec aim;
    f32 from;
    f32 turn;
    s32 c;
    s32 k;

    GwSystem.boardData.bytes[16] = WBC_STATE ^ 1;
    combined_board_trace(29, MBMasuCurGet(), WBC_SET, 0);
    if (combined_mp1_play_passes(MP1_SCENE_SWAP_WARIO, GwSystem.current_player_index, WBC_SET ^ 1) != 0) {
        return;
    }
    wl_fade_out();
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(wl_space(wbc_barrel_at[0]));
    MBCameraPos3DSet(wl_space(wbc_barrel_at[0]));
    HuPrcSleep(5);
    wl_fade_in();
    for (c = 0; c < 4; c++) {
        if (c > 0) {
            MBCameraFocusStaticPosSet(wl_space(wbc_barrel_at[c]));
            HuPrcSleep(WBC_PAN_FRAMES);
        }
        if (c < 2) {
            wl_say(-1, 0x1C4 + c);
        }
        if (wbc_barrel[c] == NULL) {
            continue;
        }
        MBVecDirGet(&wbc_barrel[c]->coords, wl_space(wbc_plateau_mid[wbc_targets[WBC_SET][c]]), &aim);
        from = MBVecAngleGet(&wbc_barrel[c]->rot);
        turn = MBVecAngleGet(&aim) - from;
        while (turn > 180.0f) {
            turn -= 360.0f;
        }
        while (turn < -180.0f) {
            turn += 360.0f;
        }
        HuAudFXPlay(WBC_JUMP_SOUND);
        for (k = 0; k < 30; k++) {
            guest_face(wbc_barrel[c], from + turn * (k + 1) / 30.0f);
            HuPrcVSleep();
        }
        HuVecCopy3F(&wbc_barrel[c]->rot, &aim);
        HuPrcSleep(10);
    }
    wl_say(-1, 0x1C6);
    wl_fade_out();
    wl_camera_back();
    wl_fade_in();
}

static void wario_setup(GuestBoard* g) {
    Object* o;
    s32 c;

    for (c = 0; c < 4; c++) {
        o = guest_model((c & 1) ? 0xE : 0xF);
        if (o != NULL) {
            HuVecCopy3F(&o->coords, wl_space(wbc_cannon_stand[c]));
        }
        wbc_barrel[c] = dk_model(0x43, 0.8f);
        if (wbc_barrel[c] != NULL) {
            HuVecCopy3F(&wbc_barrel[c]->coords, wl_space(wbc_barrel_at[c]));
            face_to(wbc_barrel[c], wl_space(wbc_plateau_mid[wbc_targets[WBC_SET][c]]));
        }
    }
    o = guest_model(0x3B);
    if (o != NULL) {
        HuVecCopy3F(&o->coords, wl_space(WBC_BOWSER_STAND));
    }
    HuVecCopy3F(&wbc_fly_guy_home, wl_space(WBC_FLY_GUY_STAND));
    wbc_fly_guy = guest_model(0x10);
    if (wbc_fly_guy != NULL) {
        HuVecCopy3F(&wbc_fly_guy->coords, &wbc_fly_guy_home);
    }
    guest_happening = wbc_happening;
    combined_board_trace(13, WBC_STATE, wbc_barrel[0] != NULL, wbc_fly_guy != NULL);
}

// ---- Luigi's Engine Room's own (MP1's overlay at 0x24C390, its board's): eleven doors, red and blue, one colour shut
// and the other open, which turn over at each round's start from the second round on, at three of its ? spaces, and
// for 20 coins at its two door switches (spaces 0x71 and 0x6D); the ways at five of its forks that the doors open and
// shut; its pipes, which take a player under the board to space 0x62; and its steam (its other two ? spaces), which
// blows the lander up onto the upper path. MP1's as MP3 code on MP3's rules, their text MP1's own. Its Koopa (a coin
// bonus at the start, GuestMp1Koopa), its Boo (GuestMp1Boo) and Bowser's visit (passing space 0x60,
// GuestMp1BowserLuigi) are MP1's own. Traced 61-65.
//
// The doors are MP1's door state's low bit (MP1 counts the turnovers from 1), kept flipped in boardData's byte 16 so
// the party's cleared byte is MP1's start: the red doors shut, the blue open.
#define LUIGI_ENGINE 10 // its boards[] number (src/boards.cpp)
#define LUIGI_DOORS ((u8)GwSystem.boardData.bytes[16] & 1) // the colour shut: 0 red, 1 blue
#define LUIGI_TURNED 2 // in the same byte: the doors have turned over this party (MP1's count of them past 1)
#define LUIGI_DOOR_COUNT 11
#define LUIGI_DOORS_SEEN 0x67 // where the camera looks at the doors from (MP1's)
#define LUIGI_PIPE_OUT 0x62   // the pipes' end, the start of path 5
#define LUIGI_PIPE_PATH 5
#define LUIGI_STEAM_PATH 4    // the steam's: its ? space 0x3E blows the lander to its first space, 0x3D to its second

// Each door's space, colour (0 red, model 0x77; 1 blue, model 0x33) and turn (MP1's D_800F9574, 9590, 95A8).
static const s16 luigi_door_at[LUIGI_DOOR_COUNT] = { 0x4A, 0x4C, 0x4B, 0x4D, 0x4E, 0x4F, 0x50, 0x52, 0x53, 0x55, 0x56 };
static const s8 luigi_door_colour[LUIGI_DOOR_COUNT] = { 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1 };
static const s16 luigi_door_yaw[LUIGI_DOOR_COUNT] = { 90, 0, 90, 0, 90, 90, 90, 90, 90, 0, 90 };
// The step each door stands across: from its fork's space to the first space of the way behind it. The door's own space
// is on no path.
static const s16 luigi_door_step[LUIGI_DOOR_COUNT][2] = {
    { 0x67, 0x09 }, { 0x67, 0x0F }, { 0x67, 0x31 }, { 0x6B, 0x63 }, { 0x6B, 0x13 }, { 0x68, 0x1E },
    { 0x68, 0x6C }, { 0x6A, 0x2D }, { 0x6A, 0x2C }, { 0x6F, 0x70 }, { 0x6F, 0x39 },
};

static Object* luigi_door[LUIGI_DOOR_COUNT];
static f32 luigi_door_full[LUIGI_DOOR_COUNT];

static s32 luigi_shut(s32 d) {
    return luigi_door_colour[d] == LUIGI_DOORS;
}

// Whether a shut door stands across the step from one space to the next.
static s32 luigi_shut_between(s16 from, s16 to) {
    s32 d;

    for (d = 0; d < LUIGI_DOOR_COUNT; d++) {
        if (luigi_door_step[d][0] == from && luigi_door_step[d][1] == to) {
            return luigi_shut(d);
        }
    }
    return 0;
}

// A door's height: whole shut, a tenth open (MP1's).
static f32 luigi_door_height(s32 d) {
    return luigi_door_full[d] * (luigi_shut(d) ? 1.0f : 0.1f);
}

// The doors turn over: those shut open and those open shut, over ten frames, and MP1's message says which.
static void luigi_doors_switch(void) {
    f32 from[LUIGI_DOOR_COUNT];
    s32 d;
    s32 k;

    GwSystem.boardData.bytes[16] = (GwSystem.boardData.bytes[16] ^ 1) | LUIGI_TURNED;
    for (d = 0; d < LUIGI_DOOR_COUNT; d++) {
        from[d] = luigi_door[d] != NULL ? luigi_door[d]->scale.y : 0.0f;
    }
    mp1_sound_or(0xD5, 0xB2);
    for (k = 1; k <= 10; k++) {
        for (d = 0; d < LUIGI_DOOR_COUNT; d++) {
            if (luigi_door[d] != NULL) {
                luigi_door[d]->scale.y = from[d] + (luigi_door_height(d) - from[d]) * k / 10.0f;
            }
        }
        HuPrcVSleep();
    }
    mp1_sound_or(0xD6, 0xAC);
    HuPrcSleep(12);
    wl_say(-1, LUIGI_DOORS ? 0x1DF : 0x1E0); // "Blue Doors closed, Red Doors opened", or the other way
    HuPrcSleep(5);
}

// The board's view cut to nothing and back (1063F0.c): a new round's MBStart cuts it (the scissor's sides together),
// and the first turn's start slides it open.
void func_800F27D0_shared_board(void);
void func_800F2834_shared_board(void);

// The turnover shown: the camera on the doors, then back on the current player (why: 0 the round's start, 1 a ?
// space, 2 a door switch paid).
static void luigi_doors_show(s32 why) {
    s32 cur = GwSystem.current_player_index;

    wl_fade_out();
    if (why == 0) {
        func_800F27D0_shared_board(); // the view open (combined_round_start)
    }
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(wl_space(LUIGI_DOORS_SEEN));
    MBCameraPos3DSet(wl_space(LUIGI_DOORS_SEEN));
    HuPrcSleep(5);
    wl_fade_in();
    HuPrcSleep(10);
    luigi_doors_switch();
    combined_board_trace(70, why, LUIGI_DOORS, MBMasuCurGet());
    wl_fade_out();
    if (why == 0) {
        func_800F2834_shared_board(); // cut again, for the turn's start to open
    }
    if (cur >= 0 && cur < 4) {
        wl_camera_back();
    }
    wl_fade_in();
}

// MP3's round start (MBMasuEventCall(-2, 7), mp3-patches/bowser_bomb.c): from the second round on, the doors turn over,
// as MP1's turn-start event turns them (its flag 0x4F skips the first). MBStart has cut the board's view to nothing
// here, so only the status boxes and messages would show: the view is opened for the turnover and cut again after it,
// for the turn's start to slide it open as it does.
//
// MBStart has also put every player on the middle of their space, and MP3 stands those sharing one round it only after
// this event, which on its own boards shows nothing. A guest board's scene here shows them, so they are stood so first
// (#812: two players inside each other while the doors turned over).
static void bl_round_start(void); // Bowser Land's parade (below)

void combined_round_start(void) {
    s32 i;

    if (guest_board() == NULL) {
        return;
    }
    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        MBPlayerPosFixSet(i, 1);
    }
    if (guest_read == BOWSER_LAND) {
        bl_round_start();
        return;
    }
    if (guest_read != LUIGI_ENGINE || GwSystem.current_turn <= 1) {
        return;
    }
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    luigi_doors_show(0);
}

// A fork the doors decide (passed; MP1's D_800F9D30 lists the doors' states, of which these read their own):
// at 0x6B the way down to the pipe (path 1) is open with door 3; at 0x68 path 2 with door 5, else path 6; at 0x6A path
// 3 with door 7; at 0x6F path 14 with door 9, else path 15; at 0x67 the player picks path 13 or 11 with door 0, else
// path 7. A door's way is the one through it: open, it is taken. Each row: the space, its door, the way through it
// (-2 the pick of 13 and 11) and the way while it is shut (-1 on along the space's own path).
static const s16 luigi_door_way[5][4] = {
    { 0x6B, 3, 1, -1 }, { 0x68, 5, 2, 6 }, { 0x6A, 7, 3, -1 }, { 0x6F, 9, 0xE, 0xF }, { 0x67, 0, -2, 7 },
};
#define LUIGI_FORK_AT 0x6E // the fork of paths 9 and 10 (LuigiFork)

static void LuigiDoorWay(void) {
    s16 space = MBMasuCurGet();
    s32 path = -1;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (luigi_door_way[i][0] == space) {
            path = luigi_shut(luigi_door_way[i][1]) ? luigi_door_way[i][3] : luigi_door_way[i][2];
        }
    }
    combined_board_trace(71, space, LUIGI_DOORS, path);
    if (path == -2) {
        guest_choose(0xD, 0xB);
    } else if (path >= 0) {
        MBMoveNextMasuSet(-1, path, 0);
    }
}

// The fork at 0x6E (LUIGI_FORK_AT, passed): the player's pick, path 9 or 10.
static void LuigiFork(void) {
    combined_board_trace(71, MBMasuCurGet(), LUIGI_DOORS, -2);
    guest_choose(9, 0xA);
}

// A model turned to a yaw in degrees over some frames, the short way round, as MP1's turns.
static void luigi_turn(Object* o, f32 yaw, s32 frames) {
    f32 from = MBVecAngleGet(&o->rot);
    f32 turn = yaw - from;
    s32 k;

    while (turn > 180.0f) {
        turn -= 360.0f;
    }
    while (turn < -180.0f) {
        turn += 360.0f;
    }
    for (k = 1; k <= frames; k++) {
        guest_face(o, from + turn * k / frames);
        HuPrcVSleep();
    }
}

// A pipe (passed; spaces 0x63 to 0x66, under the board), MP1's 800F8258: the player turns to face the screen over 8
// frames and sinks into the pipe at 10 a frame to the floor, where the pipes stand. Hidden, it slides under the board to
// the pipe at 0x62 at 20 a frame in a straight line, and the camera, following it as it follows a walk, pans across the
// board after it: MP1 moves its camera no other way, and has no wipe. Shown again, it rises out of that pipe at 10 a
// frame, the walk going on along path 5.
#define LUIGI_PIPE_SINK 10.0f
#define LUIGI_PIPE_SLIDE 20.0f
static void LuigiPipe(void) {
    s32 cur = GwSystem.current_player_index;
    Object* o;
    Vec* out = wl_space(LUIGI_PIPE_OUT);
    f32 dx;
    f32 dz;
    f32 d;

    if (cur >= 4) {
        return;
    }
    o = GwPlayer[cur].player_obj;
    combined_board_trace(72, MBMasuCurGet(), cur, LUIGI_PIPE_OUT);
    MBPlayerMotionSet(-1, -1, 2);
    MBCameraFocusModeSet(1);
    luigi_turn(o, 0.0f, 8);
    mp1_sound_or(0xD4, 0xB2);
    while (o->coords.y > 0.0f) {
        o->coords.y = o->coords.y > LUIGI_PIPE_SINK ? o->coords.y - LUIGI_PIPE_SINK : 0.0f;
        HuPrcVSleep();
    }
    wl_player_shown(cur, 0);
    HuPrcVSleep();
    while (1) {
        dx = out->x - o->coords.x;
        dz = out->z - o->coords.z;
        d = sqrtf(dx * dx + dz * dz);
        if (d <= LUIGI_PIPE_SLIDE) {
            break;
        }
        o->coords.x += dx * LUIGI_PIPE_SLIDE / d;
        o->coords.z += dz * LUIGI_PIPE_SLIDE / d;
        HuPrcVSleep();
    }
    o->coords.x = out->x;
    o->coords.z = out->z;
    guest_arrive(LUIGI_PIPE_PATH, 0, 10);
    HuPrcVSleep();
    wl_player_shown(cur, 1);
    mp1_sound(0xD4);
    while (o->coords.y < out->y) {
        o->coords.y = o->coords.y + LUIGI_PIPE_SINK < out->y ? o->coords.y + LUIGI_PIPE_SINK : out->y;
        HuPrcVSleep();
    }
}

// A computer player's answer at a door switch (0 pays, 1 not), MP1's (overlay 0x55's): by the switch, whether the
// doors have turned over yet, where the Star is, the steps left, their coins and their place, a chance in 100 from
// its tables (the others' then an easy computer's for each case).
static const u8 luigi_switch_chance[8][24] = {
    { 0, 50, 80, 5, 90, 5, 50, 90, 5, 90, 5, 50, 80, 90, 5, 80, 75, 90, 100, 80, 75, 90, 100, 5 },
    { 5, 60, 60, 30, 60, 20, 60, 60, 30, 60, 20, 60, 60, 60, 20, 60, 60, 70, 80, 60, 60, 70, 80, 10 },
    { 50, 80, 0, 50, 80, 90, 0, 70, 80, 0, 0, 80, 75, 90, 100, 0, 80, 75, 90, 100, 15, 5, 0, 0 },
    { 60, 60, 5, 60, 60, 60, 5, 60, 70, 5, 5, 60, 60, 70, 80, 5, 60, 60, 70, 80, 30, 20, 10, 0 },
    { 5, 40, 75, 90, 100, 5, 5 },
    { 20, 60, 60, 70, 80, 10, 10 },
    { 60, 75, 90, 100, 5, 60, 75, 90, 100, 5 },
    { 40, 60, 70, 80, 10, 40, 60, 70, 80, 10 },
};

static s32 luigi_switch_cpu(s16 space) {
    s32 cur = GwSystem.current_player_index;
    s32 coins = GwPlayer[cur].coin;
    s32 easy = GwPlayer[cur].cpu_difficulty == 0;
    s32 fresh = !(GwSystem.boardData.bytes[16] & LUIGI_TURNED);
    s32 left = steps_left();
    s32 star = mp1_star();
    s32 rank = mp1_rank(cur);
    s32 r = rank == 0 ? 0 : rank == 3 ? 2 : 1; // the leader, the last, the others
    s32 t;
    s32 k;

    if (space == 0x71 && fresh) {
        t = easy;
        switch (star) {
            case 1:
                k = left < 5 ? 0 : left < 8 ? (coins >= 40 ? 2 : 1) : (coins >= 40 ? 4 : 3);
                break;
            case 3:
                k = left < 5 ? 5 : left < 7 ? (coins >= 40 ? 7 : 6) : (coins >= 40 ? 9 : 8);
                break;
            case 4:
                k = left < 5 ? 10 : coins < 40 ? 11 : coins >= 59 ? 13 : 12;
                break;
            case 6:
                k = left < 5 ? 14 : coins < 40 ? 15 : 16 + r;
                break;
            default:
                k = left >= 5 ? 23 : coins < 40 ? 19 : 20 + r;
                break;
        }
    } else if (space == 0x71) {
        t = 2 + easy;
        switch (star) {
            case 1:
            case 3:
                k = left >= 5 ? 2 : coins >= 40 ? 1 : 0;
                break;
            case 4:
                k = left >= 5 ? 6 : coins < 40 ? 3 : coins >= 59 ? 5 : 4;
                break;
            case 6:
                k = left >= 5 ? 9 : coins >= 40 ? 8 : 7;
                break;
            case 2:
                k = left < 5 ? 10 : coins < 40 ? 11 : 12 + r;
                break;
            case 5:
            case 7:
                k = left < 5 ? 15 : left >= 9 ? 20 + r : coins < 40 ? 16 : 17 + r;
                break;
            default:
                k = 0;
                break;
        }
    } else if (fresh) {
        t = 4 + easy;
        k = star != 6 ? 6 : left < 2 ? 0 : left >= 4 ? 5 : coins < 40 ? 1 : 2 + r;
    } else {
        t = 6 + easy;
        k = star != 6 ? 9 : left < 2 ? (coins < 40 ? 0 : 1 + r) : left < 4 ? 4 : coins < 40 ? 5 : 6 + r;
    }
    return mp1_roll() < luigi_switch_chance[t][k] ? 0 : 1;
}

// MP1's own scene for a door switch (combined_mp1_play_passes; MP1's 0x55, which its board plays with 20 coins): close up
// on the switch's robot beside the player, who asks 20 coins to move the doors and takes them. Played in MP1 with the
// switch (boardWork[0]: 0 the one at 0x71), the doors' count (boardWork[2], 1 until they first turn over, its low bit 1
// with the red doors shut), the Star's place and the steps left, which its computer's answer reads (luigi_switch_cpu's
// tables are that answer's). Its See Map shows MP3's map and it asks again, as MP1's.
#define MP1_SCENE_DOORS_LUIGI 0x55
#define MP1_DOORS_PAID 0x800 // combined_mp1_scene's: the switch was paid (MP1's boardWork[1] set)
#define MP1_DOORS_MAP 0x1000 // and: it was asked for the map

// That scene at space: combined_mp1_play_passes's value, 0 if it was not played (no MP1).
static s32 luigi_switch_scene(s16 space) {
    s32 cur = GwSystem.current_player_index;
    s32 count = !(GwSystem.boardData.bytes[16] & LUIGI_TURNED) ? 1 : LUIGI_DOORS ? 2 : 3;
    s32 left = steps_left();
    s32 played;

    if (left < 0) {
        left = 0;
    } else if (left > 0x7F) {
        left = 0x7F;
    }
    while (1) {
        played = combined_mp1_play_passes(MP1_SCENE_DOORS_LUIGI, cur,
                                          (space != 0x71) | count << 1 | ((mp1_star() - 1) & 0xF) << 4 | left << 8);
        if (!(played & MP1_DOORS_MAP)) {
            return played;
        }
        scene_map();
    }
}

// A door switch (passed; spaces 0x71 and 0x6D, facing the switch at 0x57 or 0x54): 20 coins to turn the doors over.
// With 20 coins the asking is MP1's own scene where MP1 is there (luigi_switch_scene), else the switch's window on the
// board, whose "See Map" answer shows the map and asks again, and a computer player answers as MP1's do
// (luigi_switch_cpu). Without them, MP1's board says so on the board, as here.
static void LuigiDoorSwitch(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 answer = -1;
    s32 played;

    if (cur >= 4) {
        return;
    }
    dk_turn_to(space == 0x71 ? 0x57 : 0x54);
    if (me->coin < 20) {
        mp1_sound(0xDA);
        wl_say(-1, 0x1D8);
    } else if ((played = luigi_switch_scene(space)) != 0) {
        answer = played & MP1_DOORS_PAID ? 0 : 1;
    } else {
        answer = wl_ask(-1, 0x1D5, me->stat & 1 ? luigi_switch_cpu(space) : 0);
        if (answer != 0) {
            wl_say(-1, 0x1D7);
        } else {
            MBCoinChangeCreate(cur, -20);
            MBCoinTakeCreate(cur, -20);
            HuPrcSleep(30);
            wl_say(-1, 0x1D6);
        }
    }
    combined_board_trace(73, space, me->coin, answer);
    if (answer == 0) {
        luigi_doors_show(2);
    }
    dk_turn_back();
}

// The steam's puffs, MP1's (its 800F873C, 800F857C and 800F8450): 20 of model 0x57 out of the grate, one every 2
// frames, each rising 9 a frame and drifting 0 to 6 a frame on x and z (a step of 1.5, either way), fading from whole
// by 10 a frame and gone after 26. luigi_puffs_left counts those still to come, for the steam to wait on.
#define LUIGI_PUFFS 20
#define LUIGI_PUFF_MODEL 0x57
#define LUIGI_PUFF_LIFE 26
static Vec luigi_grate;
static s32 luigi_puffs_left;
static Object* luigi_puff[LUIGI_PUFFS];
static Vec luigi_puff_way[LUIGI_PUFFS];
static s8 luigi_puff_age[LUIGI_PUFFS];

static f32 luigi_puff_drift(void) {
    f32 v = (rand8() % 5) * 1.5f;

    return (rand8() & 1) ? -v : v;
}

static void luigi_puffs(void) {
    s32 made = 0;
    s32 live = 1;
    s32 f;
    s32 k;
    Object* o;

    for (f = 0; made < LUIGI_PUFFS || live; f++) {
        if (made < LUIGI_PUFFS && (f & 1) == 0) {
            o = guest_model(LUIGI_PUFF_MODEL);
            if (o != NULL) {
                HuVecCopy3F(&o->coords, &luigi_grate);
            }
            luigi_puff[made] = o;
            luigi_puff_way[made].x = luigi_puff_drift();
            luigi_puff_way[made].y = 9.0f;
            luigi_puff_way[made].z = luigi_puff_drift();
            luigi_puff_age[made] = 0;
            made++;
            luigi_puffs_left = LUIGI_PUFFS - made;
        }
        live = 0;
        for (k = 0; k < made; k++) {
            o = luigi_puff[k];
            if (o == NULL) {
                continue;
            }
            if (luigi_puff_age[k] >= LUIGI_PUFF_LIFE) {
                MBModelKill(o);
                luigi_puff[k] = NULL;
                continue;
            }
            o->coords.x += luigi_puff_way[k].x;
            o->coords.y += luigi_puff_way[k].y;
            o->coords.z += luigi_puff_way[k].z;
            func_8001F9E4_main(o->omObj1->model[0], 255 - 10 * luigi_puff_age[k]);
            luigi_puff_age[k]++;
            live = 1;
        }
        HuPrcVSleep();
    }
    omDelPrcObj(NULL);
}

// A player's own MP1 motion (file, in their MP1 dir; LUIGI_KICK, LUIGI_GET_UP) for their piece, MP3's model: -1 for
// none, where the piece isn't one of the eight's own skeletons (Party Extras' characters) or wears the Bowser Suit,
// which has MP3's motions alone. A motion names each track's joint by its number in the model: MP1 numbers them depth
// first, children in order, and MP3 children reversed, the same joints by name, so the numbers are put in MP3's here
// (as src/combined.cpp's remap_motions for MP1's minigames). Waluigi moves as Luigi and Daisy as Peach, who have the
// same joints; Waluigi's bones are his own, so of Luigi's moves he takes the turns, and the root's place at his size.
#define LUIGI_KICK 0x49   // on the back in the air, legs kicking, looped
#define LUIGI_GET_UP 0x68 // down sitting, the head shaken, then up: 100 frames
#define MOTION_JOINTS 16
#define WALUIGI_ROOT 1.2f // MP3's Waluigi's root's size, as MP1's minigames have it (src/combined.cpp's root_scale)
void func_8001C624_main(s16 model, s16 motion, s16 from, s16 frames, s16 flags); // MBMotionShiftSet's
static s16 mp1_player_motion(s32 p, s32 file) {
    static const u8 dirs[8] = { 1, 2, 6, 3, 4, 5, 2, 6 };
    static const u8 joints[6][MOTION_JOINTS] = {
        { 0, 12, 9, 10, 11, 6, 7, 8, 3, 4, 5, 1, 2 },             // Mario
        { 0, 12, 9, 10, 11, 6, 7, 8, 3, 4, 5, 1, 2 },             // Luigi, Waluigi
        { 0, 13, 12, 9, 10, 11, 7, 8, 4, 5, 6, 1, 2, 3 },         // Yoshi
        { 0, 12, 9, 10, 11, 6, 7, 8, 4, 5, 1, 2, 3 },             // Wario
        { 0, 14, 12, 13, 9, 10, 11, 7, 8, 4, 5, 6, 1, 2, 3 },     // DK
        { 0, 13, 14, 15, 10, 11, 12, 8, 9, 5, 6, 7, 2, 3, 4, 1 }, // Peach, Daisy
    };
    GuestBoard* g = guest_board();
    s32 chr = GwPlayer[p].chr;
    u8* data;
    u8* track;
    f32* value;
    s32 i, k, kind;

    if (g == NULL || chr >= 8 || GwPlayer[p].itemTurn != 0 || is_extra(chr)
        || (data = guest_file(g->fs, dirs[chr], file)) == NULL) {
        return -1;
    }
    for (i = 0; i < *(u16*)(data + 8); i++) { // a track: its kind, how it runs, its first frame, ..., 0x80, its joint
        track = data + *(u32*)(data + 0x18 + 4 * i);
        kind = *(u16*)track >> 8;             // 0x4C a turn, 0x17 a place, 0x1B a size
        if (chr == 6 && kind == 0x17 && track[9] == 0) {
            value = (f32*)(data + *(u32*)(data + 0x14)) + *(u16*)(track + 12);
            for (k = *(u16*)(track + 14) > 1 && track[2] == 0x23 ? 3 * *(u16*)(track + 14) : *(u16*)(track + 14); k > 0; k--) {
                *value++ *= WALUIGI_ROOT;
            }
        } else if (chr == 6 && kind != 0x4C) {
            *(s16*)(track + 4) = -1; // MP3 passes over a track whose first frame is negative (mp1_motion_whole)
        }
        track[9] = joints[dirs[chr] - 1][track[9] % MOTION_JOINTS];
    }
    return func_8001F1FC_main(data, 8); // the load lets the file go itself (magma_erupt)
}

// The steam (its ? spaces 0x3E and 0x3D, landed on), MP1's 800F87A4: once the camera has come to rest, the ? space
// goes, the grate under it showing, and the steam puffs out of it (luigi_puffs). Ten frames on, the pad shakes (no cry:
// the sound MP1 plays there, its 0x45E, has volume 0 in its table), and the player, on their back with their legs
// kicking (MP1's motion 0x49, LUIGI_KICK; MP3's dazed LUIGI_STEAM_MOTION where mp1_player_motion has none), turns
// away from the screen over 8 frames and is blown up: a hop of 45 a frame less 3 each frame (315 high at its top), over
// the 30 frames of a straight run from the grate to the steam's path's first space (from 0x3E) or second (0x3D). The camera
// follows that straight run, not the hop, as MP1's follows its hidden player there. Landed, the player sits, shakes
// their head and gets up (LUIGI_GET_UP to its end), then stands on the path, and the ? space comes back. Every other ?
// space turns the doors over.
#define LUIGI_STEAM_FRAMES 30
#define LUIGI_STEAM_MOTION 4
static Vec luigi_steam_at;
static void luigi_happening(void) {
    s16 space = MBMasuCurGet();
    s32 cur = GwSystem.current_player_index;
    Object* o;
    Vec from;
    Vec* to;
    s32 i;
    s32 k;
    s32 kind;
    s16 kick;
    s16 rise;
    f32 up;
    f32 hop;
    f32 yaw;
    f32 turn;
    f32 t;

    if ((space != 0x3E && space != 0x3D) || cur >= 4) {
        luigi_doors_show(1);
        return;
    }
    o = GwPlayer[cur].player_obj;
    i = space == 0x3E ? 0 : 1;
    to = wl_space(MBMasuLinkMasuIdGet(LUIGI_STEAM_PATH, i));
    combined_board_trace(74, space, cur, MBMasuLinkMasuIdGet(LUIGI_STEAM_PATH, i));
    for (k = 0; k < 60 && MBCameraStopCheck(); k++) {
        HuPrcVSleep();
    }
    HuPrcVSleep();
    HuVecCopy3F(&from, &o->coords);
    HuVecCopy3F(&luigi_steam_at, &from);
    MBCameraFocusVecSet(&luigi_steam_at);
    MBCameraFocusModeSet(4);
    HuPrcSleep(5);
    kind = MBMasuGet(space)->space_type;
    MBMasuTypeSet(space, 0);
    func_800EBDAC_shared_board();
    mp1_sound_or(0xDF, 0xB2);
    HuVecCopy3F(&luigi_grate, &from);
    luigi_puffs_left = LUIGI_PUFFS;
    omAddPrcObj(luigi_puffs, 0x4800, 0, 0);
    HuPrcSleep(10);
    MBPlayerVibrate(-1, 1);
    kick = mp1_player_motion(cur, LUIGI_KICK);
    rise = kick >= 0 ? mp1_player_motion(cur, LUIGI_GET_UP) : -1;
    if (kick >= 0) {
        func_8001F304_main(o->omObj1->model[0], kick);
        func_8001C814_main(o->omObj1->model[0], -1, 2);
    } else {
        MBPlayerMotionSet(cur, LUIGI_STEAM_MOTION, 2);
    }
    yaw = MBVecAngleGet(&o->rot);
    turn = 180.0f - yaw;
    while (turn > 180.0f) {
        turn -= 360.0f;
    }
    while (turn < -180.0f) {
        turn += 360.0f;
    }
    up = 45.0f;
    hop = 0.0f;
    guest_arrive(LUIGI_STEAM_PATH, i, LUIGI_STEAM_FRAMES);
    for (k = 1; k <= LUIGI_STEAM_FRAMES; k++) {
        t = (f32)k / LUIGI_STEAM_FRAMES;
        luigi_steam_at.x = from.x + (to->x - from.x) * t;
        luigi_steam_at.y = from.y + (to->y - from.y) * t;
        luigi_steam_at.z = from.z + (to->z - from.z) * t;
        up -= 3.0f;
        hop += up;
        if (hop < 0.0f) {
            hop = 0.0f;
        }
        o->coords.x = luigi_steam_at.x;
        o->coords.y = luigi_steam_at.y + hop;
        o->coords.z = luigi_steam_at.z;
        if (k <= 8) {
            guest_face(o, yaw + turn * k / 8);
        }
        HuPrcVSleep();
    }
    HuVecCopy3F(&o->coords, to);
    if (rise >= 0) { // each motion runs into the next over 15 frames, as MP1's, and is let go once that is done
        func_8001C624_main(o->omObj1->model[0], rise, 0, 15, 0);
        HuPrcSleep(17);
        for (k = 0; k < 200 && !MBMotionCheck(o); k++) {
            HuPrcVSleep();
        }
        MBMotionShiftSet(o, -1, 0, 15, 2);
        HuPrcSleep(17);
    } else {
        HuPrcSleep(15);
        MBPlayerMotionSet(cur, -1, 2);
        HuPrcSleep(15);
    }
    if (kick >= 0) {
        func_8002D4B8_main(kick);
    }
    if (rise >= 0) {
        func_8002D4B8_main(rise);
    }
    MBPlayerPosFixSet(cur, 0);
    while (luigi_puffs_left > 0) {
        HuPrcVSleep();
    }
    MBMasuTypeSet(space, kind);
    func_800EBDAC_shared_board();
    MBCameraFocusModeSet(1);
}

// The warp pipes (MP1's 800F7488): model 0x16 at each of these spaces, on the floor (MP1 sets y 0), unturned.
#define LUIGI_PIPE_COUNT 5
#define LUIGI_PIPE_MODEL 0x16
static const s16 luigi_pipe_at[LUIGI_PIPE_COUNT] = { 0x62, 0x66, 0x65, 0x63, 0x64 }; // MP1's D_800F9568

static void luigi_setup(GuestBoard* g) {
    s32 d;
    s32 pipes = 0;
    Object* o;

    for (d = 0; d < LUIGI_PIPE_COUNT; d++) {
        o = guest_model(LUIGI_PIPE_MODEL);
        if (o != NULL) {
            HuVecCopy3F(&o->coords, wl_space(luigi_pipe_at[d]));
            o->coords.y = 0.0f;
            pipes++;
        }
    }
    combined_board_trace(98, pipes, 0, 0);
    for (d = 0; d < LUIGI_DOOR_COUNT; d++) {
        luigi_door[d] = guest_model(luigi_door_colour[d] ? 0x33 : 0x77);
        luigi_door_full[d] = luigi_door[d] != NULL ? luigi_door[d]->scale.y : 0.0f;
        if (luigi_door[d] != NULL) {
            HuVecCopy3F(&luigi_door[d]->coords, wl_space(luigi_door_at[d]));
            guest_face(luigi_door[d], luigi_door_yaw[d]);
            luigi_door[d]->scale.y = luigi_door_height(d);
        }
    }
    guest_happening = luigi_happening;
    combined_board_trace(13, LUIGI_DOORS, luigi_door[0] != NULL, luigi_door[1] != NULL);
}

// ---- Bowser's Magma Mountain's own (MP1's overlay 0x3C, its board's): the eruption at its ? spaces, which turns the
// board's blue spaces red for two of the lander's turns; the roulettes at three of its forks, each a shortcut for 10
// coins and a win; the road roulette at space 0x51, which picks the Bowser Course (path 6) or the other (path 7); and
// Bowser's visit at his place on the Bowser Course (passing space 0x47). MP1's as MP3 code on MP3's rules, their text
// MP1's own; the roulettes and Bowser's visit are MP1's own scenes (its overlays 0x5A, 0x59 and 0x5B), played in MP1
// (mp3-patches/chance_time.c). Its Koopa (a coin bonus at the start, GuestMp1Koopa) and its Boo (GuestMp1Boo) are MP1's
// own. Traced 80-85.
//
// The eruption's state is boardData's byte 16, as MP1 keeps it (its boardWork[2] to [4]): the lander's turns left until
// the spaces are blue again (bits 0-1), and the lander (bits 2-3). 0, the party's cleared byte, is none.
#define MAGMA_STATE ((u8)GwSystem.boardData.bytes[16])
#define MAGMA_TURNS (MAGMA_STATE & 3)
#define MAGMA_ERUPTER ((MAGMA_STATE >> 2) & 3)
#define MAGMA_VOLCANO 0x41 // Bowser's place on the volcano, where the camera looks at the eruption from (MP1's)
#define MAGMA_CRATER 0x4F  // its crater
#define MAGMA_ROCKS 9      // the path the rocks fall on (MP1's), not walked
#define MAGMA_BLUE 10      // the path of the spaces the eruption turns red (MP1's), not walked
#define MAGMA_COURSE 0x51  // the road roulette's space, at path 5's end
#define MAGMA_FEE 10       // a shortcut roulette's
#define MP1_SCENE_BOWSER_MAGMA 0x5B
#define MP1_SCENE_ROULETTE_COURSE 0x59
#define MP1_SCENE_ROULETTE_FORK 0x5A
#define MP1_ROULETTE_WON 0x800 // combined_mp1_scene's: the roulette's result not 0

// Each roulette fork (MP1's D_800F8DA8, 8DE0, 8E18): its space, its two ways (path and index), and the shortcut's,
// the one its roulette decides (0 or 1).
static const s16 magma_fork[3][6] = {
    { 0x49, 1, 0, 3, 0, 1 },
    { 0x4B, 5, 0, 2, 0, 0 },
    { 0x4D, 4, 0, 8, 1, 1 },
};

static Object* magma_bowser;

static s32 magma_fork_of(s16 space) {
    s32 f;

    for (f = 0; f < 3; f++) {
        if (magma_fork[f][0] == space) {
            return f;
        }
    }
    return -1;
}

// The eruption's spaces: those of its path of one type made another (MP1's BoardSetSpaceTypeInChain), drawn again
// unless the board's setup is drawing them next.
static void magma_spaces(s32 from, s32 to, s32 draw) {
    s32 n = D_80105218_shared_board[MAGMA_BLUE].chainIndicies;
    s32 i;

    for (i = 0; i < n; i++) {
        SpaceData* s = MBMasuGet(MBMasuLinkMasuIdGet(MAGMA_BLUE, i));

        if (s->space_type == from) {
            s->space_type = to;
        }
    }
    if (draw) {
        func_800EBDAC_shared_board();
    }
}

// The eruption, MP1's 0x800F7EB8 and the processes it starts, as MP1 plays it on its board: the board closes and opens
// on MP1's question mark (its fade type 4) onto the volcano; the fire at the crater, Bowser's eruption motion and the
// rumble's sounds; beside it the camera pans up to the crater, where the screen flashes red twice and the blue spaces
// turn red (0x800F7B50, 0x800F79D4), and the fireballs rain on the rocks' path (0x800F7D60, 0x800F7C8C).
void guest_wipe(s32 pic, s32 out, s32 frames);
void guest_wipe_start(s32 pic, s32 out, s32 frames);
void guest_wipe_end(void);
s32 func_8001F1FC_main(void*, s32);
void func_8002D4B8_main(s16);
#define MAGMA_WIPE 47           // MP1's fade type 4, its question mark (MRC_WIPE_WHAT)
#define MAGMA_FLASH 0xA012A     // the red flash's picture (MP1's 0x800F79D4's)
#define MAGMA_MOTION 0x000A006A // Bowser's eruption motion on the volcano: model 0x3B's list at MP1's 0x800F88A0

static s32 magma_busy; // the eruption's processes still running

// The rocks (MP1's 0x800F7D60, 0x800F7C8C): 40 frames in, two volleys, one onto each of the rocks' path's spaces every
// 6 frames, MP1's three sounds in turn. Each falls from 1400 above its space, 100 a frame, drifting sideways by its
// table's step (MP1's D_800F8E88), three in the air at once at most.
#define MAGMA_ROCK_FALL 14
#define MAGMA_ROCK_EVERY 6
#define MAGMA_ROCK_DROP 100.0f
static const s8 magma_rock_drift[14] = { 0, -10, -5, -7, 0, -7, -5, 1, -4, -3, 7, 10, 6, 4 };

static void magma_rocks(void) {
    Object* rock[3];
    s32 n = D_80105218_shared_board[MAGMA_ROCKS].chainIndicies;
    s32 total = 2 * n;
    s32 f;
    s32 j;

    HuPrcSleep(40);
    for (j = 0; j < 3; j++) {
        rock[j] = dk_model(0x4F, 3.0f);
        if (rock[j] != NULL) {
            MBModelDispOff(rock[j]);
        }
    }
    for (f = 0; f < (total - 1) * MAGMA_ROCK_EVERY + MAGMA_ROCK_FALL + 1; f++) {
        for (j = 0; j < total; j++) {
            Object* o = rock[j % 3];
            s32 t = f - j * MAGMA_ROCK_EVERY;

            if (o == NULL || t < 0 || t > MAGMA_ROCK_FALL) {
                continue;
            }
            if (t == MAGMA_ROCK_FALL) {
                MBModelDispOff(o);
                continue;
            }
            if (t == 0) {
                HuVecCopy3F(&o->coords, wl_space(MBMasuLinkMasuIdGet(MAGMA_ROCKS, j % n)));
                MBModelDispOn(o);
                if (mp1_sound(0xEB + j % 3) < 0 && j % 4 == 0) {
                    HuAudFXPlay(WBC_LAND_SOUND);
                }
            } else {
                o->coords.x += magma_rock_drift[j % ARRAY_COUNT(magma_rock_drift)];
            }
            o->velocity.x = (MAGMA_ROCK_FALL - t) * MAGMA_ROCK_DROP; // the height over its place it is drawn at
        }
        HuPrcVSleep();
    }
    for (j = 0; j < 3; j++) {
        if (rock[j] != NULL) {
            MBModelKill(rock[j]);
        }
    }
    magma_busy--;
}

// A red flash over the screen (MP1's 0x800F79D4): its picture, stretched over the whole screen, red, its alpha up to
// 0x90 and down again, 4 a frame. MP1 stretches its 8-pixel picture 39 by 29, 312 by 232, which left the screen's top
// and bottom 4 rows unflashed here (#227, the dark strip along the top); here it is 31 high, past all 240, and 117
// wide, past the sides of a window up to 32:9.
#define MAGMA_FLASH_TOP 0x90
#define MAGMA_FLASH_WIDE 117.0f
#define MAGMA_FLASH_HIGH 31.0f
static void magma_flash(void) {
    GuestSprite it;
    s32 a;

    if (!guest_sprite_make(&it, MAGMA_FLASH, 0)) {
        combined_board_trace(78, -1, 0, 0);
        HuPrcSleep(2 * MAGMA_FLASH_TOP / 4);
        return;
    }
    combined_board_trace(78, it.group, it.sprite, 0);
    HuSprPriSet(it.group, 0, 0x100);
    HuSprAttrSet(it.group, 0, 0x1000);
    func_80054904_main(it.group, 0, 160, 120);
    HuSprScaleSet(it.group, 0, MAGMA_FLASH_WIDE, MAGMA_FLASH_HIGH);
    func_80055420_main(it.group, 0, 255, 0, 0);
    for (a = 0; a < 2 * MAGMA_FLASH_TOP; a += 4) {
        func_80055458_main(it.group, 0, a <= MAGMA_FLASH_TOP ? a : 2 * MAGMA_FLASH_TOP - a);
        HuPrcVSleep();
    }
    guest_sprite_kill(&it);
}

static void magma_camera_wait(void) {
    s32 k;

    HuPrcVSleep();
    for (k = 0; k < 120 && MBCameraStopCheck(); k++) {
        HuPrcVSleep();
    }
}

// The camera (MP1's 0x800F7B50): 30 frames in, slower (MP1's 2.0), up to the crater; two red flashes, the blue spaces
// red; 60 frames on, back down to the volcano's foot, at the speed it had.
static void magma_view(void) {
    f32 speed = MBCameraSpeedGet();

    HuPrcSleep(30);
    MBCameraSpeedSet(2.0f);
    MBCameraFocusStaticPosSet(wl_space(MAGMA_CRATER));
    magma_camera_wait();
    magma_flash();
    magma_flash();
    magma_spaces(1, 2, 1);
    HuPrcSleep(60);
    MBCameraFocusStaticPosSet(wl_space(MAGMA_VOLCANO));
    magma_camera_wait();
    MBCameraSpeedSet(speed);
    magma_busy--;
}

// Bowser's eruption motion (MP1's MBMotionSet(volcano, 0, 0) to its end), the guest's motion file, then his own again
// (its -1, looped). Its file is read for this; the load lets it go itself (its flag 8, as MP3's DataRead motions are
// loaded), so it is not freed here again: a second free broke the heap a fork's arrows were freed from later.
static void magma_erupt(void) {
    GuestBoard* g = guest_board();
    void* file;
    s16 model;
    s16 m;
    s32 k;

    if (magma_bowser == NULL || g == NULL) {
        return;
    }
    file = guest_file(g->fs, (MAGMA_MOTION >> 16) & 0x3FFF, MAGMA_MOTION & 0xFFFF);
    if (file == NULL) {
        return;
    }
    model = magma_bowser->omObj1->model[0];
    m = func_8001F1FC_main(file, 8);
    func_8001F304_main(model, m);
    func_8001C814_main(model, -1, 0);
    HuPrcSleep(10);
    for (k = 0; k < 600 && !MBMotionCheck(magma_bowser); k++) {
        HuPrcVSleep();
    }
    if (magma_bowser->unk44 >= 0) {
        MBMotionSet(magma_bowser, -1, 2);
    } else {
        func_8001F304_main(model, 0xFF);
    }
    func_8002D4B8_main(m);
}

// A ? space: the eruption, where none is on (MP1's 0x800F819C, 0x800F7EB8); the blue spaces red until the lander's
// second turn from now. MP1's eruption is 300 frames past Bowser's motion, its word said when the camera is back.
// The volcano is seen at zoom 1 (MAGMA_ZOOM), the board's own zoom again as the camera goes back: at the board's 1.3,
// which scales the picture about its middle, it was MP1's view 1.3 times over (#227, the volcano too close, the path
// under it cut off; the reporter's frames of the two at 1.5 s match space for space with MP1's scaled 1.3).
#define MAGMA_ZOOM 1.0f
static void magma_happening(void) {
    s32 cur = GwSystem.current_player_index;
    Object* fire;
    f32 zoom;
    s32 k;

    combined_board_trace(80, MBMasuCurGet(), cur, MAGMA_STATE);
    if (MAGMA_TURNS != 0 || cur >= 4) {
        wl_say(-1, 0x1EC); // "Huh? nothing happened?"
        return;
    }
    guest_wipe(MAGMA_WIPE, 1, 16);
    zoom = MBCameraZoomGet();
    MBCameraZoomSet(MAGMA_ZOOM);
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(wl_space(MAGMA_VOLCANO));
    MBCameraPos3DSet(wl_space(MAGMA_VOLCANO));
    HuPrcVSleep();
    guest_wipe(MAGMA_WIPE, 0, 16);
    magma_busy = 2;
    omAddPrcObj(magma_view, 0x4800, 0, 0);
    omAddPrcObj(magma_rocks, 0x4800, 0, 0);
    if (mp1_sound(0xE8) >= 0) { // MP1's eruption and Bowser's voice
        mp1_sound(0xEE);
    } else {
        mp3_sound(WBC_SHOT_SOUND);
    }
    fire = guest_model(0x56);
    if (fire != NULL) {
        HuVecCopy3F(&fire->coords, wl_space(MAGMA_CRATER));
    }
    magma_erupt();
    HuPrcSleep(300);
    for (k = 0; k < 600 && magma_busy > 0; k++) {
        HuPrcVSleep();
    }
    if (fire != NULL) {
        MBModelKill(fire);
    }
    wl_say(-1, 0x1ED); // "Bowser's attack changed all the Blue Spaces into Red Spaces!"
    GwSystem.boardData.bytes[16] = 2 | (cur << 2);
    combined_board_trace(81, cur, MAGMA_STATE, (s32)(MBCameraZoomGet() * 1000.0f));
    guest_wipe(MAGMA_WIPE, 1, 16);
    MBCameraZoomSet(zoom);
    wl_camera_back();
    guest_wipe(MAGMA_WIPE, 0, 16);
    HuPrcSleep(15);
}

// The turn's start (guest_turn_start), MP1's turn events (0x800F85EC, 0x800F8664): on the lander's, a turn less, and at
// none the spaces are blue again, with MP1's word.
static void magma_turn_start(s32 cur) {
    if (MAGMA_TURNS == 0 || cur != MAGMA_ERUPTER) {
        return;
    }
    GwSystem.boardData.bytes[16] = MAGMA_TURNS == 1 ? 0 : (MAGMA_STATE & ~3) | (MAGMA_TURNS - 1);
    combined_board_trace(82, cur, MAGMA_STATE, 0);
    if (MAGMA_TURNS == 0) {
        magma_spaces(2, 1, 1);
        wl_say(-1, 0x1EB); // "It's 2 Rounds since the eruption, so the spaces are back to normal."
    }
}

// A roulette fork (passed; MP1's 0x800F7608, 0x800F77F4): with fewer than 10 coins, the other way, Bowser's word
// said; else the player's pick of the two, and the shortcut's goes to MP1's roulette (its 10 coins, its own question,
// what it shows of the fork), won the shortcut, lost or turned down the other way. Where MP1 isn't there, the other way.
static void MagmaRoulette(void) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s32 f = magma_fork_of(space);
    const s16* k;
    s32 way;
    s32 played = 0;

    if (f < 0 || cur >= 4) {
        return;
    }
    k = magma_fork[f];
    if (GwPlayer[cur].coin < MAGMA_FEE) {
        wl_say(-1, 0x1F7); // "Do you have 10 Coins? Then no short-cut!" (MP1's plain window)
        way = !k[5];
    } else {
        way = guest_choose_at(k[1], k[2], k[3], k[4]) == k[3] ? 1 : 0;
        if (way == k[5]) {
            played = combined_mp1_play_passes(MP1_SCENE_ROULETTE_FORK, cur, f);
            if (!(played & MP1_ROULETTE_WON)) {
                way = !k[5];
            }
        }
    }
    combined_board_trace(83, space, way, played);
    MBMoveNextMasuSet(-1, k[1 + way * 2], k[2 + way * 2]);
}

// The road roulette (passing space 0x51, path 5's end; MP1's 0x800F759C, 0x800F75D0): MP1's own, the Bowser Course
// (path 6) or the other (path 7). Where MP1 isn't there, one or the other at even odds, with MP1's words.
static void MagmaCourse(void) {
    s32 cur = GwSystem.current_player_index;
    s32 played = 0;
    s32 other;

    if (cur >= 4) {
        return;
    }
    played = combined_mp1_play_passes(MP1_SCENE_ROULETTE_COURSE, cur, 0);
    if (played) {
        other = (played & MP1_ROULETTE_WON) != 0;
    } else {
        other = MBRand(2.0f) != 0;
        mp1_say(CHAR_BOWSER, other ? 0x1F2 : 0x1F1);
    }
    combined_board_trace(84, MBMasuCurGet(), other, played);
    MBMoveNextMasuSet(-1, other ? 7 : 6, 0);
}

// Bowser's visit (passing space 0x47, on the Bowser Course; MP1's 0x800F799C): MP1's own scene, his Roulette of Fate,
// which steals coins or a Star (mp1_bowser_visit).
static void GuestMp1BowserMagma(void) {
    mp1_face(MAGMA_VOLCANO);
    mp1_bowser_visit(MP1_SCENE_BOWSER_MAGMA);
}

static void magma_setup(GuestBoard* g) {
    magma_bowser = guest_model(0x3B);
    if (magma_bowser != NULL) {
        HuVecCopy3F(&magma_bowser->coords, wl_space(MAGMA_VOLCANO));
    }
    if (MAGMA_TURNS != 0) {
        magma_spaces(1, 2, 0);
    }
    guest_happening = magma_happening;
    combined_board_trace(13, MAGMA_STATE, magma_bowser != NULL, 0);
}

// ---- Pirate Land's own (MP2's overlay 0x41, its board's): two Thwomps, each at a fork it guards, which a player passes
// paying more than its toll (the toll then what was paid); Sushi the shark's ride, landing on one of three spaces, to
// the next; and its ? spaces' happening, by the space: the pirates' cannons, firing at whoever stands along the shore
// below them, knocked back to the start. MP2's as MP3 code on MP3's rules, their text MP2's own. Its gates are
// BoardEntry's (src/boards.cpp), as Western Land's.
#define PL_TOLL(t) ((u8)GwSystem.boardData.bytes[12 + (t)]) // each Thwomp's toll, MP2's 800F8CE4[t]: 0 at the start
#define PL_TOLL_MAX 254                                      // a byte's: MP2's own stops at 999
#define PL_THWOMP_SPEAKER 0x18
#define PL_SUSHI_SPEAKER 0x17

static const s16 pl_thwomp_fork[2] = { 120, 122 };          // its fork, passed (MP2's 80110C90)
static const s16 pl_thwomp_at[2] = { 111, 112 };            // where it stands (80110C8C)
static const s8 pl_thwomp_paths[2][2] = { { 3, 0xA }, { 5, 6 } }; // the way round, the way it guards
static const s16 pl_thwomp_gone_at[2] = { 16, 23 };         // passed on the way round: the Thwomp goes
// The ride: from each of its spaces (pl_ride_from, above) the player steps to the shore, Sushi surfaces at
// the sea's first space, swims to its second, and the player steps off at the far shore and on to the next of them
// (MP2's 801112D4, 801112E0, 801112EC).
static const s16 pl_ride_shore[3][2] = { { 118, 116 }, { 116, 117 }, { 117, 118 } };
static const s16 pl_ride_sea[3][2] = { { 98, 99 }, { 99, 100 }, { 100, 98 } };
static const s16 pl_ride_to[3] = { 20, 29, 3 };
// Each cannon's space and the spaces it fires at, -1 ended (MP2's 80111344, 80111304 and 80111324).
static const s16 pl_cannon_at[2] = { 104, 105 };
static const s16 pl_hits0[] = { 8, 9, 10, 12, 13, 14, 15, 58, 59, 60, 61, 62, 63, 64, -1 };
static const s16 pl_hits1[] = { 23, 24, 25, 26, 42, 43, 45, 46, 47, 48, -1 };
static const s16* const pl_cannon_hits[2] = { pl_hits0, pl_hits1 };

static Object* pl_thwomp[2];
static f32 pl_thwomp_size[2]; // its model's own scale
static s8 pl_thwomp_up[2];
static Object* pl_sushi;
static Object* pl_ball;
static Object* pl_mask;

static s32 space_place(s16 space, s32* link, s32* i);

// sin of an angle in degrees (Bhaskara's, near enough for a wobble).
static f32 pl_sin(f32 deg) {
    f32 sign = 1.0f;

    while (deg >= 360.0f) {
        deg -= 360.0f;
    }
    if (deg >= 180.0f) {
        deg -= 180.0f;
        sign = -1.0f;
    }
    return sign * 4.0f * deg * (180.0f - deg) / (40500.0f - deg * (180.0f - deg));
}

static void pl_thwomp_scale(s32 t, f32 s) {
    Object* o = pl_thwomp[t];

    o->scale.x = pl_thwomp_size[t] * s;
    o->scale.y = pl_thwomp_size[t] * s;
    o->scale.z = pl_thwomp_size[t] * s;
}

// A Thwomp appears (wobbling to its size, which grows with its toll, twice its own at most) or goes (shrinking away).
static void pl_thwomp_show(s32 t, s32 up) {
    f32 size = (PL_TOLL(t) + 50) / 50.0f;
    f32 wobble = 1.0f;
    s32 a;
    s32 k;

    if (pl_thwomp[t] == NULL || pl_thwomp_up[t] == up) {
        return;
    }
    pl_thwomp_up[t] = up;
    size = size > 2.0f ? 2.0f : size;
    if (up) {
        guest_sound(0x36D);
        pl_thwomp_scale(t, 0.0f);
        MBModelDispOn(pl_thwomp[t]);
        for (a = 0; a < 1080; a += 45) {
            pl_thwomp_scale(t, (1.0f + pl_sin(a) * wobble) * size);
            wobble -= 1.0f / 24.0f;
            HuPrcVSleep();
        }
        pl_thwomp_scale(t, size);
    } else {
        guest_sound(0x36E);
        for (k = 1; k <= 20; k++) {
            pl_thwomp_scale(t, (1.0f - k / 20.0f) * (1.0f + 0.2f * pl_sin(k * 36.0f)) * size);
            HuPrcVSleep();
        }
        MBModelDispOff(pl_thwomp[t]);
    }
}

// MP2's message with its number where MP2's code puts one (its 0x11, MP3's insert 0), with its speaker's portrait.
static void pl_window(s32 speaker, s32 id, s32 n) {
    GuestBoard* g = guest_board();

    combined_board_message(id, wl_text);
    sprintf(yti_number, "%d", (int)n);
    guest_portrait = g != NULL && speaker >= 0 ? (s32)rom_word(g->rom + MP2_PORTRAITS + speaker * 4) : -1;
    MBDlgWinInsertCreate(speaker >= 0 ? 0 : -1, (s32)wl_text, (s32)yti_number, 0, 0, 0, 0);
    guest_portrait = -1;
}

static void pl_say(s32 speaker, s32 id, s32 n) {
    pl_window(speaker, id, n);
    func_800EC9DC_shared_board();
    MBDlgWinClose();
    MBDlgWinKill();
}

static s32 pl_ask(s32 speaker, s32 id, s32 n, s32 cpu) {
    s32 ret;

    while (1) {
        pl_window(speaker, id, n);
        ret = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, cpu);
        MBDlgWinClose();
        MBDlgWinKill();
        if (ret != 2) {
            return ret;
        }
        MB1_MapScroll();
    }
}

// A computer's yes far from a Thwomp, by its coins past the toll: MP2's rows for 24 and 20 coins to spare (more 20) or
// for 10 (more 10).
static s32 pl_thwomp_spare(s32 t, s32 more) {
    s32 coins = GwPlayer[GwSystem.current_player_index].coin - PL_TOLL(t);

    if (more == 10) {
        return coins >= 10 ? mp2_cpu(0, 90, 60) : mp2_cpu(0, 50, 50);
    }
    return coins >= 24 ? mp2_cpu(0, 90, 60) : coins >= 20 ? mp2_cpu(0, 30, 60) : mp2_cpu(0, 0, 30);
}

// Whether a computer pays a Thwomp, MP2's (its 8010E5B8, by the Thwomp: 80111190 at space 120, 80111268 at 122). Each
// pays only with the Star at some places (0, 5 or 6 for the first, 0, 1, 4, 5 or 6 for the second); there it pays 9
// times in 10 (an easy one 6), unless its steps left say no (3 or 6 for the first, 1, 3 or 7 for the second) or, far
// from the Thwomp, it hasn't coins to spare (pl_thwomp_spare).
static s32 pl_thwomp_cpu(s32 t) {
    if (t == 0) {
        if (star_at(0x01)) {
            return steps_in(0x24) ? mp2_cpu(0, 100, 70) : mp2_cpu(0, 90, 60);
        }
        if (star_at(0x60)) {
            if (steps_in(0x24)) {
                return mp2_cpu(1, 80, 50);
            }
            if (steps_left() >= (star_at(0x20) ? 12 : 23)) {
                return pl_thwomp_spare(t, star_at(0x20) ? 20 : 10);
            }
            return mp2_cpu(0, 90, 60);
        }
        return 1;
    }
    if (star_at(0x30)) {
        return steps_left() >= (star_at(0x10) ? 7 : 21) ? pl_thwomp_spare(t, 20) : mp2_cpu(0, 90, 60);
    }
    if (star_at(0x43)) {
        return steps_in(0x44) ? mp2_cpu(1, 100, 70) : steps_in(0x01) ? mp2_cpu(1, 50, 50) : mp2_cpu(0, 90, 60);
    }
    return 1;
}

// What a computer pays a Thwomp, MP2's (its 8010E290): 1 more than the toll most often, up to 4 more, the more the
// more coins it has past the toll (an easy one pays 1 more unless it has 20 past it, and at most 3), and no more than
// it has nor than a toll can be.
static s32 pl_thwomp_cpu_pay(s32 t) {
    GW_PLAYER* me = &GwPlayer[GwSystem.current_player_index];
    s32 past = me->coin - PL_TOLL(t);
    s32 r = MBRand(100.0f);
    s32 pay;

    if (me->cpu_difficulty == 0) {
        pay = past <= 20 ? 1 : r < 80 ? 1 : r < 95 ? 2 : 3;
    } else if (past > 40) {
        pay = r < 60 ? 1 : r < 80 ? 2 : r < 90 ? 3 : 4;
    } else if (past > 20) {
        pay = r < 70 ? 1 : r < 90 ? 2 : 3;
    } else {
        pay = r < 80 ? 1 : r < 95 ? 2 : 3;
    }
    pay += PL_TOLL(t);
    pay = pay > PL_TOLL_MAX ? PL_TOLL_MAX : pay;
    return pay > me->coin ? me->coin : pay;
}

// A Thwomp's fork (passed): it appears, and a player with more coins than its toll may pass it, paying; else the way
// round. MP2 has the player pick how much (more than the toll), and the toll is that from then on; MP3 has no such
// picker, so a player pays the least (Yoshi's Tropical Island's Thwomps alike), a computer what MP2's would
// (pl_thwomp_cpu_pay), and it passes as MP2's does (pl_thwomp_cpu). Passed or not, it stays until the player passes it
// by the way round (PlThwompGone); paid, it goes at once.
static void PlThwomp(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 t = space == pl_thwomp_fork[1];
    s32 pay = PL_TOLL(t) + 1;
    s32 ret = 1;

    if (!t && space != pl_thwomp_fork[0]) {
        return;
    }
    if (cur >= 4) { // the Bowser Bomb's Bowser: the way round, no Thwomp shown, as MP2's (its 8010EADC)
        combined_board_trace(41, space, 1, -1);
        MBMoveNextMasuSet(-1, pl_thwomp_paths[t][0], 0);
        return;
    }
    combined_board_trace(41, space, pay, me->coin);
    dk_turn_to(pl_thwomp_at[t]);
    pl_thwomp_show(t, 1);
    HuPrcSleep(10);
    if (PL_TOLL(t) >= PL_TOLL_MAX) {
        pl_say(PL_THWOMP_SPEAKER, 0x9C, 0);
    } else if (me->coin < pay) {
        pl_say(PL_THWOMP_SPEAKER, 0x9B, pay);
    } else {
        fork_left = pl_thwomp_paths[t][0];
        fork_right = pl_thwomp_paths[t][1];
        if (me->stat & 1) {
            pay = pl_thwomp_cpu_pay(t);
        }
        ret = pl_ask(PL_THWOMP_SPEAKER, 0x9A, pay, pl_thwomp_cpu(t));
        if (ret == 0) {
            MBCoinChangeCreate(cur, -pay);
            MBCoinTakeCreate(cur, -pay);
            HuPrcSleep(30);
            GwSystem.boardData.bytes[12 + t] = pay;
            pl_say(PL_THWOMP_SPEAKER, 0x9F, 0);
            pl_thwomp_show(t, 0);
        } else {
            pl_say(PL_THWOMP_SPEAKER, 0x9D, 0);
        }
    }
    MBMoveNextMasuSet(-1, pl_thwomp_paths[t][ret == 0], 0);
    combined_board_trace(41, space, ret, PL_TOLL(t));
    dk_turn_back();
}

// The way round's space past a Thwomp (passed): the Thwomp goes.
static void PlThwompGone(void) {
    s16 space = MBMasuCurGet();
    s32 t;

    for (t = 0; t < 2; t++) {
        if (pl_thwomp_gone_at[t] == space) {
            combined_board_trace(41, space, -1, pl_thwomp_up[t]);
            pl_thwomp_show(t, 0);
        }
    }
}

static void pl_sushi_rise(s32 up) {
    s32 k;

    // MP2's splash is its sound; its board model 0x7D (pl_mask) is a plane at the water line that draws nothing,
    // set at the surfaced Sushi's place and carried with him (MP2's 8010F448).
    guest_sound(0x3AD);
    if (up) {
        if (pl_mask != NULL) {
            HuVecCopy3F(&pl_mask->coords, &pl_sushi->coords);
            MBModelDispOn(pl_mask);
        }
        pl_sushi->coords.y -= 25.0f;
        MBModelDispOn(pl_sushi);
    }
    for (k = 0; k < 25; k++) {
        pl_sushi->coords.y += (up ? 1.0f : -1.0f);
        HuPrcVSleep();
    }
    if (!up) {
        MBModelDispOff(pl_sushi);
        if (pl_mask != NULL) {
            MBModelDispOff(pl_mask);
        }
    }
}

// The current player's walk between a ride's space and its shore, MP2's (8010F448): 10 frames, straight there.
static void pl_walk(s32 p, const Vec* to) {
    Object* o = GwPlayer[p].player_obj;
    Vec from;
    Vec end;
    s32 k;

    HuVecCopy3F(&from, &o->coords);
    end = *to;
    MBVecDirGet(&from, &end, &o->rot);
    MBPlayerMotionSet(p, 0, 2);
    for (k = 1; k <= 10; k++) {
        wl_arc_at(o, &from, &end, k / 10.0f, 0.0f);
        HuPrcVSleep();
    }
    MBPlayerMotionSet(p, -1, 2);
}

// Sushi's ride (ride, from pl_ride_from[ride]): 5 coins, or all the player has (none, free), and Sushi
// carries the player over the sea, on to the next ? space, where the player's walk ends.
static void pl_ride(s32 ride) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    Object* o = me->player_obj;
    s32 fee = me->coin < 5 ? me->coin : 5;
    Vec from;
    Vec to;
    Vec face;
    f32 yaw;
    f32 by;
    s32 steps;
    s32 link = -1;
    s32 at = -1;
    s32 k;

    combined_board_trace(42, MBMasuCurGet(), ride * 1000 + fee,
                         (s32)HuVecDistance(wl_space(pl_ride_shore[ride][0]), wl_space(MBMasuCurGet())));
    if (pl_sushi == NULL) {
        return;
    }
    dk_turn_to(pl_ride_shore[ride][0]);
    pl_walk(cur, wl_space(pl_ride_shore[ride][0]));
    HuVecCopy3F(&pl_sushi->coords, wl_space(pl_ride_sea[ride][0]));
    // MP2's Sushi comes up facing the player, who turns to him, and turns to his way once paid.
    face_to(pl_sushi, wl_space(pl_ride_shore[ride][0]));
    pl_sushi_rise(1);
    MBVecDirGet(&o->coords, wl_space(pl_ride_sea[ride][0]), &face);
    guest_face(o, guest_yaw(&face));
    pl_say(PL_SUSHI_SPEAKER, fee == 5 ? 0xFA : fee > 0 ? 0xFB : 0xFC, fee);
    if (fee > 0) {
        MBCoinChangeCreate(cur, -fee);
        MBCoinTakeCreate(cur, -fee);
        HuPrcSleep(30);
    }
    MBVecDirGet(&pl_sushi->coords, wl_space(pl_ride_sea[ride][1]), &to);
    yaw = guest_yaw(&pl_sushi->rot);
    by = yaw_turn(yaw, guest_yaw(&to));
    for (k = 1; k <= 30; k++) {
        guest_face(pl_sushi, yaw + by * k / 30.0f);
        HuPrcVSleep();
    }
    to.x = pl_sushi->coords.x;
    to.y = pl_sushi->coords.y + 10.0f;
    to.z = pl_sushi->coords.z;
    mp2_leap(cur, &to, &face, 1, MP2_LEAP_PULL);
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(&pl_sushi->coords);
    HuVecCopy3F(&from, &pl_sushi->coords);
    HuVecCopy3F(&to, wl_space(pl_ride_sea[ride][1]));
    steps = (s32)(HuVecDistance(&to, &from) / 3.0f);
    steps = steps < 1 ? 1 : steps;
    for (k = 1; k <= steps; k++) {
        f32 t = (f32)k / steps;

        pl_sushi->coords.x = from.x + (to.x - from.x) * t;
        pl_sushi->coords.y = from.y + (to.y - from.y) * t;
        pl_sushi->coords.z = from.z + (to.z - from.z) * t;
        if (pl_mask != NULL) {
            HuVecCopy3F(&pl_mask->coords, &pl_sushi->coords);
        }
        o->coords.x = pl_sushi->coords.x;
        o->coords.y = pl_sushi->coords.y + 10.0f;
        o->coords.z = pl_sushi->coords.z;
        HuVecCopy3F(&o->rot, &pl_sushi->rot);
        HuPrcVSleep();
    }
    MBVecDirGet(&o->coords, wl_space(pl_ride_shore[ride][1]), &face);
    mp2_leap(cur, wl_space(pl_ride_shore[ride][1]), &face, 10, -0.55f);
    pl_sushi_rise(0);
    if (space_place(pl_ride_to[ride], &link, &at)) {
        guest_arrive(link, at, 20);
    }
    pl_walk(cur, wl_space(pl_ride_to[ride]));
    MBPlayerPosFixSet(cur, 0);
    combined_board_trace(42, pl_ride_to[ride], link, at);
    // The camera glides from Sushi (where it has followed the ride) to the player: MP2's ride ends with no wipe.
    HuVecCopy3F(&from, &pl_sushi->coords);
    wl_pan_back(&from, WL_PAN);
}

// The ball's burst (MP2's "POW", picture 0xA015F, its func_8010FC54 one at each player hit, played once): over the
// player where it is hit, up for the 15 frames the player flies off over (MP2's shows for about 14).
#define PL_BURST 0x000A015F

static void pl_burst_make(GuestSprite* it, s32 p) {
    Object* o = GwPlayer[p].player_obj;
    f32 pos2d[2];

    if (!guest_sprite_make(it, PL_BURST, 5)) {
        return;
    }
    HuSprPriSet(it->group, 0, 0x4000);
    HuSprAttrSet(it->group, 0, 0x1000);
    combined_board_3d_to_2d(&o->coords, pos2d);
    func_80054904_main(it->group, 0, pos2d[0], pos2d[1]);
}

static void sl_look_at(Vec* at); // the camera glide, defined with Space Land below

// A cannon (c) fires at each of its spaces a player stands on, every player there knocked back to the start.
#define PL_BALL_FRAMES 40

static void pl_cannon(s32 c) {
    const s16* hits = pl_cannon_hits[c];
    Vec* gun = wl_space(pl_cannon_at[c]);
    Vec mid = { 0.0f, 0.0f, 0.0f };
    Vec from;
    GuestSprite burst[4];
    u32 mask = 0;
    s32 n;
    s32 j;
    s32 k;
    s32 p;

    for (n = 0; hits[n] >= 0; n++) {
        mid.x += wl_space(hits[n])->x;
        mid.y += wl_space(hits[n])->y;
        mid.z += wl_space(hits[n])->z;
    }
    mid.x /= n;
    mid.y /= n;
    mid.z /= n;
    // MP2's cannon (its 8010FD98) glides its camera to the bridge, and wipes only to the start, through its question
    // mark (guest_show_hits); MP3's stripes crossed both in black bands.
    MBStatusHideAll(); // MP2 hides the players' panels for the cannon (its 8010FE20 to 801101F4)
    sl_look_at(&mid);
    HuPrcSleep(20);
    for (p = 0; p < 4; p++) {
        wl_fly_frame[p] = 0;
    }
    for (j = 0; j < n; j++) {
        s16 space = hits[j];
        u32 here = 0;

        for (p = 0; p < 4; p++) {
            if (!(mask & (1 << p)) && MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx) == space) {
                here |= 1 << p;
            }
        }
        if (here == 0) {
            continue;
        }
        guest_sound(0x3AA);
        if (pl_ball != NULL) {
            HuVecCopy3F(&pl_ball->coords, gun);
            pl_ball->coords.y += 20.0f;
            MBModelDispOn(pl_ball);
            // A player an earlier ball hit flies on meanwhile (MP2's 8010FC54 gives each flight a process of its own).
            HuVecCopy3F(&from, &pl_ball->coords);
            MBVecDirGet(&from, wl_space(space), &pl_ball->rot);
            for (k = 1; k <= PL_BALL_FRAMES; k++) {
                wl_arc_at(pl_ball, &from, wl_space(space), (f32)k / PL_BALL_FRAMES, 80.0f);
                wl_fly_step();
                HuPrcVSleep();
            }
            MBModelDispOff(pl_ball);
        }
        guest_sound(0x3AB);
        for (p = 0; p < 4; p++) {
            Object* o = GwPlayer[p].player_obj;

            burst[p].group = -1;
            if (!(here & (1 << p))) {
                continue;
            }
            pl_burst_make(&burst[p], p);
            combined_board_trace(102, p, burst[p].group, burst[p].sprite);
            MBPlayerVibrate(p, 3);
            guest_voice(0x111, p);
            guest_player_motion(p, WL_HIT_MOTION, 2);
            HuVecCopy3F(&wl_fly_from[p], &o->coords);
            wl_fly_to[p].x = o->coords.x + (o->coords.x - gun->x) * 0.3f;
            wl_fly_to[p].y = o->coords.y;
            wl_fly_to[p].z = o->coords.z + (o->coords.z - gun->z) * 0.3f;
            wl_fly_frame[p] = 30;
            MBMoveMasuSet(p, 0, 0);
        }
        mask |= here;
        for (k = 0; k < 15; k++) {
            wl_fly_step();
            HuPrcVSleep();
        }
        for (p = 0; p < 4; p++) {
            guest_sprite_kill(&burst[p]);
        }
    }
    for (k = 0; k < 30; k++) {
        wl_fly_step();
        HuPrcVSleep();
    }
    combined_board_trace(43, c, mask, MBMasuLinkMasuIdGet(0, 0));
    if (mask != 0) {
        guest_show_hits(mask, MBMasuLinkMasuIdGet(0, 0), 0xFC, 1, MP2_WIPE_WHAT);
    } else {
        wl_pan_back(&mid, WL_PAN);
        MBStatusShowAll();
    }
}

// Landing on one of the ride's spaces (MP2's 8010F448).
static void PlRide(void) {
    s16 space = MBMasuCurGet();
    s32 i;

    for (i = 0; i < 3; i++) {
        if (pl_ride_from[i] == space) {
            pl_ride(i);
        }
    }
}

// Its ? spaces, by the space: each cannon's along its shore. A test's (COMBINED_BOARD_HAPPEN, a blue space made one)
// plays the nearest of its own, the ride's spaces among them.
static const s16 pl_happenings[10] = { 3, 20, 29, 9, 12, 15, 60, 63, 25, 47 };

static void pl_happening(void) {
    Vec* here = wl_space(MBMasuCurGet());
    s16 own = pl_happenings[0];
    s32 i;
    s32 c;
    s32 j;

    for (i = 0; i < 3; i++) {
        if (pl_ride_from[i] == MBMasuCurGet()) {
            return; // a ride's space a test made a ? space: its landing plays the ride (PlRide)
        }
    }
    for (i = 1; i < 10; i++) {
        if (HuVecDistance(wl_space(pl_happenings[i]), here) < HuVecDistance(wl_space(own), here)) {
            own = pl_happenings[i];
        }
    }
    combined_board_trace(44, MBMasuCurGet(), own, GwSystem.current_player_index);
    for (i = 0; i < 3; i++) {
        if (pl_ride_from[i] == own) {
            pl_ride(i);
            return;
        }
    }
    for (c = 0; c < 2; c++) {
        for (j = 0; pl_cannon_hits[c][j] >= 0; j++) {
            if (pl_cannon_hits[c][j] == own) {
                pl_cannon(c);
                return;
            }
        }
    }
}

static void pirate_land_setup(GuestBoard* g) {
    s32 t;

    for (t = 0; t < 2; t++) {
        pl_thwomp[t] = guest_model(0xB);
        pl_thwomp_up[t] = 0;
        if (pl_thwomp[t] != NULL) {
            pl_thwomp_size[t] = pl_thwomp[t]->scale.x;
            HuVecCopy3F(&pl_thwomp[t]->coords, wl_space(pl_thwomp_at[t]));
            face_to(pl_thwomp[t], wl_space(pl_thwomp_fork[t]));
            MBModelDispOff(pl_thwomp[t]);
        }
    }
    if ((pl_sushi = guest_model(0x7E)) != NULL) {
        MBModelDispOff(pl_sushi);
    }
    if ((pl_ball = guest_model(0x7F)) != NULL) {
        MBModelDispOff(pl_ball);
    }
    // MP2's 0x7D is an untextured grey plane; MP2 sets its model attribute 0x80000, which makes its material draw
    // nothing (colour and alpha 0), before it shows it. Without that it is a grey square on the sea.
    if ((pl_mask = guest_model(0x7D)) != NULL) {
        func_8001C258_main(pl_mask->omObj1->model[0], 0x80000, 0x80000);
        func_8001C448_main(pl_mask->omObj1->model[0]);
        MBModelDispOff(pl_mask);
    }
    guest_happening = pl_happening;
    combined_board_trace(13, PL_TOLL(0) | PL_TOLL(1) << 8, pl_thwomp[0] != NULL && pl_thwomp[1] != NULL,
                         pl_sushi != NULL && pl_ball != NULL);
}

// ---- Space Land's own (MP2's overlay 0x45, its board's): Bowser's space station and its Bowser Coin Beam, which a
// countdown fires each fifth time a player passes one of its four spaces, taking every coin of whoever stands along
// its path; the Snifit Patrol, which sets a speed trap on either of the two roads for 5 coins; the space police car,
// which a landing on one of the roads' ? spaces sends down its road, carrying everyone on it to the road's end (and on,
// past the speed trap's Snifit, to further, where a trap is set); and its four-way fork at the station's hub. MP2's as
// MP3 code on MP3's rules, their text MP2's own. Its gates are BoardEntry's (src/boards.cpp), as Pirate Land's.
#define SPACE_LAND 7 // its boards[] number (src/boards.cpp)
#define SL_PASSES ((u8)GwSystem.boardData.bytes[14] % 5) // the beam's countdown, as passes so far: MP2's 800F8CE4 is
                                                        // 5 less this, 0 at the party's start (boardData cleared)
#define SL_TRAP(t) (GwSystem.boardData.bytes[12 + (t)] & 1) // a speed trap set on road t, MP2's 800F8CE6[t]
#define SL_BOWSER_SPEAKER 0x1E
#define SL_SNIFIT_SPEAKER 0x19
#define SL_HUB 120     // the station's hub: the four-way fork, and the countdown over it
#define SL_STATION 112 // Bowser's station, where the beam fires from

// The beam's path (MP2's 801118F4), its countdown's spaces (passed) and the hub's four ways (8010E828's arrows,
// 801118D8, and the path each takes).
static const s16 sl_beam_path[] = { 44, 42, 8, 61, 62, 63, 64, 66, 67, 68, 141, 120, 143, 60, 59, 58, 57, 56, 55, 0, 16,
                                    17 };
static s16 sl_hub_arrows[5] = { 139, 138, 137, 140, -1 };
static const s8 sl_hub_paths[4] = { 8, 0xA, 0xC, 0xF };
// The Patrol: its desk on each road (camera), its Snifit's post, and its trap (MP2's 80111A6C).
static const s16 sl_patrol_desk[2] = { 0x6D, 0x6E };
static const s16 sl_snifit_post[2] = { 114, 118 };
static const s16 sl_snifit_trap[2] = { 133, 136 };
// The car's roads, by road and its trap (MP2's 80111A78's lists): without the trap it stops at the road's end; with it,
// it speeds past the Snifit to further. Where its riders are let off (80111AAC), and where on the road the Snifit
// gives chase (80111A9C).
static const s16 sl_road0[] = { 113, 14, 13, 12, 11, 98, 87, 76, 65, 54, 43, 32, 21, 10, 114, -1 };
static const s16 sl_road1[] = { 113, 14, 13, 12, 11, 98, 87, 76, 65, 54, 43, 32, 21, 10,
                                7, 53, 6, 52, 51, 50, 49, 5, 48, 47, 46, 115, -1 };
static const s16 sl_road2[] = { 117, 41, 40, 39, 38, 37, 36, 35, 34, 33, 4, 31, 30, 29, 118, -1 };
static const s16 sl_road3[] = { 117, 41, 40, 39, 38, 37, 36, 35, 34, 33, 4, 31, 30, 29,
                                3, 28, 27, 26, 2, 25, 24, 23, 22, 20, 19, 119, -1 };
static const s16* const sl_roads[4] = { sl_road0, sl_road1, sl_road2, sl_road3 };
static const s16 sl_let_off[4] = { 53, 61, 28, 55 };
static const s16 sl_police_from[5] = { 10, 87, 30, 37, 40 }; // its ? spaces (landed on: 80110658's road 0, 80110674's 1)
#define SL_CHASE_STEP 13
static const s8 sl_ride_x[4] = { -5, 5, -10, 10 }; // each rider's place beside the road's line (80111AB4), x
                                                    // and z alike, as MP2 runs them ahead of the car (8010FE08)

static Object* sl_snifit[2];
static Object* sl_car[2]; // the car, and the car with its siren on, chased (MP2's 0x85, 0x86)
static Object* sl_count;  // the countdown over the hub (0x87)
static Object* sl_beam;   // the beam (0x88)
static void* sl_count_data; // the countdown's number: its texture animation (MP2's file 0xA/0x1E8, "b004_0400_DEF")
static s16 sl_count_anim = -1;
static Vec sl_beam_from; // where the beam fires from: the station's gun, by space 112 (MP2's 801130D0)

// The countdown's number on its model, the passes left to fire: MP2's 801069D8, its texture's frame (MP3's
// func_80032FF8_main, as Woody Woods' count, w06's func_801088B4). The passes as stored, not SL_PASSES: at the fifth,
// as the beam fires, MP2 shows its red 0, which SL_PASSES (% 5) turned into the green 5 it starts again at.
static void sl_count_show(void) {
    if (sl_count != NULL && sl_count_anim != -1) {
        u8 passes = (u8)GwSystem.boardData.bytes[14];

        func_80032FF8_main(sl_count_anim, (u8)(5 - (passes > 5 ? 5 : passes)));
        func_8001C448_main(sl_count->omObj1->model[0]);
    }
}

// The board's end (MBExit's hook, after the Star guides' own, which MB1_StarGuideCreateAll set): the number's animation
// and its file let go, as Woody Woods' (w06's func_801088F4).
void MB1_StarGuideKill(void);

static void sl_exit(void) {
    MB1_StarGuideKill();
    if (sl_count_anim != -1) {
        func_80033430_main(sl_count_anim);
        sl_count_anim = -1;
    }
    if (sl_count_data != NULL) {
        HuMemMemoryFreePerm(sl_count_data);
        sl_count_data = NULL;
    }
}

// The beam's length each frame: from the gun to its tip (its coords), MP2's 8010E9D0, its model 6 wide and a sixth of
// the distance long.
static void sl_beam_stretch(void) {
    while (1) {
        if (sl_beam != NULL) {
            sl_beam->scale.z = HuVecDistance(&sl_beam_from, &sl_beam->coords) / 6.0f;
        }
        HuPrcVSleep();
    }
}

// The beam's tip moved to a place at a speed a frame, as MP2's 80057150 does.
static void sl_beam_move(Vec* to, f32 speed) {
    Vec d;
    f32 dist;

    while (1) {
        d.x = to->x - sl_beam->coords.x;
        d.y = to->y - sl_beam->coords.y;
        d.z = to->z - sl_beam->coords.z;
        dist = HuVecDistance(to, &sl_beam->coords);
        if (dist <= speed) {
            HuVecCopy3F(&sl_beam->coords, to);
            HuPrcVSleep();
            return;
        }
        sl_beam->coords.x += d.x / dist * speed;
        sl_beam->coords.y += d.y / dist * speed;
        sl_beam->coords.z += d.z / dist * speed;
        HuPrcVSleep();
    }
}

// The camera on a place, or a space, glided to from the current player (wl_pan): MP2's countdown and Patrol have no
// wipe (its 8010EA40 and 8010F8E0 call none), where MP3's stripes crossed them in black bands.
static void sl_look_at(Vec* at) {
    Vec from;

    HuVecCopy3F(&from, &GwPlayer[GwSystem.current_player_index].player_obj->coords);
    wl_pan(&from, at, WL_PAN);
}

static void sl_look(s16 space) {
    sl_look_at(wl_space(space));
}

// The beam's own way in and out: MP2 closes on the counter and opens on Bowser's station with its wipe type 3, Bowser's
// face (BL_WIPE_PIC, as the parade's), and closes the beam's sweep and opens on the hub with it again; MP3's stripes
// (wl_fade_out/in) crossed them in black bands. closed: the screen is already closed on the old view. While it is
// closed the players' panels go (shown 0) or come back (1): MP2 hides them for the beam (its 80061518 to 80061584).
void guest_wipe(s32 pic, s32 out, s32 frames);
#define SL_WIPE 0x17 // MP2's wipe type 3, Bowser's face

static void sl_wipe_to(Vec* at, s32 closed, s32 shown) {
    if (!closed) {
        guest_wipe(SL_WIPE, 1, 16);
    }
    if (shown) {
        MBStatusShowAll();
    } else {
        MBStatusHideAll();
    }
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(at);
    MBCameraPos3DSet(at);
    HuPrcSleep(5);
    guest_wipe(SL_WIPE, 0, 16);
}

// A model's walk from where it stands to a space, over some frames, facing its way.
static void sl_walk(Object* o, Vec* to, s32 frames) {
    Vec from;
    s32 k;

    HuVecCopy3F(&from, &o->coords);
    MBVecDirGet(&from, to, &o->rot);
    for (k = 1; k <= frames; k++) {
        f32 t = (f32)k / frames;

        o->coords.x = from.x + (to->x - from.x) * t;
        o->coords.y = from.y + (to->y - from.y) * t;
        o->coords.z = from.z + (to->z - from.z) * t;
        HuPrcVSleep();
    }
}

// The Snifit's cruiser on road t: MP2's (80106820) only while a trap is set there, at the trap, facing the way it came
// in from the post (post to trap, toward the road), not back at the post. With no trap MP2 has none on the board.
static void sl_snifit_place(s32 t) {
    Object* o = sl_snifit[t];

    if (o == NULL) {
        return;
    }
    if (SL_TRAP(t)) {
        HuVecCopy3F(&o->coords, wl_space(sl_snifit_trap[t]));
        MBVecDirGet(wl_space(sl_snifit_post[t]), wl_space(sl_snifit_trap[t]), &o->rot);
        MBModelDispOn(o);
    } else {
        MBModelDispOff(o);
    }
}

static s16 sl_at(s32 p) {
    return MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx);
}

// The beam charging, MP2's (8010EA40): two of its pictures over the station's gun, one swelling from nothing, the other
// closing in on it from twice its size over and over, faster each time, to the beam's sound.
#define SL_CHARGE_GLOW 0xA01EC
#define SL_CHARGE_RING 0xA01EB

static void sl_beam_charge(void) {
    GuestSprite charge[2];
    f32 glow = 0.0f;
    f32 ring = 2.0f;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (guest_sprite_make(&charge[i], i == 0 ? SL_CHARGE_GLOW : SL_CHARGE_RING, 5)) {
            HuSprPriSet(charge[i].group, 0, 10);
            func_800550F4_main(charge[i].group, 0, 0);
            HuSprAttrSet(charge[i].group, 0, 0x1000);
            func_80054904_main(charge[i].group, 0, 150, 145);
            func_80055420_main(charge[i].group, 0, 255, 180, 0);
            HuSprScaleSet(charge[i].group, 0, i == 0 ? glow : ring, i == 0 ? glow : ring);
        }
    }
    guest_sound(0x3C0);
    do {
        if (ring <= 0.0f) {
            ring = 2.0f;
        }
        if (charge[0].group >= 0) {
            HuSprScaleSet(charge[0].group, 0, glow, glow);
        }
        if (charge[1].group >= 0) {
            HuSprScaleSet(charge[1].group, 0, ring, ring);
        }
        HuPrcVSleep();
        glow += 0.02f;
        ring -= glow;
    } while (glow < 2.0f);
    guest_sprite_kill(&charge[0]);
    guest_sprite_kill(&charge[1]);
}

// The beam fires (the countdown at 0): at every player on its path with coins, who loses them all to Bowser. With
// nobody there, or nobody there with coins, Bowser holds his fire.
static void sl_beam_fire(void) {
    s32 n = ARRAY_COUNT(sl_beam_path);
    u32 hit = 0;
    u32 broke = 0;
    s32 closed = 0;
    s32 p;
    s32 j;
    s32 k;

    for (j = 0; j < n; j++) {
        for (p = 0; p < 4; p++) {
            if (sl_at(p) == sl_beam_path[j]) {
                if (GwPlayer[p].coin > 0) {
                    hit |= 1 << p;
                } else {
                    broke |= 1 << p;
                }
            }
        }
    }
    combined_board_trace(52, hit, broke, 0);
    guest_sound(0x3CB);
    HuVecCopy3F(&sl_beam_from, wl_space(SL_STATION));
    sl_beam_from.x -= 10.0f;
    sl_beam_from.y += 5.0f;
    sl_beam_from.z += 10.0f;
    sl_wipe_to(&sl_beam_from, 0, 0); // the charge's pictures are over the gun in this view
    if (hit == 0) {
        guest_sound(0x125);
        pl_say(SL_BOWSER_SPEAKER, broke != 0 ? 0x257 : 0x256, 0);
        sl_wipe_to(wl_space(SL_HUB), 0, 1);
        return;
    }
    guest_sound(0x123);
    pl_say(SL_BOWSER_SPEAKER, 0x253, 0);
    sl_beam_charge();
    // The beam sweeps its path from the station's gun, MP2's (8010F0CC on): its model aimed from the gun at the hub's
    // side of the path (space 141) and stretched each frame from the gun to its tip, the tip run along the path at 3 a
    // frame, the camera on it, each player on it hit as it passes, then on past the path's end.
    guest_sound(0x3C1);
    if (sl_beam != NULL) {
        Process* stretch;
        Vec to;

        HuVecCopy3F(&sl_beam->coords, &sl_beam_from);
        sl_beam->coords.z -= 3.0f;
        sl_beam->scale.x = sl_beam->scale.y = 6.0f;
        sl_beam->scale.z = 0.0f;
        MBVecDirGet(&sl_beam_from, wl_space(sl_beam_path[10]), &sl_beam->rot);
        MBModelDispOn(sl_beam);
        stretch = omAddPrcObj(sl_beam_stretch, 0x3000, 0, 0);
        MBCameraFocusModeSet(4);
        MBCameraFocusVecSet(&sl_beam->coords);
        for (j = 0; j < n; j++) {
            HuVecCopy3F(&to, wl_space(sl_beam_path[j]));
            to.z -= 3.0f;
            sl_beam_move(&to, 3.0f);
            for (p = 0; p < 4; p++) {
                if ((hit & (1 << p)) && sl_at(p) == sl_beam_path[j]) {
                    guest_player_motion(p, WL_HIT_MOTION, 2); // knocked down dazed, MP2's motion 4, on its model
                    guest_voice(0xFC, p);
                    MBPlayerVibrate(p, 3);
                }
            }
        }
        MBCameraFocusModeSet(3);
        to.x = sl_beam->coords.x - 160.0f;
        to.y = sl_beam->coords.y;
        to.z = sl_beam->coords.z + 165.0f;
        sl_beam_move(&to, 5.0f);
        guest_wipe(SL_WIPE, 1, 16);
        omDelPrcObj(stretch);
        MBModelDispOff(sl_beam);
        for (p = 0; p < 4; p++) {
            if (hit & (1 << p)) {
                guest_player_motion(p, -1, 2); // up again behind the closed wipe, as MP2 has them at the hub
            }
        }
        closed = 1;
    } else {
        for (k = 0; k < 20; k++) {
            HuPrcVSleep();
        }
    }
    sl_wipe_to(wl_space(SL_HUB), closed, 1);
    guest_sound(0x122);
    pl_say(SL_BOWSER_SPEAKER, 0x254, 0);
    for (p = 0; p < 4; p++) {
        if (hit & (1 << p)) {
            s32 coins = GwPlayer[p].coin;

            MBCoinChangeCreate(p, -coins);
            MBCoinTakeCreate(p, -coins);
        }
    }
    HuPrcSleep(30);
    combined_board_trace(52, hit, GwPlayer[0].coin | GwPlayer[1].coin << 8, GwPlayer[2].coin | GwPlayer[3].coin << 8);
}

// One of the countdown's spaces (passed, MP2's 8010EA40): the countdown goes down one, shown at the hub, and at 0 the
// beam fires and it starts again at 5. The player stands still for it, and the number changes as its sound starts, held
// for 20 frames, as MP2 has both (it waited 30 more before the change, the player walking on the spot: #1137, #1138).
static void SlLaser(void) {
    s32 passes = SL_PASSES + 1;

    combined_board_trace(51, MBMasuCurGet(), 5 - passes, GwSystem.current_player_index);
    MBPlayerMotionSet(-1, -1, 2);
    func_800DBEC0_shared_board(GwSystem.current_player_index); // the steps left hidden, as MP2 shows none here
    sl_look(SL_HUB);
    guest_sound(0x3BF);
    GwSystem.boardData.bytes[14] = passes;
    sl_count_show(); // 0 as it fires
    HuPrcSleep(20);
    if (passes >= 5) {
        combined_banks_hold(1); // MP2's 8010EA40 stops the banks for the beam
        sl_beam_fire();      // back at the hub as it ends
        combined_banks_hold(0);
        guest_sound(0x3BF);
        GwSystem.boardData.bytes[14] = 0;
        sl_count_show();
        HuPrcSleep(10);
    }
    wl_pan_back(wl_space(SL_HUB), WL_PAN);
    func_800DB884_shared_board(GwSystem.current_player_index);
}

// A computer's answer at a Patrol desk, MP2's (its 8010F680, by the desk: 80111964 at space 7, 801119A0 at 3). With
// the Star at some places (1 to 4 from space 7, 0 to 2 from 3) it sets a trap 9 times in 10 (an easy one 6), or under
// 10 coins says no 8 times in 10 (5); with it at 0 or 6 from space 7, or 6 from 3, alike under 25 coins, else yes (from
// space 7 one time in 2). Else no, or from space 3 no 7 times in 10.
static s32 sl_patrol_cpu(s32 t) {
    s32 coins = GwPlayer[GwSystem.current_player_index].coin;

    if (star_at(t ? 0x07 : 0x1E)) {
        return coins < 10 ? mp2_cpu(1, 80, 50) : mp2_cpu(0, 90, 60);
    }
    if (star_at(t ? 0x40 : 0x41)) {
        return coins < 25 ? mp2_cpu(1, 80, 50) : t ? mp2_cpu(0, 90, 60) : mp2_cpu(0, 50, 50);
    }
    return t ? mp2_cpu(1, 70, 70) : 1;
}

// The Snifit Patrol's desk on a road (passed, MP2's 8010F8E0): for 5 coins its Snifit sets a speed trap on the road,
// walking out to it. A computer's answer is MP2's (sl_patrol_cpu).
static void SlPatrol(void) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s32 t = space == 3;
    s32 ret = -1;

    if ((!t && space != 7) || cur >= 4) {
        return;
    }
    combined_board_trace(53, space, SL_TRAP(t), GwPlayer[cur].coin);
    MBPlayerMotionSet(-1, -1, 2); // standing, as MP2 has the player here
    func_800DBEC0_shared_board(cur); // the steps left hidden, as MP2 shows none at the desk
    sl_look(sl_patrol_desk[t]);
    if (SL_TRAP(t)) {
        pl_say(-1, 0x42A, 0);
    } else if (GwPlayer[cur].coin < 5) {
        pl_say(SL_SNIFIT_SPEAKER, 0x429, 0);
    } else {
        ret = pl_ask(SL_SNIFIT_SPEAKER, 0x428, 5, sl_patrol_cpu(t));
        if (ret == 0) {
            MBCoinChangeCreate(cur, -5);
            MBCoinTakeCreate(cur, -5);
            HuPrcSleep(30);
            pl_say(SL_SNIFIT_SPEAKER, 0x42C, 0);
            // MP2's cruiser comes out from the post and over 20 frames to the trap, facing its way (8010F8E0), then
            // holds there 20 frames before the Snifit speaks again.
            if (sl_snifit[t] != NULL) {
                HuVecCopy3F(&sl_snifit[t]->coords, wl_space(sl_snifit_post[t]));
                MBModelDispOn(sl_snifit[t]);
                sl_walk(sl_snifit[t], wl_space(sl_snifit_trap[t]), 20);
            }
            HuPrcSleep(20);
            GwSystem.boardData.bytes[12 + t] = 1;
            sl_snifit_place(t);
            pl_say(SL_SNIFIT_SPEAKER, 0x42D, 0);
        } else {
            pl_say(SL_SNIFIT_SPEAKER, 0x42B, 0);
        }
    }
    combined_board_trace(53, space, SL_TRAP(t), ret);
    wl_pan_back(wl_space(sl_patrol_desk[t]), WL_PAN);
    func_800DB884_shared_board(cur);
}

// The police car down road t (MP2's 8011012C): from the road's start to its end at MP2's speeds, turning toward each
// next space over 5 frames, the camera on it until it heads for the road's last space, then held as it drives off.
// Each player standing on the road waits for it, facing it, and once it is near runs on ahead of it (8010FE08): along
// the road to the space before its last at the car's speed, each at its own place beside the road's line (80111AB4),
// then off onto the road's let-off space, where it stays; nobody rides the car. With the road's trap set it is the car
// with its siren on, a little faster, and once it is past the trap the Snifit's cruiser gives chase behind it down the
// road to its end (8010FBD8); the trap is taken up. MP2 closes on its question mark and opens on the car with it (its
// wipe type 4, a ? space's happening's), and closes and opens on the current player with it again at the end; MP3's
// stripes crossed them in black bands.
#define SL_POLICE_WIPE 24    // MP2's wipe type 4 (chance_time.c's MP2_WIPE)
#define SL_POLICE_NEAR 31.0f // how near the car comes before a player on the road runs (8010FE08)
#define SL_POLICE_FAST 24    // the trap's roads' last run, at half again the speed (80111AA0)

void func_80007EC0_main(s32 speed); // MP3's sound driver: every sound effect playing faded out (MP2's 80015950)

typedef struct {
    Object* o;
    f32 yaw;  // its facing now, guest_face's degrees
    f32 turn; // the turn still to make, the short way
    s32 left;
} SlTurn;

static const s16* sl_police_road;
static Object* sl_police_car;
static f32 sl_police_speed;
static s16 sl_police_let_off;
static s8 sl_rider_seat[4];  // each player's place among the riders (80111AB4's, in the road's order), -1 for none
static s8 sl_rider_phase[4]; // 0 waiting for the car, 1 running the road, 2 onto the let-off space, 3 let off
static s16 sl_rider_next[4]; // the road's space it runs to (while waiting, the one after its own)
static Object* sl_chaser;
static s32 sl_chase_wait; // frames before the cruiser sets off, -1 while it isn't sent
static s16 sl_chase_next;
static SlTurn sl_chase_turn;

// An object turned toward a place over 5 frames, the shorter way (MP2's 80056B78), a step a frame. Its rot is the way
// it faces (guest_face), not angles, so the turn is made on the yaw it points along and written back as a facing.
static void sl_turn_start(SlTurn* tn, Object* o, Vec* toward) {
    Vec dir;
    f32 turn;

    tn->o = o;
    MBVecDirGet(&o->coords, toward, &dir);
    tn->yaw = guest_yaw(&o->rot);
    turn = guest_yaw(&dir) - tn->yaw;
    while (turn > 180.0f) {
        turn -= 360.0f;
    }
    while (turn < -180.0f) {
        turn += 360.0f;
    }
    tn->turn = turn;
    tn->left = 5;
}

static void sl_turn_step(SlTurn* tn) {
    f32 d;

    if (tn->left <= 0) {
        return;
    }
    d = tn->turn / tn->left;
    tn->yaw += d;
    tn->turn -= d;
    tn->left--;
    guest_face(tn->o, tn->yaw);
}

// A step toward a place at a speed a frame (MP2's 80056F0C): 1 once there.
static s32 sl_step(Vec* at, Vec* to, f32 speed) {
    f32 d = HuVecDistance(to, at);

    if (d <= speed) {
        HuVecCopy3F(at, to);
        return 1;
    }
    at->x += (to->x - at->x) / d * speed;
    at->y += (to->y - at->y) / d * speed;
    at->z += (to->z - at->z) / d * speed;
    return 0;
}

// A rider's place by a space: its own offset from the space, x and z alike (80111AB4).
static void sl_rider_spot(s32 p, s16 space, Vec* out) {
    HuVecCopy3F(out, wl_space(space));
    out->x += sl_ride_x[sl_rider_seat[p]];
    out->z += sl_ride_x[sl_rider_seat[p]];
}

// A player on the road, a frame of its 8010FE08.
static void sl_rider_step(s32 p) {
    Object* o = GwPlayer[p].player_obj;
    const s16* road = sl_police_road;
    s32 next = sl_rider_next[p];
    Vec to;

    switch (sl_rider_phase[p]) {
    case 0:
        if (HuVecDistance(wl_space(road[next - 1]), &sl_police_car->coords) >= SL_POLICE_NEAR) {
            face_to(o, &sl_police_car->coords);
            return;
        }
        guest_voice(0x111, p);
        MBPlayerVibrate(p, 2);
        guest_player_motion(p, 1, 2); // running, MP2's motion 1, on its own model
        combined_board_trace(55, p, road[next - 1], next - 1);
        sl_rider_phase[p] = road[next + 1] < 0 ? 2 : 1;
        return;
    case 1:
    case 2:
        sl_rider_spot(p, sl_rider_phase[p] == 1 ? road[next] : sl_police_let_off, &to);
        face_to(o, &to);
        if (sl_step(&o->coords, &to, sl_police_speed)) {
            if (sl_rider_phase[p] == 2) {
                guest_player_motion(p, -1, 2);
                sl_rider_phase[p] = 3;
            } else if (road[next + 2] < 0) {
                sl_rider_phase[p] = 2;
            } else {
                sl_rider_next[p]++;
            }
        }
        return;
    }
}

// The cruiser giving chase, a frame of its 8010FBD8: 10 frames after the car passes the trap's space on, from the trap
// down the road behind the car to the road's end, speeding up from 3 a frame by a 13th each space for its first 11.
static void sl_chase_step(void) {
    const s16* road = sl_police_road;
    s32 k = sl_chase_next - SL_CHASE_STEP + 1;

    if (sl_chaser == NULL || sl_chase_wait < 0 || road[sl_chase_next] < 0) {
        return;
    }
    if (sl_chase_wait > 0) {
        sl_chase_wait--;
        return;
    }
    sl_turn_step(&sl_chase_turn);
    if (sl_step(&sl_chaser->coords, wl_space(road[sl_chase_next]), k > 1 && k <= 11 ? 3.0f + k / 13.0f : 3.0f)) {
        sl_chase_next++;
        if (road[sl_chase_next] >= 0) {
            sl_turn_start(&sl_chase_turn, sl_chaser, wl_space(road[sl_chase_next]));
        }
    }
}

static void sl_police_crowd(void) {
    s32 p;

    while (1) {
        for (p = 0; p < 4; p++) {
            if (sl_rider_seat[p] >= 0) {
                sl_rider_step(p);
            }
        }
        sl_chase_step();
        HuPrcVSleep();
    }
}

static void sl_police(s32 t) {
    s32 r = t * 2 + SL_TRAP(t);
    const s16* road = sl_roads[r];
    Object* car = sl_car[SL_TRAP(t)];
    Process* crowd;
    SlTurn turn;
    s32 riders = 0;
    u32 mask = 0;
    s32 arrived;
    s32 n;
    s32 j;
    s32 p;
    s32 link = -1;
    s32 at = -1;

    for (n = 0; road[n] >= 0; n++) {
    }
    combined_board_trace(54, MBMasuCurGet(), r, GwSystem.current_player_index);
    if (car == NULL) {
        return;
    }
    sl_police_road = road;
    sl_police_car = car;
    sl_police_speed = SL_TRAP(t) ? 3.0f : 2.5f;
    sl_police_let_off = sl_let_off[r];
    sl_chaser = SL_TRAP(t) ? sl_snifit[t] : NULL;
    sl_chase_wait = -1;
    turn.left = 0;
    // The players on the road, in its order from its start (their places beside it by that order).
    for (p = 0; p < 4; p++) {
        sl_rider_seat[p] = -1;
    }
    for (j = 0; j < n - 1; j++) {
        for (p = 0; p < 4; p++) {
            if (sl_rider_seat[p] < 0 && sl_at(p) == road[j]) {
                sl_rider_seat[p] = riders++;
                sl_rider_phase[p] = 0;
                sl_rider_next[p] = j + 1;
                mask |= 1 << p;
            }
        }
    }
    wl_wipe_out(SL_POLICE_WIPE);
    MBStatusHideAll(); // MP2 hides the players' panels for the ride (its 80110334 to 801105E8)
    HuVecCopy3F(&car->coords, wl_space(road[0]));
    face_to(car, wl_space(road[1]));
    MBModelDispOn(car);
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(&car->coords);
    MBCameraPos3DSet(&car->coords);
    crowd = omAddPrcObj(sl_police_crowd, 0x4800, 0, 0);
    HuPrcSleep(5);
    wl_wipe_in(SL_POLICE_WIPE);
    guest_sound(0x3BA);
    for (j = 1; j < n; j++) {
        Vec* to = wl_space(road[j]);
        f32 speed = j - 1 == SL_POLICE_FAST ? sl_police_speed * 1.5f : sl_police_speed;

        do {
            arrived = sl_step(&car->coords, to, speed);
            sl_turn_step(&turn);
            HuPrcVSleep();
        } while (!arrived);
        if (sl_chaser != NULL && j == SL_CHASE_STEP) {
            guest_sound(0x3B9);
            sl_chase_next = SL_CHASE_STEP;
            sl_turn_start(&sl_chase_turn, sl_chaser, wl_space(road[SL_CHASE_STEP])); // off its trap onto the road
            sl_chase_wait = 10;
        }
        if (j + 1 < n) {
            sl_turn_start(&turn, car, wl_space(road[j + 1]));
            if (j + 2 >= n) {
                MBCameraFocusModeSet(3); // held where it is as the car heads off the road's end
            }
        }
    }
    wl_wipe_out(SL_POLICE_WIPE);
    func_80007EC0_main(30); // the sirens, as MP2 does here (80110570): they played on into the next turn (#1136)
    omDelPrcObj(crowd);
    MBModelDispOff(car);
    if (sl_chaser != NULL) {
        GwSystem.boardData.bytes[12 + t] = 0;
        sl_snifit_place(t); // gone with its trap
    }
    for (p = 0; p < 4; p++) {
        if (sl_rider_seat[p] < 0) {
            continue;
        }
        if (sl_rider_phase[p] != 3) {
            guest_player_motion(p, -1, 2);
        }
        if (space_place(sl_police_let_off, &link, &at)) {
            MBMoveMasuSet(p, link, at);
        }
    }
    // Placed once all of them are there, since each one's place goes by how many share the space.
    for (p = 0; p < 4; p++) {
        if (sl_rider_seat[p] >= 0) {
            MBPlayerPosFixSet(p, 0);
        }
    }
    guest_make_room(0);
    combined_board_trace(54, sl_police_let_off, mask, SL_TRAP(t));
    MBStatusShowAll();
    wl_camera_back();
    wl_wipe_in(SL_POLICE_WIPE);
}

// Landing on one of the roads' ? spaces (MP2's 80110658 for road 0, 80110674 for road 1).
static void SlPolice(void) {
    s16 space = MBMasuCurGet();
    s32 i;

    for (i = 0; i < 5; i++) {
        if (sl_police_from[i] == space) {
            sl_police(i >= 2);
        }
    }
}

// Its ? spaces are the roads' (SlPolice). A test's (COMBINED_BOARD_HAPPEN, a blue space made one) sends the car down
// the nearer road.
static void sl_happening(void) {
    Vec* here = wl_space(MBMasuCurGet());
    s32 own = 0;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (sl_police_from[i] == MBMasuCurGet()) {
            return;
        }
    }
    for (i = 1; i < 5; i++) {
        if (HuVecDistance(wl_space(sl_police_from[i]), here) < HuVecDistance(wl_space(sl_police_from[own]), here)) {
            own = i;
        }
    }
    combined_board_trace(44, MBMasuCurGet(), sl_police_from[own], GwSystem.current_player_index);
    sl_police(own >= 2);
}

// A computer's way at the hub, MP2's (its 8010E828): its tables for the first three ways in turn (80111224, 8011129C,
// 80111344), the first that says yes taken, else the fourth. Each says yes by where the Star is, the computer's coins
// and steps left and whether it has a Skeleton Key (its gate's way, the second).
static s32 sl_hub_cpu(void) {
    s32 cur = GwSystem.current_player_index;
    s32 coins = GwPlayer[cur].coin;
    s32 key = MBItemFind(cur, ITEM_SKELETON_KEY) != -1;
    s32 n = steps_left();

    if (star_at(0x41)   ? (coins >= 25 || n < (star_at(0x01) ? 18 : 16) ? mp2_cpu(0, 100, 70) : mp2_cpu(0, 0, 20)) == 0
        : star_at(0x20) ? !key && n == 6 && mp2_cpu(0, 100, 70) == 0
        : star_at(0x02) ? coins < 17 && mp2_cpu(0, 20, 20) == 0
                        : 0) {
        return 0;
    }
    if (star_at(0x02)   ? (coins >= 20 || (steps_in(0x03) && coins >= 17)) && mp2_cpu(0, 100, 70) == 0
        : star_at(0x04) ? 0
        : key           ? mp2_cpu(0, 100, 70) == 0
                        : coins >= 30 && mp2_cpu(0, 10, 20) == 0) {
        return 1;
    }
    if (star_at(0x08)   ? (!steps_in(0x300) && (coins >= 20 || n < 11) ? mp2_cpu(0, 100, 70) : mp2_cpu(0, 0, 20)) == 0
        : star_at(0x10) ? (coins >= 20 || n < 18 ? mp2_cpu(0, 100, 70) : mp2_cpu(0, 0, 20)) == 0
        : star_at(0x20) ? !key && mp2_cpu(0, 100, 70) == 0
                        : 0) {
        return 2;
    }
    return 3;
}

// The current player's choice of n ways (arrows: the space each leads to, then -1) with MP3's arrows, any number of
// ways (Chilly Waters' MB1Ev_Branch4's window), one toward each way; a computer takes best. Returns the way's index.
void MB1_BranchHelpStart(void);

static s32 guest_choose_arrows(s16* arrows, s32 n, s32 best) {
    s32 cur = GwSystem.current_player_index;
    UnkEA790Struct* win;
    s32 sel;
    s32 i;

    MBPlayerMotionSet(-1, -1, 2);
    HuPrcVSleep();
    MB1_BranchHelpStart();
    win = func_800D76A0_shared_board(cur, arrows);
    func_800D742C_shared_board(win, cur, 0);
    if (MBPlayerComCheck(-1) != 0) {
        for (i = 0; i < best; i++) {
            func_800D7250_shared_board(win, -2);
        }
        func_800D7250_shared_board(win, -4);
    }
    sel = func_800D7518_shared_board(win);
    func_800D6CA0_shared_board(win);
    MB1_BranchHelpEnd();
    return sel < 0 || sel >= n ? 0 : sel;
}

// The hub's four-way fork (passed, MP2's 8010E828), MP3's arrows (guest_choose_arrows). A computer's way is MP2's
// (sl_hub_cpu).
static void SlFork4(void) {
    s32 best = MBPlayerComCheck(-1) != 0 ? sl_hub_cpu() : -1;
    s32 sel = guest_choose_arrows(sl_hub_arrows, 4, best);

    combined_board_trace(56, MBMasuCurGet(), sel, best);
    MBMoveNextMasuSet(-1, sl_hub_paths[sel], 0);
}

static s32 test_start_pending;

static void space_land_setup(GuestBoard* g) {
    s32 t;

    for (t = 0; t < 2; t++) {
        sl_snifit[t] = guest_model(0x84);
        sl_snifit_place(t);
        if ((sl_car[t] = guest_model(0x85 + t)) != NULL) {
            MBModelDispOff(sl_car[t]);
        }
    }
    // The countdown over the hub, MP2's 80106A74: at 0.6 its size, its y -5, its number its texture's frame.
    sl_count_anim = -1;
    sl_count_data = NULL;
    if ((sl_count = guest_model(0x87)) != NULL) {
        sl_count->flags |= 2;
        HuVecCopy3F(&sl_count->coords, wl_space(SL_HUB));
        sl_count->coords.y = -5.0f;
        sl_count->scale.x = sl_count->scale.y = sl_count->scale.z = 0.6f;
        if ((sl_count_data = guest_file(g->fs, 0xA, 0x1E8)) != NULL) {
            sl_count_anim = HmfAnimCreate(HmfModelData[sl_count->omObj1->model[0]].hmf, sl_count_data, 0,
                                          "b004_0400_DEF");
        }
        sl_count_show();
        MBKinokoEffKillHookSet(&sl_exit);
    }
    if ((sl_beam = guest_model(0x88)) != NULL) {
        MBModelDispOff(sl_beam);
    }
    if (test_start_pending && g->testStart >= 0 && (g->testStart & 0x7FF) == 69) {
        GwSystem.boardData.bytes[14] = 4; // a test's start at the countdown's first space: one pass to fire
    }
    guest_happening = sl_happening;
    combined_board_trace(13, SL_PASSES | SL_TRAP(0) << 8 | SL_TRAP(1) << 9,
                         sl_snifit[0] != NULL && sl_snifit[1] != NULL && sl_car[0] != NULL && sl_car[1] != NULL,
                         (sl_count != NULL && sl_beam != NULL) | (sl_count_anim != -1) << 1);
}

// ---- Mystery Land's own (MP2's, its board's overlay): its ? spaces' zone warps, each of its five zones' ? spaces
// carrying the lander to its zone's place (the fifth's to one of the others' at random); the Slow Curse, cast for
// 5 coins at its two shrines on any player not cursed already, who rolls 1 to 3 on their next turn (MP3's slow dice,
// as its Slowshroom's); and the UFO, which for 10 coins carries a player from one relic to the other (one time in six
// to the board's far corner instead), the walk going on from there. MP2's as MP3 code on MP3's rules, their text
// MP2's own. Its gates are BoardEntry's (src/boards.cpp), as Pirate Land's.
#define MYSTERY_LAND 8 // its boards[] number (src/boards.cpp)
#define ML_CURSED ((u8)GwSystem.boardData.bytes[12]) // the players cursed (bit p), MP2's 800F8CE4[p]
#define ML_CURSE_SPEAKER 0x1C
#define ML_ALIEN_SPEAKER 0x1D
#define ML_CURSE_FEE 5
#define ML_UFO_FEE 10
#define ML_FAR_CORNER 72 // where the UFO's malfunction sets down (MP2's 0x48)

// Each zone's ? spaces (MP2's 8010EA94 to 8010EB04, each its zone's) and where each of the first four warps to
// (801110BC); the fifth's go to one of those.
static const s16 ml_zone_spaces[5][4] = {
    { 42, 64, 1, 6 }, { 22, 27, 29, 34 }, { 41, 47, 50, 55 }, { 63, 65, 71, -1 }, { 73, 76, 78, -1 },
};
static const s16 ml_zone_to[4] = { 15, 39, 56, 0 };
// The curse's shrines (spaces passed) and the place the camera turns to at each (MP2's 8010F098).
static const s16 ml_shrine[2] = { 105, 111 };
static const s16 ml_shrine_face[2] = { 83, 87 };
// The relics (passed), where the UFO lands beside each (8011170C) and where the walk goes on (80111714): one relic's
// rider is set down at the other's.
static const s16 ml_relic[2] = { 103, 109 };
static const s16 ml_relic_pad[2] = { 89, 88 };

// The event models are MP2's, drawn at its size: MP3 draws a board model at a tenth of its scale as MP2 does, so an
// offset from a player (the cloud's height, the beam's drop, a ride into it) is MP2's own, as is a distance on the
// board (Western Land's, above).
static Object* ml_cloud[4]; // the curse over each cursed player (MP2's 0x8A)
static Object* ml_ufo;      // the UFO's shadow (0x89, MP2's ufo_kage: MP2 never shows the saucer itself)
static Object* ml_beam;     // its beam (0x8B)

static void ml_size(Object* o, f32 s) {
    o->scale.x = s;
    o->scale.y = s;
    o->scale.z = s;
}

// MP2's message with a player's name its insert (MP2's 0x11, MP3's insert 0).
static void ml_window(s32 speaker, s32 id, s32 who) {
    GuestBoard* g = guest_board();

    combined_board_message(id, wl_text);
    guest_portrait = speaker >= 0 && g != NULL ? (s32)rom_word(g->rom + MP2_PORTRAITS + speaker * 4) : -1;
    MBDlgWinInsertCreate(speaker >= 0 ? 0 : -1, (s32)wl_text, GwPlayer[who].chr + 0x1C00, 0, 0, 0, 0);
    guest_portrait = -1;
}

// The curse's figure (its "cloud" here, a Shy Guy) over each cursed player's head, as MP2's (its 801068A8, a process
// a figure each, 80106B44): on their place 20 up, turned as they are, and circling there, its angle on 5 degrees a
// frame and its circle's radius out from 0 by 0.25 a frame to 5. It circles from the curse's message on (the cast's
// 8010F56C), and from the board's start for a player cursed already (80106BBC), till it has faded on their next turn;
// before that it holds over them.
static f32 ml_cloud_angle[4];
static f32 ml_cloud_radius[4];
static u8 ml_cloud_circling; // bit p: player p's figure circles

static void ml_cloud_mover(void) {
    s32 p;

    while (1) {
        for (p = 0; p < 4; p++) {
            Object* o = ml_cloud[p];
            Object* me = GwPlayer[p].player_obj;

            if (o == NULL || !((ML_CURSED | ml_cloud_circling) >> p & 1)) {
                continue;
            }
            o->coords.x = me->coords.x;
            o->coords.y = me->coords.y + 20.0f;
            o->coords.z = me->coords.z;
            o->rot = me->rot;
            if (ml_cloud_circling >> p & 1) {
                o->coords.x += pl_sin(ml_cloud_angle[p]) * ml_cloud_radius[p];
                o->coords.z += pl_sin(ml_cloud_angle[p] + 90.0f) * ml_cloud_radius[p];
                ml_cloud_angle[p] += 5.0f;
                if (ml_cloud_angle[p] >= 360.0f) {
                    ml_cloud_angle[p] -= 360.0f;
                }
                if (ml_cloud_radius[p] <= 5.0f) {
                    ml_cloud_radius[p] += 0.25f;
                }
            }
        }
        HuPrcVSleep();
    }
}

static void ml_cloud_circle(s32 p, s32 on) {
    ml_cloud_angle[p] = 0.0f;
    ml_cloud_radius[p] = 0.0f;
    ml_cloud_circling = on ? (ml_cloud_circling | 1 << p) : (ml_cloud_circling & ~(1 << p));
}

// Its see-through: MP2's figure is drawn at alpha 0xA0 (its materials', 8002D0A0 there).
static void ml_cloud_alpha(Object* o, s32 a) {
    func_8001F9E4_main(o->omObj1->model[0], a);
}

// It fades in over the player's head (the cast, 8010F450: alpha 0 up by 12 a frame to 0xA0) or out (the cursed
// player's next turn, 8010E6AC: from 0xA0 down by 12 a frame), as MP2's does; it never grows or shrinks.
static void ml_cloud_show(s32 p, s32 up) {
    Object* o = ml_cloud[p];
    s32 a;

    if (o == NULL) {
        return;
    }
    if (up) {
        ml_cloud_circle(p, 0);
        ml_size(o, 1.0f);
        o->coords.x = GwPlayer[p].player_obj->coords.x;
        o->coords.y = GwPlayer[p].player_obj->coords.y + 20.0f;
        o->coords.z = GwPlayer[p].player_obj->coords.z;
        ml_cloud_alpha(o, 0);
        MBModelDispOn(o);
        for (a = 0; a <= 0xA0; a += 12) {
            ml_cloud_alpha(o, a);
            HuPrcVSleep();
        }
        ml_cloud_alpha(o, 0xA0);
        return;
    }
    for (a = 0xA0; a >= 0; a -= 12) {
        ml_cloud_alpha(o, a);
        HuPrcVSleep();
    }
    ml_cloud_alpha(o, 0);
    MBModelDispOff(o);
    ml_cloud_alpha(o, 0xA0);
    ml_cloud_circle(p, 0);
}

// The warp's sparkles, MP2's (its emitter 80049B2C, type 3, on the player): one a frame of its model 0xA00E3, made 10
// over the player, up to 5 off on each axis at random, where it stays; it grows as the sine of 90/16 degrees a frame
// and is gone after 16 frames (80049900), so 16 are out at once.
#define ML_SPARKLE_MODEL 0x000A00E3
#define ML_SPARKLES 16
static Object* ml_sparkle[ML_SPARKLES];
static s8 ml_sparkle_age[ML_SPARKLES];

static f32 ml_jitter(void) {
    return (rand8() % 200 - 100) * 0.05f;
}

// The sparkles a frame on, and a new one over o (NULL: none).
static void ml_sparkles_step(Object* o) {
    s32 i;

    for (i = 0; i < ML_SPARKLES; i++) {
        if (ml_sparkle[i] == NULL || ml_sparkle_age[i] < 0) {
            continue;
        }
        if (++ml_sparkle_age[i] >= 16) {
            MBModelDispOff(ml_sparkle[i]);
            ml_sparkle_age[i] = -1;
            continue;
        }
        ml_size(ml_sparkle[i], pl_sin(ml_sparkle_age[i] * (90.0f / 16)));
    }
    if (o == NULL) {
        return;
    }
    for (i = 0; i < ML_SPARKLES && ml_sparkle[i] != NULL && ml_sparkle_age[i] >= 0; i++) {
    }
    if (i == ML_SPARKLES) {
        return;
    }
    if (ml_sparkle[i] == NULL &&
        (ml_sparkle[i] = MBModelFileCreate(GUEST_DATA | ML_SPARKLE_MODEL, -1, 1.0f, 0.0f, NULL)) == NULL) {
        return;
    }
    ml_sparkle[i]->coords.x = o->coords.x + ml_jitter();
    ml_sparkle[i]->coords.y = o->coords.y + 10.0f + ml_jitter();
    ml_sparkle[i]->coords.z = o->coords.z + ml_jitter();
    ml_size(ml_sparkle[i], 0.0f);
    MBModelDispOn(ml_sparkle[i]);
    ml_sparkle_age[i] = 0;
}

// Some frames of sparkles over o.
static void ml_sparkles_for(Object* o, s32 frames) {
    while (frames-- > 0) {
        ml_sparkles_step(o);
        HuPrcVSleep();
    }
}

// All of them gone at once (MP2's 80049FA0).
static void ml_sparkles_kill(void) {
    s32 i;

    for (i = 0; i < ML_SPARKLES; i++) {
        if (ml_sparkle[i] != NULL) {
            MBModelKill(ml_sparkle[i]);
            ml_sparkle[i] = NULL;
        }
    }
}

// A player's size left to an event (on), or MP3's again: a process each player's model comes with
// (MBPlayerModelCreate's) puts it back to 1 every frame, unless this bit of their stat is set (MP3's PLAYER_UNK_04).
static void ml_size_hold(s32 p, s32 on) {
    if (on) {
        GwPlayer[p].stat |= 4;
    } else {
        GwPlayer[p].stat &= ~4;
    }
}

// The player's width (x and z) at a share of their size, their height whole: MP2's warp thins them to a line.
static void ml_width(Object* o, f32 size, f32 share) {
    o->scale.x = size * share;
    o->scale.y = size;
    o->scale.z = size * share;
}

// A zone's warp (landing on one of its ? spaces, MP2's 8010E738): in MP2's sparkles, the lander thins to a line over
// 15 frames and is gone, moved to the zone's place at once, the sparkles going on there; MP2's wipe (its type 6, a
// square closing on the middle, 16 frames) closes on where they were, opens on the zone's place, and there, 10 frames
// of sparkles alone later, they widen back in from a line. MP3 then turns them to face the camera and pays the blue
// space they were set down on, as MP2 does: its landing (10C230.c) looks up the player's space again after the
// landing's events, which this is one of.
#define ML_WARP_WIPE 26 // MP2's wipe type 6 (chance_time.c's MP2_WIPE)

static void ml_warp(s32 zone) {
    s32 cur = GwSystem.current_player_index;
    Object* me = GwPlayer[cur].player_obj;
    f32 size = me->scale.x;
    s32 link;
    s32 at;
    s32 k;

    if (zone >= 4) {
        zone = rand8() & 3;
    }
    combined_board_trace(57, MBMasuCurGet(), zone, ml_zone_to[zone]);
    if (!space_place(ml_zone_to[zone], &link, &at)) {
        return;
    }
    MBPlayerMotionSet(-1, -1, 2);
    guest_sound(0x3EE);
    ml_sparkles_for(me, 10);
    ml_size_hold(cur, 1);
    for (k = 0; k < 15; k++) {
        ml_width(me, size, 1.0f - k / 15.0f);
        ml_sparkles_for(me, 1);
    }
    ml_size(me, 0.0f);
    ml_sparkles_for(me, 1);
    wl_player_shown(cur, 0);
    MBCameraFocusStaticPosSet(&me->coords); // the camera stays till the wipe has closed
    MBCameraFocusModeSet(2);
    guest_arrive(link, at, 15);
    MBPlayerPosFixSet(cur, 0);
    guest_wipe_start(ML_WARP_WIPE, 1, 16);
    ml_sparkles_for(me, 17);
    guest_wipe_end();
    ml_sparkles_kill();
    wl_camera_back();
    guest_wipe(ML_WARP_WIPE, 0, 16);
    guest_sound(0x3EE);
    wl_player_shown(cur, 1);
    ml_sparkles_for(me, 10);
    for (k = 1; k <= 15; k++) {
        ml_width(me, size, k / 15.0f);
        ml_sparkles_for(me, 1);
    }
    ml_size(me, size);
    ml_size_hold(cur, 0);
    ml_sparkles_for(me, 5);
    ml_sparkles_kill();
    combined_board_trace(57, MBMasuCurGet(), link, at);
}

static s32 ml_zone_of(s16 space) {
    s32 z;
    s32 i;

    for (z = 0; z < 5; z++) {
        for (i = 0; i < 4; i++) {
            if (ml_zone_spaces[z][i] == space) {
                return z;
            }
        }
    }
    return -1;
}

static void MlWarp(void) {
    s32 zone = ml_zone_of(MBMasuCurGet());

    if (zone >= 0) {
        ml_warp(zone);
    }
}

// MP2's message with its choices (lines with MP2's 0x0C), those of players in drop left out (MP3's window can't grey
// one out, as MP2's does), and its blank lines.
static void ml_choices_text(s32 id, u32 drop) {
    char* in;
    char* out;
    char* line;
    s32 choice = 0;

    combined_board_message(id, wl_text);
    for (in = out = wl_text; *in != 0;) {
        s32 is_choice = 0;
        s32 blank = 1;
        char* end;

        line = in;
        for (end = in; *end != 0 && *end != 0x0A; end++) {
            if (*end == 0x0C) {
                is_choice = 1;
            }
            if ((u8)*end > 0x1A || *end == 0x0C) {
                blank = 0;
            }
        }
        in = *end != 0 ? end + 1 : end;
        if (is_choice) {
            choice++;
            if (choice <= 4 && (drop >> (choice - 1) & 1)) {
                continue;
            }
        }
        if (blank && line != wl_text) {
            continue;
        }
        while (line < in) {
            *out++ = *line++;
        }
    }
    if (out > wl_text && out[-1] == 0x0A) {
        out--;
    }
    *out = 0;
}

// A shrine (passed, MP2's 8010F098): for 5 coins, the Slow Curse cast on a player not cursed already (the caster
// too), shown over their head till their next turn, when they roll 1 to 3. A computer never casts it, as MP2's never
// does: its table (8010EB20's 80111200) would cast with the Star at places 4 to 6 and another player near it, but its
// test for that (its 0xE) never passes, so it says no. To another player and back it wipes through its Shy Guy mask
// (its wipe type 12), where MP3's stripes crossed it in black bands.
static void MlCurse(void) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s32 shrine = space == ml_shrine[1];
    u32 cursed = ML_CURSED;
    Process* proc;
    s32 ret = -1;
    s32 who = -1;
    s32 map;
    s32 shown[4];
    s32 n;
    s32 p;

    if (cur >= 4 || (space != ml_shrine[0] && space != ml_shrine[1])) {
        return;
    }
    combined_board_trace(58, space, cursed, GwPlayer[cur].coin);
    func_800DBEC0_shared_board(cur);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, ml_shrine_face[shrine]);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    if ((cursed & 0xF) == 0xF) {
        wl_say(ML_CURSE_SPEAKER, 0xF9);
    } else if (GwPlayer[cur].coin < ML_CURSE_FEE) {
        wl_say(ML_CURSE_SPEAKER, 0xF5);
    } else {
        while (1) {
            ret = pl_ask(ML_CURSE_SPEAKER, 0xF4, ML_CURSE_FEE, 1);
            if (ret != 0) {
                break;
            }
            for (n = 0, p = 0; p < 4; p++) {
                if (!(cursed >> p & 1)) {
                    shown[n++] = p;
                }
            }
            map = n;
            ml_choices_text(0xF6, cursed);
            while (1) {
                guest_portrait = (s32)rom_word(guest_board()->rom + MP2_PORTRAITS + ML_CURSE_SPEAKER * 4);
                MBDlgWinInsertCreate(0, (s32)wl_text, GwPlayer[0].chr + 0x1C00, GwPlayer[1].chr + 0x1C00,
                                     GwPlayer[2].chr + 0x1C00, GwPlayer[3].chr + 0x1C00, 0);
                guest_portrait = -1;
                who = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, 0);
                MBDlgWinClose();
                MBDlgWinKill();
                if (who != map) {
                    break;
                }
                MB1_MapScroll();
            }
            if (who >= 0 && who < n) {
                who = shown[who];
                break;
            }
            who = -1; // B: asked again, as MP2's
        }
    }
    combined_board_trace(58, space, ret, who);
    if (who >= 0) {
        MBCoinChangeCreate(cur, -ML_CURSE_FEE);
        MBCoinTakeCreate(cur, -ML_CURSE_FEE);
        HuPrcSleep(30);
        GwSystem.boardData.bytes[12] = ML_CURSED | 1 << who;
        if (who != cur) {
            wl_wipe_out(MP2_WIPE_SHYGUY_HAT);
            MBCameraFocusModeSet(4);
            MBCameraFocusVecSet(&GwPlayer[who].player_obj->coords);
            MBCameraPos3DSet(&GwPlayer[who].player_obj->coords);
            HuPrcSleep(5);
            wl_wipe_in(MP2_WIPE_SHYGUY_HAT);
        }
        guest_sound(0xD);
        ml_cloud_show(who, 1);
        guest_player_motion(who, 4, 2); // the cursed player's start, MP2's motion 4 (8010F4C4, 8010F4E4)
        guest_voice(0xFC, who);
        MBPlayerVibrate(who, 2);
        HuPrcSleep(20);
        ml_window(-1, 0xF7, who);
        func_800EC9DC_shared_board();
        MBDlgWinClose();
        MBDlgWinKill();
        ml_cloud_circle(who, 1);
        if (who != cur) {
            wl_wipe_out(MP2_WIPE_SHYGUY_HAT);
            wl_camera_back();
            wl_wipe_in(MP2_WIPE_SHYGUY_HAT);
        }
    }
    func_800DB884_shared_board(cur);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// The turn's start (mp3-patches/bowser_bomb.c's MBMasuEventCall(-5, 7), before MP3's own there): a cursed player is
// told (MP2's 8010E64C), the curse lifted, and rolls MP3's slow dice (its 0x10 board flag, as MP3's Slowshroom's turn
// start sets it).
void guest_turn_start(void) {
    s32 cur = GwSystem.current_player_index;

    if (guest_read == MAGMA_MOUNTAIN && guest_board() != NULL && cur < 4) {
        magma_turn_start(cur);
        return;
    }
    if (guest_read != MYSTERY_LAND || cur >= 4 || !(ML_CURSED >> cur & 1)) {
        return;
    }
    combined_board_trace(59, cur, ML_CURSED, 0);
    GwSystem.boardData.bytes[12] = ML_CURSED & ~(1 << cur);
    GWBoardFlagSet(0x10);
    wl_say(-1, 0xF8);
    ml_cloud_show(cur, 0);
}

// The UFO's beam (0x8B) down onto a player, from high to the ground, then wide (MP2's 0x30 offset, its x and z scale).
static void ml_beam_down(Vec* at) {
    s32 k;

    HuVecCopy3F(&ml_beam->coords, at);
    ml_beam->scale.x = ml_beam->scale.z = 0.05f;
    ml_beam->scale.y = 1.5f;
    MBModelDispOn(ml_beam);
    for (k = 100; k >= 0; k -= 10) {
        ml_beam->coords.y = at->y + k;
        HuPrcVSleep();
    }
    for (k = 2; k < 30; k++) {
        ml_beam->scale.x = ml_beam->scale.z = k / 30.0f;
        HuPrcVSleep();
    }
    ml_beam->scale.x = ml_beam->scale.z = 1.0f;
}

// And thin again, and back up.
static void ml_beam_up(Vec* at) {
    s32 k;

    for (k = 30; k > 0; k--) {
        ml_beam->scale.x = ml_beam->scale.z = k / 30.0f;
        HuPrcVSleep();
    }
    for (k = 0; k <= 100; k += 10) {
        ml_beam->coords.y = at->y + k;
        HuPrcVSleep();
    }
    MBModelDispOff(ml_beam);
}

// The current player drawn up into the beam (narrower and taller, rising) or set down out of it.
static void ml_beam_ride(Object* me, s32 up) {
    s32 cur = GwSystem.current_player_index;
    Vec size;
    f32 y = me->coords.y;
    s32 k;

    HuVecCopy3F(&size, &me->scale);
    ml_size_hold(cur, 1);
    for (k = 0; k < 15; k++) {
        f32 t = (up ? k : 14 - k) / 15.0f;

        me->scale.x = size.x * (1.0f - t);
        me->scale.y = size.y * (1.0f + t);
        me->scale.z = size.z * (1.0f - t);
        me->coords.y = y + (up ? k + 1 : -(k + 1)) * 6.0f;
        HuPrcVSleep();
    }
    HuVecCopy3F(&me->scale, &size);
    ml_size_hold(cur, 0);
}

// The player walked straight to a place at MP2's walk (2 a frame: its 80056FD4 at 2.0), facing it.
static void ml_walk(Object* me, Vec* to) {
    MBPlayerMotionSet(-1, 1, 2);
    sl_walk(me, to, (s32)(HuVecDistance(to, &me->coords) / 2.0f) + 1);
    MBPlayerMotionSet(-1, 0, 2);
}

// The camera eased from one place to another, held there (no fade: MP2's UFO ride has none).
static void ml_pan(Vec* from, Vec* to, s32 frames) {
    wl_pan(from, to, frames);
}

// A relic (passed, MP2's 8010F910): for 10 coins, the player walks up onto its top, the UFO (0x89) flies in, its beam
// takes them up, and it carries them (the panels hidden, at MP2's 2 a frame) to the other relic's top (one time in six,
// its navigation fails and sets them down at the board's far corner), where they walk down to its space and go on
// from there; no fade, as MP2's has none. A computer goes as MP2's does (its 8010F6B0's 801116DC and 801116F4): with the Star at
// places 2 to 5 from the first relic, 0, 1 or 6 from the second, 8 times in 10 (an easy one 5), else never.
static void MlUfo(void) {
    s32 cur = GwSystem.current_player_index;
    Object* me = GwPlayer[cur].player_obj;
    s16 space = MBMasuCurGet();
    s32 r = space == ml_relic[1];
    s32 fail = 0;
    s16 to;
    Process* proc;
    Vec at;
    Vec away;
    Vec from;
    s32 link;
    s32 at_link;
    s32 ret = -1;

    if (cur >= 4 || (space != ml_relic[0] && space != ml_relic[1])) {
        return;
    }
    combined_board_trace(60, space, GwPlayer[cur].coin, 0);
    func_800DBEC0_shared_board(cur);
    MBPlayerMotionSet(-1, -1, 2);
    func_800ED20C_shared_board(-1, 8, ml_relic_pad[r]);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    if (GwPlayer[cur].coin < ML_UFO_FEE) {
        wl_say(-1, 0x6CF);
    } else {
        ret = pl_ask(-1, 0x6CE, ML_UFO_FEE, star_at(r ? 0x43 : 0x3C) ? mp2_cpu(0, 80, 50) : 1);
    }
    if (ret == 0 && ml_ufo != NULL && ml_beam != NULL) {
        // Up onto the relic's top first, as MP2's player walks (8010FA88 to 8010FB3C).
        HuPrcSleep(10);
        ml_walk(me, wl_space(ml_relic_pad[r]));
        HuPrcSleep(5);
        MBCoinChangeCreate(cur, -ML_UFO_FEE);
        MBCoinTakeCreate(cur, -ML_UFO_FEE);
        HuPrcSleep(30);
        // In from beside the player, over them.
        HuVecCopy3F(&ml_ufo->coords, &me->coords);
        ml_ufo->coords.x += 100.0f;
        ml_ufo->coords.z -= 100.0f;
        MBModelDispOn(ml_ufo);
        HuVecCopy3F(&at, &me->coords);
        HuVecCopy3F(&from, &me->coords);
        sl_walk(ml_ufo, &at, 60);
        guest_sound(0x3EF); // MP2's, as the UFO stops over the player
        pl_say(ML_ALIEN_SPEAKER, 0x6D0, 0);
        // The camera held where they stand: following them, it would climb with them up the beam.
        MBCameraFocusModeSet(2);
        MBCameraFocusStaticPosSet(&at);
        MBCameraPos3DSet(&at);
        guest_sound(0x3F4);
        ml_beam_down(&at);
        ml_beam_ride(me, 1);
        wl_player_shown(cur, 0);
        ml_beam_up(&at);
        fail = rand8() % 6 == 0;
        to = fail ? ML_FAR_CORNER : ml_relic[r ^ 1];
        combined_board_trace(60, space, to, fail);
        if (space_place(to, &link, &at_link)) {
            // Away to the other relic's pad (or the far corner), the camera after it.
            // MP2 hides the panels for the flight (its 80061518 and 80061584).
            Vec* land = wl_space(fail ? ML_FAR_CORNER : ml_relic_pad[r ^ 1]);
            s32 frames = (s32)(HuVecDistance(land, &ml_ufo->coords) / 2.0f) + 1;

            MBStatusHideAll();
            MBCameraFocusModeSet(4);
            MBCameraFocusVecSet(&ml_ufo->coords);
            MBCameraPos3DSet(&ml_ufo->coords);
            sl_walk(ml_ufo, land, frames);
            MBStatusShowAll();
            combined_board_trace(60, to, frames, fail);
            // There, the camera on the pad, where the beam sets the player down.
            MBCameraFocusModeSet(2);
            MBCameraFocusStaticPosSet(land);
            MBCameraPos3DSet(land);
            HuVecCopy3F(&at, land);
            guest_arrive(link, at_link, 15);
            guest_sound(0x3F4);
            ml_beam_down(&at);
            HuVecCopy3F(&me->coords, &at);
            me->coords.y += 90.0f;
            wl_player_shown(cur, 1);
            ml_beam_ride(me, 0);
            HuVecCopy3F(&me->coords, land);
            ml_beam_up(&at);
            pl_say(ML_ALIEN_SPEAKER, fail ? 0x6D2 : 0x6D1, 0);
            // And off past where it came from.
            away.x = at.x + (at.x - from.x) * (fail ? 0.5f : 2.0f);
            away.y = at.y;
            away.z = at.z + (at.z - from.z) * (fail ? 0.5f : 2.0f);
            sl_walk(ml_ufo, &away, 15);
            MBModelDispOff(ml_ufo);
            if (!fail) {
                // Down off the relic to its space, as MP2's (80110194 to 80110260).
                face_to(me, wl_space(to));
                HuPrcSleep(5);
                ml_walk(me, wl_space(to));
            }
            MBPlayerPosFixSet(cur, 0);
            ml_pan(&at, &me->coords, 15);
        } else {
            wl_player_shown(cur, 1);
            MBModelDispOff(ml_ufo);
        }
    }
    func_800DB884_shared_board(cur);
    MBCameraFocusModeSet(1);
    proc = HuPrcCurrentGet();
    HuPrcChildLink(proc, MBCameraZoomMotStart(1.3f));
    HuPrcChildWait();
}

// Its ? spaces are its zones' (MlWarp). A test's (COMBINED_BOARD_HAPPEN, a blue space made one) warps as the nearest
// zone's, but isn't paid after: MP3 has looked its space up before a ? space's happening.
static void ml_happening(void) {
    Vec* here = wl_space(MBMasuCurGet());
    s32 zone = 0;
    f32 best = -1.0f;
    s32 z;
    s32 i;

    if (ml_zone_of(MBMasuCurGet()) >= 0) {
        return;
    }
    for (z = 0; z < 5; z++) {
        for (i = 0; i < 4; i++) {
            f32 d;

            if (ml_zone_spaces[z][i] < 0) {
                continue;
            }
            d = HuVecDistance(wl_space(ml_zone_spaces[z][i]), here);
            if (best < 0.0f || d < best) {
                best = d;
                zone = z;
            }
        }
    }
    combined_board_trace(44, MBMasuCurGet(), zone, GwSystem.current_player_index);
    ml_warp(zone);
}

static void mystery_land_setup(GuestBoard* g) {
    s32 p;

    for (p = 0; p < 4; p++) {
        if ((ml_cloud[p] = guest_model(0x8A)) != NULL) {
            // MP2's see-through curse: its materials take an alpha (func_8002D124, func_8002D0A0 there).
            func_8001FA68_main(ml_cloud[p]->omObj1->model[0]);
            ml_cloud_alpha(ml_cloud[p], 0xA0);
            ml_cloud_circle(p, ML_CURSED >> p & 1);
            if (ML_CURSED >> p & 1) {
                MBModelDispOn(ml_cloud[p]);
            } else {
                MBModelDispOff(ml_cloud[p]);
            }
        }
    }
    if ((ml_ufo = guest_model(0x89)) != NULL) {
        MBModelDispOff(ml_ufo);
    }
    if ((ml_beam = guest_model(0x8B)) != NULL) {
        MBModelDispOff(ml_beam);
    }
    omAddPrcObj(ml_cloud_mover, 0x4800, 0, 0);
    guest_happening = ml_happening;
    combined_board_trace(13, ML_CURSED, ml_cloud[0] != NULL && ml_ufo != NULL, ml_beam != NULL);
}

// ---- MP2's Skeleton Key gates, drawn: MP2's gate code, shared by its boards (Space Land's 80106444 on), makes each
// board's own gate model at its two gates' places, MP3's Chilly Waters' as (31B9F0.c's func_80108748 on, from it): the
// second a link of the first, its motion paused at its first frame (shut). The gate event (GuestGate) opens it, its
// motion played forward once, and a player passing its place closes it behind them, played back (MP2's events at the
// places, GuestGatePass). MP2's own sounds, from its tables by the board. A board not here draws none.
typedef struct {
    s16 board;    // its boards[] number
    s16 model;    // its gate model (MP2's 0x80110E9D[board * 2] on Space Land)
    s16 ev[2];    // each gate's event space (BoardEntry's gate_fns')
    s16 at[2];    // where each gate stands
    s16 from[2];  // each gate faces from this space ...
    s16 to[2];    // ... toward this one
    s16 open_fx;  // its sound as it opens, and a second after some frames (-1 none)
    s16 open_fx2;
    s16 open_fx2_wait;
    s16 close_fx; // its sound as it shuts (-1 none)
} GuestGateModel;

static const GuestGateModel guest_gate_models[] = {
    { WESTERN_LAND, 0x73, { 169, 170 }, { 148, 149 }, { 169, 170 }, { 49, 41 }, 0x39B, -1, 0, 0x39C },
    { PIRATE_LAND, 0x7C, { 119, 121 }, { 93, 94 }, { 119, 121 }, { 84, 86 }, 0x3B0, -1, 0, -1 },
    { HORROR_LAND, 0x80, { 3, 20 }, { 130, 131 }, { 3, 20 }, { 74, 61 }, 0x3CF, -1, 0, 0x3D0 },
    { BOWSER_LAND, 0x83, { 148, 132 }, { 113, 114 }, { 148, 132 }, { 74, 51 }, 0x405, -1, 0, -1 },
    { SPACE_LAND, 0x81, { 4, 1 }, { 121, 122 }, { 4, 135 }, { 81, 103 }, 0x3CA, -1, 0, -1 },
    { MYSTERY_LAND, 0x82, { 107, 110 }, { 101, 82 }, { 107, 110 }, { 35, 38 }, 0x3F0, 0x3F1, 40, -1 },
};

static const GuestGateModel* guest_gates_of;
static Object* guest_gate[2];

static void guest_gates_make(void) {
    const GuestGateModel* m = NULL;
    u32 i;

    guest_gate[0] = guest_gate[1] = NULL;
    for (i = 0; i < ARRAY_COUNT(guest_gate_models); i++) {
        if (guest_gate_models[i].board == guest_read) {
            m = &guest_gate_models[i];
        }
    }
    guest_gates_of = m;
    if (m == NULL) {
        return;
    }
    for (i = 0; i < 2; i++) {
        Object* o = i == 0 ? guest_model(m->model) : guest_gate[0] != NULL ? MBModelLinkCreate(guest_gate[0]) : NULL;

        guest_gate[i] = o;
        if (o == NULL) {
            continue;
        }
        o->flags |= 2;
        func_8001C814_main(o->omObj1->model[0], 2, 1);
        HuVecCopy3F(&o->coords, wl_space(m->at[i]));
        MBVecDirGet(wl_space(m->from[i]), wl_space(m->to[i]), &o->rot);
    }
    combined_board_trace(14, m->model, guest_gate[0] != NULL, guest_gate[1] != NULL);
}

static void guest_gate_fx2(void) {
    HuPrcSleep(guest_gates_of->open_fx2_wait);
    guest_sound(guest_gates_of->open_fx2);
    omDelPrcObj(NULL);
}

// The gate at the event's space opens (MP2's 8010665C on Space Land).
static void guest_gate_open(s16 space) {
    const GuestGateModel* m = guest_gates_of;
    s32 i;

    if (m == NULL) {
        return;
    }
    for (i = 0; i < 2 && m->ev[i] != space; i++) {
    }
    if (i == 2 || guest_gate[i] == NULL) {
        return;
    }
    combined_board_trace(14, space, i, 1);
    func_8001C814_main(guest_gate[i]->omObj1->model[0], 5, 0);
    guest_sound(m->open_fx);
    if (m->open_fx2 >= 0) {
        omAddPrcObj(guest_gate_fx2, 0x1000, 0, 0);
    }
}

// A player passing a gate's place: it shuts behind them (MP2's 80106700 on Space Land, from its events at the places).
static void GuestGatePass(void) {
    const GuestGateModel* m = guest_gates_of;
    s16 space = MBMasuCurGet();
    s32 i;

    if (m == NULL) {
        return;
    }
    for (i = 0; i < 2 && m->at[i] != space; i++) {
    }
    if (i == 2 || guest_gate[i] == NULL) {
        return;
    }
    combined_board_trace(14, space, i, 0);
    func_8001C814_main(guest_gate[i]->omObj1->model[0], 1, 4);
    if (m->close_fx >= 0) {
        guest_sound(m->close_fx);
    }
}

// ---- Horror Land's own (MP2's, its board's overlay): day and night, the time moving on at each round's end (two
// rounds of each) and turned over by its ? spaces, the board drawn with MP2's night background while it is night; three
// Whomps, each blocking one of a fork's two ways, which by day step aside for 5 coins (at night not at all) and move to
// block the way a player took; Mr. I, who for 10 coins (5 at night) flies a player across the board; the Mystery
// Mansion's Darkness Lamp, which for 10 coins turns day to night; the graveyard Boos' dance, which at night for 10
// coins turns night to day; and Big Boo, whose statue comes alive at night and for 15 coins steals coins from each
// opponent (MP3's Boo's steal, each mashing A against it) or for 150 a Star from each. Its Boo stands at one pair of
// places by day and another at night. MP2's as MP3 code on MP3's rules, their text MP2's own. Its gates are
// BoardEntry's (src/boards.cpp), as Mystery Land's.
#define HL_TIME ((u8)GwSystem.boardData.bytes[12])   // MP2's 800F8CE4[0]: 0 and 1 day, 2 and 3 night
#define HL_NIGHT (HL_TIME >= 2)
#define HL_WHOMPS ((u8)GwSystem.boardData.bytes[13]) // bit w: Whomp w blocks its fork's second way (MP2's 800F8CE4[2+w])
#define HL_BG_NIGHT 21                               // MP2's night background (its day's is the board's, 16)
#define HL_MAP_BG_NIGHT 23                           // its night Board view picture (MP2 sets it up with 21; its day's is 22)
#define HL_WHOMP_SPEAKER 0x27
#define HL_MRI_SPEAKER 0x26
#define HL_MANSION_SPEAKER 0x22
#define HL_DANCE_SPEAKER 7
#define HL_BIG_BOO_SPEAKER 0x28
#define HL_WHOMP_FEE 5
#define HL_LAMP_FEE 10
#define HL_DANCE_FEE 10
#define HL_STEAL_COINS_FEE 15
#define HL_STEAL_STARS_FEE 150

// Each Whomp's fork (passed, which it faces) and its two places, each the first space of one of the fork's ways
// (MP2's 80113D2C and 80113D20): it stands on one, blocking that way.
static const s16 hl_whomp_fork[3] = { 4, 16, 9 };
static const s16 hl_whomp_place[3][2] = { { 6, 5 }, { 18, 17 }, { 10, 12 } };
// Mr. I's two event spaces (passed), where he stands (MP2's model spaces), his flight's way over the board from the
// first to the second (the other's the same, back) and where each sets the player down.
static const s16 hl_mri_at[2] = { 1, 13 };
static const s16 hl_mri_stand[2] = { 139, 140 };
static const s16 hl_mri_route[] = { 1, 32, 34, 35, 98, 100, 101, 102, 8, 103, 91, 9, 13 };
static const s16 hl_mri_land[2] = { 109, 99 };
#define HL_MANSION_FACE 127 // the Mansion's door, the camera's at its event (space 14)
#define HL_STATUE 123       // Big Boo's statue (its event at space 21)
#define HL_GRAVEYARD 121    // the graveyard's dance (its event at space 19, the day Boo's there)
// The Boo's spaces (MP3's Boo event) and the places it stands, by day and at night.
static const s16 hl_boo_space[2][2] = { { 2, 19 }, { 7, 8 } };
static const s16 hl_boo_place[2][2] = { { 122, 121 }, { 119, 120 } };

static Object* hl_whomp[3][2]; // each Whomp's day model (MP2's 9) and night one (0xA4)
static Object* hl_mri;         // Mr. I (0xA0)
static Object* hl_big_boo;     // Big Boo, at night (MP2's Boo, 8)
static s32 hl_moving;

s32 MB1Ev_TeresaSteal(s32 victim);

static s32 guest_bg(GuestBoard* g) {
    return guest_read == HORROR_LAND && HL_NIGHT ? HL_BG_NIGHT : g->bg;
}

static s32 guest_map_bg(GuestBoard* g) {
    return guest_read == HORROR_LAND && HL_NIGHT ? HL_MAP_BG_NIGHT : g->mapBg;
}

static Vec* hl_whomp_to(s32 w) {
    return wl_space(hl_whomp_place[w][(HL_WHOMPS >> w) & 1]);
}

// The path a space starts (-1 none).
static s32 hl_link(s16 space) {
    s32 link;

    for (link = 0; link < D_80105212_shared_board; link++) {
        if (MBMasuLinkMasuIdGet(link, 0) == space) {
            return link;
        }
    }
    return -1;
}

// A rot turned part of the way from one facing to another (MP2's 80056B78 over its frames), kept a direction.
static void hl_turn_part(Vec* rot, Vec* from, Vec* to, f32 t) {
    f32 x = from->x + (to->x - from->x) * t;
    f32 y = from->y + (to->y - from->y) * t;
    f32 z = from->z + (to->z - from->z) * t;
    f32 d = sqrtf(x * x + y * y + z * z);

    if (d > 0.001f) {
        rot->x = x / d;
        rot->y = y / d;
        rot->z = z / d;
    }
}

// The Whomps step to their places as MP2's do (its 8010F548 paid, 8010FB24 passed): each that must turns to its new
// place over 10 frames, walks there over 30 and turns to its fork over 10, the others facing their forks.
// They waddle all the while: their day model's walk (its motion list at MP2's 80113D18, {1, 0x000800C0}) loops from
// before the first turn till after the last, then its own motion is back. The night model has none, and never moves.
#define HL_STEP_TURN 10
#define HL_STEP_WALK 30
#define HL_WHOMP_WALK 0x000800C0
static void hl_mover(void) {
    Vec from[3];
    Vec face0[3];
    Vec face1[3];
    Vec face2[3];
    s32 going[3];
    s16 walk[3] = { -1, -1, -1 };
    s32 any = 0;
    s32 f;
    s32 w;
    s32 m;

    for (w = 0; w < 3; w++) {
        Object* o = hl_whomp[w][0] != NULL ? hl_whomp[w][0] : hl_whomp[w][1];
        Vec* to = hl_whomp_to(w);

        going[w] = o != NULL && HuVecDistance(to, &o->coords) > 0.5f;
        if (going[w]) {
            HuVecCopy3F(&from[w], &o->coords);
            HuVecCopy3F(&face0[w], &o->rot);
            MBVecDirGet(&from[w], to, &face1[w]);
            MBVecDirGet(to, wl_space(hl_whomp_fork[w]), &face2[w]);
            if (hl_whomp[w][0] != NULL) {
                walk[w] = guest_motion_start(hl_whomp[w][0], HL_WHOMP_WALK);
            }
            any = 1;
        }
    }
    for (f = 1; any && f <= HL_STEP_TURN * 2 + HL_STEP_WALK; f++) {
        for (w = 0; w < 3; w++) {
            Vec* to = hl_whomp_to(w);

            if (!going[w]) {
                continue;
            }
            for (m = 0; m < 2; m++) {
                Object* o = hl_whomp[w][m];

                if (o == NULL) {
                    continue;
                }
                if (f <= HL_STEP_TURN) {
                    hl_turn_part(&o->rot, &face0[w], &face1[w], (f32)f / HL_STEP_TURN);
                } else if (f <= HL_STEP_TURN + HL_STEP_WALK) {
                    f32 t = (f32)(f - HL_STEP_TURN) / HL_STEP_WALK;

                    HuVecCopy3F(&o->rot, &face1[w]);
                    o->coords.x = from[w].x + (to->x - from[w].x) * t;
                    o->coords.y = from[w].y + (to->y - from[w].y) * t;
                    o->coords.z = from[w].z + (to->z - from[w].z) * t;
                } else {
                    hl_turn_part(&o->rot, &face1[w], &face2[w], (f32)(f - HL_STEP_TURN - HL_STEP_WALK) / HL_STEP_TURN);
                }
            }
        }
        HuPrcVSleep();
    }
    for (w = 0; w < 3; w++) {
        if (hl_whomp[w][0] != NULL) {
            guest_motion_end(hl_whomp[w][0], walk[w]);
        }
        for (m = 0; m < 2; m++) {
            Object* o = hl_whomp[w][m];

            if (o != NULL) {
                HuVecCopy3F(&o->coords, hl_whomp_to(w));
                face_to(o, wl_space(hl_whomp_fork[w]));
            }
        }
    }
    hl_moving = 0;
    omDelPrcObj(NULL);
}

static void hl_move(void) {
    if (!hl_moving) {
        hl_moving = 1;
        omAddPrcObj(hl_mover, 0x4800, 0, 0);
    }
}

static void hl_move_wait(void) {
    hl_move();
    while (hl_moving) {
        HuPrcVSleep();
    }
}

// The pieces that differ by the time: the Whomps' models, and where the Boos stand (MP3's Boo event's places too).
static void hl_pieces(void) {
    GuestBoard* g = guest_board();
    s32 night = HL_NIGHT;
    s32 w;
    s32 i;

    for (w = 0; w < 3; w++) {
        for (i = 0; i < 2; i++) {
            if (hl_whomp[w][i] != NULL) {
                if (i == night) {
                    MBModelDispOn(hl_whomp[w][i]);
                } else {
                    MBModelDispOff(hl_whomp[w][i]);
                }
            }
        }
    }
    if (g == NULL || !guest_mp3_boo(g)) {
        return;
    }
    for (i = 0; i < 2 && i < g->boos; i++) {
        g->booMasu[i] = hl_boo_place[night][i];
    }
    D_8011D39C_ChillyWaters[0] = g->booMasu[0];
    if (D_8011FB0C_ChillyWaters[0] != NULL) {
        HuVecCopy3F(&D_8011FB0C_ChillyWaters[0]->coords, wl_space(g->booMasu[0]));
    }
    if (guest_boo2 != NULL && g->boos > 1) {
        HuVecCopy3F(&guest_boo2->coords, wl_space(g->booMasu[1]));
    }
}

// The time's medallion at the screen's top, between the upper panels: a sun over a cloud by day, a moon by night. MP2
// makes it with the players' panels on this board (its 8005F954, from 8005FE10 on board 2): its picture of the time
// (its 800CCB9C, by 800F8CE4[0]) at 160, 36, at the panels' priority, hidden while they are (its 80061518 and
// 80061584 hide and show it with them). Here a process of the board's keeps it the time's picture (the time turns
// under hl_turn's wipe) and hidden while MP3's panels are (MBStatusHideAll's bit, which every hiding here sets).
static const s32 hl_medal_pic[4] = { 0xA0242, 0xA0243, 0xA0244, 0xA0247 };
static GuestSprite hl_medal = { -1, -1 };

static void hl_medal_main(void) {
    s32 time = -1;
    s32 shown = -1;

    while (1) {
        s32 now = HL_TIME & 3;
        s32 show = !(mbStatusData[0].uiVisible & 1);

        if (now != time) {
            guest_sprite_kill(&hl_medal);
            if (guest_sprite_make(&hl_medal, hl_medal_pic[now], 2)) {
                HuSprPriSet(hl_medal.group, 0, 0x4790);
                HuSprAttrSet(hl_medal.group, 0, 0x1000);
                func_80054904_main(hl_medal.group, 0, 160, 36);
            }
            combined_board_trace(110, now, hl_medal.group, show);
            time = now;
            shown = -1;
        }
        if (hl_medal.group >= 0 && show != shown) {
            if (show) {
                HuSprAttrReset(hl_medal.group, 0, 0x8000);
            } else {
                HuSprAttrSet(hl_medal.group, 0, 0x8000);
            }
            shown = show;
        }
        HuPrcVSleep();
    }
}

// Day to night or night to day: under a wipe, the board's background MP2's of that time (MBBackCreate's, which
// resets the camera's zoom and speed: kept; and its near and far, which MP2's far camera needs set again, or every
// model on the board draws nowhere), and its pieces; then MP2's word of it (its message id). MP2's wipe for it is its
// sun (wipe type 10) closing in white, the screen then black, and opening on the new time (the reporter's N64 clip of a
// Darkness Lamp); MP3's stripes crossed it in black bands.
#define HL_WIPE_SUN 30 // MP2's wipe type 10

static void hl_turn(s32 night, s32 id) {
    GuestBoard* g = guest_board();
    f32 zoom;
    f32 speed;

    combined_board_trace(61, MBMasuCurGet(), HL_TIME, night);
    if (night == HL_NIGHT) {
        return;
    }
    WipeColorSet(255, 255, 255);
    guest_wipe(HL_WIPE_SUN, 1, 16);
    HuPrcSleep(8);
    WipeColorSet(0, 0, 0);
    GwSystem.boardData.bytes[12] = night ? 2 : 0;
    if (g != NULL && D_80101240_shared_board != NULL) {
        zoom = MBCameraZoomGet();
        speed = MBCameraSpeedGet();
        MBBackKill();
        guest_backs_set(g, D_80102DB0_shared_board);
        MBBackLoad(HOST_BG);
        MBCameraZoomSet(zoom);
        MBCameraSpeedSet(speed);
    }
    hl_pieces();
    wl_camera_back();
    guest_wipe(HL_WIPE_SUN, 0, 16);
    guest_sound(night ? 0x3D2 : 0x3D1); // MP2's nightfall or daybreak, with its word of it
    wl_say(-1, id);
}

// The round's end (MP2's 8010F23C, its space -3's, which MP3 calls there too): the time moves on, two rounds of each.
static void HlTime(void) {
    s32 was = HL_NIGHT;
    s32 now = (HL_TIME + 1) % 4;

    combined_board_trace(61, -3, HL_TIME, now);
    if ((now >= 2) != was) {
        hl_turn(now >= 2, now >= 2 ? 0x2F8 : 0x2F9);
    }
    GwSystem.boardData.bytes[12] = now;
}

// Its ? spaces (MP2's 8010F2B4): day turns to night, night to day. A test's (a blue space made one) alike.
static void hl_happening(void) {
    combined_board_trace(69, MBMasuCurGet(), HL_TIME, GwSystem.current_player_index);
    MBPlayerMotionSet(-1, -1, 2);
    hl_turn(!HL_NIGHT, HL_NIGHT ? 0x2F9 : 0x2F8);
}

// A computer's way at a Whomp's fork, MP2's (8010F548's 80113EB4, 80113ED8, 80113EFC, by the fork): toward the Star
// at some places, certain (an easy one 7 times in 10), else the second way 7 times in 10, one time in 2 and 9 times in
// 10 (6). The Bowser Bomb's Bowser, the fifth player, takes the way the Whomp leaves open, as MP2's three tables of his
// have it (80113F80, 80113F98, 80113FB0).
static s32 hl_whomp_cpu(s32 w) {
    if (GwSystem.current_player_index >= 4) {
        return !((HL_WHOMPS >> w) & 1);
    }
    switch (w) {
    case 0:
        return star_at(0x04) ? mp2_cpu(1, 100, 70) : star_at(0x08) ? mp2_cpu(0, 100, 70) : mp2_cpu(1, 70, 50);
    case 1:
        return star_at(0x20) ? mp2_cpu(0, 100, 70) : star_at(0x43) ? mp2_cpu(1, 100, 70) : mp2_cpu(1, 50, 50);
    default:
        return star_at(0x11) ? mp2_cpu(0, 100, 70) : star_at(0x02) ? mp2_cpu(0, 90, 60) : mp2_cpu(1, 90, 60);
    }
}

// A Whomp's fork (passed, MP2's 8010F548): the player picks a way; the one the Whomp blocks it passes by day for 5
// coins, the Whomp stepping aside to the other, and never at night (the other way then). A computer's way is MP2's
// (hl_whomp_cpu), and on the blocked way it pays, as MP2's always does.
static void HlWhomp(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 link[2];
    s32 w;
    s32 blocked;
    s32 path;
    s32 ret = -1;

    for (w = 0; w < 3 && hl_whomp_fork[w] != space; w++) {
    }
    if (w == 3) {
        return;
    }
    link[0] = hl_link(hl_whomp_place[w][0]);
    link[1] = hl_link(hl_whomp_place[w][1]);
    blocked = (HL_WHOMPS >> w) & 1;
    combined_board_trace(62, space, blocked, (link[0] << 16) | (link[1] & 0xFFFF));
    if (link[0] < 0 || link[1] < 0) {
        return;
    }
    path = guest_choose_cpu(link[0], link[1], me->stat & 1 ? hl_whomp_cpu(w) : 0) == link[1];
    if (path != blocked) {
        return;
    }
    dk_turn_to(hl_whomp_place[w][blocked]);
    if (!HL_NIGHT) {
        guest_sound(0xEA); // the Whomp's voice, as MP2's speaks
    }
    if (HL_NIGHT) {
        wl_say(-1, 0x1F);
    } else if (me->coin < HL_WHOMP_FEE) {
        wl_say(HL_WHOMP_SPEAKER, 0x1C);
    } else if ((ret = wl_ask(HL_WHOMP_SPEAKER, 0x1B, 0)) == 0) {
        MBCoinChangeCreate(cur, -HL_WHOMP_FEE);
        MBCoinTakeCreate(cur, -HL_WHOMP_FEE);
        HuPrcSleep(30);
        wl_say(HL_WHOMP_SPEAKER, 0x1E);
        GwSystem.boardData.bytes[13] = HL_WHOMPS ^ (1 << w);
        hl_move_wait();
    } else {
        wl_say(HL_WHOMP_SPEAKER, 0x1D);
    }
    combined_board_trace(62, space, ret, me->coin);
    if (ret != 0) {
        MBMoveNextMasuSet(-1, link[path ^ 1], 0);
    }
    dk_turn_back();
}

// A Whomp's place (passed, MP2's 8010FD0C): by day the Whomp moves behind the player, to block the way they took.
static void HlWhompPass(void) {
    s16 space = MBMasuCurGet();
    s32 w;
    s32 i;

    if (HL_NIGHT) {
        return;
    }
    for (w = 0; w < 3; w++) {
        for (i = 0; i < 2; i++) {
            if (hl_whomp_place[w][i] == space) {
                GwSystem.boardData.bytes[13] = (HL_WHOMPS & ~(1 << w)) | (i << w);
                combined_board_trace(63, space, w, HL_WHOMPS);
                hl_move();
                return;
            }
        }
    }
}

// A computer's answer to Mr. I, MP2's (its 80114558 and 8011457C): it goes toward where the Star is on the other side
// (places 4 and 5 from the first Mr. I, 0, 1 and 6 from the second), the first only with 30 coins or more; certain, or
// 7 times in 10 for an easy one.
static s32 hl_mri_cpu(s32 n) {
    if (n == 0 && GwPlayer[GwSystem.current_player_index].coin < 30) {
        return mp2_cpu(1, 100, 70);
    }
    return star_at(n == 0 ? 0x30 : 0x43) ? mp2_cpu(0, 100, 70) : mp2_cpu(1, 100, 70);
}

// Mr. I's coming (MP2's motion 0 for him, its file 0xA022C, once to its end) and his going (it backwards from its end,
// MP2's 80029E80(m, 1, 4), MP3's func_8001C814_main the same), with MP2's sound for each. The file is read for the
// event as Magma Mountain's Bowser's is (magma_erupt), its load letting it go itself, and the motion freed at his going.
#define HL_MRI_SPEED 2.5f
#define HL_MRI_COME 0x000A022C
static s16 hl_mri_motion = -1;
static f32 hl_mri_end;          // that motion's last frame, read at its end

static void hl_mri_come(void) {
    GuestBoard* g = guest_board();
    void* file;
    s16 model;
    s32 k;

    guest_sound(0x3D3);
    if (hl_mri == NULL || g == NULL || (file = guest_file(g->fs, HL_MRI_COME >> 16, HL_MRI_COME & 0xFFFF)) == NULL) {
        return;
    }
    model = hl_mri->omObj1->model[0];
    hl_mri_motion = func_8001F1FC_main(file, 8);
    func_8001F304_main(model, hl_mri_motion);
    func_8001C814_main(model, -1, 0);
    HuPrcVSleep();
    for (k = 0; k < 120 && !MBMotionCheck(hl_mri); k++) {
        HuPrcVSleep();
    }
    hl_mri_end = HmfModelData[model].unk40;
}

// His own motion again (looped), or none where his model has none.
static void hl_mri_own(void) {
    if (hl_mri->unk44 >= 0) {
        MBMotionSet(hl_mri, -1, 2);
    } else {
        func_8001F304_main(hl_mri->omObj1->model[0], 0xFF);
    }
}

static void hl_mri_go(void) {
    guest_sound(0x3DD);
    if (hl_mri == NULL) {
        return;
    }
    if (hl_mri_motion >= 0) {
        s16 model = hl_mri->omObj1->model[0];

        func_8001F304_main(model, hl_mri_motion);
        HmfModelData[model].unk40 = hl_mri_end;
        func_8001C814_main(model, -1, 4);
        HuPrcSleep(30);
        hl_mri_own();
        func_8002D4B8_main(hl_mri_motion);
        hl_mri_motion = -1;
    }
    MBModelDispOff(hl_mri);
}

// A point's step toward another, at most some distance; the distance left over once there, else -1.
static f32 hl_step(Vec* at, Vec* to, f32 step) {
    f32 d = HuVecDistance(at, to);

    if (d <= step) {
        HuVecCopy3F(at, to);
        return step - d;
    }
    at->x += (to->x - at->x) / d * step;
    at->y += (to->y - at->y) / d * step;
    at->z += (to->z - at->z) / d * step;
    return -1.0f;
}

// The players' places at the landing (MP2's 80114528), each rider's in turn.
static const s8 hl_mri_slot[4][2] = { { 0, 0 }, { -5, -5 }, { 5, 5 }, { -10, -10 } };

// Mr. I's roll (MP2's 80110F2C and 801109A4): he rolls on the ground, his own motion looped, straight from his place to
// the other Mr. I's, 2.5 a frame, as the camera moves on as fast from the player to the other side and back onto them,
// the players' panels hidden meanwhile (MP2's 80061518 to 80061584).
// Every player standing on his way runs ahead of him (MP2's motion 1) once he comes within 31 of their space (5 more
// for each player before them), on along the rest of his way as fast, to the landing space, each at their own place
// there; any already on the landing space are put in their places at once.
static void hl_mri_roll(s32 n, s16 space) {
    s32 cur = GwSystem.current_player_index;
    s32 count = ARRAY_COUNT(hl_mri_route);
    s16 way[ARRAY_COUNT(hl_mri_route)];
    s32 rider[4];
    s32 step[4]; // each rider's next point on his way (count: the landing; -1 waiting; count + 1 there)
    s32 riders = 0;
    s32 slots;
    Vec focus;
    Vec* land = wl_space(hl_mri_land[n]);
    Vec* far = wl_space(hl_mri_at[!n]);
    Vec* end = wl_space(hl_mri_stand[!n]);
    s32 focus_back = 0;
    s32 frames = 0;
    s32 mri_frames = -1; // when he was there, and the camera back
    s32 focus_frames = -1;
    s32 done;
    s32 i;
    s32 p;

    for (i = 0; i < count; i++) {
        way[i] = hl_mri_route[n ? count - 1 - i : i];
    }
    for (p = 0; p < 4; p++) {
        s16 at = p == cur ? space : MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx);

        for (i = 0; i < count && way[i] != at; i++) {
        }
        if (i < count) {
            rider[riders] = p;
            step[riders++] = -1 - i; // waiting, at way[i]
        }
    }
    slots = riders;
    for (p = 0; p < 4; p++) {
        s32 link;
        s32 idx;

        if (slots < 4 && MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx) == hl_mri_land[n] &&
            space_place(hl_mri_land[n], &link, &idx)) {
            GwPlayer[p].player_obj->coords.x = land->x + hl_mri_slot[slots][0];
            GwPlayer[p].player_obj->coords.z = land->z + hl_mri_slot[slots][1];
            slots++;
        }
    }
    HuVecCopy3F(&focus, &GwPlayer[cur].player_obj->coords);
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(&focus);
    MBStatusHideAll();
    guest_sound(0x3E1);
    if (hl_mri != NULL) {
        hl_mri_own();
    }
    do {
        done = 1;
        if (hl_mri != NULL && hl_step(&hl_mri->coords, end, HL_MRI_SPEED) < 0.0f) {
            done = 0;
        } else if (mri_frames < 0) {
            mri_frames = frames;
        }
        if (!focus_back) {
            if (hl_step(&focus, far, HL_MRI_SPEED) < 0.0f || !done) {
                done = 0;
            } else {
                focus_back = 1;
            }
        }
        if (focus_back && hl_step(&focus, &GwPlayer[cur].player_obj->coords, HL_MRI_SPEED) < 0.0f) {
            done = 0;
        } else if (focus_back && focus_frames < 0) {
            focus_frames = frames;
        }
        for (i = 0; i < riders; i++) {
            Object* o = GwPlayer[rider[i]].player_obj;
            f32 left = HL_MRI_SPEED;

            if (step[i] < 0) {
                if (hl_mri != NULL) {
                    MBVecDirGet(&o->coords, &hl_mri->coords, &o->rot);
                }
                done = 0;
                if (hl_mri != NULL &&
                    HuVecDistance(&hl_mri->coords, wl_space(way[-1 - step[i]])) >= 31.0f + 5.0f * i) {
                    continue;
                }
                step[i] = -step[i]; // the next point: the one after their space
                guest_voice(0x111, rider[i]);
                MBPlayerVibrate(rider[i], 2);
                guest_player_motion(rider[i], 1, 2);
            }
            while (step[i] <= count && left > 0.0f) {
                Vec to;

                if (step[i] < count) {
                    HuVecCopy3F(&to, wl_space(way[step[i]]));
                } else {
                    to.x = land->x + hl_mri_slot[i][0];
                    to.y = land->y;
                    to.z = land->z + hl_mri_slot[i][1];
                }
                MBVecDirGet(&o->coords, &to, &o->rot);
                if ((left = hl_step(&o->coords, &to, left)) < 0.0f) {
                    break;
                }
                step[i]++;
            }
            if (step[i] <= count) {
                done = 0;
            } else if (step[i] == count + 1) {
                s32 link;
                s32 idx;

                guest_player_motion(rider[i], -1, 2);
                if (space_place(hl_mri_land[n], &link, &idx)) {
                    MBMoveMasuSet(rider[i], link, idx);
                }
                MBPlayerPosFixSet(rider[i], 0);
                o->coords.x = land->x + hl_mri_slot[i][0];
                o->coords.z = land->z + hl_mri_slot[i][1];
                step[i]++;
            }
        }
        HuPrcVSleep();
        frames++;
    } while (!done);
    MBStatusShowAll();
    combined_board_trace(105, mri_frames, focus_frames, frames);
}

// Mr. I (passed, MP2's 801114F0 and 8011150C): for 10 coins (5 at night) he rolls across the board to the other side,
// the player running ahead of him (hl_mri_roll), and the walk goes on there. A computer's answer is MP2's (hl_mri_cpu).
// The camera comes closer for it (1.6) and goes back (1.3) at its end, as MP2's.
static void HlMrI(void) {
    s32 cur = GwSystem.current_player_index;
    Object* me = GwPlayer[cur].player_obj;
    s16 space = MBMasuCurGet();
    s32 n = space == hl_mri_at[1];
    s32 fee = HL_NIGHT ? 5 : 10;
    s32 ret = -1;
    s32 link;
    s32 at;

    if (cur >= 4 || (space != hl_mri_at[0] && space != hl_mri_at[1])) {
        return;
    }
    combined_board_trace(64, space, GwPlayer[cur].coin, fee);
    dk_turn_to(hl_mri_stand[n]);
    HuPrcChildLink(HuPrcCurrentGet(), MBCameraZoomMotStart(1.6f));
    HuPrcChildWait();
    if (hl_mri != NULL) {
        HuVecCopy3F(&hl_mri->coords, wl_space(hl_mri_stand[n]));
        MBVecDirGet(&me->coords, &hl_mri->coords, &hl_mri->rot);
        MBModelDispOn(hl_mri);
    }
    hl_mri_come();
    if (GwPlayer[cur].coin < fee) {
        wl_say(HL_MRI_SPEAKER, 0xE7);
    } else if ((ret = wl_ask(HL_MRI_SPEAKER, HL_NIGHT ? 0xE6 : 0xE5, hl_mri_cpu(n))) != 0) {
        wl_say(HL_MRI_SPEAKER, 0xE8);
    }
    if (ret == 0 && space_place(hl_mri_land[n], &link, &at)) {
        MBCoinChangeCreate(cur, -fee);
        MBCoinTakeCreate(cur, -fee);
        HuPrcSleep(30);
        wl_say(HL_MRI_SPEAKER, 0xE9);
        hl_mri_roll(n, space);
        combined_board_trace(64, space, hl_mri_land[n], MBMasuCurGet());
        hl_mri_go();
        wl_camera_back();
    } else {
        hl_mri_go();
    }
    dk_turn_back(); // the steps left shown again, after the ride too: the walk goes on
}

// A computer's yes to the Mystery Mansion's lamp or the graveyard's dance, by MP2's one table for both (80114620,
// 801145EC): with 50 coins or more 7 times in 10 (an easy one's 8), with 30 one time in 2, else one in 10 (3).
static s32 hl_spend_cpu(void) {
    s32 coins = GwPlayer[GwSystem.current_player_index].coin;

    return coins >= 50 ? mp2_cpu(0, 70, 80) : coins >= 30 ? mp2_cpu(0, 50, 50) : mp2_cpu(0, 10, 30);
}

// The Mystery Mansion (passed, MP2's 801124C0): by day, for 10 coins, its Darkness Lamp turns day to night; at night
// nobody answers. A computer's answer is MP2's (hl_spend_cpu).
static void HlMansion(void) {
    s32 cur = GwSystem.current_player_index;
    s32 ret = -1;

    if (cur >= 4) {
        return;
    }
    combined_board_trace(65, MBMasuCurGet(), HL_NIGHT, GwPlayer[cur].coin);
    dk_turn_to(HL_MANSION_FACE);
    if (HL_NIGHT) {
        wl_say(-1, 0x43D);
    } else if (GwPlayer[cur].coin < HL_LAMP_FEE) {
        wl_say(HL_MANSION_SPEAKER, 0x439);
    } else if ((ret = wl_ask(HL_MANSION_SPEAKER, 0x438, hl_spend_cpu())) == 0) {
        MBCoinChangeCreate(cur, -HL_LAMP_FEE);
        MBCoinTakeCreate(cur, -HL_LAMP_FEE);
        HuPrcSleep(30);
        wl_say(HL_MANSION_SPEAKER, 0x43B);
        guest_sound(0x379); // MP2's Darkness Lamp lit
        MBPlayerVibrate(cur, 2);
        HuPrcSleep(20);
        hl_turn(1, 0x43C);
    } else {
        wl_say(HL_MANSION_SPEAKER, 0x43A);
    }
    combined_board_trace(65, MBMasuCurGet(), ret, HL_TIME);
    dk_turn_back();
}

// The graveyard's dance (its Boo's space, 19, at night: MP2's own there then): for 10 coins the Boos dance the night
// away, and it is day. A computer's answer is MP2's (hl_spend_cpu).
static void hl_dance(void) {
    s32 cur = GwSystem.current_player_index;
    s32 ret = -1;

    combined_board_trace(66, MBMasuCurGet(), GwPlayer[cur].coin, 0);
    dk_turn_to(HL_GRAVEYARD);
    guest_sound(0xEB); // the ghosts' voice, as MP2's come out
    if (GwPlayer[cur].coin < HL_DANCE_FEE) {
        wl_say(HL_DANCE_SPEAKER, 0xEB);
    } else if ((ret = wl_ask(HL_DANCE_SPEAKER, 0xEA, hl_spend_cpu())) == 0) {
        MBCoinChangeCreate(cur, -HL_DANCE_FEE);
        MBCoinTakeCreate(cur, -HL_DANCE_FEE);
        HuPrcSleep(30);
        wl_say(HL_DANCE_SPEAKER, 0xED);
        guest_sound(0x3E2); // MP2's dance
        MBPlayerMotionSet(-1, 1, 2);
        HuPrcSleep(30);
        MBPlayerMotionSet(-1, -1, 2);
        hl_turn(0, 0xEE);
    } else {
        wl_say(HL_DANCE_SPEAKER, 0xEC);
    }
    combined_board_trace(66, MBMasuCurGet(), ret, HL_TIME);
    dk_turn_back();
}

// MP3's Boo event on a Boo space (GuestBoo): only where the Boo is at this time. Space 19 at night is the dance's.
// Returns whether it is not the Boo's (0 off Horror Land).
static s32 hl_boo(void) {
    s16 space = MBMasuCurGet();
    s32 night = HL_NIGHT;

    if (guest_read != HORROR_LAND || space == hl_boo_space[night][0] || space == hl_boo_space[night][1]) {
        return 0;
    }
    combined_board_trace(68, space, night, 0);
    if (night && space == hl_boo_space[0][1] && GwSystem.current_player_index < 4) {
        hl_dance();
    }
    return 1;
}

// A Boo space where the Boo isn't at this time (MP2's 8011081C): MP2's word of where it is.
static void HlNoGhosts(void) {
    s16 space = MBMasuCurGet();
    s32 night = HL_NIGHT;

    if (space == hl_boo_space[night][0] || space == hl_boo_space[night][1] || GwSystem.current_player_index >= 4) {
        return;
    }
    combined_board_trace(68, space, night, 1);
    wl_say(-1, night ? 0x304 : 0x303);
}

// Big Boo (passed, MP2's 80112C2C): by day only his statue; at night he comes alive and, for 15 coins, steals coins
// from each opponent (MP3's Boo's steal, each mashing A against him) for the player, or for 150 a Star from each who
// has one. A computer chooses as MP2's does (its 801128E0): Stars with 150 coins when two others or more have one, else
// coins when the others have 15 or more between them, else nothing.
static void HlBigBoo(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    GuestBoard* g = guest_board();
    u32 drop = 0;
    s32 stars = 0;
    s32 total = 0;
    s32 shown[4];
    s32 n = 0;
    s32 theirs = 0;
    s32 want;
    s32 cpu = 0;
    s32 choice = -1;
    s32 ret;
    s32 p;

    if (cur >= 4) {
        return;
    }
    combined_board_trace(67, MBMasuCurGet(), HL_NIGHT, me->coin);
    dk_turn_to(HL_STATUE);
    if (!HL_NIGHT) {
        wl_say(-1, 0x45);
        dk_turn_back();
        return;
    }
    if (hl_big_boo != NULL) {
        HuVecCopy3F(&hl_big_boo->coords, wl_space(HL_STATUE));
        MBVecDirGet(&me->player_obj->coords, &hl_big_boo->coords, &hl_big_boo->rot);
        MBModelDispOn(hl_big_boo);
    }
    guest_sound(0xEB);
    HuPrcSleep(10);
    if (me->coin < HL_STEAL_COINS_FEE) {
        wl_say(HL_BIG_BOO_SPEAKER, 0x3D);
    } else {
        for (p = 0; p < 4; p++) {
            if (p != cur && GwPlayer[p].star > 0) {
                stars++;
            }
        }
        if (me->coin < HL_STEAL_STARS_FEE || stars == 0 || me->star >= 99) {
            drop = 2; // Steal Stars left out, as MP2 greys it
        }
        for (p = 0; p < 4; p++) {
            if (p != cur) {
                theirs += GwPlayer[p].coin;
            }
        }
        want = me->coin >= HL_STEAL_STARS_FEE && stars >= 2 && !(drop & 2) ? 1 : theirs >= 15 ? 0 : 2;
        for (p = 0; p < 4; p++) {
            if (!(drop >> p & 1)) {
                if (p == want) {
                    cpu = n;
                }
                shown[n++] = p; // Coins, Stars, Decline, View Map
            }
        }
        ml_choices_text(0x3C, drop);
        while (1) {
            guest_portrait = g != NULL ? (s32)rom_word(g->rom + MP2_PORTRAITS + HL_BIG_BOO_SPEAKER * 4) : -1;
            MBDlgWinInsertCreate(0, (s32)wl_text, 0, 0, 0, 0, 0);
            guest_portrait = -1;
            ret = MB1Ev_YesNoChoiceGet((DecisionTreeNonLeafNode*)2, cpu);
            MBDlgWinClose();
            MBDlgWinKill();
            choice = ret >= 0 && ret < n ? shown[ret] : 2;
            if (choice != 3) {
                break;
            }
            MB1_MapScroll();
        }
        if (choice == 2) {
            wl_say(HL_BIG_BOO_SPEAKER, 0x3E);
        } else {
            s32 fee = choice == 0 ? HL_STEAL_COINS_FEE : HL_STEAL_STARS_FEE;

            MBCoinChangeCreate(cur, -fee);
            MBCoinTakeCreate(cur, -fee);
            HuPrcSleep(30);
            wl_say(HL_BIG_BOO_SPEAKER, 0x3F);
            for (p = 0; p < 4; p++) {
                if (p == cur) {
                    continue;
                }
                if (choice == 0 && GwPlayer[p].coin > 0) {
                    s32 r = MB1Ev_TeresaSteal(p);
                    s32 got = r == -1 ? GwPlayer[p].coin : r < 0 ? 0 : r;

                    if (got > GwPlayer[p].coin) {
                        got = GwPlayer[p].coin;
                    }
                    if (got > 0) {
                        MBCoinChangeCreate(p, -got);
                        MBCoinTakeCreate(p, -got);
                        HuPrcSleep(30);
                        total += got;
                    }
                } else if (choice == 1 && GwPlayer[p].star > 0 && me->star < 99) {
                    GwPlayer[p].star--;
                    me->star++;
                    MBPlayerVibrate(p, 2);
                    HuPrcSleep(20);
                    total++;
                }
            }
            if (choice == 0) {
                if (total > 0) {
                    MBCoinChangeCreate(cur, total);
                    MBCoinTakeCreate(cur, total);
                    HuPrcSleep(30);
                }
                pl_say(HL_BIG_BOO_SPEAKER, 0x44, total);
            } else {
                wl_say(HL_BIG_BOO_SPEAKER, total >= 3 ? 0x40 : total == 2 ? 0x41 : 0x42);
            }
        }
    }
    combined_board_trace(67, MBMasuCurGet(), choice, total);
    if (hl_big_boo != NULL) {
        MBModelDispOff(hl_big_boo);
    }
    dk_turn_back();
}

static void horror_land_setup(GuestBoard* g) {
    s32 w;

    for (w = 0; w < 3; w++) {
        hl_whomp[w][0] = guest_model(9);
        hl_whomp[w][1] = guest_model(0xA4);
        if (hl_whomp[w][0] != NULL) {
            HuVecCopy3F(&hl_whomp[w][0]->coords, hl_whomp_to(w));
            face_to(hl_whomp[w][0], wl_space(hl_whomp_fork[w]));
        }
        if (hl_whomp[w][1] != NULL) {
            HuVecCopy3F(&hl_whomp[w][1]->coords, hl_whomp_to(w));
            face_to(hl_whomp[w][1], wl_space(hl_whomp_fork[w]));
        }
    }
    if ((hl_mri = guest_model(0xA0)) != NULL) {
        MBModelDispOff(hl_mri);
    }
    if ((hl_big_boo = guest_model(MP2_BOO_MODEL)) != NULL) {
        // His materials take an alpha, as the Boo's do, at 255: he is shown and hidden, never faded, and a material
        // given an alpha and none set draws nothing, so he was missing from his statue.
        func_8001FA68_main(hl_big_boo->omObj1->model[0]);
        func_8001F9E4_main(hl_big_boo->omObj1->model[0], 255);
        hl_big_boo->scale.x *= 2.0f;
        hl_big_boo->scale.y *= 2.0f;
        hl_big_boo->scale.z *= 2.0f;
        MBModelDispOff(hl_big_boo);
    }
    hl_moving = 0;
    hl_pieces();
    hl_medal.group = -1; // the last board's went with its sprites
    omAddPrcObj(hl_medal_main, 0x4800, 0, 0);
    guest_happening = hl_happening;
    combined_board_trace(13, HL_TIME, HL_WHOMPS, (hl_whomp[0][0] != NULL) | (hl_whomp[0][1] != NULL) << 1 |
        (hl_mri != NULL) << 2 | (hl_big_boo != NULL) << 3);
}

// ---- Mario's Rainbow Castle's own (MP1's overlay 0x3B at 0x24FA80, its board's): its one star at the castle's top,
// where Toad sells it, or Bowser stands in his place and takes 40 coins. A player passing the top's space (60) rides
// the lift up to the top (its hidden spaces 3 and 4), meets whoever is there, and Lakitu flies them down to the start
// (58), where their walk goes on (path 8). Every visit to the top, and every ? space, swaps Toad and Bowser: a ? space
// with MP1's own scene of it (its overlay 0x56). MP1's as MP3 code on MP3's rules. Its Koopa (a coin bonus at the
// start, GuestMp1Koopa), its Boo and Bowser at the top (MP1's overlay 0x57, mp1_bowser_visit) are MP1's own. Toad is
// the star's guide MP3 puts at his stand (MB1_StarGuideCreate's), hidden while Bowser is there.
#define MARIO_CASTLE 12 // its boards[] number (src/boards.cpp)
// Who is at the top: 1 Bowser, MP1's GwCommon 0x54, which starts at 0 (Toad). Kept in boardData (cleared at the
// party's start; Chilly uses [0] to [3], Western Land [16], DK [17]).
#define MRC_BOWSER (GwSystem.boardData.bytes[14] & 1)
#define MRC_TOP 60       // the top's space, its event's
#define MRC_STAND 2      // Toad's or Bowser's stand at the top (D_800F8438's place)
#define MRC_LIFT 3       // the lift's foot (model 0x12, D_800F8430)
#define MRC_SPOT 4       // where the lift stops, the player's place at the top
#define MRC_START 58     // where Lakitu sets them down
#define MRC_DOWN_PATH 8  // the start's path (58, 63), the walk's after that
#define MRC_LIFT_FRAMES 40 // MP1's
#define MRC_JUMP_SOUND 0xB2
#define MRC_LAND_SOUND 0xAC

static Object* mrc_bowser;
static Object* mrc_lift;
static Object* mrc_lakitu;

// A board object's rot is the way it faces (MBVecDirGet(a, b): from a to b), not angles: Toad or Bowser faces the
// player at the top.
static void mrc_face(Object* o) {
    MBVecDirGet(&o->coords, wl_space(MRC_SPOT), &o->rot);
}

// Toad or Bowser at the stand, by who is there now.
static void mrc_stand_set(void) {
    if (D_8011FA70_ChillyWaters != NULL) {
        if (MRC_BOWSER) {
            MBModelDispOff(D_8011FA70_ChillyWaters);
        } else {
            MBModelDispOn(D_8011FA70_ChillyWaters);
        }
    }
    if (mrc_bowser != NULL) {
        if (MRC_BOWSER) {
            MBModelDispOn(mrc_bowser);
        } else {
            MBModelDispOff(mrc_bowser);
        }
    }
}

// mp3-patches/bowser_bomb.c's: the board's own Bowser (an MP2 board's Baby Bowser, an MP1 board's Bowser) hidden while
// the Bomb's Bowser is out, and back after.
void combined_board_bowser_show(s32 on) {
    GuestBoard* g = guest_board();
    Object* o = g == NULL ? NULL : g->game == GAME_MP2 ? baby_bowser : g->game == GAME_MP1 ? mp1_bowser : NULL;

    if (o == NULL) {
        return;
    }
    if (!on) {
        MBModelDispOff(o);
    } else if (guest_read == MARIO_CASTLE) {
        mrc_stand_set(); // he or Toad, whoever stands there now
    } else {
        MBModelDispOn(o);
    }
}

void guest_wipe(s32 pic, s32 out, s32 frames);

// MP1's wipes here are irises through its 64x64 masks (its fade types 1 to 4, pictures 0/44 to 0/47), drawn by MP3's
// shape wipe (guest_wipe); wl_fade_out/in's MP3 stripes tore these frames into black bands. Lakitu's ride (800F7774)
// closes and opens with the circle over 8 frames. A ? space's swap is MP1's own scene (overlay 0x56, mrc_happening),
// whose wipes are guest_scene_play's (mp3-patches/chance_time.c): the board closes on the question mark (800F740C's),
// the scene opens on it and closes with Bowser's face where Bowser is left at the stand (its boardWork[0],
// MRC_BOWSER), else the star, and the board opens again on the same. Drawn on the board (mrc_swap), the swap closes
// and opens on the star.
#define MRC_IRIS 44
#define MRC_WIPE_STAR 45
#define MRC_WIPE_BOWSER 46
#define MRC_WIPE_WHAT 47

// Who MP1's scene of the top or of the swap (0x57, 0x56) left at the stand, 1 Bowser, put there as it ends, with the
// screen still black: guest_scene_play (mp3-patches/chance_time.c) calls it before it opens the board again, so the
// board opens on the castle top as the scene's turn left it.
void mrc_scene_over(s32 bowser) {
    combined_board_trace(76, MBMasuCurGet(), MRC_BOWSER, 0x10 | bowser);
    GwSystem.boardData.bytes[14] = (GwSystem.boardData.bytes[14] & ~1) | (bowser != 0);
    mrc_stand_set();
}

// The swap on the board, where MP1 can't play its scene: the one at the stand spins away and the other spins in, the
// camera on the stand (only made where either model is missing).
static void mrc_swap(void) {
    Object* out = MRC_BOWSER ? mrc_bowser : D_8011FA70_ChillyWaters;
    Object* in = MRC_BOWSER ? D_8011FA70_ChillyWaters : mrc_bowser;
    Vec out_scale;
    Vec in_scale;
    s32 k;

    combined_board_trace(76, MBMasuCurGet(), MRC_BOWSER, 1);
    if (out == NULL || in == NULL) {
        GwSystem.boardData.bytes[14] ^= 1;
        mrc_stand_set();
        return;
    }
    guest_wipe(MRC_WIPE_STAR, 1, 16);
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(wl_space(MRC_STAND));
    MBCameraPos3DSet(wl_space(MRC_STAND));
    HuPrcSleep(5);
    guest_wipe(MRC_WIPE_WHAT, 0, 16);
    HuPrcSleep(20);
    HuVecCopy3F(&out_scale, &out->scale);
    HuVecCopy3F(&in_scale, &in->scale);
    HuAudFXPlay(MRC_JUMP_SOUND);
    for (k = 1; k <= 30; k++) {
        f32 s = 1.0f - k / 30.0f;

        MBVecRotateY(&out->rot, k * 1.5f);
        out->scale.x = out_scale.x * s;
        out->scale.y = out_scale.y * s;
        out->scale.z = out_scale.z * s;
        HuPrcVSleep();
    }
    GwSystem.boardData.bytes[14] ^= 1;
    mrc_stand_set();
    HuVecCopy3F(&out->scale, &out_scale);
    mrc_face(out);
    for (k = 1; k <= 30; k++) {
        f32 s = k / 30.0f;

        MBVecRotateY(&in->rot, (31 - k) * 1.5f);
        in->scale.x = in_scale.x * s;
        in->scale.y = in_scale.y * s;
        in->scale.z = in_scale.z * s;
        HuPrcVSleep();
    }
    HuVecCopy3F(&in->scale, &in_scale);
    mrc_face(in);
    HuAudFXPlay(MRC_LAND_SOUND);
    HuPrcSleep(30);
}

// Lakitu's ride down from the top to the start, MP1's (800F7774's), and the walk on from there (path 8). The camera holds
// where it is (MP1's focus mode 0) as the cloud the player stands on slides off to the left (its 800F76F0: from 8
// frames on, 30 a frame for 40 frames, then back at the tower's foot) and the player falls with it gone, 3 a frame
// faster each frame for 24 frames, MP1's floor 500 under the board's 0 holding them. Lakitu, 60 over them and 60 behind
// (away from the camera, so he holds them from above), then flies them up past the camera for 35 frames, MP1's way
// (mrc_steer), to the warble (0xE5), and the iris closes. It opens on the start, where Lakitu lets them go from 300
// over it: they fall onto it, a short rumble as they land, while he flies off past them and away to the back. Then
// the walk goes on from there, the camera following them (MP3's focus mode 1, MP1's func_80056E30(1)). The player,
// facing the screen, tips over head down as they fall and hangs so from Lakitu until they hit the start, where they lie
// on their face and get up: MP1's own two motions (MRC_FALL, held at its end, and MRC_GET_UP), put on MP3's model
// (mp1_player_motion). Who has none (Party Extras' characters, the Bowser Suit) is tipped over whole, dazed (mrc_tip).
#define MRC_LAKITU_UP 60.0f
#define MRC_LAKITU_BACK 60.0f
#define MRC_LAKITU_SPACE 61   // where MP1 makes him (0x3D)
#define MRC_FLOOR -500.0f     // MP1's base under the player as they fall (their y, their height over it at +0x30)
#define MRC_GRAVITY 3.0f
#define MRC_FALL_FRAMES 24
#define MRC_FLY_FRAMES 35
#define MRC_DROP 300.0f       // over the start, where Lakitu lets them go
#define MRC_FALL 0x1E         // MP1's motion, in each character's dir: from standing to head down
#define MRC_GET_UP 0x1D       // face down on the ground, then up: 45 frames
#define MRC_DAZED 4           // MP3's, for who has no MP1 motion
#define MRC_TALL 100.0f       // about how far a player's head is over their feet

// The current player's piece tipped forward over its feet (0 upright, 90 on their face, 180 head down), as MP1's
// motions tip the others, and raised so the head is where the feet were. MP3's update of a board model sets only its
// y angle, and the Bowser Suit's piece takes the player's place, height (velocity.x) and facing but not a tip.
static void mrc_tip(s32 cur, f32 tip) {
    Object* o = GwPlayer[cur].player_obj;
    Object* seen = GwPlayer[cur].itemTurn != 0 && D_801011FC_shared_board != NULL ? D_801011FC_shared_board : o;

    seen->omObj1->rot.x = tip;
    o->velocity.x = tip > 90.0f ? MRC_TALL * sindf(tip - 90.0f) : 0.0f;
}

static void mrc_lakitu_over(Vec* at, Vec* player) {
    HuVecCopy3F(at, player);
    at->y += MRC_LAKITU_UP;
    at->z -= MRC_LAKITU_BACK;
}

// MP1's steering (800F75E4): the velocity turned toward the target by accel a frame, held to max, its y slowed to 0.7
// of itself each frame, and added on.
static void mrc_steer(Vec* at, Vec* target, Vec* vel, f32 accel, f32 max) {
    f32 dx = target->x - at->x;
    f32 dy = target->y - at->y;
    f32 dz = target->z - at->z;
    f32 d = sqrtf(dx * dx + dy * dy + dz * dz);
    f32 v;

    if (d > 0.0f) {
        vel->x += dx / d * accel;
        vel->y += dy / d * accel;
        vel->z += dz / d * accel;
    }
    v = sqrtf(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z);
    if (v >= max) {
        vel->x = vel->x / v * max;
        vel->y = vel->y / v * max;
        vel->z = vel->z / v * max;
    }
    vel->y *= 0.7f;
    at->x += vel->x;
    at->y += vel->y;
    at->z += vel->z;
}

// The cloud's slide off the top, a frame of it: from frame 8 of the ride, 30 a frame to the left for 40 frames, then
// back at the tower's foot.
static void mrc_lift_slide(s32 frame) {
    if (mrc_lift == NULL || frame <= 8 || frame > 8 + MRC_LIFT_FRAMES) {
        return;
    }
    mrc_lift->coords.x -= 30.0f;
    if (frame == 8 + MRC_LIFT_FRAMES) {
        HuVecCopy3F(&mrc_lift->coords, wl_space(MRC_LIFT));
    }
}

// Traced each frame of the ride (111: the phase << 8 | its frame, the player's height, Lakitu's over them, -1 with no Lakitu).
static void mrc_ride_trace(s32 phase, s32 k, Object* o) {
    s32 over = -1;

    if (mrc_lakitu != NULL) {
        over = (s32)(mrc_lakitu->coords.y - o->coords.y);
    }
    combined_board_trace(111, (phase << 8) | k, (s32)o->coords.y, over);
}

static void mrc_ride_down(void) {
    s32 cur = GwSystem.current_player_index;
    Object* o = GwPlayer[cur].player_obj;
    Vec* top = wl_space(MRC_SPOT);
    Vec* to = wl_space(MRC_START);
    Vec held;
    Vec target;
    Vec vel;
    f32 v;
    f32 lift;
    s32 frame = 0;
    s32 landed = 0;
    s32 k;
    s16 fall = mp1_player_motion(cur, MRC_FALL);
    s16 rise = fall >= 0 ? mp1_player_motion(cur, MRC_GET_UP) : -1;

    combined_board_trace(111, MBMasuCurGet(), cur, 0);
    MBPlayerMotionSet(cur, -1, 2);
    guest_face(o, 0.0f);
    HuVecCopy3F(&held, &o->coords);
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(&held);
    if (mrc_lakitu != NULL) {
        HuVecCopy3F(&mrc_lakitu->coords, wl_space(MRC_LAKITU_SPACE));
        MBModelDispOn(mrc_lakitu);
    }
    for (k = 0; k < 8; k++) {
        mrc_lift_slide(++frame);
        mrc_ride_trace(0, k, o);
        HuPrcVSleep();
    }
    // The fall, the cloud gone from under them.
    if (fall >= 0) {
        func_8001C624_main(o->omObj1->model[0], fall, 0, 8, 0);
    } else {
        MBPlayerMotionSet(cur, MRC_DAZED, 2);
    }
    v = 0.0f;
    for (k = 0; k < MRC_FALL_FRAMES; k++) {
        if (fall < 0) {
            mrc_tip(cur, 180.0f * (k + 1) / MRC_FALL_FRAMES);
        }
        v -= MRC_GRAVITY;
        o->coords.y += v;
        if (o->coords.y < MRC_FLOOR) {
            o->coords.y = MRC_FLOOR;
            v = 0.0f;
        }
        mrc_lift_slide(++frame);
        mrc_ride_trace(1, k, o);
        HuPrcVSleep();
    }
    // Lakitu catches them out of sight, under the board's floor, and flies them up and away.
    o->coords.y = MRC_FLOOR;
    target.x = top->x;
    target.y = top->y + 1500.0f;
    target.z = top->z;
    vel.x = -20.0f;
    vel.y = 40.0f;
    vel.z = 0.0f;
    mp1_sound_or(0xE5, MRC_JUMP_SOUND);
    for (k = 0; k < MRC_FLY_FRAMES; k++) {
        mrc_steer(&o->coords, &target, &vel, 20.0f, 80.0f);
        if (mrc_lakitu != NULL) {
            mrc_lakitu_over(&mrc_lakitu->coords, &o->coords);
        }
        mrc_lift_slide(++frame);
        mrc_ride_trace(2, k, o);
        HuPrcVSleep();
    }
    guest_wipe(MRC_IRIS, 1, 8);
    HuPrcSleep(8);
    if (mrc_lift != NULL) {
        HuVecCopy3F(&mrc_lift->coords, wl_space(MRC_LIFT));
    }
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(to);
    MBCameraPos3DSet(to);
    // Over the start, let go of: the iris opens on the drop as it starts, as MP1's does (its fade in doesn't wait).
    HuVecCopy3F(&o->coords, to);
    o->coords.y += MRC_DROP;
    v = 0.0f;
    if (mrc_lakitu != NULL) {
        mrc_lakitu_over(&mrc_lakitu->coords, &o->coords);
        mrc_lakitu->coords.x -= 230.0f;
        mrc_lakitu->coords.z -= 230.0f;
    }
    // Lakitu flies off as MP1's, steered on his own height over where he lets go (starting at 0) toward the start's
    // height, 1000 behind the start.
    lift = 0.0f;
    target.x = to->x;
    target.y = to->y;
    target.z = to->z + 1000.0f;
    vel.x = 40.0f;
    vel.y = 7.0f;
    vel.z = 40.0f;
    guest_arrive(MRC_DOWN_PATH, 0, 0);
    guest_wipe_start(MRC_IRIS, 0, 8);
    for (k = 0; k < MRC_FLY_FRAMES; k++) {
        if (o->coords.y > to->y) {
            v -= MRC_GRAVITY;
            o->coords.y += v;
            if (o->coords.y <= to->y) {
                o->coords.y = to->y;
            }
        }
        if (o->coords.y <= to->y && !landed) {
            landed = 1;
            MBPlayerVibrate(cur, 1);
        }
        if (mrc_lakitu != NULL) {
            Vec at;

            at.x = mrc_lakitu->coords.x;
            at.y = lift;
            at.z = mrc_lakitu->coords.z;
            mrc_steer(&at, &target, &vel, 4.0f, 60.0f);
            mrc_lakitu->coords.x = at.x;
            mrc_lakitu->coords.y += at.y - lift;
            mrc_lakitu->coords.z = at.z;
            lift = at.y;
        }
        if (k == 8) {
            guest_wipe_end();
        }
        mrc_ride_trace(3, k, o);
        HuPrcVSleep();
    }
    if (mrc_lakitu != NULL) {
        MBModelDispOff(mrc_lakitu);
    }
    // Onto their face, and up again: the walk goes straight on from there, as MP1's.
    if (rise >= 0) {
        func_8001C624_main(o->omObj1->model[0], rise, 0, 3, 0);
        HuPrcSleep(10);
        for (k = 0; k < 200 && !MBMotionCheck(o); k++) {
            HuPrcVSleep();
        }
    } else {
        for (k = 1; k <= 8; k++) {
            mrc_tip(cur, 180.0f - 90.0f * k / 8);
            HuPrcVSleep();
        }
        HuPrcSleep(20);
        for (k = 1; k <= 15; k++) {
            mrc_tip(cur, 90.0f - 90.0f * k / 15);
            HuPrcVSleep();
        }
    }
    MBPlayerMotionSet(cur, -1, 2);
    HuPrcVSleep();
    if (fall >= 0) {
        func_8002D4B8_main(fall);
    }
    if (rise >= 0) {
        func_8002D4B8_main(rise);
    }
    combined_board_trace(111, MBMasuCurGet(), cur, 1);
    MBCameraFocusModeSet(1);
}

// The top (space 60, passed): the hop onto the lift, a cloud, and the ride up, then MP1's own scene of the top (0x57,
// played in MP1 with the one at the stand, MRC_BOWSER, as its CASTLE_TOP): Toad's, close up on him, the Star for 20
// coins (the fanfare with the song held, as MP1's), or Bowser's visit (40 coins, all of them where the player has
// fewer); the castle top's spin bringing the other round after it, as MP1's scene shows, and Lakitu's ride down to the
// start. Toad's See Map shows MP3's map and comes back to him, still at the top, as MP1's does: his question again
// without the greeting (its scene's event 1, MRC_ASK_AGAIN), as many times as it is asked for. Where MP1 can't play it,
// Toad's Star is MP3's (GuestStar) and the swap is drawn on the board (mrc_swap). Traced (75 before and after: the
// space, who is at the stand, the coins; 48: the space, the player, the scene << 12 | what it returned).
#define MRC_ASK_AGAIN 2 // with MRC_BOWSER to the scene of the top: back from its map
#define MP1_STAR_MAP 0x1000 // combined_mp1_scene's: Toad or the keeper was asked for the map

static void MrcTop(void) {
    s32 cur = GwSystem.current_player_index;
    Object* o = GwPlayer[cur].player_obj;
    s32 bowser = MRC_BOWSER;
    Vec from;
    Vec ahead;
    Vec* foot = wl_space(MRC_LIFT);
    Vec* top = wl_space(MRC_SPOT);
    s32 played;
    s32 k;

    if (cur >= 4) {
        return;
    }
    combined_board_trace(75, MBMasuCurGet(), bowser, GwPlayer[cur].coin);
    // Onto the cloud, MP1's 800F7430: turned to it over 8 frames, a hop of 8 as high as the player, and stood there, no
    // longer walking, for the ride.
    MBVecDirGet(&o->coords, foot, &ahead);
    luigi_turn(o, guest_yaw(&ahead), 8);
    MBPlayerMotionSet(cur, -1, 2);
    HuAudFXPlay(MRC_JUMP_SOUND);
    wl_jump(o, foot, 8, 100.0f);
    HuPrcSleep(8);
    HuVecCopy3F(&from, &o->coords);
    // Up the tower facing the stand, as MP1's rider does, level so they don't lean back.
    HuVecCopy3F(&ahead, wl_space(MRC_STAND));
    ahead.y = from.y;
    MBVecDirGet(&from, &ahead, &o->rot);
    for (k = 1; k <= MRC_LIFT_FRAMES; k++) {
        f32 t = (f32)k / MRC_LIFT_FRAMES;

        o->coords.x = from.x + (top->x - from.x) * t;
        o->coords.y = from.y + (top->y - from.y) * t;
        o->coords.z = from.z + (top->z - from.z) * t;
        if (mrc_lift != NULL) {
            HuVecCopy3F(&mrc_lift->coords, &o->coords);
        }
        HuPrcVSleep();
    }
    MBVecDirGet(&o->coords, wl_space(MRC_STAND), &o->rot);
    HuPrcSleep(15);
    played = combined_mp1_play_passes(MP1_SCENE_TOP_MARIO, cur, bowser);
    combined_board_trace(48, MBMasuCurGet(), cur, (MP1_SCENE_TOP_MARIO << 12) | played);
    while (played & MP1_STAR_MAP) {
        scene_map();
        played = combined_mp1_play_passes(MP1_SCENE_TOP_MARIO, cur, bowser | MRC_ASK_AGAIN);
        combined_board_trace(48, MBMasuCurGet(), cur, (MP1_SCENE_TOP_MARIO << 12) | played);
    }
    if (played) {
        // The stand is as the scene's turn left it (mrc_scene_over), before the board opened again.
        mrc_ride_down();
    } else if (bowser) {
        mrc_swap();
        mrc_ride_down();
    } else {
        // A Star bought asks for no next-star show here (mp1_star_stays), which would end this event with the player
        // still at the top: the swap and Lakitu's ride down play, and the walk goes on from the start, as after
        // Bowser's visit and as in MP1 (its top's scene, then 800F7774 back on the board).
        GuestStar();
        mrc_swap();
        mrc_ride_down();
    }
    combined_board_trace(75, MBMasuCurGet(), MRC_BOWSER, GwPlayer[cur].coin);
}

// The swap (every ? space's, landed on), with no words: MP1's own scene (0x56), close up on the castle's top as it turns
// half round, bringing the one who was behind it to the front. Drawn on the board where MP1 can't play it.
#define MP1_SCENE_HAPPENING_MARIO 0x56

static void mrc_happening(void) {
    s32 cur = GwSystem.current_player_index;

    if (cur < 4 && combined_mp1_play_passes(MP1_SCENE_HAPPENING_MARIO, cur, MRC_BOWSER)) {
        return; // the stand set as the scene ended (mrc_scene_over)
    }
    mrc_swap();
    guest_wipe(MRC_BOWSER ? MRC_WIPE_BOWSER : MRC_WIPE_STAR, 1, 16);
    wl_camera_back();
    guest_wipe(MRC_WIPE_STAR, 0, 16);
}

static void mario_castle_setup(GuestBoard* g) {
    if ((mrc_lift = guest_model(0x12)) != NULL) {
        HuVecCopy3F(&mrc_lift->coords, wl_space(MRC_LIFT));
    }
    if ((mrc_bowser = guest_model(0x3B)) != NULL) {
        HuVecCopy3F(&mrc_bowser->coords, wl_space(MRC_STAND));
        mrc_face(mrc_bowser);
    }
    if ((mrc_lakitu = guest_model(0x13)) != NULL) {
        MBModelDispOff(mrc_lakitu);
    }
    mrc_stand_set();
    guest_happening = mrc_happening;
    combined_board_trace(13, MRC_BOWSER, mrc_lift != NULL, (mrc_bowser != NULL) | (mrc_lakitu != NULL) << 1 |
        (D_8011FA70_ChillyWaters != NULL) << 2);
}

// ---- Eternal Star's own (MP1's overlay 0x3D at 0x254450, its board's): seven Stars, each at a star space of its own
// with its keeper beside it, who gives one for 20 coins and a dice duel (MP1's own scene, its overlay 0x5E, played in
// MP1: a Star won, or one lost). A Star won leaves its space a Chance Time space (MP1's, a ? space marked MP1_CHANCE
// here) and its keeper gone, until all seven are won, when all are back, shown by the board's Baby Bowsers' show as at
// the party's start (es_star_show). The warps (passing a path's end) send the walk
// on along another path, by the board's layout: one of three, chosen at the party's start and again, another, at each
// of Bowser's visits (passing space 0x57: MP1's own scene, 0x5D), which send the player back to the start's path. Its
// ? spaces (MP1's own scene, 0x5C) send everyone there. Its forks are the player's choice, a computer's the way to the
// nearest Star not won. MP1's as MP3 code on MP3's rules, their text MP1's own; its Boo (GuestMp1Boo) is MP1's own.
// MP3's one star place (src/boards.cpp's) is the first Star's, its figure hidden. Kept in boardData (cleared at the
// party's start, saved with it): byte 16 the Stars won (bit k, MP1's flags 0x46 to 0x4C), byte 14 the layout + 1 (MP1's
// boardWork[15]; 0 not chosen yet) and ES_AGAIN, all seven won once (MP1's flag 0x44). Traced 85-89.
#define ES_WON ((u8)GwSystem.boardData.bytes[16] & ES_ALL)
#define ES_LAYOUT_SET ((u8)GwSystem.boardData.bytes[14] & 3)
#define ES_AGAIN 4 // in byte 14
#define ES_LAYOUT (ES_LAYOUT_SET != 0 ? ES_LAYOUT_SET - 1 : 0)
#define ES_STARS 7
#define ES_ALL 0x7F
#define ES_WARPS 12
#define ES_FORKS 5
#define ES_START_PATH 0x12 // the start's path: its space 1 (0x0A) is where Bowser and the ? spaces send players
#define ES_BOWSER 0x57     // Bowser's visit's space
#define ES_BOWSER_STAND 2  // where he stands (MP1's D_800F91E4)
#define ES_BOWSER_WAY 0x13 // the path a player is sent onto from his visit, then walked on to the start's
#define ES_KEEPER_MODEL 0x79
#define ES_BOWSER_MODEL 0x3B
#define ES_WARP_FRAMES 25 // MP1's
#define ES_SPIN_FRAMES 10 // a whole turn
#define ES_JUMP_SOUND 0xB2
#define ES_LAND_SOUND 0xAC
#define MP1_SCENE_HAPPENING_ES 0x5C
#define MP1_SCENE_BOWSER_ES 0x5D
#define MP1_SCENE_STAR_ES 0x5E
#define MP1_SCENE_STAR 0x44  // every other MP1 board's Star: Toad's own scene (MP1's func_800587EC(0x44, 0, 2))

// The lamp's ride to the star (MB1Ev_ItemMajinLampStar's flag) and its tune, which MB1Ev_StarMasu ends after its Star.
extern s8 D_800A12D0_main;
extern s16 D_800C9930_main;
void func_800039A4_main(s16, s16);
s16 func_80003310_main(s16);
void func_8004A670_main(s32);
void func_8004A72C_main(s32);
void func_8004A950_main(void);
s16 MB1Ev_StarCheck(s16 space);
s32 func_800EDA58_shared_board(void);
void func_800FF7F0_shared_board(s32);

// The Star's Toad on an MP1 board (GuestStar), Eternal Star's keepers aside: MP1's own scene (0x44), played in MP1 as
// its boards go there, the board closing on the star: Toad close up before the board's own backdrop (on Yoshi's, the
// island he is on; on Wario's, the plateau, by the chain the player is on), his 20 coins for a Star, its fanfare, and
// his "View map", which shows MP3's map and comes back to him, as MP1's does. A Star bought then goes on as Chilly's
// (MB1Ev_StarMasu's after its own): its place marked used and the board's exit asked for MP3's show of the next star's,
// the board still closed and its song stopped (guest_scene_play); where the Star stays (mp1_star_stays), GuestStar
// drops that exit, and the song, started over as the board came back from the scene, plays on (the lamp's tune ended as
// where none was bought).
// 0 where it isn't the current star's place, not an MP1 board, or MP1 can't play it: MB1Ev_StarMasu then.
static s32 mp1_star_scene(void) {
    s32 cur = GwSystem.current_player_index;
    s32 stars;
    s32 played;
    s32 lamp = D_800A12D0_main;

    if (cur >= 4 || !guest_mp1_board() || MB1Ev_StarCheck(MBMasuCurGet()) != 1) {
        return 0;
    }
    stars = GwPlayer[cur].star;
    mp1_face(D_8011D37C_ChillyWaters[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]]);
    while (1) {
        // The chain (MP1's player's cur_chain, as the paths are its chains) and the island (MP1's boardWork[5]).
        played = combined_mp1_play_passes(MP1_SCENE_STAR, cur, (GwPlayer[cur].clink & 0xFF) | YTI_STAR << 8);
        if (!(played & MP1_STAR_MAP)) {
            break;
        }
        scene_map();
    }
    combined_board_trace(48, MBMasuCurGet(), cur, (MP1_SCENE_STAR << 12) | played);
    if (!played) {
        return 0;
    }
    if (GwPlayer[cur].star > stars && !mp1_star_stays()) {
        if (lamp) {
            func_8004A950_main();
            func_800039A4_main(D_800C9930_main, 0x3C);
            D_800C9930_main = -1;
        }
    } else if (lamp) {
        func_800039A4_main(D_800C9930_main, 0x3C);
        func_80003310_main(D_800CE198_main);
        func_8004A670_main(0);
        func_8004A72C_main(0x5A);
        D_800C9930_main = -1;
    }
    if (GwPlayer[cur].star > stars) {
        func_800EDA58_shared_board();
        func_800FF7F0_shared_board(2);
    }
    return 1;
}

// Each Star's space and its keeper's (MP1's D_800F8BD0, D_800F8BE0).
static const s16 es_star[ES_STARS] = { 0x55, 0x54, 0x53, 0x52, 0x51, 0x50, 0x4F };
static const s16 es_keeper_at[ES_STARS] = { 1, 9, 8, 7, 6, 5, 4 };
// Each warp's space and the path it sends the walk on along in each layout (MP1's D_800F8F08, D_800F8ED8).
static const s16 es_warp[ES_WARPS] = { 0x42, 0x4D, 0x44, 0x45, 0x49, 0x4A, 0x62, 0x63, 0x5E, 0x5F, 0x60, 0x4B };
static const s8 es_warp_to[ES_WARPS][3] = {
    { 0x02, 0x02, 0x02 }, { 0x0D, 0x0D, 0x0D }, { 0x05, 0x0A, 0x13 }, { 0x13, 0x05, 0x06 },
    { 0x0A, 0x14, 0x11 }, { 0x10, 0x13, 0x0A }, { 0x14, 0x10, 0x14 }, { 0x11, 0x11, 0x10 },
    { 0x13, 0x06, 0x05 }, { 0x06, 0x13, 0x13 }, { 0x13, 0x13, 0x13 }, { 0x13, 0x13, 0x13 },
};
// Each fork's space and its two paths, MP1's first arrow's then its second's (D_800F8F68 to D_800F8FF8).
static const s16 es_fork[ES_FORKS][3] = {
    { 0x59, 0x01, 0x00 }, { 0x5C, 0x03, 0x04 }, { 0x35, 0x09, 0x08 }, { 0x5B, 0x0C, 0x0B }, { 0x5A, 0x0F, 0x0E },
};

static Object* es_keeper[ES_STARS];
static Object* es_bowser;

static s32 es_find(const s16* list, s32 n, s16 space) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (list[i] == space) {
            return i;
        }
    }
    return -1;
}

static s32 es_fork_of(s16 space) {
    s32 i;

    for (i = 0; i < ES_FORKS; i++) {
        if (es_fork[i][0] == space) {
            return i;
        }
    }
    return -1;
}

// Where its own ways go, for next_spaces (the computer's way to a Star): a fork's two, a warp's path by the layout, and
// Bowser's the start's path.
static s32 es_next(s16 space, s16* out) {
    s32 i;

    if ((i = es_fork_of(space)) >= 0) {
        out[0] = MBMasuLinkMasuIdGet(es_fork[i][1], 0);
        out[1] = MBMasuLinkMasuIdGet(es_fork[i][2], 0);
        return 2;
    }
    if ((i = es_find(es_warp, ES_WARPS, space)) >= 0) {
        out[0] = MBMasuLinkMasuIdGet(es_warp_to[i][ES_LAYOUT], 0);
        return 1;
    }
    if (space == ES_BOWSER) {
        out[0] = MBMasuLinkMasuIdGet(ES_START_PATH, 1);
        return 1;
    }
    return 0;
}

// The fewest spaces from one to the nearest Star not won.
static s32 es_star_distance(s16 from) {
    s32 best = FAR;
    s32 k;
    s32 d;

    for (k = 0; k < ES_STARS; k++) {
        if (!(ES_WON >> k & 1) && (d = distance(from, es_star[k])) < best) {
            best = d;
        }
    }
    return best;
}

// An object's marks gone from the map.
static void map_marks_drop(Object* o) {
    s32 k;

    for (k = 0; k < D_80102704_shared_board && k < 32; k++) {
        if (D_80102708_shared_board[k].obj == o) {
            D_80102708_shared_board[k].kind = -1;
        }
    }
}

// The Stars' spaces and keepers as the Stars won say: a Star space with its keeper (on the map too) where not won, a
// Chance Time space where won; drawn again. A keeper is made as MP1's (Eternal Star's 800F709C): in his own motion
// (mp1_moving), turned to the board camera and tilted back towards it (guest_toad_face, MP1's func_8004CDCC), then put
// at his place. Turned to face his Star's space instead, he stood side on to the camera and wasn't seen (issue 227).
static void es_stars_set(void) {
    s32 k;

    for (k = 0; k < ES_STARS; k++) {
        s16 space = es_star[k];

        if (ES_WON >> k & 1) {
            MBMasuTypeSet(space, 4);
            guest_marks[space] = MP1_CHANCE;
            if (es_keeper[k] != NULL) {
                map_marks_drop(es_keeper[k]);
                MBModelKill(es_keeper[k]);
                es_keeper[k] = NULL;
            }
            continue;
        }
        MBMasuTypeSet(space, 0xE);
        guest_marks[space] = 0;
        if (es_keeper[k] == NULL && (es_keeper[k] = guest_model(ES_KEEPER_MODEL)) != NULL) {
            es_keeper[k]->flags |= 2;
            guest_toad_face(es_keeper[k]);
            HuVecCopy3F(&es_keeper[k]->coords, wl_space(es_keeper_at[k]));
            func_800D771C_shared_board(0xB, es_keeper[k], 0, 0);
        }
    }
    func_800EBDAC_shared_board();
}

// Whether the current player's space is the last Star's not won: the one that, won, brings all seven back.
s32 es_last_star(void) {
    s32 k = es_find(es_star, ES_STARS, MBMasuCurGet());

    return k >= 0 && !(ES_WON >> k & 1) && (ES_WON | 1 << k) == ES_ALL;
}

// A Star's space (passed, not won): its keeper's offer, MP1's own scene (0x5E): 20 coins for a dice duel, a Star won
// or one lost. Its "View map" answer shows MP3's map and the keeper asks again, as MP1's. A Star won is its space's no
// more: all seven won, all are back, and the board goes to its Baby Bowsers' show (es_star_show), still closed from the
// scene (guest_scene_play), as MP1's 0x8004D8A4 sends it there on the seventh; the walk goes on after it.
static void EsStar(void) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s32 k = es_find(es_star, ES_STARS, space);
    s32 stars;
    s32 played;

    if (cur >= 4 || k < 0 || (ES_WON >> k & 1)) {
        return;
    }
    stars = GwPlayer[cur].star;
    combined_board_trace(85, space, cur, (ES_WON << 16) | GwPlayer[cur].coin);
    dk_turn_to(es_keeper_at[k]);
    while (1) {
        played = combined_mp1_play(MP1_SCENE_STAR_ES, cur);
        if (!(played & MP1_STAR_MAP)) {
            break;
        }
        scene_map();
    }
    if (GwPlayer[cur].star > stars && es_last_star()) {
        GwSystem.boardData.bytes[16] &= ~ES_ALL;
        GwSystem.boardData.bytes[14] |= ES_AGAIN;
        func_800FF7C4_shared_board(-2, 4, 2); // the board's entry 4, MB1Ev_OpStarMapView
        func_800FF7F0_shared_board(2);
    } else {
        dk_turn_back();
        if (GwPlayer[cur].star > stars) {
            GwSystem.boardData.bytes[16] |= 1 << k;
            es_stars_set();
        }
    }
    combined_board_trace(85, space, played, (ES_WON << 16) | (GwPlayer[cur].star - stars + 0x100));
}

// The players (a bit each), hidden where they stand, spin in all at once: a whole turn on the spot.
static void es_spin_in(s32 players) {
    s32 p, k;

    mp1_sound(0x47);
    for (k = 1; k <= ES_SPIN_FRAMES; k++) {
        for (p = 0; p < 4; p++) {
            if (!(players & (1 << p))) {
                continue;
            }
            if (k == 1) {
                wl_player_shown(p, 1);
            }
            MBVecRotateY(&GwPlayer[p].player_obj->rot, 360.0f / ES_SPIN_FRAMES);
        }
        HuPrcVSleep();
    }
    mp3_sound(ES_LAND_SOUND);
}

// The player gone from where they are and back at a path's first space, the walk on along it from there (MP1's
// 800F7F7C: its smoke, a ghost moving there over 25 frames, as MP3's spinning out and in).
static void es_send(s32 cur, s32 path) {
    Object* o = GwPlayer[cur].player_obj;
    Vec* to = wl_space(MBMasuLinkMasuIdGet(path, 0));
    Vec from;
    s32 k;

    mp1_sound_or(0x47, ES_JUMP_SOUND);
    for (k = 1; k <= ES_SPIN_FRAMES; k++) {
        MBVecRotateY(&o->rot, 360.0f / ES_SPIN_FRAMES);
        HuPrcVSleep();
    }
    wl_player_shown(cur, 0);
    HuVecCopy3F(&from, &o->coords);
    guest_arrive(path, 0, ES_WARP_FRAMES);
    for (k = 1; k <= ES_WARP_FRAMES; k++) {
        f32 t = (f32)k / ES_WARP_FRAMES;

        o->coords.x = from.x + (to->x - from.x) * t;
        o->coords.y = from.y + (to->y - from.y) * t;
        o->coords.z = from.z + (to->z - from.z) * t;
        HuPrcVSleep();
    }
    HuVecCopy3F(&o->coords, to);
    es_spin_in(1 << cur);
}

// A warp (passed; a path's end): the walk on along the path the layout gives it.
static void EsWarp(void) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s32 i = es_find(es_warp, ES_WARPS, space);

    if (cur >= 4 || i < 0) {
        return;
    }
    combined_board_trace(86, space, ES_LAYOUT, es_warp_to[i][ES_LAYOUT]);
    es_send(cur, es_warp_to[i][ES_LAYOUT]);
}

// A fork (passed): the player's pick of its two paths.
static void EsFork(void) {
    s32 i = es_fork_of(MBMasuCurGet());

    combined_board_trace(89, MBMasuCurGet(), i, i >= 0 ? guest_choose(es_fork[i][1], es_fork[i][2]) : -1);
}

// Bowser's visit (passing space 0x57; MP1's 800F8240 and 800F8298): MP1's own scene (0x5D), then the player is sent
// onto path 0x13 and walks to the start's path, spins, and the warps change their layout to another, which Bowser
// tells (MP1's 0x1FD to 0x1FF).
static void EsBowser(void) {
    s32 cur = GwSystem.current_player_index;
    s32 old = ES_LAYOUT;
    s32 now;
    Object* o;
    Vec from;
    Vec* to = wl_space(MBMasuLinkMasuIdGet(ES_START_PATH, 1));
    s32 k;

    if (cur >= 4) {
        return;
    }
    o = GwPlayer[cur].player_obj;
    MBVecDirGet(&o->coords, wl_space(ES_BOWSER_STAND), &o->rot);
    HuPrcSleep(30);
    mp1_bowser_visit(MP1_SCENE_BOWSER_ES);
    if (es_bowser != NULL) {
        MBVecDirGet(&es_bowser->coords, &o->coords, &es_bowser->rot);
    }
    HuPrcSleep(30);
    if (mp1_sound(0x4D) >= 0) { // MP1's laugh as he sends the player off
        HuPrcSleep(30);
    }
    es_send(cur, ES_BOWSER_WAY);
    HuVecCopy3F(&from, &o->coords);
    MBVecDirGet(&o->coords, to, &o->rot);
    MBPlayerMotionSet(cur, 1, 2);
    guest_arrive(ES_START_PATH, 1, 15);
    for (k = 1; k <= 15; k++) {
        f32 t = k / 15.0f;

        o->coords.x = from.x + (to->x - from.x) * t;
        o->coords.y = from.y + (to->y - from.y) * t;
        o->coords.z = from.z + (to->z - from.z) * t;
        HuPrcVSleep();
    }
    MBPlayerMotionSet(cur, -1, 2);
    MBPlayerPosFixSet(cur, 0);
    HuPrcSleep(15);
    for (k = 0; k < 16; k++) {
        MBVecRotateY(&o->rot, k < 4 ? -22.5f : k < 12 ? 21.25f : -20.0f);
        HuPrcVSleep();
    }
    do {
        now = MBRand(3.0f);
    } while (now == old);
    GwSystem.boardData.bytes[14] = (GwSystem.boardData.bytes[14] & ~3) | (now + 1);
    wl_camera_back();
    wl_say(-1, 0x1FD + now);
    combined_board_trace(87, MBMasuCurGet(), old, now);
}

// Everyone at the start's path's space 1, the camera on the current player there: MP1's 800F8514, as its happening's
// scene ends. The screen is black: guest_scene_play (mp3-patches/chance_time.c) calls it before it opens the board.
// They are hidden until it has opened, when es_happening spins them in.
void es_happening_moved(void) {
    s32 cur = GwSystem.current_player_index;
    s32 p;

    combined_board_trace(88, MBMasuCurGet(), cur, 0);
    for (p = 0; p < 4; p++) {
        MBMoveMasuSet(p, ES_START_PATH, 1);
    }
    for (p = 0; p < 4; p++) {
        MBPlayerPosFixSet(p, 0);
        wl_player_shown(p, 0);
    }
    wl_camera_back();
}

// A ? space (landed on; MP1's 800F8514 and 800F8588): MP1's own scene (0x5C), everyone moved at its end
// (es_happening_moved), and the board opens there, where all four spin in as from a warp.
static void es_happening(void) {
    s32 cur = GwSystem.current_player_index;
    s32 played;

    if (cur >= 4) {
        return;
    }
    played = combined_mp1_play(MP1_SCENE_HAPPENING_ES, cur);
    combined_board_trace(88, MBMasuCurGet(), cur, played);
    es_spin_in(0xF);
}

static void es_setup(GuestBoard* g) {
    s32 i;

    if (ES_LAYOUT_SET == 0) {
        GwSystem.boardData.bytes[14] = (GwSystem.boardData.bytes[14] & ~3) | (MBRand(3.0f) + 1);
    }
    // MP3's star place's figure (its Toad) is none of its: its keepers are.
    for (i = 0; i < 8; i++) {
        if (D_8011FA78_ChillyWaters[i] != NULL) {
            map_marks_drop(D_8011FA78_ChillyWaters[i]);
            MBModelDispOff(D_8011FA78_ChillyWaters[i]);
        }
    }
    for (i = 0; i < ES_STARS; i++) {
        es_keeper[i] = NULL;
    }
    if ((es_bowser = guest_model(ES_BOWSER_MODEL)) != NULL) {
        HuVecCopy3F(&es_bowser->coords, wl_space(ES_BOWSER_STAND));
        MBVecDirGet(&es_bowser->coords, wl_space(ES_BOWSER), &es_bowser->rot);
    }
    es_stars_set();
    guest_happening = es_happening;
    combined_board_trace(13, ES_LAYOUT, ES_WON, (es_bowser != NULL) | (es_keeper[0] != NULL) << 1);
}

// ---- Bowser Land's own (MP2's overlay after Mystery Land's, its board's): Bowser's Parade, every fifth round at the
// round's start, which runs one of five routes, set by the Parade Planning Offices' three signs (passed: for 5 coins a
// sign turned, the first to any of its three ways), and takes along every player standing on its way, who then pays a
// coin for each space it carried them over and is set down at its end; the Bowser Bank (passed or landed on, its three
// counters sharing one pot), whose loan of 5 coins to each player passing adds to what the next lander owes; Bowser's
// Item Shop (passed), which hands over one item at random for 12 coins or what the player has; the show's barker, who
// walks a player landing beside its entrance in and one landing in its yard out; and its ? spaces, pipes that warp the
// lander to one of five places. A player in the Bowser Suit is Bowser to them: the offices change a sign for nothing,
// the bank gives 20 coins, the shop gives a better item free. MP2's as MP3 code on MP3's rules, their text MP2's own.
// Its regular Item Shop (space 140) is MP3's (BoardEntry's shop).
#define BL_SIGNS ((u8)GwSystem.boardData.bytes[12])  // the signs' ways: sign 0's (bits 0-1, 0 to 2), 1's (bit 2), 2's (3)
#define BL_LINEUP ((u8)GwSystem.boardData.bytes[13]) // the parades so far (the line-up's, MP2's 800F8CEC)
#define BL_UNTIL ((u8)GwSystem.boardData.bytes[14])  // the rounds till the parade (MP2's 800F8CE4): 5 at the party's start
#define BL_POT GwSystem.bank_coins                   // the bank's loans owed (MP2's 800F8D1E), MP3's bank's pot unused here
#define BL_EVERY 5
#define BL_OFFICE_SPEAKER 5
#define BL_BANK_SPEAKER 0x1F
#define BL_SHOP_SPEAKER 0x20
#define BL_SHOW_SPEAKER 0x21
#define BL_OFFICE_FEE 5
#define BL_LOAN 5
#define BL_SUIT_GIFT 20
#define BL_DROP 128   // where the parade sets its riders down (MP2's 0x80)
#define BL_FLOAT 0x7B // the parade's lead float
#define TEST_PARADE TEST_NIGHT // GuestBoard's options on Bowser Land: a test's parade at the first round (COMBINED_BOARD_PARADE)

// The offices (passed), the place the camera turns to at each, the sign standing at each (MP2's 0x90) and the ways it
// points (degrees, by its state; MP2's 80112E54).
static const s16 bl_office[3] = { 130, 150, 152 };
static const s16 bl_office_face[3] = { 115, 102, 103 };
static const f32 bl_sign_angle[3][3] = { { 180.0f, 91.0f, -91.0f }, { 180.0f, -90.0f, 0.0f }, { 180.0f, 90.0f, 0.0f } };
// The first space of each of the first sign's three ways (MP2's 80113ADC).
static const s16 bl_way_first[3] = { 39, 60, 40 };
// The bank's counters (spaces passed), the places the camera turns to, and its coins' piles (MP2's 0x6C), five at each
// pile's place, their offsets MP2's (80112D24).
static const s16 bl_bank[3] = { 44, 68, 49 };
static const s16 bl_bank_face[3] = { 126, 127, 99 };
static const s16 bl_pile_at[3] = { 118, 121, 119 };
static const f32 bl_pile_off[5][3] = { { 0.0f, 0.0f, 0.0f }, { -3.0f, 2.0f, -2.0f }, { 1.0f, 5.5f, -3.0f },
                                       { 3.5f, 8.0f, 4.0f }, { -1.0f, 12.0f, 11.0f } };
#define BL_SHOP 131
#define BL_SHOP_FACE 101
// Bowser's Item Shop's stock (MP2's 80113BFC to 80113C34): its chances out of 100 (as running totals), MP3's item, its
// price and MP2's line for it, name and price, which the shop says whole; in the Bowser Suit, its other stock, free.
static const s16 bl_shop_odds[5] = { 40, 65, 70, 90, 100 };
static const s8 bl_shop_item[5] = { ITEM_MUSHROOM, ITEM_SKELETON_KEY, 20, ITEM_WARP_BLOCK, ITEM_BOWSER_SUIT };
static const s8 bl_shop_price[5] = { 12, 12, 12, 17, 12 };
static const s16 bl_shop_name[5] = { 0x249, 0x24A, 0x24C, 0x24B, 0x24D };
static const s16 bl_suit_odds[4] = { 50, 70, 90, 100 };
static const s8 bl_suit_item[4] = { ITEM_GOLDEN_MUSHROOM, ITEM_SKELETON_KEY, ITEM_MAGIC_LAMP, ITEM_BOO_BELL };
static const s16 bl_suit_name[4] = { 0x24F, 0x250, 0x251, 0x252 };
// The show (landed on): beside its entrance, the walk in to 89 (MP2's 80111CB8); in its yard, the walk out to 63.
static const s16 bl_show_in_at[3] = { 9, 10, 12 };
static const s16 bl_show_out_at[5] = { 92, 93, 94, 95, 96 };
static const s16 bl_walk_in[3][3] = { { 10, 89, -1 }, { 89, -1, -1 }, { 10, 89, -1 } };
static const s16 bl_walk_out[5][5] = { { 93, 94, 63, -1, -1 }, { 94, 63, -1, -1, -1 }, { 63, -1, -1, -1, -1 },
                                       { 136, 94, 63, -1, -1 }, { 95, 136, 94, 63, -1 } };
// The ? spaces (landed on: MP2's 8010F320 to 8010F3E0), the place each warps from (-1, none: any of the five), the pipe
// beside each (MP2's 801137C8, by its pipe number: the background's pipe there) and the five places a warp comes out
// at (801137D8), each by its own pipe. The background's pipe is the one jumped into; MP2's pipe model by its kind
// (801137E4, 80113804: 0x8C, 0x8D) is set in it while a player is in it and draws nothing but its depth (attribute
// 0x80000), hiding the player below its top.
static const s8 bl_pipe_kind[8] = { 0, 1, 1, 0, 1, 0, 0, 0 };
static const s16 bl_qspace[7] = { 0, 5, 65, 46, 86, 84, 82 };
static const s8 bl_qspace_from[7] = { 0, 1, 2, 4, -1, -1, -1 };
static const s8 bl_qspace_pipe[7] = { 0, 1, 2, 4, 5, 6, 7 };
static const s16 bl_pipe_at[8] = { 104, 105, 106, 107, 108, 112, 111, 110 };
static const s16 bl_warp_to[5] = { 0, 5, 65, 57, 46 };

// The parade's routes (MP2's 80113990 and on): its way from the castle, by the signs, then its way home.
static const s16 bl_route0[] = { 130, 39, 38, 37, 36, 35, 34, 151, 32, 31, 30, 29, 28, 27, 129, 66, 55, 44, 33, 22, 11, 0 };
static const s16 bl_route1a[] = { 130, 60, 61, 62, 63, 64, 65, 134, 67, 68, 69, 70, 71, 72, 73, 150 };
static const s16 bl_route1b[] = { 7, 6, 5, 149, 4, 148, 147, 3, 2, 140, 1, 88, 77, 129, 66, 55, 44, 33, 22, 11, 0 };
static const s16 bl_route2b[] = { 8, 9, 10, 12, 13, 14, 151, 32, 31, 30, 29, 28, 27, 129, 66, 55, 44, 33, 22, 11, 0 };
static const s16 bl_route3a[] = { 40, 41, 42, 43, 131, 45, 135, 46, 47, 48, 49, 132, 50, 152 };
static const s16 bl_route3b[] = { 21, 23, 24, 153, 25, 26, 0 };
static const s16 bl_route4b[] = { 20, 19, 18, 17, 16, 15, 151, 32, 31, 30, 29, 28, 27, 129, 66, 55, 44, 33, 22, 11, 0 };
static const s16 bl_route_end[] = { 137, 138, 139, 141, 142, 143 };
// The floats' first leg, out of the castle's door (MP2's 0x92) to the office (0x82), before any route's lists.
#define BL_DOOR 146
#define BL_OFFICE 130
// Each float behind the lead is where the lead was some frames before (MP2's 8010F754 keeps the lead's last 128 places
// and ways, a frame each): the five floats and the Koopa Kid at the rear, 15 frames apart (801139DC), or for line-up 2's
// Wiggler, its head and three pieces of its body, closer (801139F8).
#define BL_TRAIL 128
static const u8 bl_trail_back[2][6] = { { 15, 30, 45, 60, 75, 90 }, { 15, 30, 42, 54, 66, 81 } };
#define BL_SPEED 2.0f // the lead's and the runners' speed a frame (8010FC3C, 8010F9A0), slower across the screen
#define BL_NEAR 20.0f // how near the lead comes to a player's space before they run ahead of it (801101E0)
// Each runner's place beside the route's spaces and the drop space, by their place among them along the route (80113A24).
static const f32 bl_drop_off[4][2] = { { 0.0f, 0.0f }, { 5.0f, 5.0f }, { -5.0f, -5.0f }, { 10.0f, 10.0f } };

static Object* bl_sign[3];
static Object* bl_pile[3][5];
static char bl_name[64] __attribute__((aligned(8)));
#define BL_ROUTE_MAX 64
static s16 bl_route[BL_ROUTE_MAX];
static s32 bl_route_count;


static s32 bl_find(const s16* list, s32 n, s16 space) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (list[i] == space) {
            return i;
        }
    }
    return -1;
}

static s32 bl_sign_way(s32 s) {
    return s == 0 ? BL_SIGNS & 3 : (BL_SIGNS >> (s + 1)) & 1;
}

static void bl_sign_set(s32 s, s32 way) {
    GwSystem.boardData.bytes[12] = s == 0 ? (BL_SIGNS & ~3) | way : (BL_SIGNS & ~(1 << (s + 1))) | (way << (s + 1));
}

static void bl_sign_place(s32 s) {
    if (bl_sign[s] != NULL) {
        guest_face(bl_sign[s], bl_sign_angle[s][bl_sign_way(s)]);
    }
}

// The piles of coins at the bank's counters: five, less one for each 10 coins owed past the first (MP2's 80106650),
// one at least.
static void bl_piles(void) {
    s32 shown = 5 - (BL_POT - 1) / 10;
    s32 b;
    s32 i;

    shown = shown < 1 ? 1 : shown > 5 ? 5 : shown;
    for (b = 0; b < 3; b++) {
        for (i = 0; i < 5; i++) {
            if (bl_pile[b][i] == NULL) {
                continue;
            }
            if (i < shown) {
                MBModelDispOn(bl_pile[b][i]);
            } else {
                MBModelDispOff(bl_pile[b][i]);
            }
        }
    }
}

static s32 bl_suit(s32 p) {
    return GwPlayer[p].itemTurn != 0;
}

// The office's sign turned to a new way (MP2's 80111300), with MP2's creak (0x404, played by its office, 80111588, as
// the sign starts to turn).
static void bl_sign_turn(s32 s, s32 way) {
    Object* o = bl_sign[s];
    f32 from = bl_sign_angle[s][bl_sign_way(s)];
    f32 turn = bl_sign_angle[s][way] - from;
    s32 k;

    bl_sign_set(s, way);
    if (o == NULL) {
        return;
    }
    if (turn > 180.0f) {
        turn -= 360.0f;
    } else if (turn < -180.0f) {
        turn += 360.0f;
    }
    guest_sound(0x404);
    for (k = 1; k <= 20; k++) {
        guest_face(o, from + turn * k / 20.0f);
        HuPrcVSleep();
    }
    bl_sign_place(s);
    HuPrcSleep(10);
}

// A computer's answer at an office, MP2's (its 80111300, by the office: 80113A74, 80113A8C, 80113ABC). The first's
// sign pointing its first way, it keeps it 6 times in 10, else changes it 3 times in 10. The second's, with 2 to 4 or
// 7 and more steps left, one time in 2; else, pointing its first way, it keeps it 9 times in 10 (an easy one 6), else
// changes it as often. The third's alike, kept where it points its second way.
static s32 bl_office_cpu(s32 o, s32 way) {
    if (o == 0) {
        return way == 0 ? mp2_cpu(1, 60, 60) : mp2_cpu(0, 30, 30);
    }
    if (o == 1 && (steps_in(0x0E) || steps_left() >= 7)) {
        return mp2_cpu(0, 50, 50);
    }
    return way == o - 1 ? mp2_cpu(1, 90, 60) : mp2_cpu(0, 90, 60);
}

// The Bowser Bomb's Bowser's way there, MP2's (its 801132B0), by where the first player stands: on path 13, that way 7
// times in 10; at the start of path 15 or 16, the other 7 times in 10 (MP2 asks after path 13 again there, which can't
// be, so its last row); else either.
static s32 bl_fork_bowser(void) {
    GW_PLAYER* first = &GwPlayer[0];

    if ((first->clink == 0xF && first->cidx <= 11) || (first->clink == 0x10 && first->cidx == 0)) {
        return mp2_cpu(1, 70, 70);
    }
    return first->clink == 0xD && first->cidx <= 13 ? mp2_cpu(0, 70, 70) : mp2_cpu(0, 50, 50);
}

// A computer's way at the first office's fork, MP2's (80106FC4's 801130AC; 0 the first way, path 13, 1 the second,
// 15). With the Star at places 1 to 4 the first way, certain (an easy one 7 times in 10), unless the parade is next
// round and the sign points it the second way: then the first with many steps left (11 with the Star at 3, else 13),
// else the second 9 times in 10 (6). Else, under 17 coins (29 with no item) the first 8 times in 10; else the second,
// unless the parade is next round and points the third way: then the second with many steps left (8 with the Star at
// 5, else 11), else the first 9 times in 10 (6).
static s32 bl_fork_cpu(void) {
    s32 cur = GwSystem.current_player_index;
    s32 n = steps_left();
    s32 next = BL_UNTIL == 1;

    if (cur >= 4) {
        return bl_fork_bowser();
    }
    if (star_at(0x1E)) {
        if (!next || bl_sign_way(0) != 1) {
            return mp2_cpu(0, 100, 70);
        }
        return n >= (star_at(0x08) ? 11 : 13) ? mp2_cpu(0, 100, 70) : mp2_cpu(1, 90, 60);
    }
    if (GwPlayer[cur].coin < (GwPlayer[cur].itemNo[0] == ITEM_NONE ? 29 : 17)) {
        return mp2_cpu(0, 80, 80);
    }
    if (!next || bl_sign_way(0) != 2) {
        return mp2_cpu(1, 100, 70);
    }
    return n >= (star_at(0x20) ? 8 : 11) ? mp2_cpu(1, 100, 70) : mp2_cpu(0, 90, 60);
}

// A Parade Planning Office (passed, MP2's 80111588): for 5 coins (Bowser free) its sign turned to another way. The
// first's turns to either of its two others, the player's pick of them shown as a fork's arrows at its first spaces,
// a computer's either at random (as MP2's). The other two each turn to their other way. A computer's answer is MP2's
// (bl_office_cpu). Not on the last turn, when no more parades come. Then, at the first office, the player's own way
// (its fork, MP2's 80106FC4, a computer's way MP2's: bl_fork_cpu).
static void BlOffice(void) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s32 o = bl_find(bl_office, 3, space);
    s32 suit;
    s32 way;
    s32 ret = -1;

    if (o < 0) {
        return;
    }
    if (cur >= 4) { // the Bowser Bomb's Bowser: no office, its fork alone, as MP2's
        if (o == 0) {
            guest_choose_cpu(0xD, 0xF, bl_fork_cpu());
        }
        return;
    }
    suit = bl_suit(cur);
    way = bl_sign_way(o);
    combined_board_trace(91, space, BL_SIGNS, BL_UNTIL | suit << 8);
    dk_turn_to(bl_office_face[o]);
    if (GwSystem.current_turn >= GwSystem.total_turns) {
        wl_say(BL_OFFICE_SPEAKER, suit ? 0x20B : 0x20A);
    } else if (!suit && GwPlayer[cur].coin < BL_OFFICE_FEE) {
        pl_say(BL_OFFICE_SPEAKER, 0x206, BL_UNTIL);
    } else {
        ret = wl_ask(BL_OFFICE_SPEAKER, suit ? 0x209 : 0x205, bl_office_cpu(o, way));
        if (ret == 0) {
            if (!suit) {
                MBCoinChangeCreate(cur, -BL_OFFICE_FEE);
                MBCoinTakeCreate(cur, -BL_OFFICE_FEE);
                HuPrcSleep(30);
            }
            if (o == 0) {
                s32 a = way == 0 ? 1 : 0;
                s32 b = way == 2 ? 1 : 2;
                s32 la, ia, lb, ib;

                wl_say(BL_OFFICE_SPEAKER, 0x208);
                if (!(GwPlayer[cur].stat & 1) && space_place(bl_way_first[a], &la, &ia) &&
                    space_place(bl_way_first[b], &lb, &ib)) {
                    // The parade's way, not the player's: the choice sets theirs, which turned a reversed walk round.
                    u8 rev = GwPlayer[cur].rev;
                    s16 link = GwPlayer[cur].nlink;
                    s16 idx = GwPlayer[cur].nidx;

                    way = guest_choose_at(la, ia, lb, ib) == la ? a : b;
                    MBMoveNextMasuSet(-1, link, idx);
                    GwPlayer[cur].rev = rev;
                } else {
                    way = MBRand(2.0f) == 0 ? a : b;
                }
            } else {
                way ^= 1;
            }
            dk_turn_to(bl_office_face[o]);
            bl_sign_turn(o, way);
            pl_say(BL_OFFICE_SPEAKER, 0x207, BL_UNTIL);
        }
    }
    combined_board_trace(91, space, BL_SIGNS, ret);
    dk_turn_back();
    // The fork stands aside for a player walking backward, as the other forks' events do (guest_reverse_skip).
    if (o == 0 && !(GwPlayer[cur].rev & 1)) {
        guest_choose_cpu(0xD, 0xF, GwPlayer[cur].stat & 1 ? bl_fork_cpu() : 0);
    }
}

// The Bowser Bank (passed or landed on, MP2's 80108650): passing, a loan of 5 coins (Bowser's gift of 20), each
// adding 5 to what the bank is owed; landing, all that is owed paid, or what the player has, or with no coins a Star
// (none without: the debt is let go).
static void BlBank(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s16 space = MBMasuCurGet();
    s32 b = bl_find(bl_bank, 3, space);
    s32 land;
    s32 pay = 0;
    s32 id;

    if (cur >= 4 || b < 0) {
        return;
    }
    land = func_800DCD9C_shared_board(cur) <= 0;
    combined_board_trace(92, space, BL_POT, land | bl_suit(cur) << 1);
    if (land) {
        MBPlayerVibrate(-1, 3);
    }
    dk_turn_to(bl_bank_face[b]);
    if (!land) {
        if (bl_suit(cur)) {
            wl_say(BL_BANK_SPEAKER, 0x244);
            pay = -BL_SUIT_GIFT;
        } else {
            BL_POT += BL_LOAN;
            pl_say(BL_BANK_SPEAKER, 0x23E, BL_POT);
            pay = -BL_LOAN;
        }
    } else {
        if (BL_POT == 0) {
            id = 0x243;
        } else if (me->coin == 0 && me->star > 0) {
            id = 0x241;
        } else if (me->coin == 0) {
            id = 0x242;
        } else if (me->coin < BL_POT) {
            id = 0x240;
            pay = me->coin;
        } else {
            id = 0x23F;
            pay = BL_POT;
        }
        pl_say(BL_BANK_SPEAKER, id, BL_POT);
        if (id == 0x241) {
            me->star--;
            MBPlayerVibrate(cur, 2);
            HuPrcSleep(20);
        }
        if (id != 0x243) {
            BL_POT = 0;
        }
    }
    if (pay != 0) {
        MBCoinChangeCreate(cur, -pay);
        MBCoinTakeCreate(cur, -pay);
        HuPrcSleep(30);
    }
    bl_piles();
    combined_board_trace(92, space, BL_POT, pay);
    dk_turn_back();
}

static void bl_shop_say(s32 id) {
    GuestBoard* g = guest_board();

    combined_board_message(id, wl_text);
    guest_portrait = g != NULL ? (s32)rom_word(g->rom + MP2_PORTRAITS + BL_SHOP_SPEAKER * 4) : -1;
    MBDlgWinInsertCreate(0, (s32)wl_text, (s32)bl_name, 0, 0, 0, 0);
    guest_portrait = -1;
    func_800EC9DC_shared_board();
    MBDlgWinClose();
    MBDlgWinKill();
}

static s32 bl_bomb_held(void) {
    s32 p;

    for (p = 0; p < 4; p++) {
        if (MBItemFind(p, 20) != -1) {
            return 1;
        }
    }
    return 0;
}

// Bowser's Item Shop (passed, MP2's 80111EDC): an item at random, for its price or all the player has, or free with
// no coins; no second Bowser Bomb on the board, and none in a party that has it off. Bowser is handed one of his own,
// free. MP3's hand holds three: a full one is turned away, as MP2's one item is.
static void BlItemShop(void) {
    s32 cur = GwSystem.current_player_index;
    GW_PLAYER* me = &GwPlayer[cur];
    s32 suit;
    s32 roll;
    s32 k;
    s32 item;
    s32 pay = 0;
    s32 id;

    if (cur >= 4) {
        return;
    }
    suit = bl_suit(cur);
    do {
        roll = MBRand(100.0f);
        for (k = 0; k < (suit ? 3 : 4) && roll >= (suit ? bl_suit_odds[k] : bl_shop_odds[k]); k++) {
        }
    } while (!suit && bl_shop_item[k] == 20 && ((GwSystem.boardData.bytes[GUEST_SAVE_BYTE] & NO_BOMB) || bl_bomb_held()));
    item = suit ? bl_suit_item[k] : bl_shop_item[k];
    combined_board_message(suit ? bl_suit_name[k] : bl_shop_name[k], bl_name);
    combined_board_trace(93, MBMasuCurGet(), item, me->coin | suit << 12);
    dk_turn_to(BL_SHOP_FACE);
    if (MBItemFindEmpty(cur) == -1) {
        id = 0x248;
        item = -1;
    } else if (suit) {
        id = 0x24E;
    } else if (me->coin == 0) {
        id = 0x247;
    } else if (me->coin < bl_shop_price[k]) {
        id = 0x246;
        pay = me->coin;
    } else {
        id = 0x245;
        pay = bl_shop_price[k];
    }
    bl_shop_say(id);
    if (pay > 0) {
        MBCoinChangeCreate(cur, -pay);
        MBCoinTakeCreate(cur, -pay);
        HuPrcSleep(30);
    }
    if (item >= 0) {
        me->itemNo[MBItemFindEmpty(cur)] = item;
        MBStatusItemIconSprReinit(-1);
        HuAudFXPlay(0x122);
        HuPrcSleep(20);
    }
    combined_board_trace(93, id, item, pay);
    dk_turn_back();
}

// The player walked over a list of spaces (ending at -1 or the list's end), and set at the last.
static void bl_walk(const s16* to, s32 n) {
    s32 cur = GwSystem.current_player_index;
    Object* me = GwPlayer[cur].player_obj;
    s32 link;
    s32 at;
    s32 i;
    s32 there = 0;
    s16 last = -1;

    MBPlayerMotionSet(-1, 1, 2);
    for (i = 0; i < n && to[i] >= 0; i++) {
        Vec* v = wl_space(to[i]);

        if ((i + 1 == n || to[i + 1] < 0) && space_place(to[i], &link, &at)) {
            guest_arrive(link, at, 10);
            there = 1;
        }
        sl_walk(me, v, (s32)(HuVecDistance(v, &me->coords) / 2.0f) + 1);
        last = to[i];
    }
    MBPlayerMotionSet(-1, 0, 2);
    if (there) {
        MBPlayerPosFixSet(cur, 0);
    }
    combined_board_trace(94, MBMasuCurGet(), last, cur);
}

// The show's barker (landed on beside its entrance, MP2's 80111CB8; in its yard, 80111E50 to 80111EC0): the player
// walked in, or out.
static void BlShow(void) {
    s16 space = MBMasuCurGet();
    s32 in = bl_find(bl_show_in_at, 3, space);
    s32 out = bl_find(bl_show_out_at, 5, space);

    if (GwSystem.current_player_index >= 4 || (in < 0 && out < 0)) {
        return;
    }
    combined_board_trace(94, space, in, out);
    wl_say(BL_SHOW_SPEAKER, in >= 0 ? 0x354 : 0x355);
    if (in >= 0) {
        bl_walk(bl_walk_in[in], 3);
    } else {
        bl_walk(bl_walk_out[out], 5);
    }
    wl_camera_back();
}

// A pipe's mask (MP2's 8010EDA4): its model by the pipe's kind at the pipe's space, drawing nothing but its depth.
static Object* bl_pipe_mask(s32 pipe) {
    Object* o = guest_model(0x8C + bl_pipe_kind[pipe]);

    if (o != NULL) {
        func_8001C258_main(o->omObj1->model[0], 0x80000, 0x80000);
        func_8001C448_main(o->omObj1->model[0]);
        HuVecCopy3F(&o->coords, wl_space(bl_pipe_at[pipe]));
    }
    return o;
}

// The player sunk into or risen out of a pipe, over 20 frames, shaking (MP2's 8010EF18, 8010F1F0), and turned to the
// camera over the first 10, as MP2 turns them as they sink.
static void bl_pipe_slide(Object* me, f32 to) {
    UnkVibrateProcess* vib = MBPlayerVibrateObjCreate(-1, 2, 5);
    f32 from = me->coords.y;
    f32 yaw = guest_yaw(&me->rot);
    f32 by = yaw_turn(yaw, 0.0f);
    s32 k;

    for (k = 1; k <= 20; k++) {
        me->coords.y = from + (to - from) * k / 20.0f;
        if (k <= 10) {
            guest_face(me, yaw + by * k / 10.0f);
        }
        HuPrcVSleep();
    }
    MBPlayerVibrateObjKill(vib);
}

// A pipe (MP2's 8010ECC4): the lander, overcome by the urge, hops onto the pipe beside their ? space and sinks into it,
// and comes up out of the one at another of the five places (not their own) and hops down to it, where the turn ends.
// MP2's pipe sound (0x408) as they sink and as they rise; its hop is 20 high (25 on a tall pipe), its sink to 0.
static void bl_warp(s32 from, s32 pipe) {
    s32 cur = GwSystem.current_player_index;
    Object* me = GwPlayer[cur].player_obj;
    Object* mask;
    Vec up;
    Vec face;
    s32 to;
    s32 link;
    s32 at;

    do {
        to = MBRand(5.0f);
    } while (to == from);
    combined_board_trace(90, MBMasuCurGet(), pipe, bl_warp_to[to]);
    if (!space_place(bl_warp_to[to], &link, &at)) {
        return;
    }
    MBPlayerMotionSet(-1, -1, 2);
    wl_say(-1, 0x356);
    mask = bl_pipe_mask(pipe);
    HuVecCopy3F(&up, wl_space(bl_pipe_at[pipe]));
    up.y += (20 + 5 * bl_pipe_kind[pipe]);
    MBVecDirGet(&me->coords, &up, &face);
    mp2_leap(cur, &up, &face, 1, MP2_LEAP_PULL);
    guest_sound(0x408);
    bl_pipe_slide(me, 0.0f);
    wl_player_shown(cur, 0);
    wl_fade_out();
    if (mask != NULL) {
        MBModelKill(mask);
    }
    guest_arrive(link, at, 0);
    MBPlayerPosFixSet(cur, 0);
    mask = bl_pipe_mask(to);
    HuVecCopy3F(&me->coords, wl_space(bl_pipe_at[to]));
    HuVecCopy3F(&up, &me->coords);
    up.y += (20 + 5 * bl_pipe_kind[to]);
    me->coords.y = 0.0f;
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(wl_space(bl_pipe_at[to]));
    MBCameraPos3DSet(wl_space(bl_pipe_at[to]));
    HuPrcSleep(5);
    wl_fade_in();
    wl_player_shown(cur, 1);
    guest_sound(0x408);
    bl_pipe_slide(me, up.y);
    if (mask != NULL) {
        MBModelKill(mask);
    }
    MBVecDirGet(&me->coords, wl_space(bl_warp_to[to]), &face);
    mp2_leap(cur, wl_space(bl_warp_to[to]), &face, 1, MP2_LEAP_PULL);
    MBPlayerPosFixSet(cur, 0);
    wl_camera_back();
    HuPrcSleep(5);
    combined_board_trace(90, MBMasuCurGet(), link, at);
}

static void BlPipe(void) {
    s32 q = bl_find(bl_qspace, 7, MBMasuCurGet());

    if (q >= 0 && GwSystem.current_player_index < 4) {
        bl_warp(bl_qspace_from[q], bl_qspace_pipe[q]);
    }
}

// A ? space of a test's (COMBINED_BOARD_HAPPEN): the warp of the pipe nearest it.
static void bl_happening(void) {
    Vec* here = wl_space(MBMasuCurGet());
    f32 best = -1.0f;
    s32 pick = 4;
    s32 q;

    if (bl_find(bl_qspace, 7, MBMasuCurGet()) >= 0) {
        return;
    }
    for (q = 0; q < 7; q++) {
        f32 d = HuVecDistance(wl_space(bl_qspace[q]), here);

        if (best < 0.0f || d < best) {
            best = d;
            pick = q;
        }
    }
    combined_board_trace(90, MBMasuCurGet(), -1, pick);
    bl_warp(bl_qspace_from[pick], bl_qspace_pipe[pick]);
}

static void bl_route_add(const s16* part, s32 n) {
    s32 i;

    for (i = 0; i < n && bl_route_count < BL_ROUTE_MAX; i++) {
        if (bl_route_count == 0 || bl_route[bl_route_count - 1] != part[i]) {
            bl_route[bl_route_count++] = part[i];
        }
    }
}

// The parade's route, by the signs (MP2's 8011056C): out of the castle's door to the office, then the first sign's way,
// and on the second's and third's, theirs.
static s32 bl_route_set(void) {
    s32 r = bl_sign_way(0) == 0 ? 0 : bl_sign_way(0) == 1 ? (bl_sign_way(1) ? 2 : 1) : (bl_sign_way(2) ? 4 : 3);
    static const s16 first[2] = { BL_DOOR, BL_OFFICE };

    bl_route_count = 0;
    bl_route_add(first, 2);
    switch (r) {
        case 0:
            bl_route_add(bl_route0, ARRAY_COUNT(bl_route0));
            break;
        case 1:
        case 2:
            bl_route_add(bl_route1a, ARRAY_COUNT(bl_route1a));
            if (r == 1) {
                bl_route_add(bl_route1b, ARRAY_COUNT(bl_route1b));
            } else {
                bl_route_add(bl_route2b, ARRAY_COUNT(bl_route2b));
            }
            break;
        default:
            bl_route_add(bl_route3a, ARRAY_COUNT(bl_route3a));
            if (r == 3) {
                bl_route_add(bl_route3b, ARRAY_COUNT(bl_route3b));
            } else {
                bl_route_add(bl_route4b, ARRAY_COUNT(bl_route4b));
            }
            break;
    }
    bl_route_add(bl_route_end, ARRAY_COUNT(bl_route_end));
    return r;
}

// The spaces a rider is charged a coin for: MP2's 8010F694, a space of a kind a player stops on (blue, red, ?, !, item,
// bank, Battle, Bowser).
static s32 bl_counted(s16 space) {
    s32 t = MBMasuGet(space)->space_type;

    return t == 1 || t == 2 || t == 4 || t == 5 || t == 6 || t == 7 || t == 9 || t == 12;
}

// ---- The parade's own wipe. MP2 opens and closes it with its wipe type 3 (InitFadeIn/InitFadeOut(3, 16)): an iris in
// the shape of Bowser's face, its data 0/0x17, a 64x64 mask in the same format as MP3's shape wipes' (a circle, a burst,
// a Boo, ...), with no Bowser among them. MP3's shape wipe (type 0xC) reads its picture, a Boo, with wipe.c's
// func_800635F4_main(0x18); while bl_wipe_pic is a guest data number (dir << 16 | file), it reads that from the guest
// instead (from MP1 with MP1_WIPE_PIC, a scene of MP1's on any board). wl_fade_out/in's type 0, MP3's stripes, closed
// the parade in black bands across the screen.
#define BL_WIPE_SHAPE 0xC
#define BL_WIPE_PIC 0x17
#define MP1_WIPE_PIC 0x40000000 // mp3-patches/chance_time.c's MP1_WIPE has it too
static s32 bl_wipe_pic = -1;

void* WipeMalloc(s32 size);
#define WIPE_SHAPE_SIZE ((s16*)0x800D1F5C) // the shape's width and height, then its pixels (WipeMalloc's)

RECOMP_PATCH void* func_800635F4_main(s32 id) {
    GuestBoard* g = guest_board();
    u8* data = NULL;
    u8* at;
    u8* pixels;
    s16* size = WIPE_SHAPE_SIZE;
    s32 guest = 0;
    s32 i;
    u32 fs = bl_wipe_pic < 0 ? 0 : (bl_wipe_pic & MP1_WIPE_PIC) ? MP1_FS : g != NULL ? g->fs : 0;

    if (fs != 0) {
        data = guest_file(fs, (bl_wipe_pic >> 16) & 0x3FFF, bl_wipe_pic & 0xFFFF);
        guest = data != NULL;
    }
    if (data == NULL) {
        data = DataRead(id);
    }
    at = data + (data[2] << 8) + data[3];
    size[0] = (at[4] << 8) | at[5];
    size[1] = (at[6] << 8) | at[7];
    at = data + (at[2] << 8) + at[3];
    pixels = WipeMalloc(size[0] * size[1]);
    *(u8**)&size[2] = pixels;
    for (i = 0; i < size[0] * size[1]; i++) {
        pixels[i] = at[i];
    }
    if (guest) {
        HuMemMemoryFreePerm(data);
    } else {
        DataClose(data);
    }
    return data;
}

// A wipe, frames long, through the guest's picture pic (its data number): MP3's shape wipe with the guest's own mask.
// The guest's scenes are played between two of them too (mp3-patches/chance_time.c's guest_scene_play).
void guest_wipe(s32 pic, s32 out, s32 frames) {
    guest_wipe_start(pic, out, frames);
    HuPrcSleep(frames + 1);
    guest_wipe_end();
}

// guest_wipe in two halves, for a caller with work of its own each frame while it runs (its frames + 1).
void guest_wipe_start(s32 pic, s32 out, s32 frames) {
    bl_wipe_pic = pic;
    if (out) {
        WipeCreateOut(BL_WIPE_SHAPE, frames);
    } else {
        WipeCreateIn(BL_WIPE_SHAPE, frames);
    }
}

void guest_wipe_end(void) {
    bl_wipe_pic = -1;
}

// The map asked for from a guest's scene (MP1's star keeper, planting and Boo, his on the Event Block on any board).
// MP3's map view ends with its blinds, opens on the board and is done (WipeCreateOut and WipeCreateIn(0, 4) in
// func_8010024C_shared_board); MP1 leaves its map for the scene in one wipe, its type 6 over 8 frames. So while it is up
// for a scene, those blinds are that wipe and the screen stays closed for the scene, which takes that as its own closing
// (scene_map_closed_take).
#define SCENE_MAP_WIPE (MP1_WIPE_PIC | (43 + 6)) // MP1's on any board
#define SCENE_MAP_FRAMES 8
static s32 scene_map_up = 0;
static s32 scene_map_closed = 0;

// MB1_MapScroll's steps, which is in Chilly Waters' overlay: the Event Block's Boo may be on any board of MP3's.
void scene_map(void) {
    scene_map_up = 1;
    mbCameraBtnF = 1;
    mbItemBtnF = 0;
    omPrcSetStatBit(HuPrcCurrentGet(), 0x80);
    MBMapScrollExec(GwPlayer[GwSystem.current_player_index].pad);
    omPrcResetStatBit(HuPrcCurrentGet(), 0x80);
    mbCameraBtnF = 0;
    mbItemBtnF = 1;
    scene_map_up = 0;
}

// Whether the board is closed for a scene already, from its map; asked once.
s32 scene_map_closed_take(void) {
    s32 closed = scene_map_closed;

    scene_map_closed = 0;
    return closed;
}

// Set where a scene leaves the board closed for the board's exit, whose own wipe out is then not started: a shape's
// starts from the open board, which would show for a moment.
static s32 board_left_closed = 0;

void board_leave_closed(void) {
    board_left_closed = 1;
}

// wipe.c's, which only set the next wipe going: nothing while one runs, the type 0xFF the last one's.
#define WIPE_RUNNING (*(u8*)0x800CCF84)
#define WIPE_WAY (*(u8*)0x800CC0BA) // 1 in, 2 out
#define WIPE_TYPE (*(u8*)0x800A26D0)
#define WIPE_FRAMES_ALL (*(f32*)0x800D0A3C)
#define WIPE_FRAME (*(s32*)0x800D51F4)

static void wipe_start(s32 way, s32 type, s32 frames) {
    if (WIPE_RUNNING) {
        return;
    }
    WIPE_WAY = way;
    WIPE_RUNNING = 1;
    if ((s16)type != 0xFF) {
        WIPE_TYPE = type;
    }
    WIPE_FRAMES_ALL = (s16)frames;
    WIPE_FRAME = 0;
}

// The overlay running (omovl), and MP3's minigames' own, 0x01 to 0x46 (lib/marioparty3's ovl_table.h, hand_line_sinker
// to dizzy_dinghies).
#define OMOVL (*(s32*)0x800CE200)
#define OVL_MINIGAME_FIRST 0x01
#define OVL_MINIGAME_LAST 0x46
#define WIPE_FADE 0xB

RECOMP_PATCH s32 WipeCreateOut(s32 type, s32 frames) {
    if (board_left_closed) {
        board_left_closed = 0;
        return 0;
    }
    // A minigame closes with a fade to black, whatever wipe it asks for (its stripes, mostly: WipeCreateOut(0, 20)), and
    // its results, which open with the type the last wipe left (WipeCreateIn(0xFF, 0x10)), fade in: one look after
    // every minigame, as after a guest's, which fades out itself (src/combined.cpp's mp3_wipe_after_guest).
    if (OMOVL >= OVL_MINIGAME_FIRST && OMOVL <= OVL_MINIGAME_LAST && (s16)type != 0xFF) {
        type = WIPE_FADE;
    }
    if (scene_map_up && type == 0) {
        scene_map_closed = 1;
        guest_wipe(SCENE_MAP_WIPE, 1, SCENE_MAP_FRAMES);
    } else {
        wipe_start(2, type, frames);
    }
    return 0;
}

RECOMP_PATCH void WipeCreateIn(s32 type, s32 frames) {
    board_left_closed = 0;
    if (!scene_map_up) {
        wipe_start(1, type, frames);
    }
}

// A wipe of the parade's, frames long: Bowser's face, or a cut (one frame) where MP2 cuts (its InitFadeOut/In(0xFF, 1)).
static void bl_wipe(s32 out, s32 frames) {
    guest_wipe(BL_WIPE_PIC, out, frames);
}

// The parade's opening, MP2's (8011056C to 80110870): the camera on space 0x73 as Bowser's face opens, its fanfare
// (0x40F), the players' panels hidden till its charge (MP3's MBStatusHideAll; MP2 plays the parade with none),
// and its title before Baby Bowser's word: MP2's 8010F56C, its picture (0xA0220) at the screen's middle, and five
// fireworks 5 frames apart (8010F400), each its model (0x9C to 0x9E) over the castle with its bang (0x409) for 30 frames,
// the title gone 20 frames after the last.
#define BL_PARADE_VIEW 0x73
#define BL_TITLE 0xA0220
static const u8 bl_firework_model[5] = { 0x9C, 0x9D, 0x9E, 0x9C, 0x9D };
static const s16 bl_firework_at[5][3] = { { -50, 200, -40 }, { 0, 200, -20 }, { 50, 200, 0 }, { -30, 200, -10 },
                                          { 30, 200, -30 } };
static const u8 bl_firework_size[5] = { 20, 10, 20, 15, 10 };

static void bl_firework(void) {
    s32 k = (s32)HuPrcCurrentGet()->user_data;
    Object* o;

    guest_sound(0x409);
    if ((o = guest_model(bl_firework_model[k])) != NULL) {
        o->coords.x = bl_firework_at[k][0];
        o->coords.y = bl_firework_at[k][1];
        o->coords.z = bl_firework_at[k][2];
        ml_size(o, bl_firework_size[k]);
        HuPrcSleep(30);
        MBModelKill(o);
    }
    omDelPrcObj(NULL);
}

static void bl_title(void) {
    GuestSprite title = { -1, -1 };
    s32 k;

    // As MP2's: a group of priority 5, the sprite's 0x10, and drawn as a screen picture (MP2's attribute 0x5000; MP3's
    // 0x1000, as its other board pictures here, where MP2's 0x4000 has no match).
    if (guest_sprite_make(&title, BL_TITLE, 5)) {
        HuSprPriSet(title.group, 0, 0x10);
        HuSprAttrSet(title.group, 0, 0x1000);
        func_80054904_main(title.group, 0, 160, 120);
    }
    combined_board_trace(106, title.group, title.sprite, 0);
    for (k = 0; k < 5; k++) {
        Process* fw = omAddPrcObj(bl_firework, 0x3000, 0, 0);

        fw->user_data = (void*)k;
        HuPrcSleep(5);
    }
    HuPrcSleep(20);
    guest_sprite_kill(&title);
}

// The floats behind the lead, by the parades so far (MP2's 8010F918: its count, 800F8CEC, starts at 3 and goes on by
// one, wrapping at 4, before each parade, so the first is line-up 0): five of its floats, then the lead's clone, the
// Koopa Kid at the rear. 0x91 to 0x96 are picked in an order shuffled each parade (8004B224, 801139CC): line-up 0 is
// Bowser's head and shell (0x9A, 0x9B) and three of them, 1 five of them, 2 one and a Wiggler, its head and three pieces
// of its body (0x97, 0x98), and 3 five Shy Guys (0x99).
static void bl_lineup_make(s32 lineup, u8* out) {
    u8 pick[6];
    s32 i;

    for (i = 0; i < 6; i++) {
        pick[i] = 0x91 + i;
    }
    for (i = 5; i > 0; i--) {
        s32 j = rand8() % (i + 1);
        u8 t = pick[i];

        pick[i] = pick[j];
        pick[j] = t;
    }
    for (i = 0; i < 5; i++) {
        switch (lineup) {
            case 0:
                out[i] = i == 0 ? 0x9A : i == 1 ? 0x9B : pick[i - 2];
                break;
            case 1:
                out[i] = pick[i];
                break;
            case 2:
                out[i] = i == 0 ? pick[0] : i == 1 ? 0x97 : 0x98;
                break;
            default:
                out[i] = 0x99;
                break;
        }
    }
    out[5] = BL_FLOAT;
}

// The Koopa Kid at the front and the rear (0x7B, 0x800B0), a character's model with no motion of its own: MP2 makes it
// with a list of three of them (80113A14: 0x800B1 to 0x800B3) and loops the list's second, its dance, on both (80044494
// with 1 and 2). That one alone here. Made without it they stood frozen on their floats (#961).
static u32 bl_koopa_dance[] = { 1, GUEST_DATA | 0x000800B2 };

static Object* bl_koopa_make(void) {
    u32 e[4] __attribute__((aligned(8)));
    Object* o;

    dmaRead(guest.models + BL_FLOAT * 16, (u8*)e, 16);
    o = MBModelFileCreate(GUEST_DATA | e[0], -1, *(f32*)&e[2], 0.0f, bl_koopa_dance);
    if (o != NULL) {
        MBMotionSet(o, 0, 2);
        MBModelTempAllocFree(o);
        ml_size(o, o->scale.x * 1.2f);
    }
    return o;
}

// A float of the line-up at its own place in its motion, so those of a kind don't move as one (MP2's 80029C74): the middle
// piece of line-up 2's Wiggler starts 15 frames in, and line-up 3's five 75, 60, 45, 30 and 15 frames in, to the motion's
// end at most. i is its place behind the lead, from 1.
static void bl_float_phase(Object* o, s32 lineup, s32 i) {
    s32 at = lineup == 2 && i == 4 ? 15 : lineup == 3 ? (6 - i) * 15 : 0;
    HmfModel* m = &HmfModelData[o->omObj1->model[0]];

    if (at != 0 && m->unk02 != 0xFF) {
        s32 end = D_800CCF58_main[m->unk02].unk02;

        m->unk40 = at < end ? at : end;
    }
}

// The speed along a way (MP2's 8010FC3C and 8010F9A0): BL_SPEED, or a 1.3th of it heading across the screen (the way's
// angle 70 to 110 degrees, or 250 to 290).
static f32 bl_speed(Vec* from, Vec* to) {
    f32 yaw = atan2df(to->x - from->x, to->z - from->z);

    if (yaw < 0.0f) {
        yaw += 360.0f;
    }
    return (yaw >= 70.0f && yaw <= 110.0f) || (yaw >= 250.0f && yaw <= 290.0f) ? BL_SPEED / 1.3f : BL_SPEED;
}

// A runner's place by a space: its own offset from it, by its place among the runners.
static void bl_spot(s32 seat, s16 space, Vec* out) {
    HuVecCopy3F(out, wl_space(space));
    out->x += bl_drop_off[seat][0];
    out->z += bl_drop_off[seat][1];
}

// A coin owed (MP2's 80110188, 8010FF2C): two of the bank's coins (0x6C) at a quarter of its size hop out of the
// runner, 12 over them, one drifting left and one right, spinning, gone after 20 frames. MP2 also stands each on its
// edge (its x angle 90), which MP3's board objects, faced by a way and not angles, have no field for.
static void bl_coin_pop(void) {
    s32 p = (s32)HuPrcCurrentGet()->user_data;
    Object* coin[2];
    f32 yaw[2];
    f32 rise = 5.0f;
    s32 i;
    s32 k;

    for (i = 0; i < 2; i++) {
        if ((coin[i] = guest_model(0x6C)) != NULL) {
            ml_size(coin[i], 0.25f);
            HuVecCopy3F(&coin[i]->coords, &GwPlayer[p].player_obj->coords);
            coin[i]->coords.y += 12.0f;
            yaw[i] = rand8() * 360.0f / 256.0f;
            guest_face(coin[i], yaw[i]);
        }
    }
    for (k = 0; k < 20; k++) {
        for (i = 0; i < 2; i++) {
            if (coin[i] != NULL) {
                coin[i]->coords.x += i == 0 ? -1.0f : 1.0f;
                coin[i]->coords.y += rise;
                yaw[i] += 20.0f;
                guest_face(coin[i], yaw[i]);
            }
        }
        rise -= 0.4f;
        HuPrcVSleep();
    }
    for (i = 0; i < 2; i++) {
        if (coin[i] != NULL) {
            MBModelKill(coin[i]);
        }
    }
    omDelPrcObj(NULL);
}

static void bl_owe(s32 p, s32* owe) {
    Process* pop = omAddPrcObj(bl_coin_pop, 0x3000, 0, 0);

    owe[p]++;
    pop->user_data = (void*)p;
}

static u8 bl_ran; // the players who ran ahead of the last parade, their motion put back after its closing wipe

// Bowser's Parade (the round's start, MP2's 8011056C): every fifth round, its floats come out of the castle and run
// their route, and every player standing on it runs ahead of them once the lead is near, to the start and off it onto
// the drop space, where they stay as the floats go on; 2 coins owed for each space of a kind a player stops on that they
// run to, and 2 more at the start. With nobody on its way it is called off. The next is in five rounds, none after the
// last turn.
static void bl_parade(void) {
    Object* model[7];
    Object* mask[2];
    Object* lead;
    Vec trail_at[BL_TRAIL];
    Vec trail_rot[BL_TRAIL];
    Vec glide_from;
    Vec to;
    u8 floats[6];
    s32 seat[4];  // each player's place among the runners, -1 for none
    s32 phase[4]; // 0 waiting for the lead, 1 running the route, 2 onto the drop space, 3 there
    s32 next[4];  // the route's space they run to (while waiting, their own)
    s32 owe[4];
    s32 runners = 0;
    s32 last = GwSystem.current_turn >= GwSystem.total_turns;
    s32 route = bl_route_set();
    s32 lineup = BL_LINEUP & 3;
    const u8* back = bl_trail_back[lineup == 2];
    s32 lead_next = 1;
    f32 lead_yaw;
    s32 lead_turn = 5;
    s32 after = -1; // the frames the floats go on once the lead is at the route's end (MP2's 98)
    s32 glide = -1; // the camera's frames gliding from the lead to the drop space, once the lead is at the start
    s32 frame;
    s32 link0;
    s32 idx0;
    s16 drop = space_place(BL_DROP, &link0, &idx0) ? BL_DROP : 0;
    s32 any;
    s32 n_end = bl_route_count - ARRAY_COUNT(bl_route_end);
    s32 i;
    s32 p;
    s32 j;

    for (p = 0; p < 4; p++) {
        seat[p] = -1;
        owe[p] = 0;
    }
    for (j = 0; j < n_end; j++) {
        for (p = 0; p < 4; p++) {
            if (seat[p] < 0 && MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx) == bl_route[j]) {
                seat[p] = runners++;
                phase[p] = 0;
                next[p] = j;
            }
        }
    }
    combined_board_trace(95, route,
                         (seat[0] < 0 ? 0xFF : next[0]) | (seat[1] < 0 ? 0xFF : next[1]) << 8 |
                             (seat[2] < 0 ? 0xFF : next[2]) << 16 | (seat[3] < 0 ? 0xFF : next[3]) << 24,
                         BL_SIGNS | last << 8 | lineup << 12);
    bl_ran = 0;
    guest_sound(0x40F);
    MBStatusHideAll();
    combined_banks_hold(1); // MP2's 8011056C stops the banks for the parade's title
    bl_title();
    combined_banks_hold(0);
    if (runners == 0) {
        wl_say(BL_OFFICE_SPEAKER, last ? 0x507 : 0x506);
        return;
    }
    wl_say(BL_OFFICE_SPEAKER, 0x503);
    // MP2's parade song while the floats run, the board's again once they are gone (MP2's 0x8011087C, 0x801112B8).
    if (guest_board() != NULL && guest_board()->eventSong >= 0) {
        combined_board_trace(99, guest_board()->eventSong, HuAudSeqPlay(guest_board()->eventSong), 1);
    }
    // MP2's two masks the floats come out of and go into (80110D64, 80110DBC): 0x8E at the castle's door (space 145),
    // 0x8F at the pipe they leave by (104), drawing nothing but their depth, as the pipes' (bl_pipe_mask).
    for (i = 0; i < 2; i++) {
        if ((mask[i] = guest_model(0x8E + i)) != NULL) {
            func_8001C258_main(mask[i]->omObj1->model[0], 0x80000, 0x80000);
            func_8001C448_main(mask[i]->omObj1->model[0]);
            HuVecCopy3F(&mask[i]->coords, wl_space(i == 0 ? 145 : 104));
        }
    }
    // All seven at the door, facing the office; those behind the lead shown as they come out.
    bl_lineup_make(lineup, floats);
    lead_yaw = atan2df(wl_space(bl_route[1])->x - wl_space(BL_DOOR)->x, wl_space(bl_route[1])->z - wl_space(BL_DOOR)->z);
    for (i = 0; i < 7; i++) {
        model[i] = i == 0 || i == 6 ? bl_koopa_make() : guest_model(floats[i - 1]);
        if (model[i] != NULL) {
            HuVecCopy3F(&model[i]->coords, wl_space(BL_DOOR));
            guest_face(model[i], lead_yaw);
            if (i != 0 && i != 6) {
                bl_float_phase(model[i], lineup, i);
            }
            if (i != 0) {
                MBModelDispOff(model[i]);
            }
        }
    }
    lead = model[0];
    if (lead == NULL) {
        return;
    }
    for (i = 0; i < BL_TRAIL; i++) {
        HuVecCopy3F(&trail_at[i], &lead->coords);
        HuVecCopy3F(&trail_rot[i], &lead->rot);
    }
    // The camera stays on the castle for the first leg, then follows the lead (MP2's 8010FE80) until it reaches the
    // start, then glides to the drop space and stays.
    for (frame = 0; frame < 4000; frame++) {
        if (lead_next < bl_route_count) {
            Vec* goal = wl_space(bl_route[lead_next]);
            f32 want = atan2df(goal->x - lead->coords.x, goal->z - lead->coords.z);
            f32 turn = want - lead_yaw;
            f32 speed = bl_speed(&lead->coords, goal);

            while (turn > 180.0f) {
                turn -= 360.0f;
            }
            while (turn < -180.0f) {
                turn += 360.0f;
            }
            lead_yaw += turn / lead_turn; // turned to its way over 5 frames (MP2's 80056B78)
            if (lead_turn > 1) {
                lead_turn--;
            }
            guest_face(lead, lead_yaw);
            if (sl_step(&lead->coords, goal, speed)) {
                if (lead_next == 1) {
                    MBCameraFocusModeSet(4);
                    MBCameraFocusVecSet(&lead->coords);
                }
                if (bl_route[lead_next] == 0) {
                    HuVecCopy3F(&glide_from, &lead->coords);
                    MBCameraFocusModeSet(2);
                    glide = 0;
                }
                lead_next++;
                lead_turn = 5;
                if (lead_next == bl_route_count) {
                    after = 98;
                    MBModelDispOff(lead);
                }
            }
        } else if (after > 0) {
            after--;
        }
        trail_at[frame % BL_TRAIL] = lead->coords;
        trail_rot[frame % BL_TRAIL] = lead->rot;
        for (i = 1; i < 7; i++) {
            s32 k = back[i - 1];
            Vec* at = &trail_at[(frame - k + BL_TRAIL) % BL_TRAIL];

            if (model[i] == NULL || frame < k) {
                continue;
            }
            HuVecCopy3F(&model[i]->coords, at);
            HuVecCopy3F(&model[i]->rot, &trail_rot[(frame - k + BL_TRAIL) % BL_TRAIL]);
            // Shown once out of the door, gone again at the route's end (MP2's pipe there draws over them).
            if (HuVecDistance(at, wl_space(bl_route[bl_route_count - 1])) < 0.5f) {
                MBModelDispOff(model[i]);
            } else {
                MBModelDispOn(model[i]);
            }
        }
        if (glide >= 0 && glide < WL_PAN) {
            f32 t;
            Vec at;

            glide++;
            t = (f32)glide / WL_PAN;
            t = t * t * (3.0f - 2.0f * t);
            at.x = glide_from.x + (wl_space(drop)->x - glide_from.x) * t;
            at.y = glide_from.y + (wl_space(drop)->y - glide_from.y) * t;
            at.z = glide_from.z + (wl_space(drop)->z - glide_from.z) * t;
            MBCameraFocusStaticPosSet(&at);
        }
        // The runners (MP2's 801101E0, one a player): facing the lead until it is near their space, then running on
        // ahead of it at its speed, space by space, each 2 coins for each space of a kind a player stops on that they
        // run to and 2 more at the start; from the start onto the drop space, turned to the front, cheering.
        any = 0;
        for (p = 0; p < 4; p++) {
            Object* o = GwPlayer[p].player_obj;
            s32 there = 0;

            if (seat[p] < 0) {
                continue;
            }
            switch (phase[p]) {
                case 0:
                    if (HuVecDistance(&lead->coords, wl_space(bl_route[next[p]])) >= BL_NEAR) {
                        face_to(o, &lead->coords);
                        break;
                    }
                    guest_voice(0x111, p);
                    MBPlayerVibrate(p, 2);
                    guest_player_motion(p, 2, 2);
                    combined_board_trace(96, p, bl_route[next[p]], -1);
                    bl_ran |= 1 << p;
                    phase[p] = 1;
                    there = 1;
                    break;
                case 1:
                    bl_spot(seat[p], bl_route[next[p]], &to);
                    face_to(o, &to);
                    there = sl_step(&o->coords, &to, bl_speed(&o->coords, &to));
                    break;
                case 2:
                    bl_spot(seat[p], drop, &to);
                    face_to(o, &to);
                    if (sl_step(&o->coords, &to, BL_SPEED)) {
                        guest_face(o, 0.0f);
                        guest_player_motion(p, 4, 2);
                        guest_voice(0xFC, p);
                        MBMoveMasuSet(p, link0, idx0);
                        phase[p] = 3;
                    }
                    break;
            }
            if (there) {
                if (bl_route[next[p]] == 0) {
                    bl_owe(p, owe);
                    phase[p] = 2;
                } else {
                    next[p]++;
                    if (bl_counted(bl_route[next[p]])) {
                        bl_owe(p, owe);
                    }
                }
            }
            any |= phase[p] != 3;
        }
        if (lead_next >= bl_route_count && after <= 0 && !any) {
            break;
        }
        HuPrcVSleep();
    }
    for (i = 0; i < 7; i++) {
        if (model[i] != NULL) {
            MBModelKill(model[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        if (mask[i] != NULL) {
            MBModelKill(mask[i]);
        }
    }
    // MP2's panels come back for the charge, every runner's at once (its clip: the coins taken over them).
    MBStatusShowAll();
    any = 0;
    for (p = 0; p < 4; p++) {
        s32 c = owe[p] * 2;

        if (seat[p] < 0) {
            continue;
        }
        if (c > GwPlayer[p].coin) {
            c = GwPlayer[p].coin;
        }
        combined_board_trace(96, p, c, MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx));
        if (c > 0) {
            MBCoinChangeCreate(p, -c);
            MBCoinTakeCreate(p, -c);
            any = 1;
        }
    }
    if (any) {
        HuPrcSleep(30);
    }
    wl_say(BL_OFFICE_SPEAKER, last ? 0x505 : 0x504);
    if (guest_board() != NULL && guest_board()->eventSong >= 0) {
        combined_board_trace(99, D_800CE198_main, HuAudSeqPlay(D_800CE198_main), 2);
    }
    GwSystem.boardData.bytes[13] = BL_LINEUP + 1;
}

void func_80007EC0_main(s32 frames);

// The round's start (combined_round_start): a round nearer the parade, and at five, the parade, the board's view
// opened for it and cut again after, as Luigi's doors are.
static void bl_round_start(void) {
    s32 cur = GwSystem.current_player_index;
    s32 i;

    if (BL_UNTIL > 1) {
        GwSystem.boardData.bytes[14] = BL_UNTIL - 1;
        combined_board_trace(95, -1, BL_UNTIL, GwSystem.current_turn);
        return;
    }
    GwSystem.boardData.bytes[14] = BL_EVERY;
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    // MP2's: a cut to black and Bowser's face opening on the parade, and Bowser's face closing and a cut back after it.
    bl_wipe(1, 1);
    func_800F27D0_shared_board();
    MBCameraFocusModeSet(2);
    MBCameraFocusStaticPosSet(wl_space(BL_PARADE_VIEW));
    MBCameraPos3DSet(wl_space(BL_PARADE_VIEW));
    HuPrcSleep(2);
    bl_wipe(0, 16);
    bl_parade();
    func_80007EC0_main(30); // MP2's (0x8011121C): every sound effect faded out, since its fanfare (0x40F) never ends itself
    bl_wipe(1, 16);
    for (i = 0; i < 4; i++) {
        if (bl_ran & (1 << i)) {
            guest_player_motion(i, -1, 2); // MP2's: their motion put back as Bowser's face closes
        }
    }
    MBStatusShowAll();
    func_800F2834_shared_board();
    if (cur >= 0 && cur < 4) {
        wl_camera_back();
    }
    bl_wipe(0, 1);
}

static void bowser_land_setup(GuestBoard* g) {
    s32 s;
    s32 b;
    s32 i;

    if (BL_UNTIL == 0 || BL_UNTIL > BL_EVERY) {
        GwSystem.boardData.bytes[14] = BL_EVERY;
    }
    for (s = 0; s < 3; s++) {
        if ((bl_sign[s] = guest_model(0x90)) != NULL) {
            HuVecCopy3F(&bl_sign[s]->coords, wl_space(bl_office[s]));
            bl_sign_place(s);
        }
    }
    for (b = 0; b < 3; b++) {
        Vec* at = wl_space(bl_pile_at[b]);

        for (i = 0; i < 5; i++) {
            if ((bl_pile[b][i] = guest_model(0x6C)) != NULL) {
                bl_pile[b][i]->coords.x = at->x + bl_pile_off[i][0];
                bl_pile[b][i]->coords.y = at->y + bl_pile_off[i][1];
                bl_pile[b][i]->coords.z = at->z + bl_pile_off[i][2];
            }
        }
    }
    bl_piles();
    guest_happening = bl_happening;
    combined_board_trace(13, BL_SIGNS, BL_UNTIL | BL_POT << 8, (bl_sign[0] != NULL) | (bl_pile[0][0] != NULL) << 1);
}

// The guest's own events that are ported, by the guest's routine's address: MP3's in their place.
static void (*guest_own_event(u32 fn))(void) {
    if (guest_read == BOWSER_LAND) {
        // Its parade (MP2's 8011056C, the round's start) runs from combined_round_start; 8010B5C0 and 8010B5DC (spaces
        // 113 and 114, the gates' places) shut the gates behind a player.
        switch (fn) {
            case 0x8010B5C0:
            case 0x8010B5DC:
                return GuestGatePass;
            case 0x80111A78:
            case 0x80111A94:
            case 0x80111AB0:
                return BlOffice;
            case 0x80108650:
                return BlBank;
            case 0x80111EDC:
                return BlItemShop;
            case 0x80111C64:
            case 0x80111C80:
            case 0x80111C9C:
            case 0x80111E50:
            case 0x80111E6C:
            case 0x80111E88:
            case 0x80111EA4:
            case 0x80111EC0:
                return BlShow;
            case 0x8010F320:
            case 0x8010F340:
            case 0x8010F360:
            case 0x8010F380:
            case 0x8010F3A0:
            case 0x8010F3C0:
            case 0x8010F3E0:
                return BlPipe;
        }
    }
    if (guest_read == WESTERN_LAND) {
        // 8010C44C and 8010C468 (spaces 148 and 149, the gates' places) shut the gates behind a player.
        switch (fn) {
            case 0x8010C44C:
            case 0x8010C468:
                return GuestGatePass;
            case 0x80110794:
                return WlStation;
            case 0x8010FD84:
                return WlHootenanny;
        }
    }
    if (guest_read == DK_JUNGLE) {
        switch (fn) {
            case 0x800F7A1C:
            case 0x800F7C6C:
            case 0x800F7EC0:
                return DkWhomp;
            case 0x800F8248:
                return DkWhompPass;
            case 0x800F8FC4:
            case 0x800F91B4:
                return DkGate;
            case 0x800F9674: // Koopa at the start (space 121; MP1's camera, then its 0x800F95A4)
                return GuestMp1Koopa;
            case 0x800F9804:
                return GuestMp1BowserDk;
        }
    }
    if (guest_read == YOSHI_ISLAND) {
        switch (fn) {
            case 0x800F7A74:
            case 0x800F7AE0:
                return YtiThwomp;
            case 0x800F7B4C:
                return YtiThwompClose;
            case 0x800F7E24:
            case 0x800F7E8C:
                return YtiPlace;
            case 0x800F7DF0: // Koopa at the start (space 71; 0x800F7D20 after the camera)
                return GuestMp1Koopa;
        }
    }
    if (guest_read == PIRATE_LAND) {
        // Its gates are BoardEntry's (GATE events); 8010AB8C and 8010ABA8 (spaces 93 and 94, the gates' places) shut
        // them behind a player.
        switch (fn) {
            case 0x8010AB8C:
            case 0x8010ABA8:
                return GuestGatePass;
            case 0x8010EADC:
                return PlThwomp;
            case 0x8010F33C:
            case 0x8010F39C:
                return PlThwompGone;
            case 0x8010F448:
                return PlRide;
        }
    }
    if (guest_read == MYSTERY_LAND) {
        // Its gates are BoardEntry's (GATE events), its fork MP3's (SPLIT). The turn's start (8010E64C) is
        // guest_turn_start; 8010AF48 and 8010AF64 (spaces 101 and 82, the gates' places) shut the gates behind a player.
        switch (fn) {
            case 0x8010AF48:
            case 0x8010AF64:
                return GuestGatePass;
            case 0x8010EA94:
            case 0x8010EAB0:
            case 0x8010EACC:
            case 0x8010EAE8:
            case 0x8010EB04:
                return MlWarp;
            case 0x8010F098:
                return MlCurse;
            case 0x8010F910:
                return MlUfo;
        }
    }
    if (guest_read == HORROR_LAND) {
        // Its gates are BoardEntry's (GATE events), its two forks MP3's (SPLIT). Its ? spaces' (8010F2B4 and 8010F26C)
        // are hl_happening; 80112248 (space 14, landed on) only words the lamp's nightfall, its event's here; 80111528
        // (space 19, landed on) is the dance's, which plays where MP3's Boo event would (hl_boo); 8010B9F8 and
        // 8010BA14 (spaces 130 and 131, the gates' places) shut the gates behind a player.
        switch (fn) {
            case 0x8010B9F8:
            case 0x8010BA14:
                return GuestGatePass;
            case 0x8010F23C:
                return HlTime;
            case 0x8010FAD0:
            case 0x8010FAEC:
            case 0x8010FB08:
                return HlWhomp;
            case 0x8010FD8C:
            case 0x8010FDA8:
            case 0x8010FDC4:
                return HlWhompPass;
            case 0x801114F0:
            case 0x8011150C:
                return HlMrI;
            case 0x801124C0:
                return HlMansion;
            case 0x80112C2C:
                return HlBigBoo;
            case 0x8011081C:
                return HlNoGhosts;
        }
    }
    if (guest_read == MARIO_CASTLE) {
        // Its forks and merges are MP3's (SPLIT, MERGE). Its ? spaces' (800F740C) are mrc_happening; 800F7774 (space
        // 60, after the top's scene) is MrcTop's ride down; 800F7E94 (14 and 52) is its Chance Time spaces', MP1's own.
        switch (fn) {
            case 0x800F7430:
                return MrcTop;
            case 0x800F7E2C: // Koopa at the start (space 63)
                return GuestMp1Koopa;
        }
    }
    if (guest_read == SPACE_LAND) {
        // Its gates are BoardEntry's (GATE events), its three two-way forks MP3's (SPLIT). 8010B124 and 8010B140 (spaces
        // 121 and 122, the gates' places) shut the gates behind a player.
        switch (fn) {
            case 0x8010B124:
            case 0x8010B140:
                return GuestGatePass;
            case 0x8010E828:
                return SlFork4;
            case 0x8010EA40:
                return SlLaser;
            case 0x8010F8E0:
                return SlPatrol;
            case 0x80110658:
            case 0x80110674:
                return SlPolice;
        }
    }
    if (guest_read == PEACH_CAKE) {
        // Its plants are its ? spaces' (peach_happening); its fork's second routine, the way the lottery said, is
        // PeachLottery's own.
        switch (fn) {
            case 0x800F73F4:
                return PeachLottery;
            case 0x800F76C8: // Koopa at the start (space 84; 0x800F75F8 after the camera)
                return GuestMp1Koopa;
            case 0x800F7468:
                return GuestMp1BowserPeach;
        }
    }
    if (guest_read == WARIO_CANYON) {
        // The routines MP1 runs after an overlay (space 101's second, Bowser's cannon's, the Fly Guy's) are left
        // out: these do the whole event. Its ? spaces' are its happening (wbc_happening).
        switch (fn) {
            case 0x800F8B54:
            case 0x800F8C08:
            case 0x800F8C48:
            case 0x800F8C88:
                return WbcCannon;
            case 0x800F8CC8:
                return WbcBowser;
            case 0x800F8D48:
                return WbcFlyGuy;
            case 0x800F9630: // Koopa at the start (space 88; 0x800F9560 after the camera)
                return GuestMp1Koopa;
        }
    }
    if (guest_read == LUIGI_ENGINE) {
        // Its door switches' second routine (MP1's turnover after the payment) is LuigiDoorSwitch's own.
        switch (fn) {
            case 0x800F7E70:
                return LuigiFork;
            case 0x800F7F78:
            case 0x800F8138:
            case 0x800F817C:
            case 0x800F81C8:
            case 0x800F820C:
                return LuigiDoorWay;
            case 0x800F8258:
                return LuigiPipe;
            case 0x800F8E94:
                return LuigiDoorSwitch;
            case 0x800F8B10: // Bowser's visit (passing space 96)
                return GuestMp1BowserLuigi;
            case 0x800F8D70: // Koopa at the start (space 94; 0x800F8CA0 after the camera)
                return GuestMp1Koopa;
        }
    }
    if (guest_read == MAGMA_MOUNTAIN) {
        // Each roulette fork's and the road roulette's second routine (MP1's way after the roulette) is the first's
        // own; its ? spaces' (0x800F819C) is its happening, its turn's (0x800F85EC, 0x800F8664) its turn start's.
        switch (fn) {
            case 0x800F7858:
            case 0x800F78A0:
            case 0x800F78E8:
                return MagmaRoulette;
            case 0x800F759C:
                return MagmaCourse;
            case 0x800F799C: // Bowser's visit (passing space 0x47)
                return GuestMp1BowserMagma;
            case 0x800F8494: // Koopa at the start (space 0x48; 0x800F83C4 after the camera)
                return GuestMp1Koopa;
        }
    }
    if (guest_read == ETERNAL_STAR) {
        // A Star's space landed on (0x800F8A94) is a Chance Time space once won, its mark's; Bowser's second routine
        // (0x800F8298, after his scene) is the first's own; its ? spaces' (0x800F8514, 0x800F8588) its happening.
        switch (fn) {
            case 0x800F8A30:
                return EsStar;
            case 0x800F8130:
                return EsWarp;
            case 0x800F8240:
                return EsBowser;
            case 0x800F88EC:
            case 0x800F8914:
            case 0x800F893C:
            case 0x800F8964:
            case 0x800F898C:
                return EsFork;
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
// any that is this Star's own: its Star space, the path beside his place that Bowser walks from. -1 off an MP2 board
// (MP1's and MP3's boards: combined_bowser_start).
s16 combined_baby_bowser_space(void) {
    s32 at = baby_bowser_place();

    return at < 0 ? -1 : mb1ev_StarMasu[at];
}

// A test's ? spaces (COMBINED_BOARD_HAPPEN): the blue spaces ? ones, and of the start space's MP1 kind where it is a
// Mushroom, Chance Time or Bowser one, or Mini-Game (MP3's Item) or battle spaces where it is one of those. On an MP2 board, where the start space is an Item, !, Battle or Bowser space, they become
// that instead. At every setup, as each reads the board's spaces again. Every k-th blue space stays blue, one in eight at
// most and at least 13 of them: MP3's three hidden blocks each go on a blue space other than the others' and its own
// last ten (MBBlockMasuUpdate), and with fewer it never finds one (Yoshi's Tropical Island, with one in eight by space
// number, kept 3 and crashed).
static void test_happen(GuestBoard* g) {
    s32 mark;
    s32 type = 4;
    s32 blue = 0;
    s32 every;
    s32 k = 0;
    s32 j;

    if (g->testStart < 0 || !(g->testStart & 0x1000)) {
        return;
    }
    mark = guest_mark(g->testStart & 0xFFF);
    if (g->game == GAME_MP2 && (MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_CHANCE_TIME ||
                                MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_ITEM ||
                                MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_BATTLE ||
                                MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_GAME_GUY ||
                                MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_BOWSER)) {
        type = MBMasuGet(g->testStart & 0xFFF)->space_type;
    }
    if (g->game == GAME_MP1 && (MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_ITEM ||
                                MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_GAME_GUY ||
                                MBMasuGet(g->testStart & 0xFFF)->space_type == SPACE_BATTLE)) {
        type = MBMasuGet(g->testStart & 0xFFF)->space_type;
    }
    for (j = 0; j < gTotalSpaces; j++) {
        blue += MBMasuGet(j)->space_type == 1;
    }
    every = blue / 13;
    every = every < 1 ? 1 : every > 8 ? 8 : every;
    for (j = 0; j < gTotalSpaces; j++) {
        if (MBMasuGet(j)->space_type == 1 && k++ % every != 0) {
            MBMasuGet(j)->space_type = type;
            if (j < 512) {
                guest_marks[j] = mark;
            }
        }
    }
}

// A test's start at a Star's space: the party's first Star there, so the first move meets its Toad.
static void test_star(GuestBoard* g) {
    s32 i;

    if (!test_start_pending || g->testStart < 0) {
        return;
    }
    for (i = 0; i < g->stars; i++) {
        if (mb1ev_StarMasu[GwSystem.star_spawn_indices[i]] == (g->testStart & 0x7FF)) {
            if (g->game == GAME_MP2 && (g->options & TEST_BABY) && g->stars > 1) {
                i = (i + 1) % g->stars; // the Star at the next place, so Baby Bowser stands here (baby_bowser_place)
            } else if (g->game == GAME_MP2 && (g->options & TEST_TOADS) && g->stars > 1) {
                FAKE_TOAD = GwSystem.star_spawn_indices[i] + 1; // MP2's fake Toad there, the Star at the next place
                i = (i + 1) % g->stars;
            }
            GwSystem.current_star_spawn = i;
            return;
        }
    }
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
    // Space Land's beam, a test's start at its countdown's first space (one pass to fire, space_land_setup): the others
    // stand on the beam's path (space 68), so the first player's pass fires it at them.
    if (guest_read == SPACE_LAND && (g->testStart & 0x7FF) == 69 && space_place(68, &link, &i)) {
        for (p = 1; p < 4; p++) {
            MBMoveMasuSet(p, link, i);
        }
    }
}

// A board's own scenes: MP3's landing on a ! or Bowser space (10C230.c) sets its scene's overlay going (Chance Time's
// 0x6A, Bowser's 0x50) by func_800FF794_shared_board, sleeps for good while the board is left for it, and goes on where
// the board comes back (the space's activation 5 events, its label2444). On a guest board whose game has its own scene,
// that game's plays here instead, in place, in the guest game's own code (mp3-patches/chance_time.c), and the lander
// is woken after its sleep to go on as after MP3's. MP2's boards: its Chance Time, and its Bowser space's roulette. An
// MP1 board's ! and Bowser spaces are ? spaces of its own, whose happening plays MP1's (guest_mp1_space), so none of
// those comes here. The Bowser Phone (MB1Ev_ItemKoopaPhone) leaves the board for the same Bowser overlay, for the player
// it called: on both games' boards that player gets the board's own Bowser space's scene, and the phone's user, woken,
// goes on to the dice as after any other item (item_koopa_phone). Traced (40, clear of the boards' own events' numbers:
// the scene, the player, what the scene returned).
#define SCENE_CHANCE_TIME 0x6A
#define SCENE_BOWSER 0x50
#define PHONE_GAME 0xE // mbGameMode as the Bowser Phone leaves the board (func_800FCA4C_shared_board)
// MP2's Bowser's Appearing Act, pending until the turn's end (mp3-patches/bowser_bomb.c's walk, as for a Bomb held):
// boardData's byte 15 on a guest board, saved with the party.
#define APPEARING_ACT_BYTE 15

extern s32 D_80105668_shared_board;
extern s16 D_8010566C_shared_board;
extern s16 D_80105664_shared_board;
extern s16 D_80105666_shared_board;
extern s16 D_800D1380_main;
s32 combined_mp2_chance_time(s32 holder, s32 bowser);
s32 combined_mp2_bowser_space(s32 player);

static Process* scene_lander;

// The lander's HuPrcSleep(-1), after its scene played in place: 1 wakes it on the next frame.
static void scene_wake(void) {
    if (scene_lander != NULL) {
        scene_lander->sleep_time = 1;
        scene_lander = NULL;
    }
    omDelPrcObj(NULL);
}

// Plays the guest's own scene for a player: what it returned, 0 if it wasn't played (MP3's own then plays).
static s32 guest_scene(GuestBoard* g, s32 scene, s32 player) {
    s32 played = 0;

    switch (g->game) {
        case GAME_MP2:
            if (scene == SCENE_CHANCE_TIME) {
                played = combined_mp2_chance_time(player, 0);
            } else {
                played = combined_mp2_bowser_space(player);
                if (played & 0x200) {
                    GwSystem.boardData.bytes[APPEARING_ACT_BYTE] = 1;
                }
                if ((played & 0x1FF) == (0x100 | MP2_MULTIPLYING_TOADS)) {
                    multiply_toads(g);
                }
            }
            break;
        default: // MP1's: the Bowser Phone's alone, as its ! and Bowser spaces play theirs as ? spaces (guest_mp1_space)
            if (scene == SCENE_BOWSER) {
                played = combined_mp1_play(MP1_SCENE_BOWSER_SPACE, player);
            }
            break;
    }
    combined_board_trace(40, scene, player, played);
    return played;
}

// Takes MP2's Appearing Act's Bowser for this turn's end, if pending.
s32 guest_appearing_act_take(void) {
    if (!guest_mp2_board() || GwSystem.boardData.bytes[APPEARING_ACT_BYTE] == 0) { // Peach's Birthday Cake's plants' too
        return 0;
    }
    GwSystem.boardData.bytes[APPEARING_ACT_BYTE] = 0;
    return 1;
}

// The Bowser Phone's scene, for the player it called. The board is paused and its boxes show the items while one is
// used (MBItemSel): it goes on, and they show the coins and Stars again, before the scene moves any, as the Item Shop's
// phone has them before its shop (MB1Ev_ItemShopPhone).
static s32 guest_phone_scene(GuestBoard* g) {
    func_8004A0E0_main();
    MBStatusShrink(-1);
    MBStatusItemDispSetAll(0);
    MBStatusGrow(-1);
    return guest_scene(g, SCENE_BOWSER, GwSystem.playerIndexVisitingBowser);
}

RECOMP_PATCH void func_800FF794_shared_board(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    GuestBoard* g = guest_board();
    s32 cur = GwSystem.current_player_index;

    if (g != NULL && cur < 4 && arg0 == SCENE_BOWSER && mbGameMode == PHONE_GAME &&
        (u32)GwSystem.playerIndexVisitingBowser < 4 && guest_phone_scene(g) != 0) {
        scene_lander = HuPrcCurrentGet();
        omAddPrcObj(scene_wake, 0x4800, 0, 0);
        return;
    }
    if (g != NULL && cur < 4 && arg1 == 0 && arg3 == 1 &&
        ((arg0 == SCENE_CHANCE_TIME && mbGameMode == 0x10) ||
         (arg0 == SCENE_BOWSER && mbGameMode == 6 && GwSystem.playerIndexVisitingBowser == cur &&
          MBMasuGet(MBMasuLinkMasuIdGet(GwPlayer[cur].clink, GwPlayer[cur].cidx))->space_type == SPACE_BOWSER)) &&
        guest_scene(g, arg0, cur) != 0) {
        scene_lander = HuPrcCurrentGet();
        omAddPrcObj(scene_wake, 0x4800, 0, 0);
        return;
    }
    D_80105668_shared_board = arg0;
    D_8010566C_shared_board = arg1;
    D_80105664_shared_board = 8;
    D_800D1380_main = arg2;
    D_80105666_shared_board = arg3;
}

// Asks for the board's exit, which the Bowser Phone does after its scene: not where that was played in place.
RECOMP_PATCH void func_800FF7F0_shared_board(s32 arg0) {
    if (scene_lander == NULL) {
        D_800D530C_main = 1;
    }
}

// The path a party starts on, its first space, as the board's own game puts every player there at a party's start: MP1's
// board setups call SetPlayerOntoChain(player, path, 0) with these (Peach's 800F6AD8, Yoshi's 800F6AD8, Wario's
// 800F6F64, Luigi's 800F6F64, Eternal Star's 800F6D88; DK's, Magma Mountain's and Rainbow Castle's path 0). Every MP2
// board's is path 0, as MP3's Chilly Waters' is. By guest board number (src/boards.cpp's boards[]).
static const s8 guest_start_path[15] = { 0, 0, 0, 1, 6, 0, 2, 0, 0, 0, 8, 0, 0, 18, 0 };

RECOMP_PATCH void MB1_SaveInit(void) {
    s32 start;
    s32 p;

    GwSystem.boardData.bytes[GUEST_SAVE_BYTE] = GUEST_SAVED | combined_board_guest(); // the party's board, saved
    omInitObjMan(0xA, 0);
    start = guest_board() != NULL && guest_read >= 0 && guest_read < 15 ? guest_start_path[guest_read] : 0;
    for (p = 0; p < 4; p++) {
        MBMoveMasuSet(p, start, 0);
    }
    test_start_pending = 1;
    GWBoardFlagSet(3);
    MB1Ev_StarShuffle();
    GWBoardFlagClear(0x12);
    GwSystem.bank_coins = 0;
    GwSystem.slow_dice_flags = 0;
    GwSystem.forceShopHost = 0;
    GwSystem.boardData.halfWordBytes[1] = 0;
    mp1_block_turn = -1;
    mp1_turn = 0;
    guest_read = -1; // read again: none, where the party's is Chilly Waters itself and the last was a guest's
    GwSystem.boardData.bytes[8] = // MP1_OPTIONS
        guest_board() != NULL ? combined_mp1_blocks(0) & 0xFF : 0; // a test's bits left out
    if (guest_board() != NULL && combined_mp1_blocks(2)) {
        GwSystem.boardData.bytes[GUEST_SAVE_BYTE] |= NO_BOMB; // MP3's own boards' at the first turn (mp1_turn_start)
    }
    if (guest_board() != NULL && combined_mp1_blocks(3)) {
        GwSystem.boardData.bytes[GUEST_SAVE_BYTE] |= NO_ITEMS;
    }
    if (guest_board() != NULL) { // cleared above
        GUEST_OPTIONS = (combined_mp1_blocks(4) ? GUEST_GAME_GUY : 0) | (combined_mp1_blocks(5) ? GUEST_DUELS : 0);
    }
    if (guest_read == HORROR_LAND && (guest_board()->options & TEST_NIGHT)) {
        GwSystem.boardData.bytes[12] = 2; // a test's night (HL_TIME), before the background is loaded
    }
    if (guest_read == SPACE_LAND && (guest_board()->options & TEST_NIGHT)) {
        GwSystem.boardData.bytes[12] = 1; // a test's speed traps on both roads (SL_TRAP), before the cruisers are placed
        GwSystem.boardData.bytes[13] = 1;
    }
    if (guest_read == ETERNAL_STAR && (guest_board()->options & TEST_NIGHT)) {
        GwSystem.boardData.bytes[16] = ES_ALL & ~1; // a test's six Stars won, all but the first's (ES_WON)
    }
    if (guest_read == BOWSER_LAND) {
        // BL_UNTIL: the parade in five rounds, or a test's at the first (COMBINED_BOARD_PARADE)
        GwSystem.boardData.bytes[14] = (guest_board()->options & TEST_NIGHT) ? 1 : 5;
    }
    MP1_EVENT_SPACE = 0;
    omOvlReturnEx(1);
}

// ---- A reversed walk (a Reverse Mushroom's) on a guest board.
// MP3 walks a reversed player back along a path by its places on it, each step's next place one before, and leaves
// turning where a path begins to the board's own events: Chilly Waters has a reverse event at each of its joins and
// forks (MB1Ev_Branch1Rev and the rest), and its start's sends a player on to the space past it either way. A guest's
// paths have their forward events alone (MERGE, SPLIT, GATE and the board's own), so a reversed walk went on past a
// path's first space into what lies before its list, not spaces (from Pirate Land's start, across the board and into
// the sea), and kept that place as the way on for the next turn's walk. Here a reversed walk's next space is always
// one a forward walk comes to this one from, set before each step (MBMasuEventCall's 8, after the space's own events)
// and on each arrival (its 1, so that a walk ending here leaves a real one, which MP3 keeps as the way back):
//  - on the walk's first step, the space the player came here from, as MP3's (it sets that before the walk);
//  - else, of the spaces a forward walk comes here from, those but the one just left: the place before on the path,
//    and each place whose way across is this one (a path's last space's MERGE, GATE or SPLIT, a board's own fork's
//    ways from its space: guest_ways_across), each space once. Not a place no forward walk comes to (a party's
//    start, which as MP3's is only left, and its path up to where a join leads into it: guest_paths_entered), nor
//    into another path a forward walk could only take now by paying, with a key or not at all (a gate's open way, a
//    Thwomp's or a Whomp's guarded one, a shut door's: guest_barred_way), across or where it ends on this space (the
//    Flower Lottery's way, back round to its fork), nor back out of one the player is not on (a shut door's way,
//    from the space it comes to), nor through a shut door from behind, whatever path the player is on and on the first
//    step too (Luigi's Engine Room's doors turn over behind a player who came through one: luigi_shut_between). A
//    board's own send (a warp, a cannon, a pipe) is no step: the walk goes back to the space it put the player down
//    on (guest_paths_sent) and turns forward there, as at a start;
//  - at a fork its forward ways too, but the one come from and those barred now: MP3's forks and joins ask a player
//    under a Reverse Mushroom (rev's bit 7) for any way but the one they came from, and the way taken says whether they
//    walk on backward or forward (MB1Ev_BranchMain's links' rev). Turned forward so, a join they come to asks the same
//    (guest_reverse_join), as MP3's do (Chilly Waters' 80109430 and the rest); a fork come to forward asks as ever;
//  - two or more of them, the player's choice, asked on going on, so where a walk ends on one the first is kept: two as
//    at a fork (guest_choose_way), more (Space Land's hub, up to six) with MP3's arrows as that fork asks going forward
//    (guest_choose_arrows), a computer taking the way nearest the Star as at a fork, by the same chance
//    (guest_reverse_cpu);
//  - none (a start, a shut door behind), on along the way forward: the walk turns round and is a forward one from there,
//    as at MP3's own starts (the flag's bit 0 off), so its forks, joins and doors are a forward walk's again.
// Where the walk ends, its back is set to the space's way forward, which MP3's end of a reversed walk swaps into the
// next turn's way on (else, ended just past a start it turned at, the next turn walked back to it).
// A space's forward way events (a join's, a fork's, a gate's, a board's own fork's: guest_fork_event) stand aside
// while a player walks backward (guest_reverse_skip). Traced as 107: the space, the event (1 arriving, 8 going on)
// times 16 plus the ways found (0 none: the way forward), the next space, plus 1000 when the walk goes on forward.
#define REV_WAYS 6
#define ON_WAYS (FORK_WAYS + 2)
#define REV_CHOICES (REV_WAYS + FORK_WAYS)
static s32 rev_first;            // a reversed walk's first step is next (MBMasuEventCall's 9, just before the walk)
static GuestPlace rev_choice[REV_CHOICES]; // the ways asked at a fork or join on a reversed walk (GuestReverseFork)
static s32 rev_choices;                    // how many
static u32 rev_backward;                   // and those of them walked backward, a bit each

static s32 place_valid(s32 link, s32 idx) {
    return link >= 0 && link < D_80105212_shared_board && idx >= 0 && idx < D_80105218_shared_board[link].chainIndicies;
}

static s32 way_add(GuestPlace* out, s32 n, s32 link, s32 idx) {
    if (link >= 0 && n < FORK_WAYS) {
        out[n].link = link;
        out[n].idx = idx;
        n++;
    }
    return n;
}

// The ways a board's own fork sends a player on from its space (each a path from its first space, but Magma Mountain's
// own places), by the board's tables: the ways its event may set, whatever it costs.
static s32 guest_fork_ways(s16 space, GuestPlace* out) {
    s32 n = 0;
    s32 i;

    switch (guest_read) {
        case PIRATE_LAND: // its Thwomps': the way round, the way the Thwomp guards
            for (i = 0; i < 2; i++) {
                if (pl_thwomp_fork[i] == space) {
                    n = way_add(out, n, pl_thwomp_paths[i][0], 0);
                    n = way_add(out, n, pl_thwomp_paths[i][1], 0);
                }
            }
            break;
        case DK_JUNGLE: // its Whomps' two, and its gates': through, past
            for (i = 0; i < 3; i++) {
                if (dk_whomp_at[i] == space) {
                    n = way_add(out, n, dk_whomp_paths[i][0], 0);
                    n = way_add(out, n, dk_whomp_paths[i][1], 0);
                }
            }
            for (i = 0; i < 2; i++) {
                if (dk_gate_at[i] == space) {
                    n = way_add(out, n, dk_gate_paths[i][0], 0);
                    n = way_add(out, n, dk_gate_paths[i][1], 0);
                }
            }
            break;
        case YOSHI_ISLAND: // its Thwomps': the same island, the bridge
            for (i = 0; i < 2; i++) {
                if (yti_fork[i] == space) {
                    n = way_add(out, n, yti_paths[i][0], 0);
                    n = way_add(out, n, yti_paths[i][1], 0);
                }
            }
            break;
        case PEACH_CAKE: // the Flower Lottery's: Toad's, the winner's detour
            if (space == PEACH_LOTTERY_AT) {
                n = way_add(out, n, 0, 0);
                n = way_add(out, n, 2, 0);
            }
            break;
        case LUIGI_ENGINE: // the doors' forks (through a door, and the way while it is shut) and the fork at 0x6E
            for (i = 0; i < 5; i++) {
                if (luigi_door_way[i][0] == space) {
                    if (luigi_door_way[i][2] == -2) {
                        n = way_add(out, n, 0xD, 0);
                        n = way_add(out, n, 0xB, 0);
                    } else {
                        n = way_add(out, n, luigi_door_way[i][2], 0);
                    }
                    n = way_add(out, n, luigi_door_way[i][3], 0);
                }
            }
            if (space == LUIGI_FORK_AT) {
                n = way_add(out, n, 9, 0);
                n = way_add(out, n, 0xA, 0);
            }
            break;
        case MAGMA_MOUNTAIN: // its roulette forks' two, and the road roulette's
            if ((i = magma_fork_of(space)) >= 0) {
                n = way_add(out, n, magma_fork[i][1], magma_fork[i][2]);
                n = way_add(out, n, magma_fork[i][3], magma_fork[i][4]);
            } else if (space == MAGMA_COURSE) {
                n = way_add(out, n, 6, 0);
                n = way_add(out, n, 7, 0);
            }
            break;
        case SPACE_LAND: // the hub's four
            if (space == SL_HUB) {
                for (i = 0; i < 4; i++) {
                    n = way_add(out, n, sl_hub_paths[i], 0);
                }
            }
            break;
        case HORROR_LAND: // its Whomps' two
            for (i = 0; i < 3; i++) {
                if (hl_whomp_fork[i] == space) {
                    n = way_add(out, n, hl_link(hl_whomp_place[i][0]), 0);
                    n = way_add(out, n, hl_link(hl_whomp_place[i][1]), 0);
                }
            }
            break;
        case ETERNAL_STAR: // its forks' two (its warps and Bowser's visit are sends)
            if ((i = es_fork_of(space)) >= 0) {
                n = way_add(out, n, es_fork[i][1], 0);
                n = way_add(out, n, es_fork[i][2], 0);
            }
            break;
        case BOWSER_LAND: // the fork at the first Parade Planning Office (BlOffice)
            if (space == bl_office[0]) {
                n = way_add(out, n, 0xD, 0);
                n = way_add(out, n, 0xF, 0);
            }
            break;
    }
    return n;
}

// Whether a path is one a forward walk could only take now by paying, with a key or not at all: a gate's open way
// (BoardEntry's, DK's), a Thwomp's or a Whomp's guarded way, the Flower Lottery's winner's, a Magma Mountain shortcut
// (its roulette's), a door's way through it while shut or the way past it while open.
static s32 guest_barred_way(s32 link) {
    s32 i;

    for (i = 0; i < guest.events; i++) {
        if (guest.event[i].kind == GATE && guest.event[i].b == link) {
            return 1;
        }
    }
    switch (guest_read) {
        case PIRATE_LAND:
            return pl_thwomp_paths[0][1] == link || pl_thwomp_paths[1][1] == link;
        case DK_JUNGLE:
            for (i = 0; i < 3; i++) {
                if (dk_whomp_paths[i][(DK_WHOMPS >> i) & 1] == link) {
                    return 1;
                }
            }
            return dk_gate_paths[0][0] == link || dk_gate_paths[1][0] == link;
        case YOSHI_ISLAND:
            return yti_paths[0][1] == link || yti_paths[1][1] == link;
        case PEACH_CAKE:
            return link == 2;
        case LUIGI_ENGINE:
            for (i = 0; i < 5; i++) {
                const s16* d = luigi_door_way[i];

                if (luigi_shut(d[1]) ? d[2] == link || (d[2] == -2 && (link == 0xD || link == 0xB)) : d[3] == link) {
                    return 1;
                }
            }
            return 0;
        case MAGMA_MOUNTAIN:
            for (i = 0; i < 3; i++) {
                if (magma_fork[i][1 + magma_fork[i][5] * 2] == link) {
                    return 1;
                }
            }
            return 0;
        case HORROR_LAND:
            for (i = 0; i < 3; i++) {
                if (hl_link(hl_whomp_place[i][(HL_WHOMPS >> i) & 1]) == link) {
                    return 1;
                }
            }
            return 0;
    }
    return 0;
}

// ---- A computer player's way at MP1's own forks, by MP1's own rule: its boards' overlays hold a tree for each (its
// RunDecisionTree, 0x8003E9B0), read here from its ROM. A tree is nodes of three words: a test (the first's top byte),
// the test's number, and what to do when it passes: a leaf (its answer in bit 16, 0 the fork's first path, 1 its second,
// and the chance of it, mp1_cpu's, the others' in bits 8 to 15 and an easy computer's in 0 to 7), or, with bit 31, the
// tree to go on in. A test that fails goes on to the next node.
#define MP1_BOARD_VRAM 0x800F65E0 // where MP1's boards' overlays are loaded
#define MP1_LUIGI_RED_OPEN 0x800F7D60 // Luigi's Engine Room's test: whether the red doors are open

typedef struct {
    s16 board;    // its boards[] number
    s16 space;
    s16 path[2];  // the ways of answers 0 and 1
    u32 overlay;  // its board's overlay in MP1's ROM
    u32 tree;
} Mp1Fork;

static const Mp1Fork mp1_fork[] = {
    { DK_JUNGLE, 0x7A, { 0xA, 0xB }, 0x2418A0, 0x800F9E30 },
    { DK_JUNGLE, 0x7B, { 8, 0x10 }, 0x2418A0, 0x800F9F38 },
    { LUIGI_ENGINE, LUIGI_FORK_AT, { 9, 0xA }, 0x24C390, 0x800F97AC },
    { LUIGI_ENGINE, 0x67, { 0xD, 0xB }, 0x24C390, 0x800F995C },
    { MAGMA_MOUNTAIN, 0x49, { 1, 3 }, 0x2518D0, 0x800F8A40 },
    { MAGMA_MOUNTAIN, 0x4B, { 5, 2 }, 0x2518D0, 0x800F8BE4 },
    { MAGMA_MOUNTAIN, 0x4D, { 4, 8 }, 0x2518D0, 0x800F8D34 },
    { MARIO_CASTLE, 0x3D, { 1, 2 }, 0x24FA80, 0x800F8060 },
    { MARIO_CASTLE, 0x3E, { 4, 5 }, 0x24FA80, 0x800F8210 },
};

// MP1's test 4, on its board's own words: these trees read the first alone, Mario's Rainbow Castle's top (0 Toad's, 1
// Bowser's), by op (0 ==, 1 !=, 2 <, 3 <=, 4 >, 5 >=).
static s32 mp1_tree_var(u32 data) {
    s32 v = guest_read == MARIO_CASTLE && data >> 20 == 0 ? MRC_BOWSER : 0;
    s32 to = (s16)data;

    switch (data >> 16 & 0xF) {
        case 0:
            return v == to;
        case 1:
            return v != to;
        case 2:
            return v < to;
        case 3:
            return v <= to;
        case 4:
            return v > to;
        default:
            return v >= to;
    }
}

static s32 mp1_tree(u32 rom, u32 tree) {
    GW_PLAYER* me = &GwPlayer[GwSystem.current_player_index];
    u32 data;
    u32 n;
    s32 pass;

    for (;; tree += 12) {
        data = rom_word(rom + (tree + 4 - MP1_BOARD_VRAM));
        n = rom_word(rom + (tree + 8 - MP1_BOARD_VRAM));
        switch (rom_word(rom + (tree - MP1_BOARD_VRAM)) >> 24) {
            case 1:
                pass = me->coin >= (s32)data;
                break;
            case 2:
                pass = star_at(data);
                break;
            case 3:
                pass = steps_in(data);
                break;
            case 4:
                pass = mp1_tree_var(data);
                break;
            case 5:
                pass = data >> mp1_rank(GwSystem.current_player_index) & 1;
                break;
            case 6:
                pass = data == MP1_LUIGI_RED_OPEN && LUIGI_DOORS;
                break;
            case 7: // the turns left, this one among them
                pass = GwSystem.total_turns - GwSystem.current_turn + 1 >= (s32)data;
                break;
            default: // 0, always
                pass = 1;
                break;
        }
        if (!pass) {
            continue;
        }
        if (!(n >> 31)) {
            return mp1_cpu(n >> 16 & 1, n >> 8 & 0xFF, n & 0xFF);
        }
        tree = n - 12;
    }
}

// The current player's way at such a fork, 0 the left path or 1 the right; -1 no computer's, or no such fork. Traced as
// 116: the space, the player, the path.
static s32 mp1_fork_pick(s16 left, s16 right) {
    s32 cur = GwSystem.current_player_index;
    s16 space = MBMasuCurGet();
    s16 path;
    u32 i;

    if (cur >= 4 || !(GwPlayer[cur].stat & 1)) {
        return -1;
    }
    for (i = 0; i < sizeof(mp1_fork) / sizeof(mp1_fork[0]); i++) {
        const Mp1Fork* f = &mp1_fork[i];

        if (f->board == guest_read && f->space == space) {
            path = f->path[mp1_tree(guest.rom + f->overlay, f->tree)];
            combined_board_trace(116, space, cur, path);
            return path == right ? 1 : path == left ? 0 : -1;
        }
    }
    return -1;
}

// ---- A computer player's items on a guest board. MP3's board code decides them (MB1_ComItemDecide) by Chilly Waters'
// trees, which know how near a player is to the Star by the numbers of that board's own spaces. Here the same rules and
// chances by the spaces left to the Star on the guest's board: MP3's "near" is the last 6 before it, its Poison
// Mushroom's the last 4 to 6, its Golden Mushroom's 7 to 25, the same at each of Chilly Waters' Star places. Each
// tree's address, for bowser_bomb.c's MBComTreeExec, which takes the leaf given; answer 0 is to use the item.
#define ITEM_LEAF(easy, normal, hard, super) (((easy) << 0) | ((normal) << 7) | ((hard) << 14) | ((super) << 21))
#define ITEM_NEVER ITEM_LEAF(0, 0, 0, 0)

// The spaces from a player's to the Star, or back from it.
static s32 player_star(s32 p, s32 behind) {
    s16 at = MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx);
    s32 best = FAR;
    s32 d;
    s32 k;

    if (guest_read != ETERNAL_STAR) {
        s16 star = mb1ev_StarMasu[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]];

        return behind ? distance(star, at) : distance(at, star);
    }
    if (!behind) {
        return es_star_distance(at);
    }
    for (k = 0; k < ES_STARS; k++) {
        if (!(ES_WON >> k & 1) && (d = distance(es_star[k], at)) < best) {
            best = d;
        }
    }
    return best;
}

static s32 star_within(s32 p, s32 behind, s32 from, s32 to) {
    s32 d = player_star(p, behind);

    return d >= from && d <= to;
}

static s32 rival_within(s32 from, s32 to) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i != GwSystem.current_player_index && star_within(i, 0, from, to)) {
            return 1;
        }
    }
    return 0;
}

static s32 item_leaf(u32 tree, s32 target) {
    s32 cur = GwSystem.current_player_index;
    s32 coins = GwPlayer[cur].coin;

    switch (tree) {
        case 0x8011EB98: // the Golden Mushroom
            return coins < 20                    ? ITEM_LEAF(30, 0, 0, 0)
                 : star_within(cur, 0, 7, 25)    ? ITEM_LEAF(70, 80, 90, 100)
                                                 : ITEM_NEVER;
        case 0x8011EE38: // the Warp Block
            return star_within(cur, 0, 1, 6) ? ITEM_LEAF(10, 5, 0, 0)
                 : rival_within(1, 6)        ? ITEM_LEAF(60, 70, 80, 90)
                                             : ITEM_LEAF(30, 30, 30, 20);
        case 0x8011F18C: // the Poison Mushroom, and whom to
            return rival_within(4, 6) ? ITEM_LEAF(60, 70, 80, 90) : ITEM_NEVER;
        case 0x8011F0E4:
            return star_within(target, 0, 4, 6) ? ITEM_LEAF(60, 70, 80, 90) : ITEM_NEVER;
        case 0x8011F4EC: // the Reverse Mushroom, on themselves, and on another
        case 0x8011F2F4:
            return coins < 5                  ? ITEM_LEAF(30, 20, 0, 0)
                 : coins < 20                 ? ITEM_LEAF(30, 20, 10, 0)
                 : star_within(cur, 1, 1, 6)  ? ITEM_LEAF(60, 70, 80, 90)
                                              : ITEM_NEVER;
        case 0x8011F600:
            return star_within(target, 0, 1, 6) ? ITEM_LEAF(60, 70, 80, 90) : ITEM_LEAF(30, 20, 0, 0);
        case 0x8011EFA0: // the Magic Lamp
            return star_within(cur, 0, 1, 6) ? ITEM_LEAF(10, 5, 0, 0) : ITEM_LEAF(60, 80, 90, 95);
        case 0x8011F66C: // the Lucky Lamp
            return rival_within(1, 6) ? ITEM_LEAF(60, 70, 80, 90) : ITEM_LEAF(30, 20, 0, 0);
    }
    return -1;
}

// The leaf of one of those trees on a guest board, target the player asked of; -1 any other tree, or no guest board.
// Traced as 117: the tree's low half, the player, the spaces to the Star.
s32 combined_item_leaf(u32 tree, s32 target) {
    s32 leaf = guest_board() != NULL ? item_leaf(tree, target) : -1;

    if (leaf >= 0) {
        combined_board_trace(117, tree & 0xFFFF, GwSystem.current_player_index,
                             player_star(GwSystem.current_player_index, 0));
    }
    return leaf;
}

// ---- The Bowser Bomb's Bowser (mp3-patches/bowser_bomb.c) on MP1's and MP3's boards, which have no Baby Bowser: he comes
// out at one of the board's own Bowser spaces and walks from there. MP2's boards' events know him (the fifth player);
// these boards' don't, so where a space's own event sends a player on, he is given his way here, with no word, toll,
// choice or picture of the event's, and nothing on the board changed by him.

// The space he comes out at: one of the board's Bowser spaces at random, one with nobody on it if there is one. A board
// without any: the first space of its first path. -1 with no path at all.
s16 combined_bowser_start(void) {
    s16 found[2][16];
    s32 count[2] = { 0, 0 };
    s32 link;
    s32 at;
    s32 used;
    s32 p;
    s16 space;

    for (space = 0; space < gTotalSpaces; space++) {
        if (MBMasuGet(space)->space_type != SPACE_BOWSER || !space_place(space, &link, &at)) {
            continue;
        }
        for (used = 0, p = 0; p < 4; p++) {
            used |= MBMasuLinkMasuIdGet(GwPlayer[p].clink, GwPlayer[p].cidx) == space;
        }
        if (count[used] < 16) {
            found[used][count[used]++] = space;
        }
    }
    used = count[0] == 0;
    if (count[used] != 0) {
        return found[used][rand8() % count[used]];
    }
    return place_valid(0, 0) ? MBMasuLinkMasuIdGet(0, 0) : -1;
}

// MP3's own boards' spaces that hold a player up, and the way on from each for him (read from each board's event there):
// the gates a Skeleton Key opens, where he turns back as a player without one; a toll and its way round (Creepy
// Cavern's Whomps); a machine, a pipe or a jump that takes the player elsewhere (WAY_SENT); Waluigi's Island's
// detonators, which never blow up under him, and its arrow, taken at random; and three Star spaces a path ends or begins
// at, whose event only goes on after offering the Star. from is the space he came from, -1 any other. Two rows alike:
// one at random.
#define WAY_ON 1   // on to that place
#define WAY_BACK 2 // on to it, walking back along its path
#define WAY_KEEP 3 // on to it, walking as he was
#define WAY_SENT 4 // put down there

typedef struct {
    u8 board; // GwSystem's current_board_index
    u8 space;
    s16 from;
    s8 link;
    s8 idx;
    u8 how;
} BowserWay;

static const BowserWay bowser_ways[] = {
    { 0, 94, 93, 5, 3, WAY_KEEP },   // Chilly Waters: its Star spaces
    { 0, 77, 88, 1, 13, WAY_KEEP },
    { 1, 125, -1, 4, 0, WAY_SENT },  // Deep Bloober Sea: the machine
    { 1, 125, -1, 6, 0, WAY_SENT },
    { 2, 2, 99, 9, 6, WAY_KEEP },    // Spiny Desert: its Star space
    { 3, 112, -1, 5, 0, WAY_BACK },  // Woody Woods: its gates
    { 3, 105, -1, 14, 1, WAY_BACK },
    { 3, 136, -1, 3, 2, WAY_ON },
    { 3, 107, -1, 12, 2, WAY_ON },
    { 4, 115, -1, 7, 0, WAY_BACK },  // Creepy Cavern: its gates
    { 4, 116, -1, 16, 7, WAY_ON },
    { 4, 135, -1, 13, 0, WAY_BACK },
    { 4, 136, -1, 14, 5, WAY_ON },
    { 4, 142, 2, 4, 0, WAY_ON },     // and its Whomps
    { 4, 142, -1, 3, 3, WAY_BACK },
    { 4, 124, 76, 12, 0, WAY_ON },
    { 4, 124, -1, 15, 3, WAY_BACK },
    { 5, 131, -1, 1, 1, WAY_BACK },  // Waluigi's Island: its gates
    { 5, 137, -1, 1, 5, WAY_ON },
    { 5, 150, -1, 6, 14, WAY_BACK },
    { 5, 130, -1, 6, 5, WAY_ON },
    { 5, 132, -1, 1, 7, WAY_SENT },  // the ways back to the start
    { 5, 134, -1, 1, 7, WAY_SENT },
    { 5, 118, -1, 1, 7, WAY_SENT },
    { 5, 123, 63, 19, 0, WAY_ON },   // the detonators
    { 5, 123, 63, 20, 0, WAY_ON },
    { 5, 123, -1, 17, 0, WAY_BACK },
    { 5, 124, 123, 18, 0, WAY_ON },
    { 5, 125, 123, 18, 0, WAY_ON },
    { 5, 124, -1, 17, 1, WAY_BACK },
    { 5, 125, -1, 17, 1, WAY_BACK },
    { 5, 119, 1, 2, 0, WAY_ON },     // the jump: round its own path again, or put down in the middle
    { 5, 119, 1, 21, 0, WAY_SENT },
    { 5, 119, -1, 2, 12, WAY_BACK },
    { 5, 153, 111, 4, 0, WAY_ON },   // the middle, where three ways begin: out by another than he came
    { 5, 153, 111, 5, 0, WAY_ON },
    { 5, 153, 110, 3, 0, WAY_ON },
    { 5, 153, 110, 5, 0, WAY_ON },
    { 5, 153, 109, 3, 0, WAY_ON },
    { 5, 153, 109, 4, 0, WAY_ON },
    { 5, 153, -1, 3, 0, WAY_ON },
    { 5, 153, -1, 4, 0, WAY_ON },
    { 5, 153, -1, 5, 0, WAY_ON },
};

static s32 bowser_way_mp3(s16 space, s16 from, s32* link, s32* idx) {
    s32 pass;
    s32 n;
    s32 i;
    s32 how = 0;

    for (pass = 0; pass < 2 && how == 0; pass++) {
        for (n = 0, i = 0; i < ARRAY_COUNT(bowser_ways); i++) {
            const BowserWay* w = &bowser_ways[i];

            if (w->board == GwSystem.current_board_index && w->space == space && w->from == (pass == 0 ? from : -1) &&
                (++n == 1 || rand8() % n == 0)) {
                *link = w->link;
                *idx = w->idx;
                how = w->how;
            }
        }
    }
    return how;
}

// Where an MP1 board's own event takes a player from this space at once: a warp's path by its layout and Bowser's back to
// the start (Eternal Star), a cannon's plateau, on one of the spaces a shot lands on (Wario's Battle Canyon), the warp
// pipes' path (Luigi's Engine Room), the top's way down (Mario's Rainbow Castle).
static s32 bowser_send_mp1(s16 space, s32* link, s32* idx) {
    s32 plateau = -1;
    s32 n;
    s32 i;

    *idx = 0;
    switch (guest_read) {
        case ETERNAL_STAR:
            if ((i = es_find(es_warp, ES_WARPS, space)) >= 0) {
                *link = es_warp_to[i][ES_LAYOUT];
                return 1;
            }
            if (space == ES_BOWSER) {
                *link = ES_START_PATH;
                *idx = 1;
                return 1;
            }
            break;
        case WARIO_CANYON:
            for (i = 0; i < 4; i++) {
                if (wbc_cannon_at[i] == space) {
                    plateau = wbc_targets[WBC_SET][i];
                }
            }
            if (space == WBC_BOWSER_AT) {
                plateau = rand8() & 3;
            }
            if (plateau < 0) {
                break;
            }
            *link = wbc_plateau_path[plateau];
            for (n = 0, i = 0; i < D_80105218_shared_board[*link].chainIndicies; i++) {
                if (wbc_landing(plateau, i) && rand8() % ++n == 0) {
                    *idx = i;
                }
            }
            return 1;
        case LUIGI_ENGINE:
            for (i = 0; i < LUIGI_PIPE_COUNT; i++) {
                if (luigi_pipe_at[i] == space && space != LUIGI_PIPE_OUT) { // out of that one a player walks on
                    *link = LUIGI_PIPE_PATH;
                    return 1;
                }
            }
            break;
        case MARIO_CASTLE:
            if (space == MRC_TOP) {
                *link = MRC_DOWN_PATH;
                return 1;
            }
            break;
    }
    return 0;
}

// Where such an event of Luigi's Engine Room, Wario's Battle Canyon or Mario's Rainbow Castle may put a player, for
// next_spaces, up to NEXT_WAYS: a cannon's plateau on any of its landings, Bowser's cannon on any plateau. How many, 0
// no such event.
static s32 sent_next(s16 space, s16* out) {
    s32 from = 0;
    s32 to = 0;
    s32 most = NEXT_WAYS; // of one plateau's
    s32 n = 0;
    s32 link;
    s32 idx;
    s32 i;

    if (guest_read == WARIO_CANYON) {
        for (i = 0; i < 4; i++) {
            if (wbc_cannon_at[i] == space) {
                from = wbc_targets[WBC_SET][i];
                to = from + 1;
            }
        }
        if (space == WBC_BOWSER_AT) {
            to = 4;
            most = NEXT_WAYS / 4;
        }
        for (; from < to; from++) {
            link = wbc_plateau_path[from];
            for (i = 0, idx = 0; i < D_80105218_shared_board[link].chainIndicies && idx < most; i++) {
                if (wbc_landing(from, i)) {
                    out[n++] = MBMasuLinkMasuIdGet(link, i);
                    idx++;
                }
            }
        }
        return n;
    }
    if (guest_read != ETERNAL_STAR && bowser_send_mp1(space, &link, &idx)) { // es_next's there
        out[0] = MBMasuLinkMasuIdGet(link, idx);
        return 1;
    }
    return 0;
}

// His way on from a space he walks on from, having come from another (-1 none): 0 none of its own (on along the path, or
// at its end by the space's event), else a WAY_, to that place. On an MP1 board a fork of its own (a Whomp's, a Thwomp's,
// a roulette's) is one of its ways at random, never one only paying or a key opens while there is another.
s32 combined_bowser_way(s16 space, s16 from, s32* link, s32* idx) {
    GuestPlace ways[FORK_WAYS];
    s32 open;
    s32 n;
    s32 k;
    s32 i;
    s32 how = 0;

    if (guest_board() == NULL) {
        how = bowser_way_mp3(space, from, link, idx);
    } else if (guest_mp1_board()) {
        if (bowser_send_mp1(space, link, idx)) {
            how = WAY_SENT;
        } else if ((n = guest_fork_ways(space, ways)) > 0) {
            for (open = 0, i = 0; i < n; i++) {
                open += !guest_barred_way(ways[i].link);
            }
            k = rand8() % (open != 0 ? open : n);
            for (i = 0; i < n; i++) {
                if ((open == 0 || !guest_barred_way(ways[i].link)) && k-- == 0) {
                    *link = ways[i].link;
                    *idx = ways[i].idx;
                    how = WAY_ON;
                }
            }
        }
    }
    return how != 0 && place_valid(*link, *idx) ? how : 0;
}

// A path that ends with no way on: no event at its last space, no board's own fork there. The game walks such a path
// past its end, to whatever is read there (MP2's leftover memory, here the board's space 0), so a player leaving it is
// put somewhere across the board. Where that last space is partway along another path, the path is that path's start
// over again, and it now goes on along it: a join (MERGE) to the next place on that path, as a board's own joins do.
// Space Land's first path (Start, then 10 and 21 of the road) is one; Western Land's track paths, each ending on the
// first space of the next, are not (their ways on are the board's own), nor is a path ending on another's last space.
static void guest_path_joins(GuestBoard* g) {
    LinkData* l;
    LinkData* o;
    GuestEvent* e;
    GuestPlace ids[FORK_WAYS];
    s16 space;
    s32 c;
    s32 c2;
    s32 i;
    s32 k;

    for (c = 0; c < D_80105212_shared_board; c++) {
        l = &D_80105218_shared_board[c];
        if (l->chainIndicies <= 0) {
            continue;
        }
        space = l->spaces[l->chainIndicies - 1];
        for (k = 0; k < g->events && g->event[k].space != space; k++) {
        }
        if (k < g->events || guest_fork_ways(space, ids) > 0 || g->events >= GUEST_EVENTS) {
            continue;
        }
        for (c2 = 0; c2 < D_80105212_shared_board; c2++) {
            o = &D_80105218_shared_board[c2];
            for (i = 1; c2 != c && i + 1 < o->chainIndicies && o->spaces[i] != space; i++) {
            }
            if (c2 != c && i + 1 < o->chainIndicies) {
                e = &g->event[g->events++];
                e->space = space;
                e->kind = MERGE;
                e->act = 1;
                e->exec = 1;
                e->a = c2;
                e->b = i + 1;
                e->fn = 0;
                combined_board_trace(108, space, c2, i + 1);
                break;
            }
        }
    }
}

// Where a forward walk goes on from a place other than the next on its path: a board's own fork's ways from its space,
// and from the path's last space where its events send a player (a join's place, a gate's or a fork's two paths).
static s32 guest_ways_across(s32 link, s32 idx, GuestPlace* out) {
    LinkData* l = &D_80105218_shared_board[link];
    s16 space = l->spaces[idx];
    GuestEvent* e;
    s32 n = guest_fork_ways(space, out);

    if (idx + 1 < l->chainIndicies) {
        return n;
    }
    if ((e = guest_event(space, MERGE)) != NULL) {
        out[n].link = e->a;
        out[n].idx = e->b;
        return n + 1;
    }
    if ((e = guest_event(space, GATE)) != NULL || (e = guest_event(space, SPLIT)) != NULL) {
        out[n].link = e->a;
        out[n].idx = 0;
        out[n + 1].link = e->b;
        out[n + 1].idx = 0;
        return n + 2;
    }
    return n;
}

// Where a forward walk goes on from a place: those, and the next on its path.
static s32 guest_ways_on(s32 link, s32 idx, GuestPlace* out) {
    s32 n = guest_ways_across(link, idx, out);

    if (idx + 1 < D_80105218_shared_board[link].chainIndicies) {
        out[n].link = link;
        out[n].idx = idx + 1;
        n++;
    }
    return n;
}

static void path_entered(s16* from, s32 link, s32 idx) {
    if (place_valid(link, idx) && link < MAX_PATHS && idx < from[link]) {
        from[link] = idx;
    }
}

// The places a board's own sends put a player down on that no walk may come to, the walk going on from there: Eternal
// Star's warps' paths and Bowser's, Wario's plateaus (the cannons' four, and Bowser's, where the Fly Guy flies one),
// Luigi's pipes' and steam's paths, Rainbow Castle's way down from the top, Bowser Land's warps (57 begins a path).
static void guest_paths_sent(s16* from) {
    s32 link;
    s32 at;
    s32 i;
    s32 k;

    switch (guest_read) {
        case ETERNAL_STAR:
            for (i = 0; i < ES_WARPS; i++) {
                path_entered(from, es_warp_to[i][ES_LAYOUT], 0);
            }
            path_entered(from, ES_START_PATH, 1);
            break;
        case WARIO_CANYON:
            for (i = 0; i < (s32)sizeof(wbc_plateau_path); i++) {
                for (k = 0; k < D_80105218_shared_board[wbc_plateau_path[i]].chainIndicies; k++) {
                    if (wbc_landing(i, k)) {
                        path_entered(from, wbc_plateau_path[i], k);
                    }
                }
            }
            break;
        case LUIGI_ENGINE:
            path_entered(from, LUIGI_PIPE_PATH, 0);
            path_entered(from, LUIGI_STEAM_PATH, 0);
            break;
        case MARIO_CASTLE:
            path_entered(from, MRC_DOWN_PATH, 0);
            break;
        case BOWSER_LAND:
            for (i = 0; i < (s32)(sizeof(bl_warp_to) / sizeof(bl_warp_to[0])); i++) {
                if (space_place(bl_warp_to[i], &link, &at)) {
                    path_entered(from, link, at);
                }
            }
            break;
    }
}

// Where a forward walk first comes onto each path (from[path], its place; past its end where none does): the first
// place on it some place's way across leads to, by path and place, as the walk goes on there, or a board's own send
// puts a player down on (guest_paths_sent). A start's path (a party's
// start, which as MP3's is only left) is come onto past the start, if a join leads into it, or not at all; so is a
// board's list of spaces that no walk goes along (Magma Mountain's two of nearly all its spaces, in no walk's order),
// though it begins on a space a join leads to.
static void guest_paths_entered(s16* from) {
    GuestPlace on[ON_WAYS];
    s32 L;
    s32 i;
    s32 m;

    for (L = 0; L < MAX_PATHS; L++) {
        from[L] = L < D_80105212_shared_board ? D_80105218_shared_board[L].chainIndicies : 0;
    }
    for (L = 0; L < D_80105212_shared_board && L < MAX_PATHS; L++) {
        for (i = 0; i < D_80105218_shared_board[L].chainIndicies; i++) {
            m = guest_ways_across(L, i, on);
            while (m-- > 0) {
                path_entered(from, on[m].link, on[m].idx);
            }
        }
    }
    guest_paths_sent(from);
}

// Traced as 127 at a board's start: each path whose first spaces no walk comes to, how many those are, its length.
static void guest_paths_trace(void) {
    s16 from[MAX_PATHS];
    s32 L;

    guest_paths_entered(from);
    for (L = 0; L < D_80105212_shared_board && L < MAX_PATHS; L++) {
        if (from[L] > 0) {
            combined_board_trace(127, L, from[L], D_80105218_shared_board[L].chainIndicies);
        }
    }
}

// The places a forward walk comes to a place from, but the space back (-1 none), as the head says.
static s32 guest_ways_back(s32 link, s32 idx, s16 back, GuestPlace* out) {
    s16 space = MBMasuLinkMasuIdGet(link, idx);
    s16 from[MAX_PATHS];
    GuestPlace on[ON_WAYS];
    LinkData* l;
    s32 n = 0;
    s32 m;
    s32 L;
    s32 i;

    guest_paths_entered(from);
    for (L = 0; L < D_80105212_shared_board && n < REV_WAYS; L++) {
        l = &D_80105218_shared_board[L];
        for (i = 0; i < l->chainIndicies && n < REV_WAYS; i++) {
            if (l->spaces[i] == back || (L < MAX_PATHS && i < from[L])) {
                continue;
            }
            for (m = 0; m < n && MBMasuLinkMasuIdGet(out[m].link, out[m].idx) != l->spaces[i]; m++) {
            }
            if (m < n) {
                continue;
            }
            if (L != link && guest_barred_way(L)) {
                continue;
            }
            if (guest_read == LUIGI_ENGINE && luigi_shut_between(l->spaces[i], space)) {
                continue;
            }
            if (i + 1 < l->chainIndicies && l->spaces[i + 1] == space) {
                m = 0;
            } else {
                m = guest_ways_across(L, i, on);
                while (m-- > 0) {
                    if (place_valid(on[m].link, on[m].idx) && MBMasuLinkMasuIdGet(on[m].link, on[m].idx) == space &&
                        (on[m].link == link || !guest_barred_way(on[m].link))) {
                        break;
                    }
                }
                if (m < 0) {
                    continue;
                }
            }
            out[n].link = L;
            out[n].idx = i;
            n++;
        }
    }
    return n;
}

// A computer's way of more than two walked backward: the one nearest the Star (on Eternal Star, the nearest of its Stars
// not won yet), by GuestForkRightIsShorter's measure, at its difficulty's chance in CHANCES, else one of the others.
static s32 guest_reverse_cpu(void) {
    s16 star = mb1ev_StarMasu[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]];
    s32 diff = GwPlayer[GwSystem.current_player_index].cpu_difficulty;
    s32 chance = (CHANCES >> (7 * (diff < 3 ? diff : 3))) & 0x7F;
    s32 best = 0;
    s32 best_d = 0;
    s32 d;
    s32 i;

    for (i = 0; i < rev_choices; i++) {
        s16 at = MBMasuLinkMasuIdGet(rev_choice[i].link, rev_choice[i].idx);

        d = guest_read == ETERNAL_STAR ? es_star_distance(at) : distance(at, star);
        if (i == 0 || d < best_d) {
            best = i;
            best_d = d;
        }
    }
    if (rand8() * 100 >> 8 >= chance) {
        best = (best + 1 + rand8() % (rev_choices - 1)) % rev_choices;
    }
    return best;
}

// The ways forward from a fork's space, but the space back and those barred now, added to the n ways already found.
static s32 guest_ways_forward(s16 space, s16 back, GuestPlace* out, s32 n) {
    GuestPlace on[FORK_WAYS];
    GuestEvent* e;
    s32 ways = guest_fork_ways(space, on);
    s16 to;
    s32 i;
    s32 m;

    if (ways == 0 && ((e = guest_event(space, SPLIT)) != NULL || (e = guest_event(space, GATE)) != NULL)) {
        on[0].link = e->a;
        on[1].link = e->b;
        on[0].idx = on[1].idx = 0;
        ways = 2;
    }
    for (i = 0; i < ways && n < REV_CHOICES; i++) {
        if (!place_valid(on[i].link, on[i].idx) || guest_barred_way(on[i].link)) {
            continue;
        }
        to = MBMasuLinkMasuIdGet(on[i].link, on[i].idx);
        for (m = 0; m < n && MBMasuLinkMasuIdGet(out[m].link, out[m].idx) != to; m++) {
        }
        if (to != back && m == n && !(guest_read == LUIGI_ENGINE && luigi_shut_between(space, to))) {
            out[n++] = on[i];
        }
    }
    return n;
}

static void GuestReverseFork(void) {
    s16 arrows[REV_CHOICES + 1];
    s32 best;
    s32 sel;
    s32 i;

    if (rev_choices == 2) {
        guest_choose_way(rev_choice[0].link, rev_choice[0].idx, rev_choice[1].link, rev_choice[1].idx, rev_backward);
    } else {
        for (i = 0; i < rev_choices; i++) {
            arrows[i] = MBMasuLinkMasuIdGet(rev_choice[i].link, rev_choice[i].idx);
        }
        arrows[i] = -1;
        best = MBPlayerComCheck(-1) != 0 ? guest_reverse_cpu() : -1;
        sel = guest_choose_arrows(arrows, rev_choices, best);
        MBMoveNextMasuSet(-1, rev_choice[sel].link, rev_choice[sel].idx);
        if ((rev_backward >> sel) & 1) {
            GwPlayer[GwSystem.current_player_index].rev |= 1;
        } else {
            GwPlayer[GwSystem.current_player_index].rev &= ~1;
        }
    }
    omDelPrcObj(NULL);
}

// Asks the player for one of n ways, those of backward's bits walked backward.
static void guest_reverse_ask(GuestPlace* ways, s32 n, u32 backward) {
    Process* proc = HuPrcCurrentGet();
    s32 i;

    rev_choices = n;
    rev_backward = backward;
    for (i = 0; i < n; i++) {
        rev_choice[i] = ways[i];
    }
    HuPrcChildLink(proc, omAddPrcObj(GuestReverseFork, 0x4800, 0, 0));
    HuPrcChildWait();
}

// A join come to forward under a Reverse Mushroom, its walk turned at a fork or a start: on, asked first, or back along
// another way into it. A fork's own event has asked already.
static void guest_reverse_join(GW_PLAYER* p, s16 space) {
    GuestPlace ways[REV_CHOICES];
    GuestPlace on[REV_CHOICES];
    s16 back;
    s16 next;
    s32 n;
    s32 m;
    s32 i;

    if (!place_valid(p->clink, p->cidx) || !place_valid(p->nlink, p->nidx) || !place_valid(p->blink, p->bidx) ||
        guest_fork_ways(space, ways) > 0 || guest_event(space, SPLIT) != NULL || guest_event(space, GATE) != NULL) {
        return;
    }
    back = MBMasuLinkMasuIdGet(p->blink, p->bidx);
    next = MBMasuLinkMasuIdGet(p->nlink, p->nidx);
    m = guest_ways_back(p->clink, p->cidx, back, ways);
    on[0].link = p->nlink;
    on[0].idx = p->nidx;
    for (n = 1, i = 0; i < m; i++) {
        if (MBMasuLinkMasuIdGet(ways[i].link, ways[i].idx) != next) {
            on[n++] = ways[i];
        }
    }
    if (n == 1) {
        return;
    }
    guest_reverse_ask(on, n, (1 << n) - 2);
    combined_board_trace(107, space, 8 * 16 + n,
                         MBMasuLinkMasuIdGet(p->nlink, p->nidx) + ((p->rev & 1) ? 0 : 1000));
}

// MBMasuEventCall's (mp3-patches/bowser_bomb.c's), after a space's own events: a reversed walk's next space, as the
// head says.
void guest_reverse_walk(s16 space, s16 activation) {
    s32 cur = GwSystem.current_player_index;
    GuestPlace ways[REV_CHOICES];
    GW_PLAYER* p;
    s16 back;
    s16 next;
    s32 first = 0;
    s32 n;
    s32 m;
    s32 i;

    if (cur >= 4 || space < 0 || guest_board() == NULL || !(GwPlayer[cur].rev & 0x81)) {
        return;
    }
    p = &GwPlayer[cur];
    if (!(p->rev & 1)) {
        if (activation == 8) {
            guest_reverse_join(p, space);
        }
        return;
    }
    if (activation == 9) {
        rev_first = 1;
        return;
    }
    if ((activation != 1 && activation != 8) || !place_valid(p->clink, p->cidx)) {
        return;
    }
    if (activation == 8 && rev_first) {
        rev_first = 0;
        first = 1;
        if (place_valid(p->nlink, p->nidx)) {
            next = MBMasuLinkMasuIdGet(p->nlink, p->nidx);
            n = guest_ways_back(p->clink, p->cidx, -1, ways);
            for (i = 0; i < n; i++) {
                if (MBMasuLinkMasuIdGet(ways[i].link, ways[i].idx) == next) {
                    combined_board_trace(107, space, activation * 16 + n, next);
                    return;
                }
            }
        }
    }
    back = place_valid(p->blink, p->bidx) ? MBMasuLinkMasuIdGet(p->blink, p->bidx) : -1;
    n = m = guest_ways_back(p->clink, p->cidx, back, ways);
    if (activation == 8 && !first && n > 0) {
        n = guest_ways_forward(space, back, ways, n);
    }
    if (n >= 2 && activation == 8) {
        guest_reverse_ask(ways, n, (1 << m) - 1);
    } else if (n > 0) {
        MBMoveNextMasuSet(-1, ways[0].link, ways[0].idx);
    } else if (guest_ways_on(p->clink, p->cidx, ways) > 0) {
        MBMoveNextMasuSet(-1, ways[0].link, ways[0].idx);
        if (activation == 8) {
            p->rev &= ~1;
        }
    } else if (back >= 0) {
        MBMoveNextMasuSet(-1, p->blink, p->bidx);
    } else {
        MBMoveNextMasuSet(-1, p->clink, p->cidx);
    }
    // The walk ends here (its last count spent, after the space's own events): the way back left as the walk's back,
    // which MP3's end of a reversed walk swaps with the next, so the next turn's walk goes on forward, not back
    // where this one came from (the start, where it turned).
    if (activation == 1 && mbWalkNum == 0 && guest_ways_on(p->clink, p->cidx, ways) > 0) {
        p->blink = ways[0].link;
        p->bidx = ways[0].idx;
    }
    combined_board_trace(107, space, activation * 16 + n,
                         MBMasuLinkMasuIdGet(p->nlink, p->nidx) + ((p->rev & 1) ? 0 : 1000));
}

// The events that set a forward walk's way on: a join's, a fork's, a gate's and each board's own forks' (those whose
// ways guest_fork_ways gives; Bowser Land's is BlOffice's end, which stands aside there itself).
static void (*const guest_fork_event[])(void) = {
    GuestMerge, GuestFork, GuestGate, PlThwomp, DkWhomp, DkGate, YtiThwomp, PeachLottery, LuigiDoorWay, LuigiFork,
    MagmaRoulette, MagmaCourse, SlFork4, HlWhomp, EsFork,
};

// MBMasuEventCall's, before each of a space's events: whether it stands aside, a forward way's while a player walks
// backward on a guest board (the head above).
s32 guest_reverse_skip(s16 space, s16 activation, void (*fn)(void)) {
    s32 cur = GwSystem.current_player_index;
    u32 i;

    if ((activation != 1 && activation != 8) || cur >= 4 || space < 0 || !(GwPlayer[cur].rev & 1) ||
        guest_board() == NULL) {
        return 0;
    }
    for (i = 0; i < sizeof(guest_fork_event) / sizeof(guest_fork_event[0]); i++) {
        if (fn == guest_fork_event[i]) {
            return 1;
        }
    }
    return 0;
}

// MP3's Bowser Phone. It returns only where its scene was played in place (guest_phone_scene): the turn then goes on from
// before the dice, so what the phone set for the board it leaves is put back.
static void item_koopa_phone(void) {
    s32 mode = mbGameMode;
    s16 wipe = D_800D1380_main;

    MB1Ev_ItemKoopaPhone();
    mbGameMode = mode;
    D_800D1380_main = wipe;
}

// MP3's Warp Block, with the background's banks held, as MP2's (each board's item 2, Space Land's 8010B7C0) holds them
// from the block's hit to the swap's end.
static void item_warp_block(void) {
    combined_banks_hold(1);
    MB1Ev_ItemWarpBlock();
    combined_banks_hold(0);
}

static void item_hooks_set(void) {
    MBItemHookSet(0, &MB1Ev_Teresa);
    MBItemHookSet(1, &MB1Ev_ItemMajinLamp);
    MBItemHookSet(9, &MB1Ev_ItemMajinLampStar);
    MBItemHookSet(2, &item_warp_block);
    MBItemHookSet(3, &MB1Ev_ItemRobBox);
    MBItemHookSet(4, &MB1Ev_KSuitStart);
    MBItemHookSet(5, &MB1Ev_KSuitEnd);
    MBItemHookSet(6, &MB1Ev_ItemKinoko);
    MBItemHookSet(7, &MB1Ev_ItemShake);
    MBItemHookSet(8, &MB1Ev_ItemPhoneMove);
    MBItemHookSet(0xA, &MB1Ev_ItemNKinoko);
    MBItemHookSet(0xB, &MB1Ev_ItemRKinoko);
    MBItemHookSet(0xE, &MB1Ev_ItemShopPhone);
    MBItemHookSet(0xF, &item_koopa_phone);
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
// 1000. MP2's backgrounds look from about four times as far as MP3's (about 9300 for Western Land, 2121 for Chilly Waters),
// and there 2 near far / (far - near), a term of the projection, is past the 32767 a matrix's 16.16 holds: every
// model in that camera (players, spaces, the board's own) drew nowhere. Half the distance for near keeps it in.
static void guest_clip_set(void) {
    f32 d = HuVecDistance(&D_80103420_shared_board, &D_8010342C_shared_board);

    if ((d - 1000.0f) * (d + 1000.0f) / 1000.0f > 30000.0f) {
        func_800E9344_shared_board(d * 0.5f, d + 1000.0f);
    }
}

// MP1's figures every MP1 board's setup makes, each its own model where MP1 puts it: Koopa at the start (model 0x39),
// Bowser at his place (0x3B) and Boo at each Boo place (0x6A, its boos_at spaces), all unturned as MP1 leaves them. Boo is MP1's 0.6 the size, 0.8 on Yoshi's island, and marked on the map as
// MP3's Boo is. Bowser's own boards draw their Bowser with their events (yti_bowser, Wario's cannon, magma_bowser,
// es_bowser), so only DK's, Peach's and Luigi's are here; MP1 leaves his out there under its flag 0xD, which no party
// sets. Rainbow Castle has no Bowser here, Eternal Star no Koopa. Traced (97: Koopa made, Bowser made, Boos made).
#define MP1_KOOPA_MODEL 0x39
#define MP1_BOO_MODEL 0x6A

static void mp1_figures(GuestBoard* g) {
    Object* koopa = NULL;
    Object* bowser = NULL;
    Object* boo;
    s32 boos = 0;
    s32 i;

    if (g->game != GAME_MP1 || guest_read < 0 || guest_read >= 15) {
        return;
    }
    if (mp1_koopa_at[guest_read] >= 0) {
        koopa = guest_model(MP1_KOOPA_MODEL);
        if (koopa != NULL) {
            HuVecCopy3F(&koopa->coords, wl_space(mp1_koopa_at[guest_read]));
        }
    }
    if (mp1_bowser_at[guest_read] >= 0) {
        bowser = guest_model(MP1_BOWSER_MODEL);
        if (bowser != NULL) {
            HuVecCopy3F(&bowser->coords, wl_space(mp1_bowser_at[guest_read]));
        }
    }
    for (i = 0; i < g->boos && i < 2; i++) {
        boo = guest_model(MP1_BOO_MODEL);
        if (boo == NULL) {
            continue;
        }
        boo->flags |= 2;
        boo->scale.x = boo->scale.y = boo->scale.z = guest_read == YOSHI_ISLAND ? 0.8f : 0.6f;
        HuVecCopy3F(&boo->coords, wl_space(g->booMasu[i]));
        func_800D771C_shared_board(0xA, boo, 0, 0);
        boos++;
    }
    combined_board_trace(97, koopa != NULL, bowser != NULL, boos);
}

// ---- The Board view's marks on a guest board (#911). MBMapFullMain draws a picture for each mark of D_80102708, by
// its kind's file in D_801007A0: MP3's own, so a Star was marked with the Millennium Star where Toad has it, and MP3
// marks no Koopa, Bowser, bank, shop or gate, which its boards' pictures show and MP1's and MP2's don't. As the view
// opens (MBBackLoad, before it reads the marks) the kinds are given the guest's own pictures, and the marks MP3 has
// none of are put up, where the guest's setup puts its own; as it closes, both are taken back. The kinds before
// MAP_MARK_PAD are MP3's characters' heads, which nothing marks on a guest board.
enum {
    MAP_MARK_KOOPA,
    MAP_MARK_BOWSER,
    MAP_MARK_SHOP,
    MAP_MARK_BANK,
    MAP_MARK_BABY_BOWSER,
    MAP_MARK_GATE,
    MAP_MARK_BOWSER_BANK,
    MAP_MARK_BOWSER_SHOP,
    MAP_MARK_BOO = 0xA,
    MAP_MARK_STAR = 0xB,
    MAP_MARKS,
    MAP_MARK_FIGURE = -1 // in map_marks_at: no mark, but where the mark of the figure standing there goes
};
extern s32 D_801007A0_shared_board[];

// Each kind's file, MP2's and MP1's; 0, MP3's own.
static const s32 map_mark_files[2][MAP_MARKS] = {
    { 0, 0xA00AC, 0xA00B0, 0xA00B1, 0xA00AD, 0xA00CE, 0xA00CF, 0xA00D0, 0, 0, 0xA00AF, 0xA00B2 },
    { 0xA0107, 0xA0105, 0, 0, 0xA0106, 0, 0, 0, 0, 0, 0xA0108, 0xA0109 },
};

// The guests' marks that never move, and how far from its place each mark is drawn, of the 320 x 240 screen's dots, so
// it clears the path (their overlays' own tables). A place a figure can stand at has the figure's.
typedef struct {
    s8 board;
    s8 kind;
    s16 space;
    s8 x;
    s8 y;
} MapMarkAt;

static const MapMarkAt map_marks_at[] = {
    // Western Land: its banks and shop; its Stars' places, its Boos and its second gate.
    { WESTERN_LAND, MAP_MARK_BANK, 153, 0, -2 }, { WESTERN_LAND, MAP_MARK_BANK, 155, 4, 0 },
    { WESTERN_LAND, MAP_MARK_SHOP, 154, 0, -4 },
    { WESTERN_LAND, MAP_MARK_FIGURE, 147, 3, -4 }, { WESTERN_LAND, MAP_MARK_FIGURE, 158, -2, -2 },
    { WESTERN_LAND, MAP_MARK_FIGURE, 162, 2, -6 }, { WESTERN_LAND, MAP_MARK_FIGURE, 161, 0, -4 },
    { WESTERN_LAND, MAP_MARK_FIGURE, 160, 4, 0 }, { WESTERN_LAND, MAP_MARK_FIGURE, 164, 1, -6 },
    { WESTERN_LAND, MAP_MARK_FIGURE, 157, -2, 0 }, { WESTERN_LAND, MAP_MARK_FIGURE, 159, 2, 0 },
    { WESTERN_LAND, MAP_MARK_FIGURE, 149, 0, -3 },
    { PIRATE_LAND, MAP_MARK_BANK, 95, 4, 0 }, { PIRATE_LAND, MAP_MARK_BANK, 97, 2, -2 },
    { PIRATE_LAND, MAP_MARK_SHOP, 96, -2, -2 },
    { PIRATE_LAND, MAP_MARK_FIGURE, 91, 4, -4 }, { PIRATE_LAND, MAP_MARK_FIGURE, 102, -2, 0 },
    { PIRATE_LAND, MAP_MARK_FIGURE, 106, -2, -2 }, { PIRATE_LAND, MAP_MARK_FIGURE, 107, -2, 0 },
    { PIRATE_LAND, MAP_MARK_FIGURE, 108, -2, -2 }, { PIRATE_LAND, MAP_MARK_FIGURE, 109, 4, -4 },
    { PIRATE_LAND, MAP_MARK_FIGURE, 110, -4, 0 }, { PIRATE_LAND, MAP_MARK_FIGURE, 92, 6, 0 },
    { HORROR_LAND, MAP_MARK_BANK, 125, 0, 0 }, { HORROR_LAND, MAP_MARK_BANK, 124, 4, 0 },
    { HORROR_LAND, MAP_MARK_SHOP, 126, 0, 0 },
    { HORROR_LAND, MAP_MARK_FIGURE, 118, 0, -6 }, { HORROR_LAND, MAP_MARK_FIGURE, 129, 0, -2 },
    { HORROR_LAND, MAP_MARK_FIGURE, 134, 0, 4 }, { HORROR_LAND, MAP_MARK_FIGURE, 136, 0, -4 },
    { HORROR_LAND, MAP_MARK_FIGURE, 137, 0, -6 }, { HORROR_LAND, MAP_MARK_FIGURE, 138, 0, -6 },
    { HORROR_LAND, MAP_MARK_FIGURE, 122, 0, -4 }, { HORROR_LAND, MAP_MARK_FIGURE, 120, 0, 2 }, // the Boo's, day and night
    { SPACE_LAND, MAP_MARK_BANK, 108, 0, 0 }, { SPACE_LAND, MAP_MARK_BANK, 107, 0, 0 },
    { SPACE_LAND, MAP_MARK_SHOP, 111, 0, -2 },
    { SPACE_LAND, MAP_MARK_FIGURE, 106, 6, 4 }, { SPACE_LAND, MAP_MARK_FIGURE, 116, 0, -2 },
    { SPACE_LAND, MAP_MARK_FIGURE, 125, -2, -2 }, { SPACE_LAND, MAP_MARK_FIGURE, 126, 0, -6 },
    { SPACE_LAND, MAP_MARK_FIGURE, 127, -2, 0 }, { SPACE_LAND, MAP_MARK_FIGURE, 128, 0, -6 },
    { SPACE_LAND, MAP_MARK_FIGURE, 129, -2, -2 }, { SPACE_LAND, MAP_MARK_FIGURE, 130, 2, -2 },
    { MYSTERY_LAND, MAP_MARK_BANK, 84, 0, 0 }, { MYSTERY_LAND, MAP_MARK_BANK, 86, -2, 0 },
    { MYSTERY_LAND, MAP_MARK_SHOP, 85, 0, 0 },
    { MYSTERY_LAND, MAP_MARK_FIGURE, 81, -2, -2 }, { MYSTERY_LAND, MAP_MARK_FIGURE, 92, 2, -2 },
    { MYSTERY_LAND, MAP_MARK_FIGURE, 95, -2, 0 }, { MYSTERY_LAND, MAP_MARK_FIGURE, 96, 0, -4 },
    { MYSTERY_LAND, MAP_MARK_FIGURE, 98, 6, -2 }, { MYSTERY_LAND, MAP_MARK_FIGURE, 99, 2, 0 },
    { MYSTERY_LAND, MAP_MARK_FIGURE, 82, 2, -1 },
    // Bowser Land's bank and one of its shops are Bowser's.
    { BOWSER_LAND, MAP_MARK_BOWSER_BANK, 126, 0, -2 }, { BOWSER_LAND, MAP_MARK_BOWSER_BANK, 127, 0, 0 },
    { BOWSER_LAND, MAP_MARK_BOWSER_BANK, 99, 0, 6 },
    { BOWSER_LAND, MAP_MARK_SHOP, 100, 0, 2 }, { BOWSER_LAND, MAP_MARK_BOWSER_SHOP, 101, 0, -2 },
    { BOWSER_LAND, MAP_MARK_FIGURE, 98, 0, -2 }, { BOWSER_LAND, MAP_MARK_FIGURE, 124, 4, -4 },
    { BOWSER_LAND, MAP_MARK_FIGURE, 125, 2, 0 }, { BOWSER_LAND, MAP_MARK_FIGURE, 116, 0, -2 },
    // MP1's: Koopa, Bowser, and the Stars' places.
    { DK_JUNGLE, MAP_MARK_KOOPA, 0x5D, -1, -3 }, { DK_JUNGLE, MAP_MARK_BOWSER, 0x70, -2, 0 },
    { DK_JUNGLE, MAP_MARK_FIGURE, 97, 6, 0 }, { DK_JUNGLE, MAP_MARK_FIGURE, 110, 0, -3 },
    { DK_JUNGLE, MAP_MARK_FIGURE, 109, 0, -8 }, { DK_JUNGLE, MAP_MARK_FIGURE, 114, -3, 0 },
    { DK_JUNGLE, MAP_MARK_FIGURE, 113, -2, 0 }, { DK_JUNGLE, MAP_MARK_FIGURE, 95, -2, 0 },
    { DK_JUNGLE, MAP_MARK_FIGURE, 96, -3, 0 },
    { PEACH_CAKE, MAP_MARK_KOOPA, 0x3A, 0, 0 }, { PEACH_CAKE, MAP_MARK_BOWSER, 0x43, 0, 0 },
    { YOSHI_ISLAND, MAP_MARK_KOOPA, 0x37, 2, 2 }, // Bowser's is where he is (yti_bowser)
    { YOSHI_ISLAND, MAP_MARK_FIGURE, 58, -3, 0 }, { YOSHI_ISLAND, MAP_MARK_FIGURE, 59, 3, 0 },
    { YOSHI_ISLAND, MAP_MARK_FIGURE, 62, 1, 2 }, // its Boo
    { WARIO_CANYON, MAP_MARK_KOOPA, 0x3D, 0, 0 }, { WARIO_CANYON, MAP_MARK_BOWSER, WBC_BOWSER_STAND, 2, 0 },
    { WARIO_CANYON, MAP_MARK_FIGURE, 85, 3, 0 }, // its Boo
    { LUIGI_ENGINE, MAP_MARK_KOOPA, 0x46, 0, 0 }, { LUIGI_ENGINE, MAP_MARK_BOWSER, 0x48, 0, 0 },
    { LUIGI_ENGINE, MAP_MARK_FIGURE, 88, 0, -2 }, { LUIGI_ENGINE, MAP_MARK_FIGURE, 73, -3, -1 },
    { LUIGI_ENGINE, MAP_MARK_FIGURE, 92, 0, -3 }, { LUIGI_ENGINE, MAP_MARK_FIGURE, 89, -3, 0 },
    { LUIGI_ENGINE, MAP_MARK_FIGURE, 91, 0, -3 },
    { MAGMA_MOUNTAIN, MAP_MARK_KOOPA, 0x39, 0, 3 }, { MAGMA_MOUNTAIN, MAP_MARK_BOWSER, MAGMA_VOLCANO, 0, 0 },
    { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 56, 0, -4 }, { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 58, 0, -4 },
    { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 59, 0, -4 }, { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 60, 0, -3 },
    { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 61, -4, 0 }, { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 62, 0, -2 },
    { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 63, 4, 0 }, { MAGMA_MOUNTAIN, MAP_MARK_FIGURE, 68, -1, 0 }, // the last its Boo
    { MARIO_CASTLE, MAP_MARK_KOOPA, 0, 0, 0 }, // Bowser's is Toad's while he has the top
    { ETERNAL_STAR, MAP_MARK_BOWSER, ES_BOWSER_STAND, 0, 0 },
    { ETERNAL_STAR, MAP_MARK_FIGURE, 1, 2, 8 }, { ETERNAL_STAR, MAP_MARK_FIGURE, 9, -2, 2 },
    { ETERNAL_STAR, MAP_MARK_FIGURE, 8, 3, -1 }, { ETERNAL_STAR, MAP_MARK_FIGURE, 7, 5, 0 },
    { ETERNAL_STAR, MAP_MARK_FIGURE, 6, 7, 0 }, { ETERNAL_STAR, MAP_MARK_FIGURE, 5, 0, -5 },
    { ETERNAL_STAR, MAP_MARK_FIGURE, 4, 4, -5 },
};

// The glow over a Star's mark: one picture in both games, a sharper star than MP3's.
static const s32 map_glow_files[2] = { 0xA00CD, 0xA0124 };

static s32 map_marks_on;
static s32 map_marks_from;             // the marks before the guest's, MP3's code's
static s32 map_files_host[MAP_MARKS]; // MP3's own files

static void map_mark_object(s32 kind, Object* o) {
    if (o != NULL && D_80102704_shared_board < ARRAY_COUNT(D_80102708_shared_board)) {
        func_800D771C_shared_board(kind, o, 0, 0);
    }
}

// Each figure's mark as far from it as the guest's is. By where it stands now: Yoshi's Toad and Bowser trade islands
// and Horror Land's Boos move at night, their marks with them.
static void map_marks_place(void) {
    MapMark* m;
    Vec* at;
    s32 i;
    s32 k;

    for (k = 0; k < D_80102704_shared_board && k < ARRAY_COUNT(D_80102708_shared_board); k++) {
        m = &D_80102708_shared_board[k];
        if (m->kind < 0 || m->obj == NULL) {
            continue;
        }
        for (i = 0; i < ARRAY_COUNT(map_marks_at); i++) {
            if (map_marks_at[i].board != guest_read || map_marks_at[i].kind != MAP_MARK_FIGURE) {
                continue;
            }
            at = wl_space(map_marks_at[i].space);
            if (m->obj->coords.x == at->x && m->obj->coords.z == at->z) {
                m->unkC = map_marks_at[i].x;
                m->unkE = map_marks_at[i].y;
                break;
            }
        }
    }
}

static void map_marks_trace(void) {
    f32 pos2d[2];
    MapMark* m;
    s32 k;

    for (k = 0; k < D_80102704_shared_board && k < ARRAY_COUNT(D_80102708_shared_board); k++) {
        m = &D_80102708_shared_board[k];
        if (m->kind >= 0) {
            MBCamera3Dto2D(m->obj != NULL ? &m->obj->coords : &m->unk10, pos2d);
            combined_board_trace(136, m->kind, (s32)pos2d[0] + m->unkC, (s32)pos2d[1] + m->unkE);
        }
    }
}

// Rainbow Castle's top has Toad's mark or Bowser's, by who is there: the one mark, its kind changed.
static void map_mark_castle(s32 from, s32 to) {
    s32 k;

    for (k = 0; k < D_80102704_shared_board && k < ARRAY_COUNT(D_80102708_shared_board); k++) {
        if (D_80102708_shared_board[k].kind == from && D_80102708_shared_board[k].obj == D_8011FA70_ChillyWaters) {
            D_80102708_shared_board[k].kind = to;
        }
    }
}

static void guest_map_marks(s32 on) {
    GuestBoard* g = guest_board();
    const s32* files;
    s32 i;

    if (map_marks_on) {
        map_marks_on = 0;
        map_glow_guest = 0;
        for (i = 0; i < MAP_MARKS; i++) {
            D_801007A0_shared_board[i] = map_files_host[i];
        }
        if (D_80102704_shared_board > map_marks_from) { // not where the board has been left, its marks gone
            for (i = map_marks_from; i < D_80102704_shared_board && i < ARRAY_COUNT(D_80102708_shared_board); i++) {
                D_80102708_shared_board[i].kind = -1;
            }
            D_80102704_shared_board = map_marks_from;
        }
        if (guest_read == MARIO_CASTLE) {
            map_mark_castle(MAP_MARK_BOWSER, MAP_MARK_STAR);
        }
    }
    if (!on || g == NULL) {
        return;
    }
    map_marks_on = 1;
    map_marks_from = D_80102704_shared_board;
    files = map_mark_files[g->game == GAME_MP1];
    map_glow_guest = map_glow_files[g->game == GAME_MP1] | GUEST_DATA;
    for (i = 0; i < MAP_MARKS; i++) {
        map_files_host[i] = D_801007A0_shared_board[i];
        if (files[i] != 0) {
            D_801007A0_shared_board[i] = files[i] | GUEST_DATA;
        }
    }
    if (guest_read == ETERNAL_STAR) { // its Stars are Baby Bowsers'
        D_801007A0_shared_board[MAP_MARK_STAR] = files[MAP_MARK_BABY_BOWSER] | GUEST_DATA;
    }
    if (g->mp2Fs != 0) { // the item shop of an MP1 board's option as MP2 marks one; without MP2, MP3's Toad's head
        D_801007A0_shared_board[MAP_MARK_PAD] = map_mark_files[0][MAP_MARK_SHOP] | GUEST_DATA | COSTUME_DATA;
    }
    for (i = 0; i < ARRAY_COUNT(map_marks_at) && D_80102704_shared_board < ARRAY_COUNT(D_80102708_shared_board); i++) {
        if (map_marks_at[i].board == guest_read && map_marks_at[i].kind != MAP_MARK_FIGURE) {
            func_800D7790_shared_board(map_marks_at[i].kind, wl_space(map_marks_at[i].space), map_marks_at[i].x,
                                       map_marks_at[i].y);
        }
    }
    if (guest_mp2_board()) {
        // MP2 marks Baby Bowser without a Star's flash. While the fake Toad stands at his place there is none of him:
        // the fake has a Star's mark there (MB1_StarGuideCreate), as on MP2's map.
        map_mark_object(MAP_MARK_BABY_BOWSER, baby_bowser);
        map_mark_object(MAP_MARK_GATE, guest_gate[0]);
        map_mark_object(MAP_MARK_GATE, guest_gate[1]);
    }
    if (guest_read == YOSHI_ISLAND) {
        map_mark_object(MAP_MARK_BOWSER, yti_bowser);
    }
    if (guest_read == MARIO_CASTLE && MRC_BOWSER) {
        map_mark_castle(MAP_MARK_STAR, MAP_MARK_BOWSER);
    }
    map_marks_place();
    map_marks_trace();
}

// ---- An MP2 board's background animations (issue 211): MP2 animates a board's picture by banks, other pictures of
// some of its tiles (the windmill, the sea, the lights...), the board's pack of them loaded at its start (its
// 80053AA0, from the table at 0x16EC470 of its ROM) and a process (its 800539A8) going to the next one every 16
// frames the camera has not moved, back to the picture's own after the last. MP3's background (MBBackCreate's) still
// has the banks MP2's had (D_8010345C and on), but nothing in MP3 sets one; lib/mario-party-3-recomp reads a bank's
// tile from its bytes. Each animated board's pack, and the picture it is for: Horror Land's is its night's alone, its
// day has none, as in MP2; Mystery Land has none. MP2 stops them for some of its events (its 80053F7C, back with its
// 80053F54), and combined_banks_hold does for the same: a Star's Toad or Baby Bowser passed (GuestStar), the Warp
// Block (item_warp_block), two players' duel (board_scale.c's MBKettouExec), Space Land's beam and Bowser
// Land's parade title (and Mystery Land's UFO flight, which has none to stop). Its map view holds them too; here the
// Board view draws another picture, which has none, and the board's comes back on the bank it was at (GuestBankMain).
// Its last hold, as a round's minigame starts, ends with the board's scene. Its hidden blocks and its shaking screen
// do not hold them.
#define MP2_BANKS 0x16EC470 // MP2's packs of banks in its ROM: their count, then each one's offset from here
#define GUEST_BANKS_MAX 4
#define GUEST_BANK_TILES_MAX 64
#define GUEST_BANK_WAIT 16

static s32 guest_bank_holds; // events stopping them now (MP2's 800CC224 cleared)

typedef struct {
    s32 count; // its tiles, plus one
    s32* ids;  // each one's number on the map (as MP3's tile streamer numbers them)
    u32* rom;  // where each one's bytes start, its number first; one more, where the last one ends
} GuestTileBank;     // MP3's (lib/mario-party-3-recomp's patches/background.c's TileBank)

extern s32 D_8010345C_shared_board;   // the bank drawn, 0 for the picture's own tiles
extern s32 D_80103460_shared_board;   // its place in D_80103464, one less
extern void* D_80103464_shared_board; // the banks
extern s32 D_80105990_shared_board;   // the background MBBackCreate loaded last
extern u32* D_80101244_shared_board;  // its files' offsets, NULL with none loaded
extern s16 D_80102DC2_shared_board;   // the camera's place on it
extern s16 D_80102DC4_shared_board;

static const struct {
    s16 board;
    s16 bg; // guest_bg's
    s16 pack;
} guest_bank_packs[] = {
    { WESTERN_LAND, 2, 0 }, { PIRATE_LAND, 10, 1 }, { HORROR_LAND, HL_BG_NIGHT, 2 }, { SPACE_LAND, 24, 3 },
    { BOWSER_LAND, 37, 4 },
};

static GuestTileBank guest_banks[GUEST_BANKS_MAX];
static s32 guest_bank_ids[GUEST_BANK_TILES_MAX];
static u32 guest_bank_rom[GUEST_BANK_TILES_MAX];
static s32 guest_bank_count; // the banks loaded
static s32 guest_bank_bg = -1; // the picture they are for

// The bank drawn: 0, the picture's own tiles, or 1 to guest_bank_count.
static void guest_bank_show(s32 bank) {
    D_8010345C_shared_board = bank;
    D_80103460_shared_board = bank > 0 ? bank - 1 : 0;
}

static void guest_bank_off(void) {
    guest_bank_show(0);
}

// The guest's pack of banks, if it has one: their count.
static s32 guest_bank_load(GuestBoard* g) {
    u32 at;
    s32 used = 0;
    s32 frames;
    s32 f;
    s32 i;

    guest_bank_count = 0;
    guest_bank_bg = -1;
    if (g->game != GAME_MP2) {
        return 0;
    }
    for (i = 0; i < ARRAY_COUNT(guest_bank_packs); i++) {
        if (guest_bank_packs[i].board == guest_read) {
            break;
        }
    }
    if (i == ARRAY_COUNT(guest_bank_packs)) {
        return 0;
    }
    guest_bank_bg = guest_bank_packs[i].bg;
    at = g->rom + MP2_BANKS + rom_word(g->rom + MP2_BANKS + 4 + guest_bank_packs[i].pack * 4);
    frames = (s32)rom_word(at);
    for (f = 0; f < frames && f < GUEST_BANKS_MAX; f++) {
        u32 frame = at + rom_word(at + 4 + f * 4);
        s32 count = (s32)rom_word(frame);

        if (count < 2 || used + count > GUEST_BANK_TILES_MAX) {
            break;
        }
        for (i = 0; i < count; i++) {
            guest_bank_rom[used + i] = frame + rom_word(frame + 4 + i * 4);
        }
        for (i = 0; i < count - 1; i++) {
            guest_bank_ids[used + i] = (s32)rom_word(guest_bank_rom[used + i]);
        }
        guest_banks[f].count = count;
        guest_banks[f].ids = &guest_bank_ids[used];
        guest_banks[f].rom = &guest_bank_rom[used];
        used += count;
        guest_bank_count = f + 1;
    }
    return guest_bank_count;
}

// Whether the banks are for the background drawn now: the board's own picture, of the time they are for.
static s32 guest_bank_on(void) {
    GuestBoard* g = guest_board();

    return g != NULL && guest_bank_count > 0 && D_80101244_shared_board != NULL &&
           D_80105990_shared_board == HOST_BG && guest_bg(g) == guest_bank_bg;
}

// MP2's 800539A8: the next bank every 16 frames the camera stays where it was and no event holds them, back to the
// picture's own after the last; the picture's own while another background is drawn, and once the board's scene ends.
// The Board view's picture (HOST_MAP_BG) has none, but MP2's map view holds them (its 80067C6C), so the board's comes
// back on the bank it was at, as many frames from the next.
static void GuestBankMain(void) {
    s16 x = D_80102DC2_shared_board;
    s16 y = D_80102DC4_shared_board;
    s32 wait = GUEST_BANK_WAIT;
    s32 bank = 0;

    omPrcSetDestructor(0, guest_bank_off);
    D_80103464_shared_board = guest_banks;
    guest_bank_off();
    while (1) {
        HuPrcVSleep();
        if (!guest_bank_on()) {
            if (D_8010345C_shared_board != 0) {
                guest_bank_off();
            }
            if (D_80105990_shared_board != HOST_MAP_BG) {
                bank = 0;
                wait = GUEST_BANK_WAIT;
            }
        } else if (D_8010345C_shared_board != bank) { // back from the Board view
            D_80103464_shared_board = guest_banks;
            guest_bank_show(bank);
            combined_board_trace(112, bank, guest_bank_holds, 1);
        } else if (x == D_80102DC2_shared_board && y == D_80102DC4_shared_board && guest_bank_holds == 0 &&
                   --wait == 0) {
            wait = GUEST_BANK_WAIT;
            bank = bank >= guest_bank_count ? 0 : bank + 1;
            D_80103464_shared_board = guest_banks;
            guest_bank_show(bank);
            combined_board_trace(112, bank, guest_bank_holds, 0);
        }
        x = D_80102DC2_shared_board;
        y = D_80102DC4_shared_board;
    }
}

// An event stopping the banks where they are (1), and letting them go on (0), as MP2's 80053F7C and 80053F54: the
// bank drawn stays, as do the frames to the next one.
void combined_banks_hold(s32 hold) {
    if (hold) {
        guest_bank_holds++;
    } else if (guest_bank_holds > 0) {
        guest_bank_holds--;
    }
    combined_board_trace(113, hold, guest_bank_holds, 0);
}

static void guest_banks_start(GuestBoard* g) {
    guest_bank_holds = 0;
    guest_bank_off();
    if (guest_bank_load(g) > 0) {
        // Going on in the map view too, as MP2's does (it sets the same bit on its process).
        omPrcSetStatBit(omAddPrcObj(GuestBankMain, 0x1001, 0, 0), 0x80);
    }
}

// Which way each arrow space (type 13) points: at its landmark, as MP2's board setups turn them (its 80054268, at the
// same half turn past the way there) and as Chilly Waters' does here (MB1_ObjectSetup), in their spaces' order. An
// arrow given no turn points straight up. Western Land has no arrows.
static const s16 guest_arrows[][3] = { // the board, the arrow's space, the space it points at
    { PIRATE_LAND, 0x73, 0x60 },
    { SPACE_LAND, 0x02, 0x6F }, { SPACE_LAND, 0x03, 0x6E }, { SPACE_LAND, 0x07, 0x6D },
    { MYSTERY_LAND, 0x69, 0x53 }, { MYSTERY_LAND, 0x6A, 0x55 }, { MYSTERY_LAND, 0x6F, 0x57 },
    { HORROR_LAND, 0x0B, 0x7E }, { HORROR_LAND, 0x0E, 0x7F },
    { BOWSER_LAND, 0x83, 0x65 }, { BOWSER_LAND, 0x8C, 0x64 },
};

static void guest_arrows_set(void) {
    Vec dir;
    u32 i;

    for (i = 0; i < ARRAY_COUNT(guest_arrows); i++) {
        if (guest_arrows[i][0] == guest_read) {
            MBVecDirGet(&MBMasuGet(guest_arrows[i][1])->coords, &MBMasuGet(guest_arrows[i][2])->coords, &dir);
            MBMasuArrowAngleAdd(MBVecAngleGet(&dir) + 180.0f);
            combined_board_trace(114, guest_arrows[i][1], MBMasuGet(guest_arrows[i][1])->space_type,
                (s32)MBVecAngleGet(&dir));
        }
    }
}

// The Star places of an MP1 board whose Star travels (DK's, Wario's, Luigi's and Magma Mountain, whose code for it is one
// and the same, DK's 0x2418D0): blue where the Star hasn't been, Chance Time where it has, and all but the Star's own
// Chance Time once it has been round them all (the board's flag 4). The Star's own is MB1Ev_StarMasuInit's. Told from
// the party's own order of places, which a saved party keeps.
static void mp1_star_places_set(GuestBoard* g) {
    s32 i;

    if (!mp1_star_travels(g)) {
        return;
    }
    for (i = 0; i < g->stars; i++) {
        s16 space = mb1ev_StarMasu[GwSystem.star_spawn_indices[i]];
        s32 been = i < GwSystem.current_star_spawn || GWBoardFlagCheck(4) != 0;

        if (i == GwSystem.current_star_spawn) {
            continue;
        }
        MBMasuTypeSet(space, been ? 4 : 1);
        guest_marks[space] = been ? MP1_CHANCE : 0;
    }
}

// A party can be left from the pause menu in the middle of an event. The board's models go with it, but the event never
// comes to its end, where it lets go of those it made as it ran: the next party's first such event then killed them a
// second time, a crash (the sparkles of Mystery Land's warp). So a board starts with none. Those a board's setup or
// the event's start makes anew aren't here.
static void event_models_forget(void) {
    s32 i;

    for (i = 0; i < WL_PUFFS; i++) {
        wl_puff[i] = NULL;
    }
    for (i = 0; i < WBC_SMOKES; i++) {
        wbc_smoke[i] = NULL;
    }
    wbc_in = NULL;
    for (i = 0; i < ML_SPARKLES; i++) {
        ml_sparkle[i] = NULL;
    }
}

static void guest_object_setup(GuestBoard* g) {
    s32 last = g->stars - 1;
    s32 i;

    borrowed_count = 0; // a board left in the middle of an event
    event_models_forget();
    omInitObjMan(0xA0, 0x28);
    HmfLightColorSet(1, 0xFF, 0xFF, 0xFF);
    HmfLightColorSet(2, 0xC8, 0xC8, 0xC8);
    MBObjectSetup(HOST_BG, 0x23A, 5, 0);
    guest_arrows_set();
    guest_clip_set();
    guest_banks_start(g);
    guest_blocks_set(g);
    if (g->options & TEST_BONUS) {
        _SetFlag(0x1B); // MP3's Bonus, which the party's start reads into the board's flag 0xF
        GWBoardFlagSet(0xF);
    }
    combined_items_setup();
    item_hooks_set();
    if (g->game == GAME_MP1 && g->boos > 0) {
        MBItemHookSet(0, GuestMp1BooBell); // the Boo Bell: MP1's own Boo
    } else if (!guest_mp3_boo(g)) {
        MBItemHookSet(0, (void (*)())MBItemNullExec); // the Boo Bell: no Boo here
    }

    // The guest's stars and their Toads in Chilly Waters' tables, the places past its last its last's.
    for (i = 0; i < STAR_POSITIONS_TOTAL; i++) {
        mb1ev_StarMasu[i] = g->starMasu[i < g->stars ? i : last];
        mb1ev_StarGuideMasu[i] = g->toadMasu[i < g->stars ? i : last];
        D_8011D37C_ChillyWaters[i] = mb1ev_StarGuideMasu[i];
        D_8011D334_ChillyWaters[i][0] = 0;
        D_8011D334_ChillyWaters[i][1] = 0;
    }
    if (guest_mp3_boo(g)) {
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
    if (guest_read == YOSHI_ISLAND) {
        yti_star_set(); // its star at its island's place, not where MP3's shuffle put it
    }
    test_star(g);
    for (i = 0; i < g->stars; i++) { // now that the Star's place, and so Baby Bowser's, is known
        star_place_clear(i);
    }
    mp1_star_places_set(g);
    MB1Ev_StarMasuInit();
    MB1_StarGuideCreateAll();
    if (guest_mp3_boo(g)) {
        MB1_TeresaGuideCreateAll();
        guest_boo2_create(g);
    }
    if (g->banks > 0) {
        MB1_BankCoinCreateAll();
    }
    guest_happening = NULL;
    mp1_bowser = NULL;
    if (guest_read == WESTERN_LAND) {
        western_land_setup(g);
    }
    if (guest_read == DK_JUNGLE) {
        dk_setup(g);
    }
    if (guest_read == YOSHI_ISLAND) {
        yoshi_island_setup(g);
    }
    if (guest_read == PEACH_CAKE) {
        peach_setup(g);
    }
    if (guest_read == WARIO_CANYON) {
        wario_setup(g);
    }
    if (guest_read == LUIGI_ENGINE) {
        luigi_setup(g);
    }
    if (guest_read == MAGMA_MOUNTAIN) {
        magma_setup(g);
    }
    if (guest_read == PIRATE_LAND) {
        pirate_land_setup(g);
    }
    if (guest_read == SPACE_LAND) {
        space_land_setup(g);
    }
    if (guest_read == MYSTERY_LAND) {
        mystery_land_setup(g);
    }
    if (guest_read == HORROR_LAND) {
        horror_land_setup(g);
    }
    if (guest_read == MARIO_CASTLE) {
        mario_castle_setup(g);
    }
    if (guest_read == ETERNAL_STAR) {
        es_setup(g);
    }
    if (guest_read == BOWSER_LAND) {
        bowser_land_setup(g);
    }
    guest_paths_trace();
    guest_gates_make();
    mp1_figures(g);
    mp1_shop_pads(g);
    test_happen(g);
    test_start(g);
    func_800EBDAC_shared_board();
    guest_path_joins(g);
    guest_events_add(g);
    guest_paths_entered(walk_from);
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

    combined_board_trace(99, song, HuAudSeqPlay(song), 0); // the song and its play (-1: not in the driver's bank)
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

// ---- The Star's show (MB1Ev_StarMapView: the party's first Star, after its opening, and each next one, after a Star is
// bought). MP3's guide Toad (MBGuideCreate's model 0x3B, his faces) says MP3's lines, the camera goes to the Star's
// place, the Star (on a guest board, its Toad: MB1Ev_StarGuideIn) appears there, and he says a line of his faces'.
// On an MP2 board the show is MP2's own (its boards' func_80102FFC, the same on all six), by the board's own guide:
// MP2's MBGuideCreate (0x80050304) makes him from its table at 0x800CC0E0 (the board's model, at 1.43), its show's
// motion list at 0x800CC6A8, turned by its angle at 0x800CC6C4 (mp2_guides). Three pages of one message: the party's
// first Star's, the next one's, or the one with the fake Toad out; the guide's voice as he starts. The first page, then
// the camera to the Star's place, his motion, the Star's Toad; the second page; then the camera to the other place and
// the third, his motion quicker (MP2's 0x80029FE4, the model's 0x44) and his face the second one. The other place is
// the fake Toad's, with him out (the camera then taking the two in a random order, as MP2's, the line not telling which
// is which), or Baby Bowser's (where he takes coins). Bowser Land's guide is Baby Bowser, his own messages and voice,
// no faces (issue 186); the other five's is Toad in the board's own dress, MP2's faces 0x80039 then 0x8003A.
// On an MP1 board it is MP1's own (mp1_star_show below), by MP1's Toad. Both play their own game's song (starSong).
typedef struct {
    s16 board;             // guest_read
    u32 data;              // his model's data
    u32 motion;            // his motion as he starts and at each place (MP2's MotionSet(guide, 0, 2))
    f32 angle;             // MP2's 0x800CC6C4: his body's, his head turned back by it (mp2_guide_head)
    u32 face[2];           // his faces, the first as the show starts, the second for the third page (0: none)
    f32 speed;             // his motion's speed for the third page (MP2's 0x801119AC by board)
    s16 voice;             // as he starts
    s16 first, next, fake; // the messages
} Mp2Guide;

static const Mp2Guide mp2_guides[] = {
    { WESTERN_LAND, 0x8000E, 0x80010, 0.0f, { 0x80039, 0x8003A }, 5.0f, 0x11E, 0x6AF, 0x6B0, 0x6B1 },
    { PIRATE_LAND, 0x80016, 0x80019, 30.0f, { 0x80039, 0x8003A }, 5.0f, 0x11E, 0x6AF, 0x6B0, 0x6B1 },
    { HORROR_LAND, 0x80028, 0x80029, 30.0f, { 0x80039, 0x8003A }, 2.0f, 0x11E, 0x6AF, 0x6B0, 0x6B1 },
    { SPACE_LAND, 0x8001C, 0x8001C, 0.0f, { 0x80039, 0x8003A }, 2.0f, 0x11E, 0x6AF, 0x6B0, 0x6B1 },
    { MYSTERY_LAND, 0x80023, 0x80024, 0.0f, { 0x80039, 0x8003A }, 3.0f, 0x11E, 0x6AF, 0x6B0, 0x6B1 },
    { BOWSER_LAND, 0x800B0, 0x800B2, 0.0f, { 0, 0 }, 2.0f, 0x363, 0x6B2, 0x6B3, 0x6B4 },
};
#define MP2_GUIDE_SIZE 1.43f // MP2's MBGuideCreate's scale (its 0x800B3160 call)

// The face's slot and texture: MP2's MBGuideFaceCreate(guide, 2, 8, face), its name 0x800C9D64[2 * 13 + 8].
#define MP2_FACE_KIND 2
#define MP2_FACE_WHO 8
static char mp2_face_name[] = "c160n_0_DEF";
static char mp2_head_name[] = "c100_1-atama"; // the guide Toad's head

extern s32 D_8011D2D0_ChillyWaters[]; // the guide Toad's faces
extern s32 D_8011D2EC_ChillyWaters[]; // their lines
void func_80106544_ChillyWaters(UnkMBGuideData* guide);
extern u8 D_800D20B8_main[]; // the faces' texture animations by slot (kind + who * 3), as MP3's func_80017790_main
extern u8 D_800D5570_main[]; // their sources
extern u8* D_800D1714_main;  // the texture animations' records, 12 bytes each, the texture's bank first
s16 func_800329B4_main(void* data);
void func_80032FC0_main(s16 anim, s32 a1, s32 a2);
void func_8002FD8C_main(s16 model, s16 motion, char* part, s16 kind, s16 axis); // a part's track in a motion off
f32* func_8001D33C_main(s16 model, char* part); // the part's record, -1 if none

static s16 mp2_guide_motion = -1;        // his motion, let go after the show (with him)
static char mp2_star_text[256 + 8] __attribute__((aligned(8))); // with room for mp1_star_say's 0x0B
static char mp2_star_page[256] __attribute__((aligned(8)));

static const Mp2Guide* mp2_guide(void) {
    u32 i;

    if (!guest_mp2_board()) {
        return NULL;
    }
    for (i = 0; i < ARRAY_COUNT(mp2_guides); i++) {
        if (mp2_guides[i].board == guest_read) {
            return &mp2_guides[i];
        }
    }
    return NULL;
}

// Page n (from 0) of mp2_star_text, its 0x0B to its 0xFF, as a text of its own for the guide's window.
static s32 mp2_star_page_text(s32 n) {
    const u8* p = (const u8*)mp2_star_text;
    s32 i = 0;

    while (n > 0 && *p != 0) {
        if (*p++ == 0xFF) {
            n--;
        }
    }
    while (*p != 0 && i < (s32)sizeof(mp2_star_page) - 1) {
        mp2_star_page[i++] = *p;
        if (*p++ == 0xFF) {
            break;
        }
    }
    if (i == 0) {
        mp2_star_page[i++] = 0x0B;
    }
    mp2_star_page[i] = 0;
    return (s32)mp2_star_page;
}

// The guide's face from the guest's file: MBGuideFaceCreate (first) or MBGuideFaceSet, as MP3's func_80017790_main
// and func_80017AD8_main make it from MP3's files (DataRead reads MP3's only), on MP2's face texture. MP3's guide keeps
// it as MP3's does (work[0] the texture's bank, work[1] and [2] its slot), so MBGuideKill lets it go as MP3's.
static void mp2_guide_face(Object* o, u32 file, s32 first) {
    GuestBoard* g = guest_board();
    s16 model = o->omObj1->model[0];
    s32 slot = MP2_FACE_WHO * 3 + MP2_FACE_KIND;
    void* data;
    s16 anim;

    if (file == 0 || (data = guest_file(g->fs, (file >> 16) & 0x3FFF, file & 0xFFFF)) == NULL) {
        return;
    }
    if (first) {
        if (D_800D20B8_main[slot] != 0xFF) {
            func_80033354_main(D_800D20B8_main[slot]);
            func_80033354_main(D_800D5570_main[slot]);
        }
        anim = HmfAnimCreate(HmfModelData[model].hmf, data, 0, mp2_face_name);
        D_800D5570_main[slot] = anim;
        func_80032FC0_main(anim, 1, 1);
        DataClose(data);
        o->omObj1->work[0] = (u8)*(u16*)(D_800D1714_main + anim * 12);
        D_800D20B8_main[slot] = func_80032694_main(HmfModelData[model].hmf, anim & 0xFFFF, 0, mp2_face_name);
        func_8001C448_main(model);
        o->omObj1->work[1] = MP2_FACE_KIND;
        o->omObj1->work[2] = MP2_FACE_WHO;
    } else {
        func_800333B0_main(o->omObj1->work[0]);
        o->omObj1->work[0] = (u8)func_800329B4_main(data);
        DataClose(data);
        func_80017954_main(model, o->omObj1->work[1], o->omObj1->work[2], o->omObj1->work[0]);
    }
}

// The guest's model o in the guide Toad's place, in his camera (MBGuideCreate's: camera 1), at its game's size
// and turned to its angle. He stands upright, as MP1 and MP2 have him: only MP3 leans its guide 15 degrees to the camera.
static void guest_guide_put(UnkMBGuideData* guide, Object* o, f32 size, f32 angle) {
    f32* mtx;
    s16 model;
    s32 i;

    MBModelKill(guide->obj);
    guide->obj = o;
    o->flags |= 1;
    model = o->omObj1->model[0];
    func_8001C8A8_main(model, 2);
    mtx = HmfModelData[model].mtx;
    for (i = 0; i < 16; i++) {
        mtx[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
    HuVecCopyXYZ(&o->scale, size, size, size);
    guest_face(o, angle);
}

// Pirate and Horror Land's Toad stands turned 30 degrees with his head turned back to the player (MP2's 0x8005B338, on
// those two boards only): the motion he is in no longer turns his head, which is set to look along the camera. Called as
// MP2 calls it, as he is made and after each motion, so that every motion he takes leaves the head alone. Without it he
// looks past the player, all of him turned (issue 573).
static void mp2_guide_head(UnkMBGuideData* guide, const Mp2Guide* m) {
    s16 model = guide->obj->omObj1->model[0];
    f32* head;

    if (m->angle == 0.0f) {
        return;
    }
    func_8002FD8C_main(model, HmfModelData[model].unk02, mp2_head_name, 0x4C, 0x45); // its turns about x and y
    func_8002FD8C_main(model, HmfModelData[model].unk02, mp2_head_name, 0x4C, 0x46);
    head = func_8001D33C_main(model, mp2_head_name);
    if ((s32)head != -1) {
        head[4] = 0.0f; // the part's own x and y
        head[5] = -m->angle;
    }
}

// An MP2 board's guide, with his first face.
static void mp2_guide_make(UnkMBGuideData* guide, const Mp2Guide* m) {
    Object* o = MBModelFileCreate(GUEST_DATA | m->data, -1, 1.0f, 0.0f, NULL);

    if (o != NULL) {
        guest_guide_put(guide, o, MP2_GUIDE_SIZE, m->angle);
        mp2_guide_head(guide, m);
        mp2_guide_face(o, m->face[0], 1);
    }
}

// A page in the guide's window, as MP3's guide says his lines: it opens, he talks, the player (or the CPU) presses on.
static void mp2_star_say(UnkMBGuideData* guide, const Mp2Guide* m, s32 page) {
    func_8005B43C_main(guide->amount, mp2_star_page_text(page), -1, -1);
    func_80060C14_main(guide->amount, 1);
    if (page == 0) {
        guest_sound(m->voice);
    }
    func_800EE2C0_shared_board(guide->amount);
    if (page < 2) { // MP2's third page has no motion shift
        MBMotionShiftSet(guide->obj, -1, 0, 6, 2);
        mp2_guide_head(guide, m);
    }
    func_80060EA8_main(guide->amount, 1);
}

// The guide's motion as he shows a place (MP2's MotionSet(guide, 0, 2)), his own if it couldn't be read.
static void mp2_guide_talk(UnkMBGuideData* guide, const Mp2Guide* m, s16 motion) {
    if (motion >= 0) {
        func_8001F304_main(guide->obj->omObj1->model[0], motion);
        func_8001C814_main(guide->obj->omObj1->model[0], -1, 2);
    } else {
        MBMotionSet(guide->obj, -1, 2);
    }
    mp2_guide_head(guide, m);
}

// The camera to place `at` (an index in the Stars' tables), and the guide's motion as it gets there (his own after).
static void mp2_star_look(UnkMBGuideData* guide, const Mp2Guide* m, s32 at, s16 motion) {
    MBCameraPos3DSet(&MBMasuGet(D_8011D37C_ChillyWaters[at])->coords);
    MBCameraSpeedSet(3.5f); // MP2's speed for both
    HuPrcSleep(5);
    while (MBCameraStopCheck() != 0) {
        HuPrcVSleep();
    }
    HuPrcSleep(5);
    mp2_guide_talk(guide, m, motion);
}

// The Star's Toad appearing at its place (MB1Ev_StarGuideIn, as MP3's show starts it), and the show's wait for him.
static void mp2_star_toad(void) {
    SpaceData* space = MBMasuGet(mb1ev_StarGuideMasu[GwSystem.star_spawn_indices[GwSystem.current_star_spawn]]);
    Process* proc = omAddPrcObj(MB1Ev_StarGuideIn, 0x4800, 0, 0);

    D_8011FAB8_ChillyWaters = proc;
    proc->user_data = space;
    HuPrcSleep(30);
}

static void mp2_star_show(UnkMBGuideData* guide, const Mp2Guide* m) {
    GuestBoard* g = guest_board();
    s32 star = GwSystem.star_spawn_indices[GwSystem.current_star_spawn];
    s32 fake = fake_toad_place();
    s32 baby = baby_bowser_place();
    s32 first = (GwSystem.current_star_spawn == 0 && GWBoardFlagCheck(4) == 0);
    s32 fake_first = fake >= 0 && (rand8() & 1);
    s32 mes = fake >= 0 ? m->fake : first ? m->first : m->next;
    s16 motion = -1;
    s16 model;
    void* file;
    s32 i;

    D_8011FAB8_ChillyWaters = NULL;
    combined_board_message(mes, mp2_star_text);
    file = guest_file(g->fs, (m->motion >> 16) & 0x3FFF, m->motion & 0xFFFF);
    if (file != NULL) {
        motion = func_8001F1FC_main(file, 8); // the load lets the file go itself (magma_erupt)
    }
    mp2_guide_motion = motion;
    combined_board_trace(104, mes, star, fake >= 0 ? fake * 2 + fake_first : baby);

    mp2_guide_talk(guide, m, motion); // from page 1 on, as MP2's hop in (its boards' func_80102F4C) ends
    mp2_star_say(guide, m, 0);
    model = guide->obj->omObj1->model[0];
    func_8001FDE8_main(model);
    for (i = 0; i < 2; i++) {
        s32 at = (i == 0) == (fake_first != 0) ? (fake >= 0 ? fake : baby) : star;

        if (i == 1) {
            while (D_8011FAB8_ChillyWaters != NULL) { // the Star's Toad all grown first (MP2's wait on its process)
                HuPrcVSleep();
            }
            if (at < 0) {
                break;
            }
        }
        mp2_star_look(guide, m, at, motion);
        // Always, the fake Toad out too: MP2 grows no Toad in then (its show is on the board, where both stand), but
        // here the show is a scene of its own, whose Toad at the Star is the one MB1Ev_StarGuideIn makes
        // (D_8011FABC, which the show kills as it ends: without it the end crashed).
        if (at == star) {
            mp2_star_toad();
        }
        if (i == 1) {
            HmfModelData[model].unk44 = m->speed;
            mp2_guide_face(guide->obj, m->face[1], 0);
        }
        mp2_star_say(guide, m, i + 1);
    }
}

// ---- MP1's Star show, the same on all its boards (DK's Jungle Adventure's func_800F6CD8): MP1's guide Toad (its model
// 0x5D) hops in with his motion 0x70003 and says the first page, the camera goes to the Star's place, where the board's
// own Toad stands all along, and as the guide says the second page the Star comes out high over him, sparkling, and
// spins down onto him, shrinking away (its func_800F6A38). The boards whose Star stays say 0x4E6 and 0x4E7
// (mp1_star_stays), the others 0x4E8 and 0x4E9 of the party's first Star, 0x4EA and 0x4EB of a next one.
//
// Eternal Star's own show (its func_800F6BD8) says where no Star is: a Baby Bowser (model 0x7B, his one motion 0xA00E8)
// tells that the seven are placed, each with a Star, over the board as it opens, the camera staying there. He says 0x4EE
// and 0x4EF as the party starts, 0x4F0 and 0x4F1 once all seven Stars have been won and are back (ES_AGAIN).
#define MP1_GUIDE_MODEL 0x5D
#define ES_GUIDE_MODEL 0x7B
#define ES_GUIDE_MOTION 0xA00E8
#define MP1_GUIDE_HOP 0x70003
#define MP1_GUIDE_SIZE 1.0f // MP1's 0.5 from its camera at 600: MP3's stands at 1200 (MBGuideCameraCreate)
#define MP1_SHOW_STAR 0x40
#define MP1_SHOW_SPARK 0x6B
#define MP1_SHOW_SPARKS 16 // each is out 16 frames, and one comes a frame

static Object* mp1_show_spark[MP1_SHOW_SPARKS];
static f32 mp1_show_spark_size[MP1_SHOW_SPARKS]; // the Star's as it was made
static s8 mp1_show_spark_age[MP1_SHOW_SPARKS];   // -1 none out

static s32 mp1_guide_make(UnkMBGuideData* guide) {
    s32 model = guest_read == ETERNAL_STAR ? ES_GUIDE_MODEL : MP1_GUIDE_MODEL;
    Object* o = guest_mp1_board() ? guest_model(model) : NULL;

    if (o == NULL) {
        return 0;
    }
    guest_guide_put(guide, o, MP1_GUIDE_SIZE, 0.0f);
    return 1;
}

static f32 mp1_show_jitter(f32 size) {
    return ((s32)(rand8() & 0xFF) % 200 - 100) * 0.5f * size;
}

// Frames of the Star's sparkles (MP1's emitter 0x80042728, type 0): one a frame, made up to 50 of the Star's size off it
// on each axis, 30 under its middle, sinking 5 a frame and shrinking away over 16 (0x80042240). star NULL: no new ones.
static void mp1_show_frames(Object* star, s32 frames) {
    s32 fresh;
    s32 i;

    for (; frames > 0; frames--) {
        fresh = 0;
        for (i = 0; i < MP1_SHOW_SPARKS; i++) {
            Object* o = mp1_show_spark[i];

            if (o == NULL) {
                continue;
            }
            if (mp1_show_spark_age[i] >= 0) {
                if (++mp1_show_spark_age[i] < 16) {
                    o->coords.y -= 5.0f * mp1_show_spark_size[i];
                    ml_size(o, mp1_show_spark_size[i] * pl_sin(90.0f - mp1_show_spark_age[i] * (90.0f / 16)));
                    continue;
                }
                MBModelDispOff(o);
                mp1_show_spark_age[i] = -1;
            }
            if (star != NULL && !fresh) {
                f32 size = star->scale.x;

                fresh = 1;
                o->coords.x = star->coords.x + mp1_show_jitter(size);
                o->coords.y = star->coords.y + star->velocity.x - 30.0f * size + mp1_show_jitter(size);
                o->coords.z = star->coords.z + mp1_show_jitter(size);
                ml_size(o, size);
                mp1_show_spark_size[i] = size;
                mp1_show_spark_age[i] = 0;
                MBModelDispOn(o);
            }
        }
        HuPrcVSleep();
    }
}

// The Star's own process (MP1's func_800F6A38), its place the process's data.
static void mp1_show_star(void) {
    SpaceData* space = HuPrcCurrentGet()->user_data;
    Object* star = guest_model(MP1_SHOW_STAR);
    f32 size = 0.0f;
    f32 angle = 0.0f;
    s32 i;

    mp1_sound(0x6D);
    if (star == NULL) {
        omDelPrcObj(NULL);
        return;
    }
    for (i = 0; i < MP1_SHOW_SPARKS; i++) {
        mp1_show_spark_age[i] = -1;
        mp1_show_spark[i] = i == 0 ? guest_model(MP1_SHOW_SPARK)
                                   : mp1_show_spark[0] != NULL ? MBModelLinkCreate(mp1_show_spark[0]) : NULL;
        if (mp1_show_spark[i] != NULL) {
            MBModelDispOff(mp1_show_spark[i]);
        }
    }
    star->flags |= 4;
    guest_toad_face(star);
    HuVecCopy3F(&star->coords, &space->coords);
    star->velocity.x = 500.0f; // its height over the place
    for (i = 0; i < 9; i++) {
        ml_size(star, size);
        size += i < 6 ? 0.4f : -0.4f;
        mp1_show_frames(star, 1);
    }
    mp1_show_frames(star, 30);
    mp1_sound(0x44);
    while (1) {
        func_8008A2A0_main(HmfModelData[star->omObj1->model[0]].mtx, angle);
        angle += 20.0f;
        size -= 0.02f;
        if (size < 0.0f) {
            break;
        }
        ml_size(star, size);
        star->velocity.x -= 6.0f;
        mp1_show_frames(star, 1);
    }
    mp1_show_frames(NULL, 30);
    MBModelKill(star);
    omDelPrcObj(NULL);
}

// A page of the guide's. MP1's messages have no 0x0B at their start, which empties MP3's window: without it the second
// page went on after the first.
static void mp1_star_say(UnkMBGuideData* guide, s32 mes) {
    mp2_star_text[0] = 0x0B;
    combined_board_message(mes, &mp2_star_text[1]);
    func_8005B43C_main(guide->amount, (s32)mp2_star_text, -1, -1);
    func_80060C14_main(guide->amount, 1);
}

// The guide's motion, id, one of MP1's motion files, on him as the board opens. 0 where it can't be read.
static s32 mp1_guide_move(UnkMBGuideData* guide, s32 id) {
    void* file = guest_file(guest_board()->fs, id >> 16, id & 0xFFFF);
    s16 model = guide->obj->omObj1->model[0];

    if (file == NULL) {
        return 0;
    }
    mp2_guide_motion = func_8001F1FC_main(file, 8); // the load lets the file go itself (magma_erupt)
    func_8001F304_main(model, mp2_guide_motion);
    func_8001C814_main(model, -1, 0);
    return 1;
}

// Eternal Star's (above).
static void es_star_show(UnkMBGuideData* guide) {
    s32 mes = (GwSystem.boardData.bytes[14] & ES_AGAIN) ? 0x4F0 : 0x4EE;
    s32 moving = mp1_guide_move(guide, ES_GUIDE_MOTION);
    s32 k;

    combined_board_trace(120, mes, ES_WON, moving);
    HuPrcSleep(3);
    for (k = 0; k < 120 && moving && !MBMotionCheck(guide->obj); k++) {
        HuPrcVSleep();
    }
    MBMotionSet(guide->obj, -1, 2);

    mp1_star_say(guide, mes);
    mp1_sound(0xF0);
    func_800EE2C0_shared_board(guide->amount);
    func_80060EA8_main(guide->amount, 1);
    mp1_star_say(guide, mes + 1);
    func_800EE2C0_shared_board(guide->amount);
    func_80060EA8_main(guide->amount, 1);
}

static void mp1_star_show(UnkMBGuideData* guide) {
    s32 star = GwSystem.star_spawn_indices[GwSystem.current_star_spawn];
    s32 mes = mp1_star_stays() ? 0x4E6 : GwSystem.current_star_spawn == 0 && GWBoardFlagCheck(4) == 0 ? 0x4E8 : 0x4EA;
    SpaceData* space = MBMasuGet(D_8011D37C_ChillyWaters[star]);
    s32 moving = mp1_guide_move(guide, MP1_GUIDE_HOP);
    s32 k;

    D_8011FAB8_ChillyWaters = NULL;
    combined_board_trace(120, mes, star, moving);
    // The hop, MP3's own guide's (MP1's 20 up and 3 back a frame, seen from half as far), in MP1's motion.
    guide->obj->velocity.y = 4.0f;
    guide->obj->velocity.z = -0.6f;
    HuPrcSleep(3);
    for (k = 0; k < 120 && (guide->obj->velocity.z != 0.0f || (moving && !MBMotionCheck(guide->obj))); k++) {
        HuPrcVSleep();
    }
    MBMotionSet(guide->obj, -1, 2);

    mp1_star_say(guide, mes);
    mp1_sound(0x465);
    func_800EE2C0_shared_board(guide->amount);
    func_80060EA8_main(guide->amount, 1);

    MBCameraPos3DSet(&space->coords);
    MBCameraSpeedSet(5.0f);
    HuPrcSleep(5);
    while (MBCameraStopCheck() != 0) {
        HuPrcVSleep();
    }
    HuPrcSleep(5);
    omAddPrcObj(mp1_show_star, 0x4800, 0, 0)->user_data = space;
    HuPrcSleep(30);
    mp1_star_say(guide, mes + 1);
    func_800EE2C0_shared_board(guide->amount);
    func_80060EA8_main(guide->amount, 1);
}

RECOMP_PATCH void MB1Ev_StarMapView(void) {
    UnkMBGuideData* guide;
    Process* proc;
    SpaceData* space;
    s32 face;
    s32 mesNum;
    const Mp2Guide* mp2 = mp2_guide();
    GuestBoard* g = guest_board();
    s32 song = g != NULL && g->starSong >= 0 ? g->starSong : 0x12;
    s32 mp1;
    s32 es = g != NULL && guest_read == ETERNAL_STAR; // no one place to show
    GW_SYSTEM* system = &GwSystem;

    D_800A12D4_main = 0;
    D_8011FABC_ChillyWaters = NULL;
    guide = MBGuideCreate(0, 0);
    combined_board_trace(99, song, HuAudSeqPlay(song), 5);
    mp1 = mp1_guide_make(guide);
    if (mp2 != NULL) {
        mp2_guide_make(guide, mp2);
    } else if (!mp1) {
        MBGuideFaceCreate(guide->obj, 2, 0xF, D_8011D2D0_ChillyWaters[0]);
    }
    func_800FFF44_shared_board();
    if (!mp1 && !es) { // MP1's Toad stands at the place all along
        MBModelDispOff(D_8011FA78_ChillyWaters[system->star_spawn_indices[system->current_star_spawn]]);
    }
    WipeCreateIn(2, 0x10);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }

    if (!es) {
        func_800E6FCC_shared_board();
        func_800E9730_shared_board(3.0f);
    }
    if (!mp1) {
        func_80106544_ChillyWaters(guide);
    }

    if (es) {
        if (mp1) { // else nothing said: MP3's own lines point at one Star
            es_star_show(guide);
        }
    } else if (mp1) {
        mp1_star_show(guide);
    } else if (mp2 != NULL) {
        mp2_star_show(guide, mp2);
    } else {
        if (system->current_board_index == 2) {
            mesNum = 0x5E09;
        } else if (system->current_star_spawn == 0 && GWBoardFlagCheck(4) == 0) {
            mesNum = 0x5E00;
        } else {
            mesNum = 0x5E01;
        }
        func_8005B43C_main(guide->amount, mesNum, -1, -1);
        func_80060C14_main(guide->amount, 1);
        HuAudFXPlay(0x2A7);
        func_800EE2C0_shared_board(guide->amount);
        MBMotionShiftSet(guide->obj, -1, 0, 6, 2);
        func_80060EA8_main(guide->amount, 1);
        func_8001FDE8_main(guide->obj->omObj1->model[0]);

        space = MBMasuGet(mb1ev_StarGuideMasu[system->star_spawn_indices[system->current_star_spawn]]);
        MBCameraPos3DSet(&space->coords);
        MBCameraSpeedSet(5.0f);
        HuPrcSleep(5);
        while (MBCameraStopCheck() != 0) {
            HuPrcVSleep();
        }
        HuPrcSleep(5);

        face = MBRand(7.0f);
        MBGuideFaceSet(guide->obj, D_8011D2D0_ChillyWaters[face]);
        MBMotionSet(guide->obj, -1, 2);

        if (system->current_board_index != 2) {
            proc = omAddPrcObj(MB1Ev_StarGuideIn, 0x4800, 0, 0);
            D_8011FAB8_ChillyWaters = proc;
            proc->user_data = space;
            HuPrcSleep(30);
        } else {
            D_8011FAB8_ChillyWaters = NULL;
        }

        func_8005B43C_main(guide->amount, D_8011D2EC_ChillyWaters[face], -1, -1);
        func_80060C14_main(guide->amount, 1);
        func_800EE2C0_shared_board(guide->amount);
        MBMotionShiftSet(guide->obj, -1, 0, 6, 2);
        func_80060EA8_main(guide->amount, 1);
    }

    HuAudSeqFadeOut(0x5A);
    HuPrcSleep(es ? 5 : 30); // each as its own game's
    WipeCreateOut(2, 0x10);
    HuPrcSleep(0x11);
    D_800A12D4_main = 1;
    func_80100130_shared_board();
    if (D_8011FABC_ChillyWaters != NULL) { // MP3's star, which MP1's show has none of
        func_80046558_main(D_8011FABC_ChillyWaters->omObj1->model[0]);
        MBModelKill(D_8011FABC_ChillyWaters);
    }
    if (!es) { // its figure stays hidden (es_setup)
        MBModelDispOn(D_8011FA78_ChillyWaters[system->star_spawn_indices[system->current_star_spawn]]);
    }
    MBGuideKill(guide);
    if (mp2_guide_motion >= 0) {
        func_8002D4B8_main(mp2_guide_motion);
        mp2_guide_motion = -1;
    }
    MBExit();
    omOvlReturnEx(1);
    omOvlKill();
    HuPrcVSleep();
}

// The party's first Star's show, after its opening (the board's entry 4, MB1Ev_StarMapView: MP3's guide Toad points
// the camera at the first Star's place), and each next one's. Eternal Star, whose seven Stars are all there from the
// start, each with its keeper (EsStar), comes here at the start and each time all seven are won (es_star_show).
extern RectF D_8011E8B8_ChillyWaters;
void MB1Ev_StarMapView(void);

RECOMP_PATCH void MB1Ev_OpStarMapView(void) {
    Hu3DCamInit(2);
    CameraScissorSet(1, &D_8011E8B8_ChillyWaters);
    MB1_ObjectSetup();
    MBStart(2);
    omAddPrcObj(MB1Ev_StarMapView, 0x1005, 0x1000, 0);
}

// MP3's party opening (overlay opboard), its process: on a guest board, the board's own game's opening in place of
// MP3's (the Millennium Star's welcome and dice over Chilly Waters' background, which opboard loads by the board's
// number). MP1's (Koopa's welcome) or MP2's (the land's story), mp3-patches/chance_time.c's combined_guest_opening,
// plays while MP3's screen stays black, puts the players in the turn order its dice picked, and MP3 gives the 10 coins
// its own opening gives (MP2's gives them too, there, in MP2: they don't come back); then the same flag
// as MP3's own tells opboard's watcher (func_80108C0C_opboard) to leave for the board. Where the guest's game is not
// there to play it, MP3's own plays.
s32 combined_guest_opening(s32 game);
void func_801066F0_opboard(void);
void func_80107E58_opboard(void);
void func_80108BB0_opboard(omObjData* o);

// Whether the guest's opening played, leaving MP3's screen closed.
static s32 opboard_guest_played = 0;

RECOMP_PATCH void func_80108B3C_opboard(void) {
    GuestBoard* g = guest_board();
    Process* p;
    s32 i;

    opboard_guest_played = 0;
    if (g != NULL && (g->game == GAME_MP1 || g->game == GAME_MP2) && combined_guest_opening(g->game)) {
        for (i = 0; i < 4; i++) {
            MBPlayerCoinAdd(i, 10);
        }
        opboard_guest_played = 1;
        D_800D530C_main = 1;
        while (1) {
            HuPrcVSleep();
        }
    }
    p = omAddPrcObj(func_801066F0_opboard, 0x300, 0x2000, 0);
    *(Process**)0x80108F30 = p; // D_80108F30_opboard
    HuPrcChildLink(HuPrcCurrentGet(), p);
    HuPrcChildWait();
    func_80107E58_opboard();
    D_800D530C_main = 1;
    while (1) {
        HuPrcVSleep();
    }
}

// opboard's watcher: once that flag is set, MP3's star grid closes the screen over 20 frames (its wipe 2), the music
// fades and it leaves for the board when the wipe is done (func_80108BB0_opboard). A wipe out starts from an open
// screen, so after a guest's opening, with MP3's screen closed all along (MP3's own opening, which opens it, never
// ran), it showed the board without its players at full brightness and closed it again. There the screen is closed
// already, and it stays so until the board's own opening.
RECOMP_PATCH void func_80108C0C_opboard(omObjData* o) {
    if (D_800D530C_main != 0) {
        if (!opboard_guest_played) {
            WipeCreateOut(2, 20);
        }
        HuAudSeqFadeOut(60);
        o->func = func_80108BB0_opboard;
    }
}

// MP3's party end (overlay boardresult, 0x4F, which its board call runs after the last turn's minigame: the bonus
// Stars, "YOU ARE THE WINNER", then on to the Results board, boardresult2, 0x55). On a guest board, its own game's end
// plays in its place: src/combined.cpp's combined_guest_ending plays MP2's or MP1's bonus Stars and Superstar, with
// MP3's players, coins, Stars, bonus counts and Bonus, while MP3's screen stays black, up to where the guest's fades to
// black and leaves for its own results. The Stars it gave come back into GwPlayer, its song (the Superstar's, merged
// into MP3's bank) plays on from where it was, and MP3 goes straight to its Results board with the places filled in, as
// boardresult leaves for it. Where the guest is not there to play it, MP3's own plays.
s32 combined_guest_ending(s16* changes, s32 bonus, s32 turns);
__asm__(".globl combined_guest_ending\n combined_guest_ending = 0x8F000F90\n");

#define RESULTS_BOARD 0x55       // boardresult2
#define RESULTS_BOARD_STAT 0x4190 // as boardresult leaves for it
// The player in each place, first to fourth, as boardresult leaves it for the Results board (the decomp's
// kakusiMasuItemHis, which the party's end takes over).
#define RESULTS_ORDER ((s16*)0x800CC378)

void func_8010BA98_boardresult(void);
void func_8010BBF0_boardresult(omObjData* o);
void func_8010BC3C_boardresult(void);
void func_8010BCA4_boardresult(void);
void func_800D87DC_name_81(f32);
void func_800D85A8_name_81(f32);
void func_800EF3EC_name_81(s32);
s32 func_80017BB8_main(s16, s16);
// boardresult's data, by address: its characters' files (each a count, then its entries) and its tables of them.
#define D_8010E72C_boardresult ((s32*)0x8010E72C)
#define D_8010E738_boardresult ((u32*)0x8010E738)
#define D_8010E88C_boardresult ((s32**)0x8010E88C)
#define D_8010E8AC_boardresult ((s32**)0x8010E8AC)
#define D_8010EAF0_boardresult (*(u8*)0x8010EAF0)

void GWPlayNumInc(s16);
void GWCharPlayNumInc(s16, s16);
void func_80050064_main(s32); // saves the records
void func_800500E0_main(s32); // saves the party too

// The native (src/board_records.cpp): a party on a guest board over, won by that character.
void combined_board_count(s32 guest_id, s32 chr);
__asm__(".globl combined_board_count\n combined_board_count = 0x8F000FB4\n");

// The coin bank's (src/bank.cpp): a party's coins and Stars in, with the percent more the Player Bank and the Winner Bank
// give for it, for the one in use, and the coins they came to. mp3-patches/results.c says so on the Results screen, once.
s32 combined_bank_deposit(s32 coins, s32 stars, s32 players, s32 winner);
__asm__(".globl combined_bank_deposit\n combined_bank_deposit = 0x8F000FCC\n");
s32 party_banked;

static void party_bank(void) {
    static const u8 by_players[4 + 1] = { 0, 0, 16, 33, 50 }; // the Player Bank's, by how many people played
    static const u8 by_computer[4] = { 4, 6, 8, 10 };         // the Winner Bank's for each computer beaten, Easy first
    s32 coins = 0;
    s32 stars = 0;
    s32 people = 0;
    s32 beaten = 0;
    s32 i;

    // From the last to the first, so the one person's place has every computer behind them counted.
    for (i = 3; i >= 0; i--) {
        const s32 player = RESULTS_ORDER[i];

        coins += GwPlayer[player].coin;
        stars += GwPlayer[player].star;
        if (!(GwPlayer[player].stat & PLAYER_IS_CPU)) {
            people++;
        } else if (people == 0) {
            beaten += by_computer[GwPlayer[player].cpu_difficulty & 3];
        }
    }
    party_banked = combined_bank_deposit(coins, stars, by_players[people], people == 1 ? beaten : 0);
}

// The save's party closed, as boardresult closes it on its way out (func_8010BAD8_boardresult, below), which a guest's
// end never comes to: the board and its winner's character counted as played once more, and a saved party over, so the
// mode select no longer offers to go on with it. MP3's save counts its own boards only, so a guest board, whose games it
// took for its host's (Chilly Waters), is counted by the program.
static void party_over(void) {
    if (GwSystem.playMode & 4) { // Story Mode
        if (_CheckFlag(0) != 0) {
            _ClearFlag(0);
            _ClearFlag(0x28);
        }
        return;
    }
    party_bank();
    if (guest_board() != NULL) {
        combined_board_count(guest_read, GwPlayer[RESULTS_ORDER[0]].chr);
    } else {
        GWPlayNumInc(-1);
        GWCharPlayNumInc(-1, GwPlayer[RESULTS_ORDER[0]].chr);
    }
    if (_CheckFlag(0) != 0) {
        _ClearFlag(0);
        _ClearFlag(0x16);
        func_800500E0_main(1);
    } else {
        func_80050064_main(1);
    }
}

void func_8010BD04_boardresult(void);
void func_8010BC70_boardresult(void);

// boardresult's way out, as MP3 has it but for party_over's count: a guest board's too, where MP3's own end played.
RECOMP_PATCH void func_8010BAD8_boardresult(void) {
    if (WipeStatGet() != 0) {
        return;
    }
    func_8010BD04_boardresult();
    func_8010BC70_boardresult();
    if (*(s32*)0x8010E3E0 == 0) {
        func_8005F524_main();
    }
    party_over();
    omOvlGotoEx(RESULTS_BOARD, 0, RESULTS_BOARD_STAT);
}

// The guest's end, played (MP3's screen black all along): its Stars given, its song on, and on to the Results board.
// 0 where it was not played, and nothing changed.
static s32 guest_ending(GuestBoard* g) {
    s16 changes[8];
    s32 i, coins, stars, song;

    if (g == NULL || (g->game != GAME_MP1 && g->game != GAME_MP2)) {
        return 0;
    }
    song = combined_guest_ending(changes, GWBoardFlagCheck(0xF) != 0, (GwSystem.current_turn << 8) | GwSystem.total_turns);
    if (song == 0) {
        return 0;
    }
    song = (s16)song; // MP3's of the one the guest left on, -1 none
    for (i = 0; i < 4; i++) {
        coins = GwPlayer[i].coin + changes[i];
        GwPlayer[i].coin = coins < 0 ? 0 : coins > 999 ? 999 : coins;
        stars = GwPlayer[i].star + changes[4 + i];
        GwPlayer[i].star = stars < 0 ? 0 : stars > 99 ? 99 : stars;
    }
    // The Results board shows its rows by RESULTS_ORDER, which boardresult's Superstar scene fills (and the guest's
    // end stood in for): by Stars, then coins, a tie to the lower player number.
    for (i = 0; i < 4; i++) {
        s32 place = 0, j;
        for (j = 0; j < 4; j++) {
            if (GwPlayer[j].star > GwPlayer[i].star ||
                (GwPlayer[j].star == GwPlayer[i].star &&
                    (GwPlayer[j].coin > GwPlayer[i].coin || (GwPlayer[j].coin == GwPlayer[i].coin && j < i)))) {
                place++;
            }
        }
        RESULTS_ORDER[place] = i;
    }
    // Already playing from where the guest's was (src/combined.cpp's end_music), where this starts nothing over.
    if (song >= 0) {
        combined_board_trace(99, song, HuAudSeqPlay(song), 4);
    }
    party_over();
    omOvlGotoEx(RESULTS_BOARD, 0, RESULTS_BOARD_STAT);
    return 1;
}

RECOMP_PATCH void func_801059A0_boardresult(void) {
    s32 i;
    u32 j;

    D_8010EAF0_boardresult = GwSystem.current_board_index;
    omInitObjMan(0x32, 0x32);
    if (guest_ending(guest_board())) {
        return;
    }
    func_8010BCA4_boardresult();
    func_8010BC3C_boardresult();
    func_800D87DC_name_81(700.0f);
    func_800D85A8_name_81(1.6f);
    func_8005A6B0_main();
    omAddPrcObj(func_8010BA98_boardresult, 0x300, 0x2000, 0);
    omAddObj(0x1000, 0, 0, -1, func_8010BBF0_boardresult);

    for (i = 1; i < 8; i++) {
        for (j = 0; j < D_8010E72C_boardresult[0]; j++) {
            D_8010E88C_boardresult[i][j + 1] = func_80017BB8_main(i, D_8010E72C_boardresult[j + 1]);
        }
    }

    for (i = 1; i < 8; i++) {
        for (j = 0; j < D_8010E738_boardresult[0]; j++) {
            D_8010E8AC_boardresult[i][j + 1] = func_80017BB8_main(i, D_8010E738_boardresult[j + 1]);
        }
    }

    func_800EF3EC_name_81(4);
}
