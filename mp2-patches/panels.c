// The status panels of MP2's scenes on a board (its four corners' faces, coins and Stars) as MP3's, which the board shows
// outside them: MP3's pictures, laid out as MP3's (its 106A50.c), with the items its players hold (docs/decisions.md
// 61), as mp1-patches/panels.c does for MP1's. MP2's code goes on moving, hiding and flashing them: only their pictures,
// their making, their numbers, their colours and their end are replaced here.
//
// A panel is a sprite group whose sprite 0, the back, the others are placed from. MP2's has 12: 0 the back, 1 the face,
// 2 the coin, 3 the Star, 4 to 6 the coins' digits, 7 and 8 the Stars', 9 COM, 10 the place, 11 the one item its players
// can hold. The items here are 12 to 14, and 11 is never shown: MP2's Bowser pulses the first 12 of a panel, which would
// have pulsed the first of the items alone.
#include "patches.h"
#include "game/data.h"

// src/combined.cpp's.
s32 combined_panel_file(s32 file);
__asm__(".globl combined_panel_file\n combined_panel_file = 0x8F000F00\n");
s32 combined_panel_face(s32 character);
__asm__(".globl combined_panel_face\n combined_panel_face = 0x8F000F04\n");
s32 combined_panel_item(s32 character, s32 n);
__asm__(".globl combined_panel_item\n combined_panel_item = 0x8F000F08\n");

s16 SprCreate(s16 count, u16 priority);
void SprKill(s16 group);
s16 SprAnimRead(void* data);
void SprAnimKill(s16 anim);
void SprAnimSet(s16 group, s16 sprite, s16 anim, u16 frame);
void SprPrioSet(s16 group, s16 sprite, u16 priority);
void SprAttrSet(s16 group, s16 sprite, u16 attributes);
void SprAttrReset(s16 group, s16 sprite, u16 attributes);
void SprPosSet(s16 group, s16 sprite, s16 x, s16 y);
void SprScaleSet(s16 group, s16 sprite, f32 x, f32 y);
void func_8008221C_82E1C(s16 group, s16 sprite, f32 speed);
void func_8008225C_82E5C(s16 group, s16 sprite, u16 mode);
void func_800822A8_82EA8(s16 group, s16 sprite, u16 frame, u16 wait);
void func_80082450_83050(s16 group, s16 sprite, u8 r, u8 g, u8 b);
void omDelObj(void*);
s32 func_80059FD0_5ABD0(s32 player);
void func_800600F8_60CF8(s32 player, s16 x, s16 y);
void func_80060034_60C34(s32 player, s32 color);
void func_8005E7B0_5F3B0(s32 player);

typedef struct {
    s8 state;      // always 0: 1, a panel of a text, is set by nothing in the game
    s8 rank;       // the place shown, -1 the player's own
    u8 spin[2];    // frames the coin and the Star still turn
    u8 color;
    u8 face;
    u8 hidden;     // bit 0
    s16 group;
    s16 unk_0A;
    s16 moving;    // frames left of a move; 0 there, -1 and -2 at rest
    f32 x, y;
    f32 to_x, to_y;
    f32 speed_x, speed_y;
    f32 accel_x, accel_y;
    void* pulse;
    s16 unk_34[3];
    s16 digits;
    s16 unk_3C[4];
    s16 shown[2];  // the coins and Stars shown
} Panel;

// The pictures the four share, loaded before them and let go after them.
typedef struct {
    s16 back;
    s16 faces[4];
    s16 icons[2];  // the coin and the Star
    s16 unk_0E;
    s16 ranks;
    s16 com;
    s16 item;      // MP2's one item's
} Pictures;

