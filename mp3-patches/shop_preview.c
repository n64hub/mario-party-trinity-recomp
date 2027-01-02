// The model beside the coin bank's shop pages (mp3-patches/records.c), in a box of its own at the sheet's right: what
// the glove is on, worn by the character it is for, idling and turning around once every three seconds. A colour is on
// its character; a costume on each of the eight in turn, once around each. The special banks' page has a small box in
// the sheet's corner, beside what one does, with the bank itself (src/bank_models.cpp's) seen a little from above, and
// glints.
//
// It is drawn over the sheet, which MP3 has no place for: its sprites come after all of its 3D. So while the box is up
// the scene has a second camera, over the whole screen as the first, which has only the box and the model, everything
// else staying the first's; and the hook that draws the front sprites is made one of those drawn between two cameras
// (func_8001B0B4_main: a hook of kind 1, by the camera before). The scene is put back as it was when the box closes.
//
// The box is made of triangles, so that it is as sharp as the window, and writes its depth without a look at what is
// there: the castle is drawn by then, and the model has only the box behind it.

#include "patches.h"
#include "functions.us.h"
#include "game/camera.h"
#include "game/data.h"
#include "game/hmfman.h"
#include "game/process.h"
#include "game/util.h"
#include "game/window.h"
#include "math.h"
#include "rt64_extended_gbi.h"
#include "combined_shop_preview.h"

// Whose costume is in MP2's file system at *fs (src/boards.cpp), its data number there, 0 for none; and a colour a
// character has in the files read until it is taken off again, chr -1 (src/bank.cpp).
s32 combined_shop_costume(s32 chr, s32 costume, u32* fs);
void combined_shop_colour(s32 chr, s32 colour);
__asm__(".globl combined_shop_costume\n combined_shop_costume = 0x8F001014\n"
        ".globl combined_shop_colour\n combined_shop_colour = 0x8F001018\n");
// A special bank's model file, its size, written at dst unless that is 0 (src/bank_models.cpp).
u32 combined_bank_model(s32 special, void* dst);
__asm__(".globl combined_bank_model\n combined_bank_model = 0x8F00101C\n");
// The engine's (its src/model_ids.cpp): a slot's model is not the one it last drew, whatever it looks like.
void recomp_model_leapt(s32 slot);
__asm__(".globl recomp_model_leapt\n recomp_model_leapt = 0x8F000FA8\n");
void* HuMemMemoryAllocPerm(u32 size);
// mp3-patches/boards.c's: a file of a guest's file system, unpacked.
void* guest_file(u32 fs, s32 dir, s32 file);
// MP3's patches' (its src/game/character_mods.cpp): the place of what stands in for a file of MP3's, 0 for its own.
u32 mp3_mod_file(u32 dir, u32 file);

void func_80032FC0_main(s16, s32, s32); // a picture animation's mode
extern s16 D_800C9932_main; // the cameras drawn
extern s16 D_800D418E_main; // which of a camera's matrices this frame is drawn with
extern u8 D_800D1FF0_main; // and how many there are, one for each frame in flight
extern s16 D_800D10F2_main; // the front sprites' hook

// A window's state and the row its glove is on.
#define WINDOW_SIZE 0x27C
#define WINDOW_STATE 0x20
#define WINDOW_ROW 0x31
#define CHOOSING 5

// The characters' models: a row each of the table every scene takes them from, the directory and the high one's file.
#define CHARACTERS 8
#define MODEL_ROW(chr) ((const s32*)(0x800A178C + (chr) * 0x18))
#define MODEL_FLAGS 0x6A9 // as a board makes its players'
#define MOTION_IDLE 0
#define FACE_IDLE 0xA4                                    // its eyes, a file of the motions' table too
#define FACE_NAME(chr) (((char* const*)0x800A06BC)[chr]) // what of the model they go on
#define LOOP 2

