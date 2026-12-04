// The combined program's: MP3's minigame roulette, each kind's list (free-for-all, 1 vs 3, 2 vs 2, item, battle and
// duel) drawn from one pool of the kind, MP3's minigames of that kind and MP2's, each by its own name, so the one it
// lands on is the one played (src/combined.cpp plays an MP2 one). tools/build.sh adds this file to MP3's patches for
// the combined program only.
//
// The two functions are lib/marioparty3's (src/overlays/ovl_80_shared_board/F2910.c), as they are but for that:
// MBMgCallListCreate fills the list (up to 5, D_80102C08), each pick drawn again while it is one the list has already,
// one of the last ones played of its kind (MP3's history, D_800CC4A0's recentMinigames, as many as MP3 forbids) or
// one MP3 keeps out of the first turns; MBMgCallListExec turns the cursor, lands, adds the pick to the history and
// sets GwSystem's minigame_index (GWMgNoSet). An MP2 minigame is its ID negated in both (MP3's are 1 to 0x46, an
// empty history entry -1, and MP2's in the pools 0x01 to 0x48), so MP3's own rule keeps a recent one out as it does
// its own. On landing on one, the minigame_index is the first of MP3's own list of the kind, which its board and
// results read for the kind, and the natives tell combined.cpp which MP2 minigame to play.

#include "patches.h"
#include "game/board.h"
#include "overlays/ovl_80_shared_board/F2910.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/F5E80.h"
#include "overlays/ovl_80_shared_board/101840.h"
#include "overlays/ovl_80_shared_board/10C230.h"

// The natives (src/combined.cpp), at addresses of their own past MP3's patches/syms.ld: the pools' MP2 part for a kind
// (0 none, 1 MP2's with MP3's, 2 MP2's alone, for a test) and the minigame landed on, its MP2 ID (0: MP3's).
s32 combined_roulette_mp2(s32 kind);
void combined_roulette_landed(s32 mp2_id);
__asm__(".globl combined_roulette_mp2\n combined_roulette_mp2 = 0x8F000F00\n"
        ".globl combined_roulette_landed\n combined_roulette_landed = 0x8F000F04\n");
// MP3's native (its patches/syms.ld), told the row the cursor is on while the list spins: the engine unpairs the frame
// it wraps from the last name to the first, so the hand and the green highlight are not slid up the list between.
void recomp_hud_cursor_at(u32 key, s32 row);

// F2910.c's.
typedef struct ItemRect {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} ItemRect;

typedef struct ItemSlotEntry {
    /* 0x00 */ s16 obj;
    /* 0x02 */ s16 x;
    /* 0x04 */ s16 y;
    /* 0x06 */ s16 w;
    /* 0x08 */ s16 h;
} ItemSlotEntry; // sizeof 0xA

typedef struct UnkData_CD0A0 {
    s16 unk_00;
    char unk_02[6];
    s8 recentMinigames[MINIGAME_TYPE_END][10];
} UnkData_CD0A0;

typedef struct Unk800CC3DC {
    char unk_00[4];
    s8 unk_04[8];
} Unk800CC3DC;

extern u32 D_800D2094_main;
extern u32 D_80100EE8_shared_board;
extern ItemRect* D_801020B0_shared_board[6];
extern u8* D_801020C8_shared_board[6]; // each kind's minigames
extern u8* D_801020E0_shared_board[6]; // with flag 0x20
extern ItemSlotEntry D_80102BD0_shared_board[5];
extern s8 D_80102C08_shared_board[5];  // the list
extern s8 D_80102C0D_shared_board;     // its kind
extern u8 D_80100E18_shared_board[];   // its length, by kind
extern u8 D_80100EEC_shared_board[];   // D_801020C8's lengths
extern u8 D_80100EF4_shared_board[];   // D_801020E0's
extern u8 D_80100E20_shared_board[];   // how many of the last played the list leaves out
extern u8 D_80100E28_shared_board[];   // with flag 0x20
extern u8 D_80100E9B_shared_board[];
extern u8 D_80100E30_shared_board[][3];
extern Unk800CC3DC D_800CC3DC_main;
extern UnkData_CD0A0 D_800CC4A0_main;
extern omObjData* D_80102C04_shared_board;
extern s16 D_80102C0E_shared_board;
extern s16 D_80102C12_shared_board;
extern u8 D_80100E84_shared_board[];
extern u8 D_80100E8C_shared_board[];
extern s8 D_80100E94_shared_board[][2];
extern u16 D_80102BD4_shared_board;

