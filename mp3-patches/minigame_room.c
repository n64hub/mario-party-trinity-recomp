// The combined program's: MP3's Mini-Game Room (its mgmode overlay, 0x69) with MP2's and MP1's minigames on its
// shelves. A shelf's books are pages: the shelf's kind's MP1 minigames, then MP2's, as many to a page as the shelf has
// books, then MP3's own, as MP3 fills it, L or Z and R turning them and a window over the shelf naming the page's game.
// A guest's book is filled once that minigame has come up in a party (src/combined.cpp keeps which have), as MP3's own
// open (MP2's Driver's Ed, which no party has, from the start), and played as MP3 plays its own from the room: the same
// teams screen and question, MP3's first minigame of the kind standing in for it as the minigame_index, and
// src/combined.cpp playing the guest's when MP3 leaves for the stand-in, then back to the room. Its window shows its
// picture and its rules as MP3's own books do (src/room_books.cpp has both), and its game's logo until there is a
// picture. The shelf's hover count (func_80108CF4) counts the guests' too, a shelf with only guests' books open can be
// picked (func_80108DDC), and so can the room itself in the mode select (GWMgUnlockCheck). The guests' secret ones, MP1's
// Bumper Ball Maze 1-3 and MP2's Driver's Ed 1-5, are on MP3's ??? shelf, its own three secrets', and not on the Item
// shelf.
//
// A minigame not yet open can be bought with the coin bank's coins (src/bank.cpp), MP3's own too: the glove stops on its
// grey book, whose window has its name, the price and what the bank holds, and A asks. In an online match nothing is
// sold, and the grey books are passed over as MP3 has them.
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
const GuestMinigame* mp2_room_pool(s32 kind, s32* count);
const GuestMinigame* mp1_room_pool(s32 kind, s32* count);

// The natives (src/combined.cpp): whether a guest's minigame is open in the room (1), not yet (0) or the game is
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

// The coin bank's (src/bank.cpp): its coins, -1 where nothing is sold, and a minigame bought, 0 with too few coins.
s32 combined_bank_coins(void);
s32 combined_bank_buy(s32 game, s32 id, s32 price);
__asm__(".globl combined_bank_coins\n combined_bank_coins = 0x8F000FC8\n"
        ".globl combined_bank_buy\n combined_bank_buy = 0x8F000FD0\n");

#define GAME_MP1 1
#define GAME_MP2 2
#define GAME_MP3 3
#define BOOK_PRICE 100

// mp3-patches/logo_title.c's: a game's logo in front of the window, and away.
s32 logo_title_show(s32 game, s32 x, s32 y, s32 max_w, s32 max_h);
void logo_title_hide(void);
// Its page tabs, which name the pages' games in place of the window when they can be drawn.
s32 logo_tabs_show(s32 left, s32 game, s32 right, s32 pages, s32 page, s32 y);
void logo_tabs_hide(void);
// The page's window, over the shelf's bottom edge, clear of its books, and its game's name.
#define PAGE_X 0x48
#define PAGE_Y 0xC0 // where MP3 draws it: it moves a window up to end inside the screen's safe area
#define PAGE_W 0xB0
#define PAGE_H 0x20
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
void func_80116ED4_mgmode(s16, s16, s16, s16);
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
#define BUTTON_Z 0x2000
#define BUTTON_L 0x0020
#define BUTTON_R 0x0010
#define KIND_ITEM 5
#define KIND_SPECIAL 7
#define BOOKS 25
#define PAGES 12
#define MP3_MINIGAMES 0x48
#define EMPTY 0xFF
#define GUEST 0x80
#define COLOUR_EMPTY 7  // the books' texture's columns, 0x200 wide: a locked book's
#define COLOUR_SECRET 8 // and the ??? shelf's first book's, MP3's Stardust Battle, brown
#define MODEL_SECRET 7  // that one's own model pulled out, after the seven shelves'
#define SOUND_BOUGHT 0x105 // a coin, as the room's Game Guy games count them
#define INDENT "\x1A\x1A\x1A\x1A\x1A\x1A\x1A\x1A\x1A\x1A"

// The minigame table's types as roulette.c's kinds (enums.h's MINIGAME_TYPE).
static const s8 roulette_kind[8] = { MINIGAME_4P, MINIGAME_2V2, MINIGAME_1V3, MINIGAME_BATTLE,
                                     MINIGAME_1V1, MINIGAME_ITEM, -1, -1 };

