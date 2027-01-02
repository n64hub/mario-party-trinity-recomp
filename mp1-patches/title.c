// MP1's title (overlay 0x81) and opening (0x61) as the combined program starts with them (src/combined.cpp's
// combined_mp1_title, #1182).
//
// The title's picture, one of MP1's seven, is 4:3, and MP1's own patches carry its edge's colours out to a wide window's
// sides. Here it is drawn with its sides painted on from clean parts of itself (src/title_pictures.cpp): as sprites side
// by side, each narrow enough that the engine doesn't take it for a picture to stretch over the window, in the 16 places
// the game has for such pictures (func_8004F628's), so that its own func_80050338 takes them all away. The logo, PRESS
// START and the copyright are the game's own, at their places in 4:3.

#include "patches.h"
#include "../lib/mario-party-engine/patches/board_back.h"

s32 combined_title_piece(s32 picture, s32 piece, void* dst);
__asm__(".globl combined_title_piece\n combined_title_piece = 0x8F00106C\n");
void recomp_hud_picture_sides(s32 sides);

void func_8004F548(void);
s16 func_8004F628(s32 file, s16 prio, s16 x, s16 y);
void func_80050338(void);
s32 func_800141FC(s16 pad); // 1 where a controller is
void func_800FB91C_OpeningScene(void);

#define WINNER (*(s8*)0x800ED146)         // the last party's, whose picture the title is; -1 none
#define EVERYONE 6                        // the picture with none
#define PICTURE_FILES ((s32*)0x800C5250)  // the seven pictures
#define PICTURE (*(s32*)0x800C526C)       // the place of the title's, -1 none
#define PICTURE_PRIO 0xA
typedef struct {
    s16 group;
    s16 sprite;
} Place;
#define PLACES ((Place*)0x800D8220)
#define PLACE_COUNT 16
#define SIDES_BLACK 0

// src/logos.cpp's combined_title_piece: this many pieces this wide, the 4:3 picture in the middle of them.
#define PIECES 8
#define PIECE_W 108

// func_8004F628, for a picture of src/logos.cpp's and not a file. Its place, -1 if it couldn't be made.
static s32 piece_shown(s32 picture, s32 piece, s16 x) {
    s32 size = combined_title_piece(picture, piece, NULL);
    s32 place;
    s16 group;
    s16 sprite;
    void* data;

    for (place = 0; place < PLACE_COUNT && PLACES[place].group != -1; place++) {
    }
    if (size <= 0 || place == PLACE_COUNT || (data = MallocTemp(size)) == NULL) {
        return -1;
    }
    combined_title_piece(picture, piece, data);
    sprite = func_800678A4(data);
    DataClose(data);
    if (sprite == -1) {
        return -1;
    }
    group = func_80064EF4(1, 5);
    func_80067208(group, 0, sprite, 0);
    func_800672B0(group, 0, 1);
    func_80067384(group, 0, PICTURE_PRIO);
    func_800674BC(group, 0, 0x1000);
    func_80066DC4(group, 0, x, SCREEN_HEIGHT / 2);
    func_800674BC(group, 0, 0x4000);
    PLACES[place].group = group;
    PLACES[place].sprite = sprite;
    return place;
}

// The title's picture, by the winner. Returns its group: the title keeps it, and fades the picture by it.
RECOMP_PATCH s16 func_80050288(void) {
    s32 picture = WINNER;
    s32 i;

    if (picture == -1) {
        picture = EVERYONE;
    }
    func_8004F548();
    if (PICTURE != -1) {
        func_80050338();
    }
    for (i = 0; i < PIECES; i++) {
        s32 place = piece_shown(picture, i, SCREEN_WIDTH / 2 + (2 * i + 1 - PIECES) * PIECE_W / 2);

        if (place < 0) {
            break;
        }
        PICTURE = place;
    }
    if (i == PIECES) {
        // The whole window is the picture's (MP1's patches have the title at 4:3, its edges carried out).
        board_back_scene_widest(0.0f);
        recomp_hud_picture_sides(SIDES_BLACK);
        return PLACES[PICTURE].group;
    }
    // Its pieces couldn't be made: the game's own.
    func_80050338();
    PICTURE = func_8004F628(PICTURE_FILES[picture], PICTURE_PRIO, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    func_800674BC(PLACES[PICTURE].group, 0, 0x4000);
    return PLACES[PICTURE].group;
}

// The game hides, shows and fades the title's picture as one sprite: so for all its pieces, which are the only ones in
// the places while it's up (func_8004F548 empties them).
#define SPRITE_HIDDEN 0x8000

RECOMP_PATCH void func_80050368(void) {
    s32 i;

    for (i = 0; i < PLACE_COUNT && PLACES[i].group != -1; i++) {
        func_800674BC(PLACES[i].group, 0, SPRITE_HIDDEN);
    }
}

RECOMP_PATCH void func_8005038C(void) {
    s32 i;

    for (i = 0; i < PLACE_COUNT && PLACES[i].group != -1; i++) {
        func_80067480(PLACES[i].group, 0, SPRITE_HIDDEN);
    }
}

typedef struct {
    u8 unk_00[0x28];
    s16 alpha;
} SpriteMember;
typedef struct {
    u8 unk_00[0xC];
    SpriteMember* members[1];
} SpriteGroup;
#define SPRITE_GROUPS ((SpriteGroup**)0x800EE330)

RECOMP_PATCH void func_8006752C(s16 group, s16 member, u16 alpha) {
    s32 i;

    SPRITE_GROUPS[group]->members[member]->alpha = alpha;
    if (PICTURE != -1 && group == PLACES[PICTURE].group) {
        for (i = 0; i < PLACE_COUNT && PLACES[i].group != -1; i++) {
            SPRITE_GROUPS[PLACES[i].group]->members[0]->alpha = alpha;
        }
    }
}

// The opening, cut short: the game's, which only Start did, and of the first controller there alone. A does too.
#define SKIP_LOCKED (*(u8*)0x800C572F)
#define PADS_PRESSED ((u16*)0x800F5460)
#define BUTTONS_SKIP 0x9000 // A, Start
#define OPENING_SCENES (*(Process**)0x800FD734)
#define OPENING_OVER (*(s32*)0x800FD738) // and it sets this itself at its end

RECOMP_PATCH void func_800FB97C_OpeningScene(omObjData* object) {
    s32 skipped = FALSE;
    s32 i;

    if (func_80072718()) {
        return;
    }
    if (!SKIP_LOCKED) {
        object->rot.x -= 1.0f;
        for (i = 0; i < 4; i++) {
            if (func_800141FC(i) && (PADS_PRESSED[i] & BUTTONS_SKIP)) {
                OPENING_OVER = TRUE;
                skipped = TRUE;
                break;
            }
        }
    }
    if (!OPENING_OVER) {
        return;
    }
    if (skipped) {
        func_80072724(0, 0, 0);
        func_800601D4(0x50);
        func_800726AC(0, 0x28);
    } else {
        func_80072724(0xFF, 0xFF, 0xFF);
    }
    ((u16*)OPENING_SCENES)[0x1E / 2] &= 0xFFFE;
    EndProcess(OPENING_SCENES);
    object->func_ptr = func_800FB91C_OpeningScene;
}