// The second camera, far off so that what is beside its middle is hardly seen from the side. At the model's place a
// pixel of the 320x240 screen is UNIT of its units.
#define UNIT 8
#define FOV 15.0f
#define DISTANCE 7291.9f // 120 * UNIT / tan(FOV / 2)
#define BOX_Z -1200
#define BOX_SCALE ((DISTANCE - BOX_Z) / DISTANCE)

// The boxes, in the screen's pixels, and their colours, the top's and the bottom's.
static const struct Box {
    s16 x, y, w, h, rim, corner;
    s16 feet; // from its lower edge
    u8 edge[2][3], inside[2][3];
} boxes[] = {
    { 277, 112, 78, 122, 3, 12, 14, { { 150, 232, 120 }, { 70, 170, 60 } }, { { 14, 84, 40 }, { 6, 44, 22 } } },
    { 258, 173, 54, 54, 2, 7, 8, { { 244, 246, 255 }, { 158, 166, 224 } }, { { 92, 92, 196 }, { 38, 34, 108 } } },
};
static const struct Box* place = &boxes[0];
#define CORNER_POINTS 7
#define POINTS (1 + 4 * CORNER_POINTS)
#define MODEL_SCALE 5.0f

// A bank: how big, how far it leans to who looks, and the glints on it: where, from the box's middle, in the screen's
// pixels, nearer than it, each coming and going once in GLINT_EVERY frames, one after the other.
#define BANK_SCALE 3.3f
#define BANK_LEAN 12.0f
#define GLINTS 3
#define GLINT_POINTS 9 // its middle and four long corners, a short one between
#define GLINT_Z 400
#define GLINT_SCALE ((DISTANCE - GLINT_Z) / DISTANCE)
#define GLINT_EVERY 72
#define GLINT_FRAMES 14
#define GLINT_SIZE 4.5f
static const s8 glints[GLINTS][2] = { { -14, 13 }, { 15, 2 }, { 8, 18 } };

// How each fills the box: its size, and the middle of what it takes up as it turns, in the screen's pixels to its left
// and ahead of where it stands. Waluigi's arms and Peach's dress would be over the rim, turned about their own feet.
static const struct {
    f32 size, left, ahead;
} fits[CHARACTERS] = {
    { 1.0f, 0.0f, 0.0f },   // Mario
    { 1.0f, 0.0f, 0.0f },   // Luigi
    { 1.0f, 0.0f, -8.0f },  // Peach
    { 1.0f, 0.0f, 0.0f },   // Yoshi
    { 0.86f, 0.0f, 0.0f },  // Wario
    { 0.92f, 0.0f, 0.0f },  // Donkey Kong
    { 0.79f, 4.0f, 7.0f },  // Waluigi
    { 1.0f, 0.0f, 0.0f },   // Daisy
};

#define FRAMES 30 // the castle's a second
#define TURN_FRAMES (3 * FRAMES) // once around, and how long each character wears a costume
#define TURN (360.0f / TURN_FRAMES)
#define REST 3      // the frames the glove stays on a row before its model is loaded
#define OPEN_STEPS 6

#define OWN_COLOUR 0xF

static s32 rows[SHOP_PREVIEW_ROWS];
static s32 rows_count;
static s16 rows_list = -1;
static s32 held, closing;
static s32 up; // the box's process runs
static s32 opened; // of OPEN_STEPS
static s16 model = -1, motion = -1;
static s16 face = -1, eyes = -1;
static s16 box = -1;
static u8 sprites_kind;
static u8 cameras_of[HU3D_MODEL_MAX];

