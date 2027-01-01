// Eatsa Pizza (overlay 0x0B): its two pizzas drawn behind the players, so none is cut by one (issue 993).
//
// Each pizza is a sprite (the one member of the groups at D_8010928A_eatsa_pizza) and the players are models standing on
// it, no taller in the picture than their own heads. The game draws the sprites over its models, so a player at a
// pizza's edge, or past one, loses whatever of them reaches over it: little in the usual clothes, much of a costume's
// hat. At the round's end, for the winners' pose, the game itself moves both behind the models, with the attribute below
// (func_801087DC_eatsa_pizza): here they are there from the first frame. The crumbs are a group of their own, left
// where they were, over the players.
//
// func_80108C50_eatsa_pizza is the game's of the crumbs, called every frame, written out in C.

#include "patches.h"
#include "game/sprite.h"

#define PIZZAS 2
#define CRUMBS 16

// HuSprAttrSet's: a sprite not drawn, and one drawn behind the models.
#define SPRITE_HIDDEN 0x8000
#define SPRITE_BEHIND_MODELS 0x4000

extern s16 D_8010928A_eatsa_pizza[PIZZAS]; // the pizzas' groups
extern s16 D_8010928E_eatsa_pizza;         // the crumbs' group
extern s16 D_80109298_eatsa_pizza[CRUMBS]; // whether each crumb is shown

RECOMP_PATCH void func_80108C50_eatsa_pizza(void) {
    s16 group = D_8010928E_eatsa_pizza;
    s16 i;

    // @recomp Both pizzas behind the players.
    for (i = 0; i < PIZZAS; i++) {
        HuSprAttrSet(D_8010928A_eatsa_pizza[i], 0, SPRITE_BEHIND_MODELS);
    }

    // Each crumb's picture moved on, and the crumb hidden after its last.
    for (i = 0; i < CRUMBS; i++) {
        HuSprite* sprite;

        if (D_80109298_eatsa_pizza[i] == 0) {
            continue;
        }
        sprite = HuSprGet(group, i);
        func_800551AC_main(group, i);
        if (sprite->unk_8A >= sprite->unk_84->unk10 - 1) {
            HuSprAttrSet(group, i, SPRITE_HIDDEN);
            D_80109298_eatsa_pizza[i] = 0;
        }
    }
}