void MBMgCallCursorFXPlay_000F2910(void);
void MBMgCallCursorSprCreate_000F36F4(void);
void MBMgCallListBgSprCreate_000F360C(void);
void MBMgCallListExec_000F295C(omObjData* arg0);

// MP2's minigames of each kind, by MP2's IDs (its GwSystem's chosenMinigameIndex), with their names in the games' text
// (a message's 0x0B to its 0: ' is 0x5C, - 0x3D, ! 0xC2, comma 0x82). The 4-player, 1 vs 3, 2 vs 2 and battle ones as
// its own board's roulette has them (its ROM's lists, in its order); its item and duel ones in its minigame table's
// order (type 4 and 7 there), as its board draws no list of them: a duel is its board's own (MP2's table of duel
// overlays by board, the minigame table's 0x3B to 0x40 in the same order).
typedef struct Mp2Minigame {
    s8 id;
    const char* name;
} Mp2Minigame;

static const Mp2Minigame mp2_4p[] = {
    { 0x25, "\x0BLava Tile Isle" },
    { 0x26, "\x0BHot Rope Jump" },
    { 0x27, "\x0BShell Shocked" },
    { 0x28, "\x0BToad in the Box" },
    { 0x29, "\x0BMecha\x3DMarathon" },
    { 0x2A, "\x0BRoll Call" },
    { 0x2B, "\x0B" "Abandon Ship" },
    { 0x2C, "\x0BPlatform Peril" },
    { 0x2D, "\x0BTotem Pole Pound" },
    { 0x2E, "\x0B" "Bumper Balls" },
    { 0x30, "\x0B" "Bombs Away" },
    { 0x31, "\x0BTipsy Tourney" },
    { 0x32, "\x0BHoneycomb Havoc" },
    { 0x33, "\x0BHexagon Heat" },
    { 0x34, "\x0BSkateboard Scamper" },
    { 0x35, "\x0BSlot Car Derby" },
    { 0x36, "\x0BShy Guy Says" },
    { 0x37, "\x0BSneak \x5Cn\x5C Snore" },
    { 0x45, "\x0B" "Dizzy Dancing" },
    { 0x46, "\x0BTile Driver" },
    { 0x48, "\x0B" "Deep Sea Salvage" },
};

static const Mp2Minigame mp2_1v3[] = {
    { 0x0F, "\x0B" "Bowl Over" },
    { 0x10, "\x0BRainbow Run" },
    { 0x11, "\x0B" "Crane Game" },
    { 0x12, "\x0BMove to the Music" },
    { 0x13, "\x0B" "Bob\x3Domb Barrage" },
    { 0x14, "\x0BLook Away" },
    { 0x15, "\x0BShock Drop or Roll" },
    { 0x16, "\x0BLights Out" },
    { 0x17, "\x0B" "Filet Relay" },
    { 0x18, "\x0B" "Archer\x3Dival" },
    { 0x47, "\x0BQuicksand Cache" },
};

static const Mp2Minigame mp2_2v2[] = {
    { 0x1A, "\x0BToad Bandstand" },
    { 0x1B, "\x0B" "Bobsled Run" },
    { 0x1C, "\x0BHandcar Havoc" },
    { 0x1E, "\x0B" "Balloon Burst" },
    { 0x1F, "\x0BSky Pilots" },
    { 0x20, "\x0BSpeed Hockey" },
    { 0x21, "\x0B" "Cake Factory" },
    { 0x23, "\x0B" "Dungeon Dash" },
    { 0x24, "\x0BMagnet Carta" },
    { 0x42, "\x0BLooney Lumberjacks" },
    { 0x43, "\x0BTorpedo Targets" },
    { 0x44, "\x0B" "Destruction Duet" },
};

