// The combined program's: MP2's message read, which every window and text of MP2's reads its messages by, so a name
// of an MP2 character played by one of MP3's own (Waluigi, Daisy: src/combined.cpp lets each play a slot of an MP2
// character no other player has) is that player's name. tools/build.sh adds this file to MP2's patches for the
// combined program only.
//
// func_80068CD4_698D4 is MP2's (lib/marioparty2 asm/nonmatchings/692F0), as it is but for that: a message by its ID,
// read from the message bank in ROM (func_80068C48_69848 finds it) into a buffer of HuMemMemoryAllocPerm's, which its
// caller frees. Each message is MP2's text, 0x0B first and 0x00 last. The native writes the name's message, in that
// form, into a buffer of the patch's and says its size, 0 for a message it leaves as it is.

#include "patches.h"

void* HuMemMemoryAllocPerm(u32 size);
s32 dmaRead(u8* src, u8* dest, s32 size);

// Where a message is in ROM, past its length, and its size (func_80068C48_69848's).
typedef struct MessageInfo {
    u8* rom;
    u16 size;
} MessageInfo;
void func_80068C48_69848(s32 id, MessageInfo* info);

// The native (src/combined.cpp), at an address of its own past MP2's patches/syms.ld.
#define NAME_MAX 16
s32 combined_mp2_name(s32 id, u8* name);
__asm__(".globl combined_mp2_name\n combined_mp2_name = 0x8F000F00\n");

RECOMP_PATCH void* func_80068CD4_698D4(s32 id) {
    u8 name[NAME_MAX];
    MessageInfo info;
    u8* message;
    s32 size = combined_mp2_name(id, name);
    s32 i;

    if (size > 0 && size <= NAME_MAX) {
        message = HuMemMemoryAllocPerm(size);
        if (message != NULL) {
            for (i = 0; i < size; i++) {
                message[i] = name[i];
            }
        }
        return message;
    }
    func_80068C48_69848(id, &info);
    message = HuMemMemoryAllocPerm(info.size);
    if (message != NULL) {
        dmaRead(info.rom, message, info.size);
    }
    return message;
}
