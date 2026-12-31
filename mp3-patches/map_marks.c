// The Board view's marks on a guest board. MP3's Board view (MBMapFullMain) draws each mark put up for it
// (func_800D771C_shared_board, func_800D7790_shared_board) with a picture of its own files' (D_801007A0, by the mark's
// kind). MP2's and MP1's map views (MP2's 8004232C, MP1's 8003CAB4) are the same code with their own pictures, so on a
// guest board the picture is its own game's (combined_map_mark_file, mp3-patches/boards.c). DataRead is hooked by MP3's
// own config and can't be patched to read a guest's file, so the function that calls it is patched here (#911).

#include "patches.h"
#include "game/board.h"
#include "game/data.h"
#include "game/hmfman.h"
#include "game/sprite.h"
#include "game/util.h"
#include "game/wipe.h"
#include "overlays/ovl_80_shared_board/EC3B0.h"
#include "overlays/ovl_80_shared_board/FA250.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/106640.h"
#include "overlays/ovl_80_shared_board/105D50.h"
#include "overlays/ovl_80_shared_board/EE660.h"
#include "overlays/ovl_80_shared_board/F5B90.h"
#include "combined_map_marks.h"

typedef struct UnkBoard6 {
    /* 0x00 */ s8 unk_00;
    /* 0x04 */ Object* unk4;
    /* 0x08 */ Process *process;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ Vec unk10;
} UnkBoard6;

extern s16 D_801007F4_shared_board[];
extern s16 D_801007FC_shared_board[];
extern s32 D_80102700_shared_board;
extern s16 D_80102704_shared_board;
extern UnkBoard6 D_80102708_shared_board[32];
extern s16 D_80102A88_shared_board[];
extern s16 D_80102A90_shared_board[];
extern UnkBoard8* D_80102A98_shared_board[];
extern s16 D_80102AA8_shared_board;
extern s32 D_801007A0_shared_board[];
extern s16 D_801007D4_shared_board[][4];
extern s32 D_80100804_shared_board[];
extern s32 D_80100824_shared_board[];
extern s32 D_80105990_shared_board;

Process* MBMapFullStarGlowCreate_000EB5F0(s16 group, s16 sprite);
void MBMapFullStarGlowKill_000EB410(void);
void MBMapFullLineFlash_000EB970(void);
void MBMapFullLineCreate(void);
void func_800D7D00_shared_board(void);

