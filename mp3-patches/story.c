// The combined program's: MP3's Story Mode with Daisy and Waluigi to play. MP3 offers six characters there, since the
// other two are the story's rivals: Daisy holds Backtrack's Beauty Star Stamp and Waluigi waits on his island for the
// Mischief one. Here the character menu has all eight, and the story recasts itself around them as it already does for
// its six (the chapter whose rival you play, it gives to Luigi):
//
//   Playing Daisy    Luigi has Princess Peach's chapter, and Peach is the Beauty Stamp's rival on Backtrack.
//   Playing Waluigi  Luigi has Wario's chapter, and Wario is the Mischief Stamp's rival on Waluigi's Island.
//
// The scenes are MP3's own. A scene is an overlay (0x6B to 0x6F) and an event number, and each has a process for the
// hero and one for the rival, which load a model, its motions and its faces. Daisy has Peach's skeleton and Waluigi
// Wario's, so a part written for one is played by the other with only the files, the faces' part names, the voice and
// the name in the text changed. Three ways, as the scenes are written:
//   - Wario's and Peach's own chapters' openings choose their cast by the hero's number: they are told Wario (Peach)
//     plays, which gives the stamp to Luigi, and that character's files and voice are Waluigi's (Daisy's).
//   - The rivals' scenes load their rival by number: that process, and only it, gets the stand-in's files.
//   - The stamps' scenes ask "is the hero this one?" to put Luigi in: it is also yes for the two.
// Their hero has motions of the scene's own too, by lists of eight that have Mario's for the two: hero_lists.

#include "patches.h"
#include "game/process.h"

enum { MARIO, LUIGI, PEACH, YOSHI, WARIO, DK, WALUIGI, DAISY };

#define OMOVL (*(s32*)0x800CE200)
#define STORY_EVENT (*(u8*)0x800CE20A) // the story's event, which its scene plays: storycall's table
#define STORY_HERO (*(u8*)0x800D0309)
#define OVL_MSETUP 0x78
#define OVL_MSTORY1 0x6B
#define OVL_MSTORY2 0x6C
#define OVL_MSTORY3 0x6D
#define OVL_MSTORY4 0x6E
#define OVL_MSTORY5 0x6F
#define OVL_STAFF 0x7C

#define FILE_ID(dir, file) (((dir) << 16) | (file))
#define CHR_MODEL 0xA0       // a character's files: its model's number, the rest its motions and faces
#define DAISY_DIR 0x09       // her own files' directory; the motions are Peach's
#define DAISY_FILES 0xB0     // the table's length
#define CHR_DIRS ((s32*)0x800A0728)        // each character's directory, in an id's high half
#define DAISY_TABLE ((u16*)0x800A0748)     // Daisy's file for each number: directory, file
#define FACE_NAMES ((char**)0x800A063C)    // [part * 16 + character]: a face's part's name in the character's model
#define MODEL_AT(model) (*(u8**)0x800D03F8 + (model) * 0xC0)
#define ANIM_AT(anim) (*(u8**)0x800D1714 + (anim) * 12)
// The credits' fireworks in the shape of the hero's head (the staff overlay's func_80107508).
#define CREDITS_FIREWORKS ((process_func)0x80107508)
#define CREDITS_HERO (*(u16*)0x80111514)
#define FIREWORK_HEADS ((s32*)0x80110540) // [character]: the picture's file

extern u8 D_800D20B8_main[]; // [character * 3 + part]: the face's texture animation, 0xFF none
extern u8 D_800D5570_main[]; // and the one its file made

void RepeatVibrator(s16, s16, s16, s16);
s32 func_80007064_main(s32 fx);
s32 func_8004AC5C_main(s16 fx, s16 arg1);
void func_8004AAD0_main(s16 handle, s8 volume);
void func_80032FC0_main(s16 anim, s32 arg1, s32 arg2);
void func_80033910_main(void* form);
void func_80033970_main(void* form);
s16 func_800329B4_main(void* data);
void func_8005CF94_main(s16 window);
void func_80060848_main(void);
s32 func_8005B614_main(void* text);
void func_8001C258_main(s16, s32, s32);
void func_8001C814_main(s16, s16, s16);
s32 func_80106B30_mstory5(s32 character);
void func_8010AF44_mstory5(void);
void func_80110CB4_mstory3(void);
void func_801110B4_mstory3(void);
void func_80109EA4_mstory4(void);

// Who plays whose part in the scene now, or nobody: from's part is to's.
typedef struct StorySwap {
    s16 from;
    s16 to;
    s32 rival;           // only in the rival's process; else the whole scene
    process_func loader; // the rival's
    process_func start;
} StorySwap;

NETPLAY_STATE static Process* rival_process; // the rival's, while its scene has a stand-in
NETPLAY_STATE static s32 rival_model;        // the stand-in's model + 1, 0 none

static const StorySwap wario_chapter = { WARIO, WALUIGI, FALSE, NULL, NULL };
static const StorySwap peach_chapter = { PEACH, DAISY, FALSE, NULL, NULL };
static const StorySwap beauty_before = { DAISY, PEACH, TRUE, (process_func)0x8010AF44, func_8010AF44_mstory5 };
static const StorySwap beauty_after = { DAISY, PEACH, TRUE, (process_func)0x80110CB4, func_80110CB4_mstory3 };
static const StorySwap mischief_before = { WALUIGI, WARIO, TRUE, (process_func)0x801110B4, func_801110B4_mstory3 };
static const StorySwap mischief_after = { WALUIGI, WARIO, TRUE, (process_func)0x80109EA4, func_80109EA4_mstory4 };

static const StorySwap* story_swap(void) {
    s32 hero = STORY_HERO;
    s32 event = STORY_EVENT;
    const StorySwap* swap = NULL;

    switch (OMOVL) {
        case OVL_MSTORY2:
            if (event == 2 && hero == WALUIGI) {
                swap = &wario_chapter;
            } else if (event == 8 && hero == DAISY) {
                swap = &peach_chapter;
            }
            break;
        case OVL_MSTORY5:
            if (event == 11 && hero == DAISY) {
                swap = &beauty_before;
            }
            break;
        case OVL_MSTORY3:
            if (event == 12 && hero == DAISY) {
                swap = &beauty_after;
            } else if (event == 12 && hero == WALUIGI) {
                swap = &mischief_before;
            }
            break;
        case OVL_MSTORY4:
            if (event == 13 && hero == WALUIGI) {
                swap = &mischief_after;
            }
            break;
    }
    if (swap == NULL || !swap->rival) {
        rival_process = NULL;
        rival_model = 0;
    }
    return swap;
}

// The swap where the running process is in it.
static const StorySwap* story_swap_here(void) {
    const StorySwap* swap = story_swap();

    if (swap != NULL && swap->rival && (rival_process == NULL || HuPrcCurrentGet() != rival_process)) {
        return NULL;
    }
    return swap;
}

