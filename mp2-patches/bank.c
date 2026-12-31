// The end of a party (#583): MP2's results (its overlay 0x51) end with the coins and Stars its players kept going into
// the coin bank. The program plays that scene alone, after MP3's own Results (src/combined.cpp's combined_bank_scene,
// docs/decisions.md 94), and nothing else ever goes to this overlay in it: MP2's party end leaves for MP3's Results
// (mp2_goto_hook). So its table is left out, and what MP2 counts and saves on its way out, which is MP3's to do.
#include "patches.h"

// The status panels: made, each player's place on its panel, its corner by that place, one brought in, whether any
// still comes.
void func_8005FE10_60A10(void);
void func_800601DC_60DDC(s32 player, s32 place);
void func_800600DC_60CDC(s32 player, s32 corner);
void func_80060210_60E10(s32 corner);
s32 func_800609D8_615D8(void);
void func_80107818_357E28_name_51(void); // the bank and its sums made
void func_80059868_5A468(void* picture, s32 x, s32 y);
s32 SprPosSet(s16 group, s16 sprite, s16 x, s16 y);
void func_80106A9C_3570AC_name_51(void); // the scene, which sets SCENE_OVER and never returns
// What the overlay made, freed as its own way out does.
void func_80108034_358644_name_51(void);
void func_80107EA4_3584B4_name_51(void);
void func_80059704_5A304(void);
void func_8005FF9C_60B9C(void);
void func_8005E584_5F184(void);
void func_8004340C_4400C(void);

// src/combined.cpp's: the level of MP3's song, which plays on under the scene (mp3_music), times 256.
void combined_music_level(s32 level);
__asm__(".globl combined_music_level\n combined_music_level = 0x8F00101C\n");

#define PLAYERS 4
#define STARS(player) (*(s16*)(0x800FD2CE + (player) * 0x34))
#define RANKING ((s16*)0x800F8CE4)     // the players from first to fourth
#define BONUS_STARS ((s16*)0x800F8CF8) // each player's, none here: MP3 has added them already
#define STARS_BEFORE ((s32*)0x801088E0)
#define CORNERS ((s32*)0x8010845C)
// The sums, three rows: the coins', the Stars' and what the Stars are worth in coins.
#define SUMS 3
#define SUM_PICTURE ((void**)0x80108890)
#define SUM_TIMES(row) (*(s16*)(0x80108910 + (row) * 0x74))
#define SUM_NUMBER(row) (*(s16*)(0x801088A2 + (row) * 4))
#define AWAY_Y -0xAA                   // where the scene puts a row it is done with
#define SCENE_OVER (*(u16*)0x801011FC)
#define FADE_OUT 0x4B
#define MUSIC_FULL 0x7FFF

static s32 music_level;

// The overlay's main process, from where its table has gone. It starts the results' song in MP2; here MP3's Results' plays
// on.
RECOMP_PATCH void func_80107090_3576A0_name_51(void) {
    s32 i;

    InitFadeIn(0, 0x10);
    HuPrcSleep(0x10);
    for (i = 0; i < PLAYERS; i++) {
        STARS_BEFORE[i] = STARS(i);
        STARS(i) += BONUS_STARS[i];
    }
    func_8005FE10_60A10();
    for (i = 0; i < PLAYERS; i++) {
        func_800601DC_60DDC(RANKING[i], i + 0x1C);
        func_800600DC_60CDC(RANKING[i], i);
    }
    for (i = 0; i < PLAYERS; i++) {
        func_80060210_60E10(CORNERS[i]);
    }
    while (func_800609D8_615D8()) {
        HuPrcVSleep();
    }
    func_80107818_357E28_name_51();
    // MP2 makes the rows just right of its own screen, which a wide window shows, and the scene sets each in its place at
    // its turn: until then they wait above it.
    for (i = 0; i < SUMS; i++) {
        func_80059868_5A468(SUM_PICTURE[i], 0x32, AWAY_Y);
        SprPosSet(SUM_TIMES(i), 0, 0x50, AWAY_Y);
        SprPosSet(SUM_NUMBER(i), 0, 0x64, AWAY_Y);
    }
    func_80106A9C_3570AC_name_51();
}

// Its way out, once the screen is black: MP3's song goes with the picture.
RECOMP_PATCH void func_801076B8_357CC8_name_51(void) {
    if (func_8008F618_90218() != 0) {
        music_level = music_level > MUSIC_FULL / FADE_OUT ? music_level - MUSIC_FULL / FADE_OUT : 0;
        combined_music_level(music_level);
        return;
    }
    func_80108034_358644_name_51();
    func_80107EA4_3584B4_name_51();
    func_80059704_5A304();
    func_8005FF9C_60B9C();
    func_8008CE5C_8DA5C();
    func_8005E584_5F184();
    func_8004340C_4400C();
    omOvlReturnEx(1);
}

// Its object: the fade to black as the scene is over, the song with it on every board, where MP2's plays on into the
// screen it goes to next.
RECOMP_PATCH void func_801077A8_357DB8_name_51(void* object) {
    if (SCENE_OVER == 0) {
        return;
    }
    InitFadeOut(0, FADE_OUT);
    music_level = MUSIC_FULL;
    *(void (**)(void))((u8*)object + 0x14) = func_801076B8_357CC8_name_51;
}
