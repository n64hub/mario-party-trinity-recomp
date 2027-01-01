// The winner's cheer in Rock, Paper, Mario (#1084). The Mario and the Peach out of its pipes speak by fixed sounds,
// 0x103 and 0x105 as they win and 0x111 and 0x113 as they go, and a duellist's own lines are those same sounds: 0x103
// and their character. With someone else in Mario's or Peach's slot one number has two speakers. The fixed ones call
// func_8007975C; a player's line comes here, where src/combined.cpp gives it the number their stand-in's sound has
// meanwhile (docs/characters.md).
#include "patches.h"

// src/combined.cpp's: the sound that plays a player's line, `sound` itself but where it was moved.
s32 combined_voice(s32 sound);
__asm__(".globl combined_voice\n combined_voice = 0x8F001034\n");

#define SOUNDS_ON (*(u16*)0x800CD522)
#define CHARACTER(player) (((u8*)0x800FD2C4)[(player) * 0x34])

s32 func_8007975C_7A35C(s16 id, s16 player);

// Plays a player's line: the line's first sound (Mario's) and their character. MP2's own but for combined_voice.
RECOMP_PATCH s32 func_800797DC_7A3DC(s32 line, s16 player) {
    if (SOUNDS_ON == 0) {
        return 0;
    }
    return (s16)func_8007975C_7A35C(combined_voice(line + CHARACTER(player)), player);
}
