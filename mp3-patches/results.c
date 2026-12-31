// The combined program's: the board's thumbnail on MP3's end-of-game Results (its boardresult2 overlay, 0x55). Its
// top left shows the board played as a 100x46 thumbnail, which func_80107964_boardresult2 makes once from a table of
// the boards' files by GwSystem's current_board_index; a guest board plays on MP3's host (Chilly Waters, 0), so it
// showed Chilly's. func_80108958_boardresult2, which the screen calls right after making it and again at each move of
// its cursor (its window's message and func_80105B98_boardresult2's motion, by the cursor), is patched here to put the
// guest board's own in the thumbnail's sprite first (src/boards.cpp's combined_results_picture: its board select
// picture in the frame of MP3's own), then do what it did. Each call makes it again, as nothing marks a sprite made
// for an earlier screen: the member's picture is changed in place (func_80055024_main keeps its place, priority and
// whether it shows), the old one killed and the new one put in the group's list, which the screen's end kills.

// After a party, once a player leaves the screen, the coins and Stars its players kept are seen going into the coin bank
// (src/bank.cpp), in MP2's or MP1's own scene of it (src/combined.cpp's combined_bank_scene; docs/decisions.md 94). Where
// neither is there to play it, a window over the ranking, once it has dropped in, says what the party put in and what
// the bank holds now, until a player's A.

#include "patches.h"
#include "game/board.h"
#include "game/window.h"
#include "game/wipe.h"

void HuSprKill(s16);
void* DataReadTemp(s32 dirAndFile);
void DataCloseTemp(void* data);
s16 func_80055810_main(void*);
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
void func_80105B98_boardresult2(s16, s16);

// The native (src/boards.cpp): the thumbnail of the guest board MP3 plays, as an MP3 sprite file at dst, made in the
// frame of MP3's thumbnail at frame (its file as read); its size, 0 with no guest board. dst NULL: the size alone.
s32 combined_results_picture(void* frame, void* dst);
__asm__(".globl combined_results_picture\n combined_results_picture = 0x8F000F7C\n");

// func_800F4528_name_81's sprite group, as the screen keeps the thumbnail's (one member, its sprite in sprites[0]).
typedef struct ResultsGroup {
    struct ResultsGroup* next;
    struct ResultsGroup* prev;
    s16 count;
    s16 group;
    s16* sprites;
} ResultsGroup;

#define THUMBNAIL (*(ResultsGroup**)0x801099CC)  // the thumbnail's group
#define THUMBNAIL_FILES ((s32*)0x801098C4)       // each MP3 board's thumbnail file, by current_board_index
#define MESSAGES ((s32*)0x8010996C)              // the window's message, by CHOICE
#define SCREEN (*(void***)0x801099C8)            // the screen's struct: its window at +8
#define CHOICE (*(s32*)0x801097B0 + *(s32*)0x801097B4) // where the cursor is
#define MOTIONS ((s32*)0x801099F8)               // by CHOICE, an index of MOTION_IDS
#define MOTION_IDS ((s16*)0x80109A38)

// The coins the party that just ended put in the bank (mp3-patches/boards.c's party_bank), until they were told of; what
// the bank holds, -1 in an online match, which has the same words on every PC; and minigame_room.c's text.
extern s32 party_banked;
s32 combined_bank_coins(void);
s32 combined_bank_scene(s32 banked, s16* changes, s16* order);
__asm__(".globl combined_bank_scene\n combined_bank_scene = 0x8F001004\n");
char* text_add(char* at, const char* text);
char* number_add(char* at, s32 n);
extern u16 D_800C9520_main[]; // each pad's buttons pressed this frame, as the screen reads them
static char bank_text[256] __attribute__((aligned(8)));

// The bank's scene starts no song: the Results' plays on under it (src/combined.cpp's mp3_music), as MP1's own does. The
// Results' way out starts to fade its song with the screen, longer than the screen takes, so MP3 was parked with it all
// but silent for the whole scene. That fade is left out where the scene comes next.
extern s16 D_800A1904_main; // the song playing
extern u16 D_800A1906_main; // its state, 8 as it fades
extern s16 D_800CDBC8_main; // its handle
void func_800039A4_main(s16 handle, s16 frames);
void func_8004A950_main(void); // the song stopped
static s32 song_stays;

RECOMP_PATCH void HuAudSeqFadeOut(s16 speed) {
    if (song_stays) {
        return;
    }
    D_800A1904_main = -1;
    func_800039A4_main(D_800CDBC8_main, speed);
    D_800A1906_main |= 8;
}

#define BUTTON_A 0x8000
#define BUTTON_START 0x1000
#define BANK_WAIT 150         // frames until the four rows, the title and the crown are in place
#define BANK_PRIORITY 0x4800  // before the screen's own process (0x300), which so never sees the window's A

// Whether a player presses any of the buttons, which are taken from the screen; -1 with only computers playing.
static s32 bank_pressed(u16 buttons) {
    s32 players = 0;
    s32 pressed = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (GwPlayer[i].stat & PLAYER_IS_CPU) {
            continue;
        }
        players++;
        pressed |= D_800C9520_main[GwPlayer[i].pad] & buttons;
        D_800C9520_main[GwPlayer[i].pad] &= ~(BUTTON_A | BUTTON_START);
    }
    return players == 0 ? -1 : pressed != 0;
}