#define PANELS ((Panel*)0x80101510)
#define PICTURES ((Pictures*)0x800E1D28)
#define PANEL_OBJECTS ((void**)0x800E1D48)    // a player's count of coins under way
#define PANEL_PLACES ((s16(*)[2])0x800CC99C)
#define PANEL_COLORS ((u8(*)[3])0x800CCA7C)
#define PAUSED (*(s8*)0x800FDC9C)
// The scene playing.
#define OVERLAY (*(s32*)0x800FA63C)
#define LAST_5_TURNS 0x40
// The two players the panels are down to, -1 for all four.
#define ONLY_A (*(s32*)0x800CC990)
#define ONLY_B (*(s32*)0x800CC994)
// The VS between two panels: its group (-1 none), size, frames left of its move, place, speed and acceleration.
#define VS_GROUP (*(s16*)0x800E1D3E)
#define VS_SCALE (*(f32*)0x800E1D44)
#define VS_PLACE ((f32*)0x800FC9EC)
#define VS_SPEED ((f32*)0x800FD854)
#define VS_ACCEL ((f32*)0x800FC990)
#define VS_MOVING (*(s16*)0x800FA604)

#define HIDDEN 0x8000
#define SPRITES 15
#define MP2_ITEM 11
#define FIRST_ITEM 12
#define ITEMS 3
#define NO_ITEM (-1)
#define NO_ANIM (-1)
// A sprite's place in the order drawn, a larger one further back: MP3's.
#define PRIORITY(player) ((player) * 5 + 0x4790)

// MP3's files.
#define FILE_DIGITS 0x1300CF
#define FILE_COM 0x1300D1
#define FILE_BACK 0x13010F
#define FILE_RANKS 0x130110
#define FILE_STAR 0x130111
#define FILE_COIN 0x130112
#define FILE_ITEMS 0x1301A2       // the first 15 items'
#define FILE_LATER_ITEMS 0x1301B2 // 15 to 18's
#define FILE_BOMB 0x1301AF        // Trinity's Bowser Bomb's (mp3-patches/bowser_bomb.c)
#define BOMB_ITEM 20
#define PARTY_ITEM(item) ((item) >= 40 && (item) <= 44) // mp3-patches/party_items.h's
#define FILE_PARTY_ITEMS 0x13FF00 // by the item: src/combined.cpp's, no files of MP3's

// Where each sprite stands from the back, MP3's; the items' rows above a lower panel and below an upper one (ITEM_Y).
static const s8 offsets[FIRST_ITEM][2] = {
    { 0, 0 }, { 0, 0 }, { 3, 7 }, { 3, -9 }, { 16, 10 }, { 26, 10 }, { 36, 10 }, { 16, -6 }, { 26, -6 }, { -20, 14 },
    { -45, 0 }, { 0, 0 },
};
static const s8 item_x[ITEMS] = { 3, 20, 37 };
// By where a panel stands, not whose it is: Chance Time puts the one who gives at the top and the one who gets at the
// bottom. Last 5 Turns stacks the four by place at the left, close enough that a row above one would stand among those
// of the one over it: all below there.
#define LOWER_Y 100
#define ITEM_Y(player) (PANELS[player].to_y < LOWER_Y || OVERLAY == LAST_5_TURNS ? 23 : -23)

// Its colours that aren't MP2's own: before a turn's space, blue, red, yellow, green.
static const u8 colors[5][3] = {
    { 0x50, 0x50, 0x50 }, { 0x1A, 0x84, 0xFF }, { 0xFF, 0x1A, 0x2D }, { 0xFF, 0xFF, 0x00 }, { 0x1A, 0xFF, 0x5F },
};

// The items each player held as the pictures were loaded, their pictures, and the item each of a panel's places shows.
// The pictures go with the shared ones, not a panel's: Chance Time ends only the panels of its two players.
PATCH_STATE static s16 item_anims[4][ITEMS] = { { 0 } };
PATCH_STATE static s8 item_ids[4][ITEMS] = { { 0 } };
PATCH_STATE static s8 items_shown[4][ITEMS] = { { 0 } };

static s16 panel_anim_of(s32 file) {
    void* data = DataRead(file);
    s16 anim = SprAnimRead(data);
    DataClose(data);
    return anim;
}

static s32 panel_item_file(s32 item) {
    if (item == BOMB_ITEM) {
        return FILE_BOMB;
    }
    if (item >= 15 && item <= 18) {
        return FILE_LATER_ITEMS + item - 15;
    }
    if (PARTY_ITEM(item)) {
        return FILE_PARTY_ITEMS + item;
    }
    return FILE_ITEMS + (item >= 0 && item < 15 ? item : 0);
}