static const Mp2Minigame mp2_item[] = {
    { 0x01, "\x0B" "Bowser Slots" },
    { 0x02, "\x0BRoll Out the Barrels" },
    { 0x03, "\x0B" "Coffin Congestion" },
    { 0x04, "\x0BHammer Slammer" },
    { 0x05, "\x0BGive Me a Brake\xC2" },
    { 0x06, "\x0BMallet\x3DGo\x3DRound" },
};

static const Mp2Minigame mp2_battle[] = {
    { 0x07, "\x0BGrab Bag" },
    { 0x08, "\x0B" "Bumper Balloon Cars" },
    { 0x09, "\x0BRakin\x5C \x5C" "em In" },
    { 0x0B, "\x0B" "Day at the Races" },
    { 0x0C, "\x0B" "Face Lift" },
    { 0x0D, "\x0B" "Crazy Cutters" },
    { 0x0E, "\x0BHot Bob\x3Domb" },
    { 0x41, "\x0B" "Bowser\x5Cs Big Blast" },
};

static const Mp2Minigame mp2_duel[] = {
    { 0x3B, "\x0BQuick Draw Corks" },
    { 0x3C, "\x0BSaber Slashes" },
    { 0x3D, "\x0BMushroom Brew" },
    { 0x3E, "\x0BTime Bomb" },
    { 0x3F, "\x0BPsychic Safari" },
    { 0x40, "\x0BRock\x82 Paper\x82 Mario" },
};

static const Mp2Minigame* mp2_pool(s32 kind, s32* count) {
    switch (kind) {
        case MINIGAME_4P:
            *count = ARRAY_COUNT(mp2_4p);
            return mp2_4p;
        case MINIGAME_1V3:
            *count = ARRAY_COUNT(mp2_1v3);
            return mp2_1v3;
        case MINIGAME_2V2:
            *count = ARRAY_COUNT(mp2_2v2);
            return mp2_2v2;
        case MINIGAME_ITEM:
            *count = ARRAY_COUNT(mp2_item);
            return mp2_item;
        case MINIGAME_BATTLE:
            *count = ARRAY_COUNT(mp2_battle);
            return mp2_battle;
        case MINIGAME_1V1:
            *count = ARRAY_COUNT(mp2_duel);
            return mp2_duel;
    }
    *count = 0;
    return NULL;
}

static const char* mp2_name(s32 kind, s32 id) {
    s32 count;
    const Mp2Minigame* pool = mp2_pool(kind, &count);
    s32 i;

    for (i = 0; i < count; i++) {
        if (pool[i].id == id) {
            return pool[i].name;
        }
    }
    return "\x0B?";
}

// MP3's own list of the kind and its length.
static u8* mp3_pool(s32 kind, s32* count) {
    if (_CheckFlag(0x20)) {
        *count = D_80100EF4_shared_board[kind];
        return D_801020E0_shared_board[kind];
    }
    *count = D_80100EEC_shared_board[kind];
    return D_801020C8_shared_board[kind];
}

// A list entry's name: MP3's message for one of its own (or its "?" one, not unlocked yet), MP2's text for MP2's.
static void roulette_name_set(s16 obj, s32 kind, s32 minigame) {
    if (minigame < 0) {
        func_8005B43C_main(obj, (s32)(u32)mp2_name(kind, -minigame), -2, 4);
    } else if (GWMgUnlockCheck(minigame - 1) != FALSE) {
        func_8005B43C_main(obj, minigame + FILE_FROM_OVL_ID(boardcall) - 1, -2, 4);
    } else {
        func_8005B43C_main(obj, 0x4748, -2, 4);
    }
}

