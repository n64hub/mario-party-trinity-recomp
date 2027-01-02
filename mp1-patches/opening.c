// Start cuts an MP1 board's opening short (overlay 0x62), as it does MP2's and MP3's (#951): its logo and the flight
// over its map, on to the players coming out of the pipe, Koopa's welcome and the dice. MP1 has no such skip.
//
// The screen closes, and behind it the logo, a process of its own here, ends with its sprites and its background. The
// flight (a function a board, by the overlay's table) takes away what it loads, and some leave what comes later (Jungle
// Adventure's Star, what stands on Eternal Star). So it isn't left out: it runs to its end with each of its waits a frame
// long, no music and no screen opened.
// The decomp has func_80060128 return nothing; the game's gives back what starting the song did.
#define func_80060128 func_80060128_nothing
#include "patches.h"
#undef func_80060128

void func_800F7538_BoardIntro(void); // the logo, or the board's name
void func_800F7B5C_BoardIntro(void); // the players out of the pipe
void func_800F8090_BoardIntro(void); // Koopa's welcome
void func_800F8334_BoardIntro(void); // the dice
void func_800FBBB8_BoardIntro(void);
void func_800FC768_BoardIntro(void);
s16 func_8000BEBC(s16);
void func_8004F548(void);

typedef void (*board_func)(void);

#define BOARD (*(u8*)0x801102B0)
#define FLIGHTS ((board_func*)0x800FD618) // over the map
#define KOOPAS ((board_func*)0x800FD63C)  // he comes to the players
#define ETERNAL_STAR 7
#define THE_RULES 8 // the board they are told on, which has no logo and no flight
#define OPENING_OVER (*(s16*)0x800F5144)
#define SONG_KOOPA 0x11
#define SONG_RULES 0x2A

#define BUTTON_START 0x1000
#define PADS_PRESSED ((u16*)0x800F5460)

// The screen's wipe: whether one runs, its way, its kind (0xFF: the last one's), frames and how many are over.
#define WIPE_RUNS (*(u8*)0x800ED564)
#define WIPE_WAY (*(u8*)0x800ED0D2)
#define WIPE_KIND (*(u8*)0x800C6100)
#define WIPE_FRAMES (*(f32*)0x800F3288)
#define WIPE_AT (*(s32*)0x800F5024)
#define WIPE_IN 1
#define WIPE_OUT 2
#define WIPE_FADE 2
#define CLOSE_FRAMES 10

// The song that plays, -1 none; whether any may; the player's flags (func_80060128's).
#define SONG (*(s16*)0x800C5996)
#define SONGS_ON (*(u16*)0x800C5974)
#define SONG_FLAGS (*(u16*)0x800C5998)

enum { SKIP_NONE, SKIP_MAY, SKIP_CLOSING, SKIP_CLOSED };
NETPLAY_STATE static s32 skip = SKIP_NONE;
NETPLAY_STATE static Process* opening = NULL;
NETPLAY_STATE static Process* logo = NULL; // while it plays
NETPLAY_STATE static s32 shut = 0; // the last wipe closed the screen, or closes it: the game forgets which it was

static void wipe(s32 way, s16 kind, s16 frames) {
    if (WIPE_RUNS) {
        return;
    }
    WIPE_WAY = way;
    shut = way == WIPE_OUT;
    WIPE_RUNS = 1;
    if (kind != 0xFF) {
        WIPE_KIND = kind;
    }
    WIPE_FRAMES = frames;
    WIPE_AT = 0;
}

// The game's three, but for what the logo and the flight ask of them once Start was pressed.
RECOMP_PATCH void SetFadeInTypeAndTime(s16 kind, s16 frames) {
    if (skip < SKIP_CLOSING) {
        wipe(WIPE_IN, kind, frames);
    }
}

RECOMP_PATCH void func_800726AC(s16 kind, s16 frames) {
    if (skip < SKIP_CLOSING) {
        wipe(WIPE_OUT, kind, frames);
    }
}

