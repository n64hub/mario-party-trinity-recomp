// The combined program's: the castle's Sound Room (Peach's Castle, MP3's option overlay, 0x7B), Toad's Music Box and
// the Parrot Box, with pages for MP1's and MP2's songs and sounds, as the castle's computers have for their records
// (records.c), MP1's shown first. MP3's twelve pages of songs and fifteen of sounds are as they were, what it hides
// until it is won still hidden; L or Z and R turn the games and the games' logo tabs name them, left and right turn the
// shown game's pages, as MP3's own. A guest without its ROM has none. What is on a guest's pages is
// src/music_room.cpp's.
//
// func_8010F138_option and func_8010E8E0_option are written out in C from the game's own code (rom 0x5334D0), as MP3
// has them but for the games: one screen, the two but for where they stand and what they play.

#include "patches.h"

#define GAME_MP1 1
#define GAME_MP2 2
#define GAME_MP3 3

#define ROWS 9

// A page as MP3's two tables have it: its title's message, then each row's message and what it plays, -1 for none.
typedef struct SoundRow {
    s32 message;
    s16 id;
    s16 pad;
} SoundRow;
typedef struct SoundPage {
    s32 title;
    SoundRow rows[ROWS];
} SoundPage;

// A guest's page, as src/music_room.cpp's combined_music_room writes it (which: the game, and ROOM_SOUNDS): the rows'
// ids, the title and the rows' names. The rows' count, or with page -1 the game's pages here, 0 for none.
typedef struct GuestPage {
    s16 ids[ROWS];
    s16 pad;
    char text[1 + ROWS][64];
} GuestPage;
#define ROOM_SOUNDS 0x100
s32 combined_music_room(s32 which, s32 page, GuestPage* out);
__asm__(".globl combined_music_room\n combined_music_room = 0x8F000FC0\n");

// mp3-patches/records.c's: the games with pages, their tabs, and the one L, Z or R goes to.
extern s32 castle_games[4];
extern s32 castle_game_count;
void castle_tabs(s32 page, s32 y);
void castle_tabs_end(void);
s32 castle_turned(s32 page, s32 pressed);

void func_8004A950_main(void);
s16 func_8005B614_main(s32 message); // how wide a text is, its margins with it
void func_8005BA90_main(s16, s16, s16);
void func_8005BB18_main(s16, f32, f32);
void func_8005C02C_main(s16, s32);
void func_8005C060_main(s16, s32, s32, s32, s32);
void func_8005C154_main(s16, s32, s32, s32);
void func_8005D294_main(s16);
void func_8005FBF8_main(s16, s32, s32, s32);
void func_80033910_main(s32);
void func_80033970_main(s32);
s16 func_800E905C_minigame(s32);
s32 _CheckFlag(s32);
void HuPrcVSleep(void);
void HuPrcSleep(s32);
extern u16 D_800D1244_main[]; // the buttons, repeating as they are held

void func_8010E77C_option(s32 x, s32 y, s32 frame);                   // the glove, swaying at a row
void func_8010E7FC_option(s32 x, s32 y, s32 to_x, s32 to_y, s32 frames); // the glove, moving to another
s32 func_8010FE00_option(void);                                       // whether the parrot is saying a sound
void func_8010FE10_option(void);                                      // stops it
void func_8010FF0C_option(s16 sound);                                 // has it say one
s32 func_80110018_option(void);
void func_80112028_option(s32 sprite, s32 x, s32 y);
u16 func_80113204_option(s32 pad); // the stick as the buttons, repeating
s32 func_80113218_option(s32 character);
void func_801132C8_option(s32 character, s32);
void func_801132E4_option(s32 character, s32);
void func_8011331C_option(s32 character, s32 motion, s32);
void func_80113384_option(s32 sprite);
void func_801133A0_option(s32 sprite);

#define BUTTON_A 0x8000
#define BUTTON_B 0x4000
#define BUTTON_UP 0x0800
#define BUTTON_DOWN 0x0400
#define BUTTON_LEFT 0x0200
#define BUTTON_RIGHT 0x0100
#define BUTTON_Z 0x2000
#define BUTTON_L 0x0020
#define BUTTON_R 0x0010
#define PRESSED (D_800D5558_main[0])

