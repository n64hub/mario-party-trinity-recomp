// MP1's Boo on a board (overlay 0x65, the scene of his house, a Boo Bell and an Event Block's), with MP3's Boo Repellant
// (docs/decisions.md 60): a player he is sent to who holds one uses it without being asked, as in MP3. The little Boo
// brings the can and sprays him, he goes back with nothing, and the item is gone. The 50 coins a Star costs stay paid,
// as MP3 has it. It sounds as MP3's does too: MP3's effects, played by its own sound driver (combined_mp3_sound).
#include "patches.h"

// src/combined.cpp's (mp1-patches/panels.c names the first two's addresses).
s32 combined_panel_file(s32 file);
s32 combined_panel_item(s32 character, s32 n);
void combined_item_used(s32 character, s32 item);
__asm__(".globl combined_item_used\n combined_item_used = 0x8F000F0C\n");
void combined_mp3_sound(s32 fx, s32 stop);
__asm__(".globl combined_mp3_sound\n combined_mp3_sound = 0x8F000F20\n");

void func_800F7B54_UnknownBooStealScene(s32 kind, s32 target);
s32 func_800F7648_UnknownBooStealScene(s32 window, u8* choices);
s32 func_800F78E0_UnknownBooStealScene(s32 window, s32 kind, u8* choices);
void func_8004DBD4(s32 window, s32 player);

#define BOO_REPELLANT 12

// The overlay's: which of its answers was "See Map" (1 the first window's, kind + 2 the second's), the player whose
// Boo it is, his place at each board's house, Boo himself, and who the other three are by player.
#define SEE_MAP (*(s32*)0x800F93D4)
#define BOO_PLACES ((f32(*)[3])0x800F9400)
#define OTHERS ((u8(*)[3])0x800F94C0)
#define BOO_BOARD (*(u8*)0x800F9600)
#define BOO_PLAYER (*(u8*)0x800F9601)
#define BOO (*(Object**)0x800F9604)
// The colour a line of a window starts with: greyed, and not.
#define TEXT_GREY ((void*)0x800F95C0)
#define TEXT_WHITE ((void*)0x800F95C4)
// The picture of him in the target's corner: where it comes to, and the way it comes, 16 steps.
#define PICTURE_PLACE ((f32(*)[2])0x800F94CC)
#define PICTURE_WAY ((f32(*)[2])0x800F94EC)
// Which window a scene come back to from the map starts at (0 the first time), and the scene's end.
#define SCENE_STATE (*(s16*)0x800C597A)
#define SCENE_OVER (*(s16*)0x800F5144)
#define CHARACTER_NAMES ((void**)0x800C5218)

// The game's PlaySound, by its address: its name in the build is Windows' too, so the game's is renamed (MP1's us.toml).
#define play_sound ((s32 (*)(s32))0x800602AC)

#define SOUND_BOO 0x43A
#define SOUND_PICTURE 0x94
#define HIDDEN 0x8000

// MP3's effects: his howl as he comes for coins, and for a Star, his pulling, and the can's spray.
#define MP3_SOUND_COINS 0x133
#define MP3_SOUND_STAR 0x134
#define MP3_SOUND_PULL 0x257
#define MP3_SOUND_SPRAY 0x14C
#define PULL_FRAMES 120

// MP3's files: the little Boo, the can, its cloud.
#define FILE_CARRIER 0x21002C
#define FILE_CAN 0x1301BA
#define FILE_CLOUD 0x1301B9

// What the first window asks for, the kind of a theft.
enum { COINS, STARS, NO_THANKS, MAP };

NETPLAY_STATE static s16 cloud_anim = 0;
NETPLAY_STATE static s16 sprayed = 0; // the player who sprays
NETPLAY_STATE static s16 spraying = 0;

// "Yuck! That stinks!" / "I can't steal here!", in MP1's characters; 0xFF waits for the player's button.
static const char text_blocked[] =
    "Yuck\xC2\x10" "That\x10" "stinks\xC2\n" "I\x10" "can\\t\x10" "steal\x10" "here\xC2\xFF";

static s16 boo_anim_of(s32 file) {
    void* data = DataRead(combined_panel_file(file));
    s16 anim = func_800678A4(data);
    DataClose(data);
    return anim;
}

