// Yoshi in another colour, bought at the coin bank (docs/decisions.md, 89). Every file the three games read from their
// ROMs is unpacked by one function of theirs, and their patches (mp1-patches/character_colours.c and its fellows) hand
// each to combined_character_file once it is: what is Yoshi's in it is recoloured where it lies, before the game has seen it. So a
// colour is on his models, his icons and portraits, in every scene and with any costume of MP2's, and no scene has to
// know. A board outfit (src/costumes.cpp's combined_outfit) has a colour of its own for him: its model is left as it is, and
// his pictures are in it (combined_yoshi_repaint).
//
// Only colours change, in palettes, in a model's own colours and in pixels, never a size, a name or an attribute (MP3
// looks up every texture a model's attributes name, and hangs on one that isn't there); where his shoes show the very
// texels his saddle or his spines do, some faces show others of the same red. His models are known by their
// textures' names; pictures, and the models without his name, by their contents (yoshi_files.h).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <vector>

#include "model_meshes.h"
#include "recolour.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/same_math.h"
#include "yoshi.h"
#include "yoshi_files.h"

namespace {
    using namespace recolour;

    struct Colour { uint8_t skin[3], shoes[3]; float lift; };
    // The skin, the shoes, and how much a light skin's shades are lifted: a white one's as dark as the green's would be
    // dirt. His mouth, his saddle and his spines stay red, as they are on the Yoshis of every colour.
    constexpr Colour COLOURS[COMBINED_YOSHIS] = {
        { { 225, 30, 30 }, { 40, 80, 230 }, 1.0f },     // Red, blue
        { { 90, 200, 250 }, { 140, 60, 200 }, 0.8f },   // Light Blue, purple
        { { 255, 130, 185 }, { 255, 210, 30 }, 0.8f },  // Pink, yellow
        { { 35, 75, 220 }, { 255, 120, 180 }, 1.0f },   // Blue, pink
        { { 250, 210, 30 }, { 30, 165, 50 }, 0.8f },    // Yellow, green
        { { 140, 85, 40 }, { 245, 225, 185 }, 1.0f },   // Brown, creamy beige
        { { 250, 130, 25 }, { 30, 45, 140 }, 0.9f },    // Orange, dark blue
        { { 130, 60, 190 }, { 230, 40, 160 }, 1.0f },   // Purple, magenta
        { { 50, 50, 58 }, { 235, 235, 235 }, 1.0f },    // Black, white
        { { 226, 228, 236 }, { 110, 200, 250 }, 0.6f }, // White, light blue
    };

    // What is taken for his: the skin's greens, or all of the greens of a thing that is his (a car, a shell); the reds.
    enum Greens { SKIN, THING };

    // A colour of his in `to`. Each is taken as a grey with a colour over it: the grey stays and the colour becomes the
    // new one, as strong as it was, so a shade stays a shade, a shine a shine, and an edge that fades into white fades.
    Rgb turned(const Rgb& was, const Colour& to, Greens greens, bool reds) {
        const auto [r, g, b] = was.c;
        const float hi = std::max({ r, g, b }), lo = std::min({ r, g, b }), chroma = hi - lo;
        if (chroma < 8) {
            return was;
        }
        const float hue = hi == g ? 120 + 60 * (b - r) / chroma : hi == r ? 60 * (g - b) / chroma : 240 + 60 * (r - g) / chroma;
        const float solid = ramp(chroma / hi, 0.12f, 0.3f);
        const float skin = solid * (greens == SKIN ? ramp(hue, 62, 76) * ramp(hue, 160, 148) : ramp(hue, 62, 76) * ramp(hue, 178, 168));
        const float shoe = reds ? solid * ramp(hue, -30, -20) * ramp(hue, 17, 13) : 0;
        const float part = std::max(skin, shoe);
        if (part <= 0) {
            return was;
        }
        const uint8_t* new_colour = shoe > skin ? to.shoes : to.skin;
        // His flat skin is (0, 155, 0), in some models (0, 180, 0), his shoes (251, 0, 0).
        const float strength = shoe > skin ? chroma / 251 : mp::same_math::pow(chroma / 160, to.lift);
        Rgb out;
        for (int i = 0; i < 3; i++) {
            const float c = std::min(255.0f, lo + new_colour[i] * strength);
            out.c[i] = was.c[i] + (c - was.c[i]) * part;
        }
        return out;
    }