#define SOUND_PAGE 1 // the castle's computers', for their games
#define SOUND_LEAVE 0x2F9
#define MSG_HELP 0x5D00

#define SONG_PAGES 12
#define SOUND_PAGES 15
#define SONG_TABLE ((const SoundPage*)0x8011421C)
#define SOUND_TABLE ((const SoundPage*)0x80113DA8)
#define SONG_SECRETS 10 // the page MP3 has once FLAG_SECRETS is set
#define SOUND_BONUS 14  // the page it has once one of its lines is there
#define FLAG_SECRETS 0x1E

#define LINE_H 14
#define ROW_H 0x14
#define ROWS_Y 0x1C // the title's; the rows' are under it
#define GLOVE_Y 0x28
#define TABS_Y 0x10 // the tabs' middle, over the title
#define TEXT_X 6    // a window's text, from its left
#define TEXT_MARGINS 10 // what func_8005B614_main has over a text's own width

// Where each of the two stands: its windows, the glove, and its character's. The rows are wider than MP3's own (0x76 and
// 0x78, its names' room), which shows nowhere but in the guests' longest names, else on two lines; rows_end is where the
// frame's inside ends, which a guest's longer name is drawn narrower to stay in; mp1_left is how far MP1's rows and the
// glove at them stand left of MP3's, under the title, since its songs' names are the longest.
typedef struct Box {
    s32 title_x, rows_x, rows_w, rows_end, mp1_left, help_x, help_y, glove_x, help_glove_x;
    s32 character, motion, motion_end;
    s32 pages;
} Box;
static const Box song_box = { 0xA4, 0xB0, 0x98, 0x120, 0xC, 0xB0, 0xBE, 0xAA, 0xE6, 3, 0xE, 0x10, SONG_PAGES };
static const Box sound_box = { 0x18, 0x24, 0x98, 0x96, 0, 0x24, 0xB0, 0x1E, 0x5A, 2, 0xD, 0xF, SOUND_PAGES };

// MP3's pages with what is hidden (its tables leave it out) as it is won.
static SoundPage own_pages[SOUND_PAGES];

// The guest's page shown. A window reads its text as it is drawn, so this stays while it is up.
static GuestPage guest_page __attribute__((aligned(8)));

static void own_row(s32 page, s32 row, s32 message, s32 id) {
    own_pages[page].rows[row].message = message;
    own_pages[page].rows[row].id = id;
}

static void own_songs(void) {
    s32 i;

    for (i = 0; i < SONG_PAGES; i++) {
        own_pages[i] = SONG_TABLE[i];
    }
    if (func_80110018_option()) {
        own_row(2, 1, 0x5D15, 0x4C);
    }
    if (_CheckFlag(0x1D)) {
        own_row(2, 2, 0x5D16, 0x4D);
    }
    if (_CheckFlag(0x31)) {
        own_row(3, 5, 0x5D1C, 0x1D);
    }
    if (_CheckFlag(0x30)) {
        own_row(4, 2, 0x5D1F, 0x20);
    }
    if (_CheckFlag(FLAG_SECRETS)) {
        own_row(8, 7, 0x5D3C, 0x41);
        own_row(10, 0, 0x5D44, 0x28);
        own_row(10, 1, 0x5D45, 0x29);
        own_row(10, 2, 0x5D46, 0x2A);
        own_row(10, 3, 0x5D47, 6);
    }
}

// Whether the bonus page has a line.
static s32 own_sounds(void) {
    s32 bonus = 0;
    s32 i;

    for (i = 0; i < SOUND_PAGES; i++) {
        own_pages[i] = SOUND_TABLE[i];
    }
    for (i = 0; i < 6; i++) {
        if (func_800E905C_minigame(i) >= 0) {
            bonus = 1;
            own_row(SOUND_BONUS, 1 + i, 0x4C37 + i, 0x2C7 + i);
        }
    }
    if (bonus) {
        own_row(SOUND_BONUS, 0, 0x4C36, 0x240);
    }
    return bonus;
}

