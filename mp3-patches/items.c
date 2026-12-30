// The combined program's: a board's prizes leave out the items it can't use. tools/build.sh adds this file to MP3's
// patches for the combined program only.
//
// What a guest board can't use (mp3-patches/boards.c's combined_item_mask): the Koopa Kard where it has no bank, the
// Cellular Shopper where it has no shop, the Skeleton Key where it has no gate a key opens, the Lamps (Lucky and Magic)
// where its Star doesn't move (one Star space). MP3's own boards hand out all of MP3's items. MP2's Item minigames'
// prizes are MP2's, which src/combined.cpp's item_sets changes the same way (src/boards.cpp's combined_boards_item_mask,
// the same mask): its Bowser Bomb (mp3-patches/bowser_bomb.c) is one of them on every board, and in none of MP3's
// tables; a party that has it off (boards.c's NO_BOMB) leaves it out there alone.
//
// MP3 hands items out from tables in its board overlay (ovl_80_shared_board) and its host's (Chilly Waters), which a
// guest board rewrites at its setup (combined_items_setup, from boards.c's guest_object_setup), each time the board is
// made: the overlays are read afresh from the ROM at each load, so MP3's own boards always find them as they were.
//   - The Item space's boxes, Toad's and Baby Bowser's (10AD50.c's D_80101A20, D_80101A40, D_80101A50, each picked at
//     random): an item left out takes the place of the next one in its list the board can use, so it is never picked
//     and the rest share its chance.
//   - What Toad and Baby Bowser do at an Item space (10AD50.c's D_80101AE0, D_80101AF8, a function an outcome): each has
//     one that gives Skeleton Keys, three or as many as the hand holds, from no list. Where they are left out, his other
//     one of a single kind takes its place, with its own words: Toad's Mushrooms, Baby Bowser's Warp Blocks (#913).
//   - The computer's Item minigame, skipped (10C230.c's D_80101C2C, with D_80101C4C its message and D_80101C8C the
//     chances): the same, with the message of the item that takes its place.
//   - The hidden Item Block (10C230.c's D_80101E70, item and chance out of 100 so far): the same, the chance going to
//     the one after it.
//   - The shops (Chilly Waters' D_8011E0A0, two shopkeepers' five stocks, each ended by -1): the item is taken out and
//     the rest move up. Each stock's menu is a message of its own with the items and prices written in it, so the
//     item's line is taken out of it as it is shown (combined_shop_menu): the row chosen is the row bought.
//   - The shops' Item Bag (Chilly Waters' D_8011E164, a list a shopkeeper): the same as the Item space's boxes.
// An Item minigame's prize (MP3's own, in its overlay, or MP2's, src/combined.cpp's) is given when the board is back
// (10C230.c's MBMain, its case 0x11: the item in the player's bonusCoin): one the board can't use is changed there.

#include "patches.h"
#include "game/board.h"
#include "overlays/ovl_80_shared_board/101840.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/F5070.h"
#include "overlays/ovl_80_shared_board/F5E80.h"

// mp3-patches/boards.c's: the items (a bit for each) the board played can't use.
u32 combined_item_mask(void);

// src/combined.cpp's: the coins an MP1 Item minigame left player to be paid, 0 for none.
s32 combined_item_coins(s32 player);
__asm__(".globl combined_item_coins\n combined_item_coins = 0x8F000FA4\n");

#define BOMB_ID 20
#define LAST_ITEM 2    // a hand's
#define ITEM_GAME 0x11 // mbGameMode after an Item space's minigame: the board, made again, gives its prize

extern s32 D_80101A20_shared_board[8];
extern s32 D_80101A40_shared_board[4];
extern s32 D_80101A50_shared_board[9];
extern void (*D_80101AE0_shared_board[6])(void);
extern void (*D_80101AF8_shared_board[6])(void);
extern u16 D_80101C2C_shared_board[2][8];
extern s32 D_80101C4C_shared_board[2][8];
extern u8 D_80101E70_shared_board[6][2];
extern s8 D_8011E0A0_ChillyWaters[2][5][7];
extern u8 D_8011E164_ChillyWaters[2][10];

void* func_800364DC_main(void*);  // a message's text by its number, to be freed
void func_800365E8_main(void*);

static s32 masked(u32 mask, s32 item) {
    return item >= 0 && item < 32 && (mask & (1u << item)) != 0;
}

// The first item from list[i] on (around) that the board can use, its index; -1 none.
static s32 next_allowed_s32(u32 mask, s32* list, s32 n, s32 i) {
    s32 k;

    for (k = 1; k < n; k++) {
        if (!masked(mask, list[(i + k) % n])) {
            return (i + k) % n;
        }
    }
    return -1;
}

