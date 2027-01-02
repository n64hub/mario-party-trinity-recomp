// Toad Bandstand's drumsticks. The stick in a drummer's left hand hangs on no joint: it is a model that moves by itself,
// where MP2's own six have that hand (dir 0x28's files 8 to 10). The new characters have it elsewhere, and theirs hung in
// the air beside the head. Each has sticks of its own (src/combined.cpp's toad_bandstand), but both of the game's drummers
// load the same three files, so a player's are put in their place as that player is set up.
#include "patches.h"

// src/combined.cpp's: the sticks of whoever plays this character of MP2's, or the game's own.
void combined_toad_drummer(s32 character);
__asm__(".globl combined_toad_drummer\n combined_toad_drummer = 0x8F001038\n");

typedef struct {
    /* 0x00 */ char unk_00[0x14];
    /* 0x14 */ void (*step)(void);
} SetUp;

// Loads a player: the model, its movements, what it plays and, for a drummer, the sticks.
void func_801071C8_18AE58_ToadBandstand(SetUp* object, s32 player);
// Each player's own step from then on.
void func_801077B8_18B448_ToadBandstand(void);
void func_801077D4_18B464_ToadBandstand(void);
void func_801077F0_18B480_ToadBandstand(void);
void func_8010780C_18B49C_ToadBandstand(void);

#define CHARACTER(player) (*(u8*)(0x800FD2C4 + (player) * 0x34))

static void set_up(SetUp* object, s32 player, void (*step)(void)) {
    combined_toad_drummer(CHARACTER(player));
    func_801071C8_18AE58_ToadBandstand(object, player);
    object->step = step;
}

// The game's, which load the player and set its step, with its sticks in place first.
RECOMP_PATCH void func_801070F8_18AD88_ToadBandstand(SetUp* object) {
    set_up(object, 0, func_801077B8_18B448_ToadBandstand);
}
RECOMP_PATCH void func_8010712C_18ADBC_ToadBandstand(SetUp* object) {
    set_up(object, 1, func_801077D4_18B464_ToadBandstand);
}
RECOMP_PATCH void func_80107160_18ADF0_ToadBandstand(SetUp* object) {
    set_up(object, 2, func_801077F0_18B480_ToadBandstand);
}
RECOMP_PATCH void func_80107194_18AE24_ToadBandstand(SetUp* object) {
    set_up(object, 3, func_8010780C_18B49C_ToadBandstand);
}