static s16 window_make(s32 x, s32 y, s32 w, s32 h) {
    s16 window = func_80061188_main(-1, x, y, w, h, 0);

    func_8005BEE0_main(window, 0);
    func_8005C154_main(window, 0xC0, 0xC0, 0xC0);
    func_8005FBF8_main(window, 0xFF, 0xFF, 0xFF);
    func_8005C060_main(window, 0, 0, 0, 0);
    func_8005C02C_main(window, 0);
    return window;
}

static void page_read(s32 game, s32 sounds, s32 page) {
    if (game != GAME_MP3) {
        combined_music_room(game | (sounds ? ROOM_SOUNDS : 0), page, &guest_page);
    }
}

static s32 row_id(s32 game, s32 page, s32 row) {
    return game == GAME_MP3 ? own_pages[page].rows[row].id : guest_page.ids[row];
}

static void title_set(s16 window, s32 game, s32 page) {
    func_8005B43C_main(window, game == GAME_MP3 ? own_pages[page].title : (s32)(u32)guest_page.text[0], -1, -1);
}

// The character's own object (its number in MP3's list of them), as func_80033910_main and func_80033970_main take it.
static s32 box_model(const Box* box) {
    return *(s32*)(*(u8**)0x800D03F8 + (s16)func_80113218_option(box->character) * 0xC0 + 0x64);
}

static s32 rows_left(const Box* box, s32 game) {
    return game == GAME_MP1 ? box->mp1_left : 0;
}

// A row's name, and its window where the game's rows stand: by its middle, a window being 2 wider than it is asked for.
// MP3 asks for its songs' at 0xB4, which the making of a window puts at 0xB0, to end by 0x128. A guest's name that would
// end past the frame's inside is narrowed to end there, its start kept.
static void row_set(const Box* box, s16 window, s32 game, s32 page, s32 row) {
    s32 message = game == GAME_MP3 ? own_pages[page].rows[row].message
                                   : guest_page.ids[row] == -1 ? -1 : (s32)(u32)guest_page.text[1 + row];
    s32 text_x = box->rows_x - rows_left(box, game) + TEXT_X;
    f32 wide = 1.0f;

    if (message != -1) {
        func_8005B43C_main(window, message, -1, -1);
        if (game != GAME_MP3) {
            s32 width = func_8005B614_main(message) - TEXT_MARGINS;

            if (width > box->rows_end - text_x) {
                wide = (f32)(box->rows_end - text_x) / width;
            }
        }
    } else {
        func_8005D294_main(window);
    }
    func_8005BB18_main(window, wide, 1.0f);
    func_8005BA90_main(window, text_x + (s32)(((box->rows_w + 2) / 2 - TEXT_X) * wide),
                       ROWS_Y + LINE_H * (row + 1) + ROW_H / 2);
}

static void box_play(const Box* box, s32 sounds, s32 id) {
    s16 sound;

    if (id == -1) {
        return;
    }
    if (sounds) {
        if (func_8010FE00_option()) {
            func_8010FE10_option();
        }
        sound = HuAudFXPlay(id);
        func_80033970_main(box_model(box));
        func_8010FF0C_option(sound);
    } else {
        HuAudSeqPlay(id);
        func_80033970_main(box_model(box));
    }
}

