// The combined program's: the two computers in MP3's Peach's Castle (its option overlay, 0x7B) with pages for MP1's and
// MP2's minigames and boards. The red one's sheet is MP3's ten minigame records, the green one's its Battle Royal
// boards, each with its games played and won by character; both have a page for each game now, MP1's shown first and
// MP3's as it was, L or Z and R turning them and the games' logo tabs naming them on the sheet's lower edge, as in board
// select (mp3-patches/board_select.c). On the green one the stick turns the shown game's boards, as MP3's own. A guest
// without its ROM has no page. The green one's Duel Map sheet (func_8010D5B0_option) stays MP3's, Duel's boards being
// its own, but has Backtrack's page from the start, as Duel has the board (decision 38).
//
// The Mini-Game Room's own computer (mgmode, 0x69: "View Mini-Game Records") is the red one's screen again, with the
// same pages.
//
// The green one asks which to view, the Battle Royal Map or the Duel Map, and has a third choice under them, Bank: the
// coin bank's sheet (src/bank.cpp), the parties' results' with that one page and no tabs: its coins and the Stars that
// came in, and from there its costumes, MP2's five and five outfits themed on a board, to buy and put on for any board,
// and each character's colours, to buy and put on them everywhere (src/character_colours.cpp).
// An online match has no such choice, a bank being each PC's own.
//
// A guest's records are its own game's, kept by src/combined.cpp (minigame_records.txt), a line for each minigame that
// keeps one, hidden as MP3 hides its own until the minigame has come up. Its boards' games and wins are kept by
// src/board_records.cpp (board_records.txt), counted by mp3-patches/boards.c's party_over.
//
// func_80107F50_option and func_8010C3E4_option are written out in C from the game's own code (rom 0x5334D0), as MP3
// has them but for the pages. func_80107D0C_mgmode is the first one's code over again, with its own copy of the tables.

#include "patches.h"
#include "combined_shop_preview.h"

#define GAME_MP1 1
#define GAME_MP2 2
#define GAME_MP3 3
#define PAGE_BANK 6 // the coin bank's page, in a game's place

// The natives: src/combined.cpp's of the Mini-Game Room (mp3-patches/minigame_room.c has their addresses), whether a
// guest's minigame has come up (1), not yet (0) or its game is not there (-1), and its record's text; src/boards.cpp's
// of board select (mp3-patches/board_select.c), a guest game's board in a slot, its number, or -1 past its boards, and
// its text; and src/board_records.cpp's, a guest board's games, then each character's wins.
s32 combined_room_unlocked(s32 game, s32 id);
s32 combined_room_record(s32 game, s32 id, char* text);
s32 combined_board_slot(s32 game, s32 slot, char* text);
void combined_board_counts(s32 guest_id, u8* counts);
__asm__(".globl combined_board_counts\n combined_board_counts = 0x8F000FB8\n");
// src/bank.cpp's: the coin bank's coins, -1 in an online match, and the Stars ever put in.
s32 combined_bank_coins(void);
s32 combined_bank_stars(void);
__asm__(".globl combined_bank_stars\n combined_bank_stars = 0x8F000FD8\n");
// The costumes bought, a bit each, from bit 10 those not for sale yet, their board not played, a bit each, and from bit
// 20 the one worn + 1, -1 where there are none to sell; and one put on, bought first if it isn't yet, or taken off if
// it is worn, 0 with too few coins.
s32 combined_bank_costumes(void);
s32 combined_bank_costume(s32 costume, s32 price);
__asm__(".globl combined_bank_costumes\n combined_bank_costumes = 0x8F000FEC\n"
        ".globl combined_bank_costume\n combined_bank_costume = 0x8F000FF0\n");
// A character's colours, in the same way: bought, a bit each, and from bit 20 the one they have on + 1; and one put on
// or taken off.
s32 combined_bank_colours(s32 chr);
s32 combined_bank_colour(s32 chr, s32 colour, s32 price);
__asm__(".globl combined_bank_colours\n combined_bank_colours = 0x8F000FF8\n"
        ".globl combined_bank_colour\n combined_bank_colour = 0x8F000FFC\n");
// The special banks, in the same way again (src/bank.h's order): bought, and from bit 20 the one in use + 1, -1 without
// MP1; and one put to use, or out of it for the plain bank.
s32 combined_bank_specials(void);
s32 combined_bank_special(s32 special, s32 price);
__asm__(".globl combined_bank_specials\n combined_bank_specials = 0x8F001008\n"
        ".globl combined_bank_special\n combined_bank_special = 0x8F00100C\n");
// Its picture as an MP3 sprite file, `size` pixels each way: the file's size, written at dst unless that is 0
// (src/bank_models.cpp).
u32 combined_bank_icon(s32 special, void* dst, s32 size);
__asm__(".globl combined_bank_icon\n combined_bank_icon = 0x8F001020\n");
// mp3-patches/minigame_room.c's: words and a number added to a text, and where it ends then.
char* text_add(char* at, const char* text);
char* number_add(char* at, s32 n);

// mp3-patches/roulette.c's guests' minigames of a kind (enums.h's MINIGAME_*): the names.
typedef struct GuestMinigame {
    s8 id;
    const char* name;
    u8 easy;
} GuestMinigame;
const GuestMinigame* mp2_room_pool(s32 kind, s32* count);
const GuestMinigame* mp1_room_pool(s32 kind, s32* count);

