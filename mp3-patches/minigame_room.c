// The combined program's: MP3's Mini-Game Room (its mgmode overlay, 0x69) with MP2's and MP1's minigames on its
// shelves. A shelf's books are pages: the first MP3's own, as MP3 fills it, then the shelf's kind's MP2 minigames, then
// MP1's, as many to a page as the shelf has books, L and R turning them and a window over the shelf naming the page's
// game. A guest's book is filled once that minigame has come up in a party (src/combined.cpp keeps which have), as
// MP3's own open, and played as MP3 plays its own from the room: the same teams screen and question, MP3's first
// minigame of the kind standing in for it as the minigame_index, and src/combined.cpp playing the guest's when MP3
// leaves for the stand-in, then back to the room. Its window shows its picture and its rules as MP3's own books do
// (src/room_books.cpp has both). The shelf's hover count (func_80108CF4) counts the guests' too.
//
// func_801090C4_mgmode is lib/marioparty3's (asm/nonmatchings/overlays/mgmode/46CC10), written out in C, as MP3
// builds it but for the pages. The room's other functions read its book list (D_8011B6B0) too, so a guest page is in
// the list only while the shelf is picked from; leaving the shelf puts MP3's page back, its books' colours as well.

#include "patches.h"
#include "game/hmfman.h"
#include "game/gamework_data.h"
#include "game/sprite.h"

// roulette.c's MP2 and MP1 minigames of a roulette kind (enums.h's MINIGAME_*), each by its game's ID and name.
typedef struct GuestMinigame {
    s8 id;
    const char* name;
    u8 easy;
} GuestMinigame;
const GuestMinigame* mp2_pool(s32 kind, s32* count);
const GuestMinigame* mp1_pool(s32 kind, s32* count);

// The natives (src/combined.cpp): whether a guest's minigame has come up in a party (1), not yet (0) or the game is
// not there to play it (-1); the guest's minigame picked, to play when MP3 leaves for the stand-in; and its record
// (its own game's, kept by src/combined.cpp), as its game's records screen writes it, 0 for one that keeps none. And
// src/room_books.cpp's: its picture, as MP3's previews (dst 0: whether there is one), and its rules, up to four lines
// after a name, beside a picture or across the window.
s32 combined_room_unlocked(s32 game, s32 id);
void combined_room_play(s32 game, s32 id);
s32 combined_room_record(s32 game, s32 id, char* text);
s32 combined_room_picture(s32 game, s32 id, void* dst);
void combined_room_rules(s32 game, s32 id, s32 beside, char* text);
__asm__(".globl combined_room_unlocked\n combined_room_unlocked = 0x8F000F80\n"
        ".globl combined_room_play\n combined_room_play = 0x8F000F84\n"
        ".globl combined_room_record\n combined_room_record = 0x8F000F8C\n"
        ".globl combined_room_picture\n combined_room_picture = 0x8F000FAC\n"
        ".globl combined_room_rules\n combined_room_rules = 0x8F000FB0\n");

#define GAME_MP1 1
#define GAME_MP2 2

// mp3-patches/logo_title.c's: a game's logo in front of the window, and away.
s32 logo_title_show(s32 game, s32 x, s32 y, s32 max_w, s32 max_h);
void logo_title_hide(void);
// Its page tabs, which name the pages' games in place of the window when they can be drawn.
s32 logo_tabs_show(s32 left, s32 game, s32 right, s32 pages, s32 page, s32 y);
void logo_tabs_hide(void);
// The page's window, over the shelf's bottom edge, clear of its books, and its game's logo at its left.
#define PAGE_X 0x48
#define PAGE_Y 0xC0 // where MP3 draws it: it moves a window up to end inside the screen's safe area
#define PAGE_W 0xB0
#define PAGE_H 0x20
#define PAGE_LOGO_W 0x3C
#define PAGE_LOGO_H 0x1A
#define TABS_Y (PAGE_Y + PAGE_H / 2) // the tabs' middle, where the window's is

void func_8000BC48_main(u16, s32);
void func_8000BE5C_main(u16, f32, f32);
s16 func_8002C834_main(HmfData*, char*);

