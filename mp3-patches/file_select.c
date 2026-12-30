// The combined program's: the board of a suspended party in MP3's file select (its filesel overlay). A file's Party
// Mode panel names the board of the party saved in it with a picture, one for each MP3 board, by GwSystem's
// current_board_index; a party on a guest board is played on MP3's host (Chilly Waters, 0), so every one of them was
// named Chilly Waters (issue 422). Which board it plays is in its save (mp3-patches/boards.c's GUEST_SAVE_BYTE). The
// Party Mode hub has a panel like it, which mp3-patches/hub_saved_games.c does with this file's two functions.
//
// File select unpacks each file's party into GwSystem once, one file after the other, and keeps what the panel shows
// (func_80111E78_filesel), so the guest board is kept there too. The panel is made anew each time it opens, all of its
// sprites hidden, then shown by func_8010DFF4_filesel, which puts the guest board's name in the name's sprite first
// (src/boards.cpp's combined_board_name_picture). A name of two lines moves the turns under it down a little.
//
// Both are written out in C from the game's own code (rom 0x516AE0). A party saved before the byte was kept says 0
// there, not which board it plays: it keeps MP3's name, as does Chilly Waters itself (0x80).

#include "patches.h"
#include "game/board.h"

s32 _CheckFlag(s32);
void func_8005086C_main(void);                  // the file's suspended party, unpacked into GwSystem and GwPlayer
s16 func_80055810_main(void*);
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
void func_80105D70_filesel(s32 slot, s32 picture); // a slot's sprite made, of a slot's picture
void func_80105EC0_filesel(s32 slot);              // its sprite and picture ended
void func_80105F84_filesel(s32 slot);              // shown
void func_80105FA0_filesel(s32 slot);              // hidden
void func_80105FBC_filesel(s32 slot, s32 x, s32 y);
void func_80106134_filesel(s32 slot, s32 priority);

// The native (src/boards.cpp): a guest board's name as an MP3 sprite file at dst; its size, 0 for none. dst NULL: the
// size alone.
s32 combined_board_name_picture(s32 guest, void* dst);
__asm__(".globl combined_board_name_picture\n combined_board_name_picture = 0x8F000FBC\n");

#define FLAG_PARTY 0x16 // the file has a suspended party
#define FLAG_DUEL 0x17  // and a suspended duel

#define GUEST_SAVE_BYTE 17 // as mp3-patches/boards.c has them
#define GUEST_SAVED 0x80
#define GUEST_ID 0x1F

// What file select keeps of a file, 0x84 bytes: the words the panel shows of its party and duel.
#define FILES ((u8*)0x801142DC)
#define FILE_WORD(file, at) (*(s32*)(FILES + (file) * 0x84 + (at)))
#define FILE_HALF(file, at) (*(s16*)(FILES + (file) * 0x84 + (at)))

#define PICTURES ((s16*)0x801135D0) // each slot's picture
#define SLOT_X(slot) (*(s32*)(0x80112ED4 + (slot) * 0x1C))
#define SLOT_Y(slot) (*(s32*)(0x80112ED8 + (slot) * 0x1C))

// The panel's slots.
#define NAME 0x21       // the party's board
#define TURNS_FIRST 0x22 // its turns: the label or NO DATA, and the digits
#define TURNS_LAST 0x27

#define NAME_X 0xF0
#define NAME_Y 0x5D     // the middle of a name of one line, 8 high
#define ONE_LINE 8
#define TWO_LINES_TURNS 3 // how far down two lines put the turns

#define FILE_COUNT 3

static u8 file_guest[FILE_COUNT]; // each file's party's guest board, 0 none

static s32 capped(s32 v) {
    return v < 100 ? v : 99;
}

// The guest board of the party just unpacked into GwSystem, 0 for one on MP3's own. The hub's too
// (mp3-patches/hub_saved_games.c), as is guest_name_picture.
s32 suspended_guest(void) {
    u8 saved = GwSystem.boardData.bytes[GUEST_SAVE_BYTE];

    return GwSystem.current_board_index == 0 && (saved & GUEST_SAVED) ? saved & GUEST_ID : 0;
}