// A character's file by its number, as MP3's func_80017BB8_main.
static s32 character_file(s32 character, s32 number) {
    if (character != DAISY) {
        return CHR_DIRS[character] | number;
    }
    return ((DAISY_TABLE[number] & 0xFF00) << 8) | (DAISY_TABLE[number] & 0xFF);
}

// The file to load for one the scene asks for: the same number of the stand-in's when it is the part's own.
s32 combined_story_file(s32 file) {
    const StorySwap* swap = story_swap_here();
    s32 number;

    if (swap == NULL) {
        return file;
    }
    if (swap->from == DAISY) {
        if ((file >> 16) != DAISY_DIR) {
            return file; // the motions she has of Peach's
        }
        for (number = 0; number < DAISY_FILES; number++) {
            if (DAISY_TABLE[number] == ((DAISY_DIR << 8) | (file & 0xFFFF))) {
                return character_file(swap->to, number);
            }
        }
        return file;
    }
    number = file & 0xFFFF;
    if ((file & ~0xFFFF) != CHR_DIRS[swap->from] || (swap->to == DAISY && (number >= DAISY_FILES || DAISY_TABLE[number] == 0))) {
        return file;
    }
    return character_file(swap->to, number);
}

// boards.c's func_8000B108_main made a model of loaded where the scene asked for asked.
void combined_story_model(s32 asked, s32 loaded, s32 model) {
    if (asked != loaded && rival_process != NULL && loaded == character_file(story_swap()->to, CHR_MODEL)) {
        rival_model = model + 1;
    }
}

// The rival's process where it has a stand-in: MP3's, known by its process.
static void rival_start(void) {
    const StorySwap* swap = story_swap();

    rival_process = HuPrcCurrentGet();
    rival_model = 0;
    if (swap != NULL && swap->start != NULL) {
        swap->start();
    }
    while (1) {
        HuPrcVSleep();
    }
}

// The stamps' scenes and the ending take the hero's motions made for the scene (running to the stamp, holding the card)
// from lists by character in their overlays. MP3's last two places hold Mario's again, whose joints are not Daisy's or
// Waluigi's: her skirt swung off her legs, his feet stretched. They get Peach's and Luigi's, whose joints theirs are
// (Wario's skeleton is another: Waluigi came apart in his).
// The ending's list of the hero's name in gold has Mario's there too, though MP3 has both names drawn, next to the six.
#define STAMP_DIR 0x1D
#define NAME_MARIO FILE_ID(STAMP_DIR, 0x1F) // the eight names, in the characters' order
// The ending's line: where the name is (X) and where "is THE SUPERSTAR!" is after it, 3 past the name's last column.
#define NAME_PLACES ((s16(*)[2])0x801120F4) // [character]

static void hero_lists(void) {
    static const u32 mstory1[] = { 0x80114D10, 0x80114D30, 0x80114D50, 0x80114D70,   // event 3
                                   0x80115120, 0x80115140, 0x80115160, 0x80115180,   // 5
                                   0x80115530, 0x80115550, 0x80115570, 0x80115590 }; // 7
    static const u32 mstory4[] = { 0x80111CAC, 0x80111CCC, 0x80111CEC, 0x80111D0C,   // 13
                                   0x80111F34, 0x80111F54, 0x801120D4 };             // 14, the last the names
    static const u32 mstory5[] = { 0x8011496C, 0x8011498C, 0x801149AC, 0x801149CC, 0x801149EC, // 9
                                   0x80114D80, 0x80114DA0, 0x80114DC0, 0x80114DE0 };           // 11
    const u32* lists;
    s32 count;
    s32 i;

    switch (OMOVL) {
        case OVL_MSTORY1:
            lists = mstory1;
            count = ARRAY_COUNT(mstory1);
            break;
        case OVL_MSTORY4:
            lists = mstory4;
            count = ARRAY_COUNT(mstory4);
            break;
        case OVL_MSTORY5:
            lists = mstory5;
            count = ARRAY_COUNT(mstory5);
            break;
        default:
            return;
    }
    for (i = 0; i < count; i++) {
        s32* files = (s32*)lists[i];

        // As MP3 has them, or it is done already (or the scene is not in yet).
        if ((files[MARIO] >> 16) != STAMP_DIR || files[WALUIGI] != files[MARIO] || files[DAISY] != files[MARIO]) {
            continue;
        }
        if (files[MARIO] == NAME_MARIO) {
            files[WALUIGI] = NAME_MARIO + WALUIGI;
            files[DAISY] = NAME_MARIO + DAISY;
            NAME_PLACES[WALUIGI][1] = 105; // both had Mario's 98, over his last letter
            NAME_PLACES[DAISY][1] = 96;
        } else {
            files[WALUIGI] = files[LUIGI];
            files[DAISY] = files[PEACH];
        }
    }
}

// Waluigi's size is in his root's scale, which his own motions set again: Luigi's set 1, and the root as high as Luigi's
// legs are long. So the root's place and scale in one of Luigi's of hero_lists are made his, in the file (an MTNX) as
// read: a sixth smaller he shrank while it played. As src/combined.cpp's scale_root does for the guests' motions. No
// other track of these six shares a value with the root's.
#define WALUIGI_SCALE 1.201f // his model's root's (8 0x00's)

static void waluigi_size(s32 file, u8* data) {
    static const u8 luigis[] = { 0x48, 0x4B, 0x4C, 0x4D, 0x4E, 0x7E };
    u32* track_at = (u32*)(data + 0x18);
    f32* values;
    s32 i;
    s32 k;

    if (OMOVL < OVL_MSTORY1 || OMOVL > OVL_MSTORY5 || STORY_HERO != WALUIGI || (file >> 16) != STAMP_DIR ||
        data == NULL || *(u32*)data != 0x4D544E58) { // "MTNX"
        return;
    }
    for (i = 0; i < ARRAY_COUNT(luigis) && luigis[i] != (file & 0xFFFF); i++) {}
    if (i == ARRAY_COUNT(luigis)) {
        return;
    }
    values = (f32*)(data + *(u32*)(data + 0x14));
    for (i = 0; i < *(u16*)(data + 8); i++) {
        u8* track = data + track_at[i];
        u16 kind = *(u16*)track; // X, Y, Z of a place 0x1745-0x1747, of a scale 0x1B45-0x1B47
        s32 count = *(u16*)(track + 14);

        if (track[9] != 0 || !((kind >= 0x1745 && kind <= 0x1747) || (kind >= 0x1B45 && kind <= 0x1B47))) {
            continue;
        }
        if (track[2] == 0x23 && count > 1) {
            count *= 3; // a Hermite key: its value and two slopes
        }
        for (k = 0; k < count; k++) {
            values[*(u16*)(track + 12) + k] *= WALUIGI_SCALE;
        }
    }
}

