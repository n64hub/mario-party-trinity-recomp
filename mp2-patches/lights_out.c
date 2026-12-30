// Lights Out's light on Waluigi (#575). The dark leaves a round light at each player who carries a bulb, its middle 75
// over his feet for every character. That shows the most of the bulb MP2's own six hold up, but Waluigi, MP3's, is a
// fifth taller than Luigi and holds his higher: his light was on his body, with most of the glass in the dark above it.
// His is moved up until it shows as much of the bulb as the others' do; theirs stay the game's
// (docs/characters.md, "Lights Out's light on Waluigi").
#include "patches.h"

// src/combined.cpp's: which of MP3's own two plays as this character of MP2's, 6 Waluigi or 7 Daisy; 8 and up one of
// Party Extras', 0 none of them.
s32 combined_stand_in(s32 character);
__asm__(".globl combined_stand_in\n combined_stand_in = 0x8F000F14\n");

typedef struct {
    /* 0x00 */ char unk_00[0x18];
    /* 0x18 */ f32 x;
    /* 0x1C */ f32 y;
    /* 0x20 */ f32 z;
    /* 0x24 */ char unk_24[0x28];
    /* 0x4C */ u8 player;
    /* 0x4D */ char unk_4D;
    /* 0x4E */ u8 hidden;
} LightPlayer;

// Places each player's light, and draws them into the game's old picture of the dark.
void func_8010B648_178FD8_LightsOut(void);
// A point of the world on the camera's 320x240 screen: point[0] across, point[1] down.
void func_8010B3B8_178D48_LightsOut(s16 camera, f32 x, f32 y, f32 z, f32* point);

#define PLAYERS 4
#define WALUIGI 6
#define WALUIGI_LIGHT 140.0f // over his feet; the game's own is 75

#define LIGHT_PLAYER(i) (*(LightPlayer**)(0x8010CD90 + (i) * 0x9C))
#define CHARACTER(player) (*(u8*)(0x800FD2C4 + (player) * 0x34))
#define DARK_STATE (*(u16*)0x8010CD84) // 2 the lights follow the players, 3 the dark goes
#define PICTURE (*(s32*)0x8010CC80)
#define LIGHTS_ON (*(s32*)0x8010CD04)
#define LIGHTS_FADE (*(u16*)0x8010CC88)
#define LIGHTS_Y ((f32*)0x8010CCD8)
#define LIGHTS_X ((f32*)0x8010CCE8)
#define LIGHTS_SHOWN ((s16*)0x8010CCF8) // 0 shown, 1 not, -1 no light

static void raise_waluigis(void) {
    s32 i;

    for (i = 0; i < PLAYERS; i++) {
        LightPlayer* p = LIGHT_PLAYER(i);
        f32 point[2];

        if (LIGHTS_SHOWN[i] < 0 || combined_stand_in(CHARACTER(p->player)) != WALUIGI) {
            continue;
        }
        point[0] = LIGHTS_X[i];
        point[1] = LIGHTS_Y[i];
        func_8010B3B8_178D48_LightsOut(0, p->x, p->y + WALUIGI_LIGHT, p->z, point);
        LIGHTS_X[i] = point[0];
        LIGHTS_Y[i] = point[1];
        // Shown as the game's are: with its middle on the screen.
        LIGHTS_SHOWN[i] = point[0] < 0.0f || point[0] > 319.0f || point[1] < 0.0f || point[1] > 239.0f || p->hidden != 0;
    }
}

// The dark's own step, once a frame: the game's, with Waluigi's light moved after it has placed them.
RECOMP_PATCH void func_8010BDE8_179778_LightsOut(void) {
    if (DARK_STATE == 2) {
        PICTURE = (PICTURE + 1) % 3;
        func_8010B648_178FD8_LightsOut();
        raise_waluigis();
    } else if (DARK_STATE == 3) {
        if (LIGHTS_FADE < 21) {
            LIGHTS_ON = 0;
        } else {
            LIGHTS_ON = 1;
            LIGHTS_FADE -= 20;
        }
    }
}
