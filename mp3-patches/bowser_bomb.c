// The combined program's: MP2's Bowser Bomb as an item of MP3's own. tools/build.sh adds this file to MP3's patches for
// the combined program only.
//
// The Bomb is MP3's item 20 (0 to 18 are MP3's, 19 the Item Bag's place in its tables), won from an MP2 Item minigame
// (src/combined.cpp's mp3::ITEMS), unless the party's setup turned it off (party_options.c, boards.c's NO_BOMB), and moved
// by a Plunder Chest or Barter Box as any item. As in MP2 it is never used
// from the item menu: it goes off by itself at the end of the turn (MP3's round end, MBMasuEventCall(-3, 7)) where
// Baby Bowser stands. Baby Bowser turns into Bowser, who rolls three dice and walks the board as MP3's fifth player
// (GwPlayer[4], the dice's and MBKSuitCreate's own fifth, remnants of MP2's), junctions at random and passing no
// event, takes all the coins of each player he passes, and is gone, and every Bomb with him.
//
// Baby Bowser is on MP2's boards, his space there combined_baby_bowser_space()'s (mp3-patches/boards.c: the space of the
// Star before the current one). On MP1's and MP3's boards Bowser comes by himself, out at one of the board's own Bowser
// spaces (combined_bowser_start), and a space whose event sends a player on or holds them up (a cannon, a warp, a gate)
// has its way on for him in combined_bowser_way. COMBINED_BABY_BOWSER (src/combined.cpp) is a test's start for him on
// those, COMBINED_BOMB_WALK a walk of that many steps at every round's end, on any board, with no Bomb held.
//
// MP3's tables of items (icons, the menu's functions, the descriptions) end at 19 or 20, so the functions that read
// them for a player's item are lib/marioparty3's (src/overlays/ovl_80_shared_board: F5E80.c's MBItemSel and
// MBItemDesc, 106A50.c's status box functions, FA250.c's MBMasuEventCall, EDDB0.c's MBComTreeExec and
// MBComItemDecide), as they are but for the Bomb: its icons (the Bowser Suit's for now), its menu entry and description,
// Bowser's junctions, a computer's item never the Bomb, and the round end. The same functions read them for a party item
// (40 and on, party_items.c), which gives its own of each.

#include "patches.h"
#include "game/board.h"
#include "overlays/ovl_80_shared_board/F2910.h"
#include "overlays/ovl_80_shared_board/ECA50.h"
#include "overlays/ovl_80_shared_board/FA250.h"
#include "overlays/ovl_80_shared_board/105D50.h"
#include "overlays/ovl_80_shared_board/106A50.h"
#include "overlays/ovl_80_shared_board/10C230.h"
#include "overlays/ovl_80_shared_board/1006F0.h"
#include "overlays/ovl_80_shared_board/1063F0.h"
#include "overlays/ovl_80_shared_board/113520.h"
#include "overlays/ovl_80_shared_board/FFB10.h"
#include "overlays/ovl_80_shared_board/EE660.h"
#include "overlays/ovl_80_shared_board/F5E80.h"
#include "overlays/ovl_80_shared_board/F5B90.h"
#include "overlays/ovl_80_shared_board/113750.h"
#include "overlays/ovl_80_shared_board/EB2F0.h"
#include "overlays/ovl_80_shared_board/101840.h"
#include "overlays/ovl_80_shared_board/F9DE0.h"
#include "overlays/ovl_80_shared_board/F5070.h"
#include "combined_party_items.h"

#define BOMB_ID 20
#define BOMB_ICON_BIG 0x13019B   // the Bowser Suit's, till MP2's own
#define BOMB_ICON_SMALL 0x1301AF
#define BOMB_PICTURE CHAR_BOWSER // its description's picture

// The native (src/combined.cpp), at an address of its own past MP3's patches/syms.ld: COMBINED_BABY_BOWSER's test
// place for Baby Bowser on a board without one: -1 none, a space, or -2 - p one space before player p's.
s32 combined_baby_bowser_test(void);
__asm__(".globl combined_baby_bowser_test\n combined_baby_bowser_test = 0x8F000F08\n");

// COMBINED_BOMB_WALK's (src/combined.cpp): the steps Bowser walks at every round's end, for a test; 0 none.
s32 combined_bomb_walk_test(void);
__asm__(".globl combined_bomb_walk_test\n combined_bomb_walk_test = 0x8F000FE4\n");

// boards.c's: a line on stderr, for a test.
void combined_board_trace(s32 what, s32 a, s32 b, s32 c);

// mp3-patches/boards.c's: MP2's Bowser's Appearing Act (his Bowser space's roulette) pending for this turn's end, taken.
s32 guest_appearing_act_take(void);
// boards.c's: the way a board's own fork picks for a computer (0 or 1), -1 at any other junction.
s32 combined_fork_pick(void);
s32 combined_item_leaf(u32 tree, s32 target); // boards.c's: a guest board's leaf for an item's tree, -1 the tree's own

// mp3-patches/boards.c's: a guest board's own at a turn's start, before MP3's (Mystery Land's Slow Curse).
void guest_turn_start(void);

// mp3-patches/boards.c's: Baby Bowser's space on the board played, -1 on a board without him.
s16 combined_baby_bowser_space(void);

// mp3-patches/boards.c's, on a board without him: the space Bowser comes out at, and his way on from a space whose own
// event sends a player on (0 none; WAY_SENT: put down at that place; else that place is his next space).
#define WAY_ON 1
#define WAY_BACK 2
#define WAY_KEEP 3
#define WAY_SENT 4
s16 combined_bowser_start(void);
s32 combined_bowser_way(s16 space, s16 from, s32* link, s32* idx);

// boards.c's: the board's view wiped shut (func_800F29EC opens it).
Process* func_800F292C_shared_board(void);

// boards.c's: the board's own Bowser's figure (Baby Bowser on MP2's) shown (1) or hidden (0), where there is one.
void combined_board_bowser_show(s32 on);

// F5E80.c's.
typedef struct Unk3 Unk3;
extern s32 D_80101040_shared_board[];
extern s32 D_801010F8_shared_board[];
extern s16 D_80101148_shared_board[];
extern s32 D_800A25D0_main[]; // the windows' pictures, a file number each
extern s32 D_80100F90_shared_board;
extern s32 D_80102CB0_shared_board;
extern s32 D_80102CB4_shared_board;
extern s16 D_801010E8_shared_board[][2];
extern s32 (*MBItemFunctions[])(void);
extern Unk3* D_801010D4_shared_board;
extern Unk3* D_801010D8_shared_board;
extern Unk3* D_801010DC_shared_board;
extern u16 D_800C9520_main[];
void MBItemHelpCreate_000F7100(void);
void func_800E3584_shared_board_000F71A4(void);
void MBItemScaleEff_000F7218(void);
void MBItemScaleEffCreate_000F7354(void);

