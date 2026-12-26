// The combined program's: the two computers in MP3's Peach's Castle (its option overlay, 0x7B) with pages for MP1's and
// MP2's minigames and boards. The red one's sheet is MP3's ten minigame records, the green one's its Battle Royal
// boards, each with its games played and won by character; both have a page for each game now, MP3's shown first and as
// it was, L and R turning them and the games' logo tabs naming them on the sheet's lower edge, as in board select
// (mp3-patches/board_select.c). On the green one the stick turns the shown game's boards, as MP3's own. A guest without
// its ROM has no page. The green one's Duel Map sheet (func_8010D5B0_option) stays MP3's, Duel's boards
// being its own, but has Backtrack's page from the start, as Duel has the board (decision 38).
//
// A guest's records are its own game's, kept by src/combined.cpp (minigame_records.txt), a line for each minigame that
// keeps one, hidden as MP3 hides its own until the minigame has come up. Its boards' games and wins are kept by
// src/board_records.cpp (board_records.txt), counted by mp3-patches/boards.c's party_over.
//
// func_80107F50_option and func_8010C3E4_option are written out in C from the game's own code (rom 0x5334D0), as MP3
// has them but for the pages.

#include "patches.h"

#define GAME_MP1 1
#define GAME_MP2 2
#define GAME_MP3 3

// The natives: src/combined.cpp's of the Mini-Game Room (mp3-patches/minigame_room.c has their addresses), whether a
// guest's minigame has come up (1), not yet (0) or its game is not there (-1), and its record's text; src/boards.cpp's
// of board select (mp3-patches/board_select.c), a guest game's board in a slot, its number, or -1 past its boards, and
// its text; and src/board_records.cpp's, a guest board's games, then each character's wins.
s32 combined_room_unlocked(s32 game, s32 id);
s32 combined_room_record(s32 game, s32 id, char* text);
s32 combined_board_slot(s32 game, s32 slot, char* text);
void combined_board_counts(s32 guest_id, u8* counts);
__asm__(".globl combined_board_counts\n combined_board_counts = 0x8F000FB8\n");

// mp3-patches/roulette.c's guests' minigames of a kind (enums.h's MINIGAME_*): the names.
typedef struct GuestMinigame {
    s8 id;
    const char* name;
    u8 easy;
} GuestMinigame;
const GuestMinigame* mp2_pool(s32 kind, s32* count);
const GuestMinigame* mp1_pool(s32 kind, s32* count);

// mp3-patches/logo_title.c's page tabs.
s32 logo_tabs_show(s32 left, s32 game, s32 right, s32 pages, s32 page, s32 y);
void logo_tabs_hide(void);

s16 func_8000B838_main(s32);
s16 InitEspriteSlot(s16, u16, u16);
void func_8000BB54_main(u16);
void func_8000BB94_main(u16);
void func_8000BBD4_main(u16, s16, s16);
void func_8000BCC8_main(u16, s32);
void func_8000BD94_main(u16, s32, s32);
void func_8000BDDC_main(u16, s32);
void func_8000BE5C_main(u16, f32, f32);
void func_8000C184_main(u16);
void HuSprKill(s16);
void func_8005BA90_main(s16, s16, s16);
void func_8005FBF8_main(s16, s32, s32, s32);
s32 _CheckFlag(s32);
u16 GWMgRecordGet(s16);
s16 GWMgUnlockCheck(s16);
s32 func_801130E8_option(s32); // the stick, held, as the buttons below, repeating
f32 cosdf(f32);
f32 sindf(f32);
void HuPrcVSleep(void);
void HuPrcSleep(s32);
extern u8 D_800A2194_main[];   // each letter's width

#define BUTTON_A 0x8000
#define BUTTON_B 0x4000
#define BUTTON_LEFT 0x0200
#define BUTTON_RIGHT 0x0100
#define BUTTON_L 0x0020
#define BUTTON_R 0x0010
#define PRESSED (D_800D5558_main[0])

#define SOUND_OPEN 0x2E7
#define SOUND_LINE 0x2E8
#define SOUND_CLOSE 0x2E9
#define SOUND_PAGE 1 // board select's, for its pages