// object_slots.c's omAddPrcObj asks what to run for a process: the rival's loader is started by rival_start.
process_func combined_story_process(process_func func, s32* stack_size) {
    const StorySwap* swap;

    if (OMOVL == OVL_STAFF && func == CREDITS_FIREWORKS && CREDITS_HERO >= 6 && CREDITS_HERO < 8) {
        // The credits have a head for all eight, but take the first for a hero past the sixth.
        FIREWORK_HEADS[0] = FIREWORK_HEADS[CREDITS_HERO];
        return func;
    }
    hero_lists();
    if (OMOVL < OVL_MSTORY1 || OMOVL > OVL_MSTORY5 || (swap = story_swap()) == NULL || swap->loader != func ||
        func == NULL) {
        return func;
    }
    if (swap == &mischief_before) {
        // This scene names Waluigi's face's part itself, in a string of its overlay's.
        static const char wario_face[] = "c004l_0_DEF";
        char* name = (char*)0x8011588C;
        s32 i;

        for (i = 0; i < (s32)sizeof(wario_face); i++) {
            name[i] = wario_face[i];
        }
    }
    *stack_size = 0x1000;
    return rival_start;
}

RECOMP_PATCH s32 func_80017BB8_main(s16 character, s16 number) {
    const StorySwap* swap = story_swap_here();

    return character_file(swap != NULL && swap->from == character ? swap->to : character, number);
}

RECOMP_PATCH s16 func_8000B13C_main(s32 file) {
    void* data = DataRead(combined_story_file(file));

    waluigi_size(file, data);
    return Hu3DModelCreate(data, 0x1D);
}

// A face's textures are kept by character and found by the part's name, so the stand-in's model's go by its number.
static s32 face_character(s32 model, s32 character) {
    const StorySwap* swap = story_swap();

    return swap != NULL && swap->rival && swap->from == character && rival_model == model + 1 ? swap->to : character;
}

RECOMP_PATCH s16 func_80017790_main(s16 model, s32 part, s16 character, s32 file) {
    s32 chr = face_character(model, character);
    s32 slot = chr * 3 + part;
    char* name = FACE_NAMES[part * 16 + chr];
    HmfData* form;
    void* data;
    s16 anim;
    s16 ret;

    if (D_800D20B8_main[slot] != 0xFF) {
        func_80033354_main(D_800D20B8_main[slot]);
        func_80033354_main(D_800D5570_main[slot]);
    }
    data = DataRead(file);
    form = *(HmfData**)(MODEL_AT(model) + 0x64);
    anim = HmfAnimCreate(form, data, 0, name);
    D_800D5570_main[slot] = anim;
    func_80032FC0_main(anim, 1, 1);
    DataClose(data);
    ret = *(s16*)ANIM_AT(anim);
    D_800D20B8_main[slot] = func_80032694_main(form, anim, 0, name);
    func_8001C448_main(model);
    return ret;
}

RECOMP_PATCH void func_80017954_main(s16 model, s16 part, s16 character, s16 image) {
    s32 slot = face_character(model, character) * 3 + part;
    void* form = *(void**)(MODEL_AT(model) + 0x64);
    u8* anim;

    if (D_800D20B8_main[slot] == 0xFF) {
        return;
    }
    if (image == -1) {
        func_80033910_main(form);
        return;
    }
    func_80033970_main(form);
    anim = ANIM_AT(D_800D20B8_main[slot]);
    *(s16*)anim = image;
    *(s16*)(anim + 4) = 0;
    anim[0xA] = 0;
    *(s16*)(anim + 6) = 0;
    *(s16*)(anim + 2) = 0;
}

// A character's voice.
RECOMP_PATCH s16 CharFXPlay(s16 fx, u8 character) {
    const StorySwap* swap = story_swap_here();

    if (swap != NULL && swap->from == character) {
        character = swap->to;
    }
    if (*(u16*)0x800A1902 == 0 || fx == 0) {
        return 0;
    }
    return func_80007064_main(fx + character + 1);
}

// The openings' two sounds that are the hero's number past the first character's.
RECOMP_PATCH s16 func_8004AC98_main(s16 fx, s16 arg1) {
    const StorySwap* swap = story_swap_here();

    if (swap != NULL && !swap->rival && (fx == 0x2AC + swap->from || fx == 0x275 + swap->from)) {
        fx += swap->to - swap->from;
    }
    if (*(u16*)0x800A1902 == 0 || fx == 0) {
        return 0;
    }
    return func_8004AC5C_main(fx, arg1);
}

// The scenes' other voices: a process plays each actor's as its motion starts over, the rival's by its number.
typedef struct SceneVoice {
    omObjData* actor;
    s32 unk4;
    s32 unk8;
    s32 state;
    s32 fx;
    s32 handle;
} SceneVoice;

typedef struct SceneVoiceShort {
    omObjData* actor;
    s32 unk4;
    s32 unk8;
    s32 state;
    s32 fx;
} SceneVoiceShort;

static s32 rival_character(s32 character) {
    const StorySwap* swap = story_swap();

    return swap != NULL && swap->rival && swap->from == character ? swap->to : character;
}

static u8* actor_model(omObjData* actor) {
    return MODEL_AT((*(s16**)((u8*)actor + 0x40))[1]);
}

static s32 voice_due(omObjData* actor, s32 state) {
    return state == 1 && *(f32*)(actor_model(actor) + 0x40) == 0.0f;
}

RECOMP_PATCH void func_8010D77C_mstory3(void) {
    SceneVoiceShort* voices = (SceneVoiceShort*)0x80115CB0;

    while (1) {
        if (voice_due(voices[0].actor, voices[0].state)) {
            CharFXPlay(voices[0].fx, *(u8*)0x80115DB1);
        }
        if (voice_due(voices[2].actor, voices[2].state)) {
            s16 handle = CharFXPlay(voices[2].fx, rival_character(WALUIGI));
            f32 depth = *(f32*)(actor_model(voices[2].actor) + 0x24);

            func_8004AAD0_main(handle, depth <= 0.0f ? (s8)(s32)(depth / 15.0f + 127.0f) : 0x7F);
        }
        if (voice_due(voices[1].actor, voices[1].state)) {
            CharFXPlay(voices[1].fx, rival_character(DAISY));
        }
        HuPrcVSleep();
    }
}

// Whose voice an actor of Backtrack's scene has, -1 none.
static s32 backtrack_voice(s32 slot) {
    switch (slot) {
        case 0:
            return STORY_HERO;
        case 2:
            return func_80106B30_mstory5(MARIO) ? LUIGI : MARIO;
        case 3:
            return rival_character(DAISY);
    }
    return -1;
}

