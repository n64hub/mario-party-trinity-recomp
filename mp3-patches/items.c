// The combined program's: a board's prizes leave out the items it can't use. tools/build.sh adds this file to MP3's
// patches for the combined program only.
//
// What a guest board can't use (mp3-patches/boards.c's combined_item_mask): the Koopa Kard where it has no bank, the
// Cellular Shopper where it has no shop, the Skeleton Key where it has no gate a key opens, the Lamps (Lucky and Magic)
// where its Star doesn't move (one Star space), and the Bowser Bomb (mp3-patches/bowser_bomb.c) off MP2's boards. MP3's
// own boards hand out all of MP3's items, and never the Bomb. MP2's Item minigames' prizes are MP2's, which
// src/combined.cpp's item_sets changes the same way (src/boards.cpp's combined_boards_item_mask, the same mask).
//
// MP3 hands items out from tables in its board overlay (ovl_80_shared_board) and its host's (Chilly Waters), which a
// guest board rewrites at its setup (combined_items_setup, from boards.c's guest_object_setup), each time the board is
// made: the overlays are read afresh from the ROM at each load, so MP3's own boards always find them as they were.
//   - The Item space's boxes, Toad's and Baby Bowser's (10AD50.c's D_80101A20, D_80101A40, D_80101A50, each picked at
//     random): an item left out takes the place of the next one in its list the board can use, so it is never picked
//     and the rest share its chance.
//   - The computer's Item minigame, skipped (10C230.c's D_80101C2C, with D_80101C4C its message and D_80101C8C the
//     chances): the same, with the message of the item that takes its place.
//   - The hidden Item Block (10C230.c's D_80101E70, item and chance out of 100 so far): the same, the chance going to
//     the one after it.
//   - The shops (Chilly Waters' D_8011E0A0, two shopkeepers' five stocks, each ended by -1): the item is taken out and
//     the rest move up.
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
#define ITEM_GAME 0x11 // mbGameMode after an Item space's minigame: the board, made again, gives its prize

extern s32 D_80101A20_shared_board[8];
extern s32 D_80101A40_shared_board[4];
extern s32 D_80101A50_shared_board[9];
extern u16 D_80101C2C_shared_board[2][8];
extern s32 D_80101C4C_shared_board[2][8];
extern u8 D_80101E70_shared_board[6][2];
extern s8 D_8011E0A0_ChillyWaters[2][5][7];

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

static void shop_fix(u32 mask) {
    s32 s;
    s32 t;
    s32 i;
    s32 j;

    for (s = 0; s < 2; s++) {
        for (t = 0; t < 5; t++) {
            s8* stock = D_8011E0A0_ChillyWaters[s][t];

            for (i = 0, j = 0; i < 7 && stock[i] != -1; i++) {
                if (!masked(mask, stock[i])) {
                    stock[j++] = stock[i];
                }
            }
            for (; j < 7 && j < i + 1; j++) {
                stock[j] = -1;
            }
        }
    }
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

    if (mask == 0) {
        return;
    }
    list_fix(mask, D_80101A20_shared_board, ARRAY_COUNT(D_80101A20_shared_board));
    list_fix(mask, D_80101A40_shared_board, ARRAY_COUNT(D_80101A40_shared_board));
    list_fix(mask, D_80101A50_shared_board, ARRAY_COUNT(D_80101A50_shared_board));
    com_game_fix(mask);
    block_fix(mask);
    shop_fix(mask);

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
    }
    return MBItemFind(playerNo, -1);
}