// The sheet's text starts here from its middle, and a line's flash is centred on the sheet.
#define TEXT_X -0x68
#define TEXT_Y -0x47
#define TEXT_W 0xD5
#define TEXT_H 0x14
#define FLASH_W 0xD2
#define FLASH_H 0xE
#define FLASH_STEPS 3
#define SCALE_STEPS 10
#define TABS_Y 0x5B // the tabs' middle, on the sheet's lower edge
// The window naming the page's game should the tabs not be made.
#define TITLE_X 0x58
#define TITLE_Y 0xC8
#define TITLE_W 0x90
#define TITLE_H 0x18

// ---- The pages: their games, MP1's first as the games came. The castle's Sound Room has them too (music_room.c, its
// lists never up with a sheet).
s32 castle_games[3];
s32 castle_game_count;
static s16 page_title = -1;

void castle_tabs(s32 page, s32 y) {
    s32 game = castle_games[page];
    s32 left = 0;
    s32 right = 0;

    if (page_title != -1) {
        func_8005F364_main(page_title);
        page_title = -1;
    }
    if (castle_game_count < 2) {
        return;
    }
    if (castle_game_count > 2) {
        left = castle_games[(page + castle_game_count - 1) % castle_game_count];
        right = castle_games[(page + 1) % castle_game_count];
    } else if (page > 0) {
        left = castle_games[0];
    } else {
        right = castle_games[1];
    }
    if (!logo_tabs_show(left, game, right, 1, 0, y)) {
        page_title = func_80061188_main(-1, TITLE_X, TITLE_Y, TITLE_W, TITLE_H, 0);
        func_8005BEE0_main(page_title, 0);
        func_8005FFA8_main(page_title);
        func_8005B43C_main(page_title, (s32)(u32)(game == GAME_MP1 ? "\x0BL  Mario Party  R"
                                                  : game == GAME_MP2 ? "\x0BL  Mario Party 2  R" : "\x0BL  Mario Party 3  R"), -1, -1);
    }
}

void castle_tabs_end(void) {
    logo_tabs_hide();
    if (page_title != -1) {
        func_8005F364_main(page_title);
        page_title = -1;
    }
}

// The page L or R goes to.
s32 castle_turned(s32 page, s32 pressed) {
    return (page + (pressed & BUTTON_R ? 1 : castle_game_count - 1)) % castle_game_count;
}

// ---- What both sheets do: the sheet opening and closing, and a line's flash, a white bar that fades off it.
static s16 sheet_make(s32 file, s16 x, s16 y, s16* sprite) {
    s16 slot;

    *sprite = func_8000B838_main(file);
    slot = InitEspriteSlot(*sprite, 0, 1);
    func_8000BBD4_main(slot, x, y);
    func_8000BCC8_main(slot, 0x8000);
    func_8000BE5C_main(slot, 0.0f, 0.0f);
    return slot;
}

static s16 flash_make(void) {
    s16 flash = func_80061188_main(-1, 0, 0, FLASH_W, FLASH_H, 1);

    func_8005FBF8_main(flash, 255, 255, 255);
    return flash;
}

static void sheet_open(s16 slot) {
    s32 i;

    HuAudFXPlay(SOUND_OPEN);
    for (i = 1; i <= SCALE_STEPS; i++) {
        func_8000BE5C_main(slot, cosdf(i * 36.0f) * 0.5f + 0.5f, sindf(i * 9.0f));
        HuPrcVSleep();
    }
}

static void sheet_close(s16 slot) {
    s32 i;

    for (i = 1; i <= SCALE_STEPS; i++) {
        f32 scale = 1.0f - sindf(i * 9.0f);

        func_8000BE5C_main(slot, scale, scale);
        HuPrcVSleep();
    }
}

static void flash_at(s16 flash, s32 x, s32 y) {
    s32 i;

    func_8005BA90_main(flash, x, y);
    func_8005FFA8_main(flash);
    HuAudFXPlay(SOUND_LINE);
    for (i = 1; i <= FLASH_STEPS; i++) {
        func_8005BEE0_main(flash, (s16)((1.0f - i / (f32)FLASH_STEPS) * 256.0f));
        HuPrcVSleep();
    }
}

static void windows_end(s16* windows, s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        func_8005FE90_main(windows[i]);
    }
    for (i = 0; i < count; i++) {
        func_8005F364_main(windows[i]);
    }
}