static void box_screen(const Box* box, s32 sounds) {
    s16 rows[ROWS];
    s16 title, help;
    s32 pages[GAME_MP3 + 1];
    s32 shown = 0; // whether MP3's hidden page is there
    s32 row = 0;
    s32 page = 0;
    s32 frame = 0;
    s32 tab = 0;
    s32 glove_x, game, pad, pressed, from, i;

    castle_game_count = 0;
    for (game = GAME_MP1; game < GAME_MP3; game++) {
        pages[game] = combined_music_room(game | (sounds ? ROOM_SOUNDS : 0), -1, NULL);
        if (pages[game] > 0) {
            castle_games[castle_game_count++] = game;
        }
    }
    pages[GAME_MP3] = box->pages;
    castle_games[castle_game_count++] = GAME_MP3;
    game = castle_games[tab];
    glove_x = box->glove_x - rows_left(box, game);

    func_801132E4_option(box->character, 0);
    func_8011331C_option(box->character, box->motion, 0);
    func_801132C8_option(box->character, 7);
    func_80112028_option(2, box->help_glove_x, 0x74);
    func_80113384_option(2);
    func_80112028_option(1, glove_x, GLOVE_Y);
    func_80113384_option(1);

    if (sounds) {
        shown = own_sounds();
    } else {
        own_songs();
        shown = _CheckFlag(FLAG_SECRETS);
    }
    page_read(game, sounds, page);
    title = window_make(box->title_x, ROWS_Y, 0x78, ROW_H);
    title_set(title, game, page);
    func_8005FFA8_main(title);
    for (i = 0; i < ROWS; i++) {
        rows[i] = window_make(box->rows_x, ROWS_Y + LINE_H * (i + 1), box->rows_w, ROW_H);
        row_set(box, rows[i], game, page, i);
        func_8005FFA8_main(rows[i]);
    }
    help = window_make(box->help_x, box->help_y, 0x78, 0x2C);
    func_8005B43C_main(help, MSG_HELP, -1, -1);
    func_8005FFA8_main(help);
    castle_tabs(tab, TABS_Y);

    while (1) {
        HuPrcVSleep();
        pad = ((D_800D1244_main[0] | func_80113204_option(0)) & 0x3FFF) | (PRESSED & (BUTTON_A | BUTTON_B));
        pressed = castle_game_count > 1 ? PRESSED & (BUTTON_L | BUTTON_Z | BUTTON_R) : 0;
        if (pad & BUTTON_B) {
            func_80033910_main(box_model(box));
            break;
        }
        if (pad & BUTTON_A) {
            if (!sounds) {
                func_8004A950_main();
            }
            box_play(box, sounds, row_id(game, page, row));
        } else if (pressed || (pad & (BUTTON_LEFT | BUTTON_RIGHT))) {
            if (pressed) {
                HuAudFXPlay(SOUND_PAGE);
                tab = castle_turned(tab, pressed);
                game = castle_games[tab];
                page = 0;
                row = 0;
                glove_x = box->glove_x - rows_left(box, game);
                castle_tabs(tab, TABS_Y);
            } else {
                page = (page + (pad & BUTTON_LEFT ? pages[game] - 1 : 1)) % pages[game];
                if (game == GAME_MP3 && !shown && page == (sounds ? SOUND_BONUS : SONG_SECRETS)) {
                    page = (page + (pad & BUTTON_LEFT ? pages[game] - 1 : 1)) % pages[game];
                }
            }
            page_read(game, sounds, page);
            title_set(title, game, page);
            for (i = 0; i < ROWS; i++) {
                row_set(box, rows[i], game, page, i);
            }
            while (row_id(game, page, row) == -1) {
                row = row > 0 ? row - 1 : ROWS - 1;
            }
        } else if (pad & (BUTTON_UP | BUTTON_DOWN)) {
            from = row;
            do {
                row = (row + (pad & BUTTON_UP ? ROWS - 1 : 1)) % ROWS;
            } while (row_id(game, page, row) == -1);
            func_8010E7FC_option(glove_x, GLOVE_Y + LINE_H * (from + 1), glove_x, GLOVE_Y + LINE_H * (row + 1), 4);
        }
        frame = frame < 11 ? frame + 1 : 0;
        func_8010E77C_option(glove_x, GLOVE_Y + LINE_H * (row + 1), frame);
    }

    castle_tabs_end();
    func_8005FE90_main(title);
    func_8005F364_main(title);
    for (i = 0; i < ROWS; i++) {
        func_8005FE90_main(rows[i]);
    }
    for (i = 0; i < ROWS; i++) {
        func_8005F364_main(rows[i]);
    }
    func_8005FE90_main(help);
    func_8005F364_main(help);
    HuAudFXPlay(SOUND_LEAVE);
    func_8011331C_option(box->character, box->motion_end, 1);
    func_801132E4_option(box->character, 0x28);
    HuPrcSleep(3);
    func_801133A0_option(1);
    func_801133A0_option(2);
}

// Toad's Music Box.
RECOMP_PATCH void func_8010F138_option(void) {
    box_screen(&song_box, 0);
}

// The Parrot Box.
RECOMP_PATCH void func_8010E8E0_option(void) {
    box_screen(&sound_box, 1);
}
