// The combined program's: MP2's Chance Time scene (MP2's overlay 0x34), played from an MP3 party. Its ! space's on an
// MP2 board (mp3-patches/boards.c), and Bowser's, with Bowser hosting as his Bowser space sends it there: from his space
// on an MP2 board, and for the Bowser Bomb on a board with no Baby Bowser for Bowser to appear from
// (mp3-patches/bowser_bomb.c). And MP2's Bowser space scene (its overlay 0x53), an MP2 board's Bowser space's, the same
// way (mp2_scene). tools/build.sh adds this file to MP3's patches for the combined program only.
//
// MP3's screen fades out, src/combined.cpp plays the scene in MP2 as it plays MP2's minigames (MP3's players, coins and
// Stars in, the one who landed, or the bomb's holder, as the one on the space), and what it moved comes back as each player's change of coins
// and Stars, given or taken here by MP3's own rules: coins by MBPlayerCoinAdd (0 to 999, the coin record), Stars 0 to
// 99. The status boxes read both from GwPlayer each frame.

#include "patches.h"
#include "game/board.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/wipe.h"
#include "overlays/ovl_80_shared_board/105D50.h"

// The native (src/combined.cpp), at an address of its own past MP3's patches/syms.ld: plays it with player as the one
// on the space, Bowser hosting if bowser, and leaves each player's change of coins, then of Stars, in changes. 0 if MP2
// is not there to play it.
s32 combined_chance_time(s32 player, s16* changes, s32 bowser);
__asm__(".globl combined_chance_time\n combined_chance_time = 0x8F000F0C\n");

// And an MP2 board's Bowser space: MP2's own scene of it (its overlay 0x53), his roulette and his Chance Time after it
// where it lands there, player as the one on the space. 0 if it was not played, else 0x100 with the roulette's outcome
// in the low byte (MP2's: 0 Coins for Bowser, 1 Coin Potluck, 2 Chance Time, 3 Revolution, 4 Appearing Act, 5
// Multiplying Toads), and 0x200 for Bowser at the turn's end (the Appearing Act's). Coins and Stars as Chance Time's.
s32 combined_bowser_space(s32 player, s16* changes);
__asm__(".globl combined_bowser_space\n combined_bowser_space = 0x8F000F60\n");

// MP2's Chance Time (scene 0) or Bowser space (1) for player holder, Bowser's Chance Time if bowser, from a board
// process: what the native returned, 0 if it was not played, and nothing changed.
static s32 mp2_scene(s32 scene, s32 holder, s32 bowser) {
    s16 changes[8];
    s32 played;
    s32 i, stars;

    WipeCreateOut(0, 0x10);
    HuPrcSleep(0x11);
    played = scene ? combined_bowser_space(holder, changes) : combined_chance_time(holder, changes, bowser);
    if (played) {
        for (i = 0; i < 4; i++) {
            MBPlayerCoinAdd(i, changes[i]);
            stars = GwPlayer[i].star + changes[4 + i];
            GwPlayer[i].star = stars < 0 ? 0 : stars > 99 ? 99 : stars;
        }
    }
    WipeCreateIn(0, 0x10);
    HuPrcSleep(0x11);
    return played;
}

// MP2's Chance Time for player holder, Bowser's if bowser, from a board process. 0 if it was not played, and nothing
// changed.
s32 combined_mp2_chance_time(s32 holder, s32 bowser) {
    return mp2_scene(0, holder, bowser);
}

// MP2's Bowser space for player, from a board process: combined_bowser_space's value.
s32 combined_mp2_bowser_space(s32 player) {
    return mp2_scene(1, player, 1);
}

// Bowser's, for the Bowser Bomb.
s32 combined_bowser_chance_time(s32 holder) {
    return combined_mp2_chance_time(holder, 1);
}
