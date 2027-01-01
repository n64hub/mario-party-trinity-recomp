// The status panels of MP1's scenes on a board (src/54120.c's, its four corners' faces, coins and Stars) as MP3's, which
// the board shows outside them: MP3's pictures, laid out as MP3's (its 106A50.c), with the items its players hold
// (docs/decisions.md 60). MP1's code goes on moving, hiding and flashing them: only their making, their numbers, their
// colours and their end are replaced here.
//
// A panel is a sprite group whose sprite 0, the back, the others are placed from. MP1's has 11: 0 the back, 1 the face,
// 2 the coin, 3 the Star, 4 to 6 the coins' digits, 7 and 8 the Stars', 9 COM, 10 the place. 11 to 13 here are the
// items, as in MP3's.
#include "patches.h"

// src/combined.cpp's.
s32 combined_panel_file(s32 file);
__asm__(".globl combined_panel_file\n combined_panel_file = 0x8F000F00\n");
s32 combined_panel_face(s32 character);
__asm__(".globl combined_panel_face\n combined_panel_face = 0x8F000F04\n");
s32 combined_panel_item(s32 character, s32 n);
__asm__(".globl combined_panel_item\n combined_panel_item = 0x8F000F08\n");

void func_80067284(s16, s32, f32);
void func_80054758(s32, s32, s32);
void func_80053520(s32);
void func_800546B4(s32, s32);

typedef struct {
    s8 rank;       // the place shown, -1 the player's own
    u8 spin[2];    // frames the coin and the Star still turn
    u8 color;
    u8 face;       // the face's frame, which MP1's scenes set and MP3's one-frame faces have no use for
    u8 hidden;     // bit 0
    s16 group;
    s16 back;      // the pictures: the back's, and below the others'
    s16 moving;    // frames left of a move; 0 there, -1 and -2 at rest
    f32 x, y;
    f32 to_x, to_y;
    f32 speed_x, speed_y;
    f32 accel_x, accel_y;
    void* pulse;
    s16 face_anim;
    s16 icons[2];
    s16 digits;
    s16 ranks;
    s16 com;       // -1 none
    s16 shown[2];  // the coins and Stars shown
} Panel;

#define PANELS ((Panel*)0x800D83A8)
#define PANEL_OBJECTS ((void**)0x800D84D0)    // a player's count of coins under way
#define PANEL_PLACES ((s16(*)[2])0x800C54D8)
#define PANEL_COLORS ((u8(*)[3])0x800C55B8)
#define PANEL_SCALES ((f32*)0x800C5654)       // each sprite's, which a pulse goes from and back to
#define PAUSED (*(s8*)0x800F384E)
// The two players the panels are down to, -1 for all four.
#define ONLY_A (*(s32*)0x800C54D0)
#define ONLY_B (*(s32*)0x800C54D4)
// The VS between two panels: its group (-1 none), size, frames left of its move, place, speed and acceleration.
#define VS_GROUP (*(s16*)0x800D84A8)
#define VS_SCALE (*(f32*)0x800D84AC)
#define VS_PLACE ((f32*)0x800D84B0)
#define VS_SPEED ((f32*)0x800D84B8)
#define VS_ACCEL ((f32*)0x800D84C0)
#define VS_MOVING (*(s16*)0x800D84C8)

#define HIDDEN 0x8000
#define SPRITES 14
#define FIRST_ITEM 11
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
    { -45, 0 },
};
static const s8 item_x[ITEMS] = { 3, 20, 37 };
// By where a panel stands, not whose it is: Chance Time puts the one who gives at the top and the one who gets at the
// bottom.
#define LOWER_Y 100
#define ITEM_Y(player) (PANELS[player].to_y < LOWER_Y ? 23 : -23)

// Its colours that aren't MP1's own: before a turn's space, blue, red, yellow, green.
static const u8 colors[5][3] = {
    { 0x50, 0x50, 0x50 }, { 0x1A, 0x84, 0xFF }, { 0xFF, 0x1A, 0x2D }, { 0xFF, 0xFF, 0x00 }, { 0x1A, 0xFF, 0x5F },
};

// The pictures of the items a panel was made with, and which items they are; the item each of its places shows.
NETPLAY_STATE static s16 item_anims[4][ITEMS] = { { 0 } };
NETPLAY_STATE static s8 item_ids[4][ITEMS] = { { 0 } };
NETPLAY_STATE static s8 items_shown[4][ITEMS] = { { 0 } };

static s16 panel_anim_of(s32 file) {
    void* data = DataRead(file);
    s16 anim = func_800678A4(data);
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
    func_80067208(group, sprite, anim, 0);
    func_80067384(group, sprite, priority);
    func_800674BC(group, sprite, attributes);
    if (sprite < FIRST_ITEM) {
        func_80066DC4(group, sprite, offsets[sprite][0], offsets[sprite][1]);
    } else {
        func_80066DC4(group, sprite, item_x[sprite - FIRST_ITEM], ITEM_Y(player));
    }
}

