// Waluigi's and Daisy's costumes on Mario Party 2's five costume boards, made from the player's own ROMs as they load.
// MP2 dressed its six for each of these boards and made none for MP3's two. A guest's costume is their own MP3 model
// (its joints, its motion at rest, its head, so every motion plays on it as on the plain one) wearing the clothes of the
// MP2 character of the same build: Waluigi Luigi's, Daisy Peach's, the two games' models having the same meshes by
// name. The clothes are fitted to their body, a hat to their head, and turned to their colours. docs/boards.md, Board
// costumes.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "costumes.h"

namespace {
    using Bytes = std::vector<uint8_t>;

    uint16_t u16(const Bytes& d, size_t at) { return at + 2 > d.size() ? 0 : (uint16_t)(d[at] << 8 | d[at + 1]); }
    uint32_t u32(const Bytes& d, size_t at) { return (uint32_t)u16(d, at) << 16 | u16(d, at + 2); }
    float as_float(uint32_t bits) {
        float f;
        memcpy(&f, &bits, 4);
        return f;
    }
    void add16(Bytes& d, uint16_t v) { d.insert(d.end(), { (uint8_t)(v >> 8), (uint8_t)v }); }
    void add32(Bytes& d, uint32_t v) { add16(d, (uint16_t)(v >> 16)); add16(d, (uint16_t)v); }
    void set16(Bytes& d, size_t at, uint16_t v) { d[at] = (uint8_t)(v >> 8); d[at + 1] = (uint8_t)v; }

    struct Vertex { float at[3], normal[3]; };
    struct Corner { uint16_t vertex, colour; uint32_t u, v; };
    struct Face { uint8_t first; std::vector<Corner> corners; uint16_t material; int16_t attribute; };
    struct Mesh { std::string name; size_t span; int first, count; }; // span: where OBJ1 has its first face and count

    // A model (FORM "HBIN"), as MP2 and MP3 have them; src/combined.cpp's Car has the chunks' layouts.
    struct Model {
        struct Chunk { std::string tag; Bytes data; };
        std::vector<Chunk> chunks;
        std::vector<std::string> names;
        std::vector<Vertex> vertices;
        std::vector<Face> faces;
        std::vector<Mesh> meshes;
        float scale = 0;

        Chunk* chunk(const char* tag, int id = -1) {
            for (Chunk& c : chunks) {
                if (c.tag == tag && (id < 0 || u16(c.data, 0) == id)) {
                    return &c;
                }
            }
            return nullptr;
        }
        // The mesh of a name, or with a number more behind it, as one of Peach's legs has in one costume.
        const Mesh* mesh(const std::string& name) const {
            auto m = std::find_if(meshes.begin(), meshes.end(), [&](const Mesh& o) { return o.name == name; });
            if (m == meshes.end()) {
                m = std::find_if(meshes.begin(), meshes.end(), [&](const Mesh& o) { return o.name.starts_with(name + "_"); });
            }
            return m == meshes.end() ? nullptr : &*m;
        }
        // The name of a face's texture; empty if it has none.
        std::string texture(const Face& f) {
            const Bytes& atr = chunk("ATR1")->data;
            const uint16_t id = f.attribute < 0 || f.attribute >= u16(atr, 0) ? 0xFFFF : u16(atr, 2 + 13 * f.attribute + 10);
            return id < names.size() ? names[id] : std::string();
        }
        float low(const Face& f) const { // its lowest corner
            float y = 1e9f;
            for (const Corner& c : f.corners) {
                y = std::min(y, vertices[c.vertex].at[1]);
            }
            return y;
        }
    };

