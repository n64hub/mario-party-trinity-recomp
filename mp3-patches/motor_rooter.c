// Motor Rooter (overlay 0x36): Peach and Daisy sit further forward in their shells, their hair inside the rim (issue
// 993).
//
// A rider is a model in the middle of a Koopa shell of a narrower opening, the back of it straight. Peach's hair, and
// Daisy's, hangs down their backs wider than the opening is there, so its corners come through the shell's rim and
// back, in the usual clothes and in a costume alike, and the race is seen from right behind them. Four units of the
// scene further forward it all goes down inside the shell, in every frame of both motions they sit in, and their arms
// still meet the front of it.
//
// The game makes the rider's model's own matrix anew in every frame of the race, a roll alone (func_8010AF0C). Its
// steps run in the order of a number of theirs, 0 to 9, and func_8010BCD0, which plays the rider's motion, is a 9, the
// last: so the two are moved there, written out in C, by the same matrix.

#include "patches.h"
#include "game/gamework_data.h"
#include "game/hmfman.h"
#include "game/object.h"
#include "game/pause.h"
#include "overlays/minigame.h"
#include "variables.h"

// The motions of a rider's model in the shell: driving and as the race starts; and at the end.
#define SIT 0x26
#define SIT_START 0x27
#define END 0xD

// How far forward, in the model's units, a fifth of the scene's.
#define FORWARD 20.0f

typedef struct Rider {
    omObjData* obj; // work[1] is the player's number
    char unk_04[0x2E];
    s8 change; // the motion is to be set
    char unk_33;
    s16 motion;
} Rider;

typedef struct Step {
    char unk_00[0x3C];
    Rider* rider;
} Step;

// A character's row of the game's table of their files (mp3-patches/shop_preview.c).
#define MODEL_ROW(chr) (*(const s32*)(0x800A178C + (chr) * 0x18))

// mp3-patches/boards.c's: whether chr is played by one of Party Extras', of another build.
s32 is_extra(s32 chr);

RECOMP_PATCH void func_8010BCD0_motor_rooter(Step* step) {
    Rider* rider = step->rider;
    omObjData* obj = rider->obj;
    HmfModel* model = &HmfModelData[obj->model[0]];
    s32 chr = GwPlayer[obj->work[1]].chr;
    s32 sits;

    // Again from its end.
    if (D_800CCF58_main[model->unk02].unk02 - 1 <= model->unk40) {
        rider->change = 1;
    }
    if (rider->change) {
        func_800E5690_minigame(obj, rider->motion);
        rider->change = 0;
        if (rider->motion == END) {
            func_80045F1C_main(MODEL_ROW(chr) | 0x2F, -1, 0);
        }
    }

    // @recomp The two princesses forward, as long as they sit.
    sits = rider->motion == SIT || rider->motion == SIT_START;
    model->mtx[14] = sits && (chr == 2 || chr == 7) && !is_extra(chr) ? FORWARD : 0.0f;
}
