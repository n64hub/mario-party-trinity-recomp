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
void combined_board_3d_to_2d(Vec* pos, f32 pos2d[2]); // MBCamera3Dto2D with a guest board's zoom (boards.c)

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

void MBMasuPosGet(s16 playerNo, s16 spaceIdx, Vec* out);
void combined_board_trace(s32 what, s32 a, s32 b, s32 c);

// The walk speed MBMain walks at (0 Fast, 1 Normal, 2 Slow): the pause menu's walk speed, but Fast under the Board
// Movement option's Fast (combined_board_fast, src/boards.cpp), which hooks MBMain to walk Fast whatever the pause menu
// says and leaves GwSystem.walk_speed as it was.
s32 combined_board_fast(void);
__asm__(".globl combined_board_fast\n combined_board_fast = 0x8F000FA0\n");
static s32 combined_walk_speed(void) {
    return combined_board_fast() ? 0 : GwSystem.walk_speed;
}

// MP1's walk: 19 a frame (its board walk at 0x8005CBA0 calls func_8004D6FC(player, 19.0f), which moves that much a frame
// until it is there).
#define MP1_WALK_SPEED 19.0f

// A player's step from their space to the next, over some frames. MP3 takes every step in the walk speed option's 5, 10
// or 15 frames (10C230.c: walk_speed * 5 + 5; a jump 7, 15 or 30), however long it is: its spaces are about evenly
// apart. MP1 walks at a speed, so its long steps take longer, and on an MP1 board MP3's frames made them fly by (DK's
// Jungle Adventure's bridges, crossed in a third of a second). On an MP1 board a walking step takes MP1's time, its
// length over MP1_WALK_SPEED, at the option's middle speed and scaled by it as MP3 scales its own (frames over 10); a
// move with frames of its own keeps them. MP3's and MP2's boards are as they were.
//
// A step that is a jump (MBMain's: to a space marked 0x8000, or past players in the way, the player's speed up and its
// fall set right before, 8 and -2, 4 and -0.5 or 2 and -0.125, landing in the option's 7, 15 or 30 frames) rises 12 to
// 16 (func_800D93C0: each frame the speed plus the fall, the height plus the speed), made for 0.1: on an MP1 board a
// tenth of a jump, so a player stepping off a pipe's top on Luigi's Engine Room, down to the space beside it, slid
// through its side (#228). MP1's walk jumps to a marked space with a speed up of 40 and a fall of 4 in 20 frames
// (0x8005CB1C), as high as 180: on an MP1 board a jump to a marked space is MP1's, in its frames scaled by the option as
// MP3's (over 15: 9, 20 or 40) and landing as they end, and a jump past players MP3's, as high for the board's players
// (func_800EE688_shared_board's). MP1 never jumps past players, though, and such a step longer than MP3's jump takes
// is walked in MP1's time instead, on the ground (#226: players on the space before DK's plank, the next to go flew
// across it in a jump). Each step is traced (109 a jump, 101 a walk: from, to, MP3's frames * 1000 + the frames
// taken). The option is the walk speed MBMain walks at, Board Movement's Fast as well as the pause menu's: under Board
// Movement's Fast, MBMain walks in 5 frames whatever the pause menu says, and taken from the pause menu alone, MP3's 5
// matched no MP1 step, so every step on an MP1 board took MP3's 5 frames, DK's plank as fast as any other (#226).
#define MP1_JUMP_HEIGHT 180.0f
#define MP1_JUMP_FRAMES 20

