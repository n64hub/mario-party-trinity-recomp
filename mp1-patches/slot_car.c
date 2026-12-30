// Slot Car Derby's players on MP1's rules screen (overlay 0x6F), where each drives in on his car, for Daisy, Waluigi
// (#433) and Party Extras' characters (#885). A car's model has its own character's head in it. The race puts the
// player's own there, but the rules leave the car's: Daisy's and Waluigi's cars are made from Peach's and Luigi's
// (src/combined.cpp's append_slot_car), so Peach and Luigi came up in them, and Party Extras' are Luigi's too. The rules
// join a head to a car only for Koopa, so the start of a car's run does the same here for those, sized as the race has
// it. The game's own six keep the heads their cars come with.
#include "patches.h"

// src/combined.cpp's: who plays as this character of MP1's, Waluigi (6), Daisy (7) or one of Party Extras' (8 and up, by
// the body), 0 none of them.
s32 combined_stand_in(s32 character);
__asm__(".globl combined_stand_in\n combined_stand_in = 0x8F000F10\n");

// One player on the rules screen.
typedef struct {
    /* 0x00 */ f32 x; // on the screen, 320 wide
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 stop_x; // where his run ends
    /* 0x0C */ f32 world_x;
    /* 0x10 */ f32 world_y;
    /* 0x14 */ f32 world_z;
    /* 0x18 */ char unk_18[8];
    /* 0x20 */ f32 unk_20;
    /* 0x24 */ f32 unk_24;
    /* 0x28 */ char unk_28[0x10];
    /* 0x38 */ s16 player;
    /* 0x3A */ char unk_3A[0xA];
    /* 0x44 */ s16 sound;
    /* 0x46 */ char unk_46[8];
    /* 0x4E */ s16 model;
    /* 0x50 */ char unk_50[0x20];
    /* 0x70 */ s16 second_model; // Koopa's, whose head his car has
} RulesPlayer;

// Joins the head named in one model, in place of the part named in another, and finds a part's place in a model.
void func_80020EA0(s16 from, const char* head, s16 to, const char* part);
void* func_80026A0C(s16 model, const char* part);
// Makes the matrices a model without an animation is drawn by, from its parts' places: the loader's own call.
void func_8003394C(void* data);
// A point of the screen in the world.
void func_8001DD24(s16 index, f32 depth, Vec3f* screen, Vec3f* world);
s32 func_8006035C(s16 sound, s32 volume);
// A player's sound on the rules, started (its handle, -1 none) and stopped, and his Rumble Pak.
s16 func_800FA2C0_MinigameInstructions(s16 sound, RulesPlayer* p);
void func_800FA380_MinigameInstructions(s16 handle);
void func_800FA3AC_MinigameInstructions(s16 kind, RulesPlayer* p);

#define MODELS (*(u8**)0x800F2B7C)
#define MODEL_DATA(model) (*(void**)(MODELS + (model) * 0xC0 + 0x6C))
#define NO_PLACE ((f32*)-1)
#define SCREEN_DEPTH (*(f32*)0x800EE98C)
// Each character's dir.
#define CHARACTER_DIRS ((s16*)0x8010E964)
#define FILE_LOW_MODEL 0x9F
#define HIDDEN_MODEL 0x29D
#define KOOPA_FLAG 0x2D
#define SOUND_RUN 0x2D8
#define SOUND_STOP 0x2D6
#define BABY_BOWSER 9

// The race's own (overlay 0x25, 0x80100CBC, 0x80100CE8 and 0x80100D04), by character: the head's name in his model, its
// size on a car, and DK's moved.
static const char* const HEADS[6] = { "atama_2", "Luigi1-atama_2", "C002_000b-bmerge10_1", "c003_000-head_1",
    "Luigi1-atama_1", "c005_000-bmerge1" };
static const f32 HEAD_SIZES[6] = { 1.2f, 1.45f, 1.3f, 1.2f, 1.0f, 1.1f };
static const f32 HEAD_MOVES[6][2] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f },
    { 10.0f, -20.0f } };
// Baby Bowser's, not moved, in whichever slot: src/combined.cpp's slot_car_heads.
#define BABY_BOWSERS_SIZE 0.84f

static void own_head(RulesPlayer* p) {
    s32 character = GwPlayer[p->player].character;
    s32 stand_in = character < 6 ? combined_stand_in(character) : 0;
    f32* place;

    if ((_CheckFlag(KOOPA_FLAG) && p->player == 3) || !stand_in) {
        return;
    }
    p->second_model = LoadFormFile((CHARACTER_DIRS[character] << 16) | FILE_LOW_MODEL, HIDDEN_MODEL);
    // Found first, as the race does: once joined, the place has the other model's part in it, not "head".
    place = func_80026A0C(p->model, "head");
    if (place != NO_PLACE) {
        // The race writes the place's current move and size (0x3C, 0x50), which only a model with an animation is drawn
        // by. The cars here have none, so it's the ones it was loaded with, and the matrices made of them again.
        if (stand_in == BABY_BOWSER) {
            place[0x20 / 4] = place[0x24 / 4] = place[0x28 / 4] = BABY_BOWSERS_SIZE;
        } else {
            place[0x0C / 4] += HEAD_MOVES[character][0];
            place[0x10 / 4] += HEAD_MOVES[character][1];
            place[0x20 / 4] = place[0x24 / 4] = place[0x28 / 4] = HEAD_SIZES[character];
        }
        func_8003394C(MODEL_DATA(p->model));
    }
    func_80020EA0(p->second_model, HEADS[character], p->model, "head");
}

static void put_car(RulesPlayer* p, Vec3f* world) {
    Vec3f screen;

    screen.x = p->x;
    screen.y = p->y;
    screen.z = 0.0f;
    func_8001DD24(0, SCREEN_DEPTH, &screen, world);
    func_80025798(p->model, world->x, world->y, p->world_z);
}

// A car's run in from the left to its player's place, where it turns to the front: the game's, after own_head.
RECOMP_PATCH void func_80105B24_MinigameInstructions(RulesPlayer* p) {
    Vec3f world;
    s32 turn;

    own_head(p);
    func_80025EB4(p->model, 2, 2);
    func_800257E4(p->model, 0.0f, 90.0f, 0.0f);
    p->sound = func_800FA2C0_MinigameInstructions(SOUND_RUN, p);
    while (p->x < p->stop_x) {
        p->x += 12.0f;
        put_car(p, &world);
        HuPrcVSleep();
    }
    func_800FA380_MinigameInstructions(p->sound);
    p->x = p->stop_x;
    put_car(p, &world);
    func_800FA3AC_MinigameInstructions(2, p);
    func_8006035C(func_800FA2C0_MinigameInstructions(SOUND_STOP, p), 0x6F);
    for (turn = 90; turn >= 0; turn -= 30) {
        func_800257E4(p->model, 0.0f, turn, 0.0f);
        HuPrcVSleep();
    }
    p->unk_20 = 0.0f;
    p->unk_24 = 0.0f;
    p->world_x = world.x;
    p->world_y = world.y;
    p->world_z = -180.0f;
}