// The guests' secret minigames, the last of their Item lists (roulette.c): MP2's Driver's Ed courses and MP1's Bumper
// Ball Mazes, what their own games open last. They are the ??? shelf's, beside MP3's own.
#define MP2_SECRET 5
#define MP1_SECRET 3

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
static s32 page_own;                 // MP3's, the last
static u8 mp3_books[BOOKS];          // the shelf's MP3 page, as MP3 filled it
static u8 mp3_index[BOOKS];          // which minigame each of its books is, the locked ones too; EMPTY not known
static u8 shown[BOOKS];              // and each book's colour as the shelf shows it
static u8 away[BOOKS];               // and off the shelf (1): a guest's last page has fewer minigames than the shelf books
static const GuestMinigame* page_pool;
static s32 page_pool_count;
static char book_text[512] __attribute__((aligned(8)));
static char page_text[64] __attribute__((aligned(8)));

static const GuestMinigame* guest_pool(s32 game, s32 kind, s32* count) {
    s32 type = kind == KIND_SPECIAL ? MINIGAME_ITEM : roulette_kind[kind & 7];
    s32 secret = game == GAME_MP1 ? MP1_SECRET : MP2_SECRET;
    const GuestMinigame* pool;

    *count = 0;
    if (type < 0) {
        return NULL;
    }
    pool = game == GAME_MP1 ? mp1_room_pool(type, count) : mp2_room_pool(type, count);
    if (type == MINIGAME_ITEM) {
        *count -= secret;
        if (kind == KIND_SPECIAL) {
            pool += *count;
            *count = secret;
        }
    }
    return pool;
}

char* text_add(char* at, const char* text) {
    while (*text != 0) {
        *at++ = *text++;
    }
    *at = 0;
    return at;
}