static void panel_frame_set(s16 group, s32 sprite, s32 frame) {
    func_800672DC(group, sprite, frame, 0);
    func_800672B0(group, sprite, 1);
}

// The items as the player holds them now: one a scene uses goes as it is used, and those after it move up.
static void panel_items_update(s32 player) {
    s16 group = PANELS[player].group;
    s32 n, i;
    for (n = 0; n < ITEMS; n++) {
        s32 item = combined_panel_item(GwPlayer[player].character, n);
        if (item != items_shown[player][n]) {
            items_shown[player][n] = NO_ITEM;
            for (i = 0; i < ITEMS && item != NO_ITEM; i++) {
                if (item_ids[player][i] == item) {
                    panel_sprite_set(player, FIRST_ITEM + n, item_anims[player][i], PRIORITY(player) - 2, 0);
                    func_800672B0(group, FIRST_ITEM + n, 0);
                    items_shown[player][n] = item;
                    break;
                }
            }
        }
        func_80066DC4(group, FIRST_ITEM + n, item_x[n], ITEM_Y(player));
        if (items_shown[player][n] == NO_ITEM) {
            func_800674BC(group, FIRST_ITEM + n, HIDDEN);
        } else {
            func_80067480(group, FIRST_ITEM + n, HIDDEN);
        }
    }
}

// MP1 stands a panel's back 48 and 16 from its place, MP3 56 and 19, and MP3's corners are its own, so the corners and
// the places off the screen's sides a panel comes from are moved to where MP3's back stands. By value: once moved, a
// place is none of these. The places of MP1's own layouts (8 to 12, 28 on) stay.
static void panel_places_set(void) {
    s32 i;
    for (i = 0; i < 28; i++) {
        s16* place = PANEL_PLACES[i];
        if (i >= 8 && i < 13) {
            continue;
        }
        place[0] = place[0] == 24 ? 32 : place[0] == 200 ? 199 : place[0] == -192 ? -216 : place[0] == 416 ? 440 : place[0];
        place[1] = place[1] == 16 ? 19 : place[1] == 192 ? 189 : place[1];
    }
}

// A player's panel made.
RECOMP_PATCH void func_800543D8(s32 player) {
    Panel* panel = &PANELS[player];
    s32 priority = PRIORITY(player);
    s16 group;
    s32 i;

    panel_places_set();
    // The coin and the Star are drawn at their own size, where MP1's were at half.
    PANEL_SCALES[2] = PANEL_SCALES[3] = 1.0f;

    panel->spin[0] = panel->spin[1] = 0;
    panel->shown[0] = GwPlayer[player].coins;
    panel->shown[1] = GwPlayer[player].stars;
    panel->hidden = 0;
    panel->rank = -1;

    panel->group = group = func_80064EF4(SPRITES, 5);
    panel->back = panel_anim_of(combined_panel_file(FILE_BACK));
    panel_sprite_set(player, 0, panel->back, priority, 0x1000);
    func_800546B4(player, GwPlayer[player].turn_status);
    func_80054758(player, PANEL_PLACES[player][0], PANEL_PLACES[player][1]);

    panel->face_anim = panel_anim_of(combined_panel_face(GwPlayer[player].character));
    panel_sprite_set(player, 1, panel->face_anim, priority, 0);
    func_800672B0(group, 1, 0);

    panel->icons[0] = panel_anim_of(combined_panel_file(FILE_COIN));
    panel->icons[1] = panel_anim_of(combined_panel_file(FILE_STAR));
    for (i = 0; i < 2; i++) {
        panel_sprite_set(player, 2 + i, panel->icons[i], priority, 0x1000);
        func_80067284(group, 2 + i, 0.0f);
    }

    panel->digits = panel_anim_of(combined_panel_file(FILE_DIGITS));
    for (i = 4; i <= 8; i++) {
        panel_sprite_set(player, i, panel->digits, priority, 0);
        panel_frame_set(group, i, 10);
        func_800674F4(group, i, 0xFF, 0xFF, 0xFF);
    }

    panel->ranks = panel_anim_of(combined_panel_file(FILE_RANKS));
    panel_sprite_set(player, 10, panel->ranks, priority - 1, 0);
    panel_frame_set(group, 10, 0);

    panel->com = panel_anim_of(combined_panel_file(FILE_COM));
    panel_sprite_set(player, 9, panel->com, priority - 2, 0);
    func_800672B0(group, 9, 1);
    if (!(GwPlayer[player].flags & 1)) {
        func_800674BC(group, 9, HIDDEN);
    }

    for (i = 0; i < ITEMS; i++) {
        s32 item = combined_panel_item(GwPlayer[player].character, i);
        item_ids[player][i] = item;
        items_shown[player][i] = NO_ITEM;
        item_anims[player][i] = item == NO_ITEM ? NO_ANIM : panel_anim_of(combined_panel_file(panel_item_file(item)));
        // A sprite needs a picture, hidden or not.
        panel_sprite_set(player, FIRST_ITEM + i, item == NO_ITEM ? panel->ranks : item_anims[player][i], priority - 2, HIDDEN);
        func_800672B0(group, FIRST_ITEM + i, 0);
    }

    func_80053520(player);
    panel_items_update(player);
    PANEL_OBJECTS[player] = NULL;
    panel->pulse = NULL;
}