s32 func_80116B20_mgmode(void);
void func_80116C18_mgmode(s32);
void func_80116D4C_mgmode(void);
void func_801181F4_mgmode(s16);
void func_8011822C_mgmode(s16*);
void func_8011829C_mgmode(s16);
void func_801182A8_mgmode(s16);
void func_801182B4_mgmode(s16);
void func_801182C0_mgmode(s16);
s16 func_801182DC_mgmode(s16, s8);
void func_80118D0C_mgmode(void);
void func_80109C10_mgmode(s16, s16);
void func_80109DBC_mgmode(s16, s16);
s16 func_8010A148_mgmode(s32);
void func_8010A5F0_mgmode(s16);

extern s32 D_801191E4_mgmode[7];          // each shelf's kind: the minigame table's type, 7 the specials
extern u8 D_8011B6B0_mgmode[8][25];       // each kind's books: MP3's index (0-based), 0xFF locked
extern s16 D_8011B940_mgmode[8];          // each kind's book count
extern s16 D_8011B928_mgmode[8];          // and how many are open
extern char* D_801192D8_mgmode[7];        // each shelf's object in the room's model
extern u8 D_801192F4_mgmode[7];           // each shelf's books' colour
extern f32 D_8011AA80_mgmode[7][25][3];   // each book's place
extern s16 D_8011AA18_mgmode[26][2];      // the picked shelf's books on the screen, -1 after
extern u16 D_80119200_mgmode[];           // each minigame's blurb
extern u32 D_80119190_mgmode[];           // each shelf's hover text, for none, some or all open
extern s16 D_8011B808_mgmode;             // the pad
extern s16 D_8011B8B4_mgmode;             // the room's model 4 before it
extern s16 D_8011B8B6_mgmode[8];          // each shelf's book pulled out
extern u8 D_8011B630_mgmode[];            // the glove's books marked locked
extern s16 D_8011B6A0_mgmode;             // the hover window
extern char D_8011A708_mgmode[];          // its number
extern s8 D_80118EB1_mgmode;
extern s16 D_80118EB4_mgmode;
extern s16 D_8011B950_mgmode;
extern s16 D_8011B95A_mgmode;
extern u8 D_800D2120_main[];              // + 4: each shelf's book last picked
extern s16 D_800D1FDC_main[];
extern u8 D_800D1FF0_main;                 // the model's vertex buffers
extern u8 D_800D20AC_main[];              // + 4: the shelf a minigame was picked from

#define BUTTON_A 0x8000
#define BUTTON_B 0x4000
#define BUTTON_L 0x0020
#define BUTTON_R 0x0010
#define KIND_SPECIAL 7
#define BOOKS 25
#define PAGES 12
#define MP3_MINIGAMES 0x48
#define EMPTY 0xFF
#define GUEST 0x80
#define COLOUR_EMPTY 0xE00
#define INDENT "\x1A\x1A\x1A\x1A\x1A\x1A\x1A\x1A\x1A\x1A"

// The minigame table's types as roulette.c's kinds (enums.h's MINIGAME_TYPE).
static const s8 roulette_kind[8] = { MINIGAME_4P, MINIGAME_2V2, MINIGAME_1V3, MINIGAME_BATTLE,
                                     MINIGAME_1V1, MINIGAME_ITEM, -1, -1 };

// The page each shelf was left on, for its next pick.
static u8 shelf_page[7];

// The picked shelf's pages: each one's game (0 MP3's), its first minigame in the game's pool, and its number among
// the game's pages and theirs.
typedef struct Page {
    s8 game;
    s8 nth;
    s8 of;
    u8 first;
} Page;
static Page pages[PAGES];
static s32 page_count;
static u8 mp3_books[BOOKS];          // the shelf's MP3 page, as MP3 filled it
static u8 shown[BOOKS];              // and the page in the list, each book filled (1) or not
static const GuestMinigame* page_pool;
static s32 page_pool_count;
static char book_text[512] __attribute__((aligned(8)));
static char page_text[64] __attribute__((aligned(8)));

static const GuestMinigame* guest_pool(s32 game, s32 kind, s32* count) {
    *count = 0;
    if (roulette_kind[kind & 7] < 0) {
        return NULL;
    }
    return game == GAME_MP1 ? mp1_pool(roulette_kind[kind], count) : mp2_pool(roulette_kind[kind], count);
}

static char* text_add(char* at, const char* text) {
    while (*text != 0) {
        *at++ = *text++;
    }
    *at = 0;
    return at;
}

