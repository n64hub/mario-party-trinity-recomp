// The four special banks as the castle's green computer shows them beside their list (mp3-patches/records.c): the model
// that turns in its box (mp3-patches/shop_preview.c) and the small picture on its row, both of MP1's own bank, the
// mushroom its Bank Spaces have, made from the player's ROM as the program runs.
//
// The Lucky Box and the Casino Box are MP1's as they are. The Player Bank and the Winner Bank are the program's own rules
// (src/bank.cpp), which no game has a model for: they are MP1's plain box, its cap in the four players' colours for the
// one, and gold for the other, with the crown of MP1's Peach on it.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

#include "recomp.h"

#include "mainfs.h"
#include "roms.h"
#include "../lib/mario-party-3-recomp/src/game/model_file.h"
#include "../lib/mario-party-3-recomp/src/game/models.h"

const std::vector<uint8_t>& combined_boards_guest_rom(combined_roms::Game game); // src/boards.cpp's

namespace {
    using Bytes = std::vector<uint8_t>;
    using mp3::Picture;

    // src/bank.cpp's order.
    enum Special { LUCKY, CASINO, PLAYER, WINNER, SPECIALS };

    constexpr uint32_t MP1_FS = 0x31C7E0;
    constexpr uint32_t BANKS = 9, LUCKY_BOX = 0x27, CASINO_BOX = 0x28, PLAIN_BOX = 0x2E;
    constexpr uint32_t PEACHES = 6, PEACH = 0x9F;

    // The plain box: the faces of its cap's six sides, from the front's left one around, each the upper half and the
    // lower one; the star on its front; and its textures, in the file's order.
    constexpr uint32_t CAP_SIDES[6][2] = { { 22, 17 }, { 23, 1 }, { 9, 4 }, { 19, 7 }, { 20, 11 }, { 21, 14 } };
    constexpr uint32_t STAR_END = 28;
    enum { STAR_TEXTURE, CAP_TEXTURE };
    constexpr uint32_t BASE_MATERIAL = 1; // in each box
    // The cap texture's left part is only the sides' shades, one under the other: up to here, in texels.
    constexpr int SHADES = 31;
    constexpr int DARK_FROM = 37; // the lower half's
    constexpr int STEM_FROM = 24; // and in its right part, what is under the top

    // Peach's crown: these faces of her head's mesh, which hangs on this joint of hers.
    constexpr uint32_t CROWN_FACES = 16, CROWN_COUNT = 12;
    constexpr int HEAD_JOINT = 1;
    constexpr float CROWN_TILT = 18.5f; // how far it leans back on her head
    constexpr float CROWN_SIZE = 1.8f;
    constexpr float CROWN_FOOT = 1390; // over the box's own, which is its cap's rim

    void set16(Bytes& b, size_t at, uint32_t v) {
        if (at + 2 <= b.size()) {
            b[at] = (uint8_t)(v >> 8);
            b[at + 1] = (uint8_t)v;
        }
    }

    void set_float(Bytes& b, size_t at, float f) {
        uint32_t v;
        std::memcpy(&v, &f, 4);
        set16(b, at, v >> 16);
        set16(b, at + 2, v);
    }

    uint32_t rgb(float r, float g, float b) {
        auto byte = [](float f) { return (uint32_t)std::lround(std::clamp(f, 0.0f, 255.0f)); };
        return byte(r) << 24 | byte(g) << 16 | byte(b) << 8 | 255;
    }

    // The plain box's green, its cap's: greener than red, and not the slot's blue side.
    bool cap_green(uint32_t c) {
        const int r = c >> 24, g = c >> 16 & 255, b = c >> 8 & 255;
        return g > r + 20 && g > b + 8 && g >= 70;
    }