RECOMP_PATCH void func_8010F14C_mstory5(s32 slot, s32 fx) {
    SceneVoice* voice = &((SceneVoice*)0x801151F0)[slot];
    s32 character;

    if (voice->state != 0) {
        return;
    }
    voice->state = 1;
    voice->fx = fx;
    character = backtrack_voice(slot);
    if (character >= 0) {
        voice->handle = CharFXPlay(fx, character);
    }
}

RECOMP_PATCH void func_8010F2BC_mstory5(void) {
    SceneVoice* voices = (SceneVoice*)0x801151F0;
    s32 character;
    s32 i;

    while (1) {
        for (i = 0; i < 9; i++) {
            if (voices[i].state == 1 && voice_due(voices[i].actor, 1) && (character = backtrack_voice(i)) >= 0) {
                voices[i].handle = CharFXPlay(voices[i].fx, character);
            }
        }
        HuPrcVSleep();
    }
}

static s32 island_voice(s32 slot) {
    return slot == 0 ? STORY_HERO : slot == 2 ? rival_character(WALUIGI) : -1;
}

RECOMP_PATCH void func_8010ABD0_mstory4(s32 slot, s32 fx) {
    SceneVoice* voice = &((SceneVoice*)0x801121C0)[slot];
    s32 character;

    if (voice->state != 0) {
        return;
    }
    voice->state = 1;
    voice->fx = fx;
    character = island_voice(slot);
    if (character >= 0) {
        voice->handle = CharFXPlay(fx, character);
    }
}

RECOMP_PATCH void func_8010ACF4_mstory4(void) {
    SceneVoice* voices = (SceneVoice*)0x801121C0;
    s32 character;
    s32 i;

    while (1) {
        for (i = 0; i < 5; i++) {
            if (voices[i].state == 1 && voice_due(voices[i].actor, 1) && (character = island_voice(i)) >= 0) {
                voices[i].handle = CharFXPlay(voices[i].fx, character);
            }
        }
        HuPrcVSleep();
    }
}

// The stamps' scenes' "is the hero this one?", which puts Luigi in the chapter's place for the hero it names.
RECOMP_PATCH s32 func_80106AFC_mstory1(s32 character) {
    return character == STORY_HERO || (character == WARIO && STORY_HERO == WALUIGI) ? -1 : 0;
}

RECOMP_PATCH s32 func_80106B30_mstory5(s32 character) {
    return character == STORY_HERO || (character == PEACH && STORY_HERO == DAISY) ? -1 : 0;
}

// Wario's and Peach's chapters' openings: the hero's number and the stamp's holder's, which the scene reads all its
// cast by, then its processes.
void func_80105FBC_mstory2(void);
u16 func_8000B108_main(s32 file, s32 flags);

// Its cast's five processes, and a frame later the three that play it.
static void opening_start(const u32* processes, s16* scene) {
    s32 i;

    func_80105FBC_mstory2();
    *scene = func_8000B108_main(9, 0x2B9);
    for (i = 0; i < 8; i++) {
        if (i == 5) {
            HuPrcVSleep();
        }
        omAddPrcObj((process_func)processes[i], 0x1001, 0x1000, 0);
    }
    func_8001C258_main(*scene, 4, 4);
}

RECOMP_PATCH void func_8010876C_mstory2(void) {
    static const u32 processes[8] = { 0x80109D04, 0x8010AC1C, 0x8010B7B8, 0x8010C038,
                                      0x8010C398, 0x80108A3C, 0x8010C1E4, 0x801088A4 };
    s16* scene = (s16*)0x8011C75A;
    char** faces = (char**)0x8011BA40;
    s32 hero = STORY_HERO;

    if (hero == WALUIGI) {
        hero = WARIO;
        faces[WARIO] = faces[WALUIGI];
    }
    *(s16*)0x8011C75C = hero;
    *(s16*)0x8011C75E = hero == WARIO ? LUIGI : WARIO;
    opening_start(processes, scene);
}

RECOMP_PATCH void func_80116A3C_mstory2(void) {
    static const u32 processes[8] = { 0x8011831C, 0x80119234, 0x80119D20, 0x8011A5A0,
                                      0x8011A960, 0x80116D0C, 0x8011A74C, 0x80116B74 };
    s16* scene = (s16*)0x8011C9FA;
    char** faces = (char**)0x8011BDA0;
    s32 hero = STORY_HERO;

    if (hero == DAISY) {
        hero = PEACH;
        faces[PEACH] = faces[DAISY];
    }
    *(s16*)0x8011C9FC = hero;
    *(s16*)0x8011C9FE = hero == PEACH ? LUIGI : PEACH;
    opening_start(processes, scene);
}

// The scenes' lines that name a character who isn't the one there now. MP3's text: 0x5C an apostrophe, 0x82 a comma,
// 0x85 a full stop, 0xC2 an exclamation mark, [ a quotation mark, 0x03 or 0x05 then 0x0F to 0x16 0x19 a colour, 0x19
// 0xFF a wait for A.
typedef struct StoryLine {
    s16 hero;
    u16 id;
    const char* text;
} StoryLine;

#define TEXT static const char __attribute__((aligned(8)))
#define WAIT_A "\x19\xFF"

TEXT beauty_boast[] = "\x0B" "[When it comes to beauty\x82 there\\s\n"
                      "no denying \x03\x0F" "Peach\x16\x19 is fairest of all\xC2\n"
                      "There\\s no need to battle\x82[ she says\x85" WAIT_A;
TEXT beauty_luck[] = "\x0B" "\x85\x85\x85" "Good luck\x82 Peach\x85" WAIT_A;
TEXT love_stamp[] = "\x0B" "I see you\\ve won out again\x82 Daisy\x85\n"
                    "Then I shall give you the \x05\x0F" "Love Star\x16\x19\n"
                    "\x05\x0F" "Stamp\x16\x19\x85" WAIT_A;
TEXT mischief_name[] = "\x0B" "My name is \x03\x0F" "Wario\x16\x19\xC2\n"
                       "If you want the Mischief Star back\x82\n"
                       "you must name me the Superstar\xC2" WAIT_A;
TEXT mischief_boast[] = "\x0B" "Wah\x82 heh\x82 heh\x82 heh\xC2\n"
                        "Wario is number one\xC2" WAIT_A;
TEXT wit_stamp[] = "\x0B" "You have done well\x82 Waluigi\x85\n"
                   "Allow me to give you the\n"
                   "\x05\x0F" "Wit Star Stamp\x16\x19\x85" WAIT_A;
TEXT wit_after[] = "\x0B" "Don\\t let it go to your head\x82 Waluigi\x85\n"
                   "You don\\t have such luxuries\x85" WAIT_A;

static const StoryLine story_lines[] = {
    { DAISY, 0x5A4E, beauty_boast },    { DAISY, 0x5A54, beauty_luck },     { DAISY, 0x5B48, beauty_luck },
    { DAISY, 0x5B2A, love_stamp },      { WALUIGI, 0x5A66, mischief_name }, { WALUIGI, 0x5A6C, mischief_boast },
    { WALUIGI, 0x5B00, wit_stamp },     { WALUIGI, 0x5B07, wit_after },
};