static char* number_add(char* at, s32 n) {
    char digits[8];
    s32 i = 0;
    do {
        digits[i++] = '0' + n % 10;
        n /= 10;
    } while (n > 0);
    while (i > 0) {
        *at++ = digits[--i];
    }
    *at = 0;
    return at;
}

// The shelf's books in the room's model, each a face of the shelf's object, in the order MP3 numbers them: by where
// each is across (func_801076B0's sort).
static s32 shelf_faces(s32 shelf, u8** faces) {
    HmfData* hmf = HmfModelData[(&D_8011B8B4_mgmode)[-4]].hmf;
    s16 object = func_8002C834_main(hmf, D_801192D8_mgmode[shelf]);
    u8* o = *(u8**)((u8*)hmf + 0x60) + object * 0x68;
    u8* face = *(u8**)((u8*)hmf + 0xB0) + *(s16*)(o + 0x2C) * 0x18;
    u8* positions = *(u8**)((u8*)hmf + 0x40);
    s32 count = *(s16*)(o + 0x2E);
    f32 across[BOOKS];
    s32 i;
    s32 j;
    s32 k;

    if (count > BOOKS) {
        count = BOOKS;
    }
    for (i = 0; i < count; i++, face += 0x18) {
        f32 x = 0.0f;
        for (k = 0; k < face[0]; k++) {
            x += *(s16*)(positions + *(u16*)(face + 4 + k * 2) * 0x10);
        }
        across[i] = x / face[0];
        faces[i] = face;
    }
    for (j = count - 1; j >= 0; j--) {
        for (k = 0; k < j; k++) {
            if (across[k + 1] < across[k]) {
                f32 x = across[k];
                u8* f = faces[k];
                across[k] = across[k + 1];
                across[k + 1] = x;
                faces[k] = faces[k + 1];
                faces[k + 1] = f;
            }
        }
    }
    return count;
}

// A book filled or empty, as func_801076B0 colours them: by the texture's column, moved in each of the face's
// vertices' texture coordinates.
static void books_colour(s32 shelf, s32 count) {
    HmfData* hmf = HmfModelData[(&D_8011B8B4_mgmode)[-4]].hmf;
    s32 kind = D_801191E4_mgmode[shelf];
    s16 filled = D_801192F4_mgmode[shelf] << 9;
    u8* faces[BOOKS];
    s32 n = shelf_faces(shelf, faces);
    s32 i;
    s32 b;
    s32 k;

    if (n > count) {
        n = count;
    }
    for (i = 0; i < n; i++) {
        s32 now = D_8011B6B0_mgmode[kind][i] != EMPTY;
        s16 move;
        if (now == shown[i]) {
            continue;
        }
        move = now ? filled - COLOUR_EMPTY : COLOUR_EMPTY - filled;
        for (b = 0; b < D_800D1FF0_main; b++) {
            u8* vertices = *(u8**)((u8*)hmf + 0x44 + b * 4);
            for (k = 0; k < faces[i][0]; k++) {
                *(s16*)(vertices + *(u16*)(faces[i] + 4 + k * 2) * 0x10 + 8) += move;
            }
        }
        shown[i] = now;
    }
}

// The shelf's pages: MP3's, then MP2's minigames of the kind and MP1's, as many to a page as the shelf has books.
static void pages_make(s32 kind, s32 count) {
    static const s8 games[2] = { GAME_MP2, GAME_MP1 };
    s32 g;

    pages[0].game = 0;
    pages[0].nth = 1;
    pages[0].of = 1;
    pages[0].first = 0;
    page_count = 1;
    for (g = 0; g < 2; g++) {
        s32 n;
        const GuestMinigame* pool = guest_pool(games[g], kind, &n);
        s32 of = (n + count - 1) / count;
        s32 p;
        if (pool == NULL || n == 0 || combined_room_unlocked(games[g], pool[0].id) < 0) {
            continue;
        }
        for (p = 0; p < of && page_count < PAGES; p++) {
            pages[page_count].game = games[g];
            pages[page_count].nth = p + 1;
            pages[page_count].of = of;
            pages[page_count].first = p * count;
            page_count++;
        }
    }
}