// ---- The red computer: the minigame records.
#define LINES 10
#define LINE_H 14
#define MSG_HIDDEN 0x4500  // a minigame not come up yet: its name and record as question marks
#define TAB 12             // a window's tab stops (0x0E), each this far
#define VALUE_END 194      // where MP3's times end

// MP3's records in its sheet's order, the tables func_80107F50_option has: each one's number in the save, its minigame
// (counted from 1, 0 and -1 the two flags below), and its line, 0x4501 on.
#define RECORD_IDS ((const u8*)0x80113A08)
#define RECORD_MINIGAMES ((const s8*)0x80113A14)
#define RECORD_MESSAGES ((const u32*)0x80113A20)
#define FLAG_RECORD_72 0x2B // the last minigame's
#define FLAG_RECORD_0 0x1E
#define FLAG_RECORD_M1 0x1F

// The guests' minigames that keep a record, in the order of their own games' records.
static const s8 mp1_records[] = { 0x1D, 0x25, 0x2F, 0x1B, 0x24, 0x35 };
static const s8 mp2_records[] = { 0x1B, 0x1C, 0x1F, 0x29, 0x35 };

static s32 guest_records(s32 game, const s8** ids) {
    *ids = game == GAME_MP1 ? mp1_records : mp2_records;
    return game == GAME_MP1 ? ARRAY_COUNT(mp1_records) : ARRAY_COUNT(mp2_records);
}

// A number in a line's insert (0 to 2). The window keeps where the text is and reads it as the line is drawn, so each
// insert has its own.
static char insert_text[3][16] __attribute__((aligned(8)));

static void insert_number(s16 window, s32 insert, const char* format, s32 value) {
    sprintf(insert_text[insert], format, value);
    func_8005B6BC_main(window, (u32)insert_text[insert], insert);
}

// A time in frames, so many a second: minutes, seconds and hundredths. MP3 shows a 30-a-second one's hundredths out of
// 99.
static void insert_time(s16 window, s32 frames, s32 rate) {
    s32 rest = frames % (rate * 60);

    insert_number(window, 0, "%d", frames / (rate * 60));
    insert_number(window, 1, "%02d", rest / rate);
    insert_number(window, 2, "%02d", rate == 60 ? (s32)((f32)(rest % 60) / 60.0f * 100.0f)
                                                : (s32)((f32)(rest % 30) * (1.0f / 30.0f) * 99.0f));
}

static void mp3_line_set(s16 window, s32 line) {
    s32 id = RECORD_IDS[line];
    s32 minigame = RECORD_MINIGAMES[line] - 1;
    s32 record = (s16)GWMgRecordGet(id);
    s32 open;

    if (record < 0) {
        record = 0;
    }
    switch (id) {
        case 0: // metres
            insert_number(window, 0, "%3d", record);
            break;
        case 3:
        case 9:
            insert_time(window, record, 30);
            break;
        case 4: // metres, with hundredths
            insert_number(window, 0, "%3d", record / 100);
            insert_number(window, 1, "%02d", record % 100);
            break;
        case 8: // points
            insert_number(window, 0, "%4d", record);
            break;
        default:
            insert_time(window, record, 60);
            break;
    }
    func_8005FFA8_main(window);
    if (minigame == 0x46) {
        open = _CheckFlag(FLAG_RECORD_72);
    } else if (minigame >= 0) {
        open = GWMgUnlockCheck(minigame);
    } else {
        open = _CheckFlag(minigame == -1 ? FLAG_RECORD_0 : FLAG_RECORD_M1);
    }
    func_8005B43C_main(window, open ? RECORD_MESSAGES[line] : MSG_HIDDEN, -1, -1);
}

static const char* guest_name(s32 game, s32 id) {
    s32 kind, i, count;

    for (kind = MINIGAME_4P; kind < MINIGAME_TYPE_END; kind++) {
        const GuestMinigame* pool = game == GAME_MP1 ? mp1_pool(kind, &count) : mp2_pool(kind, &count);

        for (i = 0; pool != NULL && i < count; i++) {
            if (pool[i].id == id) {
                return pool[i].name;
            }
        }
    }
    return "\x0B";
}

static s32 text_width(const char* text) {
    s32 width = 0;

    while (*text != 0) {
        width += D_800A2194_main[(u8)*text++];
    }
    return width;
}