    // Whether a texture is his, by its name.
    bool his_texture(std::string_view name) {
        if (name.starts_with("c003t004") || name.starts_with("c003t005") || name.starts_with("c003t006")
            || name.starts_with("c003t007") || name.starts_with("c003_sita") || name.starts_with("kao_")) {
            return false; // MP1's blue and pink Yoshis and the one of its tongue minigame, who are others, a face of stone
        }
        for (std::string_view his : { "c003", "yo05", "yo_pin", "yosi_", "Y_me", "143y2_shell", "c321n_0", "m235_boat004", "m227_Ky4" }) {
            if (name.starts_with(his)) {
                return true;
            }
        }
        return name.find("yoshi") != name.npos;
    }
    // Whether one of those is a car's or a boat's, whose green goes further than his skin's.
    bool vehicle_texture(std::string_view name) { return name.find("car_") != name.npos || name.find("boat") != name.npos; }
    // Whether a texture is another character's face, in a model with all of theirs.
    bool others_texture(std::string_view name) { return name.starts_with("mario") || name.starts_with("wario"); }

    // Whether a texture is a small drawing of all of him, on a flat model, whose reds from this part of its height down
    // are his shoes.
    constexpr float DRAWN_SHOES = 0.58f;
    bool drawn_texture(std::string_view name) {
        return name.starts_with("c003b_") || name.starts_with("w1_yoshi") || name.starts_with("w2_yoshi")
            || name.starts_with("n_yoshi") || name.starts_with("kuppa_yoshi");
    }

    // What a mesh of his is: his shoes are the ends of his legs, ll2_7 and ll2_9 in all of his models that have them.
    enum Place : uint8_t { REST = 1, SHOES = 2 };
    uint8_t mesh_place(std::string_view name) { return name.find("ll2_") != name.npos ? SHOES : REST; }

    // One of MP2's models has his shoes in his body's mesh: its faces on the sheet's lower left corner, where they are drawn.
    void joined_shoes(Meshes& meshes, const std::vector<std::string_view>& names) {
        if (std::any_of(meshes.all.begin(), meshes.all.end(), [](const Meshes::Face& f) { return f.place == SHOES; })) {
            return;
        }
        size_t face = 0;
        for (const Meshes::Mesh& m : meshes.meshes) {
            for (size_t n = m.first; n < m.first + m.count && n < meshes.at.size(); n++) {
                Meshes::Face& f = meshes.all[face++]; // as Meshes::place lists them
                const uint16_t t = meshes.texture(meshes.attribute(f));
                bool there = m.name.find("yoshi_body") != m.name.npos && t < names.size() && names[t] == "c003n_1_DEF";
                for (int k = 0; k < f.corners; k++) {
                    const size_t corner = f.at + 2 + 12 * (size_t)k;
                    there = there && f32(meshes.faces, corner + 4) < 0.1f && f32(meshes.faces, corner + 8) > 0.8f;
                }
                f.place = there ? SHOES : REST;
            }
        }
    }

    // How much of a colour is his shoes' red.
    float red(const Rgb& c) {
        const auto [r, g, b] = c.c;
        const float lo = std::min(g, b), chroma = r - lo;
        if (chroma < 8 || r < std::max(g, b)) {
            return 0;
        }
        const float hue = 60 * (g - b) / chroma;
        return ramp(chroma / r, 0.12f, 0.3f) * ramp(hue, -30, -20) * ramp(hue, 17, 13);
    }

