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
#include "overlays/ovl_80_shared_board/1006F0.h"
#include "overlays/ovl_80_shared_board/101840.h"
#include "overlays/ovl_80_shared_board/105D50.h"
#include "overlays/ovl_80_shared_board/10C230.h"
#include "overlays/ovl_80_shared_board/EAB00.h"
#include "overlays/ovl_80_shared_board/F5070.h"
#include "overlays/ovl_80_shared_board/FA250.h"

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

// The hop that hits a block (2, gravity -0.3: as high as the block over a player at 0.1), and MP3's other hops and
// jumps, its velocity and gravity: as high for the board's players.
RECOMP_PATCH void func_800EE688_shared_board(Object* arg0, f32 arg1, f32 arg2) {
    f32 k = combined_board_scale();

    arg0->velocity.y = arg1 * k;
    arg0->velocity.z = arg2 * k;
}

// Players sharing a space stand round it, 5 to 10 apart (MP3's tables for 2, 3 and 4): on an MP1 board they stood in
// each other.
extern f32 D_80101B70_shared_board[][2];
extern f32 D_80101B90_shared_board[][2];
extern f32 D_80101BA8_shared_board[][2];
extern f32 D_80101BB8_shared_board[][2];
extern f32 D_80101BD8_shared_board[][2];
extern f32 D_80101BF0_shared_board[][2];
extern Vec D_80105680_shared_board[];

RECOMP_PATCH void MBPlayerPosFixSet(s32 playerNo, s32 arg1) {
    GW_PLAYER* player;
    GW_PLAYER* playerCur;
    SpaceData* space;
    f32 (*table)[2];
    f32 k;
    s32 others;
    s32 before;
    s32 shares;
    s32 i;
    GW_SYSTEM* system = &GwSystem;

    player = MBPlayerGet(playerNo);
    space = MBMasuGet(MBMasuLinkMasuIdGet(player->clink, player->cidx));
    if (system->current_player_index == playerNo) {
        HuVecCopy3F(&player->player_obj->coords, &space->coords);
        return;
    }

    shares = 0;
    playerCur = MBPlayerGet(system->current_player_index);
    before = 0;
    if (player->clink == playerCur->clink) {
        shares = player->cidx == playerCur->cidx;
    }

    others = 0;
    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        if ((playerNo != i) && (i != system->current_player_index)) {
            GW_PLAYER* other = MBPlayerGet(i);
            if ((player->clink == other->clink) && (player->cidx == other->cidx)) {
                others += 1;
                before += i < playerNo;
            }
        }
    }

    if (shares == 1) {
        table = others == 2 ? D_80101BD8_shared_board : others == 3 ? D_80101BB8_shared_board : D_80101BF0_shared_board;
    } else {
        table = others == 2 ? D_80101B90_shared_board : others == 3 ? D_80101B70_shared_board : D_80101BA8_shared_board;
    }
    if (shares != 1 && others == 0) {
        HuVecCopy3F(&D_80105680_shared_board[playerNo], &space->coords);
    } else {
        k = combined_board_scale();
        HuVecCopyXYZ(&D_80105680_shared_board[playerNo], space->coords.x + table[before][0] * k, space->coords.y,
                     space->coords.z + table[before][1] * k);
    }

    if (arg1 < 2) {
        HuVecCopy3F(&player->player_obj->coords, &D_80105680_shared_board[playerNo]);
        return;
    }
    MBPlayerPosMoveCreate(&player->player_obj->coords, &D_80105680_shared_board[playerNo],
                          &player->player_obj->coords, arg1);
}

// A fork's arrows, 18 out from the player towards each way.
RECOMP_PATCH void func_800D7568_shared_board(UnkBoard2* arg0, Vec* arg1, Vec* arg2, f32 arg3) {
    Vec dir;

    MBVecDirGet(arg1, arg2, &dir);
    HuVecCopy3F(&arg0->obj->rot, &dir);
    HuVecMulScalar(&dir, arg3 * combined_board_scale(), &dir);
    HuVecAdd(&arg0->obj->coords, &dir, arg1);
}

