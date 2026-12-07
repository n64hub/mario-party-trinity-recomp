// The page windows' logos: board select's (mp3-patches/board_select.c) and the Mini-Game Room's (minigame_room.c) name
// the page's game by its logo, read from that game's ROM (src/logos.cpp's combined_logo, its address named in
// roulette.c), in front of the window. One at a time, the screens never being up together. The picture is LOGO_DETAIL
// times as fine as the game's pixels, so it stays sharp at a high resolution.

#include "patches.h"

s32 combined_logo(s32 game, void* dst, s32 max_w, s32 max_h);
// src/logos.cpp's: the setup screens' backdrop in a game's colour (Alek's look D), boards.c's func_8000B108_main telling
// it of the backdrop's model file once it is made.
void combined_menu_colour(s32 game, void* form);
__asm__(".globl combined_menu_colour\n combined_menu_colour = 0x8F000F64\n");
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
s16 func_80055810_main(void*);

#define LOGO_DETAIL 2 // 3 makes MP2's and MP3's files (73 and 83 KB) too big for the temp heap at board select
#define LOGO_PRIORITY 0x2000 // in front of the windows (0x2328 and 0x2710)

static s16 logo_group = -1;
static s16 logo_anim = -1;

void logo_title_hide(void) {
    if (logo_group != -1) {
        HuSprGrpKill(logo_group);
        logo_group = -1;
    }
    if (logo_anim != -1) {
        HuSprKill(logo_anim);
        logo_anim = -1;
    }
}

// Game's logo (1 MP1, 2 MP2, 3 MP3) fit in max_w x max_h of the game's pixels, centred on (x, y), in place of any
// shown; its width, 0 if it can't be read (then the caller names the game in text).
s32 logo_title_show(s32 game, s32 x, s32 y, s32 max_w, s32 max_h) {
    s32 size;
    s32 w;
    u8* data;

    logo_title_hide();
    size = combined_logo(game, NULL, max_w * LOGO_DETAIL, max_h * LOGO_DETAIL);
    if (size == 0 || (data = HuMemMemoryAllocTemp(size)) == NULL) {
        return 0;
    }
    combined_logo(game, data, max_w * LOGO_DETAIL, max_h * LOGO_DETAIL);
    w = *(u16*)(data + 0x14);
    logo_anim = func_80055810_main(data);
    HuMemMemoryFreeTemp(data);
    if (logo_anim == -1) {
        return 0;
    }
    logo_group = HuSprGrpCreate(1, 0);
    if (logo_group == -1) {
        logo_title_hide();
        return 0;
    }
    func_80055024_main(logo_group, 0, logo_anim, 0);
    HuSprPriSet(logo_group, 0, LOGO_PRIORITY);
    func_80054904_main(logo_group, 0, (s16)x, (s16)y);
    HuSprScaleSet(logo_group, 0, 1.0f / LOGO_DETAIL, 1.0f / LOGO_DETAIL);
    return (w + LOGO_DETAIL - 1) / LOGO_DETAIL;
}