static s32 holds_repellant(s32 player) {
    s32 n;
    for (n = 0; n < 3; n++) {
        if (combined_panel_item(GwPlayer[player].character, n) == BOO_REPELLANT) {
            return 1;
        }
    }
    return 0;
}

// Boo's two models' see-through, one going as the other comes.
static void boo_fade(s32 amount) {
    s16* first = *(s16**)(*(u8**)((u8*)BOO + 0x3C) + 0x40);
    s16* second = *(s16**)(*(u8**)((u8*)BOO + 0x40) + 0x40);
    func_800211BC(first[0], amount & 0xFF);
    func_800211BC(second[0], ~amount & 0xFF);
}

static void boo_fade_start(void) {
    func_80021240((*(s16**)(*(u8**)((u8*)BOO + 0x3C) + 0x40))[0]);
    func_80021240((*(s16**)(*(u8**)((u8*)BOO + 0x40) + 0x40))[0]);
}

// A line of his, read by the player.
static void boo_says(s32 lines, void* text) {
    s16 window = CreateTextWindow(0x8C, 0x50, 0xA, lines);
    LoadStringIntoWindow(window, text, -1, -1);
    func_8006E070(window, 0);
    ShowTextWindow(window);
    func_8004DBD4(window, BOO_PLAYER);
    HideTextWindow(window);
}

// MP3's func_801125BC_ChillyWaters: one puff of the can's, growing and fading out.
static void spray_puff(void) {
    static const s8 places[6][2] = { { -10, 0 }, { 10, -5 }, { 10, 5 }, { -5, -5 }, { 10, 0 }, { -5, 5 } };
    s32 puff = (s32)HuPrcCurrentGet()->user_data;
    s16 group = func_80064EF4(1, 0);
    f32 scale = 0.0f;
    s32 alpha;

    func_80067208(group, 0, cloud_anim, 0);
    func_80067384(group, 0, 9);
    func_800674BC(group, 0, 0x1000);
    func_80066DC4(group, 0, (s32)(PICTURE_WAY[sprayed][0] * 16.0f + PICTURE_PLACE[sprayed][0]) + places[puff][0],
        (s32)(PICTURE_WAY[sprayed][1] * 16.0f + PICTURE_PLACE[sprayed][1]) + places[puff][1]);
    func_800674F4(group, 0, 0xFF, 0xFF, 0xFF);
    for (alpha = 0xFF; alpha >= 0; alpha -= 0xA) {
        func_80067354(group, 0, scale, scale);
        func_8006752C(group, 0, alpha);
        scale += 0.1f;
        HuPrcVSleep();
    }
    func_80064D38(group);
    omDelPrcObj();
}

// MP3's func_801127D8_ChillyWaters: the little Boo comes in beside the picture with the can, which sprays it, and goes.
static void boo_spray(void) {
    s32 player = sprayed;
    s16 carrier = boo_anim_of(FILE_CARRIER);
    s16 can = boo_anim_of(FILE_CAN);
    s16 group;
    s32 x = (player & 1) ? 0xC8 : 0x78;
    s32 y = player < 2 ? -0x20 : 0x110;
    s32 round, puff, alpha;

    cloud_anim = boo_anim_of(FILE_CLOUD);
    group = func_80064EF4(2, 2);
    func_800672B0(group, 0, 1);
    func_80067208(group, 0, carrier, 0xC);
    func_80067384(group, 0, 9);
    func_800674BC(group, 0, 0x1000);
    func_80067208(group, 1, can, 0);
    func_80067384(group, 1, 9);
    func_800674BC(group, 1, 0x1000 | HIDDEN);
    func_800674F4(group, 1, 0xFF, 0xFF, 0xFF);
    func_8006752C(group, 1, 0xFF);
    func_80067354(group, 1, 2.0f, 2.0f);
    if (player & 1) {
        func_800674BC(group, 0, 1);
        func_800674BC(group, 1, 1);
    }
    func_80066DC4(group, 0, x, y);
    func_80066DC4(group, 1, (player & 1) ? 0x14 : -0x14, -5);

    HuPrcSleep(0x14);
    combined_item_used(GwPlayer[player].character, BOO_REPELLANT);
    while (player < 2 ? y + 5 <= 50 : y - 5 >= 210) {
        y += player < 2 ? 5 : -5;
        func_80066DC4(group, 0, x, y);
        HuPrcVSleep();
    }

    HuPrcSleep(0xA);
    func_80067480(group, 1, HIDDEN);
    combined_mp3_sound(MP3_SOUND_SPRAY, 0);
    for (round = 0; round < 4; round++) {
        for (puff = 0; puff < 6; puff++) {
            omAddPrcObj(spray_puff, 0x4002, 0, 0)->user_data = (void*)puff;
            HuPrcSleep(2);
        }
        HuPrcSleep(5);
    }
    // The last puff's end, 26 frames from its start.
    HuPrcSleep(22);
    combined_mp3_sound(MP3_SOUND_SPRAY, 1);

    func_8006752C(group, 1, 0);
    for (alpha = 0xFF; alpha >= 0; alpha -= 30) {
        func_8006752C(group, 0, alpha);
        HuPrcVSleep();
    }
    func_80064D38(group);
    func_80067704(cloud_anim);
    func_80067704(can);
    func_80067704(carrier);
    spraying = 0;
    omDelPrcObj();
}