// The board camera looks at a point 10 over what it follows (a player's middle).
extern Vec D_8010125C_shared_board;
extern Vec2f D_801049F0_shared_board;
extern f32 D_8010341C_shared_board;
extern f32 D_80101250_shared_board;
u16 MBBackPosClamp_000FA6E4(Vec2f* arg0, f32 arg1);

RECOMP_PATCH u16 MBCameraPos3DSet(Vec* arg0) {
    Vec at;
    f32 halfW;
    f32 halfH;

    D_8010125C_shared_board.x = arg0->x;
    D_8010125C_shared_board.y = arg0->y;
    D_8010125C_shared_board.z = arg0->z;

    HuVecCopyXYZ(&at, arg0->x, arg0->y + 10.0f * combined_board_scale(), arg0->z);
    Hu3DCam3DToScreen(0, &at, &D_801049F0_shared_board);

    halfW = 320.0f / (2.0f * D_8010341C_shared_board);
    D_801049F0_shared_board.x += halfW - (halfW / D_80101250_shared_board);
    halfH = 240.0f / (2.0f * D_8010341C_shared_board);
    D_801049F0_shared_board.y += halfH - (halfH / D_80101250_shared_board);

    return MBBackPosClamp_000FA6E4(&D_801049F0_shared_board, D_8010341C_shared_board);
}

// The coins a player gets or pays, shown 30 over the player (MBCoinChangeCreate; MBCoinChangeStatusCreate's are at
// the player's status): on an MP1 board at the player's middle. The number's maker places it and its process keeps it
// there for its first frames; both are MP3's at 30, so the maker's place is put right after it and the process's
// replaced.
extern f32 D_80100F00_shared_board[4][2];
extern s16 D_80102C20_shared_board[4];
extern u8 D_80102C48_shared_board;
void func_800E1934_shared_board_000F5554(s32 arg0, s32 arg1);
void MBCoinChangeKill_000F5448(s32 arg0);

static void coin_change_at(s32 player, f32 pos2d[2]) {
    Vec pos;

    pos.x = GwPlayer[player].player_obj->coords.x;
    pos.y = GwPlayer[player].player_obj->coords.y + 30.0f * combined_board_scale();
    pos.z = GwPlayer[player].player_obj->coords.z;
    MBCamera3Dto2D(&pos, pos2d);
}

RECOMP_PATCH void MBCoinChangeCreate(s32 player, s32 coins) {
    f32 pos2d[2];
    s32 made = D_80102C20_shared_board[player] == -1;

    D_80102C48_shared_board = 1;
    func_800E1934_shared_board_000F5554(player, coins);
    if (made && D_80102C20_shared_board[player] != -1) {
        coin_change_at(player, pos2d);
        func_80054904_main(D_80102C20_shared_board[player], 0, pos2d[0], pos2d[1]);
    }
}

RECOMP_PATCH void func_800E1450_shared_board_000F5070(omObjData* arg0) {
    f32 pos2d[2];
    s32 i;

    if (D_80102C48_shared_board != 0) {
        coin_change_at(arg0->work[3], pos2d);
    } else {
        pos2d[0] = D_80100F00_shared_board[arg0->work[3]][0];
        pos2d[1] = D_80100F00_shared_board[arg0->work[3]][1];
    }

    if (arg0->work[0] < 10) {
        if (arg0->rot.x > 0.0f) {
            arg0->trans.y -= 1.5f;
        } else {
            arg0->trans.y += 1.5f;
        }
        func_80054904_main(D_80102C20_shared_board[arg0->work[3]], 0, pos2d[0], (pos2d[1] + arg0->trans.y));
    } else if (arg0->work[0] >= 0x18U) {
        arg0->scale.x += 0.4f;
        arg0->scale.y -= 0.3f;
        if (arg0->scale.x < 0.0f) {
            arg0->scale.x = 0.0f;
        }
        if (arg0->scale.y < 0.0f) {
            arg0->scale.y = 0.0f;
        }
        for (i = 1; i < arg0->work[1]; i++) {
            HuSprScaleSet(D_80102C20_shared_board[arg0->work[3]], i, arg0->scale.x, arg0->scale.y);
        }
    } else if (arg0->work[0] >= 22) {
        arg0->scale.y -= 0.3f;
        if (arg0->scale.y < 0.0f) {
            arg0->scale.y = 0.0f;
        }
        for (i = 1; i < arg0->work[1]; i++) {
            HuSprScaleSet(D_80102C20_shared_board[arg0->work[3]], i, arg0->scale.x, arg0->scale.y);
        }
    }

    if (arg0->work[0] >= 30) {
        MBCoinChangeKill_000F5448(arg0->work[3]);
        return;
    }
    arg0->work[0]++;
}

