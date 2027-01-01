// A party's battle spaces (docs/boards.md, "An MP1 board's battle spaces") on the board MP1 draws for a scene of its own.
// MP1 has no such kind of space, but its table of ten has one without a picture: the start's. For a scene of a party with
// battle spaces that picture is MP2's Battle one, those spaces are of that kind, and the start is of none, which has no
// picture either. A scene is played by its overlay, not by a space's kind, so nothing else sees it. Its Game Guy space
// (docs/boards.md, "A guest board's Game Guy spaces") is of an eleventh kind, drawn here after the ten.
#include "patches.h"
#include "spaces.h"

// src/combined.cpp's (mp1-patches/panels.c names the first one's address).
s32 combined_panel_file(s32 file);
s32 combined_battle_space(s32 n); // the party's n-th battle space, -1 none
__asm__(".globl combined_battle_space\n combined_battle_space = 0x8F000F14\n");

// MP2's round Battle picture on the board and on the map view (src/combined.cpp's FROM_MP2 before their numbers).
#define FILE_BATTLE 0x020A0035
#define FILE_BATTLE_MAP 0x020A0053

s32 combined_game_guy_space(void); // the party's Game Guy space, -1 none
__asm__(".globl combined_game_guy_space\n combined_game_guy_space = 0x8F000F28\n");
// The round green ? picture at pixels (32x32, RGBA32) with MP3's Game Guy in place of its ?, made the map view's 8x8
// where map is set.
void combined_game_guy_picture(u8* pixels, s32 map);
__asm__(".globl combined_game_guy_picture\n combined_game_guy_picture = 0x8F000F24\n");

#define SPACE_TYPE_GAME_GUY SPACE_TYPE_TOTAL
#define FILE_HAPPENING 0x000A0040 // MP1's own ? picture on the board
static u8* game_guy_pic;

void LoadSpaceTextures(s16 type);
void func_8003C2D0(s32 arg0);
void func_80053020(void);
void func_80053064(void);
void func_800532E0(void);
void func_800544E4(void);
void func_80045680(void);
void func_800434E4(void);
void func_80046720(void);
void func_8003FCD4(void);
void func_8006CEA0(void);
void func_80053080(void);

// Of the spaces' drawing (MP1's RenderSpaces at 0x8004BA04): its setup, each kind's size (the map's table after the
// board's is the third set's), and its two quads, by their physical addresses.
extern Gfx D_800C5120[];
extern f32 D_800C504C[];
#define SPACE_VERTS_BOARD ((Vtx*)0x000C50A0)
#define SPACE_VERTS_MAP ((Vtx*)0x000C50E0)
void func_8001D658(s16 camera, Gfx** gfx);
void func_8001D7DC(s16 camera, Gfx** gfx);
void func_800A0B90(Matrix4f to, void* from);
void func_800A0A20(Matrix4f from, void* to);
void MtxTranslate(Matrix4f m, f32 x, f32 y, f32 z);
void MtxScale(Matrix4f m, f32 x, f32 y, f32 z);

#define BACKGROUNDS 0xFE2310 // where the boards' backgrounds are in the ROM
#define UNK_EC (*(s16*)0x800D86EC)
#define UNK_EE (*(s16*)0x800D86EE)
#define UNK_F0 (*(s16*)0x800D86F0)

RECOMP_PATCH void LoadSpaceTextures(s16 type) {
    u32* files = type == 0 ? D_800C4FD4 : type == 1 ? D_800C4FFC : D_800C5024;
    s32 battle = combined_battle_space(0) < 0 || type > 1 ? 0 :
        combined_panel_file(type == 0 ? FILE_BATTLE : FILE_BATTLE_MAP);
    s32 i;

    D_800D8140 = type;
    for (i = 0; i < SPACE_TYPE_TOTAL; i++) {
        s32 file = i == SPACE_TYPE_START ? battle : files[i];
        D_800D8118[i] = file != 0 ? DataRead(file) : NULL;
    }
    game_guy_pic = combined_game_guy_space() < 0 || type > 1 ? NULL : DataRead(FILE_HAPPENING);
    if (game_guy_pic != NULL) {
        combined_game_guy_picture(game_guy_pic + 0x10, type == 1);
    }
}