RECOMP_PATCH void MBMgCallListExec_000F295C(omObjData* arg0) {
    ItemSlotEntry* entry = NULL;
    s32 i;
    s16 new_var;
    s32 kind = D_80102C0D_shared_board;

    switch (arg0->work[0]) {
        case 3:
            break;
        case 0:
            if (arg0->work[1] == 0) {
                arg0->scale.y += 0.1f;
                if (arg0->scale.y > 1.0f) {
                    arg0->scale.y = 1.0f;
                }
                for (i = 0; i < D_80100E18_shared_board[kind]; i++) {
                    new_var = 0xE0;
                    entry = &D_80102BD0_shared_board[i];
                    func_8005BA90_main(entry->obj, (entry->x + (entry->w / 2)), (entry->y + ((entry->h / 2) - new_var)));
                    func_8005BB18_main(entry->obj, 0.0f, arg0->scale.y);
                }

                new_var = 0xE0;
                func_80054904_main(D_80102C0E_shared_board, 0, 0xA0,
                    (D_80102BD4_shared_board + (D_80100E84_shared_board[kind] - new_var)));

                HuSprScaleSet(D_80102C0E_shared_board, 0, sindf(arg0->scale.x), arg0->scale.y);
                if (arg0->scale.y >= 1.0f) {
                    arg0->work[0] = 4;
                    arg0->work[1] = 5;
                }
            } else {
                arg0->work[1] -= 1;
            }
            break;
        case 4:
            if (arg0->work[1] != 0) {
                arg0->work[1] -= 1;
                break;
            }

            arg0->scale.x += 10.0f;
            if (arg0->scale.x > 90.0f) {
                arg0->scale.x = 90.0f;
            }

            for (i = 0; i < D_80100E18_shared_board[kind]; i++) {
                new_var = 0xE0;
                entry = &D_80102BD0_shared_board[i];
                func_8005BA90_main(entry->obj, (entry->x + (entry->w / 2)), (entry->y + ((entry->h / 2) - new_var)));
                func_8005BB18_main(entry->obj, sindf(arg0->scale.x), arg0->scale.y);
            }

            new_var = 0xE0;
            func_80054904_main(D_80102C0E_shared_board, 0, 0xA0,
                (D_80102BD4_shared_board + (D_80100E84_shared_board[kind] - new_var)));

            HuSprScaleSet(D_80102C0E_shared_board, 0, sindf(arg0->scale.x), arg0->scale.y);

            if (arg0->scale.x >= 90.0f) {
                MBMgCallCursorFXPlay_000F2910();
                arg0->work[0] = 1;
                arg0->scale.x = 1.0f;
                arg0->scale.z = -1.0f;
                arg0->scale.y = 0.0f;
                arg0->work[1] = 0;
                arg0->work[2] = MBRand((f32)D_80100E18_shared_board[kind]);
                arg0->work[3] = 0;
                MBMgCallCursorSprCreate_000F36F4();
            }
            break;
        case 1:
            arg0->scale.z += arg0->scale.x;

            if (arg0->scale.z >= 1.0f) {
                if ((arg0->work[3] != 0) && (arg0->scale.x <= 0.08f)) {
                    arg0->work[3]--;
                }
                arg0->scale.z -= 1.0f;
                if (arg0->scale.y == 0.0f) {
                    arg0->work[1]++;
                    arg0->work[1] = arg0->work[1] % D_80100E18_shared_board[kind];
                } else {
                    arg0->work[1]--;
                    if (arg0->work[1] >= 0x80U) {
                        arg0->work[1] = D_80100E18_shared_board[kind] - 1;
                    }
                }
                MBMgCallCursorFXPlay_000F2910();
            }

            for (i = 0; i < D_80100E18_shared_board[kind]; i++) {
                entry = &D_80102BD0_shared_board[i];
                if (i == arg0->work[1]) {
                    func_8005FBF8_main(entry->obj, 0, 0xC8, 0);
                    func_8005BEE0_main(entry->obj, 0x100);
                    func_8005BE30_main(entry->obj, 0x2328);
                } else {
                    func_8005FBF8_main(entry->obj, 0x40, 0x40, 0x80);
                    func_8005BEE0_main(entry->obj, 0);
                    func_8005BE30_main(entry->obj, 0x2710);
                }
            }

            if ((arg0->work[1] == arg0->work[2]) || (arg0->scale.x < 1.0f)) {
                arg0->scale.x -= 0.02;
            }

            if (arg0->scale.x <= 0.08f) {
                arg0->scale.x = 0.08f;
                if ((arg0->work[1] == arg0->work[2]) && (arg0->work[3] == 0) && ((arg0->scale.z + 0.08f) >= 1.0f)) {
                    if ((rand8() & 0xF) || (arg0->scale.y == 1.0f) || (arg0->work[1] == 0)) {
                        if ((GwSystem.show_minigame_explanations == FALSE) || (GwSystem.current_board_index == 6)) {
                            HuAudFXPlay(0x105);
                        } else {
                            HuAudFXPlay(0x112);
                        }

                        arg0->work[0] = 2;
                        arg0->work[3] = 0x3C;
                        func_8005D2D4_main(entry->obj);
                        func_8005D294_main(D_80102BD0_shared_board[arg0->work[1]].obj);
                        roulette_name_set(D_80102BD0_shared_board[arg0->work[1]].obj, kind,
                            D_80102C08_shared_board[arg0->work[1]]);
                        func_8005C02C_main(D_80102BD0_shared_board[arg0->work[1]].obj, 1);
                        func_8005C154_main(D_80102BD0_shared_board[arg0->work[1]].obj, 0xA0, 0xA0, 0xA0);
                        func_8005FBF8_main(D_80102BD0_shared_board[arg0->work[1]].obj, 0xFE, 0xFF, 0xD0);
                        func_8005BDFC_main(D_80102BD0_shared_board[arg0->work[1]].obj, 0);
                    } else {
                        arg0->scale.y = 1.0f;
                        arg0->work[2]--;
                        if (arg0->work[2] >= 128) {
                            arg0->work[2] = D_80100E18_shared_board[kind] - 1;
                        }
                    }
                }
            }
            break;
        case 2:
            if (arg0->work[3] != 0) {
                arg0->work[3]--;
            } else {
                s32 pick = D_80102C08_shared_board[arg0->work[2]];

                D_800CC4A0_main.recentMinigames[kind][D_800CC3DC_main.unk_04[kind]] = pick;
                D_800CC3DC_main.unk_04[kind]++;

                if (_CheckFlag(0x20) != 0) {
                    D_800CC3DC_main.unk_04[kind] = (D_800CC3DC_main.unk_04[kind] % (s32)D_80100E28_shared_board[kind]);
                } else {
                    D_800CC3DC_main.unk_04[kind] = (D_800CC3DC_main.unk_04[kind] % (s32)D_80100E20_shared_board[kind]);
                }
                // MP2's: MP3's first of the kind stands in for it here, and combined.cpp plays MP2's.
                combined_roulette_landed(pick < 0 ? -pick : 0);
                GWMgNoSet(pick < 0 ? D_801020C8_shared_board[kind][0] : pick);
                if (GwSystem.current_board_index != 6) {
                    MBTelopMgTypeKill();
                    MBMgCallClose();
                }
            }
            arg0->rot.z += 1.0f;
            if (arg0->rot.z >= 13.0f) {
                arg0->rot.z -= 13.0f;
            }
            break;
    }
    if (D_80102C12_shared_board != -1) {
        for (i = 0; !(arg0->rot.z < (f32)*D_80100E94_shared_board[i]); i++) {
        }

        func_80054904_main(D_80102C12_shared_board, 0, (D_80100E94_shared_board[i][1] + 50),
            (D_80100E8C_shared_board[kind] + (arg0->work[1] * 20)));
    }
    if (arg0->work[0] == 1) {
        recomp_hud_cursor_at((u32)arg0, arg0->work[1]);
    }
}

