#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "recolour.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/same_math.h"

// A model file (FORM) by its meshes, for src/yoshi.cpp and src/character_colours.cpp: which of them each texel of a
// texture is on, so that two pieces of one colour, as a cap and a shirt or a shoe and a saddle, can be told apart.
namespace recolour {
    struct Chunk { uint32_t tag; std::span<uint8_t> data; };
    constexpr uint32_t STRG = 0x53545247, BMP1 = 0x424D5031, PAL1 = 0x50414C31, COL1 = 0x434F4C31, MAT1 = 0x4D415431, MODE = 0x4D4F4445,
        ATR1 = 0x41545231, FAC1 = 0x46414331, OBJ1 = 0x4F424A31, VTX1 = 0x56545831;

    inline float f32(std::span<const uint8_t> d, size_t at) {
        const uint32_t v = u32(d, at);
        float f;
        memcpy(&f, &v, 4);
        return std::isfinite(f) ? f : 0;
    }

    // A texture of a model's that is somebody's.
    struct Texture {
        uint16_t id; size_t w, h; std::span<uint8_t> pixels; int bits; uint16_t palette;
        std::vector<uint8_t> on; // the places' meshes it is on, texel by texel
        bool face = false;
    };

    // A model's meshes and their faces, each with the place it is, a bit its user gives it.
    struct Meshes {
        struct Face { uint8_t place; size_t at; int corners; bool body; };
        struct Mesh { std::string_view name; size_t first, count; };
        std::vector<Face> all;
        std::vector<Mesh> meshes;
        std::span<uint8_t> faces;
        std::span<const uint8_t> attributes, materials, vertices;
        std::vector<size_t> at; // where each face starts
        bool flipped = false; // an older kind of model, whose textures lie bottom up