RECOMP_PATCH void FreeSpaceTextures(void) {
    s32 i;

    for (i = 0; i < SPACE_TYPE_TOTAL; i++) {
        if (D_800D8118[i] != NULL) {
            DataClose(D_800D8118[i]);
        }
        D_800D8118[i] = NULL;
    }
    if (game_guy_pic != NULL) {
        DataClose(game_guy_pic);
    }
    game_guy_pic = NULL;
}

// The spaces, each kind's picture loaded once: MP1's, with the Game Guy space's kind after its ten.
RECOMP_PATCH void RenderSpaces(void** displayList, void* camera, u8 again) {
    Gfx** gfx = (Gfx**)displayList;
    s32 map = D_800D8140 == 1;
    s32 side = map ? 8 : 32;
    Vtx* verts = map ? SPACE_VERTS_MAP : SPACE_VERTS_BOARD;
    f32* sizes = D_800D8140 == 0 || map ? D_800C504C : D_800C504C + SPACE_TYPE_TOTAL;
    s32 kind;
    s32 i;

    if (again != 0 || D_800F3290 == 0) {
        return;
    }
    gSPDisplayList((*gfx)++, D_800C5120);
    func_8001D658(0, gfx);
    func_8001D7DC(0, gfx);
    for (kind = 0; kind <= SPACE_TYPE_GAME_GUY; kind++) {
        u8* pic = kind == SPACE_TYPE_GAME_GUY ? game_guy_pic : (u8*)D_800D8118[kind];
        f32 size = sizes[kind == SPACE_TYPE_GAME_GUY ? SPACE_TYPE_HAPPENING : kind];

        if (pic == NULL) {
            continue;
        }
        gDPLoadTextureBlock((*gfx)++, pic + 0x10, G_IM_FMT_RGBA, G_IM_SIZ_32b, side, side, 0,
            G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
        for (i = 0; i < spaceCnt; i++) {
            BoardSpace* space = BoardSpaceGet(i);
            Matrix4f m;
            Mtx* out;

            if (space->spaceType != kind || !(space->unk0 & 1)) {
                continue;
            }
            func_800A0B90(m, (u8*)camera + 0x40);
            MtxTranslate(m, space->coords.x, space->coords.y, space->coords.z);
            MtxScale(m, size * space->sx, 1.0f, size * space->sz);
            out = &((Mtx*)D_800F374C)[D_800ED52C++];
            func_800A0A20(m, out);
            gSPMatrix((*gfx)++, OS_K0_TO_PHYSICAL(out), G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
            gSPVertex((*gfx)++, verts, 4, 0);
            gSP1Quadrangle((*gfx)++, 0, 1, 2, 3, 0);
        }
    }
}

// A board made: its background, spaces, models and the rest, then the party's battle spaces.
RECOMP_PATCH void func_80056A08(s32 arg0, s16 arg1, s32 arg2, s32 arg3) {
    s32 i;

    LoadBackgroundData((void*)BACKGROUNDS);
    if (arg0 >= 0) {
        LoadBackgroundIndex(arg0);
    }
    LoadInitialSpaceTextures();
    if (arg1 >= 0) {
        LoadBoardSpaces(0xA, arg1);
        if (D_800D8118[SPACE_TYPE_START] != NULL) {
            for (i = 0; i < spaceCnt; i++) {
                if (BoardSpaceGet(i)->spaceType == SPACE_TYPE_START) {
                    BoardSpaceTypeSet(i, SPACE_TYPE_INVISIBLE);
                }
            }
            for (i = 0; i < 4 && combined_battle_space(i) >= 0; i++) {
                BoardSpaceTypeSet(combined_battle_space(i), SPACE_TYPE_START);
            }
        }
        if (game_guy_pic != NULL) {
            BoardSpaceTypeSet(combined_game_guy_space(), SPACE_TYPE_GAME_GUY);
        }
    }
    func_8003C2D0(arg2);
    MBModelInit();
    func_80053020();
    func_80053064();
    func_800532E0();
    func_800544E4();
    func_80045680();
    func_800434E4();
    func_80046720();
    func_8003FCD4();
    func_8006CEA0();
    UNK_EC = -1;
    UNK_EE = 0;
    UNK_F0 = 0;
    func_80053080();
}
