// The combined program's: Party Options, a page of MP3's party setup (its msetup overlay, 0x78), where a party turns on
// and off what it plays with beside MP3's own rules, on a board of any of the three games. Its rows are in groups, a tab
// each: Blocks, MP1's six; Spaces, an MP1 board's items (its Item minigames and all else that hands MP3's items out),
// MP3's item shops and MP2's battle spaces on it, MP3's Game Guy spaces on MP1's and MP2's boards, and a duel on any turn
// where a player lands on another's space (#1101); Items, MP2's Bowser Bomb and the party items (party_items.c), each
// its own. L and R go between the tabs, A turns the row on or off, OK or Start goes on and B goes back. All the rows are
// there always. One that isn't for the board picked, or needs a game that isn't here, is greyed out, and the line at the
// bottom says why. So are the item shops' row and the party items' while an MP1 board's items are off, with a slash over
// the switch, which keeps what was chosen for when they are on again (#891).
//
// MP3 asks its rules one at a time (the number of turns, the Mini-Game option, Bonus), each a step of
// func_80107FB4_msetup's table; Bonus's step (501C00.c's func_80107E48_msetup, its mode 7) is patched here to open the
// page after it. OK goes on to MP3's "Are these settings OK?" and B to Bonus. src/party_options.cpp keeps the options,
// in a file (combined_mp1_options), MP1's boards' and the others' apart and the rest one for all, and the party keeps
// them in its boardData (mp3-patches/boards.c's MP1_OPTIONS, NO_BOMB, GUEST_OPTIONS, OWN_DUELS and OWN_PARTY_ITEMS).

#include "patches.h"
#include "game/sprite.h"
#include "variables.h"
#include "combined_setup_box.h"
#include "combined_party_items.h"

extern s16 D_8011A882_msetup; // the setup's mode: its step sets it and waits for 0
extern s16 D_8011A886_msetup; // the mode's answer: 0 its first, negative B
extern u8 D_8011AA43_msetup;  // Bonus, given (1) or not
extern s16 D_8011A948_msetup; // the pad setting up the party

// The native (src/boards.cpp): the options on, a bit each, set to set first where set is 0 or more, and from HERE_SHIFT
// up which of them the board can have: the blocks with MP1, the items, item shops and battle spaces on its boards only,
// the Game Guy spaces on its and MP2's, the duels always, the Bomb with MP2. The party items, from PARTY_ITEMS_AT on, any
// board can have, and they are not among those.
s32 combined_mp1_options(s32 set);
__asm__(".globl combined_mp1_options\n combined_mp1_options = 0x8F000F78\n");
#define HERE_SHIFT 17
#define PARTY_ITEMS_AT 12

// MP3's text: 0x05 0x0F green to 0x16 0x19, its plain colour; 0x3D a hyphen, 0x5C an apostrophe, 0x5D and 0x5E
// parentheses, 0x82 a comma, 0x85 a full stop.
#define GREEN(text) "\x0B\x05\x0F" text "\x16\x19"
#define NEW(name) "\x0B" name "  \x07\x0F" "Experimental\x16\x19" // not well tested yet
#define BLUE(text) (s32)(u32)("\x0B\x02\x0F" text "\x16\x19")

typedef struct Option {
    const char* name;
    s32 does;     // its line at the bottom
    s32 not_here; // and that while it is greyed out
    s32 has_own;  // greyed out because the board always has it
    s32 needs;    // the option it is locked without, 0 none
} Option;

#define ITEMS 6 // an MP1 board's
#define TURN_ON BLUE("Turn on Mario Party 1 items to enable")