RECOMP_PATCH void MBMgCallListCreate(s32 arg0) {
    ItemSlotEntry* entry;
    omObjData* obj;
    s32 category;
    s32 minigame;
    s32 forbidCount;
    s32 i;
    s32 j;
    s32 k;
    u8* mp3_list;
    s32 mp3_count;
    const Mp2Minigame* mp2_list;
    s32 mp2_count;
    s32 mp2;

    switch (arg0) {
        case -1:
            category = func_800F52C4_shared_board();
            if (category == -1) {
                category = 3;
            }
            break;
        case 0:
        default:
            category = 3;
            break;
        case 1:
            category = 4;
            break;
        case 2:
            category = 5;
            break;
    }

    D_80102C0D_shared_board = category;

    // The pool: MP3's list of the kind and MP2's of it after.
    mp3_list = mp3_pool(category, &mp3_count);
    mp2_list = mp2_pool(category, &mp2_count);
    mp2 = combined_roulette_mp2(category);
    if (mp2 == 0) {
        mp2_count = 0;
    } else if (mp2 == 2) {
        mp3_count = 0;
    }

    for (i = 0; i < D_80100E18_shared_board[category]; i++) {
        entry = &D_80102BD0_shared_board[i];

        entry->x = D_801020B0_shared_board[category][i].x;
        entry->y = D_801020B0_shared_board[category][i].y;
        entry->w = D_801020B0_shared_board[category][i].w;
        entry->h = D_801020B0_shared_board[category][i].h;

        entry->obj = func_8005A968_main((entry->x + (entry->w / 2)), (entry->y + (entry->h / 2)), entry->w, entry->h, 0, 4);
        func_8005BE30_main(entry->obj, 0x2328);
        func_80060144_main(entry->obj);
        func_8005BCA4_main(entry->obj, entry->w / 2, entry->h / 2);
        func_8005BEE0_main(entry->obj, 0);

        while (1) {
            j = MBRand((f32)(mp3_count + mp2_count));
            D_80102C08_shared_board[i] = j < mp3_count ? (s8)mp3_list[j] : -mp2_list[j - mp3_count].id;

            for (j = 0; j < i; j++) {
                if (D_80102C08_shared_board[j] == D_80102C08_shared_board[i]) {
                    break;
                }
            }

            if (j != i) {
                continue;
            }

            forbidCount = _CheckFlag(0x20) ? D_80100E28_shared_board[category] : D_80100E20_shared_board[category];
            for (k = 0; k < forbidCount; k++) {
                if (D_80102C08_shared_board[i] == D_800CC4A0_main.recentMinigames[category][k]) {
                    break;
                }
            }

            if (k != forbidCount) {
                continue;
            }

            if (BoardGetTurnTier(CUR_TURN) == TURN_TIER_EARLY_GAME) {
                minigame = D_80102C08_shared_board[i];
                if (minigame == puddle_paddle) {
                    continue;
                }

                if (minigame == ((minigame >= etch_n_catch) ? parasol_plummet : river_raiders)) {
                    continue;
                }
            }
            break;
        }

        func_8005D2D4_main(entry->obj);
        minigame = D_80102C08_shared_board[i];
        roulette_name_set(entry->obj, category, minigame);
        func_8005C02C_main(entry->obj, D_80100E9B_shared_board[minigame > 0 ? minigame : D_801020C8_shared_board[category][0]]);
        func_8005BDFC_main(entry->obj, 0);
    }

    obj = omAddObj(-0x8000, 0, 0, -1, MBMgCallListExec_000F295C);
    D_80102C04_shared_board = obj;
    obj->work[0] = 3;
    obj->work[1] = 5;
    obj->trans.y = 0.0f;
    obj->scale.x = 10.0f;
    obj->scale.y = 0.0f;
    obj->rot.z = 0.0f;
    MBMgCallListBgSprCreate_000F360C();

    func_80055420_main(D_80102C0E_shared_board, 0, D_80100E30_shared_board[D_80102C0D_shared_board][0],
        D_80100E30_shared_board[D_80102C0D_shared_board][1], D_80100E30_shared_board[D_80102C0D_shared_board][2]);
}