// A page into the shelf's list: MP3's own, or GUEST + the book for a guest's open one and EMPTY for one not yet or
// none, the books coloured to match and the glove's locked marks.
static void page_set(s32 shelf, s32 page, s32 count) {
    s32 kind = D_801191E4_mgmode[shelf];
    s32 i;

    page_pool = NULL;
    page_pool_count = 0;
    if (pages[page].game != 0) {
        page_pool = guest_pool(pages[page].game, kind, &page_pool_count);
    }
    for (i = 0; i < count; i++) {
        u8 book = mp3_books[i];
        if (pages[page].game != 0) {
            s32 at = pages[page].first + i;
            book = at < page_pool_count && combined_room_unlocked(pages[page].game, page_pool[at].id) > 0
                       ? GUEST + i
                       : EMPTY;
        }
        D_8011B6B0_mgmode[kind][i] = book;
        D_8011B630_mgmode[i] = book == EMPTY || (pages[page].game == 0 && book >= MP3_MINIGAMES);
    }
    books_colour(shelf, count);
}

static const GuestMinigame* page_book(s32 page, s32 book) {
    s32 at = pages[page].first + book;
    return pages[page].game != 0 && at < page_pool_count ? &page_pool[at] : NULL;
}

// A page's game, as the logos number them (1 MP1, 2 MP2, 3 MP3).
static s32 page_logo(s32 page) {
    return pages[page].game == GAME_MP2 ? 2 : pages[page].game == GAME_MP1 ? 1 : 3;
}

// The pages' tabs: the page's game's lit in the middle with a dot for each of the game's pages, the page before at its
// left and the page after at its right (with two pages, the other where it is in their order); 0 if they can't be
// drawn.
static s32 page_tabs(s32 page) {
    s32 left = 0;
    s32 right = 0;

    if (page_count > 2) {
        left = page_logo((page + page_count - 1) % page_count);
        right = page_logo((page + 1) % page_count);
    } else if (page > 0) {
        left = page_logo(0);
    } else {
        right = page_logo(1);
    }
    return logo_tabs_show(left, page_logo(page), right, pages[page].of, pages[page].nth - 1, TABS_Y);
}

// The page's window: its game (its logo at the left, or its name in text if its logo can't be read), which of the
// game's pages, and L and R for the others.
static void page_window_text(s16 window, s32 page) {
    s32 game = page_logo(page);
    char* at;
    if (logo_title_show(game, PAGE_X + 6 + PAGE_LOGO_W / 2, PAGE_Y + PAGE_H / 2, PAGE_LOGO_W, PAGE_LOGO_H) > 0) {
        at = text_add(page_text, "\x0B                  ");
    } else {
        at = text_add(page_text, "\x0BMario Party ");
        at = number_add(at, game);
    }
    if (pages[page].of > 1) {
        at = text_add(at, "  ");
        at = number_add(at, pages[page].nth);
        at = text_add(at, " of ");
        at = number_add(at, pages[page].of);
    }
    text_add(at, "     L  R");
    func_8005B43C_main(window, (s32)(u32)page_text, -1, -1);
}

// The room's preview, as func_80116C18_mgmode sets it: the picture's sprite, and three buffers of 128x96 RGBA16 it goes
// round, each new picture into the next so the one on the screen stays whole.
#define PREVIEW_SPRITE (*(s16*)0x8011B650)
#define PREVIEW_NEXT (*(s16*)0x8011B652)
#define PREVIEW_BUFFERS ((void**)0x8011B654)
#define SPRITE_MEMBER(sprite) (*(s16*)(*(u8**)0x800CD1DC + (sprite) * 0x24 + 4))

// A guest's minigame's picture in the preview's place, as MP3 shows its own there; 0 with none.
static s32 guest_picture(s32 game, s32 id) {
    void* buffer = PREVIEW_BUFFERS[PREVIEW_NEXT];
    if (buffer == NULL || !combined_room_picture(game, id, buffer)) {
        return 0;
    }
    **(void***)*(void**)((u8*)HuSprGet(SPRITE_MEMBER(PREVIEW_SPRITE), 0) + 0x84) = buffer;
    PREVIEW_NEXT = (PREVIEW_NEXT + 1) % 3;
    return 1;
}