    std::optional<Model> model_of(const Bytes& form) {
        if (form.size() < 12 || memcmp(form.data(), "FORM", 4) != 0 || memcmp(&form[8], "HBIN", 4) != 0) {
            return {};
        }
        Model m;
        for (size_t at = 12; at + 8 <= form.size();) {
            const size_t size = u32(form, at + 4), data = at + 8;
            if (size > form.size() - data) {
                return {};
            }
            m.chunks.push_back({ std::string((const char*)&form[at], 4), Bytes(form.begin() + data, form.begin() + data + size) });
            at = data + size + (size & 1);
        }
        for (const char* tag : { "OBJ1", "COL1", "MAT1", "ATR1", "VTX1", "FAC1", "STRG" }) {
            if (!m.chunk(tag)) {
                return {};
            }
        }
        const Bytes &strg = m.chunk("STRG")->data, &vtx = m.chunk("VTX1")->data, &fac = m.chunk("FAC1")->data;
        const Bytes &obj = m.chunk("OBJ1")->data, &col = m.chunk("COL1")->data, &mat = m.chunk("MAT1")->data;
        const Bytes& atr = m.chunk("ATR1")->data;
        const size_t names = u16(strg, 0);
        for (size_t i = 0, p = 2 + names; i < names; i++) {
            if (2 + i >= strg.size() || p + strg[2 + i] > strg.size()) {
                return {};
            }
            m.names.emplace_back((const char*)strg.data() + p, strg[2 + i]);
            p += strg[2 + i];
        }
        const size_t vertices = u16(vtx, 0);
        m.scale = as_float(u32(vtx, 4));
        if (vtx.size() < 8 + 9 * vertices || !(m.scale > 0) || col.size() < 2 + 4 * (size_t)u16(col, 0)
            || mat.size() < 2 + 12 * (size_t)u16(mat, 0) || atr.size() < 2 + 13 * (size_t)u16(atr, 0)) {
            return {};
        }
        for (size_t i = 0; i < vertices; i++) {
            Vertex v;
            for (int a = 0; a < 3; a++) {
                v.at[a] = (int16_t)u16(vtx, 8 + 9 * i + 2 * a) * m.scale;
                v.normal[a] = (int8_t)vtx[8 + 9 * i + 6 + a];
            }
            m.vertices.push_back(v);
        }
        size_t at = 7;
        for (int i = 0; i < u16(fac, 0); i++) {
            const int count = at + 2 > fac.size() ? 0 : fac[at + 1] == 0x16 ? 3 : fac[at + 1] == 0x35 ? 4 : 0;
            if (count == 0 || at + 2 + 12 * count + 4 > fac.size()) {
                return {};
            }
            Face f{ fac[at], {}, u16(fac, at + 2 + 12 * count), (int16_t)u16(fac, at + 4 + 12 * count) };
            for (size_t c = at + 2; c < at + 2 + 12 * count; c += 12) {
                f.corners.push_back({ u16(fac, c), u16(fac, c + 2), u32(fac, c + 4), u32(fac, c + 8) });
                if (f.corners.back().vertex >= vertices) {
                    return {};
                }
            }
            if (f.material >= u16(mat, 0) || f.attribute >= u16(atr, 0)) {
                return {};
            }
            m.faces.push_back(std::move(f));
            at += 2 + 12 * count + 4;
        }
        for (size_t i = 0, p = 5; i < u16(obj, 0); i++) {
            if (p + 4 > obj.size() || p + 1 + obj[p] > obj.size()) { // the last one's size is a byte more than it has
                return {};
            }
            if (obj[p + 1] == 0x3A && obj[p] >= 7 + 36) {
                const Mesh mesh{ u16(obj, p + 2) < names ? m.names[u16(obj, p + 2)] : "", p + 5, u16(obj, p + 5), u16(obj, p + 7) };
                if ((size_t)mesh.first + mesh.count > m.faces.size()) {
                    return {};
                }
                m.meshes.push_back(mesh);
            }
            p += 2 + obj[p];
        }
        return m;
    }

    // Where a part goes: each axis times `size`, then moved by `move`, in the mesh's own space (its joint at 0). A body is
    // wider by `shoulders` at the height of its arms than at its waist.
    struct Fit { float size[3] = { 1, 1, 1 }, move[3] = { 0, 0, 0 }, shoulders = 1; };
    constexpr float WAIST = 16, ARMS = 36;
    struct Part { const char* mesh; Fit fit; };