// 106A50.c's.
extern s16 D_80105588_shared_board[];
extern s32 D_8010197C_shared_board[];
extern s32 D_801019D0_shared_board[];
extern s32 D_80101944_shared_board[];
extern s16 D_801018E4_shared_board[][2];
extern s32 D_80101780_shared_board;
extern s32 D_80101784_shared_board;
extern s32 D_80101790_shared_board;
extern s16 D_801055C2_shared_board;
extern f32 D_801055C8_shared_board;
extern s16 D_801055E4_shared_board;
extern Vec2f D_801055CC_shared_board;
extern Vec2f D_801055D4_shared_board;
extern Vec2f D_801055DC_shared_board;
void MBStatusNumUpdate_00106A50(s32 playerNo);
extern s16 PlayerBoardStatusRootPosition[8][2];
#define ITEMS_POS_OFFSET_X 56
#define ITEMS_POS_OFFSET_Y 19

// FA250.c's.
extern void* D_80105278_shared_board;
extern void* D_8010527C_shared_board;
extern void* D_80105280_shared_board;
extern void* D_80105284_shared_board;
extern s32 D_80105288_shared_board;
extern s16 D_80105540_shared_board[]; // each Star position's space (MBMasuStarSet)

// EDDB0.c's.
extern s32 (*D_80102BC4_shared_board)(void);
extern s32 D_80102BC0_shared_board;
extern s16 D_80102BC2_shared_board;
extern s16 D_80100D50_shared_board[];

// EE660.c's and 10C230.c's, the walk's sounds by the space's type.
void func_800F95FC_shared_board_0010D21C(s16 type);
void func_800F965C_shared_board_0010D27C(s16 type);

// The Bomb's small icon, made with MP3's own (MBStatusAnimCreate).
static s16 bomb_small_icon = -1;

static s16 small_icon(s32 item) {
    if (is_party_item(item)) {
        return party_item_sprite(item);
    }
    return item == BOMB_ID ? bomb_small_icon : D_80105588_shared_board[item + 10];
}

static s32 big_icon(s32 item) {
    if (is_party_item(item)) {
        return PARTY_ITEM_FILE(item);
    }
    return item == BOMB_ID ? BOMB_ICON_BIG : D_8010197C_shared_board[item];
}

// MP3's text: a message is its 0x0B to its 0; ' is 0x5C, ! 0xC2, comma 0x82, 0x0A a new line.
static const char bomb_desc[] = "\x0B" "Baby Bowser turns into Bowser\x0A"
                                "at the end of the turn\x82 and he\x0A"
                                "takes all the coins of everyone\x0A"
                                "he passes\xC2";
// On a board without Baby Bowser.
static const char bomb_desc_alone[] = "\x0B" "Bowser appears at the end of\x0A"
                                      "the turn\x82 and he takes all the\x0A"
                                      "coins of everyone he passes\xC2";
static const char bomb_by_itself[] = "\x0B" "The Bowser Bomb goes off by itself\x0A"
                                     "at the end of the turn\xC2";
static const char bomb_baby_bowser[] = "\x0B" "What\x5Cs this\xC2 A Bowser Bomb\xC2\x0A"
                                       "The power\xC2 I can feel it\xC2";
static const char bomb_bowser[] = "\x0B" "Bwahaha\xC2 Bowser is back\xC2\x0A"
                                  "Every coin I pass is mine\xC2";
static const char bomb_bowser_gone[] = "\x0B" "Bwahaha\xC2 So long\x82 losers\xC2";
// Its inserts: 0x11 the player's name, 0x12 the coins; 0x03 0x0F to 0x16 0x19 red, 0xFF waits for a press.
static const char bomb_takes[] = "\x0B" "Bowser took all of \x11\x5Cs\x0A"
                                 "\x03\x0F\x12 coins\x16\x19\xC2\xFF";
static const char bomb_takes_one[] = "\x0B" "Bowser took \x11\x5Cs\x0A"
                                     "last \x03\x0F" "coin\x16\x19\xC2\xFF";

// Where Bowser comes out: Baby Bowser's space, a test's, or on a board without him one of its Bowser spaces. -1 none.
static s16 bowser_space(void) {
    s16 at = combined_baby_bowser_space();
    s32 test;
    s32 p;

    if (at >= 0) {
        return at;
    }
    test = combined_baby_bowser_test();
    if (test >= 0) {
        return test;
    }
    p = -2 - test;
    if (p >= 0 && p < 4) {
        return MBMasuLinkMasuIdGet(GwPlayer[p].blink, GwPlayer[p].bidx);
    }
    return combined_bowser_start();
}

// The item menu's choice of the Bomb: MP2 never uses it from there.
static s32 bomb_menu(void) {
    MBDlgWinExec(-1, (s32)(u32)bomb_by_itself);
    return 0;
}

static s32 item_use(s32 item) {
    if (is_party_item(item)) {
        return party_item_use();
    }
    return item == BOMB_ID ? bomb_menu() : MBItemFunctions[item + 1]();
}

static void bowser_scale(Object* obj, f32 from, f32 to, s32 frames) {
    s32 i;

    for (i = 1; i <= frames; i++) {
        f32 s = from + (to - from) * i / frames;
        HuVecCopyXYZ(&obj->scale, s, s, s);
        HuPrcVSleep();
    }
}

// Takes all of player p's coins for Bowser.
static void bowser_take(s32 p) {
    char buf[8];
    s32 n = GwPlayer[p].coin;

    if (n <= 0) {
        MBDlgWinInsertCreate(-1, 0x3A16, mbCharNameMesTbl[GwPlayer[p].chr], 0, 0, 0, 0);
        MBDlgWinClose();
        MBDlgWinKill();
        return;
    }
    sprintf(buf, "%2d", (int)n);
    MBDlgWinInsertCreate(-1, (s32)(u32)(n == 1 ? bomb_takes_one : bomb_takes), mbCharNameMesTbl[GwPlayer[p].chr],
        (s32)(u32)buf, 0, 0, 0);
    MBDlgWinClose();
    MBDlgWinKill();
    func_8004ACE0_main(0, p);
    MBCoinChangeStatusCreate(p, -n);
    MBCoinTakeCreate(p, -n);
    HuPrcSleep(30);
}

// Takes the coins of each player on a space Bowser is on, once each in a walk (taken: those he has).
static void bowser_take_at(s16 at, s32* taken) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (!(*taken & (1 << i)) && MBMasuLinkMasuIdGet(GwPlayer[i].clink, GwPlayer[i].cidx) == at) {
            *taken |= 1 << i;
            MBPlayerMotionSet(-1, -1, 2);
            bowser_take(i);
            MBPlayerMotionSet(-1, 0, 2);
        }
    }
}

// Bowser put down elsewhere, where a board's own event sends a player (a cannon's shot, a warp, a pipe): he goes where
// he stands as he does at his walk's end, the view wipes shut and open again there, and he comes out of the ground.
static void bowser_send(Object* obj, s32 link, s32 idx) {
    MBPlayerMotionSet(-1, -1, 2);
    HuAudFXPlay(0x143);
    bowser_scale(obj, 1.0f, 0.0f, 15);
    HuPrcChildLink(HuPrcCurrentGet(), func_800F292C_shared_board());
    HuPrcChildWait();
    MBMoveMasuSet(4, link, idx);
    HuVecCopy3F(&obj->coords, &MBMasuGet(MBMasuLinkMasuIdGet(link, idx))->coords);
    HuPrcChildLink(HuPrcCurrentGet(), func_800F29EC_shared_board());
    HuPrcChildWait();
    HuAudFXPlay(0x143);
    bowser_scale(obj, 0.0f, 1.0f, 15);
    MBPlayerMotionSet(-1, 0, 2);
}