static void list_fix(u32 mask, s32* list, s32 n) {
    s32 i;
    s32 j;

    for (i = 0; i < n; i++) {
        if (masked(mask, list[i])) {
            j = next_allowed_s32(mask, list, n, i);
            list[i] = j >= 0 ? list[j] : ITEM_MUSHROOM;
        }
    }
}

// The Item space's outcomes that give Skeleton Keys alone: Toad's and Baby Bowser's.
#define TOAD_KEYS 2
#define TOAD_MUSHROOMS 5
#define BABY_BOWSER_KEYS 3
#define BABY_BOWSER_WARP_BLOCKS 4

static void outcome_fix(u32 mask) {
    if (masked(mask, ITEM_SKELETON_KEY)) {
        D_80101AE0_shared_board[TOAD_KEYS] = D_80101AE0_shared_board[TOAD_MUSHROOMS];
        D_80101AF8_shared_board[BABY_BOWSER_KEYS] = D_80101AF8_shared_board[BABY_BOWSER_WARP_BLOCKS];
    }
}

static void com_game_fix(u32 mask) {
    s32 r;
    s32 i;
    s32 k;

    for (r = 0; r < 2; r++) {
        for (i = 0; i < 8; i++) {
            if (!masked(mask, D_80101C2C_shared_board[r][i])) {
                continue;
            }
            for (k = 1; k < 8; k++) {
                if (!masked(mask, D_80101C2C_shared_board[r][(i + k) % 8])) {
                    break;
                }
            }
            if (k < 8) {
                D_80101C2C_shared_board[r][i] = D_80101C2C_shared_board[r][(i + k) % 8];
                D_80101C4C_shared_board[r][i] = D_80101C4C_shared_board[r][(i + k) % 8];
            }
        }
    }
}

// The hidden Item Block's: an item's chance is its own number less the one before it, so the item after a left-out one
// takes the left-out one's place (and so its chance) by taking its item; past the last, the one before.
static void block_fix(u32 mask) {
    s32 n = ARRAY_COUNT(D_80101E70_shared_board);
    s32 i;
    s32 k;

    for (i = 0; i < n; i++) {
        if (!masked(mask, D_80101E70_shared_board[i][0])) {
            continue;
        }
        for (k = i + 1; k < n && masked(mask, D_80101E70_shared_board[k][0]); k++) {
        }
        if (k == n) {
            for (k = i - 1; k >= 0 && masked(mask, D_80101E70_shared_board[k][0]); k--) {
            }
        }
        if (k >= 0) {
            D_80101E70_shared_board[i][0] = D_80101E70_shared_board[k][0];
        }
    }
}

static u8 shop_rows_out[2][5]; // the rows (a bit for each) taken out of each stock, for its menu

static void shop_fix(u32 mask) {
    s32 s;
    s32 t;
    s32 i;
    s32 j;

    for (s = 0; s < 2; s++) {
        for (t = 0; t < 5; t++) {
            s8* stock = D_8011E0A0_ChillyWaters[s][t];

            shop_rows_out[s][t] = 0;
            for (i = 0, j = 0; i < 7 && stock[i] != -1; i++) {
                if (masked(mask, stock[i])) {
                    shop_rows_out[s][t] |= 1 << i;
                } else {
                    stock[j++] = stock[i];
                }
            }
            for (; j < i; j++) {
                stock[j] = -1;
            }
        }
    }
}

// The shops' Item Bag: as list_fix, for its list of bytes.
static void bag_fix(u32 mask) {
    s32 n = ARRAY_COUNT(D_8011E164_ChillyWaters[0]);
    s32 s;
    s32 i;
    s32 k;

    for (s = 0; s < 2; s++) {
        u8* bag = D_8011E164_ChillyWaters[s];

        for (i = 0; i < n; i++) {
            if (masked(mask, bag[i])) {
                for (k = 1; k < n && masked(mask, bag[(i + k) % n]); k++) {
                }
                bag[i] = k < n ? bag[(i + k) % n] : ITEM_MUSHROOM;
            }
        }
    }
}

// A shop's menu without the rows shop_fix took out of its stock, for the window that shows message msg on a guest
// board (boards.c's guest_line); msg as it is where it is no such menu or its stock is whole. The menus are the
// messages 0x3B05 on (the Koopa's) and 0x3D05 on (Baby Bowser's), one a stock: a question, then a line a row, each
// with a choice's mark (0x0C), the items first. The rows of items that cost more than 5 coins each start with an
// insert, 0x11 on in their order, which the shop (MB1Ev_ShopMasu) fills with the gray of one the player can't pay for,
// counting the stock's own such rows: a line taken out with one moves those after it one down.
#define SHOP_MENU_KOOPA 0x3B05
#define SHOP_MENU_BABY_BOWSER 0x3D05
#define MENU_ROW 0x0C
#define MENU_INSERT 0x11
#define MENU_INSERTS 5
static char shop_menu_text[512] __attribute__((aligned(8)));

