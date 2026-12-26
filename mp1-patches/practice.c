// Practice on MP1's rules screen (overlay 0x6F), as MP2's and MP3's have it (docs/decisions.md 66): R there plays the
// minigame with nothing won, lost or recorded, and R in it, or its end, goes back to the rules, where START plays it for
// real and R practices again.
//
// The minigame is called as the rules screen calls it for a board, with the history's entry under it the rules screen
// itself: every MP1 minigame leaves by omOvlReturnEx(1), so each comes back there on its own. What a minigame changes
// for the game after it (coins, records, flags, which minigame it is) is kept from before the practice and put back.
#include "patches.h"

// src/combined.cpp's (mp1-patches/panels.c names its address).
s32 combined_panel_file(s32 file);

void omSystemKeyCheckSetup(void);
void func_8005FFFC(void);
void func_800607E8(void);
void func_800608EC(omObjData*);
void func_800F6990_MinigameInstructions(void);

#define RULES 0x6F
#define BUTTON_R 0x10
#define HIDDEN 0x8000

// Pictures: MP2's "PRACTICE R" (src/combined.cpp's FROM_MP2 before its number), MP3's "QUIT R".
#define FILE_PRACTICE 0x020B0022
#define FILE_QUIT 0x000094
#define PRACTICE_X 258
#define PRACTICE_Y 129
#define QUIT_X 160
#define QUIT_Y 216
// Where that is on the minigame's own: Handcar Havoc's times, the player at Knock Block Tower's foot and on Teetering
// Towers' first tower, Mario Bandstand's notes.
#define HANDCAR_HAVOC 0x2F
#define KNOCK_BLOCK_TOWER 0x20
#define TEETERING_TOWERS 0x19
#define ASIDE_QUIT_X 248
#define MARIO_BANDSTAND 0x26
#define BANDSTAND_QUIT_Y 24

// The overlay's history (its index), and the overlay there now: its event and stat, and whether it is on its way out.
#define HISTORY_AT (*(s16*)0x800C597E)
#define OVERLAY (*(s32*)0x800F09F4)
#define OVERLAY_EVENT (*(s16*)0x800C597A)
#define OVERLAY_STAT (*(u16*)0x800C597C)
#define OVERLAY_ENDS (*(u8*)0x800C5982)
#define PAUSED (*(s8*)0x800F384E)
#define CAN_PAUSE (*(u8*)0x800F64F2)
// The object of the messages over a minigame (START, FINISH), which runs in every one, paused or not.
#define MESSAGES (*(omObjData**)0x800F64E0)
// The buttons held as the pads gave them: a minigame clears the game's own of a player who has to wait.
#define PADS_HELD ((u16*)0x800ECE08)
#define PADS_PRESSED ((u16*)0x800F5460)

// The rules screen's: its text window (-1 none), shown whole, still waiting for START (0 no more), its fade out over;
// the minigame, and the one player it is for if it is for one.
#define RULES_WINDOW (*(s16*)0x8010F408)
#define RULES_SHOWN (*(u8*)0x8010E950)
#define RULES_WAITING (*(s16*)0x8010F764)
#define RULES_OVER (*(s16*)0x8010F400)
#define RULES_KIND (*(s16*)0x8010F760)
#define RULES_PLAYER (*(s16*)0x8010F772)
#define RULES_MINIGAME (*(s16*)0x8010F766)
#define MINIGAMES ((s32(*)[5])0x8010E4F0)     // each one's overlay first
#define FOR_BOWSER 0x2B                       // flags: whose the minigame is, and whether it was one already
#define FOR_BOWSER_ALREADY 0x2D
#define FOR_BOARD_A 0x2C
#define FOR_BOARD_B 0x30
#define NO_RESULTS 0x29
#define RULES_NO_RESULTS (*(s16*)0x8010F4E0)

enum { PRACTICE_NONE, PRACTICE_CHOSEN, PRACTICE_PLAYING, PRACTICE_RETURNING };