    // Waluigi's arms and legs are longer than Luigi's by joint (32.5 and 42.2 against 27.5 and 34.1 for a leg, 18.7
    // against 14.3 for the upper arm), his body narrower and flat where Luigi's has a belly.
    constexpr Part WALUIGI_PARTS[] = {
        { "c001_000-karada_1", { { 0.86f, 0.97f, 0.8f }, { 0, 2.5f, -1.0f }, 1.4f } },
        { "c001_000-hidari_asi1", { { 0.82f, 1.18f, 0.8f }, {} } },
        { "c001_000-hidari_asi2", { { 0.82f, 1.18f, 0.8f }, {} } },
        { "c001_000-hidari_sune1", { { 0.95f, 1.24f, 0.95f }, {} } },
        { "c001_000-hidari_sune2", { { 0.95f, 1.24f, 0.95f }, {} } },
        { "c001_000-cube2", { { 1.0f, 1.0f, 1.25f }, {} } },
        { "c001_000-cube3", { { 1.0f, 1.0f, 1.25f }, {} } },
        { "c001_000-migi_ude2_2", { { 0.85f, 1.3f, 0.85f }, {} } },
        { "c001_000-migi_ude2_3", { { 0.85f, 1.3f, 0.85f }, {} } },
        { "c001_000-migi-te2_2", { { 0.95f, 1.2f, 0.95f }, {} } },
        { "c001_000-migi-te2_3", { { 0.95f, 1.2f, 0.95f }, {} } },
    };
    // Daisy's body is Peach's, her shoulders closer.
    constexpr Part DAISY_PARTS[] = {
        { "C002_000b-cone7_1_1_1_1_1", { { 0.95f, 1, 1 }, {} } },
    };

    struct Wearer {
        const char* head;                        // the mesh with the head, and the hat
        std::span<const Part> parts;             // the clothes' fits; a mesh not named here goes on as it is
        std::array<const char*, 2> own;          // more meshes that stay their own (hair)
        char name;                               // the first letter of the clothes' textures' names, in place of c
        float hat_low;                           // no face of a hat reaches below this on the head it comes from
        std::array<const char*, 2> not_hat;      // textures of that head's hair
        Fit hat;
    };
    // Every one of Luigi's hats is built around his cap, so one move takes them all from his cap's place to
    // Waluigi's.
    const Wearer WEARERS[2] = {
        { "c001_000-atama_2", WALUIGI_PARTS, { "item_hook", "" }, 'W', 5, { "c001n_33_DEF", "c001n_54_DEF" },
            { { 0.95f, 0.85f, 0.9f }, { 0, 4.0f, 3.6f } } },
        { "C002_000b-bmerge10_1", DAISY_PARTS, { "C002_000b-cone7_2_1", "C002_000b-cone7_3_1" }, 'D', 13.5f, { "", "" },
            { { 1.12f, 1.05f, 1.15f }, { 0, 0.5f, -0.5f } } },
    };
    // A guest's own cap or crown: Waluigi's is the lower part of a texture his nose and moustache are in too, Daisy's
    // the part above her ears of hers.
    bool own_hat(Model& m, const Face& f, int guest) {
        const std::string t = m.texture(f);
        if (guest == 0) {
            float v = 0;
            for (const Corner& c : f.corners) {
                v += as_float(c.v) / f.corners.size();
            }
            return (t == "c300l_1_DEF" || t == "c300n_1_DEF") && v >= 0.705f;
        }
        return (t == "c301l_4_DEF" || t == "c301n_1_DEF") && m.low(f) >= 20;
    }