static s32 model_load(s32 item, s32 chr) {
    const s32* row = MODEL_ROW(chr);
    const s32 own = row[0] | row[2];
    void* data;
    u32 fs = 0;
    s32 file;

    if ((item & SHOP_PREVIEW_KIND) == SHOP_PREVIEW_BANK(0)) {
        const u32 size = combined_bank_model(item & 0xF, NULL);

        if (size == 0 || (data = HuMemMemoryAllocPerm(size)) == NULL) {
            return FALSE;
        }
        combined_bank_model(item & 0xF, data);
        model = Hu3DModelCreate(data, MODEL_FLAGS);
        func_8001C8A8_main(model, 2);
        return TRUE;
    }
    if ((item & SHOP_PREVIEW_KIND) == SHOP_PREVIEW_COSTUME(0)) {
        // One who has another's model wears none on a board either (boards.c's player_costume).
        if (mp3_mod_file(own >> 16, own & 0xFFFF) != 0) {
            return FALSE;
        }
        file = combined_shop_costume(chr, item & 0xF, &fs);
        if (file == 0) {
            return FALSE;
        }
        data = guest_file(fs, file >> 16, file & 0xFFFF);
    } else {
        if ((item & 0xF) != OWN_COLOUR) {
            combined_shop_colour(chr, item & 0xF);
        }
        data = DataRead(own);
    }
    if (data == NULL) {
        combined_shop_colour(-1, 0);
        return FALSE;
    }
    model = Hu3DModelCreate(data, MODEL_FLAGS);
    func_8001C8A8_main(model, 2);
    data = DataRead(func_80017BB8_main(chr, MOTION_IDLE));
    if (data != NULL) {
        motion = func_8001F1FC_main(data, 8);
        func_8001F304_main(model, motion);
        func_8001C814_main(model, -1, LOOP);
    }
    // As func_80017790_main, which keeps one a character for the whole scene, the castle's own among them. Its pictures
    // take the place of the model's own, and Yoshi's and DK's are of more than eyes: his crest, his fur. So the colour is
    // on for them too (#781), and so is a board's outfit, from combined_shop_costume on (#1063).
    data = DataRead(func_80017BB8_main(chr, FACE_IDLE));
    combined_shop_colour(-1, 0);
    if (data != NULL) {
        face = HmfAnimCreate(HmfModelData[model].hmf, data, 0, FACE_NAME(chr));
        if (face >= 0) {
            func_80032FC0_main(face, 1, 1);
            eyes = func_80032694_main(HmfModelData[model].hmf, face, 0, FACE_NAME(chr));
            func_8001C448_main(model);
        }
        DataClose(data);
    }
    return TRUE;
}

// Another model stands where the last one did: shown as it is from its first frame on. Mario and Luigi have the same
// parts, so Luigi was else drawn halfway out of Mario's pose and size in the frame between the game's (#1161).
static void model_swapped(void) {
    if (model >= 0) {
        recomp_model_leapt(model);
    }
}

static void model_end(void) {
    if (eyes >= 0) {
        func_80033354_main(eyes);
        eyes = -1;
    }
    if (face >= 0) {
        func_80033354_main(face);
        face = -1;
    }
    if (model >= 0) {
        func_8001F304_main(model, -1);
        func_8001ACDC_main(model);
        model = -1;
    }
    if (motion >= 0) {
        func_8002D4B8_main(motion);
        motion = -1;
    }
}

// A rounded rectangle about the box's middle, w by h, its colour from the top's to the bottom's.
static void box_part(Gfx** gfx, Vtx* v, f32 w, f32 h, f32 corner, const u8* top, const u8* bottom) {
    const f32 grown = opened / (f32)OPEN_STEPS;
    s32 i, c, side;

    for (i = 0; i < POINTS; i++) {
        f32 x = 0.0f, y = 0.0f;

        if (i > 0) {
            f32 angle = ((i - 1) % CORNER_POINTS + (i - 1) / CORNER_POINTS * (CORNER_POINTS - 1)) * 90.0f / (CORNER_POINTS - 1);

            side = (i - 1) / CORNER_POINTS;
            x = (side == 0 || side == 3 ? 1 : -1) * (w / 2 - corner) + cosdf(angle) * corner;
            y = (side < 2 ? 1 : -1) * (h / 2 - corner) + sindf(angle) * corner;
        }
        v[i].v.ob[0] = (place->x - 160 + x * grown) * UNIT * BOX_SCALE;
        v[i].v.ob[1] = (120 - place->y + y * grown) * UNIT * BOX_SCALE;
        v[i].v.ob[2] = BOX_Z;
        v[i].v.flag = 0;
        v[i].v.tc[0] = v[i].v.tc[1] = 0;
        for (c = 0; c < 3; c++) {
            v[i].v.cn[c] = bottom[c] + (top[c] - bottom[c]) * (y / h + 0.5f);
        }
        v[i].v.cn[3] = 255;
    }
    gSPVertex((*gfx)++, v, POINTS, 0);
    for (i = 1; i < POINTS; i++) {
        gSP1Triangle((*gfx)++, 0, i, i + 1 < POINTS ? i + 1 : 1, 0);
    }
}

