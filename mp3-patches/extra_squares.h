#ifndef __EXTRA_SQUARES_H__
#define __EXTRA_SQUARES_H__

#include "patches.h"
#include "skins.h"

// The character select's own additions, mp3-patches/extra_squares.c and mp3-patches/select_bar.c, on top of what MP3's
// patches/skins.h has of its tiles, cursors and labels, whose weak functions they have their own of.

#define EXTRAS_MAX 4 // with the game's 8 tiles skins.h's TILES_MOST
#define EXTRA_CODE 8 // the extra characters' numbers follow the game's
// The members of the screen's sprite group after skins.h's: the extra portraits between its arrows and its labels, and
// the bar's twelve, up to the 52 that MP3's us.toml has room for.
#define PORTRAITS_EXTRA 24
#define BANNER 40

// combined_select_label's kinds (src/select_extras.cpp).
enum {
    LABEL_EXPERIMENTAL, LABEL_LEFT, LABEL_MIDDLE, LABEL_RIGHT, LABEL_START, LABEL_PARTY_TITLE, LABEL_PARTY_NAME,
    LABEL_NEW_TITLE, LABEL_NEW_EXPERIMENTAL, LABEL_STATE
};
s32 combined_select_label(s32 kind, s32 what);
s32 mp3_label(s32 kind, s32 chr);

// The new characters show, or don't any more. 0 when somebody has picked one.
s32 squares_turn(void);
// Each frame.
void squares_step(void);

// The bar over the panel, with what is the whole party's.
s32 bar_make(s16 made);
s32 bar_open(void);
s32 bar_characters(void); // the new characters on or off; 0 when that can't be
void bar_step(s32 player);
void bar_fade(s32 alpha);
void bar_close(void);
f32 eased(f32 t); // 0 to 1, slow at both ends

#endif