    // The clothes' colours, by board (western, pirate, horror, space, mystery), of every texture and of the
    // model's own colours.
    using Hues = std::vector<HueTurn>;
    // Luigi's greens are Waluigi's violet, his blue overalls near black, his skin (hue 25-29) Waluigi's.
    const Hues WALUIGI_HUES[5] = {
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f }, { 215, 265, 250, 0.55f, 0.3f } },
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f }, { 236, 265, 250, 0.55f, 0.3f } },
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f } },
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f } },
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f } },
    };
    // Peach's light pinks (to 327) are Daisy's yellow, her hot pinks (329) her orange, her skin (14-18) Daisy's, her
    // jewels and scarf on Western Land Daisy's turquoise.
    const Hues DAISY_HUES[5] = {
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f }, { 196, 250, 174, 0.9f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
    };
    // Closes the top of Waluigi's head, open where his cap sat: a forehead up from the edge the cap leaves, and a crown
    // over it, inside any of the hats. His skin in front, the hair the edge has behind. MP2 draws no face from its back, so
    // the scene would show through between his brow and a hat's brim.
    // It slopes down to the back as the hats do.
    constexpr float FOREHEAD = 9, NAPE = 2, CROWN = 34, MIDDLE = 4;
    void close_head(std::vector<Face>& faces, std::vector<Vertex>& vertices, size_t first) {
        struct Edge { const Face* face; Corner from, to; };
        const auto same = [&](const Corner& a, const Corner& b) {
            const float *p = vertices[a.vertex].at, *q = vertices[b.vertex].at;
            return std::abs(p[0] - q[0]) + std::abs(p[1] - q[1]) + std::abs(p[2] - q[2]) < 0.3f;
        };
        const std::vector<Face> head(faces.begin() + first, faces.end());
        std::vector<Edge> open;
        for (const Face& f : head) {
            for (size_t i = 0; i < f.corners.size(); i++) {
                open.push_back({ &f, f.corners[i], f.corners[(i + 1) % f.corners.size()] });
            }
        }
        const std::vector<Edge> all = open;
        std::erase_if(open, [&](const Edge& e) {
            return std::any_of(all.begin(), all.end(), [&](const Edge& o) { return same(o.from, e.to) && same(o.to, e.from); });
        });
        // Around the edge from the middle of his brow.
        auto next = std::find_if(open.begin(), open.end(), [&](const Edge& e) {
            const float* p = vertices[e.from.vertex].at;
            return std::abs(p[0]) < 1 && p[1] > 20 && p[2] > 10;
        });
        std::vector<Edge> rim;
        while (next != open.end() && rim.size() <= open.size()) {
            rim.push_back(*next);
            if (same(rim.back().to, rim.front().from)) {
                break;
            }
            next = std::find_if(open.begin(), open.end(), [&](const Edge& e) { return same(e.from, rim.back().to); });
        }
        if (rim.size() < 3 || !same(rim.back().to, rim.front().from)) {
            return;
        }
        const Corner skin = rim[0].from;
        auto corner = [&](Corner like, float x, float y, float z) {
            Vertex v{ { x, y, z }, { x, y - 24, z - MIDDLE } };
            const float length = std::sqrt(v.normal[0] * v.normal[0] + v.normal[1] * v.normal[1] + v.normal[2] * v.normal[2]);
            for (float& n : v.normal) {
                n = n / length * 127;
            }
            like.vertex = (uint16_t)vertices.size();
            vertices.push_back(v);
            return like;
        };
        for (const Edge& e : rim) {
            const std::array<float, 3> a = std::to_array(vertices[e.to.vertex].at), b = std::to_array(vertices[e.from.vertex].at);
            const bool front = std::max(a[2], b[2]) > 5;
            Face f = front ? *rim[0].face : *e.face;
            const Corner like_a = front ? skin : e.to, like_b = front ? skin : e.from;
            auto up = [&](const Corner& like, const std::array<float, 3>& p) {
                const float up = NAPE + (FOREHEAD - NAPE) * std::clamp((p[2] + 8) / 16, 0.0f, 1.0f);
                return corner(like, p[0] * 0.95f, p[1] + up, MIDDLE + (p[2] - MIDDLE) * 0.75f);
            };
            f.corners = { corner(like_a, a[0], a[1], a[2]), corner(like_b, b[0], b[1], b[2]), up(like_b, b), up(like_a, a) };
            faces.push_back(f);
            f.corners = { up(like_a, a), up(like_b, b), corner(like_a, 0, CROWN, MIDDLE) };
            faces.push_back(f);
        }
    }

    // The faces from `first` again from behind, for a hat's inside as it is seen from below.
    void line(std::vector<Face>& faces, std::vector<Vertex>& vertices, size_t first) {
        for (size_t i = first, end = faces.size(); i < end; i++) {
            Face f = faces[i];
            std::reverse(f.corners.begin(), f.corners.end());
            for (Corner& c : f.corners) {
                Vertex v = vertices[c.vertex];
                for (float& n : v.normal) {
                    n = -n;
                }
                c.vertex = (uint16_t)vertices.size();
                vertices.push_back(v);
            }
            faces.push_back(std::move(f));
        }
    }
    constexpr int SPACE = 3; // Luigi's and Peach's own cap and crown there: a guest keeps theirs

    // The textures with the L of Luigi's hat, in texels too few to turn it there: a texture's other parts are brim and
    // trousers. On Waluigi the faces with the L take it upside down, a Γ: the hat's only ones to span this much.
    constexpr const char* BADGES[] = { "c001l11_DEF", "c001n11_DEF", "c001l_53_DEF", "c001n_53_DEF" };
    constexpr float BADGE_WIDTH = 5, BADGE_HEIGHT = 10;
    void badge_upside_down(Model& m, const Mesh& hat) {
        std::vector<Face*> badge;
        float low_u = 1e9f, high_u = -1e9f, low_v = 1e9f, high_v = -1e9f;
        for (int i = hat.first; i < hat.first + hat.count; i++) {
            Face& f = m.faces[i];
            const std::string t = m.texture(f);
            if (std::none_of(std::begin(BADGES), std::end(BADGES), [&](const char* b) { return t == b; })) {
                continue;
            }
            const Model::Chunk* texture = m.chunk("BMP1", u16(m.chunk("ATR1")->data, 2 + 13 * f.attribute + 10));
            float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f;
            for (const Corner& c : f.corners) {
                u0 = std::min(u0, as_float(c.u)), u1 = std::max(u1, as_float(c.u));
                v0 = std::min(v0, as_float(c.v)), v1 = std::max(v1, as_float(c.v));
            }
            if (texture && (u1 - u0) * u16(texture->data, 5) >= BADGE_WIDTH && (v1 - v0) * u16(texture->data, 7) >= BADGE_HEIGHT
                && m.low(f) >= 20) {
                badge.push_back(&f);
                low_u = std::min(low_u, u0), high_u = std::max(high_u, u1);
                low_v = std::min(low_v, v0), high_v = std::max(high_v, v1);
            }
        }
        // One of the pictures lies on its side: turned over the way it goes up the hat.
        float up_u = 0, up_v = 0;
        for (const Face* f : badge) {
            for (size_t i = 0; i < f->corners.size(); i++) {
                const Corner &a = f->corners[i], &b = f->corners[(i + 1) % f->corners.size()];
                const float up = m.vertices[b.vertex].at[1] - m.vertices[a.vertex].at[1];
                const float across = m.vertices[b.vertex].at[0] - m.vertices[a.vertex].at[0];
                if (std::abs(up) > std::abs(across)) {
                    up_u += std::abs(as_float(b.u) - as_float(a.u));
                    up_v += std::abs(as_float(b.v) - as_float(a.v));
                }
            }
        }
        for (Face* f : badge) {
            for (Corner& c : f->corners) {
                const bool sideways = up_u > up_v;
                uint32_t& at = sideways ? c.u : c.v;
                const float turned = (sideways ? low_u + high_u : low_v + high_v) - as_float(at);
                memcpy(&at, &turned, 4);
            }
        }
    }
}

