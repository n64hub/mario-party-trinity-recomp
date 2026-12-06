// The combined program's: Bowser's Chance Time, MP2's Chance Time scene with Bowser hosting (MP2's overlay 0x34, as
// his Bowser space sends it there), played from an MP3 party. It was the Bowser Bomb's off MP2's boards, which no longer
// hand the Bomb out; it stays for MP2's boards' own Chance Time. tools/build.sh adds this file to MP3's patches for the
// combined program only.
//
// MP3's screen fades out, src/combined.cpp plays the scene in MP2 as it plays MP2's minigames (MP3's players, coins and
// Stars in, the bomb's holder as the one on the space), and what it moved comes back as each player's change of coins
// and Stars, given or taken here by MP3's own rules: coins by MBPlayerCoinAdd (0 to 999, the coin record), Stars 0 to
// 99. The status boxes read both from GwPlayer each frame.

#include "patches.h"
#include "game/board.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/wipe.h"
#include "overlays/ovl_80_shared_board/105D50.h"

// The native (src/combined.cpp), at an address of its own past MP3's patches/syms.ld: plays it with player as the one
// on the space, and leaves each player's change of coins, then of Stars, in changes. 0 if MP2 is not there to play it.
s32 combined_chance_time(s32 player, s16* changes);
__asm__(".globl combined_chance_time\n combined_chance_time = 0x8F000F0C\n");

// Bowser's Chance Time for player holder, from a board process. 0 if it was not played, and nothing changed.
s32 combined_bowser_chance_time(s32 holder) {
    s16 changes[8];
    s32 played;
    s32 i, stars;

    WipeCreateOut(0, 0x10);
    HuPrcSleep(0x11);
    played = combined_chance_time(holder, changes);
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
