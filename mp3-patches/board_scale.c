// The combined program's: what MP3's board code sizes for its own boards' scale, sized for the board this party plays.
// MP3 draws its boards at 0.1 (MBBackMdlScaleGet) and the players and board models at it, but some of its own models
// and offsets near a player are fixed numbers made for that 0.1. MP2's boards are drawn at 0.1 too; MP1's at 1.0, its
// world ten times as big, where those come out a tenth of their size, inside the player. Each is multiplied here by
// combined_board_scale (mp3-patches/boards.c: 10 on an MP1 board, 1 on MP2's and MP3's own). tools/mp3_patches.sh adds
// this file to MP3's patches for the combined program only.

#include "patches.h"
#include "game/board.h"
#include "math.h"
#include "overlays/ovl_80_shared_board/EE660.h"

f32 combined_board_scale(void);

extern u8 D_80105700_shared_board;
extern f32 D_80105708_shared_board; // the dice block's height above its player
extern s8 D_80105704_shared_board;
extern u8 D_8010570E_shared_board;
extern u8 D_8010570F_shared_board;
extern u8 D_801057D8_shared_board;
extern f32 D_800A0A7C_main;

// The dice block. Its height over the player (D_80105708: 25, or 250 in the turn order's big block) is set at the board's
// start and where a block of another kind is made; its size (0.1, or 1.0 for the big one) and its bob (10 times that)
// in its process. On an MP1 board the block was a tenth of its size and inside the player's head, and the roll's
// number, drawn at the same height, there too.

RECOMP_PATCH void func_800DB5DC_shared_board(void) {
    UnkDiceRelated* entry;
    s32 i;
    s32 j;

    for (i = 0; i < 5; i++) {
        entry = &D_800CDBD0_main[i];
        for (j = 0; j < DICE_TOTAL; j++) {
            entry->sprites[j] = -1;
            entry->predecidedRollValue[j] = 0;
        }
        entry->rollValueIdx = 0;
        entry->unk_16 = -1;
        entry->unk_18 = -1;
        entry->unk_30 = NULL;
        entry->unk_26 = -1;
        entry->unk_14 = -1;
        entry->unk_0C = 0;
        entry->dice = NULL;
        entry->unk_38 = NULL;
        entry->omObj = NULL;
        entry->unk_0B = 0;
        entry->unk28 = -1;
        entry->unk2A = 0;
        entry->unk_09 = -1;
    }

    D_8010570F_shared_board = 0;
    D_80105704_shared_board = 1;
    D_80105708_shared_board = 25.0f * combined_board_scale();
    D_801057D8_shared_board = 1;
    D_8010570E_shared_board = 1;
}

RECOMP_PATCH void func_800DCCE0_shared_board(void) {
    D_8010570F_shared_board = 1;
    D_80105708_shared_board = 250.0f * combined_board_scale();
}

// (Statics of EE660.c's, whose names the symbols give with their ROM addresses.) The plain block's maker sets the
// height again, 25 or 250, where it makes one.
void func_800DC718_shared_board_000F0338(s32 arg0, s32 arg1, s32 arg2, char* arg3[]);

RECOMP_PATCH void func_800DC9F8_shared_board_000F0618(s32 arg0) {
    char* anims[6] = { NULL, NULL, NULL, NULL, NULL, NULL };
    s32 made = D_800CDBD0_main[arg0].unk_16 == -1;

    func_800DC718_shared_board_000F0338(arg0, 0x1301FB, -1, anims);
    if (made) {
        D_80105708_shared_board *= combined_board_scale();
    }
    D_8010570F_shared_board = 2;
}

void func_800DCA64_shared_board(s32 arg0);

RECOMP_PATCH void func_800DAAAC_shared_board_000EE6CC(omObjData* arg0) {
    UnkDiceRelated* entry;
    f32 base;
    f32 scale;
    f32 decay;
    s32 i;

    entry = &D_800CDBD0_main[arg0->work[3]];
    base = (D_8010570F_shared_board == 1 ? 1.0f : 0.1f) * combined_board_scale();

    switch (arg0->work[0]) {
        case 0:
            if (HmfPauseF != 0) {
                return;
            }
            arg0->trans.y = GwPlayer[arg0->work[3]].player_obj->coords.y + D_80105708_shared_board;

            scale = (sindf(arg0->work[1] * 2) * entry->unk48 * base) + base;
            arg0->scale.x = arg0->scale.y = arg0->scale.z = scale;

            if (D_80105700_shared_board == 0) {
                arg0->rot.y += 22.5f;
            } else {
                arg0->rot.y -= 22.5f;
            }
            arg0->work[1] = (arg0->work[1] + 25) % 180;

            decay = entry->unk48 - 0.05;
            entry->unk48 = decay;
            if (decay <= 0.0f) {
                entry->unk48 = 0.0f;
                arg0->scale.x = arg0->scale.y = arg0->scale.z = base;
                arg0->work[1] = 0;
                arg0->work[0] = 1;

                if (D_8010570F_shared_board == 1) {
                    for (i = 0; i < 4; i++) {
                        if (D_800CDBD0_main[i].unk28 != -1) {
                            break;
                        }
                    }
                    if (i == 4) {
                        if (GwSystem.current_board_index == 8) {
                            return;
                        } else {
                            entry->unk28 = HuAudFXPlay(0x100);
                            return;
                        }
                    }
                    entry->unk28 = D_800CDBD0_main[i].unk28;
                } else if ((entry->unk2A == 0) && (entry->unk_0A != 5) && (D_8010570F_shared_board != 2) &&
                           (D_801057D8_shared_board != 0)) {
                    entry->unk28 = HuAudFXPlay(0x100);
                    return;
                }
            }
            break;

        case 1:
            if (HmfPauseF == 0) {
                arg0->trans.y = GwPlayer[arg0->work[3]].player_obj->coords.y + D_80105708_shared_board +
                                (sindf(arg0->work[1] * 2) * 10.0f * base);
                arg0->work[1] = (arg0->work[1] + 5) % 180;
                return;
            }
            break;

        case 2:
            D_800A0A7C_main = entry->unk48;
            func_8001C2FC_main(*arg0->model, 0x22000, 0x20000);
            func_8001D558_main(*arg0->model, entry->unk40, entry->unk44, 2);
            if (HmfPauseF == 0) {
                entry->unk48 += 39.0f;
                entry->unk40 += 0.05f;
                entry->unk44 = ((10.0f - entry->unk44) / 30.0f) + entry->unk44;
                if (entry->unk40 > 1.0f) {
                    func_800DCA64_shared_board(arg0->work[3]);
                }
            }
            break;
    }
}