u32 combined_story_result_text(s16 window, u32 id); // story_results.c

static u32 story_line(s16 window, u32 id) {
    s32 i;

    if (id > 0x80000000) {
        return id;
    }
    id = combined_story_result_text(window, id);
    if (OMOVL < OVL_MSTORY1 || OMOVL > OVL_MSTORY5) {
        return id;
    }
    for (i = 0; i < ARRAY_COUNT(story_lines); i++) {
        if (story_lines[i].id == id && story_lines[i].hero == STORY_HERO) {
            return (u32)story_lines[i].text;
        }
    }
    return id;
}

// A window's text, by its number or as a string: lib/marioparty3's, but for the line (story_line).
RECOMP_PATCH void func_8005B43C_main(s16 window, s32 text, s32 x, s32 y) {
    u8* w = *(u8**)0x800CC69C + window * sizeof(TextWindow);
    u32 line = story_line(window, text);

    if (*(void**)(w + 0xD0) != NULL && w[0xD4] != 0) {
        func_800365E8_main(*(void**)(w + 0xD0));
    }
    if (w[0x20] == 2) {
        func_8005CF94_main(window);
    }
    *(s16*)(w + 0x5C) = 1;
    if (line > 0x80000000) {
        w[0xD4] = 0;
        *(u32*)(w + 0xCC) = line;
    } else {
        w[0xD4] = 1;
        *(void**)(w + 0xD0) = func_800364DC_main((void*)line);
        *(void**)(w + 0xCC) = *(void**)(w + 0xD0);
    }
    if ((s16)x >= 0) {
        *(s16*)(w + 0x54) = x;
    } else if ((s16)x == -2) {
        s16 width;

        if (*(u32*)(w + 0x38) & 0x40000) {
            func_80060848_main();
        }
        width = func_8005B614_main(*(void**)(w + 0xCC));
        *(u8*)0x800CD2A4 = 0;
        *(s16*)(w + 0x54) = (*(s16*)(w + 0x40) - width) / 2;
        *(u32*)(w + 0x38) |= 0x800;
    }
    if ((s16)y >= 0) {
        *(s16*)(w + 0x56) = y;
    } else if ((s16)y == -2) {
        *(s16*)(w + 0x56) = (*(s16*)(w + 0x42) - 0xC) / 2;
        *(u32*)(w + 0x38) |= 0x1000;
    }
    w[0x20] = 1;
    w[0x30] = 0;
}

// Each chapter's players (func_80108F74_msetup): you, its rival, and on its four player boards two or three others.
u32 func_801061E0_msetup(void); // the setup's random number
#define CHAPTER_BOARD ((u8*)0x80119478)
#define CHAPTER_DUEL ((u8*)0x80119488)
#define CHAPTER_RIVAL ((u8*)0x80119498)
#define PLAYER_CONTROLLERS ((u8*)0x8011AA30) // each player's
#define CHAPTER_MISCHIEF 0xB                 // from here a party's second player is the rival

typedef struct StoryPlayer {
    u8 unk0;
    u8 difficulty;
    u8 controller;
    u8 character;
    u8 computer;
    u8 unk5[5];
    s16 unkA;
    u8 unkC[2];
    u8 group;
    u8 unkF[0x29];
} StoryPlayer; // 0x38

#define PLAYERS ((StoryPlayer*)0x800D1108)

static void story_computer(s32 player, s32 character, s32 group) {
    StoryPlayer* p = &PLAYERS[player];

    p->character = character;
    p->group = group;
    p->controller = PLAYER_CONTROLLERS[player];
    p->difficulty = *(u8*)0x800D030A;
    p->computer = 1;
    p->unkA = 0;
}

static s32 chapter_rival(s32 chapter, s32 hero) {
    s32 rival = CHAPTER_RIVAL[chapter];

    if (hero == rival) {
        // The two rivals the story is about have someone else than Luigi, who has a chapter already.
        return hero == DAISY ? PEACH : hero == WALUIGI ? WARIO : LUIGI;
    }
    if ((hero == DAISY && rival == PEACH) || (hero == WALUIGI && rival == WARIO)) {
        return LUIGI;
    }
    return rival;
}

RECOMP_PATCH void func_80108F74_msetup(void) {
    s32 chapter = *(u8*)0x800D0308;
    s32 hero = STORY_HERO;
    s32 rival = chapter_rival(chapter, hero);
    s32 duel = CHAPTER_DUEL[chapter];
    s32 group = duel == 1 ? 5 : 0;
    s32 player = 1;
    u8 others[4];
    s32 count = 0;
    s32 i;

    *(u8*)0x800CD059 = CHAPTER_BOARD[chapter];
    *(u8*)0x800CD05C = 0;
    *(u8*)0x800CD05A = duel == 1 ? 0x14 : 0xF;

    PLAYERS[0].character = hero;
    PLAYERS[0].group = group;
    PLAYERS[0].controller = *(u8*)0x8011A949;
    PLAYERS[0].difficulty = 1;
    PLAYERS[0].computer = 0;
    PLAYERS[0].unkA = 0;
    if (duel == 1) {
        story_computer(1, rival, group);
        return;
    }
    for (i = 0; count < 4; i++) {
        if (i != hero && i != rival) {
            others[count++] = i;
        }
    }
    for (i = 0; i < 0x60; i++) {
        u32 random = func_801061E0_msetup();
        s32 a = random & 3;
        s32 b = (random >> 2) & 3;
        u8 other = others[a];

        others[a] = others[b];
        others[b] = other;
    }
    if (chapter >= CHAPTER_MISCHIEF) {
        story_computer(player++, rival, group);
    }
    for (i = 0; player < 4; i++, player++) {
        story_computer(player, others[i], group);
    }
}

// The story's setup (func_80118D48_msetup): a character, a difficulty, saves or not, each on a menu a Lakitu carries.
// The difficulty's and the save's are MP3's (func_80117A3C_msetup); the character's is story_characters below, MP3's
// with a fourth column, Daisy and Waluigi, its cells in the order of MP3's party setup's own.
#define CHARACTERS 8
#define COLUMNS 4
#define PANEL_FILE FILE_ID(0x14, 0x5D)
#define PANEL_W 136       // MP3's, of three columns
#define PANEL_COLUMN 41   // a column's width
#define PANEL_LAST 123    // where the third ends
#define PANEL_END 177     // where the fourth does
#define WIDE_W 184        // a multiple of 8
#define WIDE_X 88         // its middle
#define PIXELS 2.5f       // the menus' units a pixel
#define STARS 10
#define FACES (1 + CHARACTERS)                  // after the panel and the lit faces, the fourth column's dim ones
#define PANEL_SPRITES (1 + CHARACTERS + 2)

