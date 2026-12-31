// The Board view's marks' kinds: MP3's own (places in its D_801007A0), then a guest board's.
#ifndef COMBINED_MAP_MARKS_H
#define COMBINED_MAP_MARKS_H

#define MAP_MARK_GLOW 0    // no mark: the glow over a Star's (MP3's 0 is no picture)
#define MAP_MARK_KOOPA 8   // a bank; on an MP1 board its Koopa
#define MAP_MARK_TOAD 9    // an item shop
#define MAP_MARK_BOO 0xA
#define MAP_MARK_STAR 0xB
#define MAP_MARK_GATE 0xC
#define MAP_MARK_BOWSER 0xD // a guest's only, from here on
#define MAP_MARK_BL_BANK 0xE // Bowser Land's banks and shop of Baby Bowser's
#define MAP_MARK_BL_SHOP 0xF
#define MAP_MARK_KINDS 0x10

// The kind a mark is drawn as now, and a guest board's own picture of it (NULL: MP3's).
s32 combined_map_mark_kind(s32 kind);
void* combined_map_mark_file(s32 kind);

#endif
