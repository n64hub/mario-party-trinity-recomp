// The combined program's: MP3's board select (its msetup overlay's, 506F20.c's func_80113ED4_msetup) with a page for
// each game's boards, L and R flipping between them: MP1's eight, MP2's six and MP3's own, each board with its own game's
// picture and text (read from that game's ROM by src/boards.cpp) and a window naming the page's game. A guest board is
// played on MP3's host board (mp3-patches/boards.c), so picking one picks the host and tells the program the guest. A
// guest board not made yet says so and can't be picked. Party mode only: Duel's boards stay MP3's.

#include "patches.h"

typedef s16 Array2D[2][18];

typedef struct UnkStarLift {
    char unk_00[0x04];
    s16 unk4;
} UnkStarLift;

void func_8000BBFC_main(u16, s16);
void func_8000BC48_main(u16, s32);
void func_8000BCC8_main(u16, s32);
void func_8000BE5C_main(u16, f32, f32);
void func_8000C184_main(u16);
void func_8000BBD4_main(u16 spriteId, s16 x, s16 y);
s16 InitEspriteSlot(s16 arg0, u16 arg1, u16 arg2);
void func_8001ACDC_main(s16);
void Hu3DModelRotSet(s16, f32, f32, f32);
void Hu3DModelScaleSet(s16, f32, f32, f32);
void func_8001C258_main(s16, s32, s32);
void HuSprKill(s16);
void* DataReadTemp(s32 dirAndFile);
void DataCloseTemp(void* data);
s16 func_80055810_main(void*);
s32 _CheckFlag(s32);
void HuPrcVSleep(void);
void func_8010B82C_msetup(s32);
void func_8010B858_msetup();
void func_8010B998_msetup();
s32 func_8010D684_msetup(s16, s16*);
void func_8010DDD8_msetup(void*);
omObjData* func_8010DE38_msetup(s32, s32, s32);
void func_8010E4BC_msetup(Array2D*, s32, s32);
void func_8010E4D8_msetup(Array2D*, s32);
void func_8010E8C8_msetup(Array2D*, s32, s32, f32, f32, f32, f32, s32);
void func_8010F320_msetup(s32, s32, s16, s16);
extern s32 D_80119420_msetup;
extern s32 D_80119E94_msetup[];
extern s32 D_80119EAC_msetup[];
extern s32 D_80119EC4_msetup[];
extern s32 D_80119EE0_msetup[];
extern s16 D_8011A938_msetup;
extern s16 D_8011A948_msetup;
extern u8 D_8011AA45_msetup;

// The natives (src/boards.cpp): a guest game's board (2 MP2, 1 MP1) in a slot, its guest number (0: not made yet, -1:
// none, without the game's ROM or past its boards) and its text, its game's own as MP3's window draws it, in text; the
// guest board picked for the party (0: MP3's own); and the board's picture, as an MP3 sprite file at dst, its size (dst
// NULL: the size alone; 0: none).
s32 combined_board_slot(s32 game, s32 slot, char* text);
void combined_board_pick(s32 guest);
s32 combined_board_picture(s32 game, s32 slot, void* dst);
__asm__(".globl combined_board_slot\n combined_board_slot = 0x8F000F4C\n"
        ".globl combined_board_pick\n combined_board_pick = 0x8F000F50\n"
        ".globl combined_board_picture\n combined_board_picture = 0x8F000F88\n");

void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);

// mp3-patches/logo_title.c's: a game's logo in front of the window, and away.
s32 logo_title_show(s32 game, s32 x, s32 y, s32 max_w, s32 max_h);
void logo_title_hide(void);
// Its page tabs, which name the pages' games in place of the window when they can be drawn.
s32 logo_tabs_show(s32 left, s32 game, s32 right, s32 pages, s32 page, s32 y);
void logo_tabs_hide(void);
void combined_menu_colour(s32 game, void* form);