// A star of four points, `size` pixels from its middle to each, over the model.
static void glint_part(Gfx** gfx, Vtx* v, f32 x, f32 y, f32 size) {
    s32 i;

    for (i = 0; i < GLINT_POINTS; i++) {
        const f32 out = i == 0 ? 0.0f : i & 1 ? size : size * 0.24f;

        v[i].v.ob[0] = (place->x - 160 + x + sindf((i - 1) * 45.0f) * out) * UNIT * GLINT_SCALE;
        v[i].v.ob[1] = (120 - place->y + y + cosdf((i - 1) * 45.0f) * out) * UNIT * GLINT_SCALE;
        v[i].v.ob[2] = GLINT_Z;
        v[i].v.flag = 0;
        v[i].v.tc[0] = v[i].v.tc[1] = 0;
        v[i].v.cn[0] = v[i].v.cn[1] = v[i].v.cn[3] = 255;
        v[i].v.cn[2] = i == 0 ? 255 : 214;
    }
    gSPVertex((*gfx)++, v, GLINT_POINTS, 0);
    for (i = 1; i < GLINT_POINTS; i++) {
        gSP1Triangle((*gfx)++, 0, i, i + 1 < GLINT_POINTS ? i + 1 : 1, 0);
    }
}

static void box_draw(Gfx** gfx, s32 arg1, s32 arg2) {
    static Vtx vertices[3][2][POINTS]; // the frames still to be drawn
    static Vtx glint_vertices[3][GLINTS][GLINT_POINTS];
    static s32 frame, clock;
    s32 i;

    if (opened == 0) {
        return;
    }
    frame = (frame + 1) % 3;
    // MP3 runs a hook of this kind before it loads its camera's viewport and matrices: they are the last one's still.
    func_80012640_main(1, gfx);
    func_800127C4_main(1, gfx);
    gDPPipeSync((*gfx)++);
    gDPSetCycleType((*gfx)++, G_CYC_1CYCLE);
    gDPSetCombineMode((*gfx)++, G_CC_SHADE, G_CC_SHADE);
    gDPSetRenderMode((*gfx)++, G_RM_OPA_SURF | Z_UPD, G_RM_OPA_SURF2 | Z_UPD);
    gDPSetDepthSource((*gfx)++, G_ZS_PIXEL);
    gDPSetAlphaCompare((*gfx)++, G_AC_NONE);
    gSPTexture((*gfx)++, 0, 0, 0, G_TX_RENDERTILE, G_OFF);
    gSPClearGeometryMode((*gfx)++, G_LIGHTING | G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_CULL_BOTH);
    gSPSetGeometryMode((*gfx)++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    // The corners are the patches' own, past what RT64 takes an address for unless told that it is whole.
    gEXEnable((*gfx)++);
    gEXSetRDRAMExtended((*gfx)++, 1);
    box_part(gfx, vertices[frame][0], place->w, place->h, place->corner, place->edge[0], place->edge[1]);
    box_part(gfx, vertices[frame][1], place->w - 2 * place->rim, place->h - 2 * place->rim, place->corner - place->rim,
        place->inside[0], place->inside[1]);
    if (place == &boxes[1] && opened == OPEN_STEPS && model >= 0) {
        clock = (clock + 1) % GLINT_EVERY;
        for (i = 0; i < GLINTS; i++) {
            const s32 at = (clock + i * (GLINT_EVERY / GLINTS)) % GLINT_EVERY;

            if (at > 0 && at < GLINT_FRAMES) {
                glint_part(gfx, glint_vertices[frame][i], glints[i][0], glints[i][1],
                    sindf(at * 180.0f / GLINT_FRAMES) * GLINT_SIZE);
            }
        }
    }
    gEXSetRDRAMExtended((*gfx)++, 0);
    gDPPipeSync((*gfx)++);
}

static void scene_take(void) {
    Vec eye = { 0.0f, 0.0f, DISTANCE };
    Vec at = { 0.0f, 0.0f, 0.0f };
    Vec above = { 0.0f, 1.0f, 0.0f };
    const s16 drawn = D_800D418E_main;
    s32 i;

    for (i = 0; i < HU3D_MODEL_MAX; i++) {
        if (HmfModelData[i].hmf != NULL) {
            cameras_of[i] = HmfModelData[i].unk01;
            func_8001C8A8_main(i, 1);
        }
    }
    sprites_kind = HmfModelData[D_800D10F2_main].unk00;
    HmfModelData[D_800D10F2_main].unk00 = 2;
    ScissorSet(1, 0.0f, 0.0f, 320.0f, 240.0f);
    ViewportSet(1, 640.0f, 480.0f, 511.0f, 640.0f, 480.0f, 511.0f);
    Hu3DCamSetPerspective(1, FOV, 5000.0f, 9500.0f);
    Hu3DCamSetPositionOrientation(1, &eye, &at, &above);
    // It never moves: its matrices once, for every frame in flight.
    for (i = 0; i < D_800D1FF0_main; i++) {
        D_800D418E_main = i;
        Hu3DCamUpdateMtx(1);
    }
    D_800D418E_main = drawn;
    box = func_8001AC8C_main(0, box_draw, 0); // of the kind behind its camera's models
    func_8001C8A8_main(box, 2);
    D_800C9932_main = 2;
}

static void scene_give_back(void) {
    s32 i;

    D_800C9932_main = 1;
    func_8001ACDC_main(box);
    box = -1;
    HmfModelData[D_800D10F2_main].unk00 = sprites_kind;
    for (i = 0; i < HU3D_MODEL_MAX; i++) {
        if (HmfModelData[i].hmf != NULL && cameras_of[i] != 0) {
            func_8001C8A8_main(i, cameras_of[i]);
        }
        cameras_of[i] = 0;
    }
}

s32 shop_list_row(s16 list) {
    const u8* window = (const u8*)D_800CC69C_main + list * WINDOW_SIZE;

    return window[WINDOW_STATE] == CHOOSING ? window[WINDOW_ROW] : -1;
}

static void preview_run(void) {
    // Who wears a costume after each: the character select's order, Daisy (7) between Donkey Kong (5) and Waluigi (6).
    static const s8 after[CHARACTERS] = { 1, 2, 3, 4, 5, 7, 0, 6 };
    s32 shown = 0, wanted = 0, next = 0;
    s32 rest = 0, worn = 0, chr = 0;
    s32 i, turned;
    f32 angle = 0.0f, scale;

    while (1) {
        if (closing) {
            next = 0;
        } else if (!held && rows_list >= 0) {
            const s32 row = shop_list_row(rows_list);

            if (row >= 0) {
                next = row < rows_count ? rows[row] : 0;
            }
        }
        rest = next == wanted ? rest + 1 : 0;
        wanted = next;
        if (wanted != shown && (wanted == 0 || rest >= REST)) {
            if (wanted == 0) {
                if (opened == 0) {
                    model_end();
                    shown = 0;
                }
            } else {
                // Another colour of the one who is there: they turn on.
                turned = (shown & ~0xF) == (wanted & ~0xF) && (wanted & SHOP_PREVIEW_KIND) == SHOP_PREVIEW_COLOUR(0, 0);
                if (!turned) {
                    angle = 0.0f;
                }
                shown = wanted;
                worn = 0;
                chr = (shown & SHOP_PREVIEW_KIND) == SHOP_PREVIEW_COLOUR(0, 0) ? shown >> 4 & 0xF : 0;
                model_end();
                for (i = 0; !model_load(shown, chr) && i < CHARACTERS &&
                     (shown & SHOP_PREVIEW_KIND) == SHOP_PREVIEW_COSTUME(0); i++) {
                    chr = after[chr];
                }
                if (!turned) {
                    model_swapped();
                }
            }
        } else if (shown != 0 && (shown & SHOP_PREVIEW_KIND) == SHOP_PREVIEW_COSTUME(0) && model >= 0 &&
                   ++worn >= TURN_FRAMES) {
            worn = 0;
            angle = 0.0f;
            model_end();
            for (i = 0; i < CHARACTERS; i++) {
                chr = after[chr];
                if (model_load(shown, chr)) {
                    break;
                }
            }
            model_swapped();
        }
        if (wanted != 0 && model >= 0) {
            opened += opened < OPEN_STEPS;
        } else {
            opened -= opened > 0;
        }
        if (closing && opened == 0) {
            break;
        }
        if (model >= 0 && (shown & SHOP_PREVIEW_KIND) == SHOP_PREVIEW_BANK(0)) {
            // Turned about itself, then leant to who looks: MP3 turns a model about x first, then y, then z.
            const f32 aside = sindf(angle), ahead = cosdf(angle), up_x = sindf(BANK_LEAN), up_y = cosdf(BANK_LEAN);
            const f32 size = opened / (f32)OPEN_STEPS;

            scale = BANK_SCALE * size;
            Hu3DModelScaleSet(model, scale, scale, scale);
            Hu3DModelPosSet(model, (place->x - 160) * UNIT,
                (120 - place->y - (place->h / 2 - place->feet) * size) * UNIT, 0.0f);
            Hu3DModelRotSet(model, atan2df(up_x, up_y * ahead), asindf(up_y * aside), atan2df(up_x * aside, ahead));
        } else if (model >= 0) {
            const f32 size = fits[chr].size * opened / OPEN_STEPS;

            scale = MODEL_SCALE * *(const f32*)&MODEL_ROW(chr)[4] * size;
            Hu3DModelScaleSet(model, scale, scale, scale);
            Hu3DModelPosSet(model,
                (place->x - 160 - (fits[chr].left * cosdf(angle) + fits[chr].ahead * sindf(angle)) * size) * UNIT,
                (120 - place->y - (place->h / 2 - place->feet) * opened / (f32)OPEN_STEPS) * UNIT, 0.0f);
            Hu3DModelRotSet(model, 0.0f, angle, 0.0f);
        }
        if (model >= 0) {
            angle += TURN;
            if (angle >= 360.0f) {
                angle -= 360.0f;
            }
        }
        HuPrcVSleep();
    }
    model_end();
    scene_give_back();
    up = FALSE;
    HuPrcExit();
}

void shop_preview_open(s32 banks) {
    place = &boxes[banks != 0];
    rows_list = -1;
    held = closing = FALSE;
    opened = 0;
    up = TRUE;
    scene_take();
    HuPrcCreate(preview_run, 0x1000, 0x3000, 0);
}

void shop_preview_close(void) {
    closing = TRUE;
    while (up) {
        HuPrcVSleep();
    }
}

void shop_preview_rows(s16 list, const s32* items, s32 count) {
    s32 i;

    for (i = 0; i < count; i++) {
        rows[i] = items[i];
    }
    rows_count = count;
    rows_list = list;
    held = FALSE;
}

void shop_preview_hold(s32 hold) {
    held = hold;
}
