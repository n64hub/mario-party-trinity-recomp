// The combined program's: MP3's board select (its msetup overlay's, 506F20.c's func_80113ED4_msetup), with R flipping
// the boards it steps through between MP3's six and MP2's six. Each board's text follows the set; a guest board is
// played on MP3's host board (mp3-patches/boards.c), so picking one picks the host and tells the program the guest
// (src/boards.cpp). An MP2 board not made yet says so and can't be picked. Party mode only: Duel's boards stay MP3's.

#include "patches.h"

typedef s16 Array2D[2][18];

typedef struct UnkStarLift {
    char unk_00[0x04];
    s16 unk4;
} UnkStarLift;

void func_8000BBFC_main(u16, s16);
void func_8000BC48_main(u16, s32);
void func_8000BCC8_main(u16, s32);
void func_8000BE5C_main(u16, f32, f32);
void func_8000C184_main(u16);
void func_8000BBD4_main(u16 spriteId, s16 x, s16 y);
s16 InitEspriteSlot(s16 arg0, u16 arg1, u16 arg2);
void func_8001ACDC_main(s16);
void Hu3DModelRotSet(s16, f32, f32, f32);
void Hu3DModelScaleSet(s16, f32, f32, f32);
void func_8001C258_main(s16, s32, s32);
void HuSprKill(s16);
void* DataReadTemp(s32 dirAndFile);
void DataCloseTemp(void* data);
s16 func_80055810_main(void*);
s32 _CheckFlag(s32);
void HuAudFXPlay(s32);
void HuPrcVSleep(void);
void func_8010B82C_msetup(s32);
void func_8010B858_msetup();
void func_8010B998_msetup();
s32 func_8010D684_msetup(s16, s16*);
void func_8010DDD8_msetup(void*);
omObjData* func_8010DE38_msetup(s32, s32, s32);
void func_8010E4BC_msetup(Array2D*, s32, s32);
void func_8010E4D8_msetup(Array2D*, s32);
void func_8010E8C8_msetup(Array2D*, s32, s32, f32, f32, f32, f32, s32);
void func_8010F320_msetup(s32, s32, s16, s16);
extern s32 D_80119420_msetup;
extern s32 D_80119E94_msetup[];
extern s32 D_80119EAC_msetup[];
extern s32 D_80119EC4_msetup[];
extern s32 D_80119EE0_msetup[];
extern s16 D_8011A938_msetup;
extern s16 D_8011A948_msetup;
extern u8 D_8011AA45_msetup;

// The natives (src/boards.cpp): MP2's board in a slot (0 to 5, MP2's own order), its guest number (0: not made yet,
// -1: no MP2 ROM) and its text, MP2's own as MP3's window draws it, in text; and the guest board picked for the party
// (0: MP3's own).
s32 combined_board_slot(s32 slot, char* text);
void combined_board_pick(s32 guest);
__asm__(".globl combined_board_slot\n combined_board_slot = 0x8F000F4C\n"
        ".globl combined_board_pick\n combined_board_pick = 0x8F000F50\n");

#define MODE_PARTY 0
#define MODE_DUEL 1
#define FLAG_WALUIGIS_ISLAND 0x31
#define FLAG_BACKTRACK 0x30
#define GUEST_SLOTS 6
#define HOST_BOARD 0

static s32 guest_shown;            // MP2's boards are the ones shown (kept for the next visit, as the board is)
static u8 guest_slot;              // and the one last picked of them
static s32 guest_ids[GUEST_SLOTS];
static char guest_text[GUEST_SLOTS][256] __attribute__((aligned(8)));