static void boo_picture_at(s16 group, s32 target, f32 step, s32 shake) {
    func_80066DC4(group, 0, (s32)(PICTURE_WAY[target][0] * step + PICTURE_PLACE[target][0]) + shake,
        (s32)(PICTURE_WAY[target][1] * step + PICTURE_PLACE[target][1]));
}

// func_800F7B54_UnknownBooStealScene(kind, target), Boo's going to a player and back, where that player holds a Boo
// Repellant: sprayed, he takes nothing.
static void boo_blocked(s32 kind, s32 target) {
    // The frames between his pulls at coins: 30 to 44 at random in MP3, after 1 to 10.
    static const u8 pulls[4] = { 38, 33, 43, 36 };
    // The theft's own shake: 2 * sin(50 degrees a frame), whole pixels.
    static const s8 shakes[7] = { 0, 1, 1, 1, -1, -2, -2 };
    f32* place = (f32*)((u8*)BOO + 0xC);
    f32* speed = (f32*)((u8*)BOO + 0x18);
    s16 group, picture;
    void* data;
    s32 i, k, pull, next_pull;

    boo_fade_start();
    for (i = 0; i < 0x100; i += 0xA) {
        boo_fade(i);
        for (k = 0; k < 3; k++) {
            place[k] += speed[k];
        }
        HuPrcVSleep();
    }
    MBModelDispOff(BOO);

    group = func_80064EF4(1, 5);
    data = DataRead(0xA000E);
    picture = func_800678A4(data);
    DataClose(data);
    func_80067208(group, 0, picture, 0);
    func_80067384(group, 0, 0xA);
    func_800672B0(group, 0, 0);
    func_800674BC(group, 0, 0x1000);
    boo_picture_at(group, target, 0.0f, 0);
    func_8006752C(group, 0, 0);
    play_sound(SOUND_PICTURE);
    combined_mp3_sound(kind == COINS ? MP3_SOUND_COINS : MP3_SOUND_STAR, 0);
    for (i = 0; i <= 16; i++) {
        boo_picture_at(group, target, i, 0);
        func_8006752C(group, 0, i << 4);
        HuPrcVSleep();
    }
    func_8006752C(group, 0, 0xFF);

    sprayed = target;
    spraying = 1;
    omAddPrcObj(boo_spray, 0x4002, 0, 0);
    // MP3's sounds as he pulls: once at a Star, over and over at coins, after a second howl.
    if (kind == COINS) {
        combined_mp3_sound(MP3_SOUND_COINS, 0);
    }
    pull = 0;
    next_pull = kind == COINS ? 5 : 0;
    for (i = 0; spraying; i++) {
        if (i == next_pull && i < PULL_FRAMES) {
            combined_mp3_sound(MP3_SOUND_PULL, 0);
            if (kind == COINS) {
                next_pull += pulls[pull++ & 3];
            }
        }
        boo_picture_at(group, target, 16.0f, shakes[i % 7]);
        HuPrcVSleep();
    }

    play_sound(SOUND_PICTURE);
    for (i = 16; i >= 0; i--) {
        boo_picture_at(group, target, i, 0);
        func_8006752C(group, 0, i << 4);
        HuPrcVSleep();
    }
    func_80064D38(group);
    func_80067704(picture);

    MBModelDispOn(BOO);
    for (i = 0xFF; i >= 0; i -= 0xA) {
        boo_fade(i);
        for (k = 0; k < 3; k++) {
            place[k] = BOO_PLACES[BOO_BOARD][k];
        }
        HuPrcVSleep();
    }
    boo_fade(0);
    boo_says(2, (void*)text_blocked);
    HuPrcSleep(0xA);
}