    // Each side of the cap in one of the players' colours, and its top white.
    Bytes player_bank(Bytes model) {
        static constexpr float colours[4][3] = { { 48, 104, 240 }, { 232, 48, 48 }, { 40, 176, 72 }, { 252, 204, 32 } };
        static constexpr int side_colour[6] = { 1, 0, 2, 1, 0, 3 };

        Picture cap = mp3::read_texture(model, CAP_TEXTURE);
        const int column = SHADES / 4;
        for (int y = 0; y < cap.h; y++) {
            for (int x = 0; x < cap.w; x++) {
                if (x < column * 4) {
                    const float* c = colours[x / column];
                    const float light = y < DARK_FROM ? 1.0f : 0.68f;
                    cap.set(x, y, rgb(c[0] * light, c[1] * light, c[2] * light));
                } else if (cap_green(cap.at(x, y))) {
                    // Its top, and below that the line its stem starts with.
                    cap.set(x, y, y < STEM_FROM ? rgb(253, 253, 253) : rgb(212, 131, 82));
                }
            }
        }
        model = mp3::with_texture(model, CAP_TEXTURE, cap);

        const std::vector<mp3::Chunk> all = mp3::chunks(model, "FAC1");
        if (all.empty() || cap.w == 0) {
            return model;
        }
        const std::vector<uint32_t> starts = mp3::faces_of(std::span<const uint8_t>(model).subspan(all[0].at, all[0].size));
        for (int side = 0; side < 6; side++) {
            for (uint32_t face : CAP_SIDES[side]) {
                if (face >= starts.size()) {
                    continue;
                }
                const size_t at = all[0].at + starts[face];
                for (uint32_t k = 0; k < mp3::corners_of(mp3::get8(model, at)); k++) {
                    set_float(model, at + 1 + mp3::CORNER * k + 4, (side_colour[side] + 0.5f) * column / cap.w);
                }
            }
        }
        return model;
    }

    // MP1's Peach with only her crown to be seen, and only its texture in the file.
    Bytes only_crown(const Bytes& peach) {
        const std::span<const uint8_t> all(peach);
        const std::span<const uint8_t> faces = mp3::chunk(all, "FAC1"), looks = mp3::chunk(all, "ATR1");
        const std::vector<uint32_t> starts = mp3::faces_of(faces);
        if (starts.size() < CROWN_FACES + CROWN_COUNT) {
            return {};
        }
        const uint32_t start = starts[CROWN_FACES];
        const uint32_t look = mp3::get16(faces, start + 3 + mp3::CORNER * mp3::corners_of(mp3::get8(faces, start)));
        uint32_t texture = 0;
        for (size_t i = 0, at = 2; i < mp3::get16(looks, 0) && at < looks.size(); i++, at += 2 + mp3::get16(looks, at)) {
            if (i == look) {
                texture = mp3::get16(looks, at + 10);
            }
        }
        uint32_t palette = 0;
        for (const mp3::Chunk& c : mp3::chunks(all, "BMP1")) {
            if (mp3::get16(all, c.at) == texture) {
                palette = mp3::get16(all, c.at + 9);
            }
        }

        Bytes out(peach.begin(), peach.begin() + mp3::MODEL_HEADER);
        for (const mp3::Chunk& c : mp3::chunks(all, "")) {
            const std::string_view kind((const char*)&peach[c.at - 8], 4);
            if ((kind == "BMP1" && mp3::get16(all, c.at) != texture) || (kind == "PAL1" && mp3::get16(all, c.at) != palette)) {
                continue;
            }
            const size_t at = out.size() + 8;
            out.insert(out.end(), peach.begin() + (c.at - 8), peach.begin() + (c.at + c.size));
            out.resize(at + c.size + (c.size & 1));
            if (kind == "ATR1") { // every one the crown's, since a texture that isn't there can't be looked for
                for (size_t i = 0, p = at + 2; i < mp3::get16(out, at); i++, p += 2 + mp3::get16(out, p)) {
                    set16(out, p + 10, texture);
                }
            } else if (kind == "OBJ1") {
                for (size_t i = 0, p = at + 4; i < mp3::get16(out, at); i++, p += 2 + mp3::get16(out, p)) {
                    if (out[p + 2] != mp3::MESH) {
                        continue;
                    }
                    const uint32_t first = mp3::get16(out, p + 6), count = mp3::get16(out, p + 8);
                    const bool head = first <= CROWN_FACES && first + count >= CROWN_FACES + CROWN_COUNT;
                    set16(out, p + 6, head ? CROWN_FACES : 0);
                    set16(out, p + 8, head ? CROWN_COUNT : 0);
                }
            }
        }
        set16(out, 4, (uint32_t)(out.size() - 8) >> 16);
        set16(out, 6, (uint32_t)(out.size() - 8));
        return out;
    }

