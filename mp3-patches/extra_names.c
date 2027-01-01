// What the extra characters (src/extra_characters.cpp) are called and sound like where MP3 doesn't read it from its files
// (src/select_extras.cpp): hooks.toml's hooks where it takes a name from main's memory, and the sound effects that
// MP3's patches/frame_facts.c starts.

#include "patches.h"

void combined_sign_names(char (*names)[16], s32 type);
s32 combined_wide_text(const char* text, char* named);
s32 combined_extra_voice(s32 id, s32* pitch);

__asm__(".globl combined_new_characters\n combined_new_characters = 0x8F001038\n");
__asm__(".globl combined_extras\n combined_extras = 0x8F00103C\n");
__asm__(".globl combined_extra_portrait\n combined_extra_portrait = 0x8F001040\n");
__asm__(".globl combined_extra_name\n combined_extra_name = 0x8F001044\n");
__asm__(".globl combined_extra_step\n combined_extra_step = 0x8F001048\n");
__asm__(".globl combined_extra_pick\n combined_extra_pick = 0x8F00104C\n");
__asm__(".globl combined_extra_voice\n combined_extra_voice = 0x8F001050\n");
__asm__(".globl combined_extras_play\n combined_extras_play = 0x8F001054\n");
__asm__(".globl combined_board_outfit\n combined_board_outfit = 0x8F001058\n");
__asm__(".globl combined_select_label\n combined_select_label = 0x8F00105C\n");
__asm__(".globl combined_sign_names\n combined_sign_names = 0x8F001060\n");
__asm__(".globl combined_wide_text\n combined_wide_text = 0x8F001064\n");

static char wide_line[64];
static char sign_names[8][16]; // the extra characters' names for the game's signs, by the character each one plays as

// As the game makes a sign of a type, "LUIGI WON!" as well: the names it can have on it.
void signs_name(s32 type) {
    combined_sign_names(sign_names, type);
}

// Where the game reads a text of its own in wide letters: the text, with an extra character's name where it begins with
// the name of the one they play as ("LUIGI LOST!" after Game Guy's games).
const char* wide_text(const char* text) {
    return combined_wide_text(text, wide_line) ? wide_line : text;
}

// An extra character speaks with its own voice and not with that of the one it plays as.
s32 voice_for(s32 id, s32* pitch) {
    return combined_extra_voice(id, pitch);
}
