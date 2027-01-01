// The combined program's: MP3's "Want to play again?" after a guest's minigame played in the Mini-Game Room (its
// mgenter overlay, 0x68, event 0; src/combined.cpp's room_play sends MP3 there when the guest's is over, as MP3's own
// minigames return). A plays it again without its rules and B goes back to the room, MP3's own code for both. The
// screen names MP3's stand-in and shows its picture; here they are the guest's: its name from roulette.c's lists in the
// same lettering, and the picture its book has (src/room_books.cpp), or its game's logo where it has none (before one
// was kept, and in an online match). The three functions are lib/marioparty3's (asm/nonmatchings/overlays/mgenter),
// written out in C, MP3's own minigames as before.

#include "patches.h"
#include "game/data.h"
#include "game/esprite.h"
#include "game/hvq.h"
#include "game/process.h"
#include "game/sprite.h"

typedef struct GuestMinigame {
    s8 id;
    const char* name;
    u8 easy;
} GuestMinigame;
const GuestMinigame* mp2_room_pool(s32 kind, s32* count);
const GuestMinigame* mp1_room_pool(s32 kind, s32* count);

// src/combined.cpp's: the guest's minigame the screen asks about, its game (1 MP1, 2 MP2) << 8 | its ID, 0 for one of
// MP3's own. And src/room_books.cpp's, named in minigame_room.c: its picture.
s32 combined_room_guest(void);
__asm__(".globl combined_room_guest\n combined_room_guest = 0x8F000FC4\n");
s32 combined_room_picture(s32 game, s32 id, void* dst);

// mp3-patches/logo_title.c's.
s32 logo_title_show(s32 game, s32 x, s32 y, s32 max_w, s32 max_h);
void logo_title_move(s32 x, s32 y);
void logo_title_hide(void);

void* HuMemMemoryAllocPerm(u32 size);
void HuMemMemoryFreePerm(void* ptr);
void HuMemFree(void* data);
f32 sindf(f32 angle);
void* func_800364DC_main(void*);
void func_800365E8_main(void*);
s16 func_8003A308_main(char*, char*, s32, s16, u16);
void func_80106710_mgenter(char*); // a name's control codes taken out, in place

// mgenter's own data.
#define MINIGAME (*(s16*)0x80109B2A)     // the minigame, MP3's index from 0
#define SLIDE_IN (*(s16*)0x80109B24)     // 0 when the picture starts in, so the name does, then -1
#define NAME_LINES (*(s16*)0x80109B2E)   // 1: only the name on the screen
#define PICTURE_ANIM (*(s16*)0x80109B40)
#define PICTURE_SPRITE (*(s16*)0x80109B42)
#define PICTURE_NEXT (*(s16*)0x80109B44)
#define PICTURE_BUFFERS ((void**)0x80109B48) // three, 128x96 RGBA16
#define PICTURE_FILE_DATA (*(void**)0x80109B54)
#define SPRITE_MEMBER(sprite) (*(s16*)(*(u8**)0x800CD1DC + (sprite) * 0x24 + 4))
#define SPRITE_PIXELS(sprite) (**(void***)*(void**)((u8*)HuSprGet(SPRITE_MEMBER(sprite), 0) + 0x84))

#define PICTURE_Y 0x73
#define LOGO_W 144
#define LOGO_H 96
#define SLIDE_FRAMES 11

static s8 logo_shown;
static char name_text[64] __attribute__((aligned(8)));

// A guest's minigame's name, as roulette.c has it; NULL for none of that ID.
static const char* guest_name(s32 game, s32 id) {
    static const s8 kinds[] = { MINIGAME_4P, MINIGAME_1V3, MINIGAME_2V2, MINIGAME_BATTLE, MINIGAME_1V1, MINIGAME_ITEM };
    u32 k;
    s32 i;

    for (k = 0; k < sizeof(kinds); k++) {
        s32 count = 0;
        const GuestMinigame* pool = game == 1 ? mp1_room_pool(kinds[k], &count) : mp2_room_pool(kinds[k], &count);
        for (i = 0; pool != NULL && i < count; i++) {
            if (pool[i].id == id) {
                return pool[i].name;
            }
        }
    }
    return NULL;
}