    // The faces of his shoes without a texture, whose red the others' may share: they get a material of their own, one no
    // face has or whose faces look the same in another, with colours no other has. Then those colours, his shoes' alone.
    std::vector<uint16_t> plain_shoes(const Meshes& meshes, std::span<uint8_t> materials, std::span<uint8_t> colours) {
        const size_t count = std::min<size_t>(u16(materials, 0), (materials.size() - std::min<size_t>(2, materials.size())) / 12);
        const size_t inks = std::min<size_t>(u16(colours, 0), (colours.size() - std::min<size_t>(2, colours.size())) / 4);
        const auto ink = [&](size_t material, int k) { return u16(materials, 2 + 12 * material + 2 * k); }; // ambient, diffuse, specular
        const auto rgb = [&](uint16_t i) { return i < inks ? Rgba32::read(&colours[2 + 4 * i]) : Rgb{}; };
        const auto put = [](std::span<uint8_t> d, size_t at, uint16_t v) { d[at] = (uint8_t)(v >> 8), d[at + 1] = (uint8_t)v; };
        std::vector<uint8_t> on(count);
        for (const Meshes::Face& f : meshes.all) {
            if (const uint16_t m = u16(meshes.faces, meshes.material_at(f)); m < count) {
                on[m] |= f.place == SHOES && meshes.attribute(f) == 0xFFFF && red(rgb(ink(m, 1))) > 0.5f ? SHOES : REST;
            }
        }
        for (size_t m = 0; m < count; m++) {
            if (on[m] != (REST | SHOES)) {
                continue;
            }
            const auto change = [&](size_t from, size_t to, uint8_t places) {
                for (const Meshes::Face& f : meshes.all) {
                    if (u16(meshes.faces, meshes.material_at(f)) == from && (f.place & places) != 0
                            && (places != SHOES || meshes.attribute(f) == 0xFFFF)) {
                        put(meshes.faces, meshes.material_at(f), (uint16_t)to);
                    }
                }
            };
            const auto alike = [&](size_t a, size_t b) {
                for (int k = 0; k < 3; k++) {
                    const Rgb x = rgb(ink(a, k)), y = rgb(ink(b, k));
                    if (std::abs(x.c[0] - y.c[0]) + std::abs(x.c[1] - y.c[1]) + std::abs(x.c[2] - y.c[2]) > 6) {
                        return false;
                    }
                }
                return memcmp(&materials[2 + 12 * a + 6], &materials[2 + 12 * b + 6], 6) == 0;
            };
            size_t spare = count;
            for (size_t k = 0; k < count && spare == count; k++) {
                for (size_t other = 0; other < count && spare == count && k != m; other++) {
                    if (on[k] == 0 || (other != k && other != m && (on[k] | on[other]) == REST && alike(k, other))) {
                        change(k, other, REST | SHOES);
                        spare = k;
                    }
                }
            }
            if (spare == count) {
                continue;
            }
            std::vector<uint16_t> free;
            for (uint16_t i = 0; i < inks; i++) {
                bool used = false;
                for (size_t k = 0; k < count; k++) {
                    used = used || (k != spare && (ink(k, 0) == i || ink(k, 1) == i || ink(k, 2) == i));
                }
                if (!used) {
                    free.push_back(i);
                }
            }
            if (free.size() < 2) {
                continue;
            }
            std::copy_n(&materials[2 + 12 * m], 12, &materials[2 + 12 * spare]);
            for (int k = 0; k < 2; k++) {
                std::copy_n(&colours[2 + 4 * (size_t)ink(m, k)], 4, &colours[2 + 4 * (size_t)free[k]]);
                put(materials, 2 + 12 * spare + 2 * k, free[k]);
            }
            change(m, spare, SHOES);
            on[m] = REST;
            on[spare] = SHOES;
        }
        std::vector<uint16_t> shoes;
        for (size_t m = 0; m < count; m++) {
            for (int k = 0; k < 2 && on[m] == SHOES; k++) {
                bool others = ink(m, k) >= inks;
                for (size_t o = 0; o < count; o++) {
                    others = others || ((on[o] & REST) != 0 && (ink(o, 0) == ink(m, k) || ink(o, 1) == ink(m, k) || ink(o, 2) == ink(m, k)));
                }
                if (!others && std::find(shoes.begin(), shoes.end(), ink(m, k)) == shoes.end()) {
                    shoes.push_back(ink(m, k));
                }
            }
        }
        return shoes;
    }