// Its end.
RECOMP_PATCH void func_8005456C(s32 player) {
    Panel* panel = &PANELS[player];
    s32 i;

    func_80067704(panel->face_anim);
    func_80067704(panel->icons[0]);
    func_80067704(panel->icons[1]);
    func_80067704(panel->digits);
    func_80067704(panel->ranks);
    if (panel->com != NO_ANIM) {
        func_80067704(panel->com);
    }
    for (i = 0; i < ITEMS; i++) {
        if (item_anims[player][i] != NO_ANIM) {
            func_80067704(item_anims[player][i]);
            item_anims[player][i] = NO_ANIM;
        }
        item_ids[player][i] = items_shown[player][i] = NO_ITEM;
    }
    func_80064D38(panel->group);
    func_80067704(panel->back);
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
RECOMP_PATCH void func_800546B4(s32 player, s32 color) {
    const u8* rgb = color >= 0 && color < 5 ? colors[color] : PANEL_COLORS[color];
    func_800674F4(PANELS[player].group, 0, rgb[0], rgb[1], rgb[2]);
    PANELS[player].color = color;
}

// Its numbers and place.
RECOMP_PATCH void func_80053520(s32 player) {
    Panel* panel = &PANELS[player];
    s16 group = panel->group;
    s16 have[2];
    s32 digits[3];
    s32 i;

    have[0] = GwPlayer[player].coins;
    have[1] = GwPlayer[player].stars;

    // Two digits stand by the x (frame 10); a third takes its place.
    digits[0] = have[0] / 100;
    digits[1] = have[0] / 10 % 10;
    digits[2] = have[0] % 10;
    if (digits[0] == 0 && digits[1] == 0) {
        func_800674BC(group, 6, HIDDEN);
        digits[1] = digits[2];
    } else {
        func_80067480(group, 6, HIDDEN);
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
                func_80067284(group, 2 + i, 1.0f);
                panel->spin[i] = 15;
            }
        }
        if (panel->spin[i] != 0) {
            panel->spin[i]--;
            if (panel->spin[i] == 0 && (i != 0 || PANEL_OBJECTS[player] == NULL)) {
                func_800672DC(group, 2 + i, 0, 0);
                func_80067284(group, 2 + i, 0.0f);
                func_800672B0(group, 2 + i, 1);
            }
        }
        panel->shown[i] = have[i];
    }

    panel_frame_set(group, 10, panel->rank == -1 ? func_8004FEBC(player) : panel->rank);
    if (_CheckFlag(0x2C)) {
        func_800674BC(group, 7, HIDDEN);
        func_800674BC(group, 8, HIDDEN);
        func_800674BC(group, 3, HIDDEN);
    }
}

// The process that keeps them, a frame a turn of its loop.
RECOMP_PATCH void func_80053A1C(void) {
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
                        func_800674BC(group, i, HIDDEN);
                    }
                    continue;
                }
                for (i = 0; i < FIRST_ITEM; i++) {
                    func_80067480(group, i, HIDDEN);
                }
                if (!(GwPlayer[player].flags & 1)) {
                    func_800674BC(group, 9, HIDDEN);
                }
                func_80053520(player);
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
                func_80066DC4(group, 0, (s32)(panel->x + 0.5f) + 0x30, (s32)(panel->y + 0.5f) + 0x10);
            }

            if (VS_GROUP != -1) {
                VS_SCALE += 0.1f;
                if (VS_SCALE > 1.0f) {
                    VS_SCALE = 1.0f;
                }
                func_80067354(VS_GROUP, 0, VS_SCALE, VS_SCALE);
                if (VS_MOVING > 0) {
                    VS_MOVING--;
                    VS_PLACE[0] += VS_SPEED[0];
                    VS_PLACE[1] += VS_SPEED[1];
                    VS_SPEED[0] += VS_ACCEL[0];
                    VS_SPEED[1] += VS_ACCEL[1];
                    func_80066DC4(VS_GROUP, 0, (s16)VS_PLACE[0], (s16)VS_PLACE[1]);
                }
            }
        }
        HuPrcVSleep();
    }
}
