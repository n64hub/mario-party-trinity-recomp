// The combined program's: MP3's board select (its msetup overlay's, 506F20.c's func_80113ED4_msetup) with a page for
// each game's boards, L or Z (a pad's left trigger) and R flipping between them: MP1's eight, MP2's six and MP3's own,
// each board with its own game's picture and text (read from that game's ROM by src/boards.cpp) and a window naming the
// page's game. A guest board is played on MP3's host board (mp3-patches/boards.c), so picking one picks the host and
// tells the program the guest. A guest board not made yet says so and can't be picked. Party mode only: Duel's boards
// stay MP3's.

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
void HuPrcVSleep(void);
void func_8010B82C_msetup(s32);
void func_8010B858_msetup();
void func_8010B998_msetup();
s32 func_8010D684_msetup(s16, s16*);
void func_8010DDD8_msetup(void*);
omObjData* func_8010DE38_msetup(s32, s32, s32);
void func_8010E4BC_msetup(Array2D*, s32, s32);
void func_8010E4D8_msetup(Array2D*, s32);
extern f32 D_80119B0C_msetup[]; // the full sizes of the stars at the top right, by place
void func_8010E8C8_msetup(Array2D*, s32, s32, f32, f32, f32, f32, s32);
void func_8010B9B8_msetup(s32, s32);
void func_8010F2F4_msetup(s32, s32);
void func_8010F320_msetup(s32, s32, s16, s16);
extern s32 D_80119420_msetup;
extern s32 D_80119E94_msetup[];
extern s32 D_80119EAC_msetup[];
extern s32 D_80119EC4_msetup[];
extern s32 D_80119EE0_msetup[];
extern s16 D_8011A880_msetup; // the players
extern s16 D_8011A882_msetup; // the setup's mode: its step sets it and waits for 0
extern s16 D_8011A886_msetup; // the mode's answer: negative B
extern s16 D_8011A938_msetup;
extern s16 D_8011A948_msetup;
extern s16 D_8011A990_msetup;       // set by MP3's step, as below: 2 before the pick, 1 after it
extern s16 D_8011A9F2_msetup[][10]; // each player's, set by it too: 0xC before, 0xB after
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

// The picked board's picture at the top right: MP3 puts its middle at CORNER_X, 0x30, at 0.8 of its size. From
// CORNER_WIDE on (MP1's are 128 wide, MP2's 64, MP3's no wider) it reaches over the right arrow of the steps after it
// (x to 230, y from 62), and goes higher, over the arrow: its foot at 58, its size kept.
#define CORNER_X 0x107
#define CORNER_WIDE 80
#define CORNER_WIDE_Y 0x22
static s16 corner_wide = -1; // the picked board's picture when it is that wide, else -1

// The pages, by their game (1 MP1, 2 MP2, 3 MP3), MP1's first, as the games came.
#define GAME_MP1 1
#define GAME_MP3 3
static s32 page_games[3];
static s32 page_count;
static s32 shown_game = GAME_MP1; // the page shown (kept for the next visit, as the board is)
static s16 page_board[4];         // each game's board last shown
static s32 guest_count;           // the shown guest page's boards
static s32 guest_ids[MAX_SLOTS];
static char guest_text[MAX_SLOTS][256] __attribute__((aligned(8)));
// The longest title is the logo's L and R, 39 characters and its end (at 32 it ran 8 bytes into the guest board's data).
static char title_text[48] __attribute__((aligned(8)));

// The yellow star behind the picture: MP3's size, 2.5 times its model's, on MP3's page, and larger on the guests', whose
// pictures are wider (MP1's went past the star's sides, MP2's filled it from side to side), so that both have the same
// yellow beside them. A page turned eases it to its size over STAR_FRAMES, the frames in which the old picture fades
// out and the new one in.
#define STAR_FRAMES 10
#define STAR_GROW_FRAMES 7 // as the screen opens and closes, as MP3's
static const f32 star_sizes[GAME_MP3 + 1] = { 2.5f, 3.075f, 2.8f, 2.5f };
static s16 star_model;
static f32 star_size; // as drawn now
static f32 star_from; // where the ease began
static f32 star_to;
static s32 star_frame = STAR_FRAMES; // of the ease, STAR_FRAMES when it is done

static void star_size_set(f32 size) {
    star_size = size;
    // No deeper than MP3's: its face would come nearer, drawn larger than its size says and in front of more.
    Hu3DModelScaleSet(star_model, size, size, size < 2.5f ? size : 2.5f);
}

static void star_ease(s32 game) {
    star_from = star_size;
    star_to = star_sizes[game];
    star_frame = 0;
}

// A frame of the screen, the star's ease with it.
static void star_sleep(void) {
    if (star_frame < STAR_FRAMES) {
        f32 t = (f32)++star_frame / STAR_FRAMES;
        star_size_set(star_from + (star_to - star_from) * (t * t * (3.0f - 2.0f * t)));
    }
    HuPrcVSleep();
}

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

// The party's setup's first step (its mode 1), as MP3's, in MP3's colour: "Reselect the settings?" comes back here from
// the end, where the tunnel still has the picked board's. The next step's index, negative on B.
RECOMP_PATCH s16 func_801077E0_msetup(s16 step) {
    combined_menu_colour(GAME_MP3, NULL);
    D_8011A882_msetup = 1;
    do {
        HuPrcVSleep();
    } while (D_8011A882_msetup != 0);
    return D_8011A886_msetup >= 0 ? step + 1 : step - 1;
}

