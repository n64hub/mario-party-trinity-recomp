// A song's bank asked for before the song has one (#1065). MP2 finds the sound a music channel plays (func_8009F780, by
// func_80011738) in the bank at the song's player + 0x20, which the audio thread sets with the song's first audio frame.
// Until then it is NULL, and the player already says it is playing. Move to the Music asks at every frame of its own
// from its first on, so it can ask in between: a console reads whatever is at address 0 and goes on, and here that is
// no memory and the program stops. So no bank yet is no sound of it, -1, which is what the function says for a sound
// the bank hasn't got; the next frame asks again.
#include "patches.h"

typedef struct ChannelSound {
    s32 program; // what the bank lists
    s32 rest[3];
} ChannelSound;

RECOMP_PATCH s32 func_8009F780_A0380(u8* player, u8 channel) {
    const u8* bank = *(const u8**)(player + 0x20);
    s32 program = (*(ChannelSound**)(player + 0x60))[channel].program;
    s32 i;

    if (bank == NULL) {
        return -1;
    }
    for (i = 0; i < *(const s16*)bank; i++) {
        if (*(const s32*)(bank + 0xC + i * 4) == program) {
            return i;
        }
    }
    return -1;
}