typedef struct StoryMenu {
    f32 x, y, z;
    s16 state;  // set by the setup, 0 again when the menu has done it
    s16 type;   // 0 the character, 1 the difficulty, 2 the save
    s16 result; // the choice, -1 B
} StoryMenu;

enum { MENU_IDLE, MENU_1, MENU_OPEN, MENU_BACK, MENU_SHELVE, MENU_ASK, MENU_LEAVE, MENU_AWAY };

typedef struct StoryGlove {
    s16 x, y;
    const s16* points;
    s32 file;
    s16 point;
    s16 mode; // 1 shown, 2 hidden
    s16 time;
    s16 priority;
} StoryGlove;

typedef struct StoryCell {
    u8 character;
    u8 face;  // directory 0x14's
    s16 name; // the announcer's
    f32 x, y;
} StoryCell;

static const StoryCell story_cells[CHARACTERS] = {
    { MARIO, 0x14, 0x2B5, -61 * PIXELS, 50.0f }, { LUIGI, 0x15, 0x2B6, -20 * PIXELS, 50.0f },
    { PEACH, 0x16, 0x2B7, 22 * PIXELS, 50.0f },  { DAISY, 0x1B, 0x2BC, 63 * PIXELS, 50.0f },
    { YOSHI, 0x17, 0x2B8, -61 * PIXELS, -55.0f }, { WARIO, 0x18, 0x2B9, -20 * PIXELS, -55.0f },
    { DK, 0x19, 0x2BA, 22 * PIXELS, -55.0f },    { WALUIGI, 0x1A, 0x2BB, 63 * PIXELS, -55.0f },
};
static const s16 story_points[CHARACTERS][2] = {
    { 69, 95 },  { 110, 95 },  { 151, 95 },  { 192, 95 },
    { 69, 135 }, { 110, 135 }, { 151, 135 }, { 192, 135 },
};

f32 mp_play_aspect_ratio(void);
s32 func_80117910_msetup(s16 group, s16 sprite, s32 arg2, f32 x, f32 y, f32 z, f32 scale);
void func_80117A3C_msetup(void);
void func_8010D6D0_msetup(void);
s32 func_8010D684_msetup(s16 controller, s16* held);
void func_80106260_msetup(void* view);
void func_8000BC48_main(u16, s32);
void func_8006105C_main(s16, s32);
void* HuMemMemoryAllocTemp(u32 size);
void HuMemMemoryFreeTemp(void* ptr);
void* DataReadTemp(s32 dirAndFile);
void DataCloseTemp(void* data);
s16 func_80055810_main(void*);
extern s16 D_8011A948_msetup; // the controller setting up the story
extern s16 D_8011A910_msetup; // the text's window

// MP3's panel a column wider: the third column drawn once more to the right of it, in front of the panel's end.
static s16 wide_panel(void) {
    u8* from = DataReadTemp(PANEL_FILE);
    const u32 pixels = 0x2C;
    s32 h = *(u16*)(from + 0x16);
    s32 colours = from[0x1A];
    u8* to;
    s16 sprite;
    s32 x, y;

    if (*(u16*)(from + 0x14) != PANEL_W || *(u32*)(from + 0x20) != pixels ||
        (to = HuMemMemoryAllocTemp(pixels + WIDE_W * h + colours * 2)) == NULL) {
        DataCloseTemp(from);
        return func_8000B838_main(PANEL_FILE);
    }
    for (x = 0; x < (s32)pixels; x++) {
        to[x] = from[x];
    }
    *(u32*)(to + 0x0C) = pixels + WIDE_W * h;
    *(u16*)(to + 0x14) = WIDE_W;
    *(u16*)(to + 0x24) = WIDE_W;
    *(u16*)(to + 0x28) = WIDE_X;
    for (y = 0; y < h; y++) {
        const u8* old = from + pixels + y * PANEL_W;
        u8* line = to + pixels + y * WIDE_W;

        for (x = 0; x < WIDE_W; x++) {
            line[x] = x < PANEL_LAST ? old[x] : x < PANEL_END ? old[x - PANEL_COLUMN] : 0;
        }
    }
    for (x = 0; x < colours * 2; x++) {
        to[pixels + WIDE_W * h + x] = from[*(u32*)(from + 0x0C) + x];
    }
    DataCloseTemp(from);
    sprite = func_80055810_main(to);
    HuMemMemoryFreeTemp(to);
    return sprite;
}

static void menu_sprite(s16 group, s16 i, s16 sprite, s32 attributes, u16 alpha) {
    HuSprAttrReset(group, i, 0xFFFF);
    HuSprAttrSet(group, i, attributes);
    func_800550F4_main(group, i, 0);
    func_80055024_main(group, i, sprite, 0);
    func_80055458_main(group, i, alpha);
}

#define HIDDEN 0x8000