// In the order of combined_mp1_options's bits.
static const Option options[] = {
    { "\x0B" "Event Block", BLUE("Hides an Event Block on the board\x85"), BLUE("Needs Mario Party 1\x85"), FALSE },
    { "\x0B" "Speed Block", BLUE("Puts Speed Blocks on the board\x85"), BLUE("Needs Mario Party 1\x85"), FALSE },
    { "\x0B" "Slow Block", BLUE("Puts Slow Blocks on the board\x85"), BLUE("Needs Mario Party 1\x85"), FALSE },
    { "\x0B" "Warp Block", BLUE("Puts Warp Blocks on the board\x85"), BLUE("Needs Mario Party 1\x85"), FALSE },
    { "\x0B" "Plus Block", BLUE("Puts Plus Blocks on the board\x85"), BLUE("Needs Mario Party 1\x85"), FALSE },
    { "\x0B" "Minus Block", BLUE("Puts Minus Blocks on the board\x85"), BLUE("Needs Mario Party 1\x85"), FALSE },
    { "\x0B" "Enable Mario Party 1 items", BLUE("Lets players win items on the board\x85"),
      BLUE("This board has its own\x85"), TRUE },
    { NEW("Item Shop"), BLUE("Puts item shops on the board\x85"), BLUE("This board has its own\x85"), TRUE, ITEMS },
    { NEW("Battle Spaces"), BLUE("Puts battle spaces on the board\x85"), BLUE("This board has its own\x85"), TRUE },
    { NEW("Game Guy Spaces"), BLUE("Adds Game Guy Spaces \x5D" "1 on MP1\x82 2 on MP2\x5E"),
      BLUE("This board has its own\x85"), TRUE },
    { NEW("Same=Space Duels"), BLUE("Start a duel when landing on a player\x85"), 0, FALSE }, // on every board
    { "\x0B" "Bowser Bomb", BLUE("Lets players win Bowser Bombs\x85"), BLUE("Needs Mario Party 2\x85"), FALSE },
    // The party items, in party_items.h's order.
    { NEW("Dash Mushroom"), BLUE("Go 5 more spaces than you roll\x85"), 0, FALSE, ITEMS },
    { NEW("Gold Flower"), BLUE("Get coins\x82 as many as 3 dice show\x85"), 0, FALSE, ITEMS },
    { NEW("Warp Pipe"), BLUE("Go to another player\x5Cs space\x85"), 0, FALSE, ITEMS },
    { NEW("Super Warp Block"), BLUE("Trade places with a player you pick\x85"), 0, FALSE, ITEMS },
    { NEW("Custom Dice Block"), BLUE("Pick your own roll\x82 1 to 10\x85"), 0, FALSE, ITEMS },
};
_Static_assert(ARRAY_COUNT(options) == PARTY_ITEMS_AT + PARTY_ITEMS, "a party item's row is missing");
#define ALL_OPTIONS ((1 << ARRAY_COUNT(options)) - 1)

static const struct {
    const char* name;
    const char* open_name;
    u8 first; // its options, and how many
    u8 count;
} tabs[] = {
    { "\x0B" "Blocks", GREEN("Blocks"), 0, 6 },
    { "\x0B" "Spaces", GREEN("Spaces"), 6, 5 },
    { "\x0B" "Items", GREEN("Items"), 11, 1 + PARTY_ITEMS },
};
#define TABS ARRAY_COUNT(tabs)

#define MODE_BONUS 7
#define ROWS 6          // the most a tab has
#define ROW_OK ROWS     // under them, on every tab
#define TITLE_Y 37
#define TITLE_SCALE 1.2f
#define TAB_Y 58
#define TAB_W 62
#define TAB_H 16
#define TAB_STEP 67
#define TAB_SCALE 0.9f
#define BADGE_AWAY 113  // an L or R from the middle
#define ROWS_Y 80       // the first row's middle
#define ROW_STEP 17
#define TEXT_LEFT 36
#define TEXT_W 208
#define TEXT_H 0x14
#define TEXT_IN 6       // the letters from their window's side; a line breaks where less than that is left after them
#define BAR_RIGHT 246   // short of the switches, the chosen one's 36 pixels too
#define PILL_X 268
#define LINE_Y 194
#define LINE_W 248
#define DOES_Y 206
#define DOES_W 248
#define DOES_SCALE 0.9f
#define TEXT_BLUE 1       // its place among a text's colours
#define GREYED 0x60     // alpha
#define DETAIL 3        // a picture's pixels to one of the game's
#define REPEAT_AFTER 18
#define REPEAT_EVERY 6

enum { // the group's sprites, after the box's
    AT_BAR = BOX_PIECES,
    AT_LINE,
    AT_BADGES,
    AT_TABS = AT_BADGES + 2,
    AT_PILLS = AT_TABS + TABS,
    AT_SLASHES = AT_PILLS + ROWS, // over a tab's locked rows
    AT_END = AT_SLASHES + ROWS
};
enum { // their pictures, the box's first
    ANIM_BAR = BOX_PIECES,
    ANIM_LINE,
    ANIM_BADGES,
    ANIM_TABS = ANIM_BADGES + 2, // and the open one's
    ANIM_PILLS = ANIM_TABS + 2,  // OFF, ON, those two on the row chosen, and the four greyed out
    ANIM_SLASHES = ANIM_PILLS + 8, // and on the row chosen
    ANIM_END = ANIM_SLASHES + 2
};