void combined_turn_hue(uint8_t* c, const HueTurn& h, float grey) {
    const float r = c[0] / 255.0f, g = c[1] / 255.0f, b = c[2] / 255.0f;
    const float hi = std::max({ r, g, b }), lo = std::min({ r, g, b }), chroma = hi - lo;
    if (hi <= 0 || chroma / hi < grey) {
        return;
    }
    float hue = hi == r ? std::fmod((g - b) / chroma, 6.0f) : hi == g ? (b - r) / chroma + 2 : (r - g) / chroma + 4;
    hue = std::fmod(hue * 60 + 360, 360.0f);
    if (!(hue >= h.from && hue <= h.to) && !(hue - 360 >= h.from && hue - 360 <= h.to)) {
        return;
    }
    const float s = std::min(1.0f, chroma / hi * h.saturation), v = std::min(1.0f, hi * h.value);
    const float k = h.hue / 60.0f;
    auto channel = [&](float n) {
        const float m = std::fmod(n + k, 6.0f);
        return v - v * s * std::max(0.0f, std::min({ m, 4 - m, 1.0f }));
    };
    c[0] = (uint8_t)std::lround(channel(5) * 255);
    c[1] = (uint8_t)std::lround(channel(3) * 255);
    c[2] = (uint8_t)std::lround(channel(1) * 255);
}

