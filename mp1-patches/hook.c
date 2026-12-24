// Where a motion puts one of a model's hooks, frame by frame: what MP1's Coin Block Bash and Piranha's Pursuit keep of
// a swing, to tell where the hammer in the player's hand is (docs/characters.md, A hook's mesh and its joint).
//
// MP1 looks the hook up by name among the model's meshes, then takes that mesh's number for a joint's. In its own
// characters' models the two are the same; in MP3's Daisy and Waluigi they aren't, and the hammer was where their shin
// is. Here the joint is the one that holds the hook's mesh.
#include "patches.h"

typedef struct {
    s16 frames;
    s16 step;
    s16* kept;        // one a joint: how manyth the game kept
    Mtx* places;      // one a frame kept
} HookPath;

typedef struct {
    s16 unk0;
    s16 frames;
    u8 rest[0x14];
} Motion;             // 0x18 bytes

#define MOTIONS (*(Motion**)0x800ED554)

void func_80020544(s16 model, s16 step, HookPath* path, s16 joint);

// The joint that holds the mesh, or -1. A joint's children are meshes, or joints with 0x8000 set.
static s32 joint_of(unk2C0C0StructC0* file, s32 mesh) {
    s32 joint, i;

    for (joint = 0; joint < file->unk_70; joint++) {
        for (i = 0; i < file->unk_A0[joint].unk_00; i++) {
            if (file->unk_A0[joint].unk_04[i] == mesh) {
                return joint;
            }
        }
    }
    return -1;
}

RECOMP_PATCH HookPath* func_8002040C(s16 index, s16 step, char* name) {
    unk_ovl_2D_struct* model = &D_800F2B7C[index];
    unk2C0C0StructC0* file = model->unk_6C;
    Motion* motion = &MOTIONS[model->unk_08];
    s32 mesh = func_80033718(file, name);
    s32 joint = (mesh >= 0) ? joint_of(file, mesh) : -1;
    HookPath* path = HuMemDirectMalloc(sizeof(HookPath));

    path->places = HuMemDirectMalloc(((motion->frames + step) / step) * sizeof(Mtx));
    path->kept = HuMemDirectMalloc(file->unk_70 * sizeof(s16));
    path->frames = motion->frames;
    path->step = step;
    func_80020544(index, step, path, (joint >= 0) ? joint : mesh);
    return path;
}
