// The players' names in MP1's three winners' banner (Tug o' War's "MARIO / LUIGI / YOSHI / WINS!"): WALUIGI kept as far
// from the picture's sides as MP1's own names are (docs/characters.md, "MP1's names in a minigame").
//
// MP1 draws its big texts from 8 messages, each made here with its type and the numbers or text it says. Type 19 names
// three players by character, each on a line of its own: the first centred at x 80, the second at 160, the third at 240.
// Every name but DK's has 5 letters; WALUIGI has 7, so as the first or the third it reached a letter nearer the side.
//
// And the boxes of a board's opening that name the players in their order ("2nd is GameGuy."), wide enough for them.
#include "patches.h"

typedef struct {
    u8 type;
    u8 state; // 0 free, 1 shown, 2 over, 4 to be closed
    u8 style;
    u8 unk_03;
    s16 frame;
    s16 length;
    s16 numbers[4];
    u8* text;
    s16 groups[16];
    s16 anims[16];
    f32 x, y;
    f32 scale_x, scale_y;
    f32 unk_64;
} Message;

#define MESSAGES 8
#define MESSAGE ((Message*)0x800ED740)
#define LAST_LENGTH (*(s16*)0x800ED720)
#define TIMER (*(s8*)0x800F3FFC) // the message of type 8's index

// The names by character, Mario to DK: pointers to up to 7 letters and a NUL, DK's (4 bytes) first and Mario's last.
#define CHARACTERS 6
#define DK 5
#define NAMES ((u8**)0x800C624C)
#define OWN_NAME(character) ((character) == DK ? (u8*)0x800CBA44 : (u8*)0x800CBA68 - (character) * 8)
#define MAX_LETTERS 7
// The letters of a name MP1 leaves room for, and the spaces that move a centred name one letter: a space is half a
// letter wide, and half of what is added goes to the other side.
#define NAME_LETTERS 5
#define SPACES_A_LETTER 4

// The overlay there now, a board's opening, and the size in letters and lines of its boxes with a name in them.
#define OVERLAY (*(s32*)0x800F09F4)
#define BOARD_OPENING 0x62
#define ORDER_LETTERS 8
#define ORDER_LINES 1

#define PLACED_SIZE (MAX_LETTERS + (MAX_LETTERS - NAME_LETTERS) * SPACES_A_LETTER / 2 + 1)
NETPLAY_STATE static u8 placed[2][PLACED_SIZE] = { { 0 } };

// A name at the picture's side moved in by what it has over MP1's own on that side, half of its letters over.
static void place_name(s32 slot, s32 character, s32 to_right) {
    u8* name;
    u8* to = placed[slot];
    s32 letters, spaces, i;

    if (character < 0 || character >= CHARACTERS) {
        return;
    }
    name = OWN_NAME(character);
    for (letters = 0; letters < MAX_LETTERS && name[letters] != 0; letters++) {
    }
    spaces = (letters - NAME_LETTERS) * SPACES_A_LETTER / 2;
    if (spaces <= 0) {
        return;
    }
    for (i = 0; to_right && i < spaces; i++) {
        *to++ = ' ';
    }
    for (i = 0; i < letters; i++) {
        *to++ = name[i];
    }
    for (i = 0; !to_right && i < spaces; i++) {
        *to++ = ' ';
    }
    *to = 0;
    NAMES[character] = placed[slot];
}

// Before the banner's letters are made, from NAMES, as it is first drawn; it counts them there in each frame after, so
// the names stay placed until the next message, which has them centred again.
static void place_names(Message* message) {
    s32 i;

    for (i = 0; i < CHARACTERS; i++) {
        NAMES[i] = OWN_NAME(i);
    }
    if (message->type == 19) {
        place_name(0, message->numbers[0], TRUE);
        place_name(1, message->numbers[2], FALSE);
    }
}

// Makes a message; -1 where all 8 are in use. MP1's own but for place_names.
RECOMP_PATCH s32 GMesCreate(s16 type, ...) {
    __builtin_va_list args;
    Message* message;
    s32 index, i;

    for (index = 0; index < MESSAGES && MESSAGE[index].state != 0; index++) {
    }
    if (index == MESSAGES) {
        return -1;
    }
    message = &MESSAGE[index];
    message->state = 1;
    message->type = type;
    message->frame = 0;
    message->x = 160.0f;
    message->y = 120.0f;
    message->scale_y = 1.0f;
    message->scale_x = 1.0f;
    message->unk_64 = 0.0f;
    message->unk_03 = 0xFF;
    message->length = 60;
    for (i = 0; i < 16; i++) {
        message->groups[i] = -1;
        message->anims[i] = -1;
    }

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wvarargs" // type is an s16 in MP1's own; o32 passes it as a word all the same
    __builtin_va_start(args, type);
#pragma clang diagnostic pop
    switch (type) {
        case 0:
        case 2:
        case 14:
        case 16:
        case 18:
            message->length = 45;
            break;
        case 4:
        case 5:
            message->numbers[0] = __builtin_va_arg(args, s32);
            break;
        case 6:
        case 7:
            message->text = __builtin_va_arg(args, u8*);
            message->x = __builtin_va_arg(args, s32);
            message->y = __builtin_va_arg(args, s32);
            message->scale_x = __builtin_va_arg(args, f64);
            message->scale_y = __builtin_va_arg(args, f64);
            message->style = __builtin_va_arg(args, s32);
            break;
        case 8:
            TIMER = index;
            message->numbers[0] = __builtin_va_arg(args, s32);
            message->x = 160.0f; // not the x and y it is given
            message->y = 28.0f;
            break;
        case 15:
            message->numbers[0] = __builtin_va_arg(args, s32);
            message->numbers[1] = __builtin_va_arg(args, s32);
            break;
        case 19:
            message->numbers[0] = __builtin_va_arg(args, s32);
            message->numbers[1] = __builtin_va_arg(args, s32);
            message->numbers[2] = __builtin_va_arg(args, s32);
            message->y = 160.0f;
            break;
    }
    __builtin_va_end(args);
    place_names(message);
    LAST_LENGTH = 90;
    return index;
}

// The letters the longest name has over MP1's own.
static s32 letters_over(void) {
    s32 over = 0, i, letters;

    for (i = 0; i < CHARACTERS; i++) {
        u8* name = OWN_NAME(i);
        for (letters = 0; letters < MAX_LETTERS && name[letters] != 0; letters++) {
        }
        if (letters - NAME_LETTERS > over) {
            over = letters - NAME_LETTERS;
        }
    }
    return over;
}

// Makes a text box of so many letters and lines. MP1's own, but the opening's with a name in it is as much wider as the
// longest name is longer: the arrow at its right side covered the end of "GameGuy.".
RECOMP_PATCH s32 CreateTextWindow(s32 x, s32 y, s32 letters, s32 lines) {
    s32 window;

    if (OVERLAY == BOARD_OPENING && letters == ORDER_LETTERS && lines == ORDER_LINES) {
        letters += letters_over();
    }
    window = func_8006D010(x, y, letters * 11 + 8, lines * 14 + 6, 0, 0);
    func_8006E154(window, 0xC8);
    func_800717C0(window);
    func_8006DA1C(window, 0x40, 0x40);
    return window;
}