NETPLAY_STATE static s16 practice = PRACTICE_NONE;
NETPLAY_STATE static s16 picture = -1;        // its sprite group, in the rules or the minigame
NETPLAY_STATE static s16 leaving = 0;
NETPLAY_STATE static f32 picture_scale = 0.0f;
NETPLAY_STATE static u16 held[4] = { 0 };
NETPLAY_STATE static omOvlHisData kept_history = { 0 };
NETPLAY_STATE static u8 kept_players[sizeof(GwPlayer)] = { 0 };
NETPLAY_STATE static u8 kept_common[sizeof(GwCommon)] = { 0 };
NETPLAY_STATE static u8 kept_system[sizeof(GwSystem)] = { 0 };

static void copy(void* to, const void* from, s32 size) {
    s32 i;
    for (i = 0; i < size; i++) {
        ((u8*)to)[i] = ((const u8*)from)[i];
    }
}

static s32 is_human(s32 player) {
    return (GwPlayer[player].flags & 1) == 0;
}

static s16 picture_made(s32 file, s32 x, s32 y) {
    s32 number = combined_panel_file(file);
    void* data;
    s16 anim, group;

    if (number == 0) {
        return -1;
    }
    data = DataRead(number);
    anim = func_800678A4(data);
    DataClose(data);
    group = func_80064EF4(1, 0);
    func_80067208(group, 0, anim, 0);
    func_80067384(group, 0, 9);
    func_800674BC(group, 0, 0x1000);
    func_80066DC4(group, 0, x, y);
    return group;
}

// Whether a player who may start the minigame pressed R.
static s32 practice_pressed(void) {
    s32 i;
    if (RULES_KIND == 0) {
        return is_human(RULES_PLAYER) && (PADS_PRESSED[GwPlayer[RULES_PLAYER].port] & BUTTON_R);
    }
    for (i = 0; i < 4; i++) {
        if (is_human(i) && (PADS_PRESSED[GwPlayer[i].port] & BUTTON_R)) {
            return 1;
        }
    }
    return 0;
}

static s32 practice_offered(void) {
    if (RULES_KIND == 0) {
        return is_human(RULES_PLAYER);
    }
    return is_human(0) || is_human(1) || is_human(2) || is_human(3);
}

// The rules screen's every frame: its button comes with the text window and goes, as the window's title does, by a
// tenth a frame.
static void rules_button(void) {
    if (RULES_WAITING != 0) {
        if (RULES_WINDOW < 0 || RULES_SHOWN == 0 || !practice_offered()) {
            return;
        }
        if (picture < 0) {
            picture = picture_made(FILE_PRACTICE, PRACTICE_X, PRACTICE_Y);
        }
        if (picture_scale < 1.0f) {
            picture_scale += 0.1f;
            if (picture_scale > 1.0f) {
                picture_scale = 1.0f;
            }
        }
        if (practice_pressed()) {
            practice = PRACTICE_CHOSEN;
            RULES_WAITING = 0;
        }
    } else if (picture_scale > 0.0f) {
        picture_scale -= 0.1f;
        if (picture_scale < 0.0f) {
            picture_scale = 0.0f;
        }
    }
    if (picture >= 0) {
        func_80067354(picture, 0, picture_scale, picture_scale);
    }
}

RECOMP_PATCH void func_800F6948_MinigameInstructions(void) {
    rules_button();
    if (RULES_OVER == 1) {
        if (RULES_WINDOW != -1) {
            func_80072080(RULES_WINDOW);
        }
        func_800F6990_MinigameInstructions();
    }
}

// The rules screen's end: into the minigame, with what comes after it in the history under it.
RECOMP_PATCH void func_800F6990_MinigameInstructions(void) {
    s32 overlay = MINIGAMES[RULES_MINIGAME][0];
    s32 after = -1;
    s16 stat = 0;

    func_80070ED4();
    if (practice == PRACTICE_CHOSEN) {
        s16 event = OVERLAY_EVENT;
        u16 own_stat = OVERLAY_STAT;
        copy(kept_players, GwPlayer, sizeof(GwPlayer));
        copy(kept_common, &GwCommon, sizeof(GwCommon));
        copy(kept_system, &GwSystem, sizeof(GwSystem));
        kept_history = omovlhis[HISTORY_AT];
        practice = PRACTICE_PLAYING;
        if (omOvlCallEx(overlay, 0, 0x14)) {
            omOvlHisChg(1, RULES, event, own_stat);
            return;
        }
        practice = PRACTICE_NONE; // no room in the history (it never fills): the minigame itself
    }
    if (_CheckFlag(FOR_BOWSER)) {
        if (!_CheckFlag(FOR_BOWSER_ALREADY)) {
            after = 0x7D;
            stat = 0x92;
        }
    } else if (RULES_NO_RESULTS == 0 && !_CheckFlag(NO_RESULTS)) {
        if (_CheckFlag(FOR_BOARD_A) || _CheckFlag(FOR_BOARD_B)) {
            after = 0x7B;
            stat = 0x92;
        } else {
            after = 0x7C;
            stat = 0x14;
        }
    }
    if (after < 0) {
        omOvlGotoEx(overlay, 0, 0x14);
        return;
    }
    omOvlCallEx(overlay, 0, 0x14);
    omOvlHisChg(1, after, 0, stat);
}