// A guest's line: its minigame's name and, over the tab stops, its record, ending where MP3's times do.
static void guest_line_set(s16 window, s32 game, s32 id, char* text) {
    char record[32];
    const char* from = guest_name(game, id);
    char* at = text;
    s32 tabs;

    func_8005FFA8_main(window);
    if (combined_room_unlocked(game, id) <= 0 || !combined_room_record(game, id, record)) {
        func_8005B43C_main(window, MSG_HIDDEN, -1, -1);
        return;
    }
    tabs = (VALUE_END - text_width(record)) / TAB - text_width(from) / TAB;
    while (*from != 0) {
        *at++ = *from++;
    }
    do {
        *at++ = 0x0E;
    } while (--tabs > 0);
    from = record;
    while (*from != 0) {
        *at++ = *from++;
    }
    *at = 0;
    func_8005B43C_main(window, (s32)(u32)text, -1, -1);
}

static char line_text[LINES][80] __attribute__((aligned(8)));

RECOMP_PATCH void func_80107F50_option(s32 file, s16 x, s16 y) {
    s16 windows[LINES];
    const s8* ids = NULL;
    s16 sheet, sprite, flash;
    s32 count = LINES;
    s32 i, page, game;
    s32 pressed = 0; // what turned the page (0: the sheet opens)

    castle_game_count = 0;
    page_title = -1;
    for (game = GAME_MP1; game < GAME_MP3; game++) {
        guest_records(game, &ids);
        if (combined_room_unlocked(game, ids[0]) >= 0) {
            castle_games[castle_game_count++] = game;
        }
    }
    page = castle_game_count;
    castle_games[castle_game_count++] = GAME_MP3;

    HuPrcSleep(3);
    sheet = sheet_make(file, x, y, &sprite);
    do {
        game = castle_games[page];
        count = game == GAME_MP3 ? LINES : guest_records(game, &ids);
        for (i = 0; i < count; i++) {
            windows[i] = func_80061188_main(-1, x + TEXT_X, y + TEXT_Y + i * LINE_H, TEXT_W, TEXT_H, 0);
            func_8005BEE0_main(windows[i], 0);
        }
        flash = flash_make();
        if (pressed == 0) {
            sheet_open(sheet);
        }
        castle_tabs(page, y + TABS_Y);
        for (i = 0; i < count; i++) {
            if (game == GAME_MP3) {
                mp3_line_set(windows[i], i);
            } else {
                guest_line_set(windows[i], game, ids[i], line_text[i]);
            }
            flash_at(flash, x, y + TEXT_Y + 9 + i * LINE_H);
        }
        func_8005F364_main(flash);
        do {
            HuPrcVSleep();
            pressed = PRESSED & (BUTTON_A | BUTTON_B | (castle_game_count > 1 ? BUTTON_L | BUTTON_R : 0));
        } while (pressed == 0);
        if (pressed & (BUTTON_A | BUTTON_B)) {
            break;
        }
        HuAudFXPlay(SOUND_PAGE);
        page = castle_turned(page, pressed);
        windows_end(windows, count);
        HuPrcSleep(3);
    } while (1);

    castle_tabs_end();
    for (i = 0; i < count; i++) {
        func_8005FE90_main(windows[i]);
    }
    HuAudFXPlay(SOUND_CLOSE);
    sheet_close(sheet);
    for (i = 0; i < count; i++) {
        func_8005F364_main(windows[i]);
    }
    func_8000C184_main(sheet);
    HuSprKill(sprite);
}

// ---- The green computer: the Battle Royal boards.
#define BOARD_LINES 6
#define CHARACTERS 8
#define BOARDS_MAX 8 // MP1's eight
#define SPRITE_FACES 0x1F0004
#define SPRITE_DIGITS 0x1F0007
#define MP3_BOARDS 6 // Waluigi's Island too, open from the start here (decision 38)
#define MSG_TITLE 0x5000 // "Battle Royal Map"
#define MSG_BOARD 0x5002 // Chilly Waters, then MP3's others in their order
#define MSG_PLAYED 0x500E
#define MSG_WON 0x500F
#define MSG_TURN 0x5010
#define MSG_BACK 0x5011
// func_8010C3E4_option's tables: each window's place on the sheet (x, y, w, h), and each column's character, both its
// face's frame and its wins'.
#define BOARD_LAYOUT ((const f32(*)[4])0x801138EC)
#define BOARD_CHARACTERS ((const s32*)0x801138C8)
// MP3's own counts in its save, nine bytes a board: its games, then each character's wins.
#define MP3_COUNTS ((const u8*)0x800CC0E7)

