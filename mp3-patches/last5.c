// The combined program's: an MP2 board's Last 5 Turns, MP2's own (its overlay 0x40), played from an MP3 party in place of
// MP3's (its overlay 0x51). tools/build.sh adds this file to MP3's patches for the combined program only.
//
// MP3's board calls its Last 5 Turns (MBOvlCall(0x51, 0, 0x192)) at the end of the round five turns before the last,
// with its screen wiped to black, on every board, an MP2 one too; it plays the Millennium Star's or Bowser's scene,
// gives a player 10 coins, and leaves by omOvlReturnEx(1) to the board, which loads again and starts its song. MP2's
// board calls its own at the same point: the land's Toad (Baby Bowser in Bowser Land) on the land's stage, and a guest
// (Koopa, Whomp, or Bowser in Bowser Land) who picks a winner and gives that player a 10-coin present. On an MP2 board
// that one plays instead, in MP2 (src/combined.cpp, combined_mp2_last5) with MP3's players, coins and Stars in, and what
// it moved comes back as each player's change of coins and Stars, given here by MP3's own rules: coins by
// MBPlayerCoinAdd (0 to 999, the coin record), Stars 0 to 99. Then back to the board as MP3's own leaves. Where MP2 is
// not there, or the board is not MP2's, MP3's own plays.

#include "patches.h"
#include "game/board.h"
#include "game/gamework_data.h"
#include "overlays/ovl_80_shared_board/105D50.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/ECA50.h"

// The native (src/combined.cpp), at an address of its own past MP3's patches/syms.ld: plays MP2's Last 5 Turns on the
// party's MP2 board and leaves each player's change of coins, then of Stars, in changes; turns the party's (current
// turn << 8 | its turns). 0 if it was not played (no MP2, or not on an MP2 board), and nothing changed.
s32 combined_mp2_last5(s16* changes, s32 turns);
__asm__(".globl combined_mp2_last5\n combined_mp2_last5 = 0x8F000F98\n");

// MP3's own's copy of the board (its bss's first byte: written, never read).
#define LAST5_BOARD (*(u8*)0x80107550)

void func_80107358_last5(void);
void func_801073B0_last5(void);
void func_80107178_last5(void);
void func_801072FC_last5(omObjData* obj);

RECOMP_PATCH void func_801059A0_last5(void) {
    s16 changes[8];
    s32 i, stars;

    omInitObjMan(0x32, 0x32);
    if (combined_mp2_last5(changes, (GwSystem.current_turn << 8) | GwSystem.total_turns)) {
        for (i = 0; i < 4; i++) {
            MBPlayerCoinAdd(i, changes[i]);
            stars = GwPlayer[i].star + changes[4 + i];
            GwPlayer[i].star = stars < 0 ? 0 : stars > 99 ? 99 : stars;
        }
        omOvlReturnEx(1);
        return;
    }
    // MP3's own, as it was.
    LAST5_BOARD = GwSystem.current_board_index;
    func_801073B0_last5();
    func_80107358_last5();
    func_800D95C4_shared_board(1000.0f);
    func_8005A6B0_main();
    func_800F453C_shared_board();
    func_800F7108_shared_board();
    for (i = 0; i < 4; i++) {
        MBStatusPosSet(i, 30, -50);
    }
    omAddPrcObj(func_80107178_last5, 0x300, 0x2000, 0);
    omAddObj(0x1000, 0, 0, -1, func_801072FC_last5);
}
