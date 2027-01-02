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
#include "overlays/ovl_80_shared_board/113520.h"
#include "overlays/ovl_80_shared_board/EAB00.h"
#include "overlays/ovl_80_shared_board/EC3B0.h"
#include "overlays/ovl_80_shared_board/ECA50.h"
#include "overlays/ovl_80_shared_board/F5070.h"
#include "overlays/ovl_80_shared_board/FA250.h"

f32 combined_board_scale(void);
s32 combined_board_is_guest(void); // whether the party is on an MP1 or MP2 board (boards.c)
s32 combined_board_mp1(void); // whether the party is on an MP1 board (boards.c)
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
static s32 item_model(Object* model);

RECOMP_PATCH void func_800EE688_shared_board(Object* arg0, f32 arg1, f32 arg2) {
    f32 k = item_model(arg0) ? 1.0f : combined_board_scale(); // an item's model is scaled where it is drawn

    arg0->velocity.y = arg1 * k;
    arg0->velocity.z = arg2 * k;
}

// Players sharing a space stand round it, 5 to 10 apart (MP3's tables for 2, 3 and 4): on an MP1 board they stood in
// each other. Who shares it is told by the space, not by MP3's path and place on it: where two paths have the same space
// (Bowser's Magma Mountain's shop's, 43, and both on Wario's Battle Canyon), a player who came by the other path stood
// inside the one there (#806).
extern f32 D_80101B70_shared_board[][2];
extern f32 D_80101B90_shared_board[][2];
extern f32 D_80101BA8_shared_board[][2];
extern f32 D_80101BB8_shared_board[][2];
extern f32 D_80101BD8_shared_board[][2];
extern f32 D_80101BF0_shared_board[][2];
extern Vec D_80105680_shared_board[];