static void panel_sprite_set(s32 player, s32 sprite, s16 anim, s32 priority, s32 attributes) {
    s16 group = PANELS[player].group;
    SprAnimSet(group, sprite, anim, 0);
    SprPrioSet(group, sprite, priority);
    SprAttrSet(group, sprite, attributes);
    if (sprite < FIRST_ITEM) {
        SprPosSet(group, sprite, offsets[sprite][0], offsets[sprite][1]);
    } else {
        SprPosSet(group, sprite, item_x[sprite - FIRST_ITEM], ITEM_Y(player));
    }
}

static void panel_frame_set(s16 group, s32 sprite, s32 frame) {
    func_800822A8_82EA8(group, sprite, frame, 0);
    func_8008225C_82E5C(group, sprite, 1);
}

// The items as the player holds them now: one a scene uses goes as it is used, and those after it move up.
static void panel_items_update(s32 player) {
    s16 group = PANELS[player].group;
    s32 n, i;
    for (n = 0; n < ITEMS; n++) {
        s32 item = combined_panel_item(gPlayers[player].character, n);
        if (item != items_shown[player][n]) {
            items_shown[player][n] = NO_ITEM;
            for (i = 0; i < ITEMS && item != NO_ITEM; i++) {
                if (item_ids[player][i] == item) {
                    panel_sprite_set(player, FIRST_ITEM + n, item_anims[player][i], PRIORITY(player) - 2, 0);
                    func_8008225C_82E5C(group, FIRST_ITEM + n, 0);
                    items_shown[player][n] = item;
                    break;
                }
            }
        }
        SprPosSet(group, FIRST_ITEM + n, item_x[n], ITEM_Y(player));
        if (items_shown[player][n] == NO_ITEM) {
            SprAttrSet(group, FIRST_ITEM + n, HIDDEN);
        } else {
            SprAttrReset(group, FIRST_ITEM + n, HIDDEN);
        }
    }
}

// MP2 stands a panel's back as far from its place as MP3 does, 56 and 19, and its corners are MP3's but for the right
// ones, 7 to the left. By value: once moved, a place is not this one. The places of MP2's own layouts (4 on) stay.
static void panel_places_set(void) {
    s32 i;
    for (i = 1; i < 4; i += 2) {
        if (PANEL_PLACES[i][0] == 184) {
            PANEL_PLACES[i][0] = 191;
        }
    }
}

// The pictures loaded.
RECOMP_PATCH void func_8005FAB4_606B4(void) {
    s32 player, i;

    PICTURES->back = panel_anim_of(combined_panel_file(FILE_BACK));
    for (player = 0; player < 4; player++) {
        PICTURES->faces[player] = panel_anim_of(combined_panel_face(gPlayers[player].character));
        for (i = 0; i < ITEMS; i++) {
            s32 item = combined_panel_item(gPlayers[player].character, i);
            item_ids[player][i] = item;
            items_shown[player][i] = NO_ITEM;
            item_anims[player][i] = item == NO_ITEM ? NO_ANIM : panel_anim_of(combined_panel_file(panel_item_file(item)));
        }
    }
    PICTURES->icons[0] = panel_anim_of(combined_panel_file(FILE_COIN));
    PICTURES->icons[1] = panel_anim_of(combined_panel_file(FILE_STAR));
    PICTURES->ranks = panel_anim_of(combined_panel_file(FILE_RANKS));
    PICTURES->com = panel_anim_of(combined_panel_file(FILE_COM));
    PICTURES->item = PICTURES->ranks; // a sprite needs a picture, hidden or not
}

// The pictures let go.
RECOMP_PATCH void func_8005FC50_60850(void) {
    s32 player, i;

    SprAnimKill(PICTURES->back);
    for (player = 0; player < 4; player++) {
        SprAnimKill(PICTURES->faces[player]);
        for (i = 0; i < ITEMS; i++) {
            if (item_anims[player][i] != NO_ANIM) {
                SprAnimKill(item_anims[player][i]);
                item_anims[player][i] = NO_ANIM;
            }
            item_ids[player][i] = items_shown[player][i] = NO_ITEM;
        }
    }
    SprAnimKill(PICTURES->icons[0]);
    SprAnimKill(PICTURES->icons[1]);
    SprAnimKill(PICTURES->ranks);
    SprAnimKill(PICTURES->com);
}