#define MODE_PARTY 0
#define MODE_DUEL 1
#define FLAG_WALUIGIS_ISLAND 0x31
#define FLAG_BACKTRACK 0x30
#define HOST_BOARD 0
#define MAX_SLOTS 8 // MP1's eight
// The window naming the page's game, over the picture.
#define TITLE_X 0x4C
#define TITLE_Y 0x04
#define TITLE_W 0xA8
#define TITLE_H 0x18
// The game's logo in it, between L and R, a little taller than the window.
#define LOGO_W 0x70
#define LOGO_H 0x1E
// The tabs' middle, where the window's is (the lit tab a little taller).
#define TABS_Y 0x12

// The pages, by their game (1 MP1, 2 MP2, 3 MP3), MP1's first, as the games came.
#define GAME_MP3 3
static s32 page_games[3];
static s32 page_count;
static s32 shown_game = GAME_MP3; // the page shown (kept for the next visit, as the board is)
static s16 page_board[4];         // each game's board last shown
static s32 guest_count;           // the shown guest page's boards
static s32 guest_ids[MAX_SLOTS];
static char guest_text[MAX_SLOTS][256] __attribute__((aligned(8)));
// The longest title is the logo's L and R, 39 characters and its end (at 32 it ran 8 bytes into the guest board's data).
static char title_text[48] __attribute__((aligned(8)));

// A guest game's page: its boards' texts and numbers, how many it has.
static s32 guest_page_read(s32 game) {
    s32 n = 0;
    while (n < MAX_SLOTS && (guest_ids[n] = combined_board_slot(game, n, guest_text[n])) >= 0) {
        n++;
    }
    return n;
}

// The pages' tabs, the page's game's lit in the middle, the page before at its left and the page after at its right
// (with two pages, the other where it is in their order); 0 if they can't be drawn.
static s32 tabs_set(s32 page) {
    s32 left = 0;
    s32 right = 0;

    if (page_count > 2) {
        left = page_games[(page + page_count - 1) % page_count];
        right = page_games[(page + 1) % page_count];
    } else if (page > 0) {
        left = page_games[0];
    } else {
        right = page_games[1];
    }
    return logo_tabs_show(left, page_games[page], right, 1, 0, TABS_Y);
}

// The page's game in its window: its logo between L and R, or its name in text if its logo can't be read.
static void title_set(s16 window, s32 game) {
    char* at = title_text;
    const char* name = game == 1 ? "\x0BMario Party" : game == 2 ? "\x0BMario Party 2" : "\x0BMario Party 3";
    const char* lr = "      L  R";
    if (logo_title_show(game, TITLE_X + TITLE_W / 2, TITLE_Y + TITLE_H / 2, LOGO_W, LOGO_H) > 0) {
        name = "\x0B" " L";
        lr = "                                   R";
    }
    while (*name != 0) {
        *at++ = *name++;
    }
    while (*lr != 0) {
        *at++ = *lr++;
    }
    *at = 0;
    func_8005B43C_main(window, (s32)(u32)title_text, -1, -1);
}

// A board's picture as a sprite: a guest's from the program, else MP3's from its file; its width and height.
static s16 picture_make(s32 game, s32 slot, s32* mainFSArray, s32 mp3_slot, s32* w, s32* h) {
    s32 size = game != GAME_MP3 ? combined_board_picture(game, slot, NULL) : 0;
    u8* data;
    s16 sprite;

    if (size > 0 && (data = HuMemMemoryAllocTemp(size)) != NULL) {
        combined_board_picture(game, slot, data);
        *w = *(u16*)(data + 0x14);
        *h = *(u16*)(data + 0x16);
        sprite = func_80055810_main(data);
        HuMemMemoryFreeTemp(data);
        return sprite;
    }
    data = DataReadTemp(mainFSArray[mp3_slot]);
    *w = *(u16*)(data + 0x14);
    *h = *(u16*)(data + 0x16);
    sprite = func_80055810_main(data);
    DataCloseTemp(data);
    return sprite;
}