// The Bomb goes off: Bowser where Baby Bowser stands (on a board without him, at a Bowser space), three dice, his walk,
// and gone. MP2's Appearing Act (from his Bowser space) brings the same walk, as MP2 has it: Bowser appears at the turn's
// end for either (its func_8004E94C).
static void bomb_go_off(void) {
    GW_PLAYER* bowser = &GwPlayer[4];
    SpaceData* space;
    Process* proc;
    Object* obj;
    s32 saved_player;
    s32 taken = 0;
    s32 walk;
    s16 at;
    s8 link, idx;
    s32 held = 0;
    s32 act = guest_appearing_act_take();
    s32 test = combined_bomb_walk_test();
    s32 baby = combined_baby_bowser_space() >= 0;
    s32 moves;
    s32 way;
    s32 way_link, way_idx;
    s16 from = -1;
    s32 i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            if (GwPlayer[i].itemNo[j] == BOMB_ID) {
                held = 1;
            }
        }
    }
    if (!held && !act && test <= 0) {
        return;
    }
    at = bowser_space();
    if (at < 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            if (GwPlayer[i].itemNo[j] == BOMB_ID) {
                GwPlayer[i].itemNo[j] = ITEM_NONE;
            }
        }
        MBItemRemoveEmpty(i);
        // Its status box's icons, the Bomb's gone, as MP3 does after an item's used
        // (MP3 refreshes only the current player's, CUR_PLAYER; the Bomb leaves every box).
        MBStatusItemIconSprReinit(i);
    }

    saved_player = GwSystem.current_player_index;
    GwSystem.current_player_index = 4;
    bowser->stat |= 1;
    bowser->itemTurn = 0;
    bowser->rev = 0;
    bowser->coin = 0;
    for (j = 0; j < 3; j++) {
        bowser->itemNo[j] = ITEM_NONE; // a gate's event looks for its key among his
    }
    func_800EB24C_shared_board(at, &link, &idx);
    bowser->clink = link;
    bowser->cidx = idx;
    bowser->nlink = link;
    bowser->nidx = idx + 1;
    bowser->blink = link;
    bowser->bidx = idx > 0 ? idx - 1 : idx; // the space before, by which a join knows where he came from
    obj = MBKSuitCreate();
    bowser->player_obj = obj;
    space = MBMasuGet(at);
    HuVecCopy3F(&obj->coords, &space->coords);
    MBCameraFocusModeSet(1);
    HuPrcChildLink(HuPrcCurrentGet(), func_800F29EC_shared_board());
    HuPrcChildWait();

    if (held && baby) {
        MBDlgWinExec(CHAR_BABY_BOWSER, (s32)(u32)bomb_baby_bowser);
    }
    HuVecCopyXYZ(&obj->scale, 0.0f, 0.0f, 0.0f);
    MBModelDispOn(obj);
    combined_board_bowser_show(0); // Baby Bowser turns into Bowser, an MP1 board's own Bowser is the one who walks
    HuAudFXPlay(0x143);
    bowser_scale(obj, 0.0f, 1.0f, 15);
    MBDlgWinExec(CHAR_BOWSER, (s32)(u32)bomb_bowser);

    // Three dice, as a Golden Mushroom's.
    func_800DE9AC_shared_board(4, 3);
    proc = func_800DD6C4_shared_board(4);
    HuPrcSleep(1);
    HuPrcChildLink(HuPrcCurrentGet(), proc);
    HuPrcChildWait();
    walk = func_800DCD9C_shared_board(4);
    if (test > 0) {
        walk = test;
    }
    combined_board_trace(123, at, walk, GwSystem.current_board_index);

    // The walk, MBMain's, but a junction's or path end's events alone and at random (MBComTreeExec), and the coins of
    // each player on a space he steps on. Where a board's own event would send a player on or hold them up, the way on
    // is combined_bowser_way's. Spaces that count no step (a Star's, a sign's) can't keep him walking for ever: moves
    // ends it.
    MBPlayerMotionSet(-1, 0, 2);
    for (moves = 100 + walk * 4; walk > 0 && moves > 0; moves--) {
        at = MBMasuLinkMasuIdGet(bowser->clink, bowser->cidx);
        way = combined_bowser_way(at, from, &way_link, &way_idx);
        from = at;
        if (way != 0) {
            combined_board_trace(124, at, way, way_link << 8 | way_idx);
        }
        if (way == WAY_SENT) {
            bowser_send(obj, way_link, way_idx);
            from = -1;
            bowser_take_at(MBMasuLinkMasuIdGet(way_link, way_idx), &taken);
            func_800DB884_shared_board(4);
            continue;
        }
        if (way != 0) {
            bowser->nlink = way_link;
            bowser->nidx = way_idx;
            if (way != WAY_KEEP) {
                bowser->rev = way == WAY_BACK;
            }
        } else if (bowser->nidx < 0 || bowser->nidx >= MBMasuLinkNumGet(bowser->clink)) {
            MBMasuEventCall(at, 1);
            if (bowser->nidx < 0 || bowser->nidx >= MBMasuLinkNumGet(bowser->nlink)) {
                break;
            }
        }
        for (i = 0; i < 4; i++) {
            MBPlayerPosFixSet(i, (GwSystem.walk_speed * 5) + 5);
        }
        switch (GwSystem.walk_speed) {
            case 0:
                func_8001C92C_main(obj->omObj1->model[0], 2.0f);
                MBPlayerPosMoveSet(4, 5);
                break;
            case 1:
                func_8001C92C_main(obj->omObj1->model[0], 1.0f);
                MBPlayerPosMoveSet(4, 10);
                break;
            default:
                func_8001C92C_main(obj->omObj1->model[0], 0.75f);
                MBPlayerPosMoveSet(4, 15);
                break;
        }
        func_8001C92C_main(obj->omObj1->model[0], 1.0f);

        bowser->blink = bowser->clink;
        bowser->bidx = bowser->cidx;
        bowser->clink = bowser->nlink;
        bowser->cidx = bowser->nidx;
        bowser->nidx += (bowser->rev & 1) ? -1 : 1;
        at = MBMasuLinkMasuIdGet(bowser->clink, bowser->cidx);
        space = MBMasuGet(at);
        MBMasuCurSet(at);

        switch (space->space_type) {
            case SPACE_BLUE:
            case SPACE_RED:
            case SPACE_HAPPENING:
            case SPACE_CHANCE_TIME:
            case SPACE_ITEM:
            case SPACE_BANK:
            case SPACE_BATTLE:
            case SPACE_BOWSER:
            case SPACE_GAME_GUY:
                if (test <= 0 || func_800DCD9C_shared_board(4) > 0) { // a test's walk is longer than its dice
                    func_800DBFBC_shared_board(4);
                }
                walk--;
                func_800EB97C_shared_board(at);
                break;
        }
        if (walk != 0) {
            func_800F95FC_shared_board_0010D21C(space->space_type);
        } else {
            func_800F965C_shared_board_0010D27C(space->space_type);
        }

        if (test > 0) {
            combined_board_trace(126, at, bowser->clink << 8 | (bowser->cidx & 0xFF), walk);
        }
        bowser_take_at(at, &taken);
        func_800DB884_shared_board(4);
    }
    combined_board_trace(125, at, walk, moves);
    MBPlayerMotionSet(-1, -1, 2);
    func_800DCA64_shared_board(4);
    // The number of steps left too: it follows its player's object each frame, unchecked, so a walk that ended with
    // steps left (a path's end that led nowhere) crashed at the first frame after Bowser's object went.
    func_800DBEC0_shared_board(4);

    HuPrcSleep(10);
    MBDlgWinExec(CHAR_BOWSER, (s32)(u32)bomb_bowser_gone);
    HuAudFXPlay(0x143);
    bowser_scale(obj, 1.0f, 0.0f, 15);
    MBKSuitKill();
    bowser->player_obj = NULL;
    GwSystem.current_player_index = saved_player;
    combined_board_bowser_show(1);
    HuPrcChildLink(HuPrcCurrentGet(), func_800F29EC_shared_board());
    HuPrcChildWait();
    HuPrcSleep(10);
}