// The book the glove is on, in the shelf's window: MP3's as MP3 shows it, and a guest's the same, its picture with its
// name and rules beside it, or the name and rules alone across the window where it has no picture yet.
static void book_show(s32 shelf, s32 page, s32 book, s16 window, u16 picture, u16 marker, s32 first) {
    s32 kind = D_801191E4_mgmode[shelf];
    u8 index = D_8011B6B0_mgmode[kind][book];
    const GuestMinigame* guest = page_book(page, book);

    if (index != EMPTY && (index < MP3_MINIGAMES || guest != NULL)) {
        func_80109C10_mgmode(shelf, book);
    }
    if (guest != NULL && index != EMPTY) {
        // The name green and set off, past the picture by ten of its wide indents, as MP3's books' are; its record on the
        // same line if it keeps one, as the rules take the four below.
        char record[32];
        s32 beside = guest_picture(pages[page].game, guest->id);
        char* at = text_add(book_text, beside ? "\x0B" INDENT "\x05\x0F" : "\x0B\x05\x0F");
        at = text_add(at, guest->name[0] == 0x0B ? guest->name + 1 : guest->name);
        at = text_add(at, "\x16\x19");
        if (combined_room_record(pages[page].game, guest->id, record)) {
            at = text_add(at, "  ");
            at = text_add(at, record);
        }
        combined_room_rules(pages[page].game, guest->id, beside, at);
        if (beside) {
            func_8000BB54_main(picture);
        } else {
            func_8000BB94_main(picture);
        }
        // MP3's "EASY SET" along its picture's bottom edge, as its own books of the easy set have it.
        if (beside && guest->easy) {
            func_8000BB54_main(marker);
        } else {
            func_8000BB94_main(marker);
        }
        func_8005B6BC_main(window, (u32)guest->name, 0);
        func_8005B43C_main(window, (s32)(u32)book_text, -1, -1);
        return;
    }
    if (pages[page].game != 0) {
        // A guest's not yet open, or a gap at the end of its last page. MP3's message 0x4401 is not one for this,
        // and MP3 has ? and . at 0xC3 and 0x85: their ASCII codes crash its text.
        text_add(book_text, guest != NULL ? "\x0B\x05\xC3\xC3\xC3\x08\x0A" "Not played yet\x85 It opens\x0A"
                                            "once it comes up in a\x0A" "party\x85"
                                          : "\x0B ");
        func_8000BB94_main(picture);
        func_8000BB94_main(marker);
        func_8005B43C_main(window, (s32)(u32)book_text, -1, -1);
        return;
    }
    if (index != EMPTY && index < MP3_MINIGAMES) {
        u16 info = *(u16*)((u8*)&D_800A6D44_main[index] + 2);
        func_8000BB54_main(picture);
        if (info & 0x8000) {
            func_8000BB54_main(marker);
        } else {
            func_8000BB94_main(marker);
        }
        func_80116C18_mgmode(info & 0x7FF);
        func_8005B6BC_main(window, index + 0x4700, 0);
        func_8005B43C_main(window, D_80119200_mgmode[index], -1, -1);
        return;
    }
    func_8000BB94_main(picture);
    func_8000BB94_main(marker);
    if (first) {
        func_8005B6BC_main(window, index + 0x4700, 0);
        func_8005B43C_main(window, D_80119200_mgmode[index], -1, -1);
    } else {
        func_8005B43C_main(window, 0x4401, -1, -1);
    }
}

static void shelves_lower(void) {
    s32 i;
    for (i = 0; i < 8; i++) {
        func_8001C258_main(D_8011B8B6_mgmode[i], 4, 4);
    }
}

// MP3's first minigame of a type, to stand in for a guest's of it.
static s32 stand_in(s32 type) {
    s32 i;
    for (i = 0; i < 0x46; i++) {
        if (D_800A6D44_main[i].minigameType == type) {
            return i;
        }
    }
    return 0;
}