char* number_add(char* at, s32 n) {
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

// A book's colour, as func_801076B0 picks it: its shelf's, or a locked one's. MP3's first on the ??? shelf has one of its
// own; a guest's there is its shelf's, as the others of its page.
static u8 book_colour(s32 shelf, s32 page, s32 book) {
    s32 kind = D_801191E4_mgmode[shelf];

    if (D_8011B6B0_mgmode[kind][book] == EMPTY) {
        return COLOUR_EMPTY;
    }
    return kind == KIND_SPECIAL && book == 0 && pages[page].game == 0 ? COLOUR_SECRET : D_801192F4_mgmode[shelf];
}

// The books in the page's colours, as func_801076B0 colours them: by the texture's column, moved in each of the face's
// vertices' texture coordinates.
static void books_colour(s32 shelf, s32 page, s32 count) {
    HmfData* hmf = HmfModelData[(&D_8011B8B4_mgmode)[-4]].hmf;
    u8* faces[BOOKS];
    s32 n = shelf_faces(shelf, faces);
    s32 i;
    s32 b;
    s32 k;

    if (n > count) {
        n = count;
    }
    for (i = 0; i < n; i++) {
        u8 now = book_colour(shelf, page, i);
        s16 move = (now - shown[i]) * 0x200;
        if (move == 0) {
            continue;
        }
        for (b = 0; b < D_800D1FF0_main; b++) {
            u8* vertices = *(u8**)((u8*)hmf + 0x44 + b * 4);
            for (k = 0; k < faces[i][0]; k++) {
                *(s16*)(vertices + *(u16*)(faces[i] + 4 + k * 2) * 0x10 + 8) += move;
            }
        }
        shown[i] = now;
    }
}

// The model MP3 pulls out for the ??? shelf's first book, brown as that book is (func_80109C10, func_80109DBC): on a
// guest's page the shelf's own, until secret_model_back.
static s16 secret_model(s32 page) {
    s16 model = D_8011B8B6_mgmode[MODEL_SECRET];

    if (pages[page].game != 0) {
        D_8011B8B6_mgmode[MODEL_SECRET] = D_8011B8B6_mgmode[MODEL_SECRET - 1];
    }
    return model;
}

static void secret_model_back(s16 model) {
    D_8011B8B6_mgmode[MODEL_SECRET] = model;
}

// The books past the page's last minigame off the shelf, the others on it: a book taken off has its face's corners all
// in one place, and gets them back from the model's own copy of them, which the faces are ordered by.
static void books_place(s32 shelf, s32 books) {
    HmfData* hmf = HmfModelData[(&D_8011B8B4_mgmode)[-4]].hmf;
    u8* positions = *(u8**)((u8*)hmf + 0x40);
    u8* faces[BOOKS];
    s32 n = shelf_faces(shelf, faces);
    s32 i;
    s32 b;
    s32 k;
    s32 axis;

    for (i = 0; i < n; i++) {
        s32 now = i >= books;
        if (now == away[i]) {
            continue;
        }
        for (b = 0; b < D_800D1FF0_main; b++) {
            u8* vertices = *(u8**)((u8*)hmf + 0x44 + b * 4);
            for (k = 0; k < faces[i][0]; k++) {
                s32 at = *(u16*)(faces[i] + 4 + k * 2) * 0x10;
                s32 from = now ? *(u16*)(faces[i] + 4) * 0x10 : at;
                for (axis = 0; axis < 6; axis += 2) {
                    *(s16*)(vertices + at + axis) = *(s16*)(positions + from + axis);
                }
            }
        }
        away[i] = now;
    }
}

// The shelf's pages: MP1's minigames of the kind and MP2's, as many to a page as the shelf has books, then MP3's.
static void pages_make(s32 kind, s32 count) {
    static const s8 games[2] = { GAME_MP1, GAME_MP2 };
    s32 g;

    page_count = 0;
    for (g = 0; g < 2; g++) {
        s32 n;
        const GuestMinigame* pool = guest_pool(games[g], kind, &n);
        s32 of = (n + count - 1) / count;
        s32 p;
        if (pool == NULL || n == 0 || combined_room_unlocked(games[g], pool[0].id) < 0) {
            continue;
        }
        for (p = 0; p < of && page_count < PAGES - 1; p++) {
            pages[page_count].game = games[g];
            pages[page_count].nth = p + 1;
            pages[page_count].of = of;
            pages[page_count].first = p * count;
            page_count++;
        }
    }
    page_own = page_count++;
    pages[page_own].game = 0;
    pages[page_own].nth = 1;
    pages[page_own].of = 1;
    pages[page_own].first = 0;
}

// How many of the shelf's books a page has, the page in the list: all, but for a guest's last page.
static s32 page_books(s32 page, s32 count) {
    s32 left = page_pool_count - pages[page].first;
    return pages[page].game != 0 && left < count ? left : count;
}

// The glove's book on a page turned under it, or on the shelf's opening: the same place, or the page's last book.
static s8 page_glove(s32 shelf, s32 page, s32 count, s8 book) {
    s32 books = page_books(page, count);
    if (book >= books) {
        book = books - 1;
        D_800D2120_main[4 + shelf] = book;
    }
    return book;
}

// Which of MP3's minigames each book of a shelf is, which its list leaves out for the locked ones: in the order its own
// builder (func_8010A8E4) puts them, those of the easy set first, then the others. The special shelf's three open by what
// was done in the game, so they are not for sale, and neither is anything where the list turns out to be another.
static void mp3_index_make(s32 kind, s32 count) {
    s32 n = 0;
    s32 easy;
    s32 i;

    for (i = 0; i < BOOKS; i++) {
        mp3_index[i] = EMPTY;
    }
    if (kind == KIND_SPECIAL) {
        return;
    }
    for (easy = 1; easy >= 0; easy--) {
        for (i = 0; i < MP3_MINIGAMES - 1; i++) {
            u8* entry = (u8*)&D_800A6D44_main[i];
            s32 overlay = *(s32*)(entry - 4);
            if (overlay == 0x70 || overlay == -1 || D_800A6D44_main[i].minigameType != kind ||
                (*(u16*)(entry + 2) >> 15) != easy) {
                continue;
            }
            if (n < BOOKS) {
                mp3_index[n] = i;
            }
            n++;
        }
    }
    for (i = 0; i < count && i < BOOKS; i++) {
        if (n != count || (mp3_books[i] != EMPTY && mp3_books[i] != mp3_index[i])) {
            for (i = 0; i < BOOKS; i++) {
                mp3_index[i] = EMPTY;
            }
            return;
        }
    }
}

static const GuestMinigame* page_book(s32 page, s32 book);

// The minigame a grey book sells, its game (0 for none: open already, no minigame's place, or nothing sold) and its ID.
static s32 book_sale(s32 shelf, s32 page, s32 book, s32* id) {
    const GuestMinigame* guest;

    if (D_8011B6B0_mgmode[D_801191E4_mgmode[shelf]][book] != EMPTY || combined_bank_coins() < 0) {
        return 0;
    }
    if (pages[page].game == 0) {
        *id = mp3_index[book];
        return *id != EMPTY ? GAME_MP3 : 0;
    }
    guest = page_book(page, book);
    if (guest == NULL) {
        return 0;
    }
    *id = guest->id;
    return pages[page].game;
}

// A page into the shelf's list: MP3's own, or GUEST + the book for a guest's open one and EMPTY for one not yet or
// none, the books coloured to match, those the page has no minigame for off the shelf, and the glove's locked marks.
static void page_set(s32 shelf, s32 page, s32 count) {
    s32 kind = D_801191E4_mgmode[shelf];
    s32 id;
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
        D_8011B630_mgmode[i] = book == EMPTY ? book_sale(shelf, page, i, &id) == 0
                                             : pages[page].game == 0 && book >= MP3_MINIGAMES;
    }
    books_colour(shelf, page, count);
    books_place(shelf, page_books(page, count));
}

