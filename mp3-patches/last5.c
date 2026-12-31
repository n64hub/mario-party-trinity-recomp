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
// MBPlayerCoinAdd (0 to 999, the coin record), Stars 0 to 99. Then back to the board as MP3's own leaves.
//
// MP1's board calls its own (its overlay 0x3F) at the same point too: Koopa Troopa comes out on the board's stage,
// reads the standings and says who he thinks will win. It gives nothing. On an MP1 board that one or MP3's plays, one as likely as the
// other (docs/decisions.md 129), by the party's own dice, which every player online has the same. Where the guest is not
// there, or the board is MP3's, MP3's own plays.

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
__asm__(".globl combined_mp2_last5\n combined_mp2_last5 = 0x8F000F9C\n");

// The native that plays one of MP1's board scenes (chance_time.c). For this one, player is which of the two was drawn: 1
// MP1's, 0 MP3's (COMBINED_MP1_LAST5 has its own way, for tests). 0 if it was not played.
s32 combined_mp1_scene(s32 scene, s32 player, s16* changes, s32 turns);
s32 combined_board_mp1(void); // boards.c's
#define MP1_LAST5 0x3F
void func_8004A950_main(void); // stops the song

// MP3's own's copy of the board (its bss's first byte: written, never read).
#define LAST5_BOARD (*(u8*)0x80107550)

void func_80107358_last5(void);
void func_801073B0_last5(void);
void func_80107178_last5(void);
void func_801072FC_last5(omObjData* obj);

RECOMP_PATCH void func_801059A0_last5(void) {
    s16 changes[8];
    s32 i, stars, turns = (GwSystem.current_turn << 8) | GwSystem.total_turns;

    omInitObjMan(0x32, 0x32);
    if (combined_mp2_last5(changes, turns)) {
        for (i = 0; i < 4; i++) {
            MBPlayerCoinAdd(i, changes[i]);
            stars = GwPlayer[i].star + changes[4 + i];
            GwPlayer[i].star = stars < 0 ? 0 : stars > 99 ? 99 : stars;
        }
        omOvlReturnEx(1);
        return;
    }
    if (combined_board_mp1() && combined_mp1_scene(MP1_LAST5, rand8() & 1, changes, turns)) {
        // It played a song of its own, with the board's held under it: that one starts over, as after MP3's own.
        func_8004A950_main();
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