RECOMP_PATCH void func_801090C4_mgmode(u16 shelf) {
    s32 kind = D_801191E4_mgmode[(s16)shelf];
    s16 count = D_8011B940_mgmode[kind];
    s16 window;
    s16 marker_slot;
    s16 page_window = -1; // the window naming the page, when its tabs can't be drawn
    s32 tabs = 0;         // the tabs name it
    u16 picture;
    u16 marker;
    s32 page;
    s8 book;
    s32 i;

    for (i = 0; i < count; i++) {
        Vec at;
        Vec2f on;
        at.x = D_8011AA80_mgmode[(s16)shelf][i][0];
        at.y = D_8011AA80_mgmode[(s16)shelf][i][1];
        at.z = D_8011AA80_mgmode[(s16)shelf][i][2];
        Hu3DCam3DToScreen(0, &at, &on);
        D_8011AA18_mgmode[i][0] = (s16)on.x;
        D_8011AA18_mgmode[i][1] = (s16)on.y;
    }
    D_8011AA18_mgmode[i][0] = -1;
    D_8011AA18_mgmode[i][1] = -1;

    window = func_80061188_main(-1, 0x18, 0x10, 0x110, 0x50, 0);
    func_8005FE54_main(window, 1 << D_8011B808_mgmode);
    picture = func_80116B20_mgmode();
    func_8000BC48_main(picture, 8);
    func_8000BBD4_main(picture, 0x4C, 0x38);
    func_8000BE5C_main(picture, 0.75f, 0.75f);
    marker_slot = func_8000B838_main(0x120013);
    marker = InitEspriteSlot(marker_slot, 0, 1);
    func_8000BCC8_main(marker, 1);
    func_8000BB94_main(marker);
    func_8000BBD4_main(marker, 0x4C, 0x54);
    func_8011822C_mgmode(&D_8011AA18_mgmode[0][0]);

    // The shelf's pages, the one it was left on, and its books as MP3 marks them.
    for (i = 0; i < count && i < BOOKS; i++) {
        mp3_books[i] = D_8011B6B0_mgmode[kind][i];
        shown[i] = mp3_books[i] != EMPTY;
    }
    pages_make(kind, count);
    page = shelf_page[(s16)shelf] < page_count ? shelf_page[(s16)shelf] : 0;
    if (page != 0) {
        page_set(shelf, page, count);
    }
    book = (s8)D_800D2120_main[4 + (s16)shelf];
    for (i = 0; i < count; i++) {
        u8 index = D_8011B6B0_mgmode[kind][i];
        if (index == EMPTY || (page == 0 && index >= MP3_MINIGAMES)) {
            func_801182C0_mgmode(i);
        } else if (book == -1) {
            D_800D2120_main[4 + (s16)shelf] = i;
            book = i;
        }
    }
    if (book < 0 || book >= count) {
        book = 0;
    }
    func_801181F4_mgmode(book);
    func_801182B4_mgmode(1);
    func_8011829C_mgmode(3);
    book_show(shelf, page, book, window, picture, marker, 1);
    func_80061388_main(window);
    tabs = page_count > 1 && page_tabs(page);
    if (page_count > 1 && !tabs) {
        page_window = func_80061188_main(-1, PAGE_X, PAGE_Y, PAGE_W, PAGE_H, 0);
        page_window_text(page_window, page);
        func_80061388_main(page_window);
    }

    while (TRUE) {
        u16 pressed;
        s8 x;
        s8 y;

        HuPrcVSleep();
        func_80118D0C_mgmode();
        x = D_800CBB6E_main[D_8011B808_mgmode];
        y = D_800D20A1_main[D_8011B808_mgmode];
        pressed = D_800D5558_main[D_8011B808_mgmode];

        if (x >= 0x1F || x <= -0x1F || y >= 0x1F || y <= -0x1F) {
            s16 to = func_801182DC_mgmode(-x, y);
            if (to != -1) {
                HuAudFXPlay(1);
                func_801182A8_mgmode(to);
                book = to;
                D_800D2120_main[4 + (s16)shelf] = book;
                shelves_lower();
                book_show(shelf, page, book, window, picture, marker, 0);
                HuPrcSleep(3);
            }
            continue;
        }

        if ((pressed & (BUTTON_L | BUTTON_R)) && page_count > 1) {
            page = (page + ((pressed & BUTTON_R) ? 1 : page_count - 1)) % page_count;
            shelf_page[(s16)shelf] = page;
            HuAudFXPlay(1);
            page_set(shelf, page, count);
            shelves_lower();
            book_show(shelf, page, book, window, picture, marker, 0);
            if (tabs && !page_tabs(page)) {
                tabs = 0;
                page_window = func_80061188_main(-1, PAGE_X, PAGE_Y, PAGE_W, PAGE_H, 0);
                func_80061388_main(page_window);
            }
            if (!tabs) {
                page_window_text(page_window, page);
            }
            HuPrcSleep(3);
            continue;
        }

        if ((pressed & BUTTON_A) && D_8011B6B0_mgmode[kind][book] != EMPTY) {
            const GuestMinigame* guest = page_book(page, book);
            u8 index = D_8011B6B0_mgmode[kind][book];
            s16 teams = 1;
            s16 choice;

            HuAudFXPlay(2);
            for (i = 0; i < 4; i++) {
                GwPlayer[i].group = i;
            }
            if (kind == 1 || kind == 2) {
                func_801182B4_mgmode(0);
                teams = func_8010A148_mgmode(kind);
                if (teams == 0) {
                    func_8010A5F0_mgmode(window);
                    func_801182B4_mgmode(1);
                    HuPrcSleep(5);
                    continue;
                }
            }
            func_8005B43C_main(window, 0x4400, -1, -1);
            while (func_8005E0C0_main(window) != 0) {
                HuPrcVSleep();
            }
            choice = func_8005E1D8_main(window, 0, 0);
            if (kind == 1 || kind == 2) {
                func_8010A5F0_mgmode(window);
            }
            if (choice == -1) {
                func_801182B4_mgmode(1);
                HuPrcSleep(2);
                book_show(shelf, page, book, window, picture, marker, 0);
                continue;
            }
            func_801182B4_mgmode(0);
            logo_title_hide(); // before the room goes, its sprites with it
            logo_tabs_hide();
            _SetFlag(0xD);
            func_80109DBC_mgmode(shelf, book);
            GwSystem.show_minigame_explanations = choice == 1;
            if (guest != NULL) {
                index = stand_in(kind);
                combined_room_play(pages[page].game, guest->id);
                // The room's other functions see MP3's page again.
                for (i = 0; i < count; i++) {
                    D_8011B6B0_mgmode[kind][i] = mp3_books[i];
                }
            }
            GwSystem.minigame_index = index + 1;
            D_800D20AC_main[4] = (u8)shelf;
            omOvlHisChg(0, 0x69, 1, 0x84);
            D_80118EB1_mgmode = 1;
            D_8011B95A_mgmode = 0x68;
            if (GwSystem.minigame_index == 0x47 || GwSystem.minigame_index == 0x1F) {
                D_8011B950_mgmode = 0;
            } else {
                HuAudSeqFadeOut(0x3C);
                D_8011B950_mgmode = 1;
            }
            D_80118EB4_mgmode = 0x82;
            D_800D1FDC_main[2] = 0;
            while (TRUE) {
                HuPrcVSleep();
            }
        }

        if (pressed & BUTTON_B) {
            HuAudFXPlay(4);
            func_801182B4_mgmode(0);
            if (page != 0) {
                page_set(shelf, 0, count);
            }
            func_80116D4C_mgmode();
            func_8000C184_main(marker);
            HuSprKill(marker_slot);
            logo_tabs_hide();
            if (page_window >= 0) {
                logo_title_hide();
                func_80061A5C_main(page_window, 0);
            }
            func_80061A5C_main(window, 0);
            shelves_lower();
            if (page_window >= 0) {
                func_8005F364_main(page_window);
            }
            func_8005F364_main(window);
            return;
        }
    }
}

// The shelf's hover text: how many of its minigames are open, the guests' with MP3's, and MP3's words for none, some
// or all.
RECOMP_PATCH void func_80108CF4_mgmode(s16 shelf) {
    static const s8 games[2] = { GAME_MP2, GAME_MP1 };
    s32 kind = D_801191E4_mgmode[shelf];
    s32 open = D_8011B928_mgmode[kind];
    s32 all = D_8011B940_mgmode[kind];
    s32 state;
    s32 g;
    s32 i;

    for (g = 0; g < 2; g++) {
        s32 n;
        const GuestMinigame* pool = guest_pool(games[g], kind, &n);
        if (pool == NULL || n == 0 || combined_room_unlocked(games[g], pool[0].id) < 0) {
            continue;
        }
        all += n;
        for (i = 0; i < n; i++) {
            open += combined_room_unlocked(games[g], pool[i].id) > 0;
        }
    }
    state = open == all ? 0xE : open != 0 ? 7 : 0;
    number_add(D_8011A708_mgmode, open);
    func_8005B6BC_main(D_8011B6A0_mgmode, (u32)D_8011A708_mgmode, 0);
    func_8005B43C_main(D_8011B6A0_mgmode, D_80119190_mgmode[state + shelf], -1, -1);
}