// The figure who pops up over the player as an Item space's minigame is called (Toad, model 9, in the ITEM GAME book's
// process func_800E0C94) and over the camera's point as the round's minigame is (Tumble, model 0x3B, in MBMgCallExec):
// his height over that point is the model's velocity.x (its process draws it at coords.y + velocity.x), 120 falling to
// 30 and then up to 45. On an MP1 board he stood inside the player, the book opening over the two of them. The rest is
// MP3's.
#include "overlays/ovl_80_shared_board/F2910.h"
#include "overlays/ovl_80_shared_board/F5E80.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/ECA50.h"

extern s16 D_80102C0E_shared_board;
void MBMgCallColorGet_000F3DFC(u8* outSpaceTypes);

typedef struct ItemCallWork {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ s32 curPlayerNo;
    /* 0x08 */ char unk_08[0x08];
} ItemCallWork;

// The pop-up's height for its step (Toad's or Tumble's): MP3's, for its 0.1, times the board's scale.
static s32 toad_rise(Object* toad, s32 step, s32* count) {
    f32 scale = combined_board_scale();

    switch (step) {
        case 1:
            if (toad->velocity.x > 30.0f * scale) {
                toad->velocity.x -= 10.0f * scale;
            } else {
                *count = 0;
                func_8001C814_main(toad->omObj1->model[0], 1, 0);
                return 2;
            }
            break;
        case 2:
            if ((*count)++ >= 0xA) {
                *count = 5;
                return 3;
            }
            break;
        case 3:
            if (*count != 0) {
                toad->velocity.x += (f32)*count * scale;
                *count -= 1;
                break;
            }
            return 4;
        case 4:
            if ((*count)++ >= 0xF) {
                MBModelDispOff(toad);
            }
            break;
    }
    return step;
}

