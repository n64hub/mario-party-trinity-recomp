// The players' names in MP2's banners ("MARIO  LUIGI  WON!"): spaced as MP2's own where WALUIGI is one of them
// (docs/characters.md, "MP2's names in a minigame").
//
// MP2 draws its big texts from 8 messages, each made here with its type and the numbers or text it says. Three types name
// players side by side, by character, in the order given: 0x11 two, 0x15 three (the third alone, below), 0x16 four in two
// rows. Every name but DK's has 5 letters, centred on a place of its own; WALUIGI has 7, so it reached a letter further
// to each side, over the space between them or past the picture's edge.
#include "patches.h"

typedef struct {
    u8 type;
    u8 state;      // 0 free, 1 shown, 2 over
    u8 style;
    u8 unk_03;
    s16 frame;
    s16 length;
    s16 numbers[4];
    f32 unk_10;
    f32 unk_14;
    s32 unk_18;
    u8* text;
    s16 groups[16];
    s16 anims[16];
    f32 x, y;
    f32 scale_x, scale_y;
    s32 unk_70;
} Message;

#define MESSAGES 8
#define MESSAGE ((Message*)0x800F9570)
#define LAST_LENGTH (*(s16*)0x800F9508)
#define TIMER (*(u8*)0x8010002D) // the message of type 0xA's index

// The names by character, Mario to DK: pointers to 7 letters and a NUL each, the name centred in spaces, DK's first.
#define CHARACTERS 6
#define NAMES ((u8**)0x800CD028)
#define NAME_SIZE 8
#define OWN_NAME(character) ((u8*)0x800D32DC + (CHARACTERS - 1 - (character)) * NAME_SIZE)
// The letters of a name MP2 leaves room for, and the spaces that move a centred name one letter: a space is half a
// letter wide, and half of what is added goes to the other side.
#define NAME_LETTERS 5
#define SPACES_A_LETTER 4

#define BANNER_NAMES 4
#define PLACED_SIZE (7 + SPACES_A_LETTER + 1)
PATCH_STATE static u8 placed[BANNER_NAMES][PLACED_SIZE] = { { 0 } };

static s32 is_character(s32 character) {
    return character >= 0 && character < CHARACTERS;
}

// How many letters a name has, and in first where they start.
static s32 name_letters(s32 character, s32* first) {
    u8* name = OWN_NAME(character);
    s32 i, letters = 0;

    *first = 0;
    for (i = 0; i < NAME_SIZE - 1 && name[i] != 0; i++) {
        if (name[i] != ' ') {
            if (letters == 0) {
                *first = i;
            }
            letters = i + 1 - *first;
        }
    }
    return letters;
}

// A banner's name moved half_letters halves of a letter, to the right (or left, below 0).
static void place_name(s32 slot, s32 character, s32 half_letters) {
    s32 first, letters = name_letters(character, &first);
    s32 spaces = (half_letters < 0 ? -half_letters : half_letters) * SPACES_A_LETTER / 2;
    u8* to = placed[slot];
    s32 i;

    if (spaces == 0 || letters + spaces >= PLACED_SIZE) {
        return;
    }
    for (i = 0; half_letters > 0 && i < spaces; i++) {
        *to++ = ' ';
    }
    for (i = 0; i < letters; i++) {
        *to++ = OWN_NAME(character)[first + i];
    }
    for (i = 0; half_letters < 0 && i < spaces; i++) {
        *to++ = ' ';
    }
    *to = 0;
    NAMES[character] = placed[slot];
}

// Two names side by side: the shorter moved away from the longer by what the two have over MP2's own two.
static void place_pair(s32 slot, s32 left, s32 right) {
    s32 first, left_letters, right_letters, over;

    if (!is_character(left) || !is_character(right) || left == right) {
        return;
    }
    left_letters = name_letters(left, &first);
    right_letters = name_letters(right, &first);
    over = left_letters + right_letters - 2 * NAME_LETTERS;
    if (over <= 0) {
        return;
    }
    if (left_letters < right_letters) {
        place_name(slot, left, -over);
    }
    else {
        place_name(slot, right, over);
    }
}

// Four names stand at the picture's sides, far from each other: a longer one is moved in, its outer end where MP2's are.
static void place_at_side(s32 slot, s32 character, s32 in) {
    s32 first, over;

    if (!is_character(character)) {
        return;
    }
    over = name_letters(character, &first) - NAME_LETTERS;
    if (over > 0) {
        place_name(slot, character, over * in);
    }
}

// Before the banner's letters are made, from NAMES, as it is first drawn. Each other message has the names centred again.
static void place_names(Message* message) {
    s16* names = message->numbers;
    s32 i;

    for (i = 0; i < CHARACTERS; i++) {
        NAMES[i] = OWN_NAME(i);
    }
    switch (message->type) {
        case 0x11:
            place_pair(0, names[2], names[3]);
            break;
        case 0x15:
            place_pair(0, names[1], names[2]);
            break;
        case 0x16:
            for (i = 0; i < 4; i++) {
                place_at_side(i, names[i], i % 2 == 0 ? 1 : -1);
            }
            break;
    }
}

// Makes a message; -1 where all 8 are in use. MP2's own but for place_names.
RECOMP_PATCH s32 func_800691FC_69DFC(s32 type, ...) {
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
    message->unk_70 = 0;
    message->unk_03 = 0xFF;
    message->length = 60;
    for (i = 3; i >= 0; i--) {
        message->numbers[i] = 0;
    }
    message->unk_14 = 0.0f;
    message->unk_10 = 0.0f;
    for (i = 0; i < 16; i++) {
        message->groups[i] = -1;
        message->anims[i] = -1;
    }

    __builtin_va_start(args, type);
    switch ((s16)type) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x10:
        case 0x12:
        case 0x14:
        case 0x17:
        case 0x18:
            message->length = 45;
            break;
        case 0xE:
            message->x = 160.0f;
            message->y = 200.0f;
            break;
        case 0x6:
        case 0x7:
            message->numbers[3] = __builtin_va_arg(args, s32);
            break;
        case 0x8:
        case 0x9:
            message->text = __builtin_va_arg(args, u8*);
            message->x = __builtin_va_arg(args, s32);
            message->y = __builtin_va_arg(args, s32);
            message->scale_x = __builtin_va_arg(args, f64);
            message->scale_y = __builtin_va_arg(args, f64);
            message->style = __builtin_va_arg(args, s32);
            break;
        case 0xA:
            TIMER = index;
            message->numbers[0] = __builtin_va_arg(args, s32);
            message->x = 160.0f; // not the x and y it is given
            message->y = 28.0f;
            break;
        case 0x16:
            message->numbers[0] = __builtin_va_arg(args, s32);
            // fallthrough
        case 0x15:
            message->numbers[1] = __builtin_va_arg(args, s32);
            // fallthrough
        case 0x11:
            message->numbers[2] = __builtin_va_arg(args, s32);
            message->numbers[3] = __builtin_va_arg(args, s32);
            break;
    }
    __builtin_va_end(args);
    place_names(message);
    LAST_LENGTH = 90;
    return index;
}