RECOMP_PATCH void MBPlayerPosMoveSet(s16 playerNo, s32 frames) {
    Vec from;
    Vec to;
    Process* move;
    s32 speed = combined_walk_speed();
    s32 walk = speed * 5 + 5;
    s32 n;
    s32 what = 0;
    GW_PLAYER* player = MBPlayerGet(playerNo);
    Object* o = player->player_obj;
    f32 k = combined_board_scale();

    MBMasuPosGet(playerNo, MBMasuLinkMasuIdGet(player->clink, player->cidx), &from);
    MBMasuPosGet(playerNo, MBMasuLinkMasuIdGet(player->nlink, player->nidx), &to);
    MBVecDirGet(&from, &to, &player->player_obj->rot);
    n = (s32)(HuVecDistance(&from, &to) / MP1_WALK_SPEED * walk / 10.0f + 0.5f); // MP1's walk
    n = n < 1 ? 1 : n;
    if (k > 1.0f && o->velocity.z < 0.0f && o->velocity.x == 0.0f &&
        frames == (speed == 0 ? 7 : speed == 1 ? 15 : 30)) {
        what = 109;
        if (MBMasuGet(MBMasuLinkMasuIdGet(player->nlink, player->nidx))->unk_02 & 0x8000) {
            n = (frames * MP1_JUMP_FRAMES + 7) / 15;
            o->velocity.z = -8.0f * MP1_JUMP_HEIGHT / (f32)(n * n);
            o->velocity.y = -o->velocity.z * (n + 1) / 2.0f;
        } else if (n > frames) {
            what = 101;
            o->velocity.y = 0.0f;
            o->velocity.z = 0.0f;
            MBPlayerMotionSet(-1, 0, 2);
        } else {
            n = frames;
            o->velocity.y *= k;
            o->velocity.z *= k;
        }
    } else if (k > 1.0f && frames == walk) {
        what = 101;
    }
    if (what != 0) {
        combined_board_trace(what, MBMasuLinkMasuIdGet(player->clink, player->cidx),
                             MBMasuLinkMasuIdGet(player->nlink, player->nidx), frames * 1000 + n);
        frames = n;
    }
    move = MBPlayerPosMoveCreate(&from, &to, &player->player_obj->coords, frames);
    HuPrcChildLink(HuPrcCurrentGet(), move);
    HuPrcChildWait();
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
    combined_board_3d_to_2d(&pos, pos2d);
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

// The item space's Toad or Baby Bowser (10AD50.c: func_800F7FE8, the question for an item): he comes down in a light
// from 120 over the player to 50, bobs there while he asks, hands the item over in a ball 25 over the player
// (func_800F76A4, which an MP1 chest uses too, mp3-patches/boards.c) and goes back up. On an MP1 board those heights
// were a tenth of the way up, and he stood in the player at the middle of the screen, under the question's box
// (issue 95). They are multiplied by the board's scale. His bob, and the light, are at a height of their own, not the
// player's: MP3's spaces stand at 0. An MP1 space stands at its own height, which they keep on an MP1 board. MP3's and
// MP2's boards are as MP3 has them.
#include "overlays/ovl_80_shared_board/10AD50.h"
#include "overlays/ovl_80_shared_board/106640.h"
#include "overlays/ovl_80_shared_board/FFB10.h"
#include "overlays/ovl_80_shared_board/113750.h"

extern Object* D_80105620_shared_board; // Toad or Baby Bowser
extern Object* D_80105624_shared_board; // his pad
extern Object* D_80105628_shared_board; // the item's ball
extern s32 D_80105630_shared_board[3];
extern f32 D_80105650_shared_board;
extern s32 D_80105654_shared_board; // 1: Toad, 0: Baby Bowser
extern s32 D_80105658_shared_board; // the light
extern s32 D_8010565C_shared_board;
extern f32 D_80101A74_shared_board[][2];
extern s32 D_80101A94_shared_board[];
extern void (*D_80101AE0_shared_board[])(void);
extern void (*D_80101AF8_shared_board[])(void);
extern s32 D_80101B10_shared_board[5];
extern s32 D_80101B24_shared_board[6];
s32 func_800F7240_shared_board_0010AE60(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void func_800F71A8_shared_board_0010ADC8(omObjData* obj);

// The height a pop-up's bob and light are at: its player's on an MP1 board, 0 as MP3 has it on the others.
static f32 popup_floor(GW_PLAYER* player) {
    return combined_board_scale() != 1.0f ? player->player_obj->coords.y : 0.0f;
}

static f32 item_host_floor;

RECOMP_PATCH void func_800F7130_shared_board_0010AD50(omObjData* arg0) {
    f32 y = item_host_floor - sindf(arg0->rot.x) * 3.0f * combined_board_scale();

    D_80105620_shared_board->coords.y = y;
    D_80105624_shared_board->coords.y = y;
    arg0->rot.x += 3.0f;
}

static void item_host_light(f32 k) {
    func_8000CFA4_main(D_80105658_shared_board, D_80105620_shared_board->coords.x,
                       item_host_floor + D_80105620_shared_board->velocity.x - 10.0f * k,
                       D_80105620_shared_board->coords.z);
}

RECOMP_PATCH void func_800F7FE8_shared_board_0010BC08(void) {
    f32 k = combined_board_scale();
    GW_PLAYER* temp_s1;
    f32 var_f12;
    omObjData* temp_v0;
    s32 temp_s0;
    s32 temp_v1;
    s32 var_a0_2;
    s32 var_s0;
    void (*dispatch_func)();

    temp_s1 = MBPlayerGet(CUR_PLAYER);
    item_host_floor = popup_floor(temp_s1);

    if (D_80105654_shared_board != 0) {
        D_80105620_shared_board = MBModelCreate(9, NULL);
        D_80105624_shared_board = MBModelFileCreate(0x1301C8, -1, 1.0f, 0, 0);
        D_80105658_shared_board = func_8000CED8_main(0xB0004, 0xAA9);
        HuAudFXPlay(0x119);
    } else {
        D_80105620_shared_board = MBModelCreate(0x39, NULL);
        D_80105624_shared_board = MBModelFileCreate(0x130203, -1, 1.0f, 0, 0);
        D_80105658_shared_board = func_8000CED8_main(0xB0005, 0xAA9);
        HuAudFXPlay(0x11A);
    }

    func_8001C8A8_main(D_80105658_shared_board, 1);
    func_8000CD00_main(D_80105658_shared_board, 1.0f, 20.0f, 1.0f);
    func_8000D018_main(D_80105658_shared_board, 15.0f * k);
    MBModelTempAllocFree(D_80105620_shared_board);
    D_80105620_shared_board->flags |= 1;
    MBModelTempAllocFree(D_80105624_shared_board);
    HuVecCopy3F(&D_80105620_shared_board->coords, &temp_s1->player_obj->coords);
    HuVecCopy3F(&D_80105624_shared_board->coords, &temp_s1->player_obj->coords);

    D_80105620_shared_board->velocity.x = 120.0f * k;
    D_80105624_shared_board->velocity.x = 120.0f * k;

    while (D_80105620_shared_board->velocity.x > 50.0f * k) {
        item_host_light(k);
        HuPrcVSleep();
        D_80105620_shared_board->velocity.x -= 2.0f * k;
        D_80105624_shared_board->velocity.x -= 2.0f * k;
    }

    temp_v0 = omAddObj(0x1F4, 0, 0, -1, func_800F7130_shared_board_0010AD50);
    temp_v0->rot.x = 180.0f;
    var_s0 = 0;

    if (D_80105654_shared_board != 0) {
        HuAudFXPlay(0x298);
        MBDlgWinExec(CHAR_TOAD, 0x3C02);
        MBDlgWinCreate(CHAR_TOAD, D_80101B10_shared_board[MBRand(ARRAY_COUNT(D_80101B10_shared_board))]);
        if (temp_s1->stat & PLAYER_IS_CPU) {
            var_f12 = 3.0f;
            var_s0 = MBRand(var_f12) + 1;
        }
    } else {
        HuAudFXPlay(0x2A0);
        MBDlgWinExec(CHAR_BABY_BOWSER, 0x3C14);
        MBDlgWinCreate(CHAR_BABY_BOWSER, D_80101B24_shared_board[MBRand(ARRAY_COUNT(D_80101B24_shared_board))]);
        if (temp_s1->stat & PLAYER_IS_CPU) {
            var_f12 = 2.0f;
            var_s0 = MBRand(var_f12) + 1;
        }
    }

    temp_s0 = func_800F7240_shared_board_0010AE60(0, 1, var_s0, -1);
    MBDlgWinClose();
    MBDlgWinKill();
    temp_v1 = MBRand(10.0f);
    if (D_80105654_shared_board != 0) {
        switch (temp_s0) {
            case 0:
                if (temp_v1 < 4) {
                    var_a0_2 = 0;
                } else if (temp_v1 < 8) {
                    var_a0_2 = 1;
                } else {
                    var_a0_2 = 2;
                }
                break;
            case 1:
                if (temp_v1 < 2) {
                    var_a0_2 = 3;
                } else if (temp_v1 >= 8) {
                    var_a0_2 = 1;
                } else if (MBItemFindEmpty(MBPlayerTurnGet()) == 2) {
                    var_a0_2 = 1;
                } else {
                    var_a0_2 = 4;
                }
                break;
            case 2:
            default:
                if (temp_v1 < 3) {
                    var_a0_2 = 3;
                } else if (temp_v1 < 7) {
                    var_a0_2 = 1;
                } else if (temp_v1 < 9) {
                    var_a0_2 = 5;
                } else {
                    var_a0_2 = 2;
                }
                break;
        }
        dispatch_func = D_80101AE0_shared_board[var_a0_2];
    } else {
        if (temp_s0 == 0) {
            if (temp_v1 < 2) {
                var_a0_2 = 0;
            } else if (temp_v1 < 6) {
                if (MBItemFindEmpty(MBPlayerTurnGet()) == 2) {
                    var_a0_2 = 2;
                } else {
                    var_a0_2 = 1;
                }
            } else if (temp_v1 < 8) {
                var_a0_2 = 2;
            } else if (temp_v1 < 9) {
                var_a0_2 = 3;
            } else {
                var_a0_2 = 4;
            }
        } else {
            if (temp_v1 < 2) {
                var_a0_2 = 5;
            } else if (temp_v1 < 6) {
                var_a0_2 = 2;
            } else if (temp_v1 < 8) {
                var_a0_2 = 3;
            } else {
                var_a0_2 = 4;
            }
        }
        dispatch_func = D_80101AF8_shared_board[var_a0_2];
    }

    dispatch_func();
    omDelObj(temp_v0);

    while (D_80105620_shared_board->velocity.x < 120.0f * k) {
        item_host_light(k);
        HuPrcVSleep();
        D_80105620_shared_board->velocity.x += 4.0f * k;
        D_80105624_shared_board->velocity.x += 4.0f * k;
    }

    func_8000D044_main(D_80105658_shared_board);
    MBModelKill(D_80105620_shared_board);
    MBModelKill(D_80105624_shared_board);
}

RECOMP_PATCH void func_800F76A4_shared_board(s32 arg0) {
    f32 sp20[2];
    GW_PLAYER* player;
    UnkBoard8* temp_s2;
    f32 var_f20;
    f32 var_f28;
    omObjData* obj;
    s32 playerNo;
    s32 temp_s6;
    s32 var_s4;
    void* temp_v0;
    s32 i;

    player = MBPlayerGet(CUR_PLAYER);
    playerNo = MBPlayerTurnGet();
    MBStatusShrink(-1);
    MBStatusItemDispSetAll(1);
    MBStatusGrow(-1);

    var_s4 = 0;
    if (arg0 == 0) {
        var_f28 = 5.0f;
    } else {
        var_f28 = 10.0f;
    }

    while ((MBItemFindEmpty(playerNo) != ITEM_NONE) && (D_80105630_shared_board[var_s4] != -1)) {
        if (D_80105654_shared_board != 0) {
            D_80105628_shared_board = MBModelCreate(0x22, NULL);
        } else {
            D_80105628_shared_board = MBModelFileCreate(0xB0036, -1, 1.0f, 0, 0);
        }
        func_8001C258_main(D_80105628_shared_board->omObj1->model[0], 0x180, 0);
        func_8001C8E4_main(D_80105628_shared_board->omObj1->model[0], 0x1800);
        func_8001C448_main(D_80105628_shared_board->omObj1->model[0]);
        HuVecCopy3F(&D_80105628_shared_board->coords, &player->player_obj->coords);
        D_80105628_shared_board->coords.y += 25.0f * combined_board_scale();
        combined_board_3d_to_2d(&D_80105628_shared_board->coords, sp20);
        HuAudFXPlay(0x143);
        D_80105650_shared_board = 0;

        obj = omAddObj(0x1F4, 0, 0, -1, func_800F71A8_shared_board_0010ADC8);
        for (var_f20 = 1.0f; var_f20 < var_f28; var_f20 += 0.5) {
            HuVecCopyXYZ(&D_80105628_shared_board->scale, var_f20, var_f20, var_f20);
            HuPrcVSleep();
        }

        var_f20 = var_f20 - 0.5f;

        HuAudFXPlay(0x11C);
        temp_s6 = D_80105630_shared_board[var_s4++];
        temp_s2 = func_800F2C48_shared_board(1, 0);
        temp_v0 = DataRead(D_8010197C_shared_board[temp_s6]);
        temp_s2->model[0] = func_80055810_main(temp_v0);
        DataClose(temp_v0);
        func_80055024_main(temp_s2->spriteGroup, 0, temp_s2->model[0], 0);
        HuSprAttrReset(temp_s2->spriteGroup, 0, 0xFFFF);
        HuSprAttrSet(temp_s2->spriteGroup, 0, 0x1000);
        HuSprPriSet(temp_s2->spriteGroup, 0, 0x1000U);
        func_80054904_main(temp_s2->spriteGroup, 0, sp20[0], sp20[1]);

        for (i = 0; i < 15; i++) {
            func_80055458_main(temp_s2->spriteGroup, 0, ((i * 16) + i));
            HuPrcVSleep();
        }

        func_80055458_main(temp_s2->spriteGroup, 0, 0xFF);

        if (arg0 == 1) {
            MBDlgWinInsertCreateY(-1, 0x3C0D, D_80101A94_shared_board[D_8010565C_shared_board], 0, 0, 0, 0, 0x8C);
            MBDlgWinClose();
            MBDlgWinKill();
        }
        for (i = 0; i < 70; i += 5) {
            func_80054904_main(temp_s2->spriteGroup, 0,
                               (((sindf(i) * (D_80101A74_shared_board[playerNo][0] - sp20[0])) + sp20[0])),
                               ((sp20[1] - (sindf((i + 0x5A)) * (D_80101A74_shared_board[playerNo][1] - sp20[1]))) +
                                (D_80101A74_shared_board[playerNo][1] - sp20[1])));
            func_80055458_main(temp_s2->spriteGroup, 0, (256.0 - (i * 1.5)));
            HuSprScaleSet(temp_s2->spriteGroup, 0, (1.0f - (i / 200.0f)), (1.0f - (i / 200.0f)));
            HuPrcVSleep();
        }

        func_800F2CA4_shared_board(temp_s2);
        GwPlayer[playerNo].itemNo[MBItemFindEmpty(playerNo)] = temp_s6;
        MBStatusItemSprKill(playerNo);

        for (; var_f20 >= 1.0f; var_f20 -= 0.5) {
            HuVecCopyXYZ(&D_80105628_shared_board->scale, var_f20, var_f20, var_f20);
            HuPrcVSleep();
        }

        omDelObj(obj);
        MBModelKill(D_80105628_shared_board);
    }

    MBStatusShrink(-1);
    MBStatusItemDispSetAll(0);
    MBStatusGrow(-1);
}

// The duel's Goomba (10C230.c: MBKettouExec, a duel by landing on another player's space or by the Duel Glove, and
// MBBattleKuriboStart, where he is back after the duel's minigame): he comes down from 120 over the player to 30,
// bobs there, and goes back up (MBBattleKuriboEnd). On an MP1 board 30 was in the player (issue 95's Goombas). Those
// heights are multiplied by the board's scale, and his bob kept at the player's height, as the item space's Toad's
// (above). MBKettouExec's own copy of MBBattleKuriboStart's code is that call here; the rest of it is MP3's. The battle
// space's Goomba (func_800FB624) is not on an MP1 board, whose spaces have no battle space.
extern Object* mbBattleKuriboMdl; // the Goomba
extern Object* mbBattleKuriboUpperMdl;
extern omObjData* mbBattleKuriboObj; // his bob
static f32 kuribo_floor;

RECOMP_PATCH void MBBattleKuriboObjMain_0010D8C0(omObjData* arg0) {
    f32 y = kuribo_floor + sindf(arg0->rot.x) * 3.0f * combined_board_scale();

    mbBattleKuriboMdl->coords.y = y;
    mbBattleKuriboUpperMdl->coords.y = y;
    arg0->rot.x += 10.0f;
}

RECOMP_PATCH void MBBattleKuriboEnd_0010DFA8(void) {
    f32 k = combined_board_scale();

    omDelObj(mbBattleKuriboObj);

    while (mbBattleKuriboMdl->velocity.x <= 120.0f * k) {
        HuPrcVSleep();
        mbBattleKuriboMdl->velocity.x += 3.0f * k;
        mbBattleKuriboUpperMdl->velocity.x += 3.0f * k;
    }

    MBModelKill(mbBattleKuriboMdl);
    MBModelKill(mbBattleKuriboUpperMdl);
}

RECOMP_PATCH void MBBattleKuriboStart(GW_PLAYER* arg0, s32 arg1) {
    f32 k = combined_board_scale();

    kuribo_floor = popup_floor(arg0);
    mbBattleKuriboMdl = MBModelCreate(0xC, NULL);
    Hu3DModelScaleSet(mbBattleKuriboMdl->omObj1->model[0], 0.0f, 0.0f, 0.0f);
    func_8001FDE8_main(mbBattleKuriboMdl->omObj1->model[0]);

    mbBattleKuriboMdl->flags |= 1;
    mbBattleKuriboUpperMdl = MBModelCreate(0x1F, NULL);

    Hu3DModelScaleSet(mbBattleKuriboUpperMdl->omObj1->model[0], 0.0f, 0.0f, 0.0f);
    HuVecCopy3F(&mbBattleKuriboMdl->coords, &arg0->player_obj->coords);
    HuVecCopy3F(&mbBattleKuriboUpperMdl->coords, &arg0->player_obj->coords);

    mbBattleKuriboMdl->velocity.x = 120.0f * k;
    mbBattleKuriboUpperMdl->velocity.x = 122.0f * k;

    while (mbBattleKuriboMdl->velocity.x > 30.0f * k) {
        if (arg1 == 0) {
            HuPrcVSleep();
        }
        mbBattleKuriboMdl->velocity.x -= 1.0f * k;
        mbBattleKuriboUpperMdl->velocity.x -= 1.0f * k;
    }
    mbBattleKuriboObj = omAddObj(0x1F4, 0, 0, -1, MBBattleKuriboObjMain_0010D8C0);
    mbBattleKuriboObj->rot.x = 180.0f;
}

extern s16 D_800C9930_main;
extern s16 D_800CE206;
extern s16 D_800D1380_main;
extern s16 D_80105664_shared_board;
extern s16 D_80105666_shared_board;
void func_800F9C68_shared_board_0010D888(void);
s32 func_800F9F84_shared_board_0010DBA4(s32 arg0);
s32 func_800FA104_shared_board_0010DD24(u8* arg0);

static s32 kettou_exec(GW_PLAYER* arg0, s32 arg1) {
    char sp20[MB_MAX_PLAYERS][16];
    u8 sp60[MB_MAX_PLAYERS + 2]; //+2?
    s16 sp68[2];
    s32 sp84;

    Process *temp_s0_2;
    s32 temp_v1;
    s32 var_s1_3;
    s32 var_s2;
    s32 var_s5;
    s32 var_a1;
    s32 var_s0_3;
    s32 var_s1;
    s32 var_s3;
    s32 var_s4;
    s32 var_s6;
    s32 var_s7;
    s32 i;
    s8 *showComMinigames = &GwSystem.show_com_minigames;

    var_s7 = 0;
    var_s4 = 0;
    mbItemBtnF = 0;
    func_8004A670_main(0xF);
    HuPrcSleep(0x10);
    D_800C9930_main = func_8004A5C4_main(0x3E);
    mbItemBtnF = 1;
    MBBattleKuriboStart(arg0, 0);
    HuAudFXPlay(0x25B);
    var_s1 = 0;

    if (GwPlayer[arg0->turn].coin != 0) {
        var_s6 = 0;

        do { // reg alloc hack
            // Count valid duel targets
            for (i = 0; i < MB_MAX_PLAYERS; i++) {
                if ((GwSystem.unk_58 >> i) & 1 && GwPlayer[i].coin != 0) {
                    var_s7++; // valid duel target
                    var_s4 = i;
                    var_s1++;
                    sp20[var_s4][0] = 8;
                    sp60[var_s4] = 1;
                    var_s6 |= 1 << var_s4;
                } else {
                    sp20[i][0] = 1; // invalid duel target (disable prompt?)
                    sp60[i] = 0;
                }

                func_800E2260_shared_board(i, &sp20[i][1]);
            }
        } while (0);

        if (var_s1 == 0) {
            MBDlgWinExecY(6, 0x4002, 0x88);
            MBBattleKuriboEnd_0010DFA8();
            mbItemBtnF = 0;
            func_8004A7C4_main(0x1E);
            HuPrcSleep(0xF);
            func_8004A72C_main(0x1E);
            mbItemBtnF = 1;
            D_800C9930_main = -1;
            D_800CE206 = 0;
            omPrcSetStatBit(omAddPrcObj(func_800F9C68_shared_board_0010D888, 0, 0, 0), 0xA0);
            HuPrcSleep(0x1F);
            return 0;
        } else {
            MBDlgWinExecY(6, 0x4000, 0x88);
        }
    } else {
        MBDlgWinExecY(6, 0x4001, 0x88);
        MBBattleKuriboEnd_0010DFA8();
        mbItemBtnF = 0;
        func_8004A7C4_main(0x1E);
        HuPrcSleep(0xF);
        func_8004A72C_main(0x1E);
        mbItemBtnF = 1;
        D_800C9930_main = -1;
        D_800CE206 = 0;
        omPrcSetStatBit(omAddPrcObj(func_800F9C68_shared_board_0010D888, 0, 0, 0), 0xA0);
        HuPrcSleep(0x1F);
        return 0;
    }

    // Target selection loop
    while (1) {
        if (var_s7 >= 2 || (GwSystem.playerIndexVisitingBowser & 0x8000)) {
        tempLabel:
            //?
            sp60[4] = 1;
            sp60[5] = 1;
            MBDlgWinInsertCreate(6, 0x5C02, (u32)sp20[0], (u32)sp20[1], (u32)sp20[2], (u32)sp20[3], 0);
            var_s4 = func_800FA104_shared_board_0010DD24(sp60);
            MBDlgWinClose();
            MBDlgWinKill();

            switch (var_s4) {
                case 4:
                    i = 0;
                    var_s1 = var_s7;
                    for (i = 0; i < MB_MAX_PLAYERS; i++) {
                        if (var_s6 & (1 << i)) {
                            if (var_s1-- != 0) {
                                break;
                            }
                        }
                    }
                    var_s4 = i;
                    break;
                case 5:
                    mbCameraBtnF = 1;
                    mbItemBtnF = 0;
                    omPrcSetStatBit(HuPrcCurrentGet(), 0x80);
                    MBMapScrollExec(GwPlayer[GwSystem.current_player_index].pad);
                    omPrcResetStatBit(HuPrcCurrentGet(), 0x80);
                    mbCameraBtnF = 0;
                    mbItemBtnF = 1;
                    func_800FC8A4_shared_board();
                    goto tempLabel; // Go back to selection menu
            }
        }

        var_s3 = 0;
        break; // Exit selection loop
    }

    // Coin wager selection
    sprintf(sp20[0], "%d", 999);
    func_8006022C_main((u32)sp20[0], 0);
    func_80060394_main(1, sp68, 0x4003);
    sp84 = MBWinCreate(6, sp68, 0x64);

    var_s1_3 = 1;

    var_s5 = 1;

    if (GwPlayer[GwSystem.current_player_index].coin <= GwPlayer[var_s4].coin) {
        var_s2 = GwPlayer[GwSystem.current_player_index].coin;
    } else {
        var_s2 = GwPlayer[var_s4].coin;
    }

    sprintf(sp20[0], "%d", var_s1_3);
    func_8005B6BC_main(sp84, (u32)&sp20, 0);
    func_8005B43C_main(sp84, 0x4003, -1, -1);
    func_80061388_main(sp84);

    if (MBPlayerComCheck(-1) != 0) {
        var_s3 = func_800F9F84_shared_board_0010DBA4(var_s4);
        do { // reg alloc hack
            if (var_s2 < var_s3) {
                var_s3 = var_s2;
            }
            if (var_s3 <= 0) {
                var_s3 = 1;
            }
        } while (0);
    }

    var_s0_3 = 5;

    // Coin amount input loop
    while (1) {
        if (MBPlayerComCheck(-1) == 0) {
            // Player controlled input
            if (D_800C9520_main[GwPlayer[GwSystem.current_player_index].pad] & 0x8000) { //?
                break;                                                                    // Player confirmed selection
            }

            if (D_800D0590_main[GwPlayer[GwSystem.current_player_index].pad] & 0x800) {
                var_s1_3++;
            }
            if (D_800D0590_main[GwPlayer[GwSystem.current_player_index].pad] & 0x400) {
                var_s1_3--;
            }
            if (D_800D0590_main[GwPlayer[GwSystem.current_player_index].pad] & 0x200) {
                var_s1_3 -= 0xA;
            }
            if (D_800D0590_main[GwPlayer[GwSystem.current_player_index].pad] & 0x100) {
                var_s1_3 += 0xA;
            }
        } else {
            var_s0_3--;
            // AI controlled input
            if (var_s0_3 == -1) {
                if (var_s3 != var_s1_3) {
                    if ((var_s3 % 10) != (var_s1_3 % 10)) {
                        var_s1_3 += 1;
                        var_s0_3 = 5;
                    } else if ((var_s3 / 10) != (var_s1_3 / 10)) {
                        var_s1_3 += 0xA;
                        var_s0_3 = 5;
                    }
                } else {
                    break; // AI finished selecting amount
                }
            }
        }

        // Clamp value to valid range
        if (var_s5 == 1 && var_s1_3 < 1) {
            var_s1_3 = var_s2;
        }
        if (var_s5 == var_s2 && var_s2 < var_s1_3) {
            var_s1_3 = 1;
        }
        if (var_s1_3 <= 0) {
            var_s1_3 = 1;
        }
        if (var_s2 < var_s1_3) {
            var_s1_3 = var_s2;
        }

        if (var_s5 != var_s1_3) {
            HuAudFXPlay(0x246);
        }

        var_s5 = var_s1_3;

        sprintf(sp20[0], "%d", var_s1_3);
        func_8005B6BC_main(sp84, (u32)&sp20, 0);
        func_8005B43C_main(sp84, 0x4003, -1, -1);

        HuPrcVSleep();
    }

    HuAudFXPlay(0x247);
    func_80061A5C_main(sp84, 0);
    func_8005F364_main(sp84);
    HuPrcSleep(0xA);
    MBCoinChangeStatusCreate(GwSystem.current_player_index, -var_s1_3);
    MBCoinTakeCreateSound(GwSystem.current_player_index, -var_s1_3, 0);
    MBCoinChangeStatusCreate(var_s4, -var_s1_3);
    MBCoinTakeCreateSound(var_s4, -var_s1_3, 1);
    HuPrcSleep(0x1E);
    MBDlgWinExecY(6, 0x4004, 0x88);

    if (MBPlayerComCheck(-1) != 0) {
        if ((MBPlayerComCheck(var_s4) != 0)) {
            if (*showComMinigames != 0) {
                GwSystem.unk_58 = var_s4;
                GwSystem.playerIndexVisitingBowser = var_s1_3;
                return 2;
            }
        }
    }

    mbItemBtnF = 0;
    func_800F7108_shared_board();
    temp_s0_2 = func_800E11C0_shared_board(GwSystem.current_player_index, var_s4);
    HuPrcChildLink(HuPrcCurrentGet(), temp_s0_2);
    HuPrcChildWait();

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        GwPlayer[i].group = 2;
    }

    arg0->group = 0;
    GwPlayer[var_s4].group = 1;
    GwSystem.unk_58 = var_s4;
    GwSystem.playerIndexVisitingBowser = var_s1_3;

    mbGameMode = (arg1 == 0) ? 8 : 9;

    D_80105664_shared_board = 2;
    D_80105666_shared_board = 1;
    D_800D1380_main = 8;
    return 1;
}

void combined_banks_hold(s32 hold);

// The duel, with an MP2 board's background banks held (mp3-patches/boards.c), as MP2's walk holds them while it
// offers one in the last five turns (its 80066264, released at 8006627C where there is none).
RECOMP_PATCH s32 MBKettouExec(GW_PLAYER* arg0, s32 arg1) {
    s32 ret;

    combined_banks_hold(1);
    ret = kettou_exec(arg0, arg1);
    combined_banks_hold(0);
    return ret;
}