RECOMP_PATCH s32 func_80113ED4_msetup(UnkStarLift* arg0) {
    Array2D sp20;
    s16 unk_68;
    s32* mainFSArray;
    s32 boardCountMaxCopy;
    f32 var_f20;
    omObjData* temp_s5;
    s16 prevBoardIndex;
    s16 backgroundEspriteSlot;
    s16 var_s6;
    s32 pad;
    s32 var_fp;
    s32 boardCountMax;
    s32* boardDescriptionId;
    s16 curBoardIndex;
    s16 temp;
    s32 i;
    f32 tempFloat;
    s32 game;          // the page shown's game
    s32 page;          // its place in page_games
    s16 title = -1;    // the window naming it, with more than one page, when its tabs can't be drawn
    s32 tabs;          // the tabs name it
    s32 host_w = 0, host_h = 0;

    boardDescriptionId = NULL;
    mainFSArray = NULL;
    curBoardIndex = D_8011AA45_msetup;
    arg0->unk4 = 0;
    backgroundEspriteSlot = -1;
    var_s6 = -1;
    boardCountMax = 6;
    var_fp = 70;
    tempFloat = 1.0f;

    switch (D_8011A938_msetup) {
        case MODE_PARTY:
            boardDescriptionId = D_80119EC4_msetup;
            mainFSArray = D_80119E94_msetup;
            tempFloat = 1.0f;
            var_fp = 74;
            boardCountMax = 5;
            if (_CheckFlag(FLAG_WALUIGIS_ISLAND) != 0) {
                boardCountMax = 6;
            }
            break;
        case MODE_DUEL:
            boardDescriptionId = D_80119EE0_msetup;
            mainFSArray = D_80119EAC_msetup;
            var_fp = 74;
            boardCountMax = 5;
            if (_CheckFlag(FLAG_BACKTRACK) != 0) {
                boardCountMax = 6;
            }
            break;
    }
    boardCountMaxCopy = boardCountMax;

    // The pages: a guest game's only in a party and with its ROM (its first slot there).
    page_count = 0;
    if (D_8011A938_msetup == MODE_PARTY) {
        for (game = 1; game < GAME_MP3; game++) {
            if (combined_board_slot(game, 0, guest_text[0]) >= 0) {
                page_games[page_count++] = game;
            }
        }
    }
    page_games[page_count++] = GAME_MP3;
    game = GAME_MP3;
    page = page_count - 1;
    if (D_8011A938_msetup == MODE_PARTY) {
        for (i = 0; i < page_count; i++) {
            if (page_games[i] == shown_game) {
                game = shown_game;
                page = i;
            }
        }
    }
    if (game != GAME_MP3) {
        guest_count = guest_page_read(game);
        curBoardIndex = page_board[game] < guest_count ? page_board[game] : 0;
    }
    combined_menu_colour(game, NULL);
    // A guest's picture is scaled to MP3's (its first board's) size.
    {
        u8* host = DataReadTemp(mainFSArray[0]);
        host_w = *(u16*)(host + 0x14);
        host_h = *(u16*)(host + 0x16);
        DataCloseTemp(host);
    }

    func_8010B998_msetup();
    func_8010E4BC_msetup(&sp20, 2, 0);
    func_8010E4D8_msetup(&sp20, 2);
    temp = sp20[0][12];
    temp_s5 = func_8010DE38_msetup(0x40, 0x100, 0x48);
    func_8010B82C_msetup(boardDescriptionId[6]);
    func_8010B858_msetup();
    HuAudFXPlay(0x2D9);
    func_8010E8C8_msetup(&sp20, 2, 0xF, 720.0f, 565.0f, 0.1f, 1.0f, 1);
    func_8001C258_main(sp20[1][12], 4, 4);

    for (var_f20 = 0.0f; var_f20 < 180.0f; var_f20 += (180.0f / 7.0f)) {
        Hu3DModelRotSet(temp, 0, var_f20, 0);
        HuPrcVSleep();
    }

    Hu3DModelRotSet(temp, 0, 180.0f, 0);
    temp_s5->work[0] = 1;
    temp_s5->work[1] = 36;

    for (var_f20 = 1.0f; var_f20 < 2.5f; var_f20 += (3.0f / 14.0f)) {
        Hu3DModelScaleSet(temp, var_f20, var_f20, var_f20);
        HuPrcVSleep();
    }

    Hu3DModelScaleSet(temp, 2.5f, 2.5f, 2.5f);
    tabs = page_count > 1 && tabs_set(page);
    if (page_count > 1 && !tabs) {
        title = func_80061188_main(-1, TITLE_X, TITLE_Y, TITLE_W, TITLE_H, 0);
        title_set(title, game);
        func_80061388_main(title);
    }
    prevBoardIndex = -1;
    pad = func_8010D684_msetup(D_8011A948_msetup, &unk_68);
    while (1) {
        s32 count = game == GAME_MP3 ? boardCountMaxCopy : guest_count;

        pad = func_8010D684_msetup(D_8011A948_msetup, &unk_68);
        if (pad & A_BUTTON) {
            if (game != GAME_MP3 && guest_ids[curBoardIndex] == 0) {
                HuAudFXPlay(4); // not made yet
            } else {
                HuAudFXPlay(2);
                break;
            }
        }
        if (pad & B_BUTTON) {
            HuAudFXPlay(4);
            curBoardIndex = -1;
            break;
        }
        if (page_count > 1 && (pad & (L_TRIG | R_TRIG))) {
            // The next or last game's page, at its board last shown.
            page_board[game] = curBoardIndex;
            page = (page + ((pad & R_TRIG) ? 1 : page_count - 1)) % page_count;
            game = shown_game = page_games[page];
            if (game != GAME_MP3) {
                guest_count = guest_page_read(game);
                count = guest_count;
            } else {
                count = boardCountMaxCopy;
            }
            curBoardIndex = page_board[game] < count ? page_board[game] : 0;
            if (tabs && !tabs_set(page)) {
                tabs = 0;
                title = func_80061188_main(-1, TITLE_X, TITLE_Y, TITLE_W, TITLE_H, 0);
                func_80061388_main(title);
            }
            if (!tabs) {
                title_set(title, game);
            }
            combined_menu_colour(game, NULL);
            prevBoardIndex = -1;
            HuAudFXPlay(1);
            temp_s5->work[0] = (pad & R_TRIG) ? 4 : 3;
        } else if (pad & (U_JPAD | R_JPAD)) {
            curBoardIndex++;
            curBoardIndex = (count <= curBoardIndex) ? 0 : curBoardIndex;
            HuAudFXPlay(1);
            temp_s5->work[0] = 4;
        } else if (pad & (D_JPAD | L_JPAD)) {
            if (--curBoardIndex < 0) {
                curBoardIndex = count - 1;
            }
            HuAudFXPlay(1);
            temp_s5->work[0] = 3;
        }
        if (prevBoardIndex != curBoardIndex) {
            s32 w, h;
            f32 scale = tempFloat;

            if (backgroundEspriteSlot >= 0) {
                for (i = 255; i > 0; i -= (255 / 5)) {
                    func_8000BBFC_main(backgroundEspriteSlot, i);
                    HuPrcVSleep();
                }
                func_8000C184_main(backgroundEspriteSlot);
                HuSprKill(var_s6);
            }
            // MP3's slots past its own boards have no picture: a guest's, if it has none, shows MP3's first.
            var_s6 = picture_make(game, curBoardIndex, mainFSArray,
                                  game == GAME_MP3 ? curBoardIndex : 0, &w, &h);
            if (game != GAME_MP3 && w > 0 && h > 0 && host_w > 0 && host_h > 0) {
                // As tall as MP3's at most, and up to half as wide again (the guests' are wider than they are tall).
                f32 sx = (f32)host_w * 1.5f / w;
                f32 sy = (f32)host_h / h;
                scale = sx < sy ? sx : sy;
            }
            backgroundEspriteSlot = InitEspriteSlot(var_s6, 0, 1);
            func_8000BC48_main(backgroundEspriteSlot, 0x1000);
            func_8000BCC8_main(backgroundEspriteSlot, 1);
            func_8000BBD4_main(backgroundEspriteSlot, 0xA0, var_fp);
            func_8000BE5C_main(backgroundEspriteSlot, scale, scale);
            for (i = 0; i < (game != GAME_MP3 && guest_ids[curBoardIndex] == 0 ? 0x60 : 255); i += (255 / 5)) {
                func_8000BBFC_main(backgroundEspriteSlot, i);
                HuPrcVSleep();
            }
            // A guest board not made yet is dimmed (and A on it buzzes).
            func_8000BBFC_main(backgroundEspriteSlot, game != GAME_MP3 && guest_ids[curBoardIndex] == 0 ? 0x60 : 0xFF);
            prevBoardIndex = curBoardIndex;
            func_8010B82C_msetup(game != GAME_MP3 ? (s32)(u32)guest_text[curBoardIndex] : boardDescriptionId[curBoardIndex]);
        }
        HuPrcVSleep();
    }

    combined_menu_colour(GAME_MP3, NULL); // the steps before and after board select are MP3's own
    if (tabs) {
        logo_tabs_hide();
    }
    if (title >= 0) {
        logo_title_hide();
        func_80061A5C_main(title, 0);
    }
    if (curBoardIndex >= 0) {
        page_board[game] = curBoardIndex;
        if (game != GAME_MP3) {
            // Played on the host board: MP3's arrays past it (and MP1's slots past MP3's six) are not the guest's.
            combined_board_pick(guest_ids[curBoardIndex]);
            D_8011AA45_msetup = HOST_BOARD;
            arg0->unk4 = HOST_BOARD;
        } else {
            combined_board_pick(0);
            D_8011AA45_msetup = curBoardIndex;
            arg0->unk4 = curBoardIndex;
        }
    } else {
        arg0->unk4 = -1;
    }

    temp_s5->work[0] = 2;
    temp_s5->work[1] = 17;

    for (i = 255; i > 0; i -= (255 / 5)) {
        func_8000BBFC_main(backgroundEspriteSlot, i);
        HuPrcVSleep();
    }

    func_8000BBFC_main(backgroundEspriteSlot, 0);
    if (title >= 0) {
        func_8005F364_main(title);
    }

    for (var_f20 = 2.5f; var_f20 > 1.0f; var_f20 += -(3.0f / 14.0f)) {
        Hu3DModelScaleSet(temp, var_f20, var_f20, var_f20);
        HuPrcVSleep();
    }

    Hu3DModelScaleSet(temp, 1.0f, 1.0f, 1.0f);

    for (var_f20 = 180.0f; var_f20 < 360.0f; var_f20 += (180.0f / 7.0f)) {
        Hu3DModelRotSet(temp, 0, var_f20, 0);
        HuPrcVSleep();
    }

    Hu3DModelRotSet(temp, 0, 0.0f, 0);
    func_8001C258_main(sp20[1][12], 4, 0);
    HuAudFXPlay(0x2DA);
    func_8010E8C8_msetup(&sp20, 2, 7, 360.0f, 400.0f, 1.0f, 0.1f, 1);

    if (curBoardIndex >= 0) {
        func_8010F320_msetup(D_80119420_msetup, 0, sp20[0][12], -1);
        func_8010F320_msetup(D_80119420_msetup, 2, backgroundEspriteSlot, var_s6);
        func_8001ACDC_main(sp20[1][12]);
    } else {
        for (i = 0; i < 2; i++) {
            func_8001ACDC_main(sp20[i][12]);
        }
        func_8000C184_main(backgroundEspriteSlot);
        HuSprKill(var_s6);
    }
    func_8010DDD8_msetup(temp_s5);
    return 0;
}