std::vector<uint8_t> combined_costume(const std::vector<uint8_t>& guest_form, const std::vector<uint8_t>& costume_form,
    int guest, int board) {
    std::optional<Model> body = model_of(guest_form), clothes = model_of(costume_form);
    if (!body || !clothes || guest < 0 || guest > 1 || board < 0 || board > 4) {
        return {};
    }
    const Wearer& who = WEARERS[guest];
    std::vector<std::string> names = body->names;
    std::vector<Face> faces;
    std::vector<Vertex> vertices;
    Bytes atr, obj = body->chunk("OBJ1")->data;
    std::vector<Model::Chunk> textures, palettes;
    std::map<std::pair<Model*, int>, int> attributes;            // each model's attribute: this one's
    std::map<std::pair<Model*, uint16_t>, uint16_t> texture_ids; // each model's texture's and palette's name: this one's
    const uint16_t materials = u16(body->chunk("MAT1")->data, 0), colours = u16(body->chunk("COL1")->data, 0);
    const Hues& hues = (guest == 0 ? WALUIGI_HUES : DAISY_HUES)[board];

    // The name a texture or palette goes by here. MP2 draws one texture for all of a name among the models loaded
    // together, so the clothes' are the guest's own: "c001l11_DEF" is "W001l11_DEF".
    auto name_id = [&](Model& from, uint16_t id) {
        if (&from == &*body) {
            return id;
        }
        const auto [at, added] = texture_ids.try_emplace({ &from, id }, (uint16_t)names.size());
        if (added) {
            std::string name = id < from.names.size() ? from.names[id] : std::string();
            if (!name.empty()) {
                name[0] = who.name;
            }
            names.push_back(name);
        }
        return at->second;
    };
    bool good = true;
    auto attribute = [&](Model& from, int k) {
        const auto [at, added] = attributes.try_emplace({ &from, k }, (int)attributes.size());
        if (added) {
            const Bytes& theirs = from.chunk("ATR1")->data;
            Bytes entry(theirs.begin() + 2 + 13 * k, theirs.begin() + 15 + 13 * k);
            const uint16_t texture_id = u16(entry, 10), id = name_id(from, texture_id);
            set16(entry, 10, id);
            atr.insert(atr.end(), entry.begin(), entry.end());
            if (std::none_of(textures.begin(), textures.end(), [&](const Model::Chunk& t) { return u16(t.data, 0) == id; })) {
                const Model::Chunk* texture = from.chunk("BMP1", texture_id);
                const Model::Chunk* palette = texture && texture->data.size() > 17
                    ? from.chunk("PAL1", u16(texture->data, 9)) : nullptr;
                if (!palette || palette->data.size() < 4 + 4 * (size_t)u16(palette->data, 2)) {
                    good = false;
                    return at->second;
                }
                textures.push_back(*texture);
                set16(textures.back().data, 0, id);
                const uint16_t palette_id = name_id(from, u16(palette->data, 0));
                set16(textures.back().data, 9, palette_id);
                if (std::none_of(palettes.begin(), palettes.end(),
                        [&](const Model::Chunk& p) { return u16(p.data, 0) == palette_id; })) {
                    palettes.push_back(*palette);
                    Bytes& p = palettes.back().data;
                    set16(p, 0, palette_id);
                    for (int c = 0; &from == &*clothes && c < u16(p, 2); c++) {
                        for (const HueTurn& h : hues) {
                            const std::array<uint8_t, 3> was{ p[4 + 4 * c], p[5 + 4 * c], p[6 + 4 * c] };
                            combined_turn_hue(&p[4 + 4 * c], h);
                            if (memcmp(was.data(), &p[4 + 4 * c], 3) != 0) {
                                break;
                            }
                        }
                    }
                }
            }
        }
        return at->second;
    };
    bool ears = false; // Waluigi's ears, whose tips would stand through a brim: folded down under it
    constexpr float EARS = 17;
    // Adds the faces of `m` that `keep` picks, on vertices of their own, moved by `fit`.
    auto add = [&](Model& from, const Mesh& m, const Fit& fit, auto keep) {
        std::map<uint16_t, uint16_t> moved;
        for (int i = m.first; i < m.first + m.count; i++) {
            Face f = from.faces[i];
            if (!keep(f)) {
                continue;
            }
            for (Corner& c : f.corners) {
                const auto [at, added] = moved.try_emplace(c.vertex, (uint16_t)vertices.size());
                if (added) {
                    Vertex v = from.vertices[c.vertex];
                    if (ears && std::abs(v.at[0]) >= 15 && v.at[1] > EARS) {
                        v.at[1] = EARS + (v.at[1] - EARS) * 0.05f;
                    }
                    float length = 0;
                    for (int a = 0; a < 3; a++) {
                        v.at[a] = v.at[a] * fit.size[a] + fit.move[a];
                        v.normal[a] /= fit.size[a];
                        length += v.normal[a] * v.normal[a];
                    }
                    v.at[0] *= 1 + (fit.shoulders - 1) * std::clamp((v.at[1] - WAIST) / (ARMS - WAIST), 0.0f, 1.0f);
                    for (float& n : v.normal) {
                        n = length > 0 ? n / std::sqrt(length) * 127 : 0;
                    }
                    vertices.push_back(v);
                }
                c.vertex = at->second;
            }
            if (f.attribute >= 0) {
                f.attribute = (int16_t)attribute(from, f.attribute);
            }
            if (&from == &*clothes) {
                f.material += materials;
            }
            faces.push_back(std::move(f));
        }
    };
    const auto all = [](const Face&) { return true; };
    int hat_faces = 0;
    for (const Mesh& m : body->meshes) {
        const size_t first = faces.size();
        const Mesh* worn = clothes->mesh(m.name);
        if (!worn) {
            return {};
        }
        if (m.name == who.head) {
            ears = guest == 0 && board != SPACE;
            if (ears) {
                badge_upside_down(*clothes, *worn);
            }
            add(*body, m, {}, [&](const Face& f) { return board == SPACE || !own_hat(*body, f, guest); });
            if (ears) {
                close_head(faces, vertices, first);
            }
            ears = false;
            const size_t before = faces.size();
            add(*clothes, *worn, who.hat, [&](const Face& f) {
                const std::string t = clothes->texture(f);
                return board != SPACE && !t.empty() && t.find("_0_DEF") == std::string::npos && t != who.not_hat[0]
                    && t != who.not_hat[1] && clothes->low(f) >= who.hat_low;
            });
            hat_faces = (int)(faces.size() - before);
            line(faces, vertices, before);
        }
        else if (std::find(who.own.begin(), who.own.end(), m.name) != who.own.end()) {
            add(*body, m, {}, all);
        }
        else {
            const auto part = std::find_if(who.parts.begin(), who.parts.end(), [&](const Part& p) { return m.name == p.mesh; });
            add(*clothes, *worn, part == who.parts.end() ? Fit{} : part->fit, all);
        }
        set16(obj, m.span, (uint16_t)first);
        set16(obj, m.span + 2, (uint16_t)(faces.size() - first));
    }
    if (!good || (hat_faces == 0) != (board == SPACE) || names.size() > 0xFFFF) {
        return {};
    }

    Bytes vtx, fac, strg, col = body->chunk("COL1")->data, mat = body->chunk("MAT1")->data;
    const Bytes &old_vtx = body->chunk("VTX1")->data, &old_fac = body->chunk("FAC1")->data;
    add16(vtx, (uint16_t)vertices.size());
    vtx.insert(vtx.end(), old_vtx.begin() + 2, old_vtx.begin() + 8);
    for (const Vertex& v : vertices) {
        for (float a : v.at) {
            add16(vtx, (uint16_t)(int16_t)std::clamp(std::lround(a / body->scale), -32768L, 32767L));
        }
        for (float n : v.normal) {
            vtx.push_back((uint8_t)(int8_t)std::clamp(std::lround(n), -127L, 127L));
        }
    }
    add16(fac, (uint16_t)faces.size());
    fac.insert(fac.end(), old_fac.begin() + 2, old_fac.begin() + 7);
    for (const Face& f : faces) {
        fac.insert(fac.end(), { f.first, (uint8_t)(f.corners.size() == 3 ? 0x16 : 0x35) });
        for (const Corner& c : f.corners) {
            add16(fac, c.vertex);
            add16(fac, c.colour);
            add32(fac, c.u);
            add32(fac, c.v);
        }
        add16(fac, f.material);
        add16(fac, (uint16_t)f.attribute);
    }
    fac.push_back(old_fac.back());
    Bytes added = clothes->chunk("COL1")->data;
    for (size_t c = 2; c + 4 <= added.size(); c += 4) {
        for (const HueTurn& h : hues) {
            const std::array<uint8_t, 3> was{ added[c], added[c + 1], added[c + 2] };
            combined_turn_hue(&added[c], h);
            if (memcmp(was.data(), &added[c], 3) != 0) {
                break;
            }
        }
    }
    col.resize(2 + 4 * (size_t)colours);
    col.insert(col.end(), added.begin() + 2, added.begin() + 2 + 4 * (size_t)u16(added, 0));
    set16(col, 0, (uint16_t)(colours + u16(added, 0)));
    added = clothes->chunk("MAT1")->data;
    for (size_t at = 2; at + 12 <= added.size(); at += 12) {
        for (size_t c = at; c < at + 6; c += 2) {
            set16(added, c, (uint16_t)(u16(added, c) + colours));
        }
    }
    mat.resize(2 + 12 * (size_t)materials);
    mat.insert(mat.end(), added.begin() + 2, added.begin() + 2 + 12 * (size_t)u16(added, 0));
    set16(mat, 0, (uint16_t)(materials + u16(added, 0)));
    atr.insert(atr.begin(), { (uint8_t)(attributes.size() >> 8), (uint8_t)attributes.size() });
    add16(strg, (uint16_t)names.size());
    for (const std::string& n : names) {
        strg.push_back((uint8_t)n.size());
    }
    for (const std::string& n : names) {
        strg.insert(strg.end(), n.begin(), n.end());
    }

    // The guest's chunks in their order, these in place of theirs.
    const std::map<std::string, const Bytes*> made{ { "OBJ1", &obj }, { "COL1", &col }, { "MAT1", &mat }, { "ATR1", &atr },
        { "VTX1", &vtx }, { "FAC1", &fac }, { "STRG", &strg } };
    Bytes out{ 'F', 'O', 'R', 'M', 0, 0, 0, 0, 'H', 'B', 'I', 'N' };
    auto write = [&](const std::string& tag, const Bytes& data) {
        out.insert(out.end(), tag.begin(), tag.end());
        add32(out, (uint32_t)data.size());
        out.insert(out.end(), data.begin(), data.end());
        out.resize(out.size() + (out.size() & 1));
    };
    for (const Model::Chunk& c : body->chunks) {
        if (c.tag == "BMP1" || c.tag == "PAL1") {
            std::vector<Model::Chunk>& ours = c.tag == "BMP1" ? textures : palettes;
            for (const Model::Chunk& t : ours) {
                write(t.tag, t.data);
            }
            ours.clear();
            continue;
        }
        const auto m = made.find(c.tag);
        write(c.tag, m == made.end() ? c.data : *m->second);
    }
    const uint32_t size = (uint32_t)out.size() - 8;
    for (int i = 0; i < 4; i++) {
        out[4 + i] = (uint8_t)(size >> (24 - 8 * i));
    }
    return out;
}