static void story_characters(void) {
    StoryMenu* menu = HuPrcCurrentGet()->user_data;
    StoryGlove glove;
    f32 places[4][3];
    f32 from[3], way[3], last[3] = { 0.0f, 0.0f, 0.0f };
    s16 angles[STARS];
    s16 stars, panel, shades, shade;
    s16 lakitu, cloud;
    s16 held;
    s32 time = 0, length = 0;
    s32 place = 0;
    s32 state = MENU_IDLE;
    s32 slot = 0;
    s32 i;

    // Where it waits (past the window's side, however wide), is used, is set aside and goes: MP3's table.
    for (i = 0; i < 12; i++) {
        places[i / 3][i % 3] = (*(f32**)0x8011A16C)[i];
    }
    places[0][0] *= mp_play_aspect_ratio() > 4.0f / 3.0f ? mp_play_aspect_ratio() / (4.0f / 3.0f) : 1.0f;
    menu->x = places[0][0];
    menu->y = places[0][1];
    menu->z = places[0][2];

    stars = HuSprGrpCreate(STARS, 0);
    for (i = 0; i < STARS; i++) {
        menu_sprite(stars, i, func_8000B838_main(*(s32*)(0x8011A178 + i * 0x10)), 0x1000, 0x100);
        HuSprScaleSet(stars, i, 1.0f, 1.0f);
        HuSprPriSet(stars, i, 0x258);
        func_80055420_main(stars, i, 0xFF, 0xFF, 0xFF);
        angles[i] = 95 * i % 360;
    }
    panel = HuSprGrpCreate(PANEL_SPRITES, 0);
    menu_sprite(panel, 0, wide_panel(), 0x1000, 0x100);
    HuSprPriSet(panel, 0, 0x1F4);
    for (i = 0; i < CHARACTERS; i++) {
        menu_sprite(panel, 1 + i, func_8000B838_main(FILE_ID(0x14, story_cells[i].face)), 0x1000 | HIDDEN, 0x100);
        HuSprPriSet(panel, 1 + i, 0x190);
    }
    menu_sprite(panel, FACES, func_8000B838_main(FILE_ID(0x13, 0x3D)), 0x1000, 0x100);     // Daisy's
    menu_sprite(panel, FACES + 1, func_8000B838_main(FILE_ID(0x13, 0x3C)), 0x1000, 0x100); // Waluigi's
    // On the panel, behind the shades and the lit faces: the highest priority is the farthest back.
    HuSprPriSet(panel, FACES, 0x1F3);
    HuSprPriSet(panel, FACES + 1, 0x1F3);
    shades = HuSprGrpCreate(1 + CHARACTERS, 0);
    shade = func_8000B838_main(FILE_ID(0x14, 0x64));
    for (i = 0; i < 1 + CHARACTERS; i++) {
        menu_sprite(shades, i, shade, 0x1000 | HIDDEN, 0x80);
        HuSprPriSet(shades, i, 0x1C2);
        func_80055420_main(shades, i, 0, 0, 0);
    }
    lakitu = func_8000B108_main(FILE_ID(0x0A, 0x89), 0x29D);
    cloud = func_8000B108_main(FILE_ID(0x14, 0x68), 0x29D);
    func_8001C814_main(lakitu, 2, 2);
    func_8001C258_main(lakitu, 4, 0);
    func_8001C258_main(cloud, 4, 0);
    Hu3DModelScaleSet(lakitu, 0.8f, 0.8f, 0.8f);
    Hu3DModelScaleSet(cloud, 0.8f, 0.8f, 0.8f);
    Hu3DModelRotSet(lakitu, 20.0f, 25.0f, 0.0f);
    Hu3DModelRotSet(cloud, 20.0f, 25.0f, 0.0f);
    Hu3DModelPosSet(lakitu, menu->x - 30.0f, menu->y + 190.0f, menu->z);
    Hu3DModelPosSet(cloud, menu->x - 30.0f, menu->y + 190.0f, menu->z);

    omAddPrcObj(func_8010D6D0_msetup, 0x3F00, 0x800, 0)->user_data = &glove;
    glove.x = 0xA0;
    glove.y = 0x78;
    glove.points = story_points[0];
    glove.file = *(s32*)0x8011A508;
    glove.point = -1;
    glove.mode = 0;
    glove.time = 0;
    glove.priority = 0;
    HuPrcVSleep();
    glove.point = slot;
    glove.time = 4;
    held = 0;
    func_8010D684_msetup(D_8011A948_msetup, &held);

    while (1) {
        s32 pressed;

        if (state != menu->state) {
            s32 next = -1;

            switch (menu->state) {
                case MENU_OPEN:
                    for (i = 0; i < 1 + CHARACTERS; i++) {
                        HuSprAttrSet(shades, i, HIDDEN);
                    }
                    next = 1;
                    break;
                case MENU_BACK:
                    next = 2;
                    break;
                case MENU_SHELVE:
                    next = 0;
                    break;
                case MENU_AWAY:
                    next = 3;
                    break;
                case MENU_LEAVE:
                    next = place;
                    break;
                case MENU_ASK:
                    func_8010D684_msetup(D_8011A948_msetup, &held);
                    glove.mode = 1;
                    HuSprAttrReset(panel, 1 + slot, HIDDEN);
                    break;
            }
            if (next >= 0) {
                if (menu->state != MENU_OPEN) {
                    glove.mode = 2;
                }
                for (i = 0; i < 3; i++) {
                    from[i] = places[place][i];
                    way[i] = places[next][i] - from[i];
                }
                place = next;
                if (menu->state == MENU_LEAVE) {
                    way[1] = 800.0f;
                    place = 0;
                }
                time = 0;
                length = 30;
                if (way[0] == 0.0f && way[1] == 0.0f && way[2] == 0.0f) {
                    length = 0;
                    menu->state = MENU_IDLE;
                }
            }
            state = menu->state;
        }
        if (length != 0) {
            f32 done;

            time++;
            done = sindf(3.0f * time);
            menu->x = from[0] + way[0] * done;
            menu->y = from[1] + way[1] * done;
            menu->z = from[2] + way[2] * done;
            if (time >= length) {
                time = length = 0;
                menu->state = MENU_IDLE;
            }
        }
        for (i = 0; i < STARS; i++) {
            const f32* at = (f32*)(0x8011A178 + i * 0x10 + 4);

            // Around the panel's edge, as far out as it is wider.
            func_80117910_msetup(stars, i, 0, menu->x + at[0] * (88.0f / 68.0f) + sindf(angles[i]),
                                 menu->y + at[1] + cosdf(angles[i] * 2), menu->z + at[2], PIXELS);
            angles[i] += 4;
            if (angles[i] > 360) {
                angles[i] -= 360;
            }
        }
        for (i = 0; i < PANEL_SPRITES; i++) {
            const StoryCell* cell = i == 0 ? NULL : i < FACES ? &story_cells[i - 1] : &story_cells[i == FACES ? 3 : 7];
            f32 x = menu->x + (cell != NULL ? cell->x : 0.0f);
            f32 y = menu->y + (cell != NULL ? cell->y : 0.0f);

            func_80117910_msetup(panel, i, 0, x, y, menu->z, PIXELS);
            if (i < 1 + CHARACTERS) {
                func_80117910_msetup(shades, i, 0, x, y, menu->z, PIXELS);
            }
        }
        Hu3DModelPosSet(lakitu, menu->x - 30.0f, menu->y + 190.0f, menu->z);
        Hu3DModelPosSet(cloud, menu->x - 30.0f, menu->y + 190.0f, menu->z);
        if (place == 1 && last[0] == menu->x && last[1] == menu->y && last[2] == menu->z) {
            for (i = 0; i < PANEL_SPRITES; i++) {
                HuSprScaleSet(panel, i, 1.0f, 1.0f); // pixel for pixel while it stands
            }
        }
        last[0] = menu->x;
        last[1] = menu->y;
        last[2] = menu->z;

        pressed = func_8010D684_msetup(D_8011A948_msetup, &held);
        if (state == MENU_ASK) {
            s32 to = slot;

            if ((pressed & 0x200) && slot % COLUMNS > 0) {
                to--;
            } else if ((pressed & 0x100) && slot % COLUMNS < COLUMNS - 1) {
                to++;
            }
            if ((pressed & 0x800) && slot >= COLUMNS) {
                to -= COLUMNS;
            } else if ((pressed & 0x400) && slot < COLUMNS) {
                to += COLUMNS;
            }
            if (to != slot) {
                HuAudFXPlay(1);
                HuSprAttrSet(panel, 1 + slot, HIDDEN);
                HuSprAttrReset(panel, 1 + to, HIDDEN);
                slot = to;
                glove.point = slot;
            }
            if (pressed & 0x8000) {
                menu->state = MENU_IDLE;
                menu->result = slot;
                HuSprAttrReset(panel, 1 + slot, HIDDEN);
                HuAudFXPlay(story_cells[slot].name);
                RepeatVibrator(D_8011A948_msetup, 5, 0, 5);
                for (i = 1; i < 1 + CHARACTERS; i++) {
                    if (i != slot + 1) {
                        HuSprAttrReset(shades, i, HIDDEN);
                    }
                }
            } else if (pressed & 0x4000) {
                HuAudFXPlay(5);
            }
        }
        HuPrcVSleep();
    }
}