RECOMP_PATCH void MBMgCallExec_000F4154(void) {
    u8 sp10[MB_MAX_PLAYERS];
    u8 spaceTypes[MB_MAX_PLAYERS];
    u32 sp20[2];
    s32 init;
    Object* temp_v0;
    Process* process;
    s32 var_s1;
    s32 xVelocity;
    u32 var_s5;
    u32* temp_s2;
    s32 j, k;

    process = HuPrcCurrentGet();
    sp20[0] = 1;
    sp20[1] = (0x000A << 16) | 0x007C;
    var_s5 = 0;
    xVelocity = 0;
    init = 0;
    temp_v0 = MBModelCreate(0x3B, sp20);
    MBModelTempAllocFree(temp_v0);
    HuVecCopy3F(&temp_v0->coords, &D_8010125C_shared_board);
    HuVecCopyXYZ(&temp_v0->scale, 1.2f, 1.2f, 1.2f);
    temp_v0->velocity.x = 120.0f * combined_board_scale();
    MBMotionSet(temp_v0, 0, 0);
    HuPrcVSleep();
    func_8001C814_main(temp_v0->omObj1->model[0], 2, 1);
    temp_s2 = process->user_data;

    for (;;) {
        if (var_s5 == 1 && init == 0 && temp_v0->velocity.x < 100.0f * combined_board_scale()) {
            init = 1;
            HuAudFXPlay(0x156);
        }
        var_s5 = toad_rise(temp_v0, var_s5, &xVelocity);

        switch (*temp_s2) {
            case 0:
                MBStatusDispMoveSet(4);
                *temp_s2 = 0xAU;
                break;
            case 10:
                if (func_800F5278_shared_board() == 0) {
                    *temp_s2 = 0xBU;
                }
                break;
            case 11:
                for (var_s1 = 0, j = 0; j < MB_MAX_PLAYERS; j++) {
                    if (func_800F482C_shared_board(j) == SPACE_HAPPENING) {
                        var_s1 = 1;
                        sp10[j] = 1;
                    } else {
                        sp10[j] = 0;
                    }
                }
                if (var_s1) {
                    *temp_s2 = 0xC;
                } else {
                    *temp_s2 = 1;
                    var_s5 = 1;
                }
                break;
            case 12:
                MBMgCallColorGet_000F3DFC(spaceTypes);
                HuAudFXPlay(0x13F);
                for (j = 0; j < 24; j++) {
                    for (k = 0; k < MB_MAX_PLAYERS; k++) {
                        if (sp10[k] != 0) {
                            MBStatusColorSet(k, j + 5);
                        }
                    }
                    HuPrcVSleep();
                }
                for (j = 0; j < MB_MAX_PLAYERS; j++) {
                    if (func_800F482C_shared_board(j) != spaceTypes[j]) {
                        MBStatusColorSet(j, spaceTypes[j]);
                    }
                }
                *temp_s2 = 1;
                var_s5 = 1;
                break;
            case 1:
                if (func_800F5278_shared_board() == 0) {
                    HuPrcSleep(1);
                    MBTelopMgTypeCreate(0, 0x25);
                    HuPrcSleep(5);
                    *temp_s2 += 1;
                }
                break;
            case 2:
                MBStatusDispMoveSet(2);
                MBVsSprCreate();
                *temp_s2 = *temp_s2 + 1;
                break;
            case 3:
                if (func_800F5278_shared_board() == 0) {
                    for (j = 0; j < MB_MAX_PLAYERS; j++) {
                        if (!(GwPlayer[j].stat & PLAYER_IS_CPU)) {
                            break;
                        }
                    }
                    if (j != MB_MAX_PLAYERS) {
                        for (j = 0; j < MB_MAX_PLAYERS; j++) {
                            if ((D_800D5558_main[GwPlayer[j].pad] & A_BUTTON) && !(GwPlayer[j].stat & PLAYER_IS_CPU)) {
                                break;
                            }
                        }
                        if (j == MB_MAX_PLAYERS) {
                            break;
                        }
                    }
                    if (func_800F52C4_shared_board() != -1) {
                        func_800E00EC_shared_board();
                        MBStatusDispMoveSet(5);
                    } else {
                        GWMgNoSet(-1);
                    }
                    *temp_s2 += 1;
                    break;
                }
                break;
            case 4:
                if ((func_800F52C4_shared_board() == -1) || (MBTelopMgTypeStatGet() == 0)) {
                    MBVsSprKill();
                    MBModelKill(temp_v0);
                    omDelPrcObj(NULL);
                }
                break;
        }
        HuPrcVSleep();
    }
}

RECOMP_PATCH void func_800E0C94_shared_board_000F48B4(void) {
    u32 sp20[2];
    Object* temp_v0;
    Process* process;
    s32 xVelocity;
    u32 var_s5;
    ItemCallWork* temp_s2;

    process = HuPrcCurrentGet();
    sp20[0] = 1;
    sp20[1] = (0x000A << 16) | 0x001B;
    var_s5 = 1;
    xVelocity = 0;

    temp_v0 = MBModelCreate(9, sp20);
    MBModelTempAllocFree(temp_v0);
    HuVecCopy3F(&temp_v0->coords, &MBPlayerGet(CUR_PLAYER)->player_obj->coords);

    temp_v0->velocity.x = 120.0f * combined_board_scale();
    MBMotionSet(temp_v0, 0, 0);
    HuPrcVSleep();
    func_8001C814_main(temp_v0->omObj1->model[0], 2, 1);
    temp_s2 = process->user_data;
    HuAudFXPlay(0x156);

    for (;;) {
        var_s5 = toad_rise(temp_v0, var_s5, &xVelocity);

        switch (temp_s2->unk_00) {
            case 0:
                MBStatusDispMoveSet(temp_s2->curPlayerNo + 6);
                MBTelopMgTypeCreate(1, 0x1F);
                temp_s2->unk_00++;
                break;
            case 1:
                if ((func_800F5278_shared_board() == 0) &&
                    (((D_800D5558_main[GwPlayer[temp_s2->curPlayerNo].pad] & 0x8000) &&
                      !(GwPlayer[temp_s2->curPlayerNo].stat & 1)) ||
                     (GwPlayer[temp_s2->curPlayerNo].stat & 1))) {
                    func_800E00EC_shared_board();
                    MBStatusDispMoveSet(5);
                    temp_s2->unk_00++;
                    break;
                }
                break;
            case 2:
                if (D_80102C0E_shared_board == -1) {
                    MBModelKill(temp_v0);
                    omDelPrcObj(NULL);
                }
                break;
        }
        HuPrcVSleep();
    }
}

