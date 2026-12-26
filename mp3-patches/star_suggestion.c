// The combined program's: the Millennium Star's suggestion in the Party Mode hub (MP3's modesel overlay, 0x77) picks
// among MP1's and MP2's boards too. MP3's own names one of its maps, by rand8, and then, when one character alone has the
// most wins there, that character. Now each guest board has the chance one of MP3's eleven has, with its own name and
// its own wins (board_records.txt, as the castle's green computer shows them). A guest without its ROM is never named.
//
// func_8010CD00_modesel, the hub's choices, is left as it is: these are the small functions its Star calls, in this
// order, for the map it drew: func_8010F204 (the map's name, counted from MSG_MAP), func_8010F214 (its row in the wins)
// and func_8010F234 (which wins, Battle Royal's or Duel's), then func_801077FC with the name, once for each of the two
// messages. Only the Star calls the second and the third; the first and the last also name the maps elsewhere in the
// hub, where func_8010F204 has always been called first, so it is what ends a guest's turn.

#include "patches.h"

#define GAME_MP1 1
#define GAME_MP2 2
#define CHARACTERS 8
#define GUEST_BOARDS_MAX 16

// MP3's maps' names, 0x3127 to 0x3132: its six Battle Royal boards, then its six Duel maps.
#define MSG_MAP 0x3127
#define MSG_MAP_LAST 0x3132
#define ROYAL_MAPS 6
// The names of the maps by the hub's number for them, and how many of those the Star draws from.
#define HUB_MAPS ((const u8*)0x8010F2A0)
#define STAR_MAPS 11
// The wins the Star reads: nine bytes a board, each character's wins and then the next board's games.
#define ROYAL_WINS 0x800CC0E8
#define WINS_ROW 9
#define WINS_ROYAL 1
#define WINS_DUEL 2
// The hub's windows, twelve bytes each, the window's number first.
#define HUB_WINDOW(i) (*(const s16*)(0x80110998 + (i) * 12))

// src/boards.cpp's and src/board_records.cpp's natives (mp3-patches/board_select.c and records.c have their addresses).
s32 combined_board_slot(s32 game, s32 slot, char* text);
void combined_board_counts(s32 guest_id, u8* counts);

u8 rand8(void);
void func_800601BC_main(s16 window, s32 message, s32 slot);

// The guest board being suggested: whether there is one, its name (the window keeps the pointer, so it stays here) and
// its wins, with room to start on a whole row counted from ROYAL_WINS.
static s32 star_guest;
static char star_name[64] __attribute__((aligned(8)));
static u8 star_wins[2 * WINS_ROW];

// The number of a drawn guest board, 0 with one of MP3's own drawn. One rand8 whatever is there, so that a match's
// players stay on the same numbers.
static s32 guest_draw(char* text) {
    u8 slots[GUEST_BOARDS_MAX];
    u8 games[GUEST_BOARDS_MAX];
    s32 game, slot, guest, drawn;
    s32 n = 0;

    for (game = GAME_MP1; game <= GAME_MP2; game++) {
        for (slot = 0; n < GUEST_BOARDS_MAX && (guest = combined_board_slot(game, slot, text)) >= 0; slot++) {
            if (guest > 0) {
                games[n] = game;
                slots[n++] = slot;
            }
        }
    }
    drawn = (rand8() * (STAR_MAPS + n)) >> 8;
    return drawn < n ? combined_board_slot(games[drawn], slots[drawn], text) : 0;
}

RECOMP_PATCH s32 func_8010F204_modesel(s32 map) {
    star_guest = 0;
    return HUB_MAPS[map];
}

RECOMP_PATCH s32 func_8010F214_modesel(s32 map) {
    static char text[256] __attribute__((aligned(8)));
    u8 counts[1 + CHARACTERS];
    const char* from = text;
    char* at = star_name;
    s32 name = HUB_MAPS[map];
    s32 i, row;

    star_guest = guest_draw(text);
    if (star_guest == 0) {
        return name < ROYAL_MAPS ? name : name - ROYAL_MAPS;
    }
    // Its name out of its board select text, where 0x0F starts its look and 0x16 ends it: the Star's messages have the
    // look themselves.
    *at++ = 0x0B;
    while (*from != 0 && *from != 0x0F) {
        from++;
    }
    if (*from != 0) {
        from++;
    }
    while (*from != 0 && *from != 0x16 && at < star_name + sizeof(star_name) - 1) {
        *at++ = *from++;
    }
    *at = 0;

    combined_board_counts(star_guest, counts);
    row = ((u32)star_wins - ROYAL_WINS + WINS_ROW - 1) / WINS_ROW;
    for (i = 0; i < CHARACTERS; i++) {
        ((u8*)(ROYAL_WINS + row * WINS_ROW))[i] = counts[1 + i];
    }
    return row;
}

RECOMP_PATCH s32 func_8010F234_modesel(s32 map) {
    return star_guest != 0 || HUB_MAPS[map] < ROYAL_MAPS ? WINS_ROYAL : WINS_DUEL;
}

RECOMP_PATCH void func_801077FC_modesel(s32 window, s8 slot, s32 message) {
    if (star_guest != 0 && message >= MSG_MAP && message <= MSG_MAP_LAST) {
        message = (s32)(u32)star_name;
    }
    func_800601BC_main(HUB_WINDOW(window), message, slot);
}