// The name's process: made off the screen, then in from the left with the picture.
RECOMP_PATCH void func_80106568_mgenter(void) {
    char lettering[0x78] __attribute__((aligned(8))); // MP3's struct of it: its sprite groups at 0x20
    s32 guest = combined_room_guest();
    const char* name = guest != 0 ? guest_name(guest >> 8, guest & 0xFF) : NULL;
    s16 y = NAME_LINES == 1 ? 44 : 28;
    s16 group;
    s16 i;

    if (name != NULL) {
        for (i = 0; name[i] != 0 && i < (s16)sizeof(name_text) - 1; i++) {
            name_text[i] = name[i];
        }
        name_text[i] = 0;
        func_80106710_mgenter(name_text);
        i = func_8003A308_main(lettering, name_text, 0, -1, -1);
    } else {
        char* text = func_800364DC_main((void*)(MINIGAME + 0x4700));
        func_80106710_mgenter(text);
        i = func_8003A308_main(lettering, text, 0, -1, -1);
        func_800365E8_main(text);
    }
    group = *(s16*)(lettering + 0x20 + i * 2);
    func_80054904_main(group, 0, 0, -100);
    SLIDE_IN = -1;
    while (TRUE) {
        if (SLIDE_IN == 0) {
            for (i = 0; i < SLIDE_FRAMES; i++) {
                f32 in = sindf(i * 9.0f);
                func_80054904_main(group, 0, (s16)(in * 160.0f), y);
                if (logo_shown) {
                    logo_title_move((s32)(in * 240.0f - 80.0f), PICTURE_Y); // as the picture comes
                }
                HuPrcVSleep();
            }
            SLIDE_IN = -1;
        }
        HuPrcVSleep();
    }
}

// The minigame's picture into the next of the sprite's buffers, and shown: MP3's preview (its file's number), or the
// guest's own; with none, the sprite stays hidden, as it is made, and the guest's game's logo is in its place.
RECOMP_PATCH void func_801096EC_mgenter(s16 preview) {
    void* buffer = PICTURE_BUFFERS[PICTURE_NEXT];
    s32 guest = combined_room_guest();

    logo_shown = FALSE;
    if (guest != 0) {
        if (!combined_room_picture(guest >> 8, guest & 0xFF, buffer)) {
            logo_shown = logo_title_show(guest >> 8, -80, PICTURE_Y, LOGO_W, LOGO_H) > 0;
            return;
        }
    } else {
        void* image = DataRead(0x170000 | preview);
        void* tables = DataRead(0x170000 | (preview + 1));
        u8* work;
        hvqMpsInit1(0xFF);
        hvqMpsDecodeStart1(tables);
        work = HuMemMemoryAllocPerm(0xC00);
        hvqMpsDecode1(image, buffer, 0x80, work);
        HuMemMemoryFreePerm(work);
        DataClose(image);
        DataClose(tables);
    }
    SPRITE_PIXELS(PICTURE_SPRITE) = buffer;
    PICTURE_NEXT = (PICTURE_NEXT + 1) % 3;
    func_8000BB54_main(PICTURE_SPRITE);
}

// The screen left: the picture's sprite and its buffers freed, and the logo.
RECOMP_PATCH void func_80109820_mgenter(void) {
    s32 i;

    if (logo_shown) {
        logo_title_hide();
        logo_shown = FALSE;
    }
    SPRITE_PIXELS(PICTURE_SPRITE) = PICTURE_FILE_DATA;
    func_8000C184_main(PICTURE_SPRITE);
    HuSprKill(PICTURE_ANIM);
    for (i = 0; i < 3; i++) {
        HuMemFree(PICTURE_BUFFERS[i]);
    }
}
