// The combined program's: MP3's object manager's process slots (src/objmain.c), each slot found by its process rather
// than by the number the process keeps of it.
//
// omAddPrcObj puts a process in a slot of a table (42 on a board) and writes the slot's number into the process
// (Process's dtor_idx, at +0x22). When the process ends, omDestroyPrcObj frees the slot at that number and pushes it on
// the table's free list, and omDestroyObjMan, as the board leaves for a minigame, kills the process of every slot still
// in use. In a long Woody Woods party something writes 0x0640 into a live board process's dtor_idx (seen on its event
// process and on the shared board's rotation process). As MP3 has it, that process then frees "slot 0x640", 19 KB past
// the table: it writes into board data, its own slot stays in use with nothing behind it, and the free list's head is
// 0x640, so the next process gets slot 0x640 too, and omDestroyObjMan at the next wipe would kill the freed process
// its slot still names. The game crashes in its "Process" thread (issue #154): with 0x640 written on purpose into a
// short-lived Woody Woods process, about a second after that process ends.
//
// So here a process's slot is the one that holds it: its dtor_idx when that slot does, else the table searched for it
// (and dtor_idx set right again), else none, and a process with no slot frees nothing. A free list whose head isn't a
// free slot of the table is made again from the free slots. The functions are lib/marioparty3's, as they are but for
// that.
//
// A wrong number is still a fault elsewhere, so each one is a line on stderr (combined_slot_wrong): the process, the
// number it had and the slot found for it.

#include "patches.h"
#include "game/process.h"

typedef struct unkProcessStruct {
    u16 stat; // 1 free, 4 (and flags) in use
    s16 unk2; // a free slot's next on the free list
    Process* processInstance;
    void (*destructor)();
} unkProcessStruct;

extern s16 D_800A1774_main; // the table's size
extern s16 D_800A1776_main; // slots in use
extern s16 D_800A1778_main; // the free list's head
extern unkProcessStruct* D_800A177C_main;

void omDestroyPrcObj(void);

// The native (src/boards.cpp): a line on stderr that a process's dtor_idx was wrong, with the process, the number it
// had and the slot that holds it (-1 none). A wrong number is a write into the process from elsewhere, so each is a line.
void combined_slot_wrong(Process* process, s32 had, s32 slot);
__asm__(".globl combined_slot_wrong\n combined_slot_wrong = 0x8F000F94\n");

// The slot holding process, or NULL when none does.
static unkProcessStruct* slot_of(Process* process) {
    s32 i = process->dtor_idx;
    unkProcessStruct* slot;

    if (i >= 0 && i < D_800A1774_main) {
        slot = &D_800A177C_main[i];
        if (slot->stat != 1 && slot->processInstance == process) {
            return slot;
        }
    }
    for (i = 0; i < D_800A1774_main; i++) {
        slot = &D_800A177C_main[i];
        if (slot->stat != 1 && slot->processInstance == process) {
            combined_slot_wrong(process, process->dtor_idx, i);
            process->dtor_idx = i;
            return slot;
        }
    }
    // A process omAddPrcObj didn't make has 0 (HuPrcCreate), and no slot: only a number past the table is wrong.
    if (process->dtor_idx < 0 || process->dtor_idx >= D_800A1774_main) {
        combined_slot_wrong(process, process->dtor_idx, -1);
    }
    return NULL;
}

// The free list's head, made again from the table's free slots when it isn't one of them; -1 when none is free.
static s16 free_head(void) {
    s32 i;
    s16 next = D_800A1774_main;

    if (D_800A1778_main >= 0 && D_800A1778_main < D_800A1774_main && D_800A177C_main[D_800A1778_main].stat == 1) {
        return D_800A1778_main;
    }
    for (i = D_800A1774_main - 1; i >= 0; i--) {
        if (D_800A177C_main[i].stat == 1) {
            D_800A177C_main[i].unk2 = next;
            next = i;
        }
    }
    D_800A1778_main = next;
    return next < D_800A1774_main ? next : -1;
}

// omAddPrcObj's and func_80047F50_main's slot: the free list's head, taken off it.
static unkProcessStruct* take_slot(s16* index) {
    unkProcessStruct* slot;

    if (D_800A1776_main == D_800A1774_main || (*index = free_head()) < 0) {
        return NULL;
    }
    slot = &D_800A177C_main[*index];
    slot->stat = 4;
    D_800A1778_main = slot->unk2;
    return slot;
}

RECOMP_PATCH Process* omAddPrcObj(process_func func, u16 priority, s32 stackSize, s32 extDataSize) {
    s16 prevIdx;
    Process* newPrc;
    unkProcessStruct* temp_s0;

    // @recomp A slot of the table (take_slot).
    temp_s0 = take_slot(&prevIdx);
    if (temp_s0 == NULL) {
        return NULL;
    }

    newPrc = HuPrcCreate(func, priority, stackSize, extDataSize);

    temp_s0->processInstance = newPrc;
    newPrc->dtor_idx = prevIdx;
    HuPrcDtor(temp_s0->processInstance, omDestroyPrcObj);

    temp_s0->destructor = NULL;
    ++D_800A1776_main;

    return temp_s0->processInstance;
}

RECOMP_PATCH Process* func_80047F50_main(process_func func, s32 priority, s32 stack_size, s32 extra_data_size,
                                         Process* parent) {
    unkProcessStruct* prcInfo;
    Process* process;
    s16 prevIdx;

    // @recomp A slot of the table (take_slot).
    prcInfo = take_slot(&prevIdx);
    if (prcInfo == NULL) {
        return NULL;
    }
    process = HuPrcCreateChild(func, priority, stack_size, extra_data_size, parent);
    prcInfo->processInstance = process;
    process->dtor_idx = prevIdx;
    HuPrcDtor(prcInfo->processInstance, omDestroyPrcObj);
    prcInfo->destructor = NULL;
    D_800A1776_main++;
    return prcInfo->processInstance;
}

RECOMP_PATCH void omDestroyPrcObj(void) {
    Process* currPrc;
    unkProcessStruct* temp_s0;

    currPrc = HuPrcCurrentGet();
    // @recomp The slot holding the process (slot_of): none frees nothing.
    temp_s0 = slot_of(currPrc);
    if (temp_s0 == NULL) {
        return;
    }
    if (temp_s0->destructor != NULL) {
        temp_s0->destructor();
    }
    temp_s0->stat = 1;
    temp_s0->unk2 = D_800A1778_main;
    D_800A1778_main = temp_s0 - D_800A177C_main;
    --D_800A1776_main;
}

RECOMP_PATCH void omPrcSetDestructor(s32 arg0, void* arg1) {
    // @recomp The slot holding the process (slot_of).
    unkProcessStruct* unk = slot_of(HuPrcCurrentGet());
    if (unk != NULL) {
        unk->destructor = arg1;
    }
}