// F5E80.c's item menu, the Bomb's choice its own.
RECOMP_PATCH void MBItemSel_000F73AC(void) {
    f32 sp10[2];
    s32 sp1C;
    s32 prevSelectedItemSlot;
    s32 playerNo;
    s32 var_s5;
    s32 playerPadNo;
    void *temp_v0;

    playerNo = (s32)HuPrcCurrentGet()->user_data;
    playerPadNo = GwPlayer[playerNo].pad;

    MBStatusShrink(-1);
    MBStatusItemDispSetAll(1);
    MBStatusGrow(-1);

    mbItemCursorGrpId = HuSprGrpCreate(1, 5);
    temp_v0 = DataRead(D_80101040_shared_board[GwPlayer[GwSystem.current_player_index].chr]);
    sp1C = func_80055810_main(temp_v0);
    DataClose(temp_v0);

    func_80055024_main(mbItemCursorGrpId, 0, sp1C, 0);
    HuSprPriSet(mbItemCursorGrpId, 0, 0xA);
    func_800550F4_main(mbItemCursorGrpId, 0, 1);

    if (GwSystem.current_player_index & 1) {
        HuSprAttrSet(mbItemCursorGrpId, 0, 0x1001);
    } else {
        HuSprAttrSet(mbItemCursorGrpId, 0, 0x1000);
    }

    var_s5 = 20;

    D_80100F90_shared_board = 0;
    D_80102CB4_shared_board = 0;

    if (MBItemFindEmpty(-1) == 0) {
        HuSprAttrSet(mbItemCursorGrpId, 0, 0x8000);
    } else {
        omAddPrcObj(MBItemScaleEff_000F7218, 0x1005, 0, 0)->user_data = &D_80102CB4_shared_board;
    }

    func_800F6848_shared_board(GwSystem.current_player_index, D_80102CB4_shared_board, &sp10[0], &sp10[1]);
    MBStatusItemPriSet(GwSystem.current_player_index, D_80102CB4_shared_board, ((GwSystem.current_player_index * 5) + 0x478F));
    func_80054904_main(mbItemCursorGrpId, 0,
                        D_801010E8_shared_board[GwSystem.current_player_index][0] + sp10[0],
                        D_801010E8_shared_board[GwSystem.current_player_index][1] + sp10[1]);

    MBItemHelpCreate_000F7100();

    while (1) {
        prevSelectedItemSlot = D_80100F90_shared_board;

        if (GwPlayer[GwSystem.current_player_index].itemNo[0] != -1) {
            if (D_800C9520_main[playerPadNo] & 0x200) {
                do {
                    if (--D_80100F90_shared_board < 0)
                        D_80100F90_shared_board = ARRAY_COUNT(GwPlayer->itemNo) - 1;
                } while (GwPlayer[GwSystem.current_player_index].itemNo[D_80100F90_shared_board] == -1);
            }

            if ((D_800C9520_main[playerPadNo] & 0x100) || ((D_80100F90_shared_board != D_80102CB0_shared_board) && (var_s5-- == 0) && (MBPlayerComCheck(playerNo) != 0))) {
                var_s5 = 20;
                do {
                    if (++D_80100F90_shared_board >= ARRAY_COUNT(GwPlayer->itemNo))
                        D_80100F90_shared_board = 0;
                } while (GwPlayer[GwSystem.current_player_index].itemNo[D_80100F90_shared_board] == -1);
            }

            if (prevSelectedItemSlot != D_80100F90_shared_board) {
                HuAudFXPlay(1);
                D_80102CB4_shared_board = D_80100F90_shared_board;
                func_800F6848_shared_board(GwSystem.current_player_index, D_80100F90_shared_board, &sp10[0], &sp10[1]);
                func_80054904_main(mbItemCursorGrpId, 0,
                                    D_801010E8_shared_board[GwSystem.current_player_index][0] + sp10[0],
                                    D_801010E8_shared_board[GwSystem.current_player_index][1] + sp10[1]);
                MBStatusItemPriSet(GwSystem.current_player_index, prevSelectedItemSlot, ((GwSystem.current_player_index * 5) + 0x4790));
                MBStatusItemPriSet(GwSystem.current_player_index, D_80100F90_shared_board, ((GwSystem.current_player_index * 5) + 0x478F));
            }
        }

        if ((D_800C9520_main[playerPadNo] & 0x8000) || ((MBPlayerComCheck(playerNo) != 0) && (D_80102CB0_shared_board == D_80100F90_shared_board))) {
            D_80102CB4_shared_board = -1;
            func_800E3584_shared_board_000F71A4();
            GwSystem.cur_player_used_item |= 1;

            if (item_use(GwPlayer[playerNo].itemNo[D_80100F90_shared_board]) == 0) {
                MBItemHelpCreate_000F7100();
                GwSystem.cur_player_used_item &= ~1;
                MBStatusItemPriSet(GwSystem.current_player_index, D_80102CB4_shared_board, ((GwSystem.current_player_index * 5) + 0x478F));
                func_80054904_main(mbItemCursorGrpId, 0,
                                    D_801010E8_shared_board[GwSystem.current_player_index][0] + sp10[0],
                                    D_801010E8_shared_board[GwSystem.current_player_index][1] + sp10[1]);
            } else {
                break;
            }
        }

        if (!(D_800C9520_main[playerPadNo] & 0x4000)) {
            if (D_800C9520_main[playerPadNo] & 8) {
                D_80102CB4_shared_board = -1;
                HuPrcVSleep();
                HuSprAttrSet(mbItemCursorGrpId, 0, 0x8000);
                func_800E3584_shared_board_000F71A4();
                MBItemDescExec(playerNo);
                MBItemHelpCreate_000F7100();
                D_80102CB4_shared_board = D_80100F90_shared_board;
                MBItemScaleEffCreate_000F7354();
            }

            if (D_800C9520_main[playerPadNo] & 0x10) {
                D_80102CB4_shared_board = -1;
                HuPrcVSleep();
                HuSprAttrSet(mbItemCursorGrpId, 0, 0x8000);
                func_800E3584_shared_board_000F71A4();
                MBMapScrollExec(playerPadNo);
                MBItemHelpCreate_000F7100();
                D_800CB99C_main = 1;
                func_80049FB8_main();
                D_80102CB4_shared_board = D_80100F90_shared_board;
                MBItemScaleEffCreate_000F7354();
            }

            if (D_800C9520_main[playerPadNo] & 0x2000) {
                D_80102CB4_shared_board = -1;
                HuPrcVSleep();
                HuSprAttrSet(mbItemCursorGrpId, 0, 0x8000);
                func_800E3584_shared_board_000F71A4();
                MBMapFullExec(playerPadNo);
                MBItemHelpCreate_000F7100();
                D_800CB99C_main = 1;
                func_80049FB8_main();
                D_80102CB4_shared_board = D_80100F90_shared_board;
                MBItemScaleEffCreate_000F7354();
            }

            HuPrcVSleep();
            continue;
        }
        break;
    }

    func_800E3584_shared_board_000F71A4();
    D_80102CB4_shared_board = -1;
    HuSprGrpKill(mbItemCursorGrpId);
    HuSprKill(sp1C);

    if (MBStatusItemDispGet(0) != 0) {
        MBStatusShrink(-1);
        MBStatusItemDispSetAll(0);
        MBStatusGrow(-1);
    }

    omDelPrcObj(NULL);
}