static s16 page_group;
static s16 page_anims[ANIM_END];
static s16 title_text;
static s16 tab_texts[TABS];
static s16 row_texts[ROWS + 1]; // OK's too
static s16 does_text;
static s32 tab; // the one open
static s32 state; // combined_mp1_options's

static s32 row_y(s32 row) {
    return ROWS_Y + ROW_STEP * row;
}

static s32 text_width(const char* text) {
    s32 width = 0;

    for (; *text != 0; text++) {
        width += (u8)*text < 0x20 ? 0 : D_800A2194_main[(u8)*text];
    }
    return width;
}

// A text with its middle at x: its letters start at its window's left side.
static s16 text_centred(s32 x, s32 y, const char* text, f32 scale) {
    s16 window = text_make(x, y, text_width(text) + TEXT_IN * 2, TEXT_H, scale, LIST_TEXT_PRIORITY);

    text_set(window, (s32)(u32)text);
    return window;
}

static void text_alpha(s16 window, s32 alpha) {
    if (window != -1) {
        func_80055458_main(D_800CC69C_main[window].unk_6C, WINDOW_TEXT, alpha);
    }
}

static void picture_set(s32 member, s32 anim) {
    if (page_anims[anim] != -1) {
        func_80055024_main(page_group, member, page_anims[anim], 0);
    }
}

// Whether the board can have an option.
static s32 option_here(s32 option) {
    return option >= PARTY_ITEMS_AT || (state >> (option + HERE_SHIFT) & 1);
}

// Whether an option the board can have is locked by the one it needs being off.
static s32 option_locked(s32 option) {
    s32 needs = options[option].needs;

    return needs != 0 && option_here(option) && option_here(needs) && !(state >> needs & 1);
}

// The marks of the row chosen and of the switches, the rows greyed out, and the line at the bottom.
static void rows_marks(s32 row) {
    s32 i;
    s32 option;
    s32 greyed;
    s32 pill;

    for (i = 0; i < ROWS && page_anims[ANIM_SLASHES] != -1; i++) {
        sprite_show(page_group, AT_SLASHES + i, FALSE);
    }
    for (i = 0; i < tabs[tab].count; i++) {
        option = tabs[tab].first + i;
        greyed = !option_here(option) || option_locked(option);
        text_alpha(row_texts[i], greyed ? GREYED : 0xFF);
        pill = ANIM_PILLS + (option_here(option) ? state >> option & 1 : options[option].has_own) + (i == row ? 2 : 0);
        picture_set(AT_PILLS + i, greyed && page_anims[pill + 4] != -1 ? pill + 4 : pill);
        if (option_locked(option) && page_anims[ANIM_SLASHES] != -1) {
            picture_set(AT_SLASHES + i, ANIM_SLASHES + (i == row));
            sprite_show(page_group, AT_SLASHES + i, TRUE);
        }
    }
    if (page_anims[ANIM_BAR] != -1) {
        func_80054904_main(page_group, AT_BAR, (TEXT_LEFT + BAR_RIGHT) / 2, row_y(row));
    }
    if (row == ROW_OK) {
        text_set(does_text, BLUE("Play with these options\x85"));
    } else {
        option = tabs[tab].first + row;
        if (!option_here(option)) {
            text_set(does_text, options[option].not_here);
        } else if (option_locked(option) || (option == ITEMS && !(state >> ITEMS & 1))) {
            text_set(does_text, TURN_ON);
        } else {
            text_set(does_text, options[option].does);
        }
    }
}

static void tab_open(s32 to, s32 row) {
    s32 i;

    tab = to;
    for (i = 0; i < TABS; i++) {
        picture_set(AT_TABS + i, ANIM_TABS + (i == tab));
        text_set(tab_texts[i], (s32)(u32)(i == tab ? tabs[i].open_name : tabs[i].name));
        text_alpha(tab_texts[i], i == tab ? 0xFF : 0xA0);
    }
    for (i = 0; i < ROWS; i++) {
        s32 there = i < tabs[tab].count;

        text_set(row_texts[i], there ? (s32)(u32)options[tabs[tab].first + i].name : (s32)(u32) "\x0B");
        if (page_anims[ANIM_PILLS] != -1) {
            sprite_show(page_group, AT_PILLS + i, there);
        }
    }
    rows_marks(row);
}