static char board_text[256] __attribute__((aligned(8)));
static char board_name[64] __attribute__((aligned(8)));

// The shown game's boards.
static s32 boards_of(s32 game) {
    s32 n = 0;

    if (game == GAME_MP3) {
        return MP3_BOARDS;
    }
    while (n < BOARDS_MAX && combined_board_slot(game, n, board_text) >= 0) {
        n++;
    }
    return n;
}

// A board's games and wins into counts, and its name's message or text: a guest's is its board select text's, where
// 0x0F starts its look and 0x16 ends it, as MP3's own names here are written.
static s32 board_read(s32 game, s32 board, u8* counts) {
    const char* from = board_text;
    char* at = board_name;
    s32 i, guest;

    if (game == GAME_MP3) {
        for (i = 0; i <= CHARACTERS; i++) {
            counts[i] = MP3_COUNTS[board * 9 + i];
        }
        return MSG_BOARD + board;
    }
    guest = combined_board_slot(game, board, board_text);
    combined_board_counts(guest, counts);
    *at++ = 0x0B;
    while (*from != 0 && *from != 0x0F) {
        from++;
    }
    while (*from != 0 && *from != 0x16 && at < board_name + sizeof(board_name) - 2) {
        *at++ = *from++;
    }
    *at++ = 0x16;
    *at = 0;
    return (s32)(u32)board_name;
}