static void menu_make(StoryMenu* menu, s32 type) {
    menu->x = menu->y = menu->z = 0.0f;
    menu->state = MENU_IDLE;
    menu->result = 0;
    menu->type = type;
    omAddPrcObj(type == 0 ? story_characters : func_80117A3C_msetup, 0x3F00, type == 0 ? 0x1000 : 0x800, 0)->user_data =
        menu;
}

static void menu_do(volatile StoryMenu* menu, s32 state) {
    menu->state = state;
    do {
        HuPrcVSleep();
    } while (menu->state != MENU_IDLE);
}

static void menu_say(s32 text, s32 wait) {
    func_8005B43C_main(D_8011A910_msetup, text, -1, -1);
    while (wait && func_8005E0C0_main(D_8011A910_msetup) != 0) {
        HuPrcVSleep();
    }
}

RECOMP_PATCH void func_80118D48_msetup(void) {
    StoryMenu menu_memory[3]; // the menus' processes write them
    volatile StoryMenu* character = &menu_memory[0];
    volatile StoryMenu* difficulty = &menu_memory[1];
    volatile StoryMenu* save = &menu_memory[2];
    s32 step = 0;
    s32 said;
    s32 i;
    u16 backdrop;
    s16 window;

    *(u8*)0x800CD280 = 1;
    func_80106260_msetup((void*)0x8011A554);
    for (i = 0; i < 3; i++) {
        menu_make(&menu_memory[i], i);
    }
    backdrop = InitEspriteSlot(func_8000B838_main(FILE_ID(0x14, 0x67)), 0, 0);
    func_8000BC48_main(backdrop, 0x4000);
    func_8000BBD4_main(backdrop, 0xA0, 0x78);
    window = func_80060880_main(0xA0, 0xCC, 0x13);
    D_8011A910_msetup = window;
    func_8005FE54_main(window, 1 << D_8011A948_msetup);
    func_8006105C_main(window, 0xE0);
    func_8005C060_main(window, 2, 0xFF, 0x40, 0x40);
    func_8005C060_main(window, 4, 0x60, 0xFF, 0x40);
    func_8005C060_main(window, 6, 0xFF, 0xFF, 0x40);
    func_80060C14_main(window, 0);
    HuAudSeqPlay(0xA);
    WipeColorSet(0xFF, 0xFF, 0xFF);
    WipeCreateIn(*(s16*)0x8011AA48, 0x10);
    while (WipeStatGet() != 0) {
        HuPrcVSleep();
    }
    *(u8*)0x800CD280 = 0;

    while (step >= 0) {
        switch (step) {
            case 0:
                menu_say(0x6000, TRUE);
                step++;
                break;
            case 1:
                HuAudFXPlay(0x213);
                menu_do(character, MENU_OPEN);
                menu_say(0x6001, FALSE);
                menu_do(character, MENU_ASK);
                func_8005D294_main(window);
                if (character->result < 0) {
                    step = -1;
                } else {
                    character->state = MENU_BACK;
                    step++;
                }
                break;
            case 2:
                HuAudFXPlay(0x213);
                menu_do(difficulty, MENU_OPEN);
                menu_say(0x6002, FALSE);
                menu_do(difficulty, MENU_ASK);
                func_8005D294_main(window);
                if (difficulty->result >= 0) {
                    character->state = MENU_SHELVE;
                    difficulty->state = MENU_SHELVE;
                    step++;
                } else {
                    difficulty->state = MENU_BACK;
                    step--;
                }
                break;
            case 3:
                HuAudFXPlay(0x213);
                menu_do(save, MENU_OPEN);
                menu_say(0x6004, TRUE);
                save->state = MENU_ASK;
                said = -1;
                do {
                    if (save->result != said) {
                        said = save->result;
                        menu_say(said != 0 ? 0x6006 : 0x6005, FALSE);
                    }
                    HuPrcVSleep();
                } while (save->state != MENU_IDLE);
                func_8005D294_main(window);
                if (save->result < 0) {
                    save->state = MENU_BACK;
                    character->state = MENU_BACK;
                    step--;
                } else {
                    save->state = MENU_AWAY;
                    step++;
                }
                break;
            case 4:
                HuAudFXPlay(0x213);
                character->state = MENU_AWAY;
                menu_do(difficulty, MENU_AWAY);
                menu_say(0x6003, TRUE);
                if (func_8005E1D8_main(window, 0, 0) != 0) {
                    character->state = MENU_SHELVE;
                    difficulty->state = MENU_SHELVE;
                    step--;
                } else {
                    s32 slot = character->result;

                    STORY_HERO = story_cells[slot >= 0 && slot < CHARACTERS ? slot : 0].character;
                    *(u8*)0x800D030A = difficulty->result;
                    *(u8*)0x800D0308 = 0;
                    *(u8*)0x800D0317 = 0;
                    for (i = 0; i < 12; i++) {
                        ((u8*)0x800D030B)[i] = 0;
                    }
                    *(u8*)0x800CD058 = 5;
                    if (save->result == 1) {
                        _SetFlag(0x29);
                    } else {
                        _ClearFlag(0x29);
                    }
                    _ClearFlag(0x18);
                    _ClearFlag(0x28);
                    _ClearFlag(0);
                    *(u8*)0x800D036D = STORY_HERO;
                    *(u8*)0x800D036C = 0;
                    *(u8*)0x800D037B = 0;
                    *(u8*)0x800D036E = *(u8*)0x800D030A;
                    for (i = 0; i < 12; i++) {
                        ((u8*)0x800D036F)[i] = 0;
                    }
                    func_8005035C_main(1);
                    HuAudFXPlay(0x214);
                    character->state = MENU_LEAVE;
                    difficulty->state = MENU_LEAVE;
                    save->state = MENU_LEAVE;
                    step = -2;
                }
                func_8005D294_main(window);
                break;
        }
        HuPrcVSleep();
    }
    if (step < -1) {
        *(s16*)0x8011A944 = 1;
        *(s16*)0x8011AA4C = 0x75;
        *(s16*)0x8011A946 = 0;
        STORY_EVENT = 1;
    }
    *(s16*)0x80119410 = 1;
    while (1) {
        HuPrcVSleep();
    }
}