        Meshes(const std::vector<Chunk>& chunks, const std::vector<std::string_view>& names) {
            std::span<const uint8_t> objects;
            for (const Chunk& c : chunks) {
                if (c.tag == OBJ1) { objects = c.data; }
                else if (c.tag == FAC1) { faces = c.data; }
                else if (c.tag == ATR1) { attributes = c.data; }
                else if (c.tag == MAT1) { materials = c.data; }
                else if (c.tag == VTX1) { vertices = c.data; }
                else if (c.tag == MODE) { flipped = u16(c.data, 2) == 0x1F4; }
            }
            for (size_t p = 7; at.size() < u16(faces, 0) && p + 2 <= faces.size();) {
                const size_t size = 2 + 12 * (faces[p + 1] == 0x35 ? 4 : 3) + 4;
                if (p + size > faces.size()) {
                    break;
                }
                at.push_back(p);
                p += size;
            }
            for (size_t i = 0, p = 5; i < u16(objects, 0) && p + 9 <= objects.size(); i++, p += 2 + objects[p]) {
                if (objects[p + 1] == 0x3A && u16(objects, p + 2) < names.size()) {
                    meshes.push_back({ names[u16(objects, p + 2)], u16(objects, p + 5), u16(objects, p + 7) });
                }
            }
        }
        // Gives each mesh's faces their place, `place_of` it, and whether it is a part of a character, `body_of` it.
        void place(auto&& place_of, auto&& body_of) {
            all.clear();
            for (const Mesh& m : meshes) {
                const uint8_t place = place_of(m);
                const bool body = body_of(m);
                for (size_t f = m.first; f < m.first + m.count && f < at.size(); f++) {
                    all.push_back({ place, at[f], faces[at[f] + 1] == 0x35 ? 4 : 3, body });
                }
            }
        }
        // Whether a face of `m` has a texture `is` says yes to.
        bool shows(const Mesh& m, auto&& is) const {
            for (size_t f = m.first; f < m.first + m.count && f < at.size(); f++) {
                if (is(texture(attribute({ 0, at[f], faces[at[f] + 1] == 0x35 ? 4 : 3, false })))) {
                    return true;
                }
            }
            return false;
        }
        size_t material_at(const Face& f) const { return f.at + 2 + 12 * f.corners; }
        uint16_t attribute(const Face& f) const { return u16(faces, material_at(f) + 2); }
        // The texture an attribute has, 0xFFFF for none.
        uint16_t texture(uint16_t attribute) const {
            const size_t at = 2 + 13 * (size_t)attribute + 10;
            return attribute == 0xFFFF || at + 2 > attributes.size() ? 0xFFFF : u16(attributes, at);
        }
        // Each texel of `t` that `f`, a face of it, shows, and `edge` of it around.
        void texels(const Face& f, const Texture& t, float edge, auto&& each) const {
            // Past an edge a texture goes on as its last row or column (0x2E), or starts again.
            const size_t how = 2 + 13 * (size_t)attribute(f) + 5;
            const bool holds_x = how < attributes.size() && attributes[how] == 0x2E,
                holds_y = how + 1 < attributes.size() && attributes[how + 1] == 0x2E;
            const float w = (float)t.w, h = (float)t.h;
            const int tw = (int)t.w, th = (int)t.h;
            float x[4], y[4];
            for (int k = 0; k < f.corners; k++) {
                x[k] = f32(faces, f.at + 2 + 12 * k + 4) * w;
                y[k] = f32(faces, f.at + 2 + 12 * k + 8) * h;
                y[k] = flipped ? h - y[k] : y[k];
            }
            for (int n = 0; n < f.corners - 2; n++) {
                const float x0 = x[0], y0 = y[0], x1 = x[n + 1], y1 = y[n + 1], x2 = x[n + 2], y2 = y[n + 2];
                const float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
                const float left = std::min({ x0, x1, x2 }), right = std::max({ x0, x1, x2 }), top = std::min({ y0, y1, y2 }),
                    bottom = std::max({ y0, y1, y2 });
                if (right - left > 400 || bottom - top > 400 || std::abs(left) > 1e6f || std::abs(top) > 1e6f) {
                    continue;
                }
                const auto texel = [&](int px, int py) {
                    const int x = holds_x ? std::clamp(px, 0, tw - 1) : (px % tw + tw) % tw;
                    const int y = holds_y ? std::clamp(py, 0, th - 1) : (py % th + th) % th;
                    each((size_t)y * tw + x);
                };
                bool any = false;
                for (int py = (int)std::floor(top) - 1; std::abs(area) > 1e-6f && py <= (int)bottom + 1; py++) {
                    for (int px = (int)std::floor(left) - 1; px <= (int)right + 1; px++) {
                        const float cx = px + 0.5f, cy = py + 0.5f;
                        const float a = ((cx - x0) * (y2 - y0) - (x2 - x0) * (cy - y0)) / area;
                        const float b = ((x1 - x0) * (cy - y0) - (cx - x0) * (y1 - y0)) / area;
                        if (a > -edge && b > -edge && 1 - a - b > -edge) {
                            texel(px, py);
                            any = true;
                        }
                    }
                }
                if (!any) { // smaller than a texel, or all on a line: its corners
                    for (const auto& [cx, cy] : { std::pair{ x0, y0 }, { x1, y1 }, { x2, y2 } }) {
                        texel((int)std::floor(cx), (int)std::floor(cy));
                    }
                }
            }
        }
        template <typename T>
        T* of(const Face& f, std::vector<T>& textures) const {
            const uint16_t id = texture(attribute(f));
            const auto t = std::find_if(textures.begin(), textures.end(), [&](const T& t) { return t.id == id; });
            return id == 0xFFFF || t == textures.end() ? nullptr : &*t;
        }
        // Which places' meshes the textures are on, and the plain colours.
        template <typename T>
        void find_places(std::vector<T>& textures, std::vector<uint8_t>& plain) const {
            for (T& t : textures) {
                std::fill(t.on.begin(), t.on.end(), (uint8_t)0);
            }
            for (const Face& f : all) {
                if (T* t = of(f, textures)) {
                    texels(f, *t, 0.03f, [&](size_t i) { t->on[i] |= f.place; });
                }
                else if (const size_t m = 2 + 12 * (size_t)u16(faces, material_at(f)); f.body && attribute(f) == 0xFFFF
                        && m + 4 <= materials.size()) {
                    for (int k = 0; k < 2; k++) { // its ambient colour and its diffuse one
                        if (const uint16_t colour = u16(materials, m + 2 * k); colour < plain.size()) {
                            plain[colour] |= f.place;
                        }
                    }
                }
            }
        }
        // A texel no mesh shows is still blended into those it is beside, as the game smooths a texture: a forearm on a spot of
        // two texels fades into the ones around it. So it is of its neighbours' place, where they are all of one.
        template <typename T>
        static void spread(std::vector<T>& textures) {
            for (T& t : textures) {
                const std::vector<uint8_t> shown = t.on;
                for (size_t i = 0; i < shown.size(); i++) {
                    uint8_t beside = 0;
                    const size_t x = i % t.w, y = i / t.w;
                    for (size_t v = y - (y > 0); shown[i] == 0 && v <= std::min(y + 1, t.h - 1); v++) {
                        for (size_t u = x - (x > 0); u <= std::min(x + 1, t.w - 1); u++) {
                            beside |= shown[v * t.w + u];
                        }
                    }
                    if (std::has_single_bit(beside)) {
                        t.on[i] = beside;
                    }
                }
            }
        }
        // How much each texel of the textures is seen, next to nothing where no face shows it: the root of the surface it
        // covers, so that a few texels on a large face count, and so do a large face's many.
        template <typename T>
        std::vector<std::vector<float>> seen(std::vector<T>& textures) const {
            std::vector<std::vector<float>> area;
            for (const T& t : textures) {
                area.emplace_back(t.w * t.h, 0.01f);
            }
            for (const Face& f : all) {
                const T* t = of(f, textures);
                if (t == nullptr) {
                    continue;
                }
                const auto along = [&](int from, int to, int axis) { // of the edge between two corners
                    const auto at = [&](int k) { return (float)(int16_t)u16(vertices, 8 + 9 * (size_t)u16(faces, f.at + 2 + 12 * k) + 2 * axis); };
                    return at(to) - at(from);
                };
                float size = 0;
                for (int n = 1; n < f.corners - 1; n++) {
                    const float ax = along(0, n, 0), ay = along(0, n, 1), az = along(0, n, 2), bx = along(0, n + 1, 0),
                        by = along(0, n + 1, 1), bz = along(0, n + 1, 2);
                    size += mp::same_math::hypot(ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx) / 2;
                }
                int count = 0;
                texels(f, *t, 0, [&](size_t) { count++; });
                texels(f, *t, 0, [&](size_t i) { area[t - textures.data()][i] += size / count; });
            }
            for (std::vector<float>& t : area) {
                std::ranges::transform(t, t.begin(), [](float a) { return std::sqrt(a); });
            }
            return area;
        }
        // A sleeve often shows the very texels the cap does, both being of one colour. For a look that has them differ, such
        // faces, plain ones of that colour, are put on a spot of it that only their own part of the body shows, the nearest
        // to their own shade: in a texture of that part alone if there is one, as a cap's may have too few colours for one
        // more. `piece` tells how much of a texel is the cap or the shirt, `texel` its colour, and `reach` how many texels apart
        // the two parts are kept.
        template <typename T>
        void part(std::vector<T>& textures, uint8_t place, size_t reach, auto&& piece, auto&& texel) {
            struct Sheet { std::vector<float> piece, light; std::vector<std::pair<size_t, int>> spots; uint16_t attribute = 0xFFFF; bool both = false; };
            std::vector<Sheet> sheets;
            // Whether another part's meshes show that colour here or within `reach`: at a face's edge the game shows the texels
            // past it too, and one between the two that no mesh shows can only have one of their colours.
            const auto beside = [&](const T& t, const Sheet& s, size_t i) {
                const size_t x = i % t.w, y = i / t.w;
                for (size_t v = y - std::min(y, reach); v <= std::min(y + reach, t.h - 1); v++) {
                    for (size_t u = x - std::min(x, reach); u <= std::min(x + reach, t.w - 1); u++) {
                        if (const size_t k = v * t.w + u; (t.on[k] & ~place) != 0 && s.piece[k] > 0.5f) {
                            return true;
                        }
                    }
                }
                return false;
            };
            const auto around = [](const T& t, size_t i) {
                return std::array{ i - t.w - 1, i - t.w, i - t.w + 1, i - 1, i, i + 1, i + t.w - 1, i + t.w, i + t.w + 1 };
            };
            for (const T& t : textures) {
                Sheet& s = sheets.emplace_back();
                for (size_t i = 0; i < t.on.size(); i++) {
                    const Rgb c = texel(t, i);
                    s.piece.push_back(piece(t, i));
                    s.light.push_back(std::max({ c.c[0], c.c[1], c.c[2] }));
                    s.both = s.both || (t.on[i] & ~place) != 0;
                }
                for (uint16_t a = 0; a < u16(attributes, 0) && s.attribute == 0xFFFF; a++) {
                    s.attribute = texture(a) == t.id ? a : 0xFFFF;
                }
                for (size_t y = 1; !t.face && s.attribute != 0xFFFF && y + 1 < t.h; y++) {
                    for (size_t x = 1; x + 1 < t.w; x++) {
                        const auto near = around(t, y * t.w + x);
                        if (std::ranges::all_of(near, [&](size_t i) { return (t.on[i] & ~place) == 0 && s.piece[i] >= 0.9f; })) {
                            const int shown = (int)std::ranges::count_if(near, [&](size_t i) { return t.on[i] != 0; });
                            s.spots.push_back({ y * t.w + x, beside(t, s, y * t.w + x) ? 1000 : 9 - shown });
                        }
                    }
                }
            }
            const auto apart = std::ranges::find_if(sheets, [](const Sheet& s) { return !s.both && !s.spots.empty(); });
            const auto any = std::ranges::find_if(sheets, [](const Sheet& s) { return !s.spots.empty(); });
            for (const Face& f : all) {
                T* t = of(f, textures);
                if (f.place != place || t == nullptr || any == sheets.end() || !sheets[t - textures.data()].both) {
                    continue;
                }
                const Sheet& own = sheets[t - textures.data()];
                int shown = 0, its = 0, shared = 0;
                float light = 0;
                texels(f, *t, 0, [&](size_t i) {
                    shown++;
                    if (own.piece[i] > 0.5f) {
                        its++;
                        light += own.light[i];
                        shared += beside(*t, own, i);
                    }
                });
                if ((shared == 0 && apart == sheets.end()) || its < 0.95f * shown || its == 0) {
                    continue;
                }
                light /= its;
                const Sheet& to = apart != sheets.end() ? *apart : own.spots.empty() ? *any : own;
                const T& sheet = textures[&to - sheets.data()];
                size_t spot = 0;
                float least = 1e9f;
                for (const auto& [at, worse] : to.spots) {
                    float off = (float)worse;
                    for (size_t i : around(sheet, at)) {
                        off += std::abs(to.light[i] - light);
                    }
                    if (off < least) {
                        least = off;
                        spot = at;
                    }
                }
                const float u = (spot % sheet.w + 0.5f) / sheet.w, v = (spot / sheet.w + 0.5f) / sheet.h;
                const auto put = [&](size_t at, uint32_t v, int bytes) {
                    for (int i = 0; i < bytes; i++) {
                        faces[at + i] = (uint8_t)(v >> 8 * (bytes - 1 - i));
                    }
                };
                for (int k = 0; k < f.corners; k++) {
                    put(f.at + 2 + 12 * k + 4, std::bit_cast<uint32_t>(u), 4);
                    put(f.at + 2 + 12 * k + 8, std::bit_cast<uint32_t>(flipped ? 1 - v : v), 4);
                }
                if (&to != &own) {
                    put(material_at(f) + 2, to.attribute, 2);
                }
            }
        }
    };
}