static s32 others_have(s32 stars) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (i != BOO_PLAYER && (stars ? GwPlayer[i].stars : GwPlayer[i].coins) != 0) {
            return 1;
        }
    }
    return 0;
}

// A line of a window's choice that can be taken, or greyed.
static u8 choice_line(s16 window, s32 line, s32 open) {
    func_8006DA5C(window, open ? TEXT_WHITE : TEXT_GREY, line);
    return open ? 1 : 0;
}

static void window_open(s16 window, s32 text) {
    LoadStringIntoWindow(window, (void*)text, -1, -1);
    func_8006E070(window, 0);
    ShowTextWindow(window);
    while (func_8006FCC0(window)) {
        HuPrcVSleep();
    }
}

// The scene's process, MP1's but for the last call: coins or Stars, from whom, and Boo on his way.
RECOMP_PATCH void func_800F884C_UnknownBooStealScene(void) {
    enum { LEAVE = -2, DECLINED = -1 };
    u8 choices[8];
    s32 state = SCENE_STATE;
    s32 kind;
    s32 whom = 0;
    s32 i, line;
    s16 window;

    if (state == 0) {
        func_800421E0();
        HuPrcSleep(0x10);
        play_sound(SOUND_BOO);
        HuPrcSleep(0xA);
    } else {
        HuPrcSleep(8);
    }

    for (;;) {
        if (state < 2) {
            window = CreateTextWindow(0x38, 0x3C, 0x12, 9);
            choices[0] = choice_line(window, 0, others_have(0));
            choices[1] = choice_line(window, 1,
                others_have(1) && GwPlayer[BOO_PLAYER].coins >= 50 && GwPlayer[BOO_PLAYER].stars < 99);
            choices[2] = 1;
            choices[3] = 1;
            window_open(window, 0x268);
            kind = func_800F7648_UnknownBooStealScene(window, choices);
            HideTextWindow(window);
            if (kind == MAP) {
                SEE_MAP = 1;
                kind = LEAVE;
                break;
            }
            if (kind == NO_THANKS) {
                kind = DECLINED;
                break;
            }
        } else {
            kind = state - 2;
        }
        state = 0;

        window = CreateTextWindow(0xA0, 0x3C, 6, 5);
        for (i = 0, line = 0; i < 4; i++) {
            if (i != BOO_PLAYER) {
                choices[line / 2] = choice_line(window, line, (kind == COINS ? GwPlayer[i].coins : GwPlayer[i].stars) != 0);
                func_8006DA5C(window, CHARACTER_NAMES[GwPlayer[i].character], line + 1);
                line += 2;
            }
        }
        choices[3] = 1;
        window_open(window, 0x269);
        whom = func_800F78E0_UnknownBooStealScene(window, kind, choices);
        HideTextWindow(window);
        if (whom == -1) {
            continue;
        }
        if (whom == 3) {
            SEE_MAP = kind + 2;
            kind = LEAVE;
        }
        break;
    }

    if (kind == DECLINED) {
        boo_fade_start();
        play_sound(SOUND_BOO);
        for (i = 0; i < 0x100; i += 0xA) {
            boo_fade(i);
            HuPrcVSleep();
        }
        MBModelDispOff(BOO);
        boo_says(2, (void*)0x26B);
        HuPrcSleep(0xA);
    } else if (kind != LEAVE) {
        s32 target;
        if (kind != COINS) {
            func_80055960(BOO_PLAYER, -50);
        }
        boo_says(1, (void*)0x26A);
        target = OTHERS[BOO_PLAYER][whom];
        if (holds_repellant(target)) {
            boo_blocked(kind, target);
        } else {
            func_800F7B54_UnknownBooStealScene(kind, target);
        }
    }

    SCENE_OVER = 1;
    for (;;) {
        HuPrcVSleep();
    }
}
