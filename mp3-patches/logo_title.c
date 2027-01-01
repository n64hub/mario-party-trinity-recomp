// A game's logo: board select's page window (mp3-patches/board_select.c) names the page's game by it, and it stands in
// for a minigame's picture where there is none, in the Mini-Game Room's books (minigame_room.c) and at "Want to play
// again?" (play_again.c). It is read from that game's ROM (src/logos.cpp's combined_logo, its address named in
// roulette.c), in front of the window. One at a time, the screens never being up together. The picture is LOGO_DETAIL
// times as fine as the game's pixels, so it stays sharp at a high resolution.

#include "patches.h"

s32 combined_logo(s32 game, void* dst, s32 max_w, s32 max_h);
// src/logos.cpp's: the setup screens' backdrop in a game's colour, boards.c's func_8000B108_main telling
// it of the backdrop's model file once it is made.
void combined_menu_colour(s32 game, void* form);
__asm__(".globl combined_menu_colour\n combined_menu_colour = 0x8F000F68\n");
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
void* HuMemMemoryAllocPerm(u32 size);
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

// The shown logo's centre moved to (x, y).
void logo_title_move(s32 x, s32 y) {
    if (logo_group != -1) {
        func_80054904_main(logo_group, 0, (s16)x, (s16)y);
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
    if (size == 0) {
        return 0;
    }
    // The temp heap is 96 KB in all, too little for MP2's logo at the replay screen's size (play_again.c, 80-odd KB):
    // then the perm heap, where MP3 reads its own sprites' files. Either is freed the same way.
    data = HuMemMemoryAllocTemp(size);
    if (data == NULL && (data = HuMemMemoryAllocPerm(size)) == NULL) {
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

// The page tabs (the menus' chosen look), in place of the page window: the page's game's logo on a big lit tab at
// (TAB_X, y), the previous page's and next page's games' on small dim tabs either side (left or right 0: none), and the
// L and R buttons' badges at the ends; when the game has more than one page (pages > 1), a dot under its logo for
// each, page's filled. src/logos.cpp's combined_logo_tab draws each.
s32 combined_logo_tab(s32 kind, void* dst, s32 look, s32 detail);
__asm__(".globl combined_logo_tab\n combined_logo_tab = 0x8F000F6C\n");
// MP3's native (its patches/syms.ld): told another row for its key than the last time, the engine unpairs what this
// game frame draws from the frame before.
void recomp_hud_cursor_at(u32 key, s32 row);

#define TAB_X 160
#define TAB_SIDE 97  // the dim tabs' centres from the lit one's
#define TAB_BADGE 147 // the L and R badges'
#define TAB_L 4
#define TAB_R 5
#define TABS 5

static s16 tab_group = -1;
static s32 tabs_shown;  // how many times they were
static s16 tab_anims[TABS] = { -1, -1, -1, -1, -1 };

void logo_tabs_hide(void) {
    s32 i;

    if (tab_group != -1) {
        HuSprGrpKill(tab_group);
        tab_group = -1;
    }
    for (i = 0; i < TABS; i++) {
        if (tab_anims[i] != -1) {
            HuSprKill(tab_anims[i]);
            tab_anims[i] = -1;
        }
    }
}

static s16 tab_anim(s32 kind, s32 look) {
    s32 size = combined_logo_tab(kind, NULL, look, LOGO_DETAIL);
    u8* data;
    s16 anim;

    if (size == 0 || (data = HuMemMemoryAllocTemp(size)) == NULL) {
        return -1;
    }
    combined_logo_tab(kind, data, look, LOGO_DETAIL);
    anim = func_80055810_main(data);
    HuMemMemoryFreeTemp(data);
    return anim;
}

// 1 if shown; 0 if the lit tab couldn't be made (then the caller shows its window).
// The tabs are new sprites, in the last ones' places. The game frame they come in is unpaired from the one before
// (recomp_hud_cursor_at, a new row each time): RT64 paired strips of them with strips of the last tabs, and in the frames
// between, the lit logo had gaps through it, or a dim tab that changed sides slid across it in bands (#777).
s32 logo_tabs_show(s32 left, s32 game, s32 right, s32 pages, s32 page, s32 y) {
    s32 kinds[TABS];
    s32 xs[TABS];
    s32 n = 0;
    s32 made;
    s32 i;

    logo_tabs_hide();
    tab_anims[0] = tab_anim(game, 1 | ((pages & 0xFF) << 8) | ((page & 0xFF) << 16));
    if (tab_anims[0] == -1) {
        return 0;
    }
    kinds[n] = game;
    xs[n++] = TAB_X;
    if (left != 0) {
        kinds[n] = left;
        xs[n++] = TAB_X - TAB_SIDE;
    }
    if (right != 0) {
        kinds[n] = right;
        xs[n++] = TAB_X + TAB_SIDE;
    }
    kinds[n] = TAB_L;
    xs[n++] = TAB_X - TAB_BADGE;
    kinds[n] = TAB_R;
    xs[n++] = TAB_X + TAB_BADGE;
    for (i = 1, made = 1; i < n; i++) { // a dim tab or badge not made: the strip without it
        if ((tab_anims[made] = tab_anim(kinds[i], 0)) != -1) {
            xs[made++] = xs[i];
        }
    }
    n = made;
    tab_group = HuSprGrpCreate(n, 0);
    if (tab_group == -1) {
        logo_tabs_hide();
        return 0;
    }
    for (i = 0; i < n; i++) {
        func_80055024_main(tab_group, i, tab_anims[i], 0);
        HuSprPriSet(tab_group, i, LOGO_PRIORITY);
        func_80054904_main(tab_group, i, (s16)xs[i], (s16)y);
        HuSprScaleSet(tab_group, i, 1.0f / LOGO_DETAIL, 1.0f / LOGO_DETAIL);
    }
    recomp_hud_cursor_at((u32)tab_anims, ++tabs_shown);
    return 1;
}