// MP3's (EB2F0.c), but for the pictures of the marks and of the glow over a Star's.
RECOMP_PATCH void MBMapFullMain_000EBB7C(void) {
    Vec2f sp10;
    f32 sp18[2];            /* MBCamera3Dto2D target (sp18/sp1C) */
    s32 userData;        /* sp24 */
    s32 savedBack;       /* sp2C */
    s16 sel;             /* sp36 */
    Process *lineFlash;  /* sp3C */
    GW_PLAYER *player;
    UnkBoard6 *entry;
    UnkBoard8 *iconGrp;  /* temp_fp */
    UnkBoard8 *charGrp;  /* temp_s6 */
    Unk3 *help0, *help1;
    Vec *pos;
    f32 savedZoom;
    s16 mid, y;
    s16 dir;
    s32 i, j, k;
    void *data;

    userData = (s32)HuPrcCurrentGet()->user_data; //this is correct, usage is strange here
    savedBack = D_80105990_shared_board;
    sel = 0;

    for (i = 0; i < 4; i++) {
        if (MBPlayerComCheck(i) != 0) {
            continue;
        }
        if (GwPlayer[i].pad == userData) {
            sel = i;
            break;
        }
    }

    D_80102AA8_shared_board = sel;
    savedZoom = MBCameraZoomGet();
    MBCameraPos2DGet(&sp10);
    WipeCreateOut(0, 8);
    HuPrcSleep(8);
    func_800EA358_shared_board();
    MBStatusHideAll();
    func_800DC024_shared_board(userData);
    HuPrcVSleep();
    HmfPauseF = 1;
    D_80105706_shared_board &= ~1;
    func_800DBEC0_shared_board(GwSystem.current_player_index);
    func_800DC024_shared_board(GwSystem.current_player_index);
    func_800EA6B0_shared_board(1);
    MBBackKill();
    MBBackLoad(D_80102700_shared_board);
    iconGrp = func_800F2C48_shared_board(0x20, 0);

    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        player = MBPlayerGet(i);
        MBCamera3Dto2D(&MBMasuGet(MBMasuLinkMasuIdGet(player->clink, player->cidx))->coords, sp18);
        D_80102A88_shared_board[i] = sp18[0];
        D_80102A90_shared_board[i] = sp18[1];
    }

    
    for (i = 0, j = 0; j < ARRAY_COUNT(D_80102708_shared_board); i++, j++) {
        entry = &D_80102708_shared_board[j];
        if (entry->unk_00 >= 0) {
            s32 kind = combined_map_mark_kind(entry->unk_00);

            data = combined_map_mark_file(kind);
            if (data == NULL) {
                data = DataRead(D_801007A0_shared_board[kind]);
            }
            iconGrp->model[i] = func_80055810_main(data);
            func_80055024_main(iconGrp->spriteGroup, i, iconGrp->model[i], 0);
            HuSprAttrSet(iconGrp->spriteGroup, i, 0x01001000);
            if (entry->unk4 != NULL) {
                MBCamera3Dto2D(&entry->unk4->coords, sp18);
            } else {
                MBCamera3Dto2D(&entry->unk10, sp18);
            }
            
            mid = (s32)sp18[0] + entry->unkC;
            y   = (s32)sp18[1] + entry->unkE;
            func_80054904_main(iconGrp->spriteGroup, i, mid, y);
            HuSprPriSet(iconGrp->spriteGroup, i, ~y);
            DataClose(data);
            if (kind == MAP_MARK_STAR) {
                i++;
                data = combined_map_mark_file(MAP_MARK_GLOW);
                if (data == NULL) {
                    data = DataRead(0x1301D3);
                }
                iconGrp->model[i] = func_80055810_main(data);
                func_80055024_main(iconGrp->spriteGroup, i, iconGrp->model[i], 0);
                HuSprAttrSet(iconGrp->spriteGroup, i, 0x01001808);
                func_80054904_main(iconGrp->spriteGroup, i, mid, y - 1);
                HuSprPriSet(iconGrp->spriteGroup, i, 0xFFFF);
                DataClose(data);
                entry->process = MBMapFullStarGlowCreate_000EB5F0(iconGrp->spriteGroup, i);
            }
        }
    }

    MBMapFullLineCreate();
    lineFlash = omAddPrcObj(MBMapFullLineFlash_000EB970, 0x1005, 0, 0);
    charGrp = func_800F2C48_shared_board(8, 0);

    for (i = 0; i < 4; i++) {
        player = MBPlayerGet(i);
        data = DataRead(D_80100804_shared_board[player->chr]);
        charGrp->model[i] = func_80055810_main(data);
        func_80055024_main(charGrp->spriteGroup, i, charGrp->model[i], 0);
        HuSprPriSet(charGrp->spriteGroup, i, 1);
        HuSprAttrSet(charGrp->spriteGroup, i, 0x01001000);
        func_80054904_main(charGrp->spriteGroup, i,
                            D_801007F4_shared_board[i] - 0x1E,
                            D_801007FC_shared_board[i]);
        DataClose(data);

        data = DataRead(D_80100824_shared_board[player->chr]);
        charGrp->model[i+4] = func_80055810_main(data);
        func_80055024_main(charGrp->spriteGroup, i + 4, charGrp->model[i + 4], 0);
        HuSprPriSet(charGrp->spriteGroup, i + 4, 1);
        HuSprAttrSet(charGrp->spriteGroup, i + 4, 0x01001000);
        func_80054904_main(charGrp->spriteGroup, i + 4,
                            D_801007F4_shared_board[i] + 8,
                            D_801007FC_shared_board[i]);
        DataClose(data);
    }

    func_8004A9DC_main(0x60);
    WipeCreateIn(0, 8);
    HuPrcSleep(7);
    help0 = func_800E210C_shared_board(0, 0xC0, 0);
    help1 = func_800E210C_shared_board(4, 0xCE, 0);

    do {
        u16 pad;
        HuPrcVSleep();
        pad = D_800C9520_main[userData];
        dir = -((pad & 0x800) == 0);
        if (pad & 0x400) {
            dir = 1;
        }
        if (D_800C9520_main[userData] & 0x200) {
            dir = 2;
        }
        if (D_800C9520_main[userData] & 0x100) {
            dir = 3;
        }
        if (dir != -1) {
            sel += D_801007D4_shared_board[sel][dir];
        }
        D_80102AA8_shared_board = sel;
    } while (!(D_800D5558_main[userData] & 0xE010));

    WipeCreateOut(0, 8);
    HuPrcSleep(8);
    HmfPauseF = 0;
    MBBackKill();
    MBBackLoad(savedBack);
    MBCameraZoomSet(savedZoom);
    MBCameraPos2DSet(&sp10);
    HuPrcVSleep();
    D_80105706_shared_board |= 1;
    func_800DB884_shared_board(GwSystem.current_player_index);
    func_800DC08C_shared_board(GwSystem.current_player_index);
    MBHelpWinKill(help0);
    MBHelpWinKill(help1);
    omDelPrcObj(lineFlash);
    func_800F2CA4_shared_board(charGrp);
    func_800F2CA4_shared_board(iconGrp);
    func_800D7D00_shared_board();
    MBMapFullStarGlowKill_000EB410();
    func_800EA348_shared_board();
    func_800DC08C_shared_board(userData);
    MBStatusShowAll();
    func_800EA6B0_shared_board(0);
    func_8004A9DC_main(0x7F);
    WipeCreateIn(0, 8);
    HuPrcSleep(8);
    omDelPrcObj(NULL);
}
