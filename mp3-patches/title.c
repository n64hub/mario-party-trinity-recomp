// The combined program's title: MP3's title screen (its opening overlay, 0x7A) with the combined game's logo in place
// of MP3's. The title makes its logo's sprite from MP3's file 0x10/2 through func_8000B838_main (lib/marioparty3's
// src/esprite.c: a file read, made a sprite, the file freed), which this patch gives src/logos.cpp's combined_logo's
// game 0 instead: MP3's MARIO PARTY lettering without its 3, a red, green and blue 1 2 3 and a TRINITY ribbon, made
// as the program runs from MP3's own logo (nothing of it in this repo). Every other file, and the logo's file too if
// that picture can't be made, is read as the game reads it, but for two faces of Story Mode's results
// (story_results.c).

#include "patches.h"
#include "game/object.h"
#include "game/process.h"
#include "game/window.h"

s32 combined_logo(s32 game, void* dst, s32 max_w, s32 max_h); // roulette.c names its address
void* DataRead(s32 dirAndFile);
void* HuMemMemoryAllocPerm(u32 size);
void HuMemMemoryFreePerm(void* ptr);
s16 func_80055810_main(void*);
s32 combined_story_result_file(s32 file);                   // story_results.c
void combined_story_result_picture(s32 file, s16 picture); // story_results.c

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
    data = DataRead(combined_story_result_file(arg0));
    sprite = func_80055810_main(data);
    HuMemMemoryFreePerm(data);
    combined_story_result_picture(arg0, sprite);
    return sprite;
}


// Title Screen at Skip (src/settings.cpp, #1051): the first time the title is to come up, after the logos and the movie
// or in their place, the opening goes on to the file select as it does once Start is pressed on the title. Only the first
// time: going back from the file select, and the attract mode's end, show the title, or there would be no way to it.

s32 combined_title_skipped(void);
__asm__(".globl combined_title_skipped\n combined_title_skipped = 0x8F001034\n");
void opEventInit(void);
void opTitleMain(void);
extern Process* D_80114EA0_opening;

#define OVL_FILE_SELECT 0x79

static s32 title_came; // in the game's memory, so a start over and a save state have their own

// opTitleMain's end, without what it takes down of the title, which was never set up.
static void title_passed(void) {
    func_8005F524_main();
    omOvlKill();
    omOvlGotoEx(OVL_FILE_SELECT, 0, 0x91);
    omDelPrcObj(NULL);
    while (TRUE) {
        HuPrcVSleep();
    }
}

RECOMP_PATCH void opTitleCreate(void) {
    s32 skipped = !title_came && combined_title_skipped();

    title_came = TRUE;
    opEventInit();
    D_80114EA0_opening = omAddPrcObj(skipped ? title_passed : opTitleMain, 0x5000, 0x800, 0);
}