static void page_make(void) {
    s32 i;

    for (i = 0; i < ANIM_END; i++) {
        page_anims[i] = -1;
    }
    box_pictures(page_anims);
    page_anims[ANIM_BAR] = picture_make(PICTURE_PLAIN, 0xF0D0B0FF, 1);
    page_anims[ANIM_LINE] = picture_make(PICTURE_PLAIN, 0xE0CCBCFF, 1);
    for (i = 0; i < 2; i++) {
        page_anims[ANIM_BADGES + i] = picture_make(PICTURE_BADGE, i, DETAIL);
        page_anims[ANIM_TABS + i] = picture_make(PICTURE_TAB, TAB_W << 8 | i, DETAIL);
    }
    for (i = 0; i < 8; i++) {
        page_anims[ANIM_PILLS + i] = picture_make(PICTURE_PILL, i, DETAIL);
    }
    for (i = 0; i < 2; i++) {
        page_anims[ANIM_SLASHES + i] = picture_make(PICTURE_SLASH, i, DETAIL);
    }

    page_group = HuSprGrpCreate(AT_END, 0);
    if (page_group == -1) {
        return;
    }
    box_sprites(page_group, page_anims);
    sprite_set(page_group, AT_BAR, page_anims[ANIM_BAR], BAR_PRIORITY, 0, 0, (BAR_RIGHT - TEXT_LEFT) / 4.0f,
               ROW_STEP / 4.0f);
    sprite_set(page_group, AT_LINE, page_anims[ANIM_LINE], BAR_PRIORITY, PAGE_X, LINE_Y, LINE_W / 4.0f, 0.25f);
    for (i = 0; i < 2; i++) {
        sprite_set(page_group, AT_BADGES + i, page_anims[ANIM_BADGES + i], PILL_PRIORITY,
                   PAGE_X + (i == 0 ? -BADGE_AWAY : BADGE_AWAY), TAB_Y, 1.0f / DETAIL, 1.0f / DETAIL);
    }
    for (i = 0; i < TABS; i++) {
        sprite_set(page_group, AT_TABS + i, page_anims[ANIM_TABS], PILL_PRIORITY,
                   PAGE_X + (i * 2 - (s32)TABS + 1) * TAB_STEP / 2, TAB_Y, 1.0f / DETAIL, 1.0f / DETAIL);
    }
    for (i = 0; i < ROWS; i++) {
        sprite_set(page_group, AT_PILLS + i, page_anims[ANIM_PILLS], PILL_PRIORITY, PILL_X, row_y(i), 1.0f / DETAIL,
                   1.0f / DETAIL);
        sprite_set(page_group, AT_SLASHES + i, page_anims[ANIM_SLASHES], SLASH_PRIORITY, PILL_X, row_y(i),
                   1.0f / DETAIL, 1.0f / DETAIL);
    }
}

// Whether a member of the group has a picture.
static s32 member_made(s32 member) {
    return page_anims[member >= AT_SLASHES ? ANIM_SLASHES
                      : member >= AT_PILLS ? ANIM_PILLS
                      : member >= AT_TABS  ? ANIM_TABS
                                           : ANIM_BAR + member - AT_BAR] != -1;
}

// All but the box.
static void marks_show(s32 shown) {
    s32 i;

    for (i = AT_BAR; i < AT_END; i++) {
        if (member_made(i)) {
            sprite_show(page_group, i, shown);
        }
    }
}

static void texts_make(void) {
    s32 i;

    title_text = text_centred(PAGE_X, TITLE_Y, GREEN("Party Options"), TITLE_SCALE);
    for (i = 0; i < TABS; i++) {
        tab_texts[i] = text_centred(PAGE_X + (i * 2 - (s32)TABS + 1) * TAB_STEP / 2, TAB_Y, tabs[i].name, TAB_SCALE);
    }
    for (i = 0; i <= ROWS; i++) {
        row_texts[i] = text_make(TEXT_LEFT + TEXT_W / 2, row_y(i), TEXT_W, TEXT_H, 1.0f, LIST_TEXT_PRIORITY);
    }
    text_set(row_texts[ROW_OK], (s32)(u32)GREEN("OK"));
    does_text = text_make(PAGE_X - DOES_W * (1.0f - DOES_SCALE) / 2, DOES_Y, DOES_W, TEXT_H, DOES_SCALE,
                          LIST_TEXT_PRIORITY);
    if (does_text != -1) { // MP3's blue is too dark to read here: a lighter one, in this window's own palette alone
        func_8005C060_main(does_text, TEXT_BLUE, 0x60, 0xC0, 0xFF);
    }
}

