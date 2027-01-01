// The party items' numbers, and what the other patches ask of them (mp3-patches/party_items.c).
#ifndef PARTY_ITEMS_H
#define PARTY_ITEMS_H

#include "patches.h"

// After the game's own, 0 to 18, its Item Bag's place in its tables, 19, and the Bowser Bomb, 20 (bowser_bomb.c).
// Party Options' rows (party_options.c), COMBINED_MP1_OPTIONS's names (src/boards.cpp) and tools/item_icons.py have the
// same order. A saved party holds these numbers: one keeps its item, and a new one goes at the end.
enum {
    ITEM_DASH_MUSHROOM = 40,
    ITEM_GOLD_FLOWER,
    ITEM_WARP_PIPE,
    ITEM_SUPER_WARP_BLOCK,
    ITEM_CUSTOM_DICE_BLOCK,
    PARTY_ITEMS_END,
};
#define PARTY_ITEMS_FIRST ITEM_DASH_MUSHROOM
#define PARTY_ITEMS (PARTY_ITEMS_END - PARTY_ITEMS_FIRST)

// An item's large picture as a file number, which boards.c's DataRead has party_item_file answer: no file of the game's.
#define PARTY_ITEM_FILES 0x13FF00
#define PARTY_ITEM_FILE(item) (PARTY_ITEM_FILES | (item))

static inline s32 is_party_item(s32 item) {
    return item >= PARTY_ITEMS_FIRST && item < PARTY_ITEMS_END;
}

// boards.c's: the ones this party can find, a bit each in their order.
s32 combined_party_items_on(void);
// boards.c's: an item changes the roll to come, so a block of MP1's over the player becomes a plain die.
void combined_die_plain(void);

void* party_item_file(s32 file);
void party_item_sprites_make(void);
void party_item_sprites_kill(void);
s32 party_item_sprite(s32 item);
const char* party_item_name(s32 item);
const char* party_item_text(s32 item); // in the item list
s32 party_item_found(s32 item);
s32 party_item_use(void);
s32 party_item_com(void);
s32 party_item_stand_in(s32 item);
s32 party_item_roll_waits(void);

#endif