// A player's panel made.
RECOMP_PATCH void func_8005FCE8_608E8(s32 player) {
    Panel* panel = &PANELS[player];
    s32 priority = PRIORITY(player);
    s16 group;
    s32 i;

    panel_places_set();

    panel->spin[0] = panel->spin[1] = 0;
    panel->shown[0] = gPlayers[player].coins;
    panel->shown[1] = gPlayers[player].stars;
    panel->hidden = 0;
    panel->rank = -1;
    panel->state = 0;

    panel->group = group = SprCreate(SPRITES, 5);
    panel_sprite_set(player, 0, PICTURES->back, priority, 0x1000);
    func_80060034_60C34(player, 0);
    func_800600F8_60CF8(player, PANEL_PLACES[player][0], PANEL_PLACES[player][1]);

    panel_sprite_set(player, 1, PICTURES->faces[player], priority, 0);
    func_8008225C_82E5C(group, 1, 0);

    for (i = 0; i < 2; i++) {
        panel_sprite_set(player, 2 + i, PICTURES->icons[i], priority, 0x1000);
        func_8008221C_82E1C(group, 2 + i, 0.0f);
    }

    panel->digits = panel_anim_of(combined_panel_file(FILE_DIGITS));
    for (i = 4; i <= 8; i++) {
        panel_sprite_set(player, i, panel->digits, priority, 0);
        panel_frame_set(group, i, 10);
        func_80082450_83050(group, i, 0xFF, 0xFF, 0xFF);
    }

    panel_sprite_set(player, 10, PICTURES->ranks, priority - 1, 0);
    panel_frame_set(group, 10, 0);

    panel_sprite_set(player, 9, PICTURES->com, priority - 2, 0);
    func_8008225C_82E5C(group, 9, 1);
    if (!(gPlayers[player].flags & 1)) {
        SprAttrSet(group, 9, HIDDEN);
    }

    panel_sprite_set(player, MP2_ITEM, PICTURES->item, priority - 2, HIDDEN);
    func_8008225C_82E5C(group, MP2_ITEM, 0);
    for (i = 0; i < ITEMS; i++) {
        s16 anim = item_anims[player][i];
        items_shown[player][i] = NO_ITEM;
        panel_sprite_set(player, FIRST_ITEM + i, anim == NO_ANIM ? PICTURES->ranks : anim, priority - 2, HIDDEN);
        func_8008225C_82E5C(group, FIRST_ITEM + i, 0);
    }

    func_8005E7B0_5F3B0(player);
    panel_items_update(player);
    PANEL_OBJECTS[player] = NULL;
    panel->pulse = NULL;
}

// Its end.
RECOMP_PATCH void func_8005FEDC_60ADC(s32 player) {
    Panel* panel = &PANELS[player];

    SprAnimKill(panel->digits);
    SprKill(panel->group);
    if (panel->pulse != NULL) {
        omDelObj(panel->pulse);
        panel->pulse = NULL;
    }
    if (PANEL_OBJECTS[player] != NULL) {
        omDelObj(PANEL_OBJECTS[player]);
        PANEL_OBJECTS[player] = NULL;
    }
}

// Its colour, by the space landed on (0 before) or a flash's.
RECOMP_PATCH void func_80060034_60C34(s32 player, s32 color) {
    const u8* rgb;

    if (player < 0 || player >= 4) {
        return;
    }
    rgb = color >= 0 && color < 5 ? colors[color] : PANEL_COLORS[color];
    func_80082450_83050(PANELS[player].group, 0, rgb[0], rgb[1], rgb[2]);
    PANELS[player].color = color;
}