static void bank_window(void) {
    s32 coins = party_banked;
    char* at;
    s16 window;
    s16 size[2];
    s32 i;

    party_banked = 0;
    for (i = 0; i < BANK_WAIT; i++) {
        if (bank_pressed(0) < 0) { // the screen goes on by itself
            omDelPrcObj(NULL);
        }
        HuPrcVSleep();
    }
    at = text_add(bank_text, "\x0B" "This party\\s \x05\x0F");
    at = number_add(at, coins);
    at = text_add(at, " coins\x16\x19 went\x0A" "into the coin bank\x85\x0A");
    if (combined_bank_coins() >= 0) {
        at = text_add(at, "It holds \x05\x0F");
        at = number_add(at, combined_bank_coins());
        text_add(at, "\x16\x19 now\x85 Open minigames\x0A" "with them in the Mini=Game Room\x85");
    } else {
        text_add(at, "Open minigames with them\x0A" "in the Mini=Game Room\x85");
    }
    func_80060394_main(1, size, (s32)(u32)bank_text); // the text's width and height
    window = func_80061188_main(-1, (320 - size[0]) / 2, 0x58, size[0], size[1], 0);
    func_8005B43C_main(window, (s32)(u32)bank_text, -1, -1);
    func_80061388_main(window);
    HuAudFXPlay(0x105);
    while (bank_pressed(BUTTON_A) == 0) {
        HuPrcVSleep();
    }
    HuAudFXPlay(2);
    func_80061A5C_main(window, 0);
    func_8005F364_main(window);
    HuPrcVSleep();
    omDelPrcObj(NULL);
}

static void guest_thumbnail(void) {
    ResultsGroup* g = THUMBNAIL;
    void* frame;
    void* data;
    s32 size;
    s16 sprite;

    if (GwSystem.current_board_index != 0 || g == NULL || g->sprites == NULL) {
        return;
    }
    frame = DataReadTemp(THUMBNAIL_FILES[0]);
    size = combined_results_picture(frame, NULL);
    if (size > 0 && (data = HuMemMemoryAllocTemp(size)) != NULL) {
        combined_results_picture(frame, data);
        sprite = func_80055810_main(data);
        HuMemMemoryFreeTemp(data);
        func_80055024_main(g->group, 0, sprite, 0);
        if (g->sprites[0] >= 0) {
            HuSprKill(g->sprites[0]);
        }
        g->sprites[0] = sprite;
    }
    DataCloseTemp(frame);
}

// A player's minigame coins below 0 are 0 on this screen. MP1's minigames can take more from a player over a party than
// they gave (Tug o' War's losers pay 10 each), where MP3's own never do, and MP3's page of counts has pictures of digits
// only: its minus sign was read from before the file's pictures, so the page drew whatever was there, a stray digit or
// what closed the game (a division by 0).
// Nothing after this screen reads the count: the Minigame Star is given before it.
static void minigame_coins_shown(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (GwPlayer[i].gamePrize < 0) {
            GwPlayer[i].gamePrize = 0;
        }
    }
}

RECOMP_PATCH void func_80108958_boardresult2(void) {
    s16 window;

    minigame_coins_shown(); // called before the page's numbers are first made (func_801074B4_boardresult2)
    guest_thumbnail();
    song_stays = party_banked > 0 && combined_bank_scene(0, NULL, NULL) != 0;
    if (party_banked > 0 && combined_bank_scene(0, NULL, NULL) == 0) {
        omAddPrcObj(bank_window, BANK_PRIORITY, 0x1000, 0);
    }
    window = *(s16*)((u8*)SCREEN + 8);
    func_8005D294_main(window);
    func_8005B43C_main(window, MESSAGES[CHOICE], -1, -1);
    func_80105B98_boardresult2(**(s16**)(*(u8**)((u8*)SCREEN[0] + 0x3C) + 0x40), MOTION_IDS[MOTIONS[CHOICE]]);
}

void func_8010979C_boardresult2(void);
void func_80109740_boardresult2(void);

#define RESULTS_ORDER ((s16*)0x800CC378) // the player in each place (mp3-patches/boards.c's)

// The screen's way out, once it is black: the bank's scene first, where a guest plays it.
RECOMP_PATCH void func_801096AC_boardresult2(void) {
    static s16 changes[8]; // none: MP3 has given the bonus Stars, and the bank takes nothing off the players
    s32 banked;

    if (WipeStatGet() != 0) {
        return;
    }
    song_stays = FALSE;
    if (party_banked > 0) {
        banked = party_banked;
        party_banked = 0;
        if (combined_bank_scene(0, NULL, NULL) != 0) {
            combined_bank_scene(banked, changes, RESULTS_ORDER);
            func_8004A950_main(); // gone with the scene's picture
        }
    }
    func_8010979C_boardresult2();
    func_80109740_boardresult2();
    func_8005F524_main();
    omOvlReturnEx(1);
}