RECOMP_PATCH void MBPlayerPosFixSet(s32 playerNo, s32 arg1) {
    GW_PLAYER* player;
    s16 at;
    SpaceData* space;
    f32 (*table)[2];
    f32 k;
    s32 others;
    s32 before;
    s32 shares;
    s32 i;
    GW_SYSTEM* system = &GwSystem;

    player = MBPlayerGet(playerNo);
    at = MBMasuLinkMasuIdGet(player->clink, player->cidx);
    space = MBMasuGet(at);
    if (system->current_player_index == playerNo) {
        HuVecCopy3F(&player->player_obj->coords, &space->coords);
        return;
    }

    shares = 0;
    if (system->current_player_index >= 0 && system->current_player_index <= MB_MAX_PLAYERS) { // 4 is the Bomb's Bowser
        GW_PLAYER* playerCur = MBPlayerGet(system->current_player_index);

        shares = at == MBMasuLinkMasuIdGet(playerCur->clink, playerCur->cidx);
    }

    before = 0;
    others = 0;
    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        if ((playerNo != i) && (i != system->current_player_index)) {
            GW_PLAYER* other = MBPlayerGet(i);
            if (at == MBMasuLinkMasuIdGet(other->clink, other->cidx)) {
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

void mp3_MBPlayerPosMoveSet(s16 playerNo, s32 frames); // MP3's patch, its board_walk.c (tools/mp3_patches.sh)

RECOMP_PATCH void MBPlayerPosMoveSet(s16 playerNo, s32 frames) {
    Vec from;
    Vec to;
    s32 speed = combined_walk_speed();
    s32 walk = speed * 5 + 5;
    s32 n;
    s32 what = 0;
    GW_PLAYER* player = MBPlayerGet(playerNo);
    Object* o = player->player_obj;
    f32 k = combined_board_scale();

    MBMasuPosGet(playerNo, MBMasuLinkMasuIdGet(player->clink, player->cidx), &from);
    MBMasuPosGet(playerNo, MBMasuLinkMasuIdGet(player->nlink, player->nidx), &to);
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
    // MP3's own patch walks it, moving on every frame. The game's mover stands still on the space for its last one, so
    // the player and the camera stopped at every space, one frame in six at Fast (#991).
    mp3_MBPlayerPosMoveSet(playerNo, frames);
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

// Where the camera would stand for a place on the board, before the map's edges hold it (MBBackPosClamp).
static void camera_target(Vec* pos, Vec2f* target) {
    Vec at;
    f32 halfW;
    f32 halfH;

    HuVecCopyXYZ(&at, pos->x, pos->y + 10.0f * combined_board_scale(), pos->z);
    Hu3DCam3DToScreen(0, &at, target);

    halfW = 320.0f / (2.0f * D_8010341C_shared_board);
    target->x += halfW - (halfW / D_80101250_shared_board);
    halfH = 240.0f / (2.0f * D_8010341C_shared_board);
    target->y += halfH - (halfH / D_80101250_shared_board);
}

RECOMP_PATCH u16 MBCameraPos3DSet(Vec* arg0) {
    D_8010125C_shared_board.x = arg0->x;
    D_8010125C_shared_board.y = arg0->y;
    D_8010125C_shared_board.z = arg0->z;

    camera_target(arg0, &D_801049F0_shared_board);
    return MBBackPosClamp_000FA6E4(&D_801049F0_shared_board, D_8010341C_shared_board);
}

// The roll and the steps left, shown over the player (func_800DB884 makes the number, func_800DAF1C keeps it there). MP3
// puts it at the screen's middle, 24 up at zoom 1, as its camera stands on the player. Near the map's edge the camera
// stops and the player walks on away from the middle, further the wider the window is (the camera then stops sooner, so
// as not to show past the map), and the number stayed behind: on the far right of Luigi's Engine Room, on the way up to
// the start. It now moves off the middle by as much as the edge holds the camera back from the player, which is nothing
// wherever the camera reaches them. MP3's patches/dice_number.c does the same for its own boards, its 10 over the player
// not scaled for MP1's; these replace it.
void func_800DB318_shared_board_000EEF38(omObjData* arg0); // the number of a big or plain block, put over the player
void func_800DE9B8_shared_board_000F25D8(s32 player, s32 roll, s32 x, s32 y); // places a number, one digit or two

static s32 nearest(f32 value) {
    return value < 0.0f ? (s32)(value - 0.5f) : (s32)(value + 0.5f);
}

// How far off the screen's middle the map's edges leave the player. In place of MP3's, which is weak (its
// patches/dice_number.c), so an item shown over the player (a shop's, its Item Bag and what comes out of it, a hidden
// block's), which MP3's own hooks move by this, stays over them on an MP1 board too: the Item Bag of the shop on the
// right of Bowser's Magma Mountain hung beside the player (#956).
void player_edge_shift(s32 player, s32* x, s32* y) {
    Vec2f target;
    Vec2f held;
    f32 scale = D_8010341C_shared_board * D_80101250_shared_board;

    camera_target(&GwPlayer[player].player_obj->coords, &target);
    held = target;
    MBBackPosClamp_000FA6E4(&held, D_8010341C_shared_board);
    *x = nearest((target.x - held.x) * scale);
    *y = nearest((target.y - held.y) * scale);
}

static void number_place(s32 player, s32* x, s32* y) {
    player_edge_shift(player, x, y);
    *x += 160;
    *y += 120 - (s32)(MBCameraZoomGet() * 24.0f);
}

// The row a Mushroom's two or three numbers wait in, which MP3's patches/dice_number.c (dice_row_place) moves the same
// way as a number goes to it: again here, for MP1's scale.
#define DICE_NOBODY 4 // rolls with no window under it and no pad: Bowser, for his Bomb
extern s16 D_80100D94_shared_board[3][2];
void mp3_func_800DBE6C_shared_board(s32 arg0); // MP3's patch (tools/mp3_patches.sh)

RECOMP_PATCH void func_800DBE6C_shared_board(s32 arg0) {
    static const s16 row[3][2] = { { 110, 64 }, { 210, 64 }, { 160, 64 } }; // the game's D_80100D94
    s32 x;
    s32 y;
    s32 i;

    mp3_func_800DBE6C_shared_board(arg0);
    if (arg0 != DICE_NOBODY && D_8010570E_shared_board > 1) {
        player_edge_shift(arg0, &x, &y);
        for (i = 0; i < 3; i++) {
            D_80100D94_shared_board[i][0] = row[i][0] + x;
            D_80100D94_shared_board[i][1] = row[i][1] + y;
        }
    }
}

static s32 on_screen(f32 pos2d[2]) {
    return pos2d[0] >= 0.0f && pos2d[0] <= 320.0f && pos2d[1] >= 0.0f && pos2d[1] <= 240.0f;
}

RECOMP_PATCH void func_800DAF1C_shared_board_000EEB3C(omObjData* arg0) {
    UnkDiceRelated* entry = &D_800CDBD0_main[arg0->work[3]];
    s32 roll = arg0->work[1];
    s16 group = entry->sprites[roll];
    Vec pos;
    f32 pos2d[2];
    s32 x;
    s32 y;

    if ((arg0->work[0] == 0) && (HmfPauseF == 0)) {
        arg0->scale.x = (sindf(arg0->rot.x) * arg0->scale.z) + 1.0f;
        arg0->rot.x += 20.0f;
        arg0->scale.z -= 0.15;
        if (arg0->rot.x >= 360.0f) {
            arg0->rot.x -= 360.0f;
        }
        if (arg0->scale.z <= 0.0f) {
            arg0->scale.x = 1.0f;
            arg0->work[0] = 1;
        }
    }

    HuSprScaleSet(group, 0, arg0->scale.x / 2.0f, arg0->scale.x / 2.0f);
    HuSprScaleSet(group, 1, arg0->scale.x / 2.0f, arg0->scale.x / 2.0f);
    func_80055140_main(group, 0, entry->rollValue[roll] % 10, 0);
    func_800550F4_main(group, 0, 1);
    func_80055140_main(group, 1, entry->rollValue[roll] / 10, 0);
    func_800550F4_main(group, 1, 1);

    pos.x = GwPlayer[arg0->work[3]].player_obj->coords.x;
    pos.y = GwPlayer[arg0->work[3]].player_obj->coords.y + D_80105708_shared_board + arg0->trans.y;
    pos.z = GwPlayer[arg0->work[3]].player_obj->coords.z;
    MBCamera3Dto2D(&pos, pos2d);
    func_80054904_main(group, 0, pos2d[0], pos2d[1] - 8.0f);

    if (on_screen(pos2d)) {
        // @recomp Over the player at the map's edges too, for (160, 120 - zoom * 24).
        number_place(arg0->work[3], &x, &y);
        func_800DE9B8_shared_board_000F25D8(arg0->work[3], roll, x, y);
    }
}

RECOMP_PATCH void func_800DB884_shared_board(s32 arg0) {
    UnkDiceRelated* entry = &D_800CDBD0_main[arg0];
    omObjData* obj;
    Vec pos;
    f32 pos2d[2];
    s32 x;
    s32 y;
    s8 roll;

    if (entry->rollValue[entry->rollValueIdx] == 0 || (entry->dice != NULL && entry->dice->work[0] != 2)) {
        return;
    }

    pos.x = GwPlayer[arg0].player_obj->coords.x;
    pos.y = GwPlayer[arg0].player_obj->coords.y + D_80105708_shared_board;
    pos.z = GwPlayer[arg0].player_obj->coords.z;
    MBCamera3Dto2D(&pos, pos2d);

    if (entry->sprites[entry->rollValueIdx] == -1) {
        func_800DB6A8_shared_board(arg0);
        entry->unk_0B = 0;
    } else {
        roll = entry->rollValueIdx;
        func_80055140_main(entry->sprites[roll], 0, entry->rollValue[roll], 0);
        HuSprPriSet(entry->sprites[roll], 0, 0x4000);
        func_800550F4_main(entry->sprites[roll], 0, 1);
    }

    if ((func_800F8858_shared_board() == 0) && (D_8010570F_shared_board == 0)) {
        func_800DE9B8_shared_board_000F25D8(arg0, entry->rollValueIdx, pos2d[0], pos2d[1] - 8.0f);
    } else {
        func_80054904_main(entry->sprites[entry->rollValueIdx], 0, pos2d[0], pos2d[1]);
    }

    if (on_screen(pos2d)) {
        // @recomp Over the player at the map's edges too, for (160, 120 - zoom * 24).
        number_place(arg0, &x, &y);
        func_80054904_main(entry->sprites[entry->rollValueIdx], 0, x, y);
    }

    HuSprAttrReset(entry->sprites[entry->rollValueIdx], 0, 0x8000);

    if (entry->omObj == NULL) {
        if ((func_800F8858_shared_board() == 0) && (D_8010570F_shared_board == 0)) {
            obj = omAddObj(-0x8000, 0, 0, -1, func_800DAF1C_shared_board_000EEB3C);
            entry->omObj = obj;
            obj->scale.z = 3.0f;
            obj->work[1] = entry->rollValueIdx;
        } else {
            obj = omAddObj(-0x8000, 0, 0, -1, func_800DB318_shared_board_000EEF38);
            entry->omObj = obj;
            obj->scale.z = 1.0f;
        }
        obj->work[0] = 0;
        obj->work[3] = arg0;
        obj->scale.x = 0.0f;
        obj->rot.x = 270.0f;
        obj->trans.y = 0.0f;
    }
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
    s32 made;

    // A player's alone: MP3 keeps four of these numbers, and one for the Bowser Bomb's Bowser (player 4) wrote over
    // player 0's, whose end at the round's minigame then crashed.
    if (player < 0 || player >= 4) {
        return;
    }
    made = D_80102C20_shared_board[player] == -1;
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
// MP1 board 56 is a tenth of the way up, and the category came down onto the book, over its first row. MP1's Mini-Game
// space is MP3's Item space (boards.c), so there the category said "ITEM GAME" too, though MP1's games pay coins
// (issue 850): on an MP1 board it says "1-PLAYER GAME", MP1's own name for them ('=' is the letters' hyphen), as long
// as "4-PLAYER GAME" and so with that one's place and count of letters. The rest is MP3's.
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
    s32 letters; // the category whose place and count of letters the words take
    char* words;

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
        words = D_80101170_shared_board[var_s1];
        letters = var_s1;
        if (var_s1 == MINIGAME_ITEM && combined_board_mp1()) {
            words = "1=PLAYER GAME";
            letters = MINIGAME_4P;
        }
        D_80102D34_shared_board = func_8003A308_main(D_80102CC0_shared_board, words, 0, 0, 0U);
        MBCamera3Dto2D(&D_80102D54_shared_board->coords, sp18);
        D_80102D58_shared_board = (sp18[1] - 14.0f);
        D_80102D58_shared_board = D_80102D58_shared_board + ((1.3f - MBCameraZoomGet()) * 50.0f);
        func_80054904_main(D_80102CE0_shared_board[D_80102D34_shared_board], 0, (D_80101194_shared_board[letters] + 0x50),
                           D_80102D58_shared_board);
        for (i = 1; D_8010118C_shared_board[letters] >= i; i++) {
            func_80055458_main(D_80102CE0_shared_board[D_80102D34_shared_board], i, 0);
        }
        temp_v0_2 = omAddObj(-0x8000, 0, 0, -1, MBTelopMgTypeMain_000F8D20);
        D_80102D40_shared_board = temp_v0_2;
        temp_v0_2->scale.x = 0.0f;
        temp_v0_2->trans.x = 400.0f;
        temp_v0_2->trans.z = 0.0f;
        temp_v0_2->rot.x = D_80101194_shared_board[letters];
        temp_v0_2->rot.y = 0.0f;
        temp_v0_2->rot.z = 0.0f;
        temp_v0_2->work[0] = letters; // MBTelopMgTypeMain only counts the letters by it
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
// space's Goomba is made by its own routine (func_800FB624, below).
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

// The battle space (10C230.c's func_800FB624): the Goomba comes down, his roulette picks the stake, and everyone's coins
// go in the pot; 0 where there is no battle. An MP1 board has them by its party's option (boards.c's MP1_BATTLE_SPACES).
// MP3's, but for the Goomba, whose coming and going the routine had copies of: they are the calls above, at the
// board's scale.
extern u16 D_80101DE0_shared_board[];
extern u16 D_80101E44_shared_board[];
extern u8 (*D_80101E50_shared_board[])[3][5];
extern s16 D_800CC698_main;
s32 BoardGetTurnTier(s32 turn);

RECOMP_PATCH s32 func_800FB624_shared_board_0010F244(GW_PLAYER* arg0) {
    char sp20[16];
    s32 sp3C;
    s32 sp44;
    s32 sp4C;
    f32 var_f20;
    f32 var_f22;
    s32 var_a0;
    s32 turnTier; // s3
    s32 var_s1;
    s32 var_s2;
    s32 var_s3;
    s32 var_s4;
    s32 var_s5;
    s32 var_s6;
    void* temp_v0_4;
    s32 i; // s0
    s32 j;
    u8 *table;

    mbItemBtnF = 0;
    func_8004A670_main(0xF);
    HuPrcSleep(0x10);
    D_800C9930_main = func_8004A5C4_main(0x3E);
    mbItemBtnF = 1;

    MBBattleKuriboStart(arg0, 0);

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        if (GwPlayer[i].coin >= 10) {
            break;
        }
    }

    HuAudFXPlay(0x25B);
    var_s6 = 0;
    if (i == MB_MAX_PLAYERS) {
        func_800EC5EC_shared_board(6, 0x1301, 0x88);
    } else {
        turnTier = BoardGetTurnTier(-1);
        for (i = 0, var_s4 = 0; i < MB_MAX_PLAYERS; i++) {
            if (var_s4 < GwPlayer[i].coin) {
                var_s4 = GwPlayer[i].coin;
            }
        }

        for (j = 0; j < 3; j++) {
            if (var_s4 < D_80101DE0_shared_board[j]) {
                break;
            }
        }

        var_s2 = MBRand(100.0f);

        for (i = 0, table = D_80101E50_shared_board[j][0][0]; i < 5; i++) {
            if (var_s2 < table[(turnTier * 5) + i]) {
                break;
            }
        }

        var_s4 = D_80101E44_shared_board[i];
        var_s6 = i;
        sp3C = MBRandCheck100(10);
        if ((turnTier == 0) && ((MBRandCheck100(30)) != 0)) {
            var_s6 = 0;
            var_s4 = D_80101E44_shared_board[0];
        }
        func_800EC980_shared_board(6, 0x1300, NULL, 0, 0, 0, 0, 0x88);
        func_800ECA38_shared_board();
        MBDlgWinClose();
        MBDlgWinKill();
        var_s5 = HuSprGrpCreate(2U, 2U);
        temp_v0_4 = DataRead(0x130113);
        sp44 = func_80055810_main(temp_v0_4);
        DataClose(temp_v0_4);
        func_80055024_main(var_s5, 0, sp44, 0);
        HuSprPriSet(var_s5, 0, 0x14U);
        func_800550F4_main(var_s5, 0, 0);
        HuSprAttrSet(var_s5, 0, 0x1000);
        func_80054904_main(var_s5, 0, 0xA0, 0x78);
        func_800554C4_main(var_s5, 0, -1);
        temp_v0_4 = DataRead(0x130114);
        sp4C = func_80055810_main(temp_v0_4);
        DataClose(temp_v0_4);
        func_80055024_main(var_s5, 1, sp4C, 0);
        HuSprPriSet(var_s5, 1, 0xAU);
        func_800550F4_main(var_s5, 1, 1);
        HuSprAttrSet(var_s5, 1, 0x1000);
        func_80054904_main(var_s5, 1, -0x28, 0x10);
        func_800554C4_main(var_s5, 1, 0);

        for (var_f20 = 0.0f; var_f20 < 1.0f; var_f20 += 0.1f) {
            HuSprScaleSet(var_s5, 0, var_f20, var_f20);
            HuSprScaleSet(var_s5, 1, var_f20, var_f20);
            HuPrcVSleep();
        }

        HuSprScaleSet(var_s5, 0, 1.0f, 1.0f);
        HuSprScaleSet(var_s5, 1, 1.0f, 1.0f);
        i = 0;  /* current index */
        var_s3 = 0;    /* tick counter */
        var_s1 = 1;  /* spin speed */
        var_s2 = 0;    /* slowdown counter */

        for (;; HuPrcVSleep()) {
            /* Update sprite to current index */
            func_80055024_main(var_s5, 1, sp4C, i);

            /* Count frames before next tick */
            var_s3++;
            if (var_s3 > var_s1) {
                var_s3 = 0;
                HuAudFXPlay(0x116);

                i++;
                if (i >= 5) {
                    i = 0;
                }
            }

            /* Slow down the spinner gradually */
            var_s2++;
            if (var_s2 < 9) {
                continue;
            }
            var_s2 = 0;
            var_s1++;
            if (var_s1 <= 6) {
                continue;
            }
            var_s1 = 6;

            /* Check stop conditions */
            if (sp3C != 0) {
                /* Overshoot case (10% RNG) */
                if (var_s6 != 4) {
                    if (i == (var_s6 + 1)) {
                        break;
                    }
                } else {
                    if (i == 0) {
                        break;
                    }
                }
            } else {
                /* Normal stop */
                if (i == var_s6) {
                    break;
                }
            }
        }
        func_80055024_main(var_s5, 1, sp4C, i);
        HuPrcSleep(0x14);
        if (sp3C != 0) {
            HuAudFXPlay(0x116);
            func_80055024_main(var_s5, 1, sp4C, var_s6);
            HuPrcSleep(0xA);
        }

        if (var_s6 != 0) {
            HuAudFXPlay(0x117);
        } else {
            HuAudFXPlay(0x118);
        }

        func_800F6A88_shared_board(var_s5, 0);
        func_80054904_main(var_s5, 1, 0x78, 0x88);
        if (var_s6 == 4) {
            for (var_f22 = 0.0f; var_f22 <= 1080.0f; var_f22 += 50.0f) {
                var_f20 = (sindf(var_f22) * 0.5f) + 1.0f;
                HuSprScaleSet(var_s5, 1, var_f20, var_f20);
                HuPrcVSleep();
            }

            for (; var_f22 <= 1440.0f; var_f22 += 40.0f) {
                var_f20 = (sindf(var_f22) * 0.5f) + 1.0f;
                HuSprScaleSet(var_s5, 1, var_f20, var_f20);
                HuPrcVSleep();
            }
        } else {
            for (var_f22 = 0.0f; var_f22 <= 720.0f; var_f22 += 40.0f) {
                var_f20 = (sindf(var_f22) * 0.5f) + 1.0f;
                HuSprScaleSet(var_s5, 1, var_f20, var_f20);
                HuPrcVSleep();
            }

            for (; var_f22 <= 1080.0f; var_f22 += 30.0f) {
                var_f20 = (sindf(var_f22) * 0.5f) + 1.0f;
                HuSprScaleSet(var_s5, 1, var_f20, var_f20);
                HuPrcVSleep();
            }
        }
        HuSprScaleSet(var_s5, 1, 1.0f, 1.0f);
        func_800F6A88_shared_board(var_s5, 2U);
        func_80054904_main(var_s5, 1, -0x28, 0x10);
        HuPrcSleep(0x1E);

        for (var_f20 = 1.0f; var_f20 > 0.0f; var_f20 -= 0.1f) {
            HuSprScaleSet(var_s5, 0, var_f20, var_f20);
            HuSprScaleSet(var_s5, 1, var_f20, var_f20);
            HuPrcVSleep();
        }

        HuSprScaleSet(var_s5, 0, 0.0f, 0.0f);
        HuSprScaleSet(var_s5, 1, 0.0f, 0.0f);
        HuSprGrpKill(var_s5);
        HuSprKill(sp44);
        HuSprKill(sp4C);
        HuPrcSleep(3);

        if (var_s4 == 0) {
            var_s3 = -1;
            var_s6 = 0;
            func_800EC980_shared_board(6, 0x1304, NULL, 0, 0, 0, 0, 0x88);
            func_800ECA38_shared_board();
            MBDlgWinClose();
            MBDlgWinKill();
        } else {
            var_s6 = 1;
            var_s3 = -1;
            var_a0 = 0;
            for (i = 0; i < MB_MAX_PLAYERS; i++) {
                if (GwPlayer[i].coin >= var_s4) {
                    var_s3 = i;
                    break;
                } else {
                    if (var_a0 < GwPlayer[i].coin) {
                        var_s3 = i;
                        var_a0 = GwPlayer[i].coin;
                    }
                }
            }

            var_s2 = 0; //coin total
            for (i = 0; i < MB_MAX_PLAYERS; i++) {
                if (GwPlayer[i].coin < var_s4) {
                    GwPlayer[i].checkCoin = GwPlayer[i].coin;
                    var_s2 += GwPlayer[i].coin;
                    MBCoinChangeStatusCreate(i, -GwPlayer[i].coin);
                    if (i == var_s3) {
                        MBCoinTakeCreateSound(i, -GwPlayer[i].coin, 1);
                    } else {
                        MBCoinTakeCreateSound(i, -GwPlayer[i].coin, 0);
                    }
                } else {
                    GwPlayer[i].checkCoin = var_s4;
                    var_s2 += var_s4;
                    MBCoinChangeStatusCreate(i, -var_s4);
                    if (i == var_s3) {
                        MBCoinTakeCreateSound(i, -var_s4, 1);
                    } else {
                        MBCoinTakeCreateSound(i, -var_s4, 0);
                    }
                }
            }

            HuPrcSleep(0x1E);
            sprintf(sp20, "%d", var_s2);
            if (var_s2 < (var_s4 * 4)) {
                func_800EC980_shared_board(6, 0x1303, (u32)sp20, 0, 0, 0, 0, 0x88);
                func_800ECA38_shared_board();
            } else {
                func_800EC980_shared_board(6, 0x1302, (u32)sp20, 0, 0, 0, 0, 0x88);
            }
            func_800ECA38_shared_board();
            MBDlgWinClose();
            MBDlgWinKill();
            D_800CC698_main = var_s2;
        }
    }

    if (var_s6 == 0) {
        MBBattleKuriboEnd_0010DFA8();
        mbItemBtnF = 0;
        func_8004A7C4_main(0x1E);
        HuPrcSleep(0xF);
        func_8004A72C_main(0x1E);
        mbItemBtnF = 1;
        D_800C9930_main = -1;
        D_800CE206 = 0;
        omPrcSetStatBit(omAddPrcObj(func_800F9C68_shared_board_0010D888, 0U, 0, 0), 0xA0);
        HuPrcSleep(2);
        return 0;
    } else {
        return 1;
    }
}

// The Magic Lamp (MB1Ev_ItemMajinLamp) and the Lucky Lamp (MB1Ev_ItemStarYoke). Each comes down from 100 to 30 over
// the player, bobs there by 2 and smokes, heights MP3 has over 0, as its spaces are: on an MP1 board the lamp came down
// into the player's body (issue 577). The Lucky Lamp's star then rises at the camera, comes down by the Star's place and
// takes the Star there up with it, at speeds and distances of the same kind.

extern s16 mb1ev_StarMasu[];
extern s16 mb1ev_StarGuideMasu[];
extern Object* D_8011FA78_ChillyWaters[];  // the Star of each place
extern Process* D_8011FA98_ChillyWaters[8]; // their bobbing
extern s16 D_800CDBC8_main;                 // the board's song
void func_8010FE54_ChillyWaters(void);      // the item used: its icon gone from the player's panel
omObjData* func_8010F088_ChillyWaters(Vec* pos, f32 grow, f32 fade, s16 kill, Vec* velocity, s32 kind);

static f32 lamp_floor;

static void lamp_height_set(Object* lamp, f32 height) {
    lamp->coords.y = lamp_floor + height * combined_board_scale();
}

static Object* lamp_create(s32 model, GW_PLAYER* player) {
    Object* lamp = MBModelCreate(model, NULL);

    Hu3DModelScaleSet(lamp->omObj1->model[0], 0.0f, 0.0f, 0.0f);
    HuVecCopy3F(&lamp->coords, &player->player_obj->coords);
    lamp_floor = popup_floor(player);
    return lamp;
}

static void lamp_come_down(Object* lamp) {
    f32 height = 100.0f;

    while (height > 30.0f) {
        height -= 1.0f;
        lamp_height_set(lamp, height);
        HuPrcVSleep();
    }
}

// A frame of the rubbed lamp: its bob, and every other frame a puff from its spout.
static void lamp_rubbed(Object* lamp, s32 angle, s32 frame, s32 kind) {
    static const s8 ways[8][3] = {
        { 1, 1, 1 }, { 1, 2, 1 }, { 0, 2, 1 }, { -1, 1, 1 }, { -1, -1, 1 }, { 0, -1, 1 }, { -1, 2, 1 }, { 1, -1, 1 },
    };
    f32 k = combined_board_scale();
    const s8* way = ways[(frame / 2) & 7];
    Vec pos;
    Vec velocity;

    lamp_height_set(lamp, 2.0f * sindf(angle) + 30.0f);
    if (frame & 1) {
        HuVecCopyXYZ(&pos, lamp->coords.x - 15.0f * k, lamp->coords.y + 15.0f * k, lamp->coords.z);
        HuVecCopyXYZ(&velocity, way[0] * k, way[1] * k, way[2] * k);
        func_8010F088_ChillyWaters(&pos, 0.1f, 2.0f, 1, &velocity, kind); // its size is a board model's, scaled by MP3
    }
}

RECOMP_PATCH void MB1Ev_ItemMajinLamp(void) {
    GW_SYSTEM* system = &GwSystem;
    GW_PLAYER* player = MBPlayerGet(CUR_PLAYER);
    UnkVibrateProcess* vib;
    Object* lamp;
    s8 link;
    s8 idx;
    s32 angle;
    s32 i;

    func_8010FE54_ChillyWaters();
    lamp = lamp_create(0x24, player);
    lamp_come_down(lamp);

    HuAudFXPlay(0x127);
    func_8004A7C4_main(0xB4);
    vib = MBPlayerVibrateObjCreate(CUR_PLAYER, 4, 5);
    for (angle = 0xB4, i = 0; angle < 0x438; angle += 0x14, i++) {
        lamp_rubbed(lamp, angle, i, 0);
        HuPrcVSleep();
    }

    MBPlayerVibrateObjKill(vib);
    WipeColorSet(0xFF, 0xFF, 0xFF);
    func_800EB24C_shared_board(mb1ev_StarMasu[system->star_spawn_indices[system->current_star_spawn]], &link, &idx);
    player->clink = link;
    player->cidx = idx;
    player->nlink = link;
    player->nidx = idx + 1;
    player->blink = link;
    player->bidx = idx - 1;
    player->rev &= ~FLAG_REV;

    func_800FC9E0_shared_board();
    HuAudFXPlay(0x128);
    func_8004A0E0_main();
    while (1) {
        lamp_rubbed(lamp, angle, i, 0);
        i++;
        HuPrcVSleep();
        angle += 0x14;
        if (angle == 0x500) {
            func_80003A70_main(0);
        }
    }
}

RECOMP_PATCH void MB1Ev_ItemStarYoke(void) {
    GW_SYSTEM* system = &GwSystem;
    GW_PLAYER* player = MBPlayerGet(CUR_PLAYER);
    f32 k = combined_board_scale();
    s32 place = system->star_spawn_indices[system->current_star_spawn];
    UnkVibrateProcess* vib;
    Process* shake;
    Object* star;
    Object* lamp;
    Object* taken;
    SpaceData* guideSpace;
    SpaceData* starSpace;
    Vec dir;
    Vec starPos;
    f32 scale;
    f32 spin;
    s32 alpha;
    s32 angle;
    s32 wiped;
    s32 left;
    s32 i;

    star = MBModelCreate(0x3C, NULL);
    MBMotionSet(star, -1, 1);
    Hu3DModelScaleSet(star->omObj1->model[0], 0.0f, 0.0f, 0.0f);
    HuVecCopy3F(&star->coords, &player->player_obj->coords);
    star->velocity.x = 30.0f * k;
    star->flags |= 1;
    HuVecCopyXYZ(&star->scale, 0.0f, 0.0f, 0.0f);
    MBModelDispOff(star);

    func_8010FE54_ChillyWaters();
    GwPlayer[system->current_player_index].itemNo[MBItemFind(CUR_PLAYER, ITEM_LUCKY_LAMP)] = ITEM_NONE;
    MBItemRemoveEmpty(system->current_player_index);

    lamp = lamp_create(0x3D, player);
    func_8001FA68_main(lamp->omObj1->model[0]);
    func_8001F9E4_main(lamp->omObj1->model[0], 0xFF);
    lamp_come_down(lamp);

    HuAudFXPlay(0x127);
    func_800039A4_main(D_800CDBC8_main, 0xB4);
    vib = MBPlayerVibrateObjCreate(CUR_PLAYER, 3, 5);
    for (angle = 0xB4, i = 0; angle < 0x438; angle += 0x14, i++) {
        lamp_rubbed(lamp, angle, i, 1);
        HuPrcVSleep();
    }

    // The lamp fades and its star grows in its place.
    for (alpha = 0xFF, scale = 0.0f;; i++) {
        lamp_rubbed(lamp, angle, i, 1);
        if (alpha <= 0) {
            MBModelDispOff(lamp);
            func_800D9A40_shared_board(star);
            scale += 0.1f;
            HuVecCopyXYZ(&star->scale, scale, scale, scale);
            if (scale > 1.0f) {
                HuAudSeqPlay(0x3D);
                break;
            }
        } else {
            func_8001F9E4_main(lamp->omObj1->model[0], alpha);
            alpha -= 0xC;
        }
        HuPrcVSleep();
    }
    HuVecCopyXYZ(&star->scale, 1.0f, 1.0f, 1.0f);
    shake = func_800EDB98_shared_board(star, 3.0f, 2.0f * k);
    MBPlayerVibrateObjKill(vib);
    HuPrcSleep(30);
    MBDlgWinExec(0x3C, 0x3A2F);
    omDelPrcObj(shake);

    // At the camera, past it, into white.
    star->coords.y -= star->velocity.x;
    HuVecSubtract(&dir, &gCameraList->pos, &star->coords);
    MBVecNormalize(&dir);
    star->coords.y += star->velocity.x;
    for (wiped = 0; star->velocity.x < 1800.0f * k;) {
        star->coords.x += dir.x * 40.2f * k;
        star->velocity.x += dir.y * 40.0f * k;
        star->coords.z += dir.z * 40.2f * k;
        if (star->velocity.x > 300.0f * k && !wiped) {
            wiped = 1;
            WipeColorSet(0xFF, 0xFF, 0xFF);
            WipeCreateOut(0xB, 0x32);
            HuAudFXPlay(0x128);
        }
        HuPrcVSleep();
    }
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }

    // Down by the Star's place.
    starSpace = MBMasuGet(mb1ev_StarMasu[place]);
    guideSpace = MBMasuGet(mb1ev_StarGuideMasu[place]);
    HuVecCopy3F(&starPos, &starSpace->coords);
    MBCameraPos3DSet(&starPos);
    MBCameraFocusModeSet(4);
    MBCameraFocusVecSet(&starPos);
    star->flags &= ~1;
    HuVecCopy3F(&star->coords, &starSpace->coords);
    HuVecSubtract(&dir, &guideSpace->coords, &starSpace->coords);
    MBVecNormalize(&dir);
    star->coords.x -= dir.x * 20.0f * k;
    star->coords.z -= dir.z * 20.0f * k;
    HuAudFXPlay(0x129);
    WipeCreateIn(0xB, 0x32);
    for (star->velocity.x = 100.0f * k; star->velocity.x > 30.0f * k; star->velocity.x -= 3.0f * k) {
        HuPrcVSleep();
    }
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }

    HuPrcChildLink(HuPrcCurrentGet(), func_800ED128_shared_board(&star->rot, &dir, &star->rot, 0x10));
    HuPrcChildWait();
    shake = func_800EDB98_shared_board(star, 3.0f, 2.0f * k);
    MBDlgWinExec(0x3C, 0x3A30);
    HuAudFXPlay(0x12C);
    MBMotionSet(star, -1, 0);
    HuPrcSleep(20);

    // The Star there comes away with it.
    for (i = 0; i < 8; i++) {
        if (D_8011FA98_ChillyWaters[i] != NULL) {
            omDelPrcObj(D_8011FA98_ChillyWaters[i]);
            D_8011FA98_ChillyWaters[i] = NULL;
        }
    }
    taken = D_8011FA78_ChillyWaters[place];
    HuAudSeqFadeOut(0x5A);
    for (spin = 0.0f, left = 0; taken->velocity.x < 400.0f * k;) {
        taken->velocity.x += 3.0f * k;
        taken->coords.x += dir.x * 3.0f * k;
        taken->coords.z += dir.z * 3.0f * k;
        taken->rot.x = -sindf(spin);
        taken->rot.z = cosdf(spin);
        spin += 45.0f;
        if (spin > 360.0f) {
            spin -= 360.0f;
        }
        if (taken->velocity.x > 50.0f * k && !left) {
            left = 1;
            if (func_800DEB2C_shared_board(system->current_player_index) == 3) {
                GWBoardFlagSet(0x17);
            } else {
                GWBoardFlagClear(0x17);
            }
            WipeColorSet(0, 0, 0);
            omDelPrcObj(shake);
            func_800EDA58_shared_board();
            func_800FC8A4_shared_board();
            func_800FF7F0_shared_board(2);
            func_800FCA14_shared_board();
            func_8004A0E0_main();
        }
        HuPrcVSleep();
    }
    HuPrcSleep(-1);
}

// The other items' models over a player: the Barter Box and the Plunder Chest come down from 100 to 30 as the lamps
// do, the Lucky Charm's coin too, tossed to 110 and caught at 30, and Game Guy, whom it calls, stands at 30 (as on his
// own space). Each is MP3's height in the model's velocity.x, which func_800D93C0 adds to its place as it draws it, so
// it is multiplied there, by the model's number: what the items' code compares the height with, and the shadow it fades
// by, stay MP3's. The Koopa Kard's is left alone: MP1's boards have no bank, and don't give it.

#define MODEL_BARTER_BOX 0x20
#define MODEL_PLUNDER_CHEST 0x21
#define MODEL_GAME_GUY 0x3E
#define MODEL_LUCKY_CHARM 0x43

static s32 item_model(Object* model) {
    switch (model->unk8) {
    case MODEL_BARTER_BOX:
    case MODEL_PLUNDER_CHEST:
    case MODEL_GAME_GUY:
    case MODEL_LUCKY_CHARM:
        return 1;
    }
    return 0;
}

// Game Guy on a guest board. MP3 has him about as tall as a space is wide (0.9 of one, at 1.6 times a player). MP1's
// spaces are small beside its pieces, so as big against the player as on MP3's he is two spaces tall there: at half his
// size he is about a space tall, a little less than a player. MP2's boards come out as MP3's do, and he is drawn a
// little smaller there too, as he was asked to be (#1147): still taller than a player. His height over the player is
// left, which keeps his feet over the player's head as he talks, and the two together as he flies off with them.
#define MP1_GAME_GUY_SCALE 0.5f
#define MP2_GAME_GUY_SCALE 0.85f

static f32 model_size(Object* model) {
    if (model->unk8 != MODEL_GAME_GUY || !combined_board_is_guest()) {
        return 1.0f;
    }
    return combined_board_scale() > 1.0f ? MP1_GAME_GUY_SCALE : MP2_GAME_GUY_SCALE;
}

typedef struct {
    Object* model;
    f32 scale;
} BoardModelWork;

extern u8 D_800D6A90_main; // the board's models held still
f32 mp_play_aspect_ratio(void);

// A board model's process: its place, its size and whether it is on the screen. MP3's hook of it (its us.toml), which
// stretches that check with a wide window, is not in a patch, so it is done here.
RECOMP_PATCH void func_800D93C0_shared_board_000ECFE0(omObjData* obj) {
    BoardModelWork* work = obj->data;
    Object* model = work->model;
    f32 height;
    f32 size;
    f32 widening;
    f32 pos[2];

    if ((D_800D6A90_main == 0 || (model->flags & 0x10)) && model->velocity.z != 0.0f) {
        model->velocity.y += model->velocity.z;
        model->velocity.x += model->velocity.y;
        if (model->velocity.x < 0.0f) {
            model->velocity.x = 0.0f;
            model->velocity.y = 0.0f;
            model->velocity.z = 0.0f;
        }
    }
    if (!(model->flags & 4)) {
        obj->rot.y = MBVecAngleGet(&model->rot);
    }

    height = model->velocity.x;
    if (item_model(model)) {
        height *= combined_board_scale();
    }
    obj->trans.x = model->coords.x;
    obj->trans.y = model->coords.y + height;
    obj->trans.z = model->coords.z;
    size = work->scale * MBBackMdlScaleGet() * model_size(model);
    obj->scale.x = model->scale.x * size;
    obj->scale.y = model->scale.y * size;
    obj->scale.z = model->scale.z * size;

    if (!(D_80105706_shared_board & 1) || !(model->flags & 8)) {
        MBModelAttrSetDispOff(model);
        return;
    }
    if (model->flags & 2) {
        MBCamera3Dto2D(&model->coords, pos);
        widening = mp_play_aspect_ratio() / (4.0f / 3.0f);
        if (widening > 1.0f) {
            pos[0] = 160.0f + (pos[0] - 160.0f) / widening;
        }
        if (pos[0] > 370.0f || pos[0] < -50.0f || pos[1] > 290.0f || pos[1] < -20.0f) {
            MBModelAttrSetDispOff(model);
            return;
        }
    }
    MBModelAttrSetDispOn(model);
}

typedef struct {
    Object* burst;
    Object* coin;
    s32 motion;
    s32 stop;
} CharmBurst;

// The burst the Lucky Charm's coin turns into Game Guy in, 10 under the coin.
RECOMP_PATCH void func_80114590_ChillyWaters(void) {
    CharmBurst* work = HuPrcCurrentGet()->user_data;
    Object* burst = work->burst;

    MBMotionSet(burst, -1, work->motion);
    HuVecCopy3F(&burst->coords, &work->coin->coords);
    burst->coords.y += (work->coin->velocity.x - 10.0f) * combined_board_scale();
    func_800D9A40_shared_board(burst);
    while (!MBMotionCheck(burst) && work->stop == 0) {
        HuPrcVSleep();
    }
    MBModelKill(burst);
    omDelPrcObj(NULL);
}

extern Object* D_8011FB78_ChillyWaters;     // the Lucky Charm's coin
extern s32 D_8011E490_ChillyWaters;         // the player it was used on, once the camera is there
extern u8 D_8011E494_ChillyWaters[];        // Game Guy's three minigames
extern u8 D_8011E498_ChillyWaters[];        // and their chances
extern u16 D_8011E49C_ChillyWaters[][2];    // what a computer player's coins are multiplied by, and its chance
extern u8 D_800CB99C_main;
void MB1_MapScrollCancel(void);
void func_80049FB8_main(void);
s32 MB1Ev_YesNoChoiceGet(DecisionTreeNonLeafNode* arg0, s32 arg1);
void func_80114650_ChillyWaters(void); // the coin's throw
void func_8010A3B8_ChillyWaters(s32 speaker, s32 message, s32 arg2, s32 player);

static void charm_height_down(Object* model, f32 to) {
    while (model->velocity.x > to) {
        model->velocity.x -= 1.0f;
        HuPrcVSleep();
    }
}

static void charm_camera_to(GW_PLAYER* player, s16 focus) {
    MBCameraFocusModeSet(focus);
    if (focus == 2) {
        MBCameraFocusStaticPosSet(&player->player_obj->coords);
    }
    MBCameraPos3DSet(&player->player_obj->coords);
}

// The Lucky Charm. The coin's height and Game Guy's are scaled where they are drawn, but not the player's Game Guy flies
// off with: raised by MP3's 4 a frame they stayed behind on an MP1 board.
RECOMP_PATCH void MB1Ev_ItemGambleCoin(void) {
    GW_SYSTEM* system = &GwSystem;
    Object* gameGuy;
    Object* coin;
    Object* victim;
    Process* bob;
    s32 flag;
    s32 sel;
    s32 roll;
    s32 won;
    s32 i;

    func_8010FE54_ChillyWaters();
    GwPlayer[system->current_player_index].itemNo[MBItemFind(CUR_PLAYER, ITEM_LUCKY_CHARM)] = ITEM_NONE;
    MBItemRemoveEmpty(system->current_player_index);
    MBStatusItemIconSprReinit(system->current_player_index);
    MBStatusShrink(-1);
    MBStatusItemDispSetAll(0);
    MBStatusGrow(-1);

    gameGuy = MBModelCreate(MODEL_GAME_GUY, NULL);
    Hu3DModelScaleSet(gameGuy->omObj1->model[0], 0.0f, 0.0f, 0.0f);
    MBModelTempAllocFree(gameGuy);
    gameGuy->velocity.x = 30.0f;
    MBModelDispOff(gameGuy);

    coin = MBModelCreate(MODEL_LUCKY_CHARM, NULL);
    D_8011FB78_ChillyWaters = coin;
    func_8001C2FC_main(coin->omObj1->model[0], 0x20000, 0x20000);
    func_8001C448_main(coin->omObj1->model[0]);
    func_8001C954_main(coin->omObj1->model[0]);
    func_8001C514_main(coin->omObj1->model[0]);
    HuVecCopy3F(&coin->coords, &MBPlayerGet(CUR_PLAYER)->player_obj->coords);
    func_8001C814_main(coin->omObj1->model[0], 2, 1);
    coin->velocity.x = 100.0f;
    HuAudFXPlay(0x14B);
    charm_height_down(coin, 30.0f);

    while (1) {
        MBDlgWinInsertCreate(-1, 0x5C00, GwPlayer[0].chr + 0x1C00, GwPlayer[1].chr + 0x1C00, GwPlayer[2].chr + 0x1C00,
                             GwPlayer[3].chr + 0x1C00, 0);
        sel = MB1Ev_YesNoChoiceGet(NULL, 0);
        MBDlgWinClose();
        MBDlgWinKill();
        if (sel >= 0 && sel < 4) {
            break;
        }
        if (sel == 4) {
            sel = func_800EF0D8_shared_board(0);
            break;
        }
        MB1_MapScrollCancel();
        D_800CB99C_main = 1;
        func_80049FB8_main();
    }

    flag = 1;
    omAddPrcObj(func_80114650_ChillyWaters, 0x4002, 0, 0)->user_data = &flag;
    while (*(volatile s32*)&flag) {
        HuPrcVSleep();
    }
    if (sel != system->current_player_index) {
        WipeCreateOut(0, 0x10);
        HuPrcSleep(0x10);
        D_8011E490_ChillyWaters = sel;
        charm_camera_to(MBPlayerGet(sel), 2);
        HuPrcVSleep();
        HuPrcSleep(10);
        WipeCreateIn(0, 0x10);
        HuPrcSleep(0x10);
    } else {
        HuPrcSleep(30);
        D_8011E490_ChillyWaters = sel;
    }
    flag = 1;
    while (*(volatile s32*)&flag) {
        HuPrcVSleep();
    }

    victim = MBPlayerGet(sel)->player_obj;
    bob = func_800EDB98_shared_board(gameGuy, 5.0f, 2.0f);
    HuVecCopy3F(&gameGuy->coords, &victim->coords);
    func_800D9A40_shared_board(gameGuy);
    gameGuy->scale.x = gameGuy->scale.y = gameGuy->scale.z = 0.0f;
    while (gameGuy->scale.x < 1.0f) {
        gameGuy->scale.x = gameGuy->scale.y = gameGuy->scale.z += 0.2f;
        HuPrcVSleep();
    }
    MBPlayerVibrate(sel, 4);
    HuAudFXPlay(0x2A1);

    if (GwPlayer[sel].coin == 0) {
        func_8010A3B8_ChillyWaters(0xA, 0x2F01, -1, sel);
        omDelPrcObj(bob);
        while (gameGuy->velocity.x <= 100.0f) {
            gameGuy->velocity.x += 4.0f;
            HuPrcVSleep();
        }
        MBModelKill(gameGuy);
        WipeCreateOut(9, 0x10);
        HuPrcSleep(0x11);
        charm_camera_to(MBPlayerGet(CUR_PLAYER), 1);
        HuPrcSleep(5);
        WipeCreateIn(9, 0x10);
        HuPrcSleep(0x11);
        return;
    }

    func_8010A3B8_ChillyWaters(0xA, 0x2F00, -1, sel);
    GwPlayer[sel].gameCoin = GwPlayer[sel].coin;
    MBCoinChangeCreate(sel, -GwPlayer[sel].coin);
    MBCoinTakeCreate(sel, -GwPlayer[sel].coin);
    HuPrcSleep(30);
    func_8010A3B8_ChillyWaters(0xA, 0x2F02, -1, sel);
    omDelPrcObj(bob);
    while (gameGuy->velocity.x >= 10.0f) {
        gameGuy->velocity.x -= 2.0f;
        HuPrcVSleep();
    }
    HuPrcSleep(30);
    while (gameGuy->velocity.x < 100.0f) {
        gameGuy->velocity.x += 4.0f;
        victim->velocity.x += 4.0f * combined_board_scale();
        HuPrcVSleep();
    }

    if (MBPlayerComCheck(sel) != 0 && system->show_com_minigames != 0) {
        WipeCreateOut(9, 0x10);
        HuPrcSleep(0x11);
        MBModelKill(gameGuy);
        func_800EE688_shared_board(victim, 0.0f, 0.0f);
        victim->velocity.x = 0.0f;
        HuPrcSleep(5);
        WipeCreateIn(9, 0x10);
        HuPrcSleep(0x11);
        roll = MBRand(100.0f) + 1;
        for (i = 0; i < 6; i++) {
            if (D_8011E49C_ChillyWaters[i][1] >= roll) {
                break;
            }
        }
        if (D_8011E49C_ChillyWaters[i][0] != 0) {
            char text[16];

            won = GwPlayer[sel].gameCoin * D_8011E49C_ChillyWaters[i][0];
            if (won >= 1000) {
                won = 999;
            }
            sprintf(text, "%d", won);
            MBDlgWinInsertCreate(-1, 0x2F03, (s32)text, 0, 0, 0, 0);
            MBDlgWinClose();
            MBDlgWinKill();
            MBCoinChangeCreate(sel, won);
            MBCoinTakeCreate(sel, won);
            HuPrcSleep(20);
        } else {
            MBDlgWinExec(-1, 0x2F04);
        }
        HuPrcSleep(10);
        WipeCreateOut(9, 0x10);
        HuPrcSleep(0x11);
        charm_camera_to(MBPlayerGet(CUR_PLAYER), 1);
        HuPrcSleep(5);
        WipeCreateIn(9, 0x10);
        HuPrcSleep(0x11);
        return;
    }

    if (func_800DEB2C_shared_board(system->current_player_index) == 3) {
        GWBoardFlagSet(0x17);
    } else {
        GWBoardFlagClear(0x17);
    }
    for (i = 0; i < 4; i++) {
        GwPlayer[i].group = 1;
    }
    MBPlayerGet(sel)->group = 0;
    roll = MBRand(100.0f);
    for (i = 0; i < 2; i++) {
        if (roll < D_8011E498_ChillyWaters[i]) {
            break;
        }
    }
    system->minigame_index = D_8011E494_ChillyWaters[i];
    system->playerIndexVisitingBowser = sel;
    func_800FC998_shared_board();
    func_8004A0E0_main();
    func_800FF7F0_shared_board(2);
    HuPrcSleep(-1);
}

extern s16 D_80102C50_shared_board; // the two players the Warp Block swaps
extern s16 D_80102C52_shared_board;
extern s32 mbCharNameMesTbl[];
void MBItemWarpBlockSwapInit(void);

// A player drawn out thin into the air, 6 up a frame (out), or back from there. Its light is the
// caller's to end.
static Object* warp_stretch(Object* player, s32 out) {
    Object* light;
    f32 part;
    s32 i;

    HuAudFXPlay(0x107);
    light = MBModelCreate(0x1C, NULL);
    MBMotionSet(light, -1, 0);
    HuVecCopy3F(&light->coords, &player->coords);
    for (i = 0; i < 15; i++) {
        part = (out ? i : 14 - i) / 15.0f;
        player->scale.x = 1.0f - part;
        player->scale.y = 1.0f + part;
        player->scale.z = 1.0f - part;
        player->velocity.x += (out ? 6.0f : -6.0f) * combined_board_scale();
        HuPrcVSleep();
    }
    return light;
}

// The Warp Block's swap: the first player goes up, the second goes up and comes down at the first's space, then the first
// at the second's.
RECOMP_PATCH void MBItemWarpBlockSwap_000F5FB0(void) {
    GW_PLAYER* first;
    GW_PLAYER* second;
    Object* light;
    s32 i;

    MBCameraFocusModeSet(0);
    first = MBPlayerGet(D_80102C50_shared_board);
    second = MBPlayerGet(D_80102C52_shared_board);
    first->stat |= 4;
    second->stat |= 4;

    light = warp_stretch(first->player_obj, 1);
    HuVecCopyXYZ(&first->player_obj->scale, 0.0f, 0.0f, 0.0f);
    HuPrcVSleep();
    first->player_obj->flags &= ~2;
    MBModelDispOff(first->player_obj);
    MBModelKill(light);
    MBModelKill(warp_stretch(second->player_obj, 1));

    MBPlayerMasuSwap(D_80102C50_shared_board, D_80102C52_shared_board);
    MBPlayerPosMasuSet(D_80102C50_shared_board, MBMasuLinkMasuIdGet(first->clink, first->cidx));
    MBPlayerPosMasuSet(D_80102C52_shared_board, MBMasuLinkMasuIdGet(second->clink, second->cidx));
    MBModelKill(warp_stretch(second->player_obj, 0));
    MBPlayerVibrate(D_80102C52_shared_board, 3);

    WipeCreateOut(0, 16);
    HuPrcSleep(16);
    func_800E9AF0_shared_board(&first->player_obj->coords, 0);
    for (i = 0; i < 4; i++) {
        MBPlayerPosFixSet(i, 1);
    }
    WipeCreateIn(0, 16);
    HuPrcSleep(16);
    first->player_obj->flags |= 2;
    MBModelDispOn(first->player_obj);
    MBModelKill(warp_stretch(first->player_obj, 0));
    MBPlayerVibrate(D_80102C50_shared_board, 3);
    first->stat &= ~4;
    second->stat &= ~4;

    if (D_80102C50_shared_board != MBPlayerTurnGet()) {
        HuPrcSleep(15);
        WipeCreateOut(0, 16);
        HuPrcSleep(16);
        func_800E9AF0_shared_board(&MBPlayerGet(CUR_PLAYER)->player_obj->coords, 0);
        WipeCreateIn(0, 16);
        HuPrcSleep(16);
    }
    HuPrcSleep(15);
    MBDlgWinInsertCreate(-1, 0x3A10, mbCharNameMesTbl[GwPlayer[D_80102C50_shared_board].chr],
                         mbCharNameMesTbl[GwPlayer[D_80102C52_shared_board].chr], 0, 0, 0);
    MBDlgWinClose();
    MBDlgWinKill();
    MBCameraFocusModeSet(1);
    MBItemWarpBlockSwapInit();
    omDelPrcObj(NULL);
}

extern Object* D_8011FB98_ChillyWaters[]; // each player's mushroom

// The Poison or Reverse Mushroom a player was given (0 and 1; 2 and 3 are MP3's two others), growing 20 over their
// feet, then circling them there, up to 5 out, until it has worked.
RECOMP_PATCH void func_80116904_ChillyWaters(s32 playerNo, s32 type) {
    Object* mushroom = D_8011FB98_ChillyWaters[playerNo];

    if (mushroom != NULL) {
        func_800D9A40_shared_board(mushroom);
        return;
    }
    mushroom = MBModelCreate(type >= 0 && type < 3 ? 0x3F + type : 0x42, NULL);
    MBModelTempAllocFree(mushroom);
    D_8011FB98_ChillyWaters[playerNo] = mushroom;
    mushroom->flags |= 2;
    HuVecCopy3F(&mushroom->coords, &MBPlayerGet(playerNo)->player_obj->coords);
    mushroom->velocity.x = 20.0f * combined_board_scale();
    MBVecForwardSet(&mushroom->rot);
}

RECOMP_PATCH void func_80116758_ChillyWaters(omObjData* obj) {
    f32 k = combined_board_scale();
    Object* player;
    Object* mushroom;

    if (GwSystem.current_player_index == 4 && obj->work[2] == 0) {
        if (obj->work[1] == 0) {
            obj->work[1] = 40;
            return;
        }
        obj->work[1]--;
        if (obj->work[1] != 0) {
            return;
        }
        obj->work[2] = 1;
    }

    player = MBPlayerGet(obj->work[0])->player_obj;
    mushroom = D_8011FB98_ChillyWaters[obj->work[0]];
    HuVecCopy3F(&mushroom->coords, &player->coords);
    mushroom->velocity.x = player->velocity.x + 20.0f * k;
    HuVecCopy3F(&mushroom->rot, &player->rot);
    mushroom->coords.x += sindf(obj->rot.x) * obj->trans.x * k;
    mushroom->coords.z += cosdf(obj->rot.x) * obj->trans.x * k;

    obj->rot.x += 5.0f;
    if (obj->rot.x >= 360.0f) {
        obj->rot.x -= 360.0f;
    }
    if (obj->trans.x <= 5.0f) {
        obj->trans.x += 0.25f;
    }

    if (player->flags & 8) {
        func_800D9A40_shared_board(mushroom);
    } else {
        MBModelDispOff(mushroom);
    }
}
