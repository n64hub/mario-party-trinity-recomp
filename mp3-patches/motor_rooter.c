// Motor Rooter (overlay 0x36): Peach and Daisy sit further forward in their shells, their hair inside the rim (issue
// 993).
//
// A rider is a model in the middle of a Koopa shell of a narrower opening, the back of it straight. Peach's hair, and
// Daisy's, hangs down their backs wider than the opening is there, so its corners come through the shell's rim and
// back, in the usual clothes and in a costume alike, and the race is seen from right behind them. Four units of the
// scene further forward it all goes down inside the shell, in every frame of both motions they sit in, and their arms
// still meet the front of it.
//
// func_8010BDE4_motor_rooter is the game's of a rider's next motion, called as they sit down, as the race starts, and
// as it ends: here it also moves the two, by their model's own matrix, while the motion is one of the sitting ones.

#include "patches.h"
#include "game/gamework_data.h"
#include "game/hmfman.h"
#include "game/object.h"

// The motions of a rider's model in the shell: waiting and driving, and being off.
#define SIT 0x26
#define SIT_START 0x27

// TEST: which is right, before the model's scale (.2) or after
#define FORWARD_PEACH 20.0f
#define FORWARD_DAISY 4.0f

typedef struct Rider {
    omObjData* obj; // work[1] is the player's number
    char unk_04[0x2E];
    s8 change; // the motion is to be set
    char unk_33;
    s16 motion;
} Rider;

// mp3-patches/boards.c's: whether chr is played by one of Party Extras', of another build.
s32 is_extra(s32 chr);

RECOMP_PATCH void func_8010BDE4_motor_rooter(Rider* rider, s16 motion, s8 change) {
    s32 chr = GwPlayer[rider->obj->work[1]].chr;
    f32 forward = 0.0f;

    rider->change = change;
    rider->motion = motion;

    // @recomp The two princesses forward, as long as they sit.
    if ((motion == SIT || motion == SIT_START) && !is_extra(chr)) {
        forward = chr == 2 ? FORWARD_PEACH : chr == 7 ? FORWARD_DAISY : 0.0f;
    }
    HmfModelData[rider->obj->model[0]].mtx[14] = forward;
}