// Whether the page in the shelf's list has a book open.
static s32 page_open(s32 shelf, s32 count) {
    s32 kind = D_801191E4_mgmode[shelf];
    s32 i;

    for (i = 0; i < count; i++) {
        if (D_8011B6B0_mgmode[kind][i] != EMPTY) {
            return TRUE;
        }
    }
    return FALSE;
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

// The page's window: its game's name (in text: the one logo there can be is the book's), which of the game's pages, and
// L and R for the others.
static void page_window_text(s16 window, s32 page) {
    char* at = text_add(page_text, "\x0BMario Party ");
    at = number_add(at, page_logo(page));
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

// The picture's place, and the game's logo in it for a guest's minigame that has no picture yet, as "Want to play
// again?" has it (play_again.c): MP3's "View rules" question keeps its words beside the picture, and would leave the
// place empty. The logo stays up from one book to the next.
#define PICTURE_X 0x4C
#define PICTURE_Y 0x38
#define PICTURE_W 96
#define PICTURE_H 72
static s8 book_logo; // the game whose logo is up, 0 none

static s32 book_logo_show(s32 game) {
    if (book_logo != game) {
        book_logo = logo_title_show(game, PICTURE_X, PICTURE_Y, PICTURE_W, PICTURE_H) > 0 ? game : 0;
    }
    return book_logo != 0;
}

static void book_logo_hide(void) {
    if (book_logo != 0) {
        logo_title_hide();
        book_logo = 0;
    }
}

// The name of a minigame for sale, as a window's insert: MP3's message, or the guest's text.
static u32 sale_name(s32 game, s32 id, const GuestMinigame* guest) {
    if (game == GAME_MP3) {
        return id + 0x4700;
    }
    return (u32)(guest->name[0] == 0x0B ? guest->name + 1 : guest->name); // without its window's clearing
}

// The book the glove is on, in the shelf's window: MP3's as MP3 shows it, and a guest's the same, its picture, or its
// game's logo where it has none yet, with its name and rules beside it (across the window if neither can be shown).
static void book_show(s32 shelf, s32 page, s32 book, s16 window, u16 picture, u16 marker) {
    s32 kind = D_801191E4_mgmode[shelf];
    u8 index = D_8011B6B0_mgmode[kind][book];
    const GuestMinigame* guest = page_book(page, book);
    s32 game;
    s32 id;
    u16 info;
    s16 model;

    if (index == EMPTY && (game = book_sale(shelf, page, book, &id)) != 0) {
        // One not yet open that can be bought: its name (MP3's insert 0, 0x11), the price and what the bank holds.
        char* at = text_add(book_text, "\x0B\x05\x0F\x11\x16\x19\x0A" "Not played yet\x85 It opens once it comes\x0A"
                                       "up in a party\x82 or for ");
        at = number_add(at, BOOK_PRICE);
        at = text_add(at, " coins\x85\x0A" "Your coin bank holds ");
        at = number_add(at, combined_bank_coins());
        text_add(at, "\x85");
        func_8000BB94_main(picture);
        func_8000BB94_main(marker);
        book_logo_hide();
        func_8005B6BC_main(window, sale_name(game, id, guest), 0);
        func_8005B43C_main(window, (s32)(u32)book_text, -1, -1);
        return;
    }
    if (index == EMPTY) {
        // One not yet open, a guest's or MP3's own. MP3 has no words for it: its glove never stops on one, but a page
        // turned under the glove does, and message 0x4401, its code's for this, is another minigame's rules under the
        // last book's name. MP3 has ? and . at 0xC3 and 0x85: their ASCII codes crash its text.
        // The ??? shelf's three of MP3's own never come up in a party: they open by what is done in the game.
        text_add(book_text, kind == KIND_SPECIAL && pages[page].game == 0
                                ? "\x0B\x05\xC3\xC3\xC3\x08\x0A" "A secret of Mario Party 3\x85\x0A"
                                  "It opens by what you do\x0A" "in the game\x85"
                                : "\x0B\x05\xC3\xC3\xC3\x08\x0A" "Not played yet\x85 It opens\x0A"
                                  "once it comes up in a\x0A" "party\x85");
        func_8000BB94_main(picture);
        func_8000BB94_main(marker);
        book_logo_hide();
        func_8005B43C_main(window, (s32)(u32)book_text, -1, -1);
        return;
    }
    model = secret_model(page);
    func_80109C10_mgmode(shelf, book);
    secret_model_back(model);
    if (guest != NULL) {
        // The name green and set off, past the picture by ten of its wide indents, as MP3's books' are; its record on the
        // same line if it keeps one, as the rules take the four below.
        char record[32];
        s32 seen = guest_picture(pages[page].game, guest->id);
        s32 beside = seen || book_logo_show(page_logo(page));
        char* at = text_add(book_text, beside ? "\x0B" INDENT "\x05\x0F" : "\x0B\x05\x0F");
        at = text_add(at, guest->name[0] == 0x0B ? guest->name + 1 : guest->name);
        at = text_add(at, "\x16\x19");
        if (combined_room_record(pages[page].game, guest->id, record)) {
            at = text_add(at, "  ");
            at = text_add(at, record);
        }
        combined_room_rules(pages[page].game, guest->id, beside, at);
        if (seen) {
            book_logo_hide();
            func_8000BB54_main(picture);
        } else {
            func_8000BB94_main(picture);
        }
        // MP3's "EASY SET" along its picture's bottom edge, as its own books of the easy set have it, and under the logo.
        if (beside && guest->easy) {
            func_8000BB54_main(marker);
        } else {
            func_8000BB94_main(marker);
        }
        func_8005B6BC_main(window, (u32)guest->name, 0);
        func_8005B43C_main(window, (s32)(u32)book_text, -1, -1);
        return;
    }
    info = *(u16*)((u8*)&D_800A6D44_main[index] + 2);
    book_logo_hide();
    func_8000BB54_main(picture);
    if (info & 0x8000) {
        func_8000BB54_main(marker);
    } else {
        func_8000BB94_main(marker);
    }
    func_80116C18_mgmode(info & 0x7FF);
    func_8005B6BC_main(window, index + 0x4700, 0);
    func_8005B43C_main(window, D_80119200_mgmode[index], -1, -1);
}

void GWMgBitGet(s16 bitPos, s16* byteIdx, s16* bitIdx);
#define MG_UNLOCK ((u8*)0x800CC0DE) // GwCommon.mgUnlock, 9 bytes

// A on a grey book for sale: Yes takes the coins and opens it, from now on, where it is. With too few it says how many
// are missing until A or B.
static void book_buy(s32 shelf, s32 page, s32 book, s32 count, s16 window) {
    s32 kind = D_801191E4_mgmode[shelf];
    s32 coins = combined_bank_coins();
    s32 id = 0;
    s32 game = book_sale(shelf, page, book, &id);
    char* at;

    if (coins < BOOK_PRICE) {
        HuAudFXPlay(4);
        at = text_add(book_text, "\x0B" "That takes ");
        at = number_add(at, BOOK_PRICE - coins);
        text_add(at, " more coins\x85\x0A" "Each party\\s coins go in the coin\x0A"
                     "bank\x82 and a Star is worth 50\x85");
        func_8005B43C_main(window, (s32)(u32)book_text, -1, -1);
        func_801182B4_mgmode(0);
        do {
            HuPrcVSleep();
        } while ((D_800D5558_main[D_8011B808_mgmode] & (BUTTON_A | BUTTON_B)) == 0);
        func_801182B4_mgmode(1);
        return;
    }
    HuAudFXPlay(2);
    at = text_add(book_text, "\x0B" "Open \x05\x0F\x11\x16\x19\x0A" "for ");
    at = number_add(at, BOOK_PRICE);
    at = text_add(at, " of your ");
    at = number_add(at, coins);
    text_add(at, " coins\xC3\x0A" INDENT "\x0C" "Yes\x0D\x0A" INDENT "\x0C" "No\x0D");
    func_801182B4_mgmode(0);
    func_8005B6BC_main(window, sale_name(game, id, page_book(page, book)), 0);
    func_8005B43C_main(window, (s32)(u32)book_text, -1, -1);
    while (func_8005E0C0_main(window) != 0) {
        HuPrcVSleep();
    }
    if (func_8005E1D8_main(window, 0, 0) == 0 && combined_bank_buy(game, id, BOOK_PRICE)) {
        HuAudFXPlay(SOUND_BOUGHT);
        if (game == GAME_MP3) {
            s16 byte;
            s16 bit;
            GWMgBitGet(id, &byte, &bit);
            MG_UNLOCK[byte] |= 1 << bit;
            mp3_books[book] = id;
            D_8011B928_mgmode[kind]++;
        }
        page_set(shelf, page, count);
    }
    func_801182B4_mgmode(1);
    HuPrcSleep(2);
}

static void shelves_lower(void) {
    s32 i;
    for (i = 0; i < 8; i++) {
        func_8001C258_main(D_8011B8B6_mgmode[i], 4, 4);
    }
}

// MP3's first minigame of a shelf's type, to stand in for a guest's of it: an Item one for the ??? shelf's, which are
// played alone too.
static s32 stand_in(s32 kind) {
    s32 type = kind == KIND_SPECIAL ? KIND_ITEM : kind;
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
    func_8000BBD4_main(picture, PICTURE_X, PICTURE_Y);
    func_8000BE5C_main(picture, 0.75f, 0.75f);
    marker_slot = func_8000B838_main(0x120013);
    marker = InitEspriteSlot(marker_slot, 0, 1);
    func_8000BCC8_main(marker, 1);
    func_8000BB94_main(marker);
    func_8000BBD4_main(marker, PICTURE_X, 0x54);
    func_8011822C_mgmode(&D_8011AA18_mgmode[0][0]);

    // The shelf's pages, the one it was left on, and its books as MP3 marks them.
    for (i = 0; i < count && i < BOOKS; i++) {
        mp3_books[i] = D_8011B6B0_mgmode[kind][i];
        away[i] = FALSE;
    }
    mp3_index_make(kind, count);
    pages_make(kind, count);
    for (i = 0; i < count && i < BOOKS; i++) {
        shown[i] = book_colour((s16)shelf, page_own, i);
    }
    page = shelf_page[(s16)shelf] < page_count ? shelf_page[(s16)shelf] : 0;
    if (page != page_own) {
        page_set(shelf, page, count);
    }
    // With nothing open there, the first page with something: on a new save the ??? shelf has only MP2's Driver's Ed.
    for (i = 0; i < page_count && !page_open((s16)shelf, count); i++) {
        page = i;
        page_set(shelf, page, count);
    }
    if (!page_open((s16)shelf, count)) { // nothing open on any, only for sale
        page = 0;
        page_set(shelf, page, count);
    }
    shelf_page[(s16)shelf] = page;
    book = (s8)D_800D2120_main[4 + (s16)shelf];
    for (i = 0; i < count; i++) {
        u8 index = D_8011B6B0_mgmode[kind][i];
        s32 id;
        if (index == EMPTY || (page == page_own && index >= MP3_MINIGAMES)) {
            if (index != EMPTY || book_sale(shelf, page, i, &id) == 0) {
                func_801182C0_mgmode(i);
            }
        } else if (book == -1) {
            D_800D2120_main[4 + (s16)shelf] = i;
            book = i;
        }
    }
    if (book < 0 || book >= count) {
        book = 0;
    }
    book = page_glove((s16)shelf, page, count, book);
    func_801181F4_mgmode(book);
    func_801182B4_mgmode(1);
    func_8011829C_mgmode(3);
    book_show(shelf, page, book, window, picture, marker);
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
                book_show(shelf, page, book, window, picture, marker);
                HuPrcSleep(3);
            }
            continue;
        }

        if ((pressed & (BUTTON_L | BUTTON_Z | BUTTON_R)) && page_count > 1) {
            page = (page + ((pressed & BUTTON_R) ? 1 : page_count - 1)) % page_count;
            shelf_page[(s16)shelf] = page;
            HuAudFXPlay(1);
            page_set(shelf, page, count);
            book = page_glove((s16)shelf, page, count, book);
            func_801182A8_mgmode(book);
            shelves_lower();
            book_show(shelf, page, book, window, picture, marker);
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

        if ((pressed & BUTTON_A) && !D_8011B630_mgmode[book] && D_8011B6B0_mgmode[kind][book] == EMPTY) {
            book_buy((s16)shelf, page, book, count, window);
            book_show(shelf, page, book, window, picture, marker);
            continue;
        }

        if ((pressed & BUTTON_A) && D_8011B6B0_mgmode[kind][book] != EMPTY) {
            const GuestMinigame* guest = page_book(page, book);
            u8 index = D_8011B6B0_mgmode[kind][book];
            s16 teams = 1;
            s16 choice;
            s16 model;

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
                book_show(shelf, page, book, window, picture, marker);
                continue;
            }
            func_801182B4_mgmode(0);
            logo_tabs_hide();
            _SetFlag(0xD);
            model = secret_model(page);
            func_80109DBC_mgmode(shelf, book);
            secret_model_back(model);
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
            D_8011B95A_mgmode = 0x68;
            if (GwSystem.minigame_index == 0x47 || GwSystem.minigame_index == 0x1F) {
                D_8011B950_mgmode = 0;
            } else {
                HuAudSeqFadeOut(0x3C);
                D_8011B950_mgmode = 1;
            }
            D_80118EB4_mgmode = 0x82;
            D_800D1FDC_main[2] = 0;
            // The question's window stays up through the fade func_80109DBC started, and so does the logo in it. It goes
            // in the black, before the room does, which waits for D_80118EB1.
            if (book_logo != 0) {
                while (WipeStatGet() != 0) {
                    HuPrcVSleep();
                }
                book_logo_hide();
            }
            D_80118EB1_mgmode = 1;
            while (TRUE) {
                HuPrcVSleep();
            }
        }

        if (pressed & BUTTON_B) {
            HuAudFXPlay(4);
            func_801182B4_mgmode(0);
            if (page != page_own) {
                page_set(shelf, page_own, count);
            }
            func_80116D4C_mgmode();
            func_8000C184_main(marker);
            HuSprKill(marker_slot);
            logo_tabs_hide();
            book_logo_hide();
            if (page_window >= 0) {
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

// How many of a shelf's minigames are open, the guests' with MP3's, and how many there are.
static s32 shelf_open(s32 shelf, s32* of) {
    static const s8 games[2] = { GAME_MP2, GAME_MP1 };
    s32 kind = D_801191E4_mgmode[shelf];
    s32 open = D_8011B928_mgmode[kind];
    s32 all = D_8011B940_mgmode[kind];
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
    *of = all;
    return open;
}

// Whether a shelf sells minigames: all do, unless in an online match, the ??? one MP1's alone.
static s32 shelf_sells(s32 shelf) {
    return (D_801191E4_mgmode[shelf] != KIND_SPECIAL || combined_room_unlocked(GAME_MP1, 0) >= 0) &&
           combined_bank_coins() >= 0;
}

// The shelf's hover text: how many of its minigames are open, and MP3's words for none, some or all. MP3's for none say
// there is nothing to play, which reads as a shelf not worth picking, so one that sells them says that instead.
RECOMP_PATCH void func_80108CF4_mgmode(s16 shelf) {
    // By kind, in roulette_kind's order.
    static const char* const kinds[KIND_SPECIAL + 1] = { "4=Player", "2 vs\x85 2", "1 vs\x85 3", "Battle", "Duel",
                                                         "Item", "Game Guy", "\xC3\xC3\xC3" };
    s32 all;
    s32 open = shelf_open(shelf, &all);
    s32 state = open == all ? 0xE : open != 0 ? 7 : 0;

    if (open == 0 && shelf_sells(shelf)) {
        char* at = text_add(book_text, "\x0B" "No \x05\x0F");
        at = text_add(at, kinds[D_801191E4_mgmode[shelf]]);
        text_add(at, " Mini=Games\x16\x19\x0A" "are open yet\x85 You can open\x0A" "them with your coins\x85");
        func_8005B43C_main(D_8011B6A0_mgmode, (u32)book_text, -1, -1);
        return;
    }
    number_add(D_8011A708_mgmode, open);
    func_8005B6BC_main(D_8011B6A0_mgmode, (u32)D_8011A708_mgmode, 0);
    func_8005B43C_main(D_8011B6A0_mgmode, D_80119190_mgmode[state + shelf], -1, -1);
}

// The shelves, the glove going from one to another until one is picked, as MP3's own (written out in C) but for which can
// be: one with any of its minigames open, the guests' too, where MP3 asks for one of its own, or any for sale (not in an
// online match). On a new save MP2's Driver's Ed is open on the ??? shelf.
#define SHELF_PLACES ((s16*)0x80119170)

static void shelves_glove(s16 shelf) {
    func_8011822C_mgmode(SHELF_PLACES);
    func_801181F4_mgmode(shelf);
    func_8011829C_mgmode(5);
    func_801182B4_mgmode(1);
}

RECOMP_PATCH void func_80108DDC_mgmode(s16 shelf) {
    func_80108CF4_mgmode(shelf);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    shelves_glove(shelf);
    HuPrcSleep(5);

    while (TRUE) {
        u16 pressed;
        s8 x;
        s8 y;
        s32 all;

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
                HuPrcSleep(5);
                func_80108CF4_mgmode(to);
                shelf = to;
            }
            continue;
        }

        if ((pressed & BUTTON_A) && (shelf_open(shelf, &all) != 0 || shelf_sells(shelf))) {
            HuAudFXPlay(2);
            func_801182B4_mgmode(0);
            func_80061A5C_main(D_8011B6A0_mgmode, 0);
            func_80116ED4_mgmode(shelf + 7, 15, 1, -1);
            func_801090C4_mgmode(shelf);
            func_80116ED4_mgmode(2, 15, 1, -1);
            shelves_glove(shelf);
            func_80108CF4_mgmode(shelf);
            func_80061388_main(D_8011B6A0_mgmode);
            continue;
        }

        if (pressed & BUTTON_B) {
            HuAudFXPlay(4);
            func_801182B4_mgmode(0);
            func_80061A5C_main(D_8011B6A0_mgmode, 0);
            func_80116ED4_mgmode(1, 10, 1, -1);
            return;
        }
    }
}

// Whether one of MP3's minigames is open. The mode select (overlay 0x77, func_8010CD00) asks it of 72 in turn and lets
// nobody into the room with none, though a new save has MP2's Driver's Ed there. The last bit it asks, 0x47, is no
// minigame's (MP3 has 0x47 of them, from 0): asked it there, this answers for the guests' minigames.
#define OMOVL (*(s32*)0x800CE200)
#define OVL_MODESEL 0x77
#define MG_UNLOCK_SPARE 0x47

static s32 guest_open(void) {
    static const s8 games[2] = { GAME_MP2, GAME_MP1 };
    s32 g;
    s32 kind;
    s32 i;

    for (g = 0; g < 2; g++) {
        for (kind = 0; kind < 8; kind++) {
            s32 count;
            const GuestMinigame* pool = guest_pool(games[g], kind, &count);
            for (i = 0; pool != NULL && i < count; i++) {
                if (combined_room_unlocked(games[g], pool[i].id) > 0) {
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

RECOMP_PATCH s16 GWMgUnlockCheck(s16 minigame) {
    s16 byte;
    s16 bit;

    if (minigame == MG_UNLOCK_SPARE && OMOVL == OVL_MODESEL) {
        return guest_open();
    }
    GWMgBitGet(minigame, &byte, &bit);
    return MG_UNLOCK[byte] & (1 << bit);
}