#define DESCRIPTIONS 20 // the game's, 0 to 19

static s32 desc_picture(s32 item) {
    return item == BOMB_ID ? BOMB_PICTURE : D_80101148_shared_board[is_party_item(item) ? 0 : item];
}

static s32 desc_text(s32 item) {
    if (is_party_item(item)) {
        return (s32)(u32)party_item_text(item);
    }
    return item == BOMB_ID ? (s32)(u32)(combined_baby_bowser_space() >= 0 ? bomb_desc : bomb_desc_alone)
                           : D_801010F8_shared_board[item];
}

// An item's words and its picture in the window. A party item's picture stands in for the one of the game's that the
// window reads, as it reads it.
static void desc_show(s16 window, s32 item) {
    s32 picture = desc_picture(item);
    s32 file = D_800A25D0_main[picture];

    func_8005D294_main(window);
    func_8005B43C_main(window, desc_text(item), -1, -1);
    if (is_party_item(item)) {
        D_800A25D0_main[picture] = PARTY_ITEM_FILE(item);
    }
    func_80061934_main(window, picture);
    D_800A25D0_main[picture] = file;
}

// F5E80.c's descriptions (C buttons): the game's, then the party items the party can find, and last the item held where
// it is none of those, the Bomb or a party item.
RECOMP_PATCH void MBItemDesc_000F7E1C(void) {
    s16 size[2];
    s16 window;
    s32 player = (s32)(HuPrcCurrentGet()->user_data);
    s32 pad = GwPlayer[player].pad;
    u8 list[DESCRIPTIONS + PARTY_ITEMS + 1];
    s32 count = 0;
    s32 held = 0;
    s32 at = -1;
    s32 i;

    if (D_80100F90_shared_board != -1 && GwPlayer[player].itemNo[D_80100F90_shared_board] != ITEM_NONE) {
        held = GwPlayer[player].itemNo[D_80100F90_shared_board];
    }
    for (i = 0; i < DESCRIPTIONS; i++) {
        list[count++] = i;
    }
    for (i = PARTY_ITEMS_FIRST; i < PARTY_ITEMS_END; i++) {
        if (party_item_found(i)) {
            list[count++] = i;
        }
    }
    for (i = 0; i < count; i++) {
        if (list[i] == held) {
            at = i;
        }
    }
    if (at < 0) {
        at = count;
        list[count++] = held;
    }

    func_800604A8_main(size, 0x3E00, 0x3E0A);
    window = func_80061188_main(desc_picture(list[at]), 0xA0 - (size[0] / 2), 0x3C, size[0], size[1], 0);
    func_8005FBF8_main(window, 1, 0xBC, 0xE7);
    if (is_party_item(list[at])) {
        desc_show(window, list[at]);
    } else {
        func_8005B43C_main(window, desc_text(list[at]), -1, -1);
    }
    func_80061388_main(window);
    D_801010D4_shared_board = func_800E210C_shared_board(0x10, 0xA0, 0);
    D_801010D8_shared_board = func_800E210C_shared_board(0x11, 0xAE, 0);
    D_801010DC_shared_board = func_800E210C_shared_board(4, 0xBC, 0);

    while (!(D_800C9520_main[pad] & B_BUTTON)) {
        if (D_800D0590_main[pad] & R_CBUTTONS) {
            at = (at + 1) % count;
            desc_show(window, list[at]);
        }
        if (D_800D0590_main[pad] & L_CBUTTONS) {
            at = (at + count - 1) % count;
            desc_show(window, list[at]);
        }
        HuPrcVSleep();
    }

    MBHelpWinKill(D_801010D4_shared_board);
    MBHelpWinKill(D_801010D8_shared_board);
    MBHelpWinKill(D_801010DC_shared_board);
    func_80061A5C_main(window, 0);
    func_8005F364_main(window);
    omDelPrcObj(NULL);
}