RECOMP_PATCH void func_8010C3E4_option(s32 file, s16 x, s16 y) {
    static const s32 messages[BOARD_LINES] = { MSG_TITLE, 0, MSG_PLAYED, MSG_WON, MSG_TURN, MSG_BACK };
    s16 windows[BOARD_LINES];
    s16 faces[CHARACTERS];
    s16 digits[CHARACTERS][2];
    s8 at_board[GAME_MP3 + 1];
    u8 counts[1 + CHARACTERS];
    s16 sheet, sprite, face_sprite, digit_sprite, flash;
    s32 i, j, page, game, boards, name, pressed, wins;

    castle_game_count = 0;
    page_title = -1;
    for (game = GAME_MP1; game < GAME_MP3; game++) {
        at_board[game] = 0;
        if (combined_board_slot(game, 0, board_text) >= 0) {
            castle_games[castle_game_count++] = game;
        }
    }
    at_board[GAME_MP3] = 0;
    page = castle_game_count;
    castle_games[castle_game_count++] = GAME_MP3;

    HuPrcSleep(3);
    sheet = sheet_make(file, x, y, &sprite);
    face_sprite = func_8000B838_main(SPRITE_FACES);
    for (i = 0; i < CHARACTERS; i++) {
        faces[i] = InitEspriteSlot(face_sprite, 0, 1);
        func_8000BBD4_main(faces[i], x + i * 24 - 0x54, y + 0xC);
        func_8000BCC8_main(faces[i], 0x8000);
        func_8000BE5C_main(faces[i], 1.0f, 1.0f);
        func_8000BDDC_main(faces[i], 1);
        func_8000BD94_main(faces[i], BOARD_CHARACTERS[i], 0);
        func_8000BB94_main(faces[i]);
    }
    digit_sprite = func_8000B838_main(SPRITE_DIGITS);
    for (i = 0; i < CHARACTERS; i++) {
        for (j = 0; j < 2; j++) {
            digits[i][j] = InitEspriteSlot(digit_sprite, 0, 1);
            func_8000BBD4_main(digits[i][j], x + i * 24 - 0x60 + 8 + j * 8, y + 0x1A);
            func_8000BCC8_main(digits[i][j], 0x8000);
            func_8000BE5C_main(digits[i][j], 1.0f, 1.0f);
            func_8000BDDC_main(digits[i][j], 1);
            func_8000BB94_main(digits[i][j]);
        }
    }
    flash = flash_make();
    sheet_open(sheet);
    castle_tabs(page, y + TABS_Y);

    while (1) {
        game = castle_games[page];
        boards = boards_of(game);
        name = board_read(game, at_board[game], counts);
        for (i = 0; i < BOARD_LINES; i++) {
            const f32* at = BOARD_LAYOUT[i];

            windows[i] = func_80061188_main(-1, (s32)(x + TEXT_X + at[0]), (s32)(y + TEXT_Y + at[1]), (s32)at[2],
                (s32)at[3], 0);
            func_8005BEE0_main(windows[i], 0);
            if (i == 2) {
                insert_number(windows[i], 0, "%2d", counts[0] < 99 ? counts[0] : 99);
            }
            func_8005B43C_main(windows[i], i == 1 ? name : messages[i], -1, -1);
        }
        for (i = 0; i < BOARD_LINES; i++) {
            if (i == 4) { // the wins, over the lines to turn the page and go back
                for (j = 0; j < CHARACTERS; j++) {
                    func_8000BB54_main(faces[j]);
                }
                flash_at(flash, x, y + 0xA);
                for (j = 0; j < CHARACTERS; j++) {
                    wins = counts[1 + BOARD_CHARACTERS[j]];
                    func_8000BD94_main(digits[j][0], wins / 10 < 10 ? wins / 10 : 9, 0);
                    func_8000BD94_main(digits[j][1], wins % 10, 0);
                    func_8000BDDC_main(digits[j][0], 1);
                    func_8000BDDC_main(digits[j][1], 1);
                    if (wins >= 10) {
                        func_8000BB54_main(digits[j][0]);
                    }
                    func_8000BB54_main(digits[j][1]);
                }
                flash_at(flash, x, y + 0x19);
                func_8005FE90_main(flash);
            }
            func_8005FFA8_main(windows[i]);
            flash_at(flash, x, (s32)(y + TEXT_Y + BOARD_LAYOUT[i][1] + 9.0f));
        }
        do {
            HuPrcVSleep();
            pressed = (PRESSED & (BUTTON_B | (castle_game_count > 1 ? BUTTON_L | BUTTON_R : 0))) |
                      ((PRESSED | func_801130E8_option(0)) & (BUTTON_LEFT | BUTTON_RIGHT));
        } while (pressed == 0);
        if (!(pressed & BUTTON_B)) {
            if (pressed & (BUTTON_L | BUTTON_R)) {
                HuAudFXPlay(SOUND_PAGE);
                page = castle_turned(page, pressed);
                castle_tabs(page, y + TABS_Y);
            } else {
                at_board[game] = (at_board[game] + (pressed & BUTTON_RIGHT ? 1 : boards - 1)) % boards;
            }
        } else {
            HuAudFXPlay(SOUND_CLOSE);
            castle_tabs_end();
            func_8005F364_main(flash);
        }
        for (i = 0; i < CHARACTERS; i++) {
            func_8000BB94_main(faces[i]);
            func_8000BB94_main(digits[i][0]);
            func_8000BB94_main(digits[i][1]);
        }
        windows_end(windows, BOARD_LINES);
        HuPrcSleep(3);
        if (pressed & BUTTON_B) {
            break;
        }
    }

    sheet_close(sheet);
    for (i = 0; i < CHARACTERS; i++) {
        func_8000C184_main(faces[i]);
        func_8000C184_main(digits[i][0]);
        func_8000C184_main(digits[i][1]);
    }
    HuSprKill(face_sprite);
    HuSprKill(digit_sprite);
    func_8000C184_main(sheet);
    HuSprKill(sprite);
}

// ---- The green computer's other sheet, the Duel Map (func_8010D5B0_option), MP3's own. It passes over Backtrack's page
// until the save has the flag Story Mode sets at its end. The board is open from the start here, so the flag reads as set
// while that sheet can be up: from the computer's question which map to its next words. The save's own flag is never
// written, and the castle's song list, which reads it too, still waits for Story Mode.
#define FLAG_BACKTRACK 0x30
#define MSG_WHICH_MAP 0x4E11
#define SAVE_FLAGS ((const u8*)0x800CC153)

s32 func_80111C50_option(s32, s32);

static s32 maps_open;

// A window's words in the castle.
RECOMP_PATCH s32 func_80113408_option(s32 window, s32 message) {
    maps_open = message == MSG_WHICH_MAP;
    return func_80111C50_option(window, message);
}

RECOMP_PATCH s32 _CheckFlag(s32 flag) {
    if (flag == FLAG_BACKTRACK && maps_open) {
        return 1;
    }
    return SAVE_FLAGS[flag / 8] & (1 << (flag % 8));
}