    // All that is green of it gold, as light as it was; the star gold on red; and the crown.
    Bytes winner_bank(Bytes model, const Bytes& peach) {
        Picture cap = mp3::read_texture(model, CAP_TEXTURE);
        for (uint32_t& c : cap.rgba) {
            if (cap_green(c)) {
                const float light = std::min(1.0f, ((c >> 16 & 255) - 60) / 155.0f); // 0.1 at the darkest
                c = rgb(150 + 105 * light, 78 + 126 * light, 4 + 36 * light);
            }
        }
        model = mp3::with_texture(model, CAP_TEXTURE, cap);
        Picture star = mp3::read_texture(model, STAR_TEXTURE);
        for (uint32_t& c : star.rgba) {
            const int r = c >> 24, g = c >> 16 & 255, b = c >> 8 & 255;
            if ((c & 255) == 0) {
                continue;
            }
            const float light = std::max({ r, g, b }) / 255.0f;
            if (r > b + 40) { // the disc
                c = (rgb(214 * light, 32 * light, 44 * light) & ~255u) | (c & 255);
            } else if (b > r + 20) { // the star
                c = (rgb(255 * std::min(1.0f, light * 2), 214 * std::min(1.0f, light * 2), 52 * light) & ~255u) | (c & 255);
            }
        }
        model = mp3::with_texture(model, STAR_TEXTURE, star);

        const Bytes crown = only_crown(peach);
        const std::vector<std::array<float, 3>> points = crown.empty() ? std::vector<std::array<float, 3>>{}
            : mp3::points_of(crown, { CROWN_FACES, CROWN_COUNT });
        if (points.empty()) {
            return model;
        }
        mp3::Joint upright;
        upright.turn = { CROWN_TILT, 0, 0 };
        const mp3::Placed turned = mp3::place({ upright })[0];
        // Its middle and its foot, so turned.
        std::array<float, 3> low{ 1e9f, 1e9f, 1e9f }, high{ -1e9f, -1e9f, -1e9f };
        for (const std::array<float, 3>& p : points) {
            for (int j = 0; j < 3; j++) {
                const float at = p[0] * turned.turn[0][j] + p[1] * turned.turn[1][j] + p[2] * turned.turn[2][j];
                low[j] = std::min(low[j], at);
                high[j] = std::max(high[j], at);
            }
        }
        const size_t joints = mp3::read_joints(crown).size();
        if (joints <= HEAD_JOINT) {
            return model;
        }
        const std::span<const uint8_t> file(model);
        float unit;
        const uint32_t scale = mp3::get32(mp3::chunk(file, "VTX1"), 4);
        std::memcpy(&unit, &scale, 4);
        mp3::Graft graft;
        graft.model = crown;
        graft.joints.assign(joints, turned);
        graft.shown.assign(joints, false);
        graft.shown[HEAD_JOINT] = true;
        graft.from = { (low[0] + high[0]) / 2, low[1], (low[2] + high[2]) / 2 };
        graft.to = { 0, CROWN_FOOT * unit, 0 };
        graft.size = CROWN_SIZE;
        return mp3::grafted(model, { STAR_END - 1, 0 }, graft);
    }

    Bytes make_model(const Bytes& rom, int special) {
        const mainfs::Reader read = mainfs::viewed(rom);
        const Bytes box = mainfs::file(read, MP1_FS, BANKS,
            special == LUCKY ? LUCKY_BOX : special == CASINO ? CASINO_BOX : PLAIN_BOX);
        if (mp3::chunks(box, "FAC1").empty()) {
            return {};
        }
        return special == PLAYER ? player_bank(box)
            : special == WINNER ? winner_bank(box, mainfs::file(read, MP1_FS, PEACHES, PEACH)) : box;
    }