// 106A50.c's status box, the Bomb's icons its own.
RECOMP_PATCH void MBStatusMain_00107020(omObjData *obj) {
    BoardStatus *temp_s2;
    s32 var_v1;
    s32 i, j;

    while (1) {
        if (HmfPauseF == 0) {
            for (i = 0; i < MB_MAX_PLAYERS; i++) {
                if (D_80101780_shared_board != -1 &&
                    D_80101784_shared_board != -1 &&
                    i != D_80101780_shared_board &&
                    i != D_80101784_shared_board) {
                    continue;
                }

                temp_s2 = &mbStatusData[i];

                if (temp_s2->uiUpdatePaused == FALSE) {
                    if (temp_s2->uiVisible & 1) {
                        for (j = 0; j < 14; j++) {
                            HuSprAttrSet(temp_s2->playerIndex, j, 0x8000);
                        }
                        continue;
                    }

                    for (j = 0; j < 14; j++) {
                        switch (j) {
                            case 9:
                                if (GwPlayer[i].stat & 1) {
                                    break;
                                }
                                continue;
                            case 11:
                            case 12:
                            case 13:
                                if (GwPlayer[i].itemNo[j - 11] == ITEM_NONE) {
                                    continue;
                                }

                                func_80055024_main(temp_s2->playerIndex, j, small_icon(GwPlayer[i].itemNo[j - 11]), 0);
                                func_800550F4_main(temp_s2->playerIndex, j, 0);
                                HuSprPriSet(temp_s2->playerIndex, j, (i * 5) + 0x478E);
                                HuSprAttrSet(temp_s2->playerIndex, j, 0);
                                var_v1 = j;
                                if (i >= 2) {
                                    var_v1 = j + 3;
                                }
                                func_80054904_main(temp_s2->playerIndex, j, D_801018E4_shared_board[var_v1][0], D_801018E4_shared_board[var_v1][1]);
                                HuSprAttrSet(temp_s2->playerIndex, j, 0x8000);
                                if (D_80101790_shared_board != 0) {
                                    break;
                                }
                                continue;
                            case 6:
                                if (GwPlayer[i].coin < 10) {
                                    continue;
                                }
                                break;
                        }
                        HuSprAttrReset(temp_s2->playerIndex, j, 0x8000);
                    }
                    MBStatusNumUpdate_00106A50(i);
                } else {
                    if (temp_s2->uiVisible & 1) {
                        for (j = 0; j < 5; j++) {
                            HuSprAttrSet(temp_s2->playerIndex, j, 0x8000);
                        }
                        HuSprAttrSet(temp_s2->playerIndex, 9, 0x8000);
                        continue;
                    }

                    for (j = 0; j < 2; j++) {
                        HuSprAttrReset(temp_s2->playerIndex, j, 0x8000);
                    }

                    for (j = 0; j < 3; j++) {
                        if (temp_s2->unk_40[j] != -1) {
                            HuSprAttrReset(temp_s2->playerIndex, (j + 2), 0x8000);
                        }
                    }

                    if ((GwPlayer[i].stat & 1) && !(temp_s2->uiVisible & 1)) {
                        HuSprAttrReset(temp_s2->playerIndex, 9, 0x8000);
                    } else {
                        HuSprAttrSet(temp_s2->playerIndex, 9, 0x8000);
                    }
                }
                if (temp_s2->unkE > 0) {
                    temp_s2->unkE--;
                    temp_s2->xPos += temp_s2->unk_20;
                    temp_s2->yPos += temp_s2->unk_24;
                    temp_s2->unk_20 += temp_s2->unk_28;
                    temp_s2->unk_24 += temp_s2->unk_2C;
                } else if (temp_s2->unkE == -1) {
                    temp_s2->unkE = -2;
                } else if (temp_s2->unkE != -2) {
                    temp_s2->xPos = temp_s2->unk_18;
                    temp_s2->yPos = temp_s2->unk_1C;
                    temp_s2->unkE = -1;
                }
                func_80054904_main(temp_s2->playerIndex, 0,
                                    (s16)((s32)(temp_s2->xPos + 0.5f) + ITEMS_POS_OFFSET_X),
                                    (s16)((s32)(temp_s2->yPos + 0.5f) + ITEMS_POS_OFFSET_Y));
            }

            if (D_801055C2_shared_board != -1) {
                D_801055C8_shared_board += 0.1f;
                if (D_801055C8_shared_board > 1.0f) {
                    D_801055C8_shared_board = 1.0f;
                }
                HuSprScaleSet(D_801055C2_shared_board, 0, D_801055C8_shared_board, D_801055C8_shared_board);
                if (D_801055E4_shared_board > 0) {
                    D_801055E4_shared_board--;
                    D_801055CC_shared_board.x += D_801055D4_shared_board.x;
                    D_801055CC_shared_board.y += D_801055D4_shared_board.y;
                    D_801055D4_shared_board.x += D_801055DC_shared_board.x;
                    D_801055D4_shared_board.y += D_801055DC_shared_board.y;
                    func_80054904_main(D_801055C2_shared_board, 0,
                                        D_801055CC_shared_board.x,
                                        D_801055CC_shared_board.y);
                }
            }
        }
        HuPrcVSleep();
    }
}

RECOMP_PATCH void MBStatusItemIconSprCreate_00107C14(s32 playerNo) {
    s32 temp_s3 = mbStatusData[playerNo].playerIndex;
    s16 var_s1;
    s32 i;
    s32 curItem;

    for (i = 0; i < ARRAY_COUNT(GwPlayer->itemNo); i++) {
        curItem = GwPlayer[playerNo].itemNo[i];
        curItem = (curItem == -1) ? 0 : curItem;
        func_80055024_main(temp_s3, i + 0xB, small_icon(curItem), 0);
        func_800550F4_main(temp_s3, i + 0xB, 0);
        HuSprPriSet(temp_s3, i + 0xB, ((playerNo * 5) + 0x478E));
        HuSprAttrSet(temp_s3, i + 0xB, 0);
        var_s1 = i + 0xB;
        if (playerNo >= 2) {
            var_s1 = i + 0xE;
        }
        func_80054904_main(temp_s3, i + 0xB, D_801018E4_shared_board[var_s1][0], D_801018E4_shared_board[var_s1][1]);
        if (GwPlayer[playerNo].itemNo[i] == -1) {
            HuSprAttrSet(temp_s3, i + 0xB, 0x8000);
        }
    }
}

RECOMP_PATCH void MBStatusAnimCreate_00107DB0(void) {
    void *temp_v0;
    s32 i;
    s16 *spriteIDs;
    s32 sp10[2] = { 0x130112, 0x130111 };

    spriteIDs = D_80105588_shared_board;
    // unk sprite id
    temp_v0 = DataRead(0x13010F);
    spriteIDs[0] = func_80055810_main(temp_v0);
    DataClose(temp_v0);

    // create player sprite ids
    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        temp_v0 = DataRead(D_80101944_shared_board[GwPlayer[i].chr]);
        spriteIDs[i + 1] = func_80055810_main(temp_v0);
        DataClose(temp_v0);
    }

    // create coin and star sprite ids
    for (i = 0; i < ARRAY_COUNT(sp10); i++) {
        temp_v0 = DataRead(sp10[i]);
        spriteIDs[i + 5] = func_80055810_main(temp_v0);
        DataClose(temp_v0);
    }

    // create placement sprite id
    temp_v0 = DataRead(0x130110);
    spriteIDs[8] = func_80055810_main(temp_v0);
    DataClose(temp_v0);

    // create COM text sprite id
    temp_v0 = DataRead(0x1300D1);
    spriteIDs[9] = func_80055810_main(temp_v0);
    DataClose(temp_v0);

    // create item sprite ids
    for (i = 0; i < ITEMS_END; i++) {
        temp_v0 = DataRead(D_801019D0_shared_board[i]);
        spriteIDs[i + 10] = func_80055810_main(temp_v0);
        DataClose(temp_v0);
    }

    // The Bomb's.
    temp_v0 = DataRead(BOMB_ICON_SMALL);
    bomb_small_icon = func_80055810_main(temp_v0);
    DataClose(temp_v0);
    party_item_sprites_make();
}

RECOMP_PATCH void MBStatusAnimKill_00107F68(void) {
    s32 i;
    s16 *spriteIDs = D_80105588_shared_board;

    HuSprKill(spriteIDs[0]);
    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        HuSprKill(spriteIDs[i + 1]);
    }

    for (i = 0; i < 2; i++) {
        HuSprKill(spriteIDs[i + 5]);
    }

    HuSprKill(spriteIDs[8]);
    HuSprKill(spriteIDs[9]);

    for (i = 0; i < ITEMS_END; i++) {
        HuSprKill(spriteIDs[i + 10]);
    }

    if (bomb_small_icon != -1) {
        HuSprKill(bomb_small_icon);
        bomb_small_icon = -1;
    }
    party_item_sprites_kill();
}