RECOMP_PATCH s16 func_80060128(s16 song) {
    if (SONGS_ON == 0 || SONG == song || skip >= SKIP_CLOSING) {
        return 0;
    }
    SONG = song;
    SONG_FLAGS = (SONG_FLAGS | 2) & 0xFFF6;
    return func_8000BEBC(song);
}

// The flight itself: the camera's place, a step on each frame, the last one where it goes and its object's end.
RECOMP_PATCH void func_8004FCB0(omObjData* object) {
    u8* o = (u8*)object;
    u16* left = (u16*)(o + 0x3C);
    f32* at = (f32*)(o + 0x18);
    f32* to = (f32*)(o + 0x24);
    f32* step = (f32*)(o + 0x30);
    Vec3f place;
    s32 i;

    if (skip == SKIP_CLOSED) {
        *left = 0;
    }
    for (i = 0; i < 3; i++) {
        at[i] = *left == 0 ? to[i] : at[i] + step[i];
    }
    place.x = at[0];
    place.y = at[1];
    place.z = at[2];
    func_8004B5DC(&place);
    if (*left == 0) {
        omDelObj(object);
    }
    (*left)--;
}

static s32 start_pressed(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (!(GwPlayer[i].flags & 1) && (PADS_PRESSED[GwPlayer[i].port] & BUTTON_START)) {
            return 1;
        }
    }
    return 0;
}

// Beside the opening's own process, which it hurries.
static void opening_skip(void) {
    while (1) {
        if (skip == SKIP_MAY && start_pressed()) {
            skip = SKIP_CLOSING;
            func_800601D4(CLOSE_FRAMES);
        }
        if (skip == SKIP_CLOSING && !WIPE_RUNS) {
            if (shut) {
                skip = SKIP_CLOSED;
            }
            else {
                wipe(WIPE_OUT, WIPE_FADE, CLOSE_FRAMES);
            }
        }
        if (skip == SKIP_CLOSED && opening->exec_mode == EXEC_PROCESS_SLEEPING && opening->sleep_time > 1) {
            opening->sleep_time = 1;
        }
        HuPrcVSleep();
    }
}

static void logo_plays(void) {
    func_800F7538_BoardIntro();
    logo = NULL;
    EndProcess(NULL);
}

// The opening: the game's, with opening_skip beside its first two parts.
RECOMP_PATCH void func_800F8DC8_BoardIntro(void) {
    s32 rules = BOARD == THE_RULES;

    skip = SKIP_NONE;
    if (rules) {
        func_80023448(1);
        func_800234B8(0, 0x78, 0x78, 0x78);
        func_800234B8(1, 0x40, 0x40, 0x60);
        func_80023504(1, -100.0f, 100.0f, 300.0f);
    }
    else {
        opening = HuPrcCurrentGet();
        skip = SKIP_MAY;
        shut = 1; // as every scene starts
        omAddPrcObj(opening_skip, 0x300, 0x1000, 0);
        func_8004F548(); // none of its sprites yet, for one cut short before it says so itself
        logo = omAddPrcObj(logo_plays, 0x300, 0x2000, 0);
        while (logo != NULL) {
            HuPrcVSleep();
            if (logo != NULL && skip == SKIP_CLOSED) {
                EndProcess(logo);
                logo = NULL;
                func_8004A140();
                func_8004F5F0();
            }
        }
    }
    if (FLIGHTS[BOARD] != NULL) {
        FLIGHTS[BOARD]();
    }
    // A screen still on its way shut would not open again.
    while (skip == SKIP_CLOSING && WIPE_RUNS) {
        HuPrcVSleep();
    }
    skip = SKIP_NONE;

    func_800F7B5C_BoardIntro();
    func_80060128(rules ? SONG_RULES : SONG_KOOPA);
    KOOPAS[BOARD]();
    if (!rules) {
        func_800F8090_BoardIntro();
    }
    if (BOARD == ETERNAL_STAR) {
        func_800FBBB8_BoardIntro();
    }
    func_800F8334_BoardIntro();
    if (rules) {
        func_800FC768_BoardIntro();
    }
    OPENING_OVER = 1;
    while (1) {
        HuPrcVSleep();
    }
}