    // The model with one joint that all its meshes hang on, for mp3::draw_model, which has them by their joints; and its
    // base in one colour of its own. That is gold as MP3 lights it, but in a white texture, which draw_model shows.
    Bytes with_joint(const Bytes& model) {
        Bytes out(model.begin(), model.begin() + mp3::MODEL_HEADER);
        for (const mp3::Chunk& c : mp3::chunks(model, "")) {
            const size_t at = out.size() + 8;
            out.insert(out.end(), model.begin() + (c.at - 8), model.begin() + (c.at + c.size));
            if (std::memcmp(&model[c.at - 8], "OBJ1", 4) == 0) {
                const uint32_t count = mp3::get16(out, at);
                Bytes meshes;
                for (size_t i = 0, p = at + 4; i < count && p + 5 <= out.size(); i++, p += 2 + mp3::get16(out, p)) {
                    if (out[p + 2] == mp3::MESH) {
                        meshes.insert(meshes.end(), { out[p + 3], out[p + 4] });
                    }
                }
                Bytes joint(7 + meshes.size() + 36);
                set16(joint, 0, (uint32_t)joint.size() - 2);
                joint[2] = mp3::JOINT;
                set16(joint, 3, 0x7FFF);
                set16(joint, 5, (uint32_t)meshes.size() / 2);
                std::copy(meshes.begin(), meshes.end(), joint.begin() + 7);
                for (int k = 6; k < 9; k++) {
                    set_float(joint, 7 + meshes.size() + 4 * k, 1.0f);
                }
                out.insert(out.end(), joint.begin(), joint.end());
                set16(out, at, count + 1);
                set16(out, at - 4, (uint32_t)(out.size() - at) >> 16);
                set16(out, at - 2, (uint32_t)(out.size() - at));
            }
            out.resize(out.size() + ((out.size() - at) & 1));
        }
        const std::vector<mp3::Chunk> faces = mp3::chunks(out, "FAC1"), materials = mp3::chunks(out, "MAT1"),
                                      colours = mp3::chunks(out, "COL1");
        if (!faces.empty() && !materials.empty() && !colours.empty()) {
            const size_t material = materials[0].at + 2 + 12 * BASE_MATERIAL;
            const size_t dark = colours[0].at + 2 + 4 * mp3::get16(out, material);
            const size_t light = colours[0].at + 2 + 4 * mp3::get16(out, material + 2);
            for (int k = 0; k < 3 && std::max(dark, light) + 4 <= out.size(); k++) {
                out[dark + k] = (uint8_t)((out[dark + k] + 2 * out[light + k]) / 3);
            }
            for (uint32_t start : mp3::faces_of(std::span<const uint8_t>(out).subspan(faces[0].at, faces[0].size))) {
                const size_t tail = faces[0].at + start + 1 + mp3::CORNER * mp3::corners_of(mp3::get8(out, faces[0].at + start));
                if (mp3::get16(out, tail) == BASE_MATERIAL) {
                    set16(out, tail + 2, 0xFFFF);
                }
            }
        }
        set16(out, 4, (uint32_t)(out.size() - 8) >> 16);
        set16(out, 6, (uint32_t)(out.size() - 8));
        return out;
    }

    // Its picture, `size` pixels each way, as MP3 reads a 32-bit one: it is on nothing, but MP3 draws a pixel whole
    // whatever its alpha, so its edge is half the sheet's own colour.
    Picture make_icon(const Bytes& model, int size) {
        static constexpr float SHEET[3] = { 0, 56, 6 };
        const Bytes jointed = with_joint(model);
        mp3::Joint front;
        front.turn = { 0, -25, 0 }; // draw_model looks from the side
        Picture icon = mp3::draw_model(jointed, { front }, -1, size, size);
        for (uint32_t& c : icon.rgba) {
            const float a = (c & 255) / 255.0f;
            c = a < 0.25f ? 0 : rgb((c >> 24) * a + SHEET[0] * (1 - a), (c >> 16 & 255) * a + SHEET[1] * (1 - a),
                (c >> 8 & 255) * a + SHEET[2] * (1 - a));
        }
        return icon;
    }

    const Bytes& model_of(int special) {
        static Bytes models[SPECIALS];
        if (special < 0 || special >= SPECIALS) {
            static const Bytes none;
            return none;
        }
        if (models[special].empty()) {
            models[special] = make_model(combined_boards_guest_rom(combined_roms::MP1), special);
        }
        return models[special];
    }

    // The file at dst, unless that is 0, and its size.
    void give(uint8_t* rdram, recomp_context* ctx, gpr dst, const Bytes& file) {
        ctx->r2 = (gpr)(int32_t)file.size();
        for (size_t i = 0; (uint32_t)dst != 0 && i < file.size(); i++) {
            MEM_B(i, dst) = (int8_t)file[i];
        }
    }
}

// combined_bank_model(special, dst), a native at 0x8F00101C: a special bank's model file, unpacked. Its size in bytes, 0
// where there is none; dst 0: the size alone, to allocate.
extern "C" void combined_bank_model(uint8_t* rdram, recomp_context* ctx) {
    give(rdram, ctx, ctx->r5, model_of((int32_t)ctx->r4));
}

// combined_bank_icon(special, dst, size), a native at 0x8F001020: the same for its picture, an MP3 sprite file of `size`
// pixels each way.
extern "C" void combined_bank_icon(uint8_t* rdram, recomp_context* ctx) {
    const Bytes& model = model_of((int32_t)ctx->r4);
    const Picture icon = model.empty() ? Picture() : make_icon(model, std::clamp((int)(int32_t)ctx->r6, 8, 128));
    Bytes rgba, file;
    for (uint32_t c : icon.rgba) {
        rgba.insert(rgba.end(), { (uint8_t)(c >> 24), (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c });
    }
    if (!rgba.empty()) {
        file = mainfs::sprite_file(icon.w, icon.h, rgba);
    }
    give(rdram, ctx, ctx->r5, file);
}