RECOMP_PATCH s32 func_80113ED4_msetup(UnkStarLift* arg0) {
    Array2D sp20;
    s16 unk_68;
    s32* mainFSArray;
    s32 boardCountMaxCopy;
    f32 var_f20;
    void* temp_v0_4;
    omObjData* temp_s5;
    s16 prevBoardIndex;
    s16 backgroundEspriteSlot;
    s16 var_s6;
    s32 pad;
    s32 var_fp;
    s32 boardCountMax;
    s32* boardDescriptionId;
    s16 curBoardIndex;
    s16 hostIndex;
    s16 temp;
    s32 guests;
    s32 i;
    f32 tempFloat;

    boardDescriptionId = NULL;
    mainFSArray = NULL;
    curBoardIndex = D_8011AA45_msetup;
    hostIndex = curBoardIndex;
    arg0->unk4 = 0;
    backgroundEspriteSlot = -1;
    var_s6 = -1;
    boardCountMax = 6;
    var_fp = 70;
    tempFloat = 1.0f;
    guests = D_8011A938_msetup == MODE_PARTY;

    switch (D_8011A938_msetup) {
        case MODE_PARTY:
            boardDescriptionId = D_80119EC4_msetup;
            mainFSArray = D_80119E94_msetup;
            tempFloat = 1.0f;
            var_fp = 74;
            boardCountMax = 5;
            if (_CheckFlag(FLAG_WALUIGIS_ISLAND) != 0) {
                boardCountMax = 6;
            }
            break;
        case MODE_DUEL:
            boardDescriptionId = D_80119EE0_msetup;
            mainFSArray = D_80119EAC_msetup;
            var_fp = 74;
            boardCountMax = 5;
            if (_CheckFlag(FLAG_BACKTRACK) != 0) {
                boardCountMax = 6;
            }
            break;
    }
    if (guests) {
        for (i = 0; i < GUEST_SLOTS; i++) {
            guest_ids[i] = combined_board_slot(i, guest_text[i]);
        }
        guests = guest_ids[0] >= 0; // no MP2 set without MP2's ROM
    }
    if (!guests) {
        guest_shown = 0;
    } else if (guest_shown) {
        curBoardIndex = guest_slot;
    }

    func_8010B998_msetup();
    func_8010E4BC_msetup(&sp20, 2, 0);
    func_8010E4D8_msetup(&sp20, 2);
    temp = sp20[0][12];
    temp_s5 = func_8010DE38_msetup(0x40, 0x100, 0x48);
    func_8010B82C_msetup(boardDescriptionId[6]);
    func_8010B858_msetup();
    HuAudFXPlay(0x2D9);
    func_8010E8C8_msetup(&sp20, 2, 0xF, 720.0f, 565.0f, 0.1f, 1.0f, 1);
    func_8001C258_main(sp20[1][12], 4, 4);

    for (var_f20 = 0.0f; var_f20 < 180.0f; var_f20 += (180.0f / 7.0f)) {
        Hu3DModelRotSet(temp, 0, var_f20, 0);
        HuPrcVSleep();
    }

    Hu3DModelRotSet(temp, 0, 180.0f, 0);
    temp_s5->work[0] = 1;
    temp_s5->work[1] = 36;

    for (var_f20 = 1.0f; var_f20 < 2.5f; var_f20 += (3.0f / 14.0f)) {
        Hu3DModelScaleSet(temp, var_f20, var_f20, var_f20);
        HuPrcVSleep();
    }

    Hu3DModelScaleSet(temp, 2.5f, 2.5f, 2.5f);
    prevBoardIndex = -1;
    pad = func_8010D684_msetup(D_8011A948_msetup, &unk_68);
    boardCountMaxCopy = boardCountMax;
    while (1) {
        s32 count = guest_shown ? GUEST_SLOTS : boardCountMaxCopy;

        pad = func_8010D684_msetup(D_8011A948_msetup, &unk_68);
        if (pad & A_BUTTON) {
            if (guest_shown && guest_ids[curBoardIndex] == 0) {
                HuAudFXPlay(4); // not made yet
            } else {
                HuAudFXPlay(2);
                break;
            }
        }
        if (pad & B_BUTTON) {
            HuAudFXPlay(4);
            curBoardIndex = -1;
            break;
        }
        if (guests && (pad & R_TRIG)) {
            // The other set, at the board of it last shown.
            if (guest_shown) {
                guest_slot = curBoardIndex;
                curBoardIndex = hostIndex;
            } else {
                hostIndex = curBoardIndex;
                curBoardIndex = guest_slot;
            }
            guest_shown = !guest_shown;
            prevBoardIndex = -1;
            HuAudFXPlay(1);
            temp_s5->work[0] = 4;
        } else if (pad & (U_JPAD | R_JPAD)) {
            curBoardIndex++;
            curBoardIndex = (count <= curBoardIndex) ? 0 : curBoardIndex;
            HuAudFXPlay(1);
            temp_s5->work[0] = 4;
        } else if (pad & (D_JPAD | L_JPAD)) {
            if (--curBoardIndex < 0) {
                curBoardIndex = count - 1;
            }
            HuAudFXPlay(1);
            temp_s5->work[0] = 3;
        }
        if (prevBoardIndex != curBoardIndex) {
            if (backgroundEspriteSlot >= 0) {
                for (i = 255; i > 0; i -= (255 / 5)) {
                    func_8000BBFC_main(backgroundEspriteSlot, i);
                    HuPrcVSleep();
                }
                func_8000C184_main(backgroundEspriteSlot);
                HuSprKill(var_s6);
            }
            // A guest board's picture is its slot's MP3 one for now.
            temp_v0_4 = DataReadTemp(mainFSArray[curBoardIndex]);
            var_s6 = func_80055810_main(temp_v0_4);
            DataCloseTemp(temp_v0_4);
            backgroundEspriteSlot = InitEspriteSlot(var_s6, 0, 1);
            func_8000BC48_main(backgroundEspriteSlot, 0x1000);
            func_8000BCC8_main(backgroundEspriteSlot, 1);
            func_8000BBD4_main(backgroundEspriteSlot, 0xA0, var_fp);
            func_8000BE5C_main(backgroundEspriteSlot, tempFloat, tempFloat);
            for (i = 0; i < 255; i += (255 / 5)) {
                func_8000BBFC_main(backgroundEspriteSlot, i);
                HuPrcVSleep();
            }
            func_8000BBFC_main(backgroundEspriteSlot, 0xFF);
            prevBoardIndex = curBoardIndex;
            func_8010B82C_msetup(guest_shown ? (s32)(u32)guest_text[curBoardIndex] : boardDescriptionId[curBoardIndex]);
        }
        HuPrcVSleep();
    }

    arg0->unk4 = curBoardIndex;
    if (curBoardIndex >= 0) {
        if (guest_shown) {
            guest_slot = curBoardIndex;
            combined_board_pick(guest_ids[curBoardIndex]);
            D_8011AA45_msetup = HOST_BOARD;
        } else {
            combined_board_pick(0);
            D_8011AA45_msetup = curBoardIndex;
        }
    }

    temp_s5->work[0] = 2;
    temp_s5->work[1] = 17;

    for (i = 255; i > 0; i -= (255 / 5)) {
        func_8000BBFC_main(backgroundEspriteSlot, i);
        HuPrcVSleep();
    }

    func_8000BBFC_main(backgroundEspriteSlot, 0);

    for (var_f20 = 2.5f; var_f20 > 1.0f; var_f20 += -(3.0f / 14.0f)) {
        Hu3DModelScaleSet(temp, var_f20, var_f20, var_f20);
        HuPrcVSleep();
    }

    Hu3DModelScaleSet(temp, 1.0f, 1.0f, 1.0f);

    for (var_f20 = 180.0f; var_f20 < 360.0f; var_f20 += (180.0f / 7.0f)) {
        Hu3DModelRotSet(temp, 0, var_f20, 0);
        HuPrcVSleep();
    }

    Hu3DModelRotSet(temp, 0, 0.0f, 0);
    func_8001C258_main(sp20[1][12], 4, 0);
    HuAudFXPlay(0x2DA);
    func_8010E8C8_msetup(&sp20, 2, 7, 360.0f, 400.0f, 1.0f, 0.1f, 1);

    if (curBoardIndex >= 0) {
        func_8010F320_msetup(D_80119420_msetup, 0, sp20[0][12], -1);
        func_8010F320_msetup(D_80119420_msetup, 2, backgroundEspriteSlot, var_s6);
        func_8001ACDC_main(sp20[1][12]);
    } else {
        for (i = 0; i < 2; i++) {
            func_8001ACDC_main(sp20[i][12]);
        }
        func_8000C184_main(backgroundEspriteSlot);
        HuSprKill(var_s6);
    }
    func_8010DDD8_msetup(temp_s5);
    return 0;
}