    bool model(std::span<uint8_t> form, const Colour& to, const yoshi_files::Model* known) {
        std::vector<Chunk> chunks;
        for (size_t at = 12; at + 8 <= form.size();) {
            const size_t size = u32(form, at + 4), data = at + 8;
            if (size > form.size() - data) {
                break;
            }
            chunks.push_back({ u32(form, at), form.subspan(data, size) });
            at = data + size + (size & 1);
        }
        std::vector<std::string_view> names;
        for (const Chunk& c : chunks) {
            const size_t count = c.tag == STRG ? u16(c.data, 0) : 0;
            for (size_t i = 0, p = 2 + count; i < count && 2 + i < c.data.size() && p + c.data[2 + i] <= c.data.size(); i++) {
                names.emplace_back((const char*)c.data.data() + p, c.data[2 + i]);
                p += c.data[2 + i];
            }
        }
        // One in a board outfit, whose textures combined_outfit names "o" and its number.
        if (std::any_of(names.begin(), names.end(), [](std::string_view n) {
                return n.size() > 3 && n[0] == 'o' && n[1] >= '0' && n[1] <= '9' && n.substr(3).find("c003") != n.npos; })) {
            return false;
        }
        // MP2's stand-ins (src/combined.cpp's slot_dirs) have their face named as his in his slot: not green, not his.
        for (const Chunk& t : chunks) {
            const uint16_t id = u16(t.data, 0);
            if (t.tag != BMP1 || id >= names.size() || (names[id] != "c003l_0_DEF" && names[id] != "c003n_0_DEF")) {
                continue;
            }
            for (const Chunk& c : chunks) {
                if (c.tag != PAL1 || u16(c.data, 0) != u16(t.data, 9)) {
                    continue;
                }
                bool green = false;
                for (size_t at = 4; at + 4 <= c.data.size() && !green; at += 4) {
                    const Rgb was = Rgba32::read(&c.data[at]);
                    green = was.c[1] - std::max(was.c[0], was.c[2]) > 60;
                }
                if (!green) {
                    return false;
                }
            }
        }
        const Greens greens = known || std::any_of(names.begin(), names.end(), [](std::string_view n) {
            return his_texture(n) && vehicle_texture(n);
        }) ? THING : SKIN;
        bool changed = false, his = known != nullptr, others = false;
        std::vector<Texture> textures;
        for (const Chunk& t : chunks) {
            const uint16_t id = u16(t.data, 0);
            if (t.tag != BMP1 || t.data.size() <= 17 || id >= names.size()) {
                continue;
            }
            others = others || others_texture(names[id]);
            if (!known && !his_texture(names[id])) {
                continue;
            }
            his = true;
            const size_t w = u16(t.data, 5), h = u16(t.data, 7), bytes = std::min<size_t>(u32(t.data, 13), t.data.size() - 17);
            const int bits = w * h == 0 ? 0 : (int)(bytes * 8 / (w * h));
            if (t.data[3] == 0x28 && (bits == 4 || bits == 8)) {
                textures.push_back({ id, w, h, t.data.subspan(17, bytes), bits, u16(t.data, 9), std::vector<uint8_t>(w * h) });
            }
        }
        if (!his) {
            return false;
        }
        const auto chunk = [&](uint32_t tag) {
            const auto c = std::find_if(chunks.begin(), chunks.end(), [&](const Chunk& c) { return c.tag == tag; });
            return c == chunks.end() ? std::span<uint8_t>{} : c->data;
        };
        const auto palette_of = [&](uint16_t id) {
            const auto p = std::find_if(chunks.begin(), chunks.end(), [&](const Chunk& c) { return c.tag == PAL1 && u16(c.data, 0) == id; });
            return p == chunks.end() || p->data.size() <= 4 ? std::span<uint8_t>{} : p->data;
        };
        const auto texel = [&](const Texture& t, size_t i) {
            const std::span<uint8_t> palette = palette_of(t.palette);
            const size_t at = 4 + 4 * (size_t)Pixels{ t.pixels, t.bits }.get(i);
            return at + 4 <= palette.size() ? Rgba32::read(&palette[at]) : Rgb{};
        };
        const auto redness = [&](const Texture& t, size_t i) { return red(texel(t, i)); };
        Meshes meshes(chunks, names);
        meshes.place([](const Meshes::Mesh& m) { return mesh_place(m.name); }, [](const Meshes::Mesh&) { return true; });
        joined_shoes(meshes, names);
        const bool shoes = !known && std::any_of(meshes.all.begin(), meshes.all.end(), [](const Meshes::Face& f) { return f.place == SHOES; });
        std::vector<uint8_t> none;
        for (Place place : { SHOES, REST }) {
            meshes.find_places(textures, none);
            if (shoes) {
                meshes.part(textures, place, 4, redness, texel);
            }
        }
        meshes.find_places(textures, none);
        // His palettes are full, and the shoes' colour beside the red takes entries of theirs: of the shades seen
        // least, not of the sole's orange, which can be a few texels on a large face.
        const std::vector<std::vector<float>> seen = shoes ? meshes.seen(textures) : std::vector<std::vector<float>>{};
        // The game shows up to two texels past a face's edge: one a corner is on, and the next, blended in. So a texel nothing
        // shows is of the place of the reds nearest it, the shoes' where only theirs are, or where there are none and they
        // are among the nearest.
        for (Texture& t : textures) {
            const std::vector<uint8_t> on = t.on;
            for (size_t i = 0; shoes && i < on.size(); i++) {
                const size_t x = i % t.w, y = i / t.w;
                uint8_t nearest = 0;
                for (size_t far = 1; t.on[i] == 0 && far <= 2; far++) {
                    uint8_t any = 0;
                    for (size_t v = y - std::min(y, far); v <= std::min(y + far, t.h - 1); v++) {
                        for (size_t u = x - std::min(x, far); u <= std::min(x + far, t.w - 1); u++) {
                            const size_t k = v * t.w + u;
                            any |= on[k];
                            t.on[i] |= redness(t, k) > 0.5f ? on[k] : 0;
                        }
                    }
                    nearest = nearest ? nearest : any;
                }
                t.on[i] = t.on[i] ? t.on[i] : (nearest & SHOES) != 0 ? SHOES : nearest;
            }
        }
        for (const Chunk& p : chunks) {
            if (p.tag != PAL1 || p.data.size() <= 4) {
                continue;
            }
            std::vector<Pixels> pixels;
            std::vector<const Texture*> its; // two textures can share a palette
            bool suit = false;
            std::vector<bool> behind; // his face on a minigame's sign, whose ground isn't his
            for (const Texture& t : textures) {
                if (t.palette == u16(p.data, 0)) {
                    pixels.push_back({ t.pixels, t.bits });
                    its.push_back(&t);
                    suit = bowser_suit(names[t.id]);
                    if (names[t.id].starts_with("m227_")) {
                        behind = grounds(t.w, t.h, 2 * t.w + 2, [&](size_t i) { return texel(t, i); });
                    }
                }
            }
            changed = (!pixels.empty() && recolour_pixels<Rgba32>(pixels, p.data.subspan(4), u16(p.data, 2),
                [&](const Rgb& c, size_t part, size_t i) {
                    const Texture& t = *its[part];
                    return (i < behind.size() && behind[i]) || (suit && of_shell(c)) ? c : turned(c, to, greens, !known && (drawn_texture(names[t.id]) ? i / t.w >= DRAWN_SHOES * t.h
                        : i < t.on.size() && t.on[i] == SHOES));
                }, [&](size_t part, size_t i) {
                    const size_t t = its[part] - textures.data();
                    return t < seen.size() && i < seen[t].size() ? seen[t][i] : 1.0f;
                })) || changed;
        }
        // Its own colours, of a model in part or in whole without textures. Its reds are his only on his shoes: else they
        // are something he holds, his saddle or his spines.
        if (const std::span<uint8_t> colours = chunk(COL1); !others) {
            const std::vector<uint16_t> of_shoes = shoes ? plain_shoes(meshes, chunk(MAT1), colours) : std::vector<uint16_t>{};
            for (size_t i = 0; i < u16(colours, 0) && 6 + 4 * i <= colours.size(); i++) {
                uint8_t* at = &colours[2 + 4 * i];
                const Rgb was = Rgba32::read(at);
                const Rgb now = turned(was, to, greens, std::find(of_shoes.begin(), of_shoes.end(), i) != of_shoes.end());
                if (!(now == was)) {
                    Rgba32::write(at, now);
                    changed = true;
                }
            }
        }
        return changed;
    }