RECOMP_PATCH void MBStatusItemSprCreate_00109BB8(s32 playerNo, s32 arg1) {
    BoardStatus *temp_s7 = &mbStatusData[playerNo];
    s16 temp_s5 = temp_s7->playerIndex;
    void *var_s2 = NULL;
    s32 sp10;
    s32 sp14;
    s16 i;
    
    for (i = 0; i < ARRAY_COUNT(GwPlayer->itemNo); i++) {
        var_s2 = NULL;
        if (GwPlayer[playerNo].itemNo[i] != ITEM_NONE) {
            var_s2 = DataRead(big_icon(GwPlayer[playerNo].itemNo[i]));
        } else {
            if (i == 0) {
                var_s2 = DataRead(0x13025E);
            }
        }

        if (var_s2 != NULL) {
            temp_s7->unk_40[i] = func_80055810_main(var_s2);
            DataClose(var_s2);
            func_80055024_main(temp_s5, i + 2, temp_s7->unk_40[i], 0);
            if (i != 0) {
                HuSprPriSet(temp_s5, i + 2, (playerNo * 5) + 0x4790);
            } else {
                HuSprPriSet(temp_s5, i + 2, ((playerNo * 5) + 0x478F) & 0xFFFF);
            }
            HuSprAttrSet(temp_s5, i + 2, 0x180C);
            HuSprAttrReset(temp_s5, i + 2, 0x8000);
            func_800552DC_main(temp_s5, i + 2, 0.0f);
            if (GwPlayer[playerNo].itemNo[0] != ITEM_NONE) {
                if (arg1 != 0) {
                    MBStatusItemPosGet(playerNo, i, &sp10, &sp14);
                    func_80054904_main(temp_s7->playerIndex, i + 2, sp10, sp14);
                } else {
                    switch (i) {
                        case 0:
                            func_80054904_main(temp_s5, i + 2, (i * 0x12) + 3, 5);
                            break;
                        case 1:
                            func_80054904_main(temp_s5, i + 2, (i * 0x12) + 3, -5);
                            break;
                        case 2:
                            func_80054904_main(temp_s5, i + 2, (i * 0x12) + 3, 5);
                            break;
                    }
                }
            } else {
                if (arg1 != 0) {
                    f32 xPos, yPos;
                    xPos = (PlayerBoardStatusRootPosition[playerNo][0] + 0x38);
                    yPos = (PlayerBoardStatusRootPosition[playerNo][1] + 0x13);
                    xPos = xPos + 22.0f;
                    xPos = xPos - 4.0f;

                    func_80054904_main(temp_s7->playerIndex, 2, xPos, yPos);
                } else {
                    func_80054904_main(temp_s5, 2, 0x12, 0);
                }
            }
            HuSprScaleSet(temp_s5, i + 2, 1.0f, 1.0f);
            func_800550B4_main(temp_s5, i + 2, 0.0f);
            if (playerNo == GwSystem.current_player_index) {
                func_80055458_main(temp_s5, i + 2, 0x100);
            } else {
                func_80055458_main(temp_s5, i + 2, 0x80);
            }

        } else {
            temp_s7->unk_40[i] = -1;
        }
    }
}

// EDDB0.c's computer decisions, Bowser's his fork's or at random, an item's on a guest board by that board's own spaces
// (combined_item_leaf).
RECOMP_PATCH s16 MBComTreeExec(DecisionTreeNonLeafNode *arg0) {
    char pad[38];
    DecisionTreeNonLeafNode *node = arg0;
    GW_PLAYER *player;
    s16 cmp;
    s16 clink;
    s16 cidxMin;
    s16 cidxMax;
    u32 idx;
    s32 turns;
    u32 limit;
    s32 pct;
    s32 i;
    DecisionTreeNonLeafNode leaf;

    // Bowser's walk: the way a board's own fork picks for him, else a junction at random, as MP2's.
    if (GwSystem.current_player_index == 4) {
        return combined_fork_pick() >= 0 ? combined_fork_pick() : rand8() & 1;
    }
    i = combined_item_leaf((u32)arg0, D_80102BC2_shared_board);
    if (i >= 0) {
        leaf.type = 0;
        leaf.node_data2.data = i;
        node = &leaf;
    }

    for (;; node++) {
        switch (node->type) {
            case 1:
                if (MBPlayerCoinCheck(-1, node->node_data1.data) != 0) {
                    break;
                }
                continue;

            case 2:
                for (i = 0; i < 8; i++) {
                    if (!((1 << i) & node->node_data1.data)) {
                        continue;
                    }
                    if (GwSystem.current_board_index == 2) {
                        if ((GwSystem.boardData.halfWordBytes[2] >> GwSystem.current_player_index) & 1) {
                            if (GWBoardFlagCheck(0x12) == 0) {
                                if (i == GwSystem.boardData.halfWordBytes[0]) {
                                    break;
                                } else {
                                    continue;
                                }
                            }
                        }
                    }
                    if (!GWBoardFlagCheck(D_80100D50_shared_board[i])) {
                        break;
                    }
                }
                if (i == 8) {
                    continue;
                }
                break;

            case 3:
                if ((1 << (mbWalkNum - 1)) & node->node_data1.data) {
                    break;
                }
                continue;

            case 4:
                idx = node->node_data1.data >> 0x14;
                cmp = node->node_data1.data_u16[1];
                idx &= 0xFF;
                switch ((node->node_data1.data >> 0x10) & 0xF) {
                    case 0:
                        if (GwSystem.boardData.halfWordBytes[idx] == cmp) {
                            break;
                        }
                        continue;
                    case 1:
                        if (GwSystem.boardData.halfWordBytes[idx] != cmp) {
                            break;
                        }
                        continue;
                    case 2:
                        if (GwSystem.boardData.halfWordBytes[idx] < cmp) {
                            break;
                        }
                        continue;
                    case 3:
                        if (GwSystem.boardData.halfWordBytes[idx] <= cmp) {
                            break;
                        }
                        continue;
                    case 4:
                        if (GwSystem.boardData.halfWordBytes[idx] > cmp) {
                            break;
                        }
                        continue;
                    case 5:
                        if (GwSystem.boardData.halfWordBytes[idx] >= cmp) {
                            break;
                        }
                        continue;
                }
                break;

            case 0:
                break;

            case 5:
                if ((1 << BoardPlayerRankCalc(MBPlayerTurnGet())) & node->node_data1.data) {
                    break;
                }
                continue;

            case 6:
                if (node->node_data1.func() != 0) {
                    break;
                }
                continue;

            case 7:
                turns = MBTurnRemain();
                limit = node->node_data1.signed_data;
                if ((limit > turns) == 0) {
                    break;
                }
                continue;

            case 8:
                if (MBItemFind(GwSystem.current_player_index, node->node_data1.data) != -1) {
                    break;
                }
                continue;

            case 9:
                limit = node->node_data1.signed_data;
                turns = mbWalkNum;
                if ((limit > turns) == 0) {
                    break;
                }
                continue;

            case 10:
                clink = node->node_data1.data_u8[1];
                cidxMin = node->node_data1.data_u8[2];
                cidxMax = node->node_data1.data_u8[3];
                player = MBPlayerGet(-1);
                if (player->clink != clink) {
                    continue;
                }
                if (player->cidx >= cidxMin && player->cidx <= cidxMax) {
                    break;
                }
                continue;

            case 11:
                clink = node->node_data1.data_u8[1];
                cidxMin = node->node_data1.data_u8[2];
                cidxMax = node->node_data1.data_u8[3];
                for (i = 0; i < 4; i++) {
                    if (i == MBPlayerTurnGet()) {
                        continue;
                    }
                    player = MBPlayerGet(i);
                    if (player->clink != clink) {
                        continue;
                    }
                    if (player->cidx >= cidxMin && player->cidx <= cidxMax) {
                        break;
                    }
                }
                if (i >= 4) {
                    continue;
                }
                /* fallthrough */
            case 12:
                if (MBPlayerCoinCheck(-1, node->node_data1.data) == 0) {
                    break;
                }
                continue;

            case 13:
                if ((GwPlayer[MBPlayerTurnGet()].chr != node->node_data1.data) == 0) {
                    break;
                }
                continue;

            case 14:
                clink = node->node_data1.data_u8[1];
                cidxMin = node->node_data1.data_u8[2];
                cidxMax = node->node_data1.data_u8[3];
                player = MBPlayerGet(node->node_data1.data_u8[0]);
                if (player->clink != clink) {
                    continue;
                }
                if (player->cidx >= cidxMin && player->cidx <= cidxMax) {
                    break;
                }
                continue;

            case 15:
                clink = node->node_data1.data_u8[1];
                cidxMin = node->node_data1.data_u8[2];
                cidxMax = node->node_data1.data_u8[3];
                player = MBPlayerGet(D_80102BC2_shared_board);
                if (player->clink != clink) {
                    continue;
                }
                if (player->cidx >= cidxMin && player->cidx <= cidxMax) {
                    break;
                }
                continue;

            case 16:
                for (i = 0; i < 4; i++) {
                    if (MBPlayerTurnGet() == i) {
                        continue;
                    }
                    if (MBPlayerCoinCheck(i, node->node_data1.data) != 0) {
                        i++;
                        goto next_node;
                    }
                }
                continue;
        }

        if ((s32)node->node_data2.node_data < 0) {
            node = node->node_data2.node_data - 1;
            continue;
        }

        switch (MBPlayerGet(-1)->cpu_difficulty) {
            case 0:
                pct = node->node_data2.data_u8[3] & 0x7F;
                break;
            case 1:
                pct = (node->node_data2.data >> 7) & 0x7F;
                break;
            case 2:
                pct = (node->node_data2.data >> 0xE) & 0x7F;
                break;
            case 3:
                pct = (node->node_data2.data >> 0x15) & 0x7F;
                break;
            default:
                pct = 0;
                break;
        }

        if (MBRandCheck100(pct) != 0) {
            cmp = (node->node_data2.data >> 0x1C) & 1;
        } else {
            cmp = ((node->node_data2.data >> 0x1C) ^ 1) & 1;
        }
        return cmp;
    next_node:;
    }
}