// A guest board's name made a sprite's picture: its height, 0 if there is none.
s32 guest_name_picture(s32 guest, s16* picture) {
    void* data;
    s32 size = combined_board_name_picture(guest, NULL);
    s32 height;

    if (size <= 0 || (data = HuMemMemoryAllocTemp(size)) == NULL) {
        return 0;
    }
    combined_board_name_picture(guest, data);
    height = ((u16*)data)[0x16 / 2];
    *picture = func_80055810_main(data);
    HuMemMemoryFreeTemp(data);
    return height;
}

RECOMP_PATCH void func_80111E78_filesel(s32 file) {
    s32 i;

    FILE_WORD(file, 0x6C) = 0;
    FILE_WORD(file, 0x70) = 0;
    FILE_WORD(file, 0x74) = 0;
    FILE_WORD(file, 0x78) = 0;
    FILE_WORD(file, 0x7C) = 99;
    if ((u32)file < FILE_COUNT) {
        file_guest[file] = 0;
    }
    if (!_CheckFlag(FLAG_PARTY)) {
        return;
    }
    func_8005086C_main();
    for (i = 0; i < 4; i++) {
        FILE_HALF(file, 0x64 + i * 2) = i;
    }
    FILE_WORD(file, 0x6C) = (*(u8*)&GwSystem ^ 1) & 1;
    FILE_WORD(file, 0x70) = GwSystem.current_board_index;
    FILE_WORD(file, 0x74) = GwSystem.current_turn < 4 ? ((s8*)&GwSystem)[4] : 3;
    FILE_WORD(file, 0x78) = capped(GwSystem.current_turn);
    FILE_WORD(file, 0x7C) = capped(GwSystem.total_turns);
    if ((u32)file < FILE_COUNT) {
        file_guest[file] = suspended_guest();
    }
}

// The name's sprite made again with the guest board's name.
static void guest_name(s32 guest) {
    s16 picture;
    s32 height = guest_name_picture(guest, &picture);
    s32 slot;

    if (height == 0) {
        return;
    }
    func_80105EC0_filesel(NAME);
    PICTURES[NAME] = picture;
    func_80105D70_filesel(NAME, NAME);
    func_80106134_filesel(NAME, 5);
    // The first line stays where a name of one line is.
    func_80105FBC_filesel(NAME, NAME_X, NAME_Y + (height - ONE_LINE) / 2);
    if (height > ONE_LINE) {
        for (slot = TURNS_FIRST; slot <= TURNS_LAST; slot++) {
            func_80105FBC_filesel(slot, SLOT_X(slot), SLOT_Y(slot) + TWO_LINES_TURNS);
        }
    }
}

RECOMP_PATCH void func_8010DFF4_filesel(s32 file) {
    func_80105F84_filesel(0x1F);
    func_80105F84_filesel(0x28);
    func_80105F84_filesel(0x20);
    if (!_CheckFlag(FLAG_PARTY)) {
        func_80105FA0_filesel(NAME);
        func_80105F84_filesel(0x22);
        func_80105FA0_filesel(0x27);
        func_80105FA0_filesel(0x26);
        func_80105FA0_filesel(0x25);
        func_80105FA0_filesel(0x24);
        func_80105FA0_filesel(0x23);
    } else {
        if ((u32)file < FILE_COUNT && file_guest[file] != 0) {
            guest_name(file_guest[file]);
        }
        func_80105F84_filesel(NAME);
        func_80105F84_filesel(0x22);
        func_80105F84_filesel(0x27);
        func_80105F84_filesel(0x25);
        func_80105F84_filesel(0x26);
        func_80105F84_filesel(0x23);
        if (FILE_WORD(file, 0x78) / 10 != 0) {
            func_80105F84_filesel(0x24);
        }
    }
    if (!_CheckFlag(FLAG_DUEL)) {
        func_80105FA0_filesel(0x29);
        func_80105F84_filesel(0x2A);
        func_80105FA0_filesel(0x2C);
        func_80105FA0_filesel(0x2B);
    } else {
        func_80105F84_filesel(0x29);
        func_80105F84_filesel(0x2F);
        if (FILE_WORD(file, 0x60) == 20) {
            func_80105F84_filesel(0x2D);
            func_80105F84_filesel(0x2E);
            func_80105F84_filesel(0x2B);
            func_80105F84_filesel(0x2A);
            if (FILE_WORD(file, 0x5C) / 10 != 0) {
                func_80105F84_filesel(0x2C);
            }
        }
    }
}