static void texts_close(void) {
    s32 i;

    text_close(title_text);
    for (i = 0; i < TABS; i++) {
        text_close(tab_texts[i]);
    }
    for (i = 0; i <= ROWS; i++) {
        text_close(row_texts[i]);
    }
    text_close(does_text);
}

// The page until it is left: 0 on OK or Start, -1 on B. It would not open (0) where the board can have none of the
// options; the duels are there always.
static s32 page_run(void) {
    s32 answer = 0;
    s32 frames = 0;
    s32 row = 0;
    s16 held;
    s32 i;

    state = combined_mp1_options(-1);
    if (state >> HERE_SHIFT == 0) {
        return 0;
    }
    func_8010B998_msetup();
    page_make();
    if (page_group != -1) {
        HuAudFXPlay(SOUND_OPEN);
        caption_show(FALSE);
        pictures_behind(TRUE);
        marks_show(FALSE);
        box_move(page_group, page_anims, 0, BOX_FRAMES);
        texts_make();
        marks_show(TRUE);
        for (i = 0; i < TABS - 1 && !(state >> (HERE_SHIFT + tabs[i].first) & ((1 << tabs[i].count) - 1)); i++) {
        }
        tab_open(i, row); // the first with something to turn on
        func_8010D684_msetup(D_8011A948_msetup, &held);
    }
    while (page_group != -1) {
        s32 pad;
        s32 step;

        HuPrcVSleep();
        pad = func_8010D684_msetup(D_8011A948_msetup, &held);
        if ((pad & PAD_START) || ((pad & PAD_A) && row == ROW_OK)) {
            HuAudFXPlay(SOUND_PRESS);
            break;
        }
        if (pad & PAD_B) {
            HuAudFXPlay(SOUND_NO);
            answer = -1;
            break;
        }
        if (pad & PAD_A) {
            s32 option = tabs[tab].first + row;

            if (option_here(option) && !option_locked(option)) {
                HuAudFXPlay(SOUND_PRESS);
                state = combined_mp1_options((state ^ (1 << option)) & ALL_OPTIONS);
                rows_marks(row);
            } else {
                HuAudFXPlay(SOUND_NO);
            }
            continue;
        }
        if (pad & (PAD_L | PAD_Z | PAD_R)) { // the tab before, or the next
            HuAudFXPlay(SOUND_MOVE);
            frames = 0;
            row = 0;
            tab_open((tab + (pad & PAD_R ? 1 : TABS - 1)) % TABS, row);
            continue;
        }
        frames = held & (PAD_UP | PAD_DOWN) ? frames + 1 : 0;
        if (frames > REPEAT_AFTER && (frames - REPEAT_AFTER) % REPEAT_EVERY == 0) {
            pad |= held & (PAD_UP | PAD_DOWN);
        }
        step = pad & PAD_UP ? -1 : pad & PAD_DOWN ? 1 : 0;
        if (step != 0) { // around the ends, past the rows the tab hasn't
            HuAudFXPlay(SOUND_MOVE);
            do {
                row = (row + step + ROWS + 1) % (ROWS + 1);
            } while (row != ROW_OK && row >= tabs[tab].count);
            rows_marks(row);
        }
    }

    if (page_group != -1) {
        HuAudFXPlay(SOUND_CLOSE);
        marks_show(FALSE);
        texts_close();
        box_move(page_group, page_anims, BOX_FRAMES, 0);
        HuSprGrpKill(page_group);
        pictures_behind(FALSE);
        caption_show(TRUE);
    }
    for (i = 0; i < ANIM_END; i++) {
        if (page_anims[i] != -1) {
            HuSprKill(page_anims[i]);
        }
    }
    return answer;
}

// Bonus's step, as MP3's (its mode, then its answer in D_8011AA43), then the page; B on it asks Bonus again. The next
// step's index, the one before on B.
RECOMP_PATCH s16 func_80107E48_msetup(s16 step) {
    while (1) {
        D_8011A882_msetup = MODE_BONUS;
        while (D_8011A882_msetup != 0) {
            HuPrcVSleep();
        }
        D_8011AA43_msetup = D_8011A886_msetup == 0 ? 1 : 0;
        if (D_8011A886_msetup < 0) {
            return step - 1;
        }
        if (page_run() >= 0) {
            return step + 1;
        }
        D_8011A886_msetup = -1; // Bonus comes back as from the step after it
    }
}