    // Pictures: 0x20, then at 8 the pixels' place, 0xC the palette's, 0x10 the frames' count, 0x14 the size, 0x19 the bits
    // a pixel, 0x1A the palette's colours. One of several frames has a table of them at 0x20: a place and a size each.
    bool picture(std::span<uint8_t> f, const Colour& to) {
        const int frames = u16(f, 0x10), bits = f[0x19], colours = f[0x1A];
        const size_t palette = u32(f, 0xC);
        const auto known = std::find_if(std::begin(yoshi_files::PICTURES), std::end(yoshi_files::PICTURES),
            [&, h = uint32_t(0), done = false](const yoshi_files::Picture& p) mutable {
                if (p.size != f.size()) {
                    return false;
                }
                h = done ? h : hash(f);
                done = true;
                return p.hash == h;
            });
        if (known != std::end(yoshi_files::PICTURES)) {
            const size_t at = u32(f, 8), w = u16(f, 0x14), h = u16(f, 0x16);
            const auto his = [&](size_t i) {
                const size_t x = i % w, y = i / w;
                return known->right == 0 || (x >= known->left && x < known->right && y >= known->top && y < known->bottom);
            };
            const auto turn = [&](const Rgb& c, size_t i) {
                return his(i) ? turned(c, to, known->thing ? THING : SKIN, i / w >= known->reds_from) : c;
            };
            if (w * h == 0 || at + w * h * bits / 8 > f.size()) {
                return false;
            }
            if (bits == 16) {
                for (size_t i = 0; i < w * h; i++) {
                    uint8_t* p = &f[at + 2 * i];
                    Rgba16::write(p, turn(Rgba16::read(p), i));
                }
                return true;
            }
            Pixels pixels[] = { { f.subspan(at, w * h * bits / 8), bits } };
            return palette < f.size() && (bits == 4 || bits == 8) && recolour_pixels<Rgba16>(pixels, f.subspan(palette),
                colours, [&](const Rgb& c, size_t, size_t i) { return turn(c, i); });
        }
        // A picture with a frame of each character, known by his alone: the program makes some of these again, with
        // Waluigi's and Daisy's in others' places, or in his.
        for (const yoshi_files::Strip& s : yoshi_files::STRIPS) {
            const size_t entry = 0x20 + 12 * (size_t)s.first, size = (size_t)s.width * s.height * bits / 8;
            if (frames != s.frames || f.size() < 0x20 + 12 * (size_t)frames || u16(f, entry + 4) != s.width
                || u16(f, entry + 6) != s.height || (bits != 4 && bits != 8) || palette >= f.size()) {
                continue;
            }
            const size_t at = u32(f, entry);
            if (at + size > palette || (hash(f.subspan(at, size)) != s.hash && !alike(f, at, s.width, s.height, s.like))) {
                continue;
            }
            // All the frames' pixels, from the first's to the palette.
            size_t start = palette;
            for (int i = 0; i < frames; i++) {
                start = std::min<size_t>(start, u32(f, 0x20 + 12 * i));
            }
            std::vector<bool> his((palette - start) * 8 / bits);
            for (int i = s.first; i < s.first + s.count; i++) {
                const size_t from = (u32(f, 0x20 + 12 * i) - start) * 8 / bits;
                for (size_t p = from; p < from + (size_t)s.width * s.height && p < his.size(); p++) {
                    his[p] = true;
                }
            }
            Pixels pixels[] = { { f.subspan(start, palette - start), bits } };
            return recolour_pixels<Rgba16>(pixels, f.subspan(palette), colours, [&](const Rgb& c, size_t, size_t i) {
                return his[i] ? turned(c, to, SKIN, s.reds) : c;
            });
        }
        return false;
    }
}

