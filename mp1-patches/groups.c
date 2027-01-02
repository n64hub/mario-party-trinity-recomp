// Who has which instrument in Mario Bandstand. A 4-player minigame's players are dealt their groups by chance as MP1's
// rules start (overlay 0x6F's func_800F9E64), and in Mario Bandstand the group is the instrument. The new characters have
// a left drumstick and a violin of their own there (docs/characters.md), in place of the one file each that the game
// loads, so they can only be put there once it is known who drums and who has the violin.
#include "patches.h"

// src/combined.cpp's: the players have their groups, and nobody is loaded yet.
void combined_groups_dealt(void);
__asm__(".globl combined_groups_dealt\n combined_groups_dealt = 0x8F00103C\n");

// The byte and the bit of a minigame, -1 the one to be played.
void func_80059354(s16 minigame, s16* byte, s16* bit);

#define MINIGAMES_PLAYED ((u8*)0x800ED112)

// Notes a minigame as played. The rules' start notes -1 straight after the groups, whether they are shown or skipped;
// nothing else does.
RECOMP_PATCH void func_800593AC(s16 minigame) {
    s16 byte, bit;

    func_80059354(minigame, &byte, &bit);
    MINIGAMES_PLAYED[byte] |= 1 << bit;
    if (minigame == -1) {
        combined_groups_dealt();
    }
}