s32 combined_shop_menu(s32 msg) {
    s32 s = msg >= SHOP_MENU_BABY_BOWSER;
    s32 t = msg - (s ? SHOP_MENU_BABY_BOWSER : SHOP_MENU_KOOPA);
    u32 n = 0;
    s32 row = 0;
    s32 inserts_out = 0;
    u8* text;
    u8* in;

    if (t < 0 || t >= 5 || shop_rows_out[s][t] == 0) {
        return msg;
    }
    text = func_800364DC_main((void*)msg);
    if (text == NULL) {
        return msg;
    }
    for (in = text; *in != 0;) {
        u8* end = in;
        s32 is_row = 0;
        s32 inserts = 0;

        while (*end != 0 && (end == in || end[-1] != 0x0A)) {
            is_row |= *end == MENU_ROW;
            inserts += *end >= MENU_INSERT && *end < MENU_INSERT + MENU_INSERTS;
            end++;
        }
        if (is_row && row < 7 && (shop_rows_out[s][t] & (1 << row))) {
            inserts_out += inserts;
        } else {
            for (; in < end && n < sizeof(shop_menu_text) - 1; in++) {
                s32 insert = *in >= MENU_INSERT && *in < MENU_INSERT + MENU_INSERTS;

                shop_menu_text[n++] = insert ? *in - inserts_out : *in;
            }
        }
        row += is_row;
        in = end;
    }
    shop_menu_text[n] = 0;
    func_800365E8_main(text);
    return (s32)shop_menu_text;
}

// An item the board can't use, as one it can, for a prize already won: a draw of the Item space's Toad box (as
// list_fix leaves it, so one the board can use).
static s32 prize_instead(u32 mask) {
    s32 item = D_80101A20_shared_board[MBRand((f32)ARRAY_COUNT(D_80101A20_shared_board))];

    return masked(mask, item) ? ITEM_MUSHROOM : item;
}

void combined_items_setup(void) {
    u32 mask = combined_item_mask();
    s32 p = GwSystem.current_player_index;
    s16 prize;

    // An MP1 1-player minigame has no item (-1), and MBMain puts it in the hand's empty place all the same. A hand can be
    // full only on a board without items, whose Mini-Game spaces play for coins (boards.c's guest_mini_game): MP3 would
    // write past it, so it puts the last item back in its own place (MBItemFindEmpty).
    if (mbGameMode == ITEM_GAME && GwPlayer[p].bonusCoin == -1 && MBItemFind(p, -1) == -1) {
        GwPlayer[p].bonusCoin = GwPlayer[p].itemNo[LAST_ITEM];
    }
    shop_fix(mask); // with no item left out too, so the menus are whole again after a board that had some
    if (mask == 0) {
        return;
    }
    list_fix(mask, D_80101A20_shared_board, ARRAY_COUNT(D_80101A20_shared_board));
    list_fix(mask, D_80101A40_shared_board, ARRAY_COUNT(D_80101A40_shared_board));
    list_fix(mask, D_80101A50_shared_board, ARRAY_COUNT(D_80101A50_shared_board));
    outcome_fix(mask);
    com_game_fix(mask);
    block_fix(mask);
    bag_fix(mask);

    prize = GwPlayer[p].bonusCoin;
    if (mbGameMode == ITEM_GAME && masked(mask, prize)) {
        GwPlayer[p].bonusCoin = prize_instead(mask);
    }
}

// An MP1 Item minigame's coins (src/combined.cpp's combined_item_coins), paid as the board, back, gives an Item
// minigame's prize: MBMain's case 0x11 finds the player a slot here, puts the item in it (none for MP1's, bonusCoin
// -1), then waits 30 frames, as a blue space does after its coins. So the coins are paid here, as a space pays them:
// the number over the player and the coins counted onto the player's, with their sound (MBPlayerCoinAdd's 0 to 999,
// the Coin Star's most held raised). A loss shows only what the player had. The board's other calls of it pass
// CUR_PLAYER or come in other modes.
RECOMP_PATCH s32 MBItemFindEmpty(s32 playerNo) {
    s32 coins;
    s32 empty;

    if (playerNo == CUR_PLAYER) {
        playerNo = GwSystem.current_player_index;
    } else if (mbGameMode == ITEM_GAME && playerNo == GwSystem.current_player_index) {
        coins = combined_item_coins(playerNo);
        if (coins < -GwPlayer[playerNo].coin) {
            coins = -GwPlayer[playerNo].coin;
        }
        if (coins != 0) {
            MBCoinChangeCreate(playerNo, coins);
            MBCoinTakeCreate(playerNo, coins);
        }
        empty = MBItemFind(playerNo, -1);
        return empty == -1 ? LAST_ITEM : empty;
    }
    return MBItemFind(playerNo, -1);
}