// Its numbers and place.
RECOMP_PATCH void func_8005E7B0_5F3B0(s32 player) {
    Panel* panel = &PANELS[player];
    s16 group = panel->group;
    s16 have[2];
    s32 digits[3];
    s32 i;

    have[0] = gPlayers[player].coins;
    have[1] = gPlayers[player].stars;

    // Two digits stand by the x (frame 10); a third takes its place.
    digits[0] = have[0] / 100;
    digits[1] = have[0] / 10 % 10;
    digits[2] = have[0] % 10;
    if (digits[0] == 0 && digits[1] == 0) {
        SprAttrSet(group, 6, HIDDEN);
        digits[1] = digits[2];
    } else {
        SprAttrReset(group, 6, HIDDEN);
    }
    if (digits[0] == 0) {
        digits[0] = 10;
    }
    for (i = 0; i < 3; i++) {
        panel_frame_set(group, 4 + i, digits[i]);
    }
    if (have[1] >= 100) {
        panel_frame_set(group, 7, 9);
        panel_frame_set(group, 8, 9);
    } else {
        panel_frame_set(group, 7, have[1] >= 10 ? have[1] / 10 : 10);
        panel_frame_set(group, 8, have[1] % 10);
    }

    // The coin turns while coins come or go, the Star as one does.
    for (i = 0; i < 2; i++) {
        if (i == 0 ? PANEL_OBJECTS[player] != NULL : panel->shown[1] != have[1]) {
            if (panel->spin[i] == 0) {
                func_8008221C_82E1C(group, 2 + i, 1.0f);
                panel->spin[i] = 15;
            }
        }
        if (panel->spin[i] != 0) {
            panel->spin[i]--;
            if (panel->spin[i] == 0 && (i != 0 || PANEL_OBJECTS[player] == NULL)) {
                func_800822A8_82EA8(group, 2 + i, 0, 0);
                func_8008221C_82E1C(group, 2 + i, 0.0f);
                func_8008225C_82E5C(group, 2 + i, 1);
            }
        }
        panel->shown[i] = have[i];
    }

    panel_frame_set(group, 10, panel->rank == -1 ? func_80059FD0_5ABD0(player) : panel->rank);
    if (_CheckFlag(0xD)) {
        SprAttrSet(group, 7, HIDDEN);
        SprAttrSet(group, 8, HIDDEN);
        SprAttrSet(group, 3, HIDDEN);
    }
}

// The process that keeps them, a frame a turn of its loop.
RECOMP_PATCH void func_8005ED40_5F940(void) {
    s32 player, i;

    for (;;) {
        if (PAUSED == 0) {
            for (player = 0; player < 4; player++) {
                Panel* panel = &PANELS[player];
                s16 group = panel->group;
                if (ONLY_A != -1 && ONLY_B != -1 && player != ONLY_A && player != ONLY_B) {
                    continue;
                }
                if (panel->hidden & 1) {
                    for (i = 0; i < SPRITES; i++) {
                        SprAttrSet(group, i, HIDDEN);
                    }
                    continue;
                }
                for (i = 0; i < MP2_ITEM; i++) {
                    SprAttrReset(group, i, HIDDEN);
                }
                if (!(gPlayers[player].flags & 1)) {
                    SprAttrSet(group, 9, HIDDEN);
                }
                func_8005E7B0_5F3B0(player);
                panel_items_update(player);

                if (panel->moving > 0) {
                    panel->moving--;
                    panel->x += panel->speed_x;
                    panel->y += panel->speed_y;
                    panel->speed_x += panel->accel_x;
                    panel->speed_y += panel->accel_y;
                } else if (panel->moving == -1) {
                    panel->moving = -2;
                } else if (panel->moving != -2) {
                    panel->x = panel->to_x;
                    panel->y = panel->to_y;
                    panel->moving = -1;
                }
                SprPosSet(group, 0, (s32)(panel->x + 0.5f) + 0x38, (s32)(panel->y + 0.5f) + 0x13);
            }

            if (VS_GROUP != -1) {
                VS_SCALE += 0.1f;
                if (VS_SCALE > 1.0f) {
                    VS_SCALE = 1.0f;
                }
                SprScaleSet(VS_GROUP, 0, VS_SCALE, VS_SCALE);
                if (VS_MOVING > 0) {
                    VS_MOVING--;
                    VS_PLACE[0] += VS_SPEED[0];
                    VS_PLACE[1] += VS_SPEED[1];
                    VS_SPEED[0] += VS_ACCEL[0];
                    VS_SPEED[1] += VS_ACCEL[1];
                    SprPosSet(VS_GROUP, 0, (s16)VS_PLACE[0], (s16)VS_PLACE[1]);
                }
            }
        }
        HuPrcVSleep();
    }
}