// Whether a player pressed R in the minigame.
static s32 quit_pressed(void) {
    s32 pressed = 0;
    s32 i;
    for (i = 0; i < 4; i++) {
        s32 port = GwPlayer[i].port;
        u16 now = PADS_HELD[port];
        if (is_human(i) && (now & ~held[port] & BUTTON_R)) {
            pressed = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        held[i] = PADS_HELD[i];
    }
    return pressed;
}

// The messages' object in a practice: "QUIT R", and leaving at R as a minigame leaves at its end.
static void practice_messages(omObjData* object) {
    s32 pressed = quit_pressed();

    if (picture < 0) {
        s32 aside = OVERLAY == HANDCAR_HAVOC || OVERLAY == KNOCK_BLOCK_TOWER || OVERLAY == TEETERING_TOWERS;
        picture = picture_made(FILE_QUIT, aside ? ASIDE_QUIT_X : QUIT_X,
            OVERLAY == MARIO_BANDSTAND ? BANDSTAND_QUIT_Y : QUIT_Y);
    }
    if (picture >= 0) {
        if (PAUSED) {
            func_800674BC(picture, 0, HIDDEN);
        } else {
            func_80067480(picture, 0, HIDDEN);
        }
    }
    if (!PAUSED && !OVERLAY_ENDS && !func_80072718()) {
        if (leaving) {
            omOvlReturnEx(1);
        } else if (pressed) {
            leaving = 1;
            func_800726AC(0, 0x14);
            func_80060398(0x28);
        }
    }
    func_800608EC(object);
}

// Every minigame's set-up calls this, and the rules screen's before it reads which minigame it is for.
RECOMP_PATCH void func_80060088(void) {
    s32 i;

    if (OVERLAY == RULES) {
        if (practice == PRACTICE_RETURNING) {
            copy(GwPlayer, kept_players, sizeof(GwPlayer));
            copy(&GwCommon, kept_common, sizeof(GwCommon));
            copy(&GwSystem, kept_system, sizeof(GwSystem));
            omovlhis[HISTORY_AT] = kept_history;
        }
        practice = PRACTICE_NONE;
    }
    picture = -1;
    picture_scale = 0.0f;
    leaving = 0;
    for (i = 0; i < 4; i++) {
        held[i] = 0xFFFF; // R still held from the rules is no press
    }

    for (i = 0; i < 4; i++) {
        GwPlayer[i].coins_mg = 0;
    }
    if (OVERLAY_STAT & 0x10) {
        omSystemKeyCheckSetup();
        if (OVERLAY_STAT & 4) {
            CAN_PAUSE = 1;
        }
    }
    if (OVERLAY_STAT & 0x20) {
        func_8005FFFC();
    }
    func_800607E8();
    if (practice == PRACTICE_PLAYING) {
        MESSAGES->func_ptr = practice_messages;
    }
}

// The game's, but a practice left by R on the frame the minigame ends on its own goes back once.
RECOMP_PATCH s32 omOvlReturnEx(s16 level) {
    s32 at;

    if (practice == PRACTICE_RETURNING && OVERLAY_ENDS) {
        return 1;
    }
    if (practice == PRACTICE_PLAYING) {
        practice = PRACTICE_RETURNING;
    }
    at = HISTORY_AT - level;
    HISTORY_AT = at;
    if (at < 0) {
        HISTORY_AT = 0;
        omOvlGotoEx(omovlhis[0].overlayID, omovlhis[0].event, omovlhis[0].stat);
        return 0;
    }
    omOvlGotoEx(omovlhis[at].overlayID, omovlhis[at].event, omovlhis[at].stat);
    return 1;
}