static bool in_colour(std::span<uint8_t> file, const Colour& to) {
    if (file.size() < 0x20) {
        return false;
    }
    if (memcmp(file.data(), "FORM", 4) == 0) {
        const yoshi_files::Model* known = nullptr;
        for (const yoshi_files::Model& m : yoshi_files::MODELS) {
            if (m.size == file.size() && m.hash == hash(file)) {
                known = &m;
            }
        }
        return model(file, to, known);
    }
    return u32(file, 0) == 0x20 && picture(file, to);
}

bool combined_yoshi_repaint(std::span<uint8_t> file, uint32_t skin, uint32_t shoes) {
    const auto part = [](uint32_t colour, int i) { return (uint8_t)(colour >> (16 - 8 * i)); };
    const int bright = (part(skin, 0) + part(skin, 1) + part(skin, 2)) / 3;
    const Colour to = { { part(skin, 0), part(skin, 1), part(skin, 2) }, { part(shoes, 0), part(shoes, 1), part(shoes, 2) },
        bright > 220 ? 0.6f : bright > 150 ? 0.8f : 1.0f }; // as COLOURS has it
    return in_colour(file, to);
}

bool combined_yoshi_recolour(std::span<uint8_t> file, int colour) {
    return colour >= 0 && colour < COMBINED_YOSHIS && in_colour(file, COLOURS[colour]);
}