// EDDB0.c's computer's item: the board's own choice (MBComItemDecideHookSet's), made with the Bomb out of the player's
// slots, so a computer never chooses it (choosing it would choose it again, the menu saying no each time) and still
// chooses among the rest. The hook is data that MP3's syms have only as D_80102BC4_shared_board.NON_MATCHING.
extern s32 (*bomb_com_decide_hook)(void);
__asm__(".globl bomb_com_decide_hook\n bomb_com_decide_hook = 0x80102BC4\n");

// A party item is decided on first, by its own chance (party_item_com), and is out of the slots too for the board's
// choice, which reads what an item is worth from tables that end before it: one that another player holds is one of the
// game's there.
RECOMP_PATCH s32 MBComItemDecide(void) {
    s32 player = GwSystem.current_player_index;
    s8* mine = GwPlayer[player].itemNo;
    s8 saved[MB_MAX_PLAYERS][3];
    s32 slot_of[3];
    s32 kept = 0;
    s32 slot;
    s32 i;
    s32 j;

    slot = party_item_com();
    if (slot >= 0) {
        return slot;
    }
    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        for (j = 0; j < 3; j++) {
            saved[i][j] = GwPlayer[i].itemNo[j];
            if (i != player && is_party_item(saved[i][j])) {
                GwPlayer[i].itemNo[j] = party_item_stand_in(saved[i][j]);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (saved[player][i] != BOMB_ID && !is_party_item(saved[player][i])) {
            slot_of[kept] = i;
            mine[kept++] = saved[player][i];
        }
    }
    for (i = kept; i < 3; i++) {
        mine[i] = ITEM_NONE;
    }
    // With nothing but those held there is nothing to ask about; with none of them, the board is asked as it always is.
    slot = kept == 3 || mine[0] != ITEM_NONE ? bomb_com_decide_hook() : -1;
    for (i = 0; i < MB_MAX_PLAYERS; i++) {
        for (j = 0; j < 3; j++) {
            GwPlayer[i].itemNo[j] = saved[i][j];
        }
    }
    if (kept == 3) {
        return slot;
    }
    return slot >= 0 && slot < kept ? slot_of[slot] : -1;
}

// FA250.c's board events.
event_list_entry* board_space_events(s16 space, s16 activation);
// boards.c's: MP1's Event Block, found where a player lands on its space (after the space's own events, as MP1's).
void mp1_event_block_land(s16 space);
// boards.c's: a player's turn begins, for MP1's blocks where the party has them.
void mp1_turn_start(void);
// boards.c's: what MP1's block a roll was does, after the roll and before the walk.
s16 mp1_block_after(void);
// boards.c's: a guest board's own at the round's start, before the board's own events then.
void combined_round_start(void);
// boards.c's: a reversed walk on a guest board, its next space set after a space's events, which stand aside where
// they are a forward way's.
void guest_reverse_walk(s16 space, s16 activation);
s32 guest_reverse_skip(s16 space, s16 activation, void (*fn)(void));
RECOMP_PATCH s32 MBMasuEventCall(s16 arg0, s16 arg1) {
    event_list_entry *entry;
    Process *proc;
    s16 prevSpace;
    s16 warped;
    s32 ret;

    // The round's end: the Bomb goes off before the board's own.
    if (arg0 == -3 && arg1 == 7) {
        bomb_go_off();
    }
    if (arg0 == -2 && arg1 == 7) {
        combined_round_start();
    }

    if ((GwSystem.current_player_index == 4) && (arg1 != 1)) {
        return 0;
    }
    if (arg0 == -5 && arg1 == 7) {
        guest_turn_start();
        mp1_turn_start();
    }

    switch (arg0) {
        case -2: entry = D_80105278_shared_board; break;
        case -3: entry = D_8010527C_shared_board; break;
        case -4: entry = D_80105280_shared_board; break;
        case -5: entry = D_80105284_shared_board; break;
        default: entry = board_space_events(arg0, arg1); break; // boards.c's
    }

    ret = 0;
    prevSpace = MBMasuCurGet();
    MBMasuCurSet(arg0);

    if (entry != NULL) {
        while (entry->activation_type != 0) {
            if (entry->activation_type == arg1 && !(arg0 >= 0 && guest_reverse_skip(arg0, arg1, entry->event_fn))) {
                D_80105288_shared_board = 0;
                switch (entry->execution_type) {
                    case 1:
                        entry->event_fn();
                        break;
                    case 2:
                        proc = HuPrcCurrentGet();
                        HuPrcChildLink(proc, omAddPrcObj(entry->event_fn, 0x4800, 0, 0));
                        HuPrcChildWait();
                        break;
                }
                ret |= D_80105288_shared_board;
            }
            entry++;
        }
    }
    if (arg1 == 3 && arg0 >= 0) {
        mp1_event_block_land(arg0);
    }
    if (arg1 == 9) {
        // MP1's Warp put the player on another space, which the walk of none after it doesn't make the current one.
        warped = mp1_block_after();
        if (warped >= 0) {
            prevSpace = warped;
        }
    }
    if (arg0 >= 0) {
        guest_reverse_walk(arg0, arg1);
    }

    MBMasuCurSet(prevSpace);
    return ret;
}
