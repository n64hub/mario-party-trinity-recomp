// The combined program's: the board's thumbnail on MP3's end-of-game Results (its boardresult2 overlay, 0x55). Its
// top left shows the board played as a 100x46 thumbnail, which func_80107964_boardresult2 makes once from a table of
// the boards' files by GwSystem's current_board_index; a guest board plays on MP3's host (Chilly Waters, 0), so it
// showed Chilly's. func_80108958_boardresult2, which the screen calls right after making it and again at each move of
// its cursor (its window's message and func_80105B98_boardresult2's motion, by the cursor), is patched here to put the
// guest board's own in the thumbnail's sprite first (src/boards.cpp's combined_results_picture: its board select
// picture in the frame of MP3's own), then do what it did. Each call makes it again, as nothing marks a sprite made
// for an earlier screen: the member's picture is changed in place (func_80055024_main keeps its place, priority and
// whether it shows), the old one killed and the new one put in the group's list, which the screen's end kills.

#include "patches.h"
#include "game/board.h"

void HuSprKill(s16);
void* DataReadTemp(s32 dirAndFile);
void DataCloseTemp(void* data);
s16 func_80055810_main(void*);
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
void func_80105B98_boardresult2(s16, s16);

// The native (src/boards.cpp): the thumbnail of the guest board MP3 plays, as an MP3 sprite file at dst, made in the
// frame of MP3's thumbnail at frame (its file as read); its size, 0 with no guest board. dst NULL: the size alone.
s32 combined_results_picture(void* frame, void* dst);
__asm__(".globl combined_results_picture\n combined_results_picture = 0x8F000F7C\n");

// func_800F4528_name_81's sprite group, as the screen keeps the thumbnail's (one member, its sprite in sprites[0]).
typedef struct ResultsGroup {
    struct ResultsGroup* next;
    struct ResultsGroup* prev;
    s16 count;
    s16 group;
    s16* sprites;
} ResultsGroup;

#define THUMBNAIL (*(ResultsGroup**)0x801099CC)  // the thumbnail's group
#define THUMBNAIL_FILES ((s32*)0x801098C4)       // each MP3 board's thumbnail file, by current_board_index
#define MESSAGES ((s32*)0x8010996C)              // the window's message, by CHOICE
#define SCREEN (*(void***)0x801099C8)            // the screen's struct: its window at +8
#define CHOICE (*(s32*)0x801097B0 + *(s32*)0x801097B4) // where the cursor is
#define MOTIONS ((s32*)0x801099F8)               // by CHOICE, an index of MOTION_IDS
#define MOTION_IDS ((s16*)0x80109A38)

static void guest_thumbnail(void) {
    ResultsGroup* g = THUMBNAIL;
    void* frame;
    void* data;
    s32 size;
    s16 sprite;

    if (GwSystem.current_board_index != 0 || g == NULL || g->sprites == NULL) {
        return;
    }
    frame = DataReadTemp(THUMBNAIL_FILES[0]);
    size = combined_results_picture(frame, NULL);
    if (size > 0 && (data = HuMemMemoryAllocTemp(size)) != NULL) {
        combined_results_picture(frame, data);
        sprite = func_80055810_main(data);
        HuMemMemoryFreeTemp(data);
        func_80055024_main(g->group, 0, sprite, 0);
        if (g->sprites[0] >= 0) {
            HuSprKill(g->sprites[0]);
        }
        g->sprites[0] = sprite;
    }
    DataCloseTemp(frame);
}

RECOMP_PATCH void func_80108958_boardresult2(void) {
    s16 window;

    guest_thumbnail();
    window = *(s16*)((u8*)SCREEN + 8);
    func_8005D294_main(window);
    func_8005B43C_main(window, MESSAGES[CHOICE], -1, -1);
    func_80105B98_boardresult2(**(s16**)(*(u8**)((u8*)SCREEN[0] + 0x3C) + 0x40), MOTION_IDS[MOTIONS[CHOICE]]);
}
