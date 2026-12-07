// The combined program's title: MP3's title screen (its opening overlay, 0x7A) with the combined game's logo in place
// of MP3's. The title makes its logo's sprite from MP3's file 0x10/2 through func_8000B838_main (lib/marioparty3's
// src/esprite.c: a file read, made a sprite, the file freed), which this patch gives src/logos.cpp's combined_logo's
// game 0 instead: MP3's MARIO PARTY lettering without its 3, a red, green and blue 1 2 3 and a TRINITY ribbon, made
// as the program runs from MP3's own logo (nothing of it in this repo). Every other file, and the logo's file too if
// that picture can't be made, is read as the game reads it.

#include "patches.h"

s32 combined_logo(s32 game, void* dst, s32 max_w, s32 max_h); // roulette.c names its address
void* DataRead(s32 dirAndFile);
void* HuMemMemoryAllocPerm(u32 size);
void HuMemMemoryFreePerm(void* ptr);
s16 func_80055810_main(void*);
void combined_board_trace(s32 what, s32 a, s32 b, s32 c); // TEMP DEBUG

#define MP3_LOGO_FILE 0x100002
// The picture's widest: the title draws its logo at the screen's pixels, and with the 1 2 3 beside the lettering it is
// wider than MP3's (274 of the screen's 320), so it is made smaller to fit with a margin.
#define TITLE_LOGO_W 290

RECOMP_PATCH s16 func_8000B838_main(s32 arg0) {
    void* data;
    s16 sprite;
    s32 size;

    if (arg0 == MP3_LOGO_FILE) {
        size = combined_logo(0, NULL, TITLE_LOGO_W, 1024);
        if (size > 0 && (data = HuMemMemoryAllocPerm(size)) != NULL) {
            combined_logo(0, data, TITLE_LOGO_W, 1024);
            sprite = func_80055810_main(data);
            HuMemMemoryFreePerm(data);
            if (sprite != -1) {
                return sprite;
            }
        }
    }
    data = DataRead(arg0);
    sprite = func_80055810_main(data);
    combined_board_trace(99, arg0, *(s32*)0x800CE200, ((u16*)data)[0x14 / 2] << 16 | ((u16*)data)[0x16 / 2]); // TEMP DEBUG
    HuMemMemoryFreePerm(data);
    return sprite;
}