// mp3-patches/logo_title.c's page tabs.
s32 logo_tabs_show(s32 left, s32 game, s32 right, s32 pages, s32 page, s32 y);
void logo_tabs_hide(void);

s16 func_8000B838_main(s32);
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void*);
s16 func_80055810_main(void*);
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
#define BUTTON_Z 0x2000
#define BUTTON_START 0x1000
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
s32 castle_games[4];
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

// The page L or Z, or R, goes to.
s32 castle_turned(s32 page, s32 pressed) {
    return (page + (pressed & BUTTON_R ? 1 : castle_game_count - 1)) % castle_game_count;
}

// ---- The green one's sheet without its PARTY MODE RESULTS banner, for the coin bank's page, which is no result. The picture
// (its file 0xE/0x2E, 278x210, a byte a pixel) has only its two greens' stripes behind the banner, a row each. The rows
// under it, to the dark panel's top, go too: there the shell on the panel comes out over it, cut off flat by the banner.
#define SHEET_W 278
#define SHEET_H 210
#define SHEET_PIXELS 0x20  // where the file has its pixels' offset
#define BANNER_LEFT 34
#define BANNER_RIGHT 250
#define BANNER_TOP 6
#define BANNER_BOTTOM 33

static s16 bank_sheet(s32 file) {
    u8* data = DataRead(file);
    s16 sprite;
    s32 x, y;

    if (*(u16*)(data + 0x14) == SHEET_W && *(u16*)(data + 0x16) == SHEET_H) {
        u8* pixels = data + *(u32*)(data + SHEET_PIXELS);

        for (y = BANNER_TOP; y < BANNER_BOTTOM; y++) {
            for (x = BANNER_LEFT; x < BANNER_RIGHT; x++) {
                pixels[y * SHEET_W + x] = 1 + (y & 1);
            }
        }
    }
    sprite = func_80055810_main(data);
    DataClose(data);
    return sprite;
}