// The party setup's board step (its mode 8), as MP3's but for a wide picture, put higher at the top right (the
// process that shows it puts it at MP3's place once, as its fade in starts).
RECOMP_PATCH s16 func_80107B8C_msetup(s16 step) {
    s32 i;

    for (i = 0; i < D_8011A880_msetup; i++) {
        D_8011A9F2_msetup[i][0] = 0xC;
    }
    D_8011A990_msetup = 2;
    HuPrcVSleep();
    func_8010B9B8_msetup(0x4000, 0x4000);
    D_8011A882_msetup = 8;
    do {
        HuPrcVSleep();
    } while (D_8011A882_msetup != 0);
    func_8010F2F4_msetup(D_80119420_msetup, D_8011A886_msetup >= 0 ? 1 : 0xFF);
    D_8011A990_msetup = 1;
    HuPrcVSleep();
    if (D_8011A886_msetup >= 0 && corner_wide >= 0) {
        func_8000BBD4_main(corner_wide, CORNER_X, CORNER_WIDE_Y);
    }
    func_8010B9B8_msetup(0x4000, 0x4000);
    for (i = 0; i < D_8011A880_msetup; i++) {
        D_8011A9F2_msetup[i][0] = 0xB;
    }
    HuPrcVSleep();
    return D_8011A886_msetup >= 0 ? step + 1 : step - 1;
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
    s32 shown_w = 0;   // the picture shown's width

    boardDescriptionId = NULL;
    mainFSArray = NULL;
    curBoardIndex = D_8011AA45_msetup;
    arg0->unk4 = 0;
    backgroundEspriteSlot = -1;
    var_s6 = -1;
    boardCountMax = 6; // Waluigi's Island and Backtrack too, which MP3 opens once Story Mode is finished (decision 38)
    var_fp = 70;
    tempFloat = 1.0f;

    switch (D_8011A938_msetup) {
        case MODE_PARTY:
            boardDescriptionId = D_80119EC4_msetup;
            mainFSArray = D_80119E94_msetup;
            tempFloat = 1.0f;
            var_fp = 74;
            break;
        case MODE_DUEL:
            boardDescriptionId = D_80119EE0_msetup;
            mainFSArray = D_80119EAC_msetup;
            var_fp = 74;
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
    page = 0; // the first there is, where the game last shown has none: MP3's own out of a party
    if (D_8011A938_msetup == MODE_PARTY) {
        for (i = 0; i < page_count; i++) {
            if (page_games[i] == shown_game) {
                page = i;
            }
        }
    }
    game = page_games[page];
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

    star_model = temp;
    star_frame = STAR_FRAMES;
    for (i = 0; i < STAR_GROW_FRAMES; i++) {
        star_size_set(1.0f + (star_sizes[game] - 1.0f) * i / STAR_GROW_FRAMES);
        HuPrcVSleep();
    }

    star_size_set(star_sizes[game]);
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
        if (page_count > 1 && (pad & (L_TRIG | Z_TRIG | R_TRIG))) {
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
            star_ease(game);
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
                    star_sleep();
                }
                func_8000C184_main(backgroundEspriteSlot);
                HuSprKill(var_s6);
            }
            // MP3's slots past its own boards have no picture: a guest's, if it has none, shows MP3's first.
            var_s6 = picture_make(game, curBoardIndex, mainFSArray,
                                  game == GAME_MP3 ? curBoardIndex : 0, &w, &h);
            shown_w = w;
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
                star_sleep();
            }
            // A guest board not made yet is dimmed (and A on it buzzes).
            func_8000BBFC_main(backgroundEspriteSlot, game != GAME_MP3 && guest_ids[curBoardIndex] == 0 ? 0x60 : 0xFF);
            prevBoardIndex = curBoardIndex;
            func_8010B82C_msetup(game != GAME_MP3 ? (s32)(u32)guest_text[curBoardIndex] : boardDescriptionId[curBoardIndex]);
        }
        star_sleep();
    }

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
        combined_menu_colour(GAME_MP3, NULL); // back to the steps before; a board picked keeps its game's for the rest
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

    star_from = star_size;
    for (i = 0; i < STAR_GROW_FRAMES; i++) {
        star_size_set(star_from + (1.0f - star_from) * i / STAR_GROW_FRAMES);
        HuPrcVSleep();
    }

    star_size_set(1.0f);

    for (var_f20 = 180.0f; var_f20 < 360.0f; var_f20 += (180.0f / 7.0f)) {
        Hu3DModelRotSet(temp, 0, var_f20, 0);
        HuPrcVSleep();
    }

    Hu3DModelRotSet(temp, 0, 0.0f, 0);
    func_8001C258_main(sp20[1][12], 4, 0);
    HuAudFXPlay(0x2DA);
    func_8010E8C8_msetup(&sp20, 2, 7, 360.0f, 400.0f, 1.0f, 0.1f, 1);

    if (curBoardIndex >= 0) {
        // The picked board's picture without the yellow star MP3 puts behind it, which stuck out below it: the star's
        // full size, 0 is drawn as nothing. The turn count's own star (the next one) stays.
        D_80119B0C_msetup[0] = 0.0f;
        func_8010F320_msetup(D_80119420_msetup, 0, sp20[0][12], -1);
        func_8010F320_msetup(D_80119420_msetup, 2, backgroundEspriteSlot, var_s6);
        corner_wide = shown_w >= CORNER_WIDE ? backgroundEspriteSlot : -1;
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