// The minigame's category ("4-PLAYER GAME", "ITEM GAME", ...) over the book that lists them: its banner model and its
// letters are placed 56 over the camera's point (D_8010125C), the letters where that point falls on the screen. On an
// MP1 board 56 is a tenth of the way up, and the category came down onto the book, over its first row. The rest is
// MP3's.
extern u8 D_80102D36_shared_board;
extern Object* D_80102D54_shared_board;
extern s16 D_80102D34_shared_board;
extern char D_80102CC0_shared_board[0x20];
extern char* D_80101170_shared_board[];
extern s32 D_80102D58_shared_board;
extern s16 D_80102CE0_shared_board[];
extern s8 D_80101194_shared_board[];
extern s8 D_8010118C_shared_board[];
extern omObjData* D_80102D40_shared_board;
void MBTelopMgTypeMain_000F8D20(omObjData* obj);

RECOMP_PATCH void MBTelopMgTypeCreate(s32 arg0, u32 arg1) {
    f32 sp18[2];
    Object* modelObj;
    omObjData* temp_v0_2;
    s32 i;
    s32 var_s1;

    if (!(D_80102D36_shared_board & 4) &&
        ((var_s1 = func_800F52C4_shared_board(), (((~var_s1 == 0) | (arg0 != 0)) == 0)) ||
         (var_s1 = arg0 + 2, (arg0 != 0)))) {
        modelObj = MBModelFileCreate(0x130204, -1, 1.8f, 0, 0);
        D_80102D54_shared_board = modelObj;
        func_8001C258_main(modelObj->omObj1->model[0], 0x180, 0);
        func_8001C8E4_main(D_80102D54_shared_board->omObj1->model[0], 0x1800U);
        func_8001C448_main(D_80102D54_shared_board->omObj1->model[0]);
        MBModelTempAllocFree(D_80102D54_shared_board);
        HuVecCopy3F(&D_80102D54_shared_board->coords, &D_8010125C_shared_board);
        HuVecCopyXYZ(&D_80102D54_shared_board->scale, 0.0f, 1.0f, 1.0f);
        D_80102D54_shared_board->coords.y += 56.0f * combined_board_scale();
        D_80102D34_shared_board = func_8003A308_main(D_80102CC0_shared_board, D_80101170_shared_board[var_s1], 0, 0, 0U);
        MBCamera3Dto2D(&D_80102D54_shared_board->coords, sp18);
        D_80102D58_shared_board = (sp18[1] - 14.0f);
        D_80102D58_shared_board = D_80102D58_shared_board + ((1.3f - MBCameraZoomGet()) * 50.0f);
        func_80054904_main(D_80102CE0_shared_board[D_80102D34_shared_board], 0, (D_80101194_shared_board[var_s1] + 0x50),
                           D_80102D58_shared_board);
        for (i = 1; D_8010118C_shared_board[var_s1] >= i; i++) {
            func_80055458_main(D_80102CE0_shared_board[D_80102D34_shared_board], i, 0);
        }
        temp_v0_2 = omAddObj(-0x8000, 0, 0, -1, MBTelopMgTypeMain_000F8D20);
        D_80102D40_shared_board = temp_v0_2;
        temp_v0_2->scale.x = 0.0f;
        temp_v0_2->trans.x = 400.0f;
        temp_v0_2->trans.z = 0.0f;
        temp_v0_2->rot.x = D_80101194_shared_board[var_s1];
        temp_v0_2->rot.y = 0.0f;
        temp_v0_2->rot.z = 0.0f;
        temp_v0_2->work[0] = var_s1;
        temp_v0_2->work[1] = D_80102D34_shared_board;
        temp_v0_2->work[2] = arg1 + 8;
        temp_v0_2->work[3] = arg1;
        D_80102D36_shared_board = 38;
        if (var_s1 >= 3) {
            MBMgCallListCreate(var_s1 - 3);
        } else {
            MBMgCallListCreate(-1);
        }
    }
}