// ---- What both sheets do: the sheet opening and closing, and a line's flash, a white bar that fades off it.
static s16 sheet_make(s32 file, s32 bank, s16 x, s16 y, s16* sprite) {
    s16 slot;

    *sprite = bank ? bank_sheet(file) : func_8000B838_main(file);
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

// The sheet over to another place, and back, for what is shown beside it.
#define PREVIEW_ROOM 24
#define SLIDE_STEPS 8

static void sheet_slide(s16 slot, s16 from, s16 to, s16 y) {
    s32 i;

    for (i = 1; i <= SLIDE_STEPS; i++) {
        func_8000BBD4_main(slot, from + (s32)((to - from) * sindf(i * 90.0f / SLIDE_STEPS)), y);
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

// ---- The red computer, and the Mini-Game Room's: the minigame records.
#define LINES 10
#define LINE_H 14
#define MSG_HIDDEN 0x4500  // a minigame not come up yet: its name and record as question marks
#define TAB 12             // a window's tab stops (0x0E), each this far
#define VALUE_END 194      // where MP3's times end
#define VALUE_ROOM 24      // a bank number's window past its text; MP3 moves a window that ends right of 296 left

// MP3's records in its sheet's order, the tables func_80107F50_option and func_80107D0C_mgmode each have in their own
// overlay: each one's number in the save, its minigame (counted from 1, 0 and -1 the two flags below), and its line,
// 0x4501 on.
typedef struct RecordTables {
    u8 ids[12];
    s8 minigames[12];
    u32 messages[LINES];
} RecordTables;
#define OPTION_RECORDS ((const RecordTables*)0x80113A08)
#define ROOM_RECORDS ((const RecordTables*)0x8011A484)
#define FLAG_RECORD_72 0x2B // the last minigame's
#define FLAG_RECORD_0 0x1E
#define FLAG_RECORD_M1 0x1F

// The guests' minigames that keep a record, in the order of their own games' records; Driver's Ed's courses are the
// room's five (roulette.c's mp2_item), and MP1's Slot Car Derby's tracks its two (mp1_room_4p).
static const s8 mp1_records[] = { 0x1D, 0x06, 0x08, 0x2F, 0x1B, 0x24, 0x35 };
static const s8 mp2_records[] = { 0x1B, 0x1C, 0x1F, 0x29, 0x35, 0x50, 0x51, 0x52, 0x53, 0x54 };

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

static void mp3_line_set(s16 window, const RecordTables* tables, s32 line) {
    s32 id = tables->ids[line];
    s32 minigame = tables->minigames[line] - 1;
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
    func_8005B43C_main(window, open ? tables->messages[line] : MSG_HIDDEN, -1, -1);
}

static const char* guest_name(s32 game, s32 id) {
    s32 kind, i, count;

    for (kind = MINIGAME_4P; kind < MINIGAME_TYPE_END; kind++) {
        const GuestMinigame* pool = game == GAME_MP1 ? mp1_room_pool(kind, &count) : mp2_room_pool(kind, &count);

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

static void minigame_records(s32 file, s16 x, s16 y, const RecordTables* tables) {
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
    page = 0;
    castle_games[castle_game_count++] = GAME_MP3;

    HuPrcSleep(3);
    sheet = sheet_make(file, FALSE, x, y, &sprite);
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
                mp3_line_set(windows[i], tables, i);
            } else {
                guest_line_set(windows[i], game, ids[i], line_text[i]);
            }
            flash_at(flash, x, y + TEXT_Y + 9 + i * LINE_H);
        }
        func_8005F364_main(flash);
        do {
            HuPrcVSleep();
            pressed = PRESSED & (BUTTON_A | BUTTON_B | (castle_game_count > 1 ? BUTTON_L | BUTTON_Z | BUTTON_R : 0));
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

RECOMP_PATCH void func_80107F50_option(s32 file, s16 x, s16 y) {
    minigame_records(file, x, y, OPTION_RECORDS);
}

RECOMP_PATCH void func_80107D0C_mgmode(s32 file, s16 x, s16 y) {
    minigame_records(file, x, y, ROOM_RECORDS);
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

// The coin bank's page: its lines, made and shown one by one as a board's are, MP3's "Back" last in its own place, and
// over it what it sells, each with its button: the costumes, where there are any, the characters' colours, and the special
// banks, where MP1 is there to play them. Its two numbers have windows of their own, as the tab stops are too far apart to end
// both at one place.
#define BANK_WINDOWS 12 // its lines, and the numbers' windows
#define BACK_TOP ((s32)BOARD_LAYOUT[BOARD_LINES - 1][1])

static s16 text_window(s32 text, s32 left, s32 top, s32 width, s32 height) {
    s16 window = func_80061188_main(-1, left + TEXT_X, top + TEXT_Y, width, height, 0);

    func_8005BEE0_main(window, 0);
    func_8005B43C_main(window, text, -1, -1);
    func_8005FFA8_main(window);
    return window;
}

// One ending where MP3's values do. Its text starts with a 0x0B.
static s16 value_window(const char* text, s32 left, s32 top) {
    s32 width = text_width(text + 1);

    return text_window((s32)(u32)text, left + VALUE_END - width, top, width + VALUE_ROOM, TEXT_H);
}

// The buttons that open a page of what it sells.
static s32 bank_buttons(void) {
    return BUTTON_Z | (combined_bank_costumes() < 0 ? 0 : BUTTON_A) | (combined_bank_specials() < 0 ? 0 : BUTTON_START);
}

static s32 bank_page(s16* windows, s16 flash, s16 x, s16 y) {
    static const struct {
        s16 top;
        u16 button; // the line's own, 0 none
        const char* words;
    } lines[] = {
        { 0, 0, "\x0B\x05" "Coin Bank\x08" },
        { 14, 0, "\x0B" "Coins in the bank" },
        { 26, 0, "\x0B" "Stars brought home" },
        { 40, 0, "\x0B" "Every party\\s coins go in here\x82" },
        { 52, 0, "\x0B" "with 50 more for each Star\x85" },
        { 64, 0, "\x0B" "Spend them in the Mini=Game Room\x85" },
        { 78, BUTTON_A, "\x0B!\x85\x85\x85" "Costumes" }, // 0x21, the A button
        { 90, BUTTON_Z, "\x0B\x27\x85\x85\x85" "Character Colors" }, // 0x27, Z
        { 102, BUTTON_START, "\x0B+\x85\x85\x85" "Special Banks" }, // 0x2B, Start
    };
    const s32 buttons = bank_buttons();
    const s32 values[2] = { combined_bank_coins(), combined_bank_stars() };
    s32 count = 0;
    s32 i;

    for (i = 0; i < ARRAY_COUNT(lines); i++) {
        if (lines[i].button & ~buttons) {
            continue;
        }
        windows[count++] = text_window((s32)(u32)lines[i].words, x, y + lines[i].top, TEXT_W, TEXT_H);
        if (i == 1 || i == 2) {
            sprintf(line_text[i], "\x0B%d", (int)values[i - 1]);
            windows[count++] = value_window(line_text[i], x, y + lines[i].top);
        }
        flash_at(flash, x, y + TEXT_Y + lines[i].top + 9);
    }
    windows[count++] = text_window(MSG_BACK, x, y + BACK_TOP, TEXT_W, TEXT_H);
    flash_at(flash, x, y + TEXT_Y + BACK_TOP + 9);
    func_8005FE90_main(flash);
    return count;
}

// What the bank sells, on the same sheet, in pages of five and a line to a second one: the costumes (src/costumes.h's
// numbers), MP2's five and the five outfits themed on a board, and a character's colours, picked from a list of the
// eight (colours_page): Yoshi's ten (src/yoshi.cpp's) and five for each other (src/character_colours.cpp's). Each has
// its price until it is bought, then whether it is on. An outfit's board has to be played first. The glove picks one: A
// asks before it buys one, which puts it on, and puts a bought one on or takes it off. Here all four players put a
// costume on or take it off, and the character select changes one character's with L and R, the party's board outfit
// (or Off) with Start, and colour with Z (src/bank.cpp's offer_looks). A costume is worn on every board (src/boards.cpp's
// combined_boards_costume), a colour in every scene of the three games. The four special banks have one page, and what
// the one the glove is on does is under their list, with it turning in a box beside that, and each has its picture
// before its name.
#define SHOP_ROWS 5 // a page's, of its own numbers
#define COSTUME_PRICE 500
#define COLOUR_PRICE 200 // but Yoshi's last two
#define SHOP_TOP 36
#define SHOP_H 14 // a window's line
#define DOES_TOP 94 // what a special bank does, under their list
#define DOES_H 12
#define DOES_LINES 2
#define SHOP_LIST_H 98 // all six lines: MP3 turns the page after four in one of 74
#define SOUND_YES 2
#define SOUND_NO 4
#define SOUND_BOUGHT 0x105 // minigame_room.c's
#define ROW_INDENT "\x1A\x1A" // the glove's room
#define ROW(name) ROW_INDENT "\x0C" name "\x0D"
#define ICON_ROW(name) ROW(ROW_INDENT name) // with a special bank's picture between the glove and its name
#define ICON_SIZE 14 // a line's
#define ICON_DETAIL 4
#define ICON_X -68 // their middle, from the sheet's
#define ICON_Y -24

// Its pages: the costumes and a character's colours, each a page and its second (only Yoshi's colours have one), and the
// special banks, one alone.
enum { SHOP_COSTUMES, SHOP_OUTFITS, SHOP_COLOURS, SHOP_COLOURS_2, SHOP_BANKS };

static const char* const costume_names[2 * SHOP_ROWS] = { "Cowboy", "Pirate", "Wizard", "Space", "Explorer",
    "Birthday Cake", "Battle Canyon", "Bowser Land", "Chilly Waters", "Creepy Cavern" };
static const char* const outfit_boards[SHOP_ROWS] = { "Peach\\s Birthday Cake", "Wario\\s Battle Canyon",
    "Bowser Land", "Chilly Waters", "Creepy Cavern" };
static const struct {
    const char* skin;
    const char* shoes;
    s16 price;
} yoshis[2 * SHOP_ROWS] = {
    { "a red", "blue", 200 }, { "a light blue", "purple", 200 }, { "a pink", "yellow", 200 }, { "a blue", "pink", 200 },
    { "a yellow", "green", 200 }, { "a brown", "beige", 200 }, { "an orange", "dark blue", 200 },
    { "a purple", "magenta", 200 }, { "a black", "white", 500 }, { "a white", "light blue", 500 },
};
static const struct {
    const char* name;
    const char* does[DOES_LINES];
    s16 price;
} specials[] = {
    { "Lucky Box", { "\x0B" "Every party\\s coins", "\x0B" "come to a tenth more\x85" }, 1000 },
    { "Casino Box", { "\x0B" "Stop its light\xC2 You get half", "\x0B" "the coins\x82 all\x82 or double\x85" }, 1000 },
    { "Player Bank", { "\x0B" "The more people play\x82 the more", "\x0B" "coins\x82 up to half again for four\x85" }, 1500 },
    { "Winner Bank", { "\x0B" "Play alone\xC2 Each computer you", "\x0B" "beat is worth more coins\x85" }, 1500 },
};
// The characters by MP3's numbers, and their colours in src/character_colours.cpp's order; Yoshi's are above.
#define YOSHI 3
static const char* const character_names[CHARACTERS] = { "Mario", "Luigi", "Peach", "Yoshi", "Wario", "Donkey Kong",
    "Waluigi", "Daisy" };
static const char* const colour_names[CHARACTERS][SHOP_ROWS] = {
    { "Fire", "Ice", "Classic", "Gold", "Shadow" },
    { "Fire", "Ice", "Classic", "Mr\x85 L", "Gooigi" },
    { "Fire", "Ice", "Rosalina", "Gold", "Shadow Queen" },
    { "Red", "Light Blue", "Pink", "Blue", "Yellow" },
    { "Fire", "Ice", "Biker", "Gold", "Vampire" },
    { "Fire", "Ice", "Gold", "Black", "Grape" },
    { "Fire", "Ice", "Tennis", "Gold", "Midnight" },
    { "Fire", "Ice", "Classic", "Emerald", "Royal" },
};
static s32 shop_chr; // whose colours the page has
static char colours_title[32] __attribute__((aligned(8)));
static char colours_rows[128] __attribute__((aligned(8)));
static char shop_text[160] __attribute__((aligned(8)));

static s32 shop_price(s32 page, s32 item) {
    return page == SHOP_BANKS ? specials[item].price : page < SHOP_COLOURS ? COSTUME_PRICE
        : shop_chr == YOSHI ? yoshis[item].price : COLOUR_PRICE;
}

// MP3's list (func_8005E1D8_main) plays its own sound for A and for B, so the pages add none for a pick, only where one
// is refused or coins are spent: a second one is heard after it, or cuts it off when it starts in the same frame.

// What the list says for one that can't be bought, until A or B.
static void shop_refuse(s16 list) {
    HuAudFXPlay(SOUND_NO);
    func_8005B43C_main(list, (s32)(u32)shop_text, -1, -1);
    do {
        HuPrcVSleep();
    } while ((PRESSED & (BUTTON_A | BUTTON_B)) == 0);
}

// What an unbought one's A says and asks, in the list's place; whether to buy it.
static s32 shop_ask(s16 list, s32 page, s32 item, s32 price, s32 coins, s32 locked) {
    char* at = text_add(shop_text, "\x0B");

    if (locked) {
        at = text_add(at, "Finish a party on\x0A");
        at = text_add(at, outfit_boards[item - SHOP_ROWS]);
        text_add(at, "\x0A" "to have this outfit for sale\x85");
        shop_refuse(list);
        return 0;
    }
    if (coins < price) {
        at = text_add(at, "That takes ");
        at = number_add(at, price - coins);
        text_add(at, " more coins\x85");
        shop_refuse(list);
        return 0;
    }
    at = text_add(at, "Buy ");
    if (page == SHOP_BANKS) {
        at = text_add(at, "the ");
        at = text_add(at, specials[item].name);
        at = text_add(at, " for ");
        at = number_add(at, price);
        at = text_add(at, " coins\xC3");
    } else if (page >= SHOP_COLOURS && shop_chr != YOSHI) {
        at = text_add(at, character_names[shop_chr]);
        at = text_add(at, "\\s ");
        at = text_add(at, colour_names[shop_chr][item]);
        at = text_add(at, " colors\x0A" "for ");
        at = number_add(at, price);
        at = text_add(at, " coins\xC3 Z on the character\x0A" "select changes them\x85");
    } else if (page >= SHOP_COLOURS) {
        at = text_add(at, yoshis[item].skin);
        at = text_add(at, " Yoshi with\x0A");
        at = text_add(at, yoshis[item].shoes);
        at = text_add(at, " shoes for ");
        at = number_add(at, price);
        at = text_add(at, " coins\xC3");
    } else {
        at = text_add(at, "the ");
        at = text_add(at, costume_names[item]);
        at = text_add(at, item < SHOP_ROWS ? " costume for\x0A" : " outfit for\x0A");
        at = number_add(at, price);
        at = text_add(at, " coins\xC3 Everyone wears it\x85\x0A" "L and R on the character select\x0A" "change it for one character\x85");
    }
    text_add(at, "\x0A" ROW("Yes") "\x0A" ROW("No"));
    func_8005B43C_main(list, (s32)(u32)shop_text, -1, -1);
    while (func_8005E0C0_main(list) != 0) {
        HuPrcVSleep();
    }
    return func_8005E1D8_main(list, 0, 0) == 0;
}

// A row of a list, after the ones before it.
static char* row_add(char* at, const char* name) {
    at = text_add(at, at == colours_rows ? "\x0B" ROW_INDENT "\x0C" : "\x0A" ROW_INDENT "\x0C");
    at = text_add(at, name);
    return text_add(at, "\x0D");
}

// What the preview beside a page shows for each row of its list (mp3-patches/shop_preview.c).
static void shop_shows(s16 list, s32 page) {
    s32 items[SHOP_PREVIEW_ROWS] = { 0 }; // none on the line to the other page
    s32 i, item;

    for (i = 0; i < SHOP_ROWS; i++) {
        item = (page & 1) * SHOP_ROWS + i;
        items[i] = page == SHOP_BANKS ? (i < ARRAY_COUNT(specials) ? SHOP_PREVIEW_BANK(i) : 0)
            : page < SHOP_COLOURS ? SHOP_PREVIEW_COSTUME(item) : SHOP_PREVIEW_COLOUR(shop_chr, item);
    }
    shop_preview_rows(list, items, SHOP_PREVIEW_ROWS);
}

// What the special bank the glove is on does, in windows of its own under their list. The list keeps the page's process
// until A or B, so another one follows the glove. The words stay as they are while the list asks whether to buy.
static s16 does_windows[DOES_LINES];
static s16 does_list;
static s32 does_held, does_closing;
static s32 does_up; // its process runs

static void does_run(void) {
    s32 shown = -1;
    s32 i, row;

    while (!does_closing) {
        row = does_held ? -1 : shop_list_row(does_list);
        if (row >= 0 && row < ARRAY_COUNT(specials) && row != shown) {
            shown = row;
            for (i = 0; i < DOES_LINES; i++) {
                func_8005B43C_main(does_windows[i], (s32)(u32)specials[row].does[i], -1, -1);
            }
        }
        HuPrcVSleep();
    }
    does_up = FALSE;
    HuPrcExit();
}

static void does_open(s16 list, s16 x, s16 y) {
    s32 i;

    for (i = 0; i < DOES_LINES; i++) {
        does_windows[i] = text_window((s32)(u32)"\x0B", x, y + DOES_TOP + i * DOES_H, TEXT_W, TEXT_H);
    }
    does_list = list;
    does_held = does_up = TRUE;
    does_closing = FALSE;
    HuPrcCreate(does_run, 0x1000, 0x3000, 0);
}

static void does_close(void) {
    does_closing = TRUE;
    while (does_up) {
        HuPrcVSleep();
    }
    windows_end(does_windows, DOES_LINES);
}

// The special banks' pictures, one a row, while their list is up.
static s16 icon_sprites[ARRAY_COUNT(specials)], icon_slots[ARRAY_COUNT(specials)];

static void icons_open(s16 x, s16 y) {
    s32 i;

    for (i = 0; i < ARRAY_COUNT(specials); i++) {
        const u32 size = combined_bank_icon(i, NULL, ICON_SIZE * ICON_DETAIL);
        void* data = size != 0 ? HuMemMemoryAllocTemp(size) : NULL;

        icon_slots[i] = -1;
        if (data == NULL) {
            continue;
        }
        combined_bank_icon(i, data, ICON_SIZE * ICON_DETAIL);
        icon_sprites[i] = func_80055810_main(data);
        HuMemMemoryFreeTemp(data);
        icon_slots[i] = InitEspriteSlot(icon_sprites[i], 0, 1);
        func_8000BBD4_main(icon_slots[i], x + ICON_X, y + ICON_Y + i * SHOP_H);
        func_8000BCC8_main(icon_slots[i], 0x8000);
        func_8000BE5C_main(icon_slots[i], 1.0f / ICON_DETAIL, 1.0f / ICON_DETAIL);
        func_8000BDDC_main(icon_slots[i], 1);
        func_8000BB94_main(icon_slots[i]);
    }
}

static void icons_show(s32 shown) {
    s32 i;

    for (i = 0; i < ARRAY_COUNT(specials); i++) {
        if (icon_slots[i] >= 0) {
            if (shown) {
                func_8000BB54_main(icon_slots[i]);
            } else {
                func_8000BB94_main(icon_slots[i]);
            }
        }
    }
}

static void icons_close(void) {
    s32 i;

    for (i = 0; i < ARRAY_COUNT(specials); i++) {
        if (icon_slots[i] >= 0) {
            func_8000C184_main(icon_slots[i]);
            HuSprKill(icon_sprites[i]);
        }
    }
}

// From `page`, a first one, until B there.
static void shop_page(s32 page, s16 x, s16 y) {
    static const char* const titles[] = { "\x0B\x05" "Costumes\x08", "\x0B\x05" "Board Outfits\x08",
        colours_title, colours_title, "\x0B\x05" "Special Banks\x08" };
    static const char* const rows[] = {
        "\x0B" ROW("Cowboy") "\x0A" ROW("Pirate") "\x0A" ROW("Wizard") "\x0A" ROW("Space") "\x0A" ROW("Explorer") "\x0A"
            ROW("Board Outfits\x85\x85\x85"),
        "\x0B" ROW("Birthday Cake") "\x0A" ROW("Battle Canyon") "\x0A" ROW("Bowser Land") "\x0A" ROW("Chilly Waters") "\x0A"
            ROW("Creepy Cavern"),
        colours_rows, // a character's, Yoshi's with a line to his others
        "\x0B" ROW("Brown") "\x0A" ROW("Orange") "\x0A" ROW("Purple") "\x0A" ROW("Black") "\x0A" ROW("White"),
        "\x0B" ICON_ROW("Lucky Box") "\x0A" ICON_ROW("Casino Box") "\x0A" ICON_ROW("Player Bank") "\x0A"
            ICON_ROW("Winner Bank"),
    };
    const s32 banks = page == SHOP_BANKS;
    const s32 colours = page == SHOP_COLOURS;
    const s32 count = banks ? ARRAY_COUNT(specials) : SHOP_ROWS; // on each of its pages
    s16 lines[4];
    s16 values[1 + SHOP_ROWS];
    s16 list;
    s32 row = 0;
    s32 i, state, coins, bought, item, price;
    char* at;

    if (colours) {
        at = text_add(colours_title, "\x0B\x05");
        at = text_add(at, character_names[shop_chr]);
        text_add(at, "\\s Colors\x08");
        at = colours_rows;
        for (i = 0; i < SHOP_ROWS; i++) {
            at = row_add(at, colour_names[shop_chr][i]);
        }
        if (shop_chr == YOSHI) {
            row_add(at, "More Colors\x85\x85\x85");
        }
    }
    lines[0] = text_window((s32)(u32)titles[page], x, y, TEXT_W, TEXT_H);
    lines[1] = text_window((s32)(u32)"\x0B" "Coins in the bank", x, y + 17, TEXT_W, TEXT_H);
    lines[2] = text_window(MSG_BACK, x, y + BACK_TOP, TEXT_W, TEXT_H);
    list = lines[3] = text_window((s32)(u32)"\x0B", x, y + SHOP_TOP, TEXT_W, SHOP_LIST_H);
    if (banks) {
        does_open(list, x, y);
        icons_open(x, y);
    }
    while (1) {
        state = banks ? combined_bank_specials() : colours ? combined_bank_colours(shop_chr) : combined_bank_costumes();
        coins = combined_bank_coins();
        sprintf(line_text[0], "\x0B%d", (int)coins);
        values[0] = value_window(line_text[0], x, y + 17);
        for (i = 0; i < count; i++) {
            item = (page & 1) * SHOP_ROWS + i;
            if (state >> item & 1) {
                sprintf(line_text[1 + i], state >> 20 == item + 1 ? "\x0B\x07On\x08" : "\x0B\x06" "Bought\x08");
            } else if (state >> (10 + item) & 1) {
                sprintf(line_text[1 + i], "\x0B" "Not yet");
            } else {
                sprintf(line_text[1 + i], "\x0B%d", shop_price(page, item));
            }
            values[1 + i] = value_window(line_text[1 + i], x, y + SHOP_TOP + i * SHOP_H);
        }
        func_8005B43C_main(list, (s32)(u32)rows[page], -1, -1);
        while (func_8005E0C0_main(list) != 0) {
            HuPrcVSleep();
        }
        if (banks) {
            icons_show(TRUE);
        }
        shop_shows(list, page);
        does_held = FALSE;
        i = func_8005E1D8_main(list, row, 0);
        does_held = TRUE;
        shop_preview_hold(TRUE);
        if (i < 0 && (page & 1) == 0) {
            break;
        }
        if (i < 0 || i >= count) { // the other page, B's from the second
            page ^= 1;
            row = (page & 1) == 0 ? SHOP_ROWS : 0;
            func_8005B43C_main(lines[0], (s32)(u32)titles[page], -1, -1);
            windows_end(values, 1 + count);
            continue;
        }
        row = i;
        item = (page & 1) * SHOP_ROWS + row;
        price = shop_price(page, item);
        bought = state >> item & 1;
        if (!bought) {
            windows_end(values + 1, count);
            if (banks) {
                icons_show(FALSE);
            }
        }
        if ((bought || shop_ask(list, page, item, price, coins, state >> (10 + item) & 1)) &&
            (banks ? combined_bank_special(item, price)
                : colours ? combined_bank_colour(shop_chr, item, price) : combined_bank_costume(item, price)) &&
            !bought) {
            HuAudFXPlay(SOUND_BOUGHT);
        }
        windows_end(values, bought ? 1 + count : 1);
    }
    if (banks) {
        icons_close();
        does_close();
    }
    windows_end(values, 1 + count);
    windows_end(lines, ARRAY_COUNT(lines));
    HuPrcSleep(3);
}

// The characters whose colours it sells, in the character select's order (Daisy before Waluigi), on two pages of the same
// sheet, until B on the first.
static void colours_page(s16 x, s16 y) {
    static const s8 order[2][SHOP_ROWS] = { { 0, 1, 2, YOSHI, 4 }, { 5, 7, 6 } };
    static const s8 counts[2] = { SHOP_ROWS, CHARACTERS - SHOP_ROWS };
    s16 lines[4];
    s16 value;
    s32 items[SHOP_PREVIEW_ROWS];
    s32 page = 0;
    s32 row = 0;
    s32 i;
    char* at;

    while (1) {
        lines[0] = text_window((s32)(u32)"\x0B\x05" "Character Colors\x08", x, y, TEXT_W, TEXT_H);
        lines[1] = text_window((s32)(u32)"\x0B" "Coins in the bank", x, y + 17, TEXT_W, TEXT_H);
        lines[2] = text_window(MSG_BACK, x, y + BACK_TOP, TEXT_W, TEXT_H);
        lines[3] = text_window((s32)(u32)"\x0B", x, y + SHOP_TOP, TEXT_W, SHOP_LIST_H);
        sprintf(line_text[0], "\x0B%d", (int)combined_bank_coins());
        value = value_window(line_text[0], x, y + 17);
        while (1) {
            at = colours_rows;
            for (i = 0; i < counts[page]; i++) {
                at = row_add(at, character_names[order[page][i]]);
                items[i] = SHOP_PREVIEW_CHARACTER(order[page][i]);
            }
            if (page == 0) {
                row_add(at, "More Characters\x85\x85\x85");
            }
            func_8005B43C_main(lines[3], (s32)(u32)colours_rows, -1, -1);
            while (func_8005E0C0_main(lines[3]) != 0) {
                HuPrcVSleep();
            }
            shop_preview_rows(lines[3], items, counts[page]);
            i = func_8005E1D8_main(lines[3], row, 0);
            shop_preview_hold(TRUE);
            if ((i < 0 && page == 0) || (i >= 0 && i < counts[page])) {
                break;
            }
            page ^= 1; // the other page, B's from the second
            row = page == 0 ? SHOP_ROWS : 0;
        }
        windows_end(&value, 1);
        windows_end(lines, ARRAY_COUNT(lines));
        HuPrcSleep(3);
        if (i < 0) {
            return;
        }
        row = i;
        shop_chr = order[page][i];
        shop_page(SHOP_COLOURS, x, y);
    }
}

// Bank is the choice made at the green computer's question (below), so its sheet is the one to open.
static s32 bank_chosen;

RECOMP_PATCH void func_8010C3E4_option(s32 file, s16 x, s16 y) {
    static const s32 messages[BOARD_LINES] = { MSG_TITLE, 0, MSG_PLAYED, MSG_WON, MSG_TURN, MSG_BACK };
    s16 windows[BANK_WINDOWS]; // the page with the most
    s16 faces[CHARACTERS];
    s16 digits[CHARACTERS][2];
    s8 at_board[GAME_MP3 + 1];
    u8 counts[1 + CHARACTERS];
    s16 sheet, sprite, face_sprite, digit_sprite, flash;
    s32 i, j, page, game, boards, name, pressed, wins, lines;

    castle_game_count = 0;
    page_title = -1;
    for (game = GAME_MP1; game < GAME_MP3 && !bank_chosen; game++) {
        at_board[game] = 0;
        if (combined_board_slot(game, 0, board_text) >= 0) {
            castle_games[castle_game_count++] = game;
        }
    }
    at_board[GAME_MP3] = 0;
    page = 0;
    castle_games[castle_game_count++] = bank_chosen ? PAGE_BANK : GAME_MP3; // the bank's is alone, with no tabs

    HuPrcSleep(3);
    sheet = sheet_make(file, bank_chosen, x, y, &sprite);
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
        if (game == PAGE_BANK) {
            lines = bank_page(windows, flash, x, y);
        } else {
            lines = BOARD_LINES;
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
        }
        do {
            HuPrcVSleep();
            pressed = (PRESSED & (BUTTON_B | (castle_game_count > 1 ? BUTTON_L | BUTTON_Z | BUTTON_R : 0))) |
                      (game == PAGE_BANK ? PRESSED & bank_buttons()
                                         : (PRESSED | func_801130E8_option(0)) & (BUTTON_LEFT | BUTTON_RIGHT));
        } while (pressed == 0);
        if (!(pressed & BUTTON_B)) {
            if (game == PAGE_BANK) {
                HuAudFXPlay(SOUND_YES);
                castle_tabs_end();
            } else if (pressed & (BUTTON_L | BUTTON_Z | BUTTON_R)) {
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
        windows_end(windows, lines);
        HuPrcSleep(3);
        if (pressed & BUTTON_B) {
            break;
        }
        if (game == PAGE_BANK) {
            if (pressed & BUTTON_START) {
                shop_preview_open(TRUE);
                shop_page(SHOP_BANKS, x, y);
                shop_preview_close();
            } else {
                sheet_slide(sheet, x, x - PREVIEW_ROOM, y);
                shop_preview_open(FALSE);
                if (pressed & BUTTON_Z) {
                    colours_page(x - PREVIEW_ROOM, y);
                } else {
                    shop_page(SHOP_COSTUMES, x - PREVIEW_ROOM, y);
                }
                shop_preview_close();
                sheet_slide(sheet, x - PREVIEW_ROOM, x, y);
            }
            castle_tabs(page, y + TABS_Y);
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
void func_80111DAC_option(s32);
s32 func_80111D58_option(s32, s32, s32);
void* func_800364DC_main(void*); // a message's text by its number, to be freed
void func_800365E8_main(void*);
void func_80054904_main(s16, s16, s16, s16);

static s32 maps_open;

// ---- The question's third choice, Bank, under the Duel Map: a line in MP3's own words' layout. MP3's box holds the
// question and two choices, so it is a line taller while the question is up, its lower edge where it was.
#define CHOICE_BANK 2
#define CASTLE_WINDOW(window) (*(const s16*)(0x80115A78 + (window) * 12)) // the castle's windows, by its own numbers
#define BOX_H 0x34    // MP3's box (func_80060880_main's kind 0x14)
#define BOX_LINE 0x10 // and what a line more takes

static char maps_text[0x100];

static void box_lines(s16 id, s32 more) {
    TextWindow* win = &D_800CC69C_main[id];
    s16* h = (s16*)((u8*)win + 0x42);
    s32 to = BOX_H + (more ? BOX_LINE : 0);
    s32 by = to - *h;
    s32 above = more ? 2 : 0;
    s32 i;

    if (by == 0) {
        return;
    }
    *h = to;
    // 0x46 stays: the rows of the text's bitmaps, made with the window, 0x10 more than MP3's box and enough for the line.
    // How many of them are drawn is each bitmap's own (func_8005DAA4_main makes the three, as high as the box).
    if (*(u32*)((u8*)win + 0xE0) != 0) {
        u8* bitmaps = **(u8***)((u8*)HuSprGet(win->unk_6C, 1) + 0x84);

        for (i = 0; i < 3; i++) {
            *(s16*)(bitmaps + i * 0xC + 6) = to;
        }
    }
    *(s16*)((u8*)win + 0x52) += by; // the text's room
    *(s16*)((u8*)win + 0x5A) += by;
    func_8005BA90_main(id, win->unk3C, win->unk3E - by);
    // The box is a picture, drawn about its middle; taller, 2 of it above the window, its border being thicker too.
    HuSprScaleSet(win->unk_6C, win->unk274, 1.0f, (f32)(to + above) / BOX_H);
    func_80054904_main(win->unk_6C, win->unk274, 0, (to - above - BOX_H) / 2);
}

// MP3's question with the line for Bank, indented as the line above it.
static void maps_text_make(void) {
    char* text = func_800364DC_main((void*)MSG_WHICH_MAP);
    s32 line = 0;
    s32 i, at;

    for (i = 0; text[i] != 0 && i < (s32)sizeof(maps_text) - 0x40; i++) {
        maps_text[i] = text[i];
        if (text[i] == 0x0A) {
            line = i;
        }
    }
    func_800365E8_main(text);
    at = i;
    for (i = line; i < at && maps_text[i] != 0x0C && at < (s32)sizeof(maps_text) - 8; i++) {
        maps_text[at++] = maps_text[i];
    }
    text_add(&maps_text[at], "\x0C" "Bank\x0D");
}

// A window's words in the castle.
RECOMP_PATCH s32 func_80113408_option(s32 window, s32 message) {
    s32 result = func_80111C50_option(window, message);
    s16 id = CASTLE_WINDOW(window);

    maps_open = message == MSG_WHICH_MAP;
    if (maps_open) {
        bank_chosen = FALSE;
        if (combined_bank_coins() >= 0) {
            maps_text_make();
            func_8005B43C_main(id, (s32)(u32)maps_text, -1, -1);
            box_lines(id, TRUE);
        }
    } else if (window == 0 && maps_text[0] != 0) {
        maps_text[0] = 0;
        box_lines(id, FALSE);
    }
    return result;
}

// The choice made in a window. Bank's sheet opens as the Battle Royal Map's does, the camera at the computer.
RECOMP_PATCH s32 func_8011345C_option(s32 window) {
    s32 choice;

    func_80111DAC_option(window);
    choice = func_80111D58_option(window, 0, 0);
    if (maps_open && choice == CHOICE_BANK) {
        bank_chosen = TRUE;
        return 0;
    }
    return choice;
}

RECOMP_PATCH s32 _CheckFlag(s32 flag) {
    if (flag == FLAG_BACKTRACK && maps_open) {
        return 1;
    }
    return SAVE_FLAGS[flag / 8] & (1 << (flag % 8));
}
