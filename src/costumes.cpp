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
#include <set>
#include <span>
#include <string>
#include <string_view>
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
    // Waluigi's: their brims on his brows, as on Luigi's and as his own cap is (issue 972), and clear of his ears
    // (over_ears).
    const Wearer WEARERS[2] = {
        { "c001_000-atama_2", WALUIGI_PARTS, { "item_hook", "" }, 'W', 5, { "c001n_33_DEF", "c001n_54_DEF" },
            { { 0.95f, 0.85f, 0.9f }, { 0, -2.5f, 3.6f } } },
        { "C002_000b-bmerge10_1", DAISY_PARTS, { "C002_000b-cone7_2_1", "C002_000b-cone7_3_1" }, 'D', 13.5f, { "", "" },
            { { 1.12f, 1.05f, 1.15f }, { 0, 0.5f, -0.5f } } },
    };
    // Luigi's hair under his low models' cowboy and pirate hats, in the hats' own textures: two faces each.
    bool luigis_hair(Model& m, const Face& f) {
        const std::string t = m.texture(f);
        return (t == "c001n11_DEF" || t == "c001n_23_DEF")
            && std::all_of(f.corners.begin(), f.corners.end(), [](const Corner& c) { return as_float(c.v) > 0.7f; });
    }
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
    // Luigi's greens are Waluigi's violet, his blue overalls near black, his skin (hue 25-29) Waluigi's. Wario's
    // wizard is violet too, with the same gold star and blue shoes, so there Waluigi's robe is near black, his shoes
    // violet and his hat (WIZARD_HAT) a deeper violet than Wario's (issue 549).
    const Hues WALUIGI_HUES[5] = {
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f }, { 215, 265, 250, 0.55f, 0.3f } },
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f }, { 236, 265, 250, 0.55f, 0.3f } },
        { { 80, 170, 250, 0.55f, 0.35f }, { 25, 29, 27, 1.3f, 0.9f }, { 240, 260, 268, 1.0f, 1.0f } },
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f } },
        { { 80, 170, 268, 1.0f, 0.9f }, { 25, 29, 27, 1.3f, 0.9f } },
    };
    // The wizard's hat, whose texture (c001l_32_DEF, c001n_32_DEF) has the shoes too but none of the robe.
    const HueTurn WIZARD_HAT = { 80, 170, 272, 1.0f, 0.65f };
    constexpr std::string_view WIZARD_HAT_TEXTURE = "_32_DEF";
    // Peach's light pinks (to 327) are Daisy's yellow, her hot pinks (329) her orange, her skin (14-18) Daisy's, her
    // jewels and scarf on Western Land Daisy's turquoise.
    const Hues DAISY_HUES[5] = {
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f }, { 196, 250, 174, 0.9f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
        { { 290, 327, 47, 1.7f, 0.95f }, { 327, 345, 33, 1.0f, 1.0f }, { 14, 18, 21, 1.5f, 1.0f } },
    };
    void unit(Vertex& v) {
        const float length = std::sqrt(v.normal[0] * v.normal[0] + v.normal[1] * v.normal[1] + v.normal[2] * v.normal[2]);
        for (float& n : v.normal) {
            n = length > 0 ? n / length * 127 : 0;
        }
    }

    // Closes the top of Waluigi's head, open where his cap sat: a forehead up from the edge the cap leaves, and a crown
    // over it, inside any of the hats. His skin in front, the hair the edge has behind. MP2 draws no face from its back, so
    // the scene would show through between his brow and a hat's brim.
    // Its wall is higher at the back (NAPE), where the hats are, or there would be a gap under them from the side.
    constexpr float FOREHEAD = 2, NAPE = 7, CROWN = 27, MIDDLE = 4;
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
            unit(v);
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

    // Waluigi's ears reach higher than Luigi's, up to where the sides of Luigi's hats are. So that they stand up under a
    // hat and not through it (issue 1054) they are a little smaller and lean out from his head, and the hat is turned
    // about his brow, its back higher, with the sides of its brim bent up. On his head x is to a side, y up, z forward.
    // lean_ears: the ears of the head whose vertices are those from `first` on. His nose goes back through his head to a
    // point just over his hair, which his own cap hides and a hat with its back higher would not: that point comes forward.
    constexpr float EAR_X = 14.5f, EAR_Y = 12, EAR_OUT = 16, EAR_SIZE = 0.85f, NOSE_FORWARD = 7.5f, NOSE_DOWN = 0.8f;
    void lean_ears(std::vector<Vertex>& vertices, size_t first) {
        const float a = EAR_OUT * 3.14159265f / 180, c = std::cos(a), s = std::sin(a);
        for (Vertex& v : std::span(vertices).subspan(first)) {
            const float side = v.at[0] < 0 ? -1.0f : 1.0f, x = v.at[0] * side, n = v.normal[0] * side;
            if (x < 1 && v.at[1] > 16 && v.at[2] < -5) {
                v.at[1] -= NOSE_DOWN;
                v.at[2] += NOSE_FORWARD;
            }
            if (x < 15 || v.at[1] <= 9 || v.at[2] > 8) {
                continue;
            }
            const float out = (x - EAR_X) * EAR_SIZE, up = (v.at[1] - EAR_Y) * EAR_SIZE;
            v.at[0] = side * (EAR_X + out * c + up * s);
            v.at[1] = EAR_Y + up * c - out * s;
            v.at[2] *= EAR_SIZE;
            v.normal[0] = side * (n * c + v.normal[1] * s);
            v.normal[1] = v.normal[1] * c - n * s;
        }
    }
    // over_ears: the hat of the faces from `first` on. Its brim is wherever a face is not tall, as the crown's are: in
    // the wizard's low model the crown stands in the brim, joined to it nowhere, and stays down in it. That brim is six
    // points around the whole hat, so its back goes up as well (BACK_UP), or the ears would come through between them.
    constexpr float BROW_Y = 24.6f, BROW_Z = 23.4f, HAT_TURN = 10, BRIM_UP = 12, BACK_UP = 4, CROWN_FACE = 22, BRIM_HIGH = 14;
    void over_ears(const std::vector<Face>& faces, std::vector<Vertex>& vertices, size_t first) {
        std::set<uint16_t> hat;
        std::set<std::array<float, 3>> brim, crown;
        for (const Face& f : std::span(faces).subspan(first)) {
            float low = 1e9f, high = -1e9f;
            for (const Corner& c : f.corners) {
                low = std::min(low, vertices[c.vertex].at[1]);
                high = std::max(high, vertices[c.vertex].at[1]);
            }
            for (const Corner& c : f.corners) {
                hat.insert(c.vertex);
                if (high - low < CROWN_FACE) {
                    brim.insert(std::to_array(vertices[c.vertex].at));
                }
                if (high > BROW_Y + BRIM_HIGH) {
                    crown.insert(std::to_array(vertices[c.vertex].at));
                }
            }
        }
        const auto smooth = [](float t) { t = std::clamp(t, 0.0f, 1.0f); return t * t * (3 - 2 * t); };
        const bool apart = std::none_of(brim.begin(), brim.end(), [&](const auto& at) {
            return at[1] < BROW_Y && crown.contains(at);
        });
        const auto raised = [&](float x, float z) {
            const float side = BRIM_UP * smooth((std::abs(x) - 10) / 8) * smooth((z + 34) / 14);
            return std::max(side, apart ? BACK_UP : 0.0f) * smooth((20 - z) / 16);
        };
        const float a = HAT_TURN * 3.14159265f / 180, c = std::cos(a), s = std::sin(a);
        for (const uint16_t i : hat) {
            Vertex& v = vertices[i];
            const bool bent = brim.contains(std::to_array(v.at));
            const float y = v.at[1] - BROW_Y, z = v.at[2] - BROW_Z, ny = v.normal[1], nz = v.normal[2];
            v.at[1] = BROW_Y + y * c - z * s;
            v.at[2] = BROW_Z + z * c + y * s;
            v.normal[1] = ny * c - nz * s;
            v.normal[2] = nz * c + ny * s;
            if (bent) {
                // less the higher it is, so that the crown keeps its shape
                const float low = 1 - smooth((y - 4) / (BRIM_HIGH - 4)), x = v.at[0], ahead = v.at[2], up = v.normal[1];
                v.at[1] += low * raised(x, ahead);
                v.normal[0] -= low * (raised(x + 0.5f, ahead) - raised(x - 0.5f, ahead)) * up;
                v.normal[2] -= low * (raised(x, ahead + 0.5f) - raised(x, ahead - 0.5f)) * up;
                unit(v);
            }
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
    constexpr int HORROR = 2; // the wizard's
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
    Hues hat_hues = hues;
    if (guest == 0 && board == HORROR) {
        hat_hues.insert(hat_hues.begin(), WIZARD_HAT);
    }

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
                    const bool hat = texture_id < from.names.size() && from.names[texture_id].ends_with(WIZARD_HAT_TEXTURE);
                    for (int c = 0; &from == &*clothes && c < u16(p, 2); c++) {
                        for (const HueTurn& h : hat ? hat_hues : hues) {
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
                    for (int a = 0; a < 3; a++) {
                        v.at[a] = v.at[a] * fit.size[a] + fit.move[a];
                        v.normal[a] /= fit.size[a];
                    }
                    v.at[0] *= 1 + (fit.shoulders - 1) * std::clamp((v.at[1] - WAIST) / (ARMS - WAIST), 0.0f, 1.0f);
                    unit(v);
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
            const bool ears = guest == 0 && board != SPACE; // Waluigi's, under a hat made for Luigi
            if (ears) {
                badge_upside_down(*clothes, *worn);
            }
            const size_t head = vertices.size();
            add(*body, m, {}, [&](const Face& f) { return board == SPACE || !own_hat(*body, f, guest); });
            if (ears) {
                lean_ears(vertices, head);
                close_head(faces, vertices, first);
            }
            const size_t before = faces.size();
            add(*clothes, *worn, who.hat, [&](const Face& f) {
                const std::string t = clothes->texture(f);
                return board != SPACE && !t.empty() && t.find("_0_DEF") == std::string::npos && t != who.not_hat[0]
                    && t != who.not_hat[1] && !(ears && luigis_hair(*clothes, f)) && clothes->low(f) >= who.hat_low;
            });
            if (ears) {
                over_ears(faces, vertices, before);
            }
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

namespace {
    // An OBJ1's object: a group (0x3D) or a mesh (0x3A) of the skeleton, or another (a camera).
    struct Node {
        uint8_t kind;
        uint16_t name;
        size_t at;                   // its name in OBJ1
        std::vector<uint16_t> kids;  // a group's children, by name
        size_t place() const { return kind == 0x3D ? at + 4 + 2 * kids.size() : at + 7; } // position, rotation, scale
    };
    std::vector<Node> nodes_of(const Bytes& obj) {
        std::vector<Node> nodes;
        for (size_t i = 0, p = 5; i < u16(obj, 0); i++, p += 2 + obj[p]) {
            if (p + 4 > obj.size()) {
                return {};
            }
            Node n{ obj[p + 1], u16(obj, p + 2), p + 2, {} };
            for (size_t k = 0; n.kind == 0x3D && k < u16(obj, p + 4); k++) {
                n.kids.push_back(u16(obj, p + 6 + 2 * k));
            }
            if ((n.kind == 0x3D || n.kind == 0x3A) && n.place() + 36 > obj.size()) {
                return {};
            }
            nodes.push_back(std::move(n));
        }
        return nodes;
    }
    const Node* named(const std::vector<Node>& nodes, uint16_t name) {
        const auto n = std::find_if(nodes.begin(), nodes.end(), [&](const Node& o) { return o.name == name; });
        return n == nodes.end() ? nullptr : &*n;
    }
    // The root group: the one no group holds.
    const Node* root_of(const std::vector<Node>& nodes) {
        for (const Node& n : nodes) {
            if (n.kind == 0x3D && std::none_of(nodes.begin(), nodes.end(), [&](const Node& o) {
                    return std::find(o.kids.begin(), o.kids.end(), n.name) != o.kids.end(); })) {
                return &n;
            }
        }
        return nullptr;
    }
    using Pairs = std::vector<std::pair<const Node*, const Node*>>;
    // The two trees' nodes side by side: under each pair of groups the meshes in order, then the groups in order. False
    // if they are not one shape.
    bool pair_up(const std::vector<Node>& a, const Node* x, const std::vector<Node>& b, const Node* y, Pairs& out) {
        if (!x || !y || x->kind != y->kind || out.size() > 256) {
            return false;
        }
        out.emplace_back(x, y);
        for (const uint8_t kind : { 0x3A, 0x3D }) {
            std::vector<const Node*> of[2];
            for (int i = 0; i < 2; i++) {
                for (const uint16_t k : (i == 0 ? x : y)->kids) {
                    const Node* n = named(i == 0 ? a : b, k);
                    if (n && n->kind == kind) {
                        of[i].push_back(n);
                    }
                }
            }
            if (of[0].size() != of[1].size()) {
                return false;
            }
            for (size_t i = 0; i < of[0].size(); i++) {
                if (!pair_up(a, of[0][i], b, of[1][i], out)) {
                    return false;
                }
            }
        }
        return true;
    }
}

std::vector<uint8_t> combined_mp1_costume(const std::vector<uint8_t>& mp1_form, const std::vector<uint8_t>& costume_form) {
    std::optional<Model> body = model_of(mp1_form), clothes = model_of(costume_form);
    if (!body || !clothes) {
        return {};
    }
    Bytes obj = body->chunk("OBJ1")->data;
    const Bytes& theirs = clothes->chunk("OBJ1")->data;
    const std::vector<Node> ours = nodes_of(obj), wears = nodes_of(theirs);
    const Node *root = root_of(ours), *their_root = root_of(wears);
    Pairs pairs;
    if (!pair_up(ours, root, wears, their_root, pairs)) {
        return {};
    }
    for (const auto& [n, w] : pairs) {
        if (n->kind == 0x3A) {
            std::copy_n(&theirs[w->at + 3], 4, &obj[n->at + 3]); // its first face and their count
        }
        if (n != root) {
            std::copy_n(&theirs[w->place()], 12, &obj[n->place()]); // its position
        }
    }
    // MP1's names follow the costume's.
    const uint16_t names = (uint16_t)clothes->names.size();
    for (const Node& n : ours) {
        set16(obj, n.at, (uint16_t)(n.name + names));
        for (size_t k = 0; k < n.kids.size(); k++) {
            set16(obj, n.at + 4 + 2 * k, (uint16_t)(n.kids[k] + names));
        }
    }
    std::vector<std::string> all = clothes->names;
    all.insert(all.end(), body->names.begin(), body->names.end());
    Bytes strg;
    add16(strg, (uint16_t)all.size());
    for (const std::string& n : all) {
        strg.push_back((uint8_t)n.size());
    }
    for (const std::string& n : all) {
        strg.insert(strg.end(), n.begin(), n.end());
    }
    const std::map<std::string, const Bytes*> made{ { "OBJ1", &obj }, { "STRG", &strg } };
    Bytes out{ 'F', 'O', 'R', 'M', 0, 0, 0, 0, 'H', 'B', 'I', 'N' };
    auto write = [&](const std::string& tag, const Bytes& data) {
        out.insert(out.end(), tag.begin(), tag.end());
        add32(out, (uint32_t)data.size());
        out.insert(out.end(), data.begin(), data.end());
        out.resize(out.size() + (out.size() & 1));
    };
    // The model's own motions (MTN1) are MP1's too: each names its joint by its place in STRG, and MP1 moves a joint
    // it does not find at address 0 (the end of its rules screen plays them).
    bool moved = false;
    for (const Model::Chunk& c : clothes->chunks) {
        if (c.tag == "MTN1") {
            for (const Model::Chunk& own : body->chunks) {
                if (!moved && own.tag == "MTN1" && own.data.size() >= 2) {
                    Bytes motion = own.data;
                    set16(motion, 0, (uint16_t)(u16(motion, 0) + names));
                    write(own.tag, motion);
                }
            }
            moved = true;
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

// The outfits themed on five more boards (issue 556): a character's own model in other colours, no shape added.
namespace {
    constexpr int OUTFITS = COMBINED_OUTFITS, PIECES = 3;
    enum Place : uint8_t { HEAD = 1, BODY = 2, SLEEVES = 4 };
    // A piece of what a character wears, by the colours it has: hues `from` to `to` (below 0 for a span over red) of at
    // least this saturation, on these meshes. `value` is the brightness it is usually seen at, given the outfit's colour
    // as it is; 0 for a piece near black, whatever its hue. The face's texture is left unless it is `face`'s.
    struct Piece { int from, to; float saturation, value; uint8_t on; bool face; };
    struct Dresser {
        std::string_view head;               // the mesh of the head, with the hat
        std::array<std::string_view, 4> arms; // Peach's, whose gloves' cuffs are sleeves
        bool letter;                         // the cap's letter is in the cap's colour
        std::array<Piece, PIECES> pieces;
    };
    constexpr Dresser DRESSERS[8] = {
        { "atama_2", {}, true, { { { -15, 15, 0.5f, 1, HEAD }, { -15, 15, 0.5f, 1, BODY }, { 225, 255, 0.5f, 1, BODY } } } },
        { "c001_000-atama_2", {}, true,
            { { { 100, 140, 0.5f, 0.56f, HEAD }, { 100, 140, 0.5f, 0.56f, BODY }, { 225, 255, 0.5f, 1, BODY } } } },
        { "C002_000b-bmerge10_1", { "C002_000b-bmerge13_1", "C002_000b-bmerge14", "C002_000b-bmerge15_1", "C002_000b-bmerge16" },
            false, { { { 300, 322, 0.2f, 1, BODY }, { 323, 345, 0.5f, 1, BODY }, { 300, 345, 0.2f, 1, SLEEVES } } } },
        { "c003_000-head_1", {}, false, { { { 100, 140, 0.4f, 0.62f, HEAD | BODY, true }, { -10, 10, 0.5f, 1, HEAD | BODY }, {} } } },
        { "Luigi1-atama_1", {}, false,
            { { { 35, 50, 0.9f, 1, HEAD }, { 35, 50, 0.9f, 1, BODY }, { 265, 290, 0.5f, 0.72f, BODY } } } },
        { "c005_000-bmerge1", {}, false, { { { 5, 24, 0.72f, 0.55f, HEAD | BODY, true }, { -5, 4, 0.8f, 0.93f, BODY }, {} } } },
        { "c001_000-atama_2", {}, false,
            { { { 250, 275, 0.5f, 0.5f, HEAD }, { 250, 275, 0.5f, 0.5f, BODY }, { 0, 360, 0, 0, BODY } } } },
        { "C002_000b-bmerge10_1", {}, false, { { { 42, 56, 0.6f, 0.95f, BODY }, {}, {} } } },
    };
    constexpr uint32_t OWN = COMBINED_OUTFIT_OWN; // the piece as it is
    // By outfit and character, their pieces (combined_outfit_colours).
    constexpr uint32_t OUTFIT_COLOURS[OUTFITS][8][PIECES] = {
        // Peach's Birthday Cake: a wedding party.
        { { 0x202024, 0xF4F4F4, 0x202024 }, { 0x202024, 0xF4F4F4, 0x202024 }, { 0xFAFAFA, 0xFF9CCC, 0xFAFAFA },
            { 0xFFB0CC, 0xFFD800, OWN }, { 0x202024, 0xF4F4F4, 0x202024 }, { 0x3A2A22, 0x202024, OWN },
            { 0x202024, 0xF4F4F4, OWN }, { 0xFFB050, OWN, OWN } },
        // Wario's Battle Canyon: soldiers' drab, and Bob-omb Buddies' colours.
        { { OWN, 0x4C5A2C, 0x38441F }, { OWN, 0x4C5A2C, 0x38441F }, { 0x5C6C36, 0x38441F, 0x5C6C36 },
            { 0x7A30B8, 0xE020A0, OWN }, { OWN, 0x4C5A2C, 0x38441F }, { 0x4A4A50, 0xF0C800, OWN },
            { OWN, 0x4C5A2C, 0x38441F }, { 0x4C5A2C, OWN, OWN } },
        // Bowser Land: his shell's green and his mane's orange.
        { { OWN, 0x1C6A30, 0x2A2A2E }, { OWN, 0x0F4A22, 0x2A2A2E }, { 0x1C6A30, 0xE07010, 0x1C6A30 },
            { 0x1C5A2C, 0xE07010, OWN }, { OWN, 0x1C6A30, 0x2A2A2E }, { 0x4A2A14, 0x1C6A30, OWN },
            { OWN, 0x1C6A30, 0x2A2A2E }, { 0x1C6A30, OWN, OWN } },
        // Chilly Waters: snow, with their own colours pale.
        { { 0xF4F6FA, 0xF4F6FA, 0xE89090 }, { 0xF4F6FA, 0xF4F6FA, 0x8CD49A }, { 0xFAFCFF, 0xFFA8D0, 0xFAFCFF },
            { 0xEEF2F6, 0x30C8E8, OWN }, { 0xF4F6FA, 0xF4F6FA, 0xF0D878 }, { 0xC4C8CC, OWN, OWN },
            { 0xF4F6FA, 0xF4F6FA, 0xA890D8 }, { 0xF8C890, OWN, OWN } },
        // Creepy Cavern: earth, over their own colours dark.
        { { OWN, 0x6A4424, 0x8A1818 }, { OWN, 0x6A4424, 0x1C5A28 }, { 0x6A4424, 0xFF80C0, 0x6A4424 },
            { 0x34343A, 0xF0F0F0, OWN }, { OWN, 0x6A4424, 0xA88010 }, { 0x808288, 0x6A4424, OWN },
            { OWN, 0x6A4424, 0x3C1C70 }, { 0xC87020, OWN, OWN } },
    };

    // The piece a colour (RGB) is of, among those that `can` pick; -1 if none.
    int piece_of(const Dresser& who, const uint8_t* c, auto can) {
        const float r = c[0] / 255.0f, g = c[1] / 255.0f, b = c[2] / 255.0f;
        const float hi = std::max({ r, g, b }), chroma = hi - std::min({ r, g, b });
        float hue = chroma <= 0 ? 0 : hi == r ? (g - b) / chroma : hi == g ? (b - r) / chroma + 2 : (r - g) / chroma + 4;
        hue = std::fmod(hue * 60 + 360, 360.0f);
        for (int i = 0; i < PIECES; i++) {
            const Piece& p = who.pieces[i];
            if (p.on && can(i) && (p.value == 0 ? hi < 0.12f : chroma > 0 && chroma / hi >= p.saturation
                    && ((hue >= p.from && hue <= p.to) || (hue - 360 >= p.from && hue - 360 <= p.to)))) {
                return i;
            }
        }
        return -1;
    }
    void dye(uint8_t* c, const Piece& p, uint32_t colour) {
        const float hi = std::max({ c[0], c[1], c[2] }) / 255.0f, shade = p.value == 0 ? 0.9f : std::min(1.25f, hi / p.value);
        for (int i = 0; i < 3; i++) {
            c[i] = (uint8_t)std::clamp(std::lround((colour >> (16 - 8 * i) & 0xFF) * shade), 0L, 255L);
        }
    }

    // Keeps the cap's letter as it was on a cap of another colour: Mario's M and Luigi's L are of their caps' own, on
    // white. Those texels (the groups of the cap's colour, by `cap`, with white around them, clear of the
    // texture's top and bottom, which the cap itself reaches) take a colour of their own,
    // the letter's, in `palette`: a free one, or that of the two most alike.
    void keep_letter(Bytes& texture, Bytes& palette, const Bytes& was, const std::vector<bool>& cap) {
        const int w = u16(texture, 5), h = u16(texture, 7);
        const int bits = w * h == 0 ? 0 : (int)(u32(texture, 13) * 8 / (w * h));
        const size_t count = u16(palette, 2);
        if ((bits != 4 && bits != 8) || texture.size() < 17 + (size_t)w * h * bits / 8 || count == 0 || cap.size() != count) {
            return;
        }
        std::vector<int> texels(w * h);
        for (int i = 0; i < w * h; i++) {
            texels[i] = bits == 8 ? texture[17 + i] : texture[17 + i / 2] >> (i % 2 ? 0 : 4) & 15;
            if (texels[i] >= (int)count) {
                return;
            }
        }
        std::vector<bool> seen(w * h), letter(w * h);
        std::vector<int> inked(count);
        for (int start = 0; start < w * h; start++) {
            if (seen[start] || !cap[texels[start]]) {
                continue;
            }
            std::vector<int> group{ start };
            seen[start] = true;
            int white = 0, other = 0;
            bool inside = true;
            for (size_t n = 0; n < group.size(); n++) {
                const int x = group[n] % w, y = group[n] / w;
                inside = inside && y > 0 && y < h - 1;
                for (const auto& [dx, dy] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
                    if (x + dx < 0 || x + dx >= w || y + dy < 0 || y + dy >= h) {
                        continue;
                    }
                    const int at = (y + dy) * w + x + dx;
                    if (!cap[texels[at]]) {
                        const uint8_t* c = &was[4 + 4 * texels[at]];
                        (std::min({ c[0], c[1], c[2] }) >= 0x80 ? white : other)++;
                    }
                    else if (!seen[at]) {
                        seen[at] = true;
                        group.push_back(at);
                    }
                }
            }
            if (inside && group.size() >= 4 && white >= 4 && white > 4 * other) {
                for (int at : group) {
                    letter[at] = true;
                    inked[texels[at]]++;
                }
            }
        }
        const size_t ink = std::max_element(inked.begin(), inked.end()) - inked.begin();
        if (inked[ink] == 0) {
            return;
        }
        const std::array<uint8_t, 4> colour{ was[4 + 4 * ink], was[5 + 4 * ink], was[6 + 4 * ink], was[7 + 4 * ink] };
        size_t free = count;
        if (count < (size_t)1 << bits) {
            palette.resize(4 + 4 * count);
            palette.insert(palette.end(), 4, 0);
            set16(palette, 2, (uint16_t)(count + 1));
            texture[4] = (uint8_t)(count + 1);
        }
        else {
            size_t like = 0;
            int least = 1 << 30;
            for (size_t a = 0; a < count; a++) {
                for (size_t b = 0; b < a; b++) {
                    int apart = 0;
                    for (int i = 0; i < 4; i++) {
                        const int d = palette[4 + 4 * a + i] - palette[4 + 4 * b + i];
                        apart += d * d;
                    }
                    if (apart < least) {
                        least = apart, free = a, like = b;
                    }
                }
            }
            std::replace(texels.begin(), texels.end(), (int)free, (int)like);
        }
        std::copy(colour.begin(), colour.end(), &palette[4 + 4 * free]);
        for (int i = 0; i < w * h; i++) {
            const uint8_t v = (uint8_t)(letter[i] ? free : texels[i]);
            uint8_t& at = texture[17 + (bits == 8 ? i : i / 2)];
            at = bits == 8 ? v : i % 2 ? (uint8_t)((at & 0xF0) | v) : (uint8_t)((at & 0x0F) | v << 4);
        }
    }
}

std::array<uint32_t, 3> combined_outfit_colours(int character, int outfit) {
    static_assert(PIECES == 3);
    if (character < 0 || character > 7 || outfit < 0 || outfit >= OUTFITS) {
        return { OWN, OWN, OWN };
    }
    const uint32_t* c = OUTFIT_COLOURS[outfit][character];
    return { c[0], c[1], c[2] };
}

std::vector<uint8_t> combined_outfit(const std::vector<uint8_t>& form, int character, int outfit) {
    std::optional<Model> model = model_of(form);
    if (!model || character < 0 || character > 7 || outfit < 0 || outfit >= OUTFITS) {
        return {};
    }
    const Dresser& who = DRESSERS[character];
    const uint32_t* colours = OUTFIT_COLOURS[outfit][character];
    if (!model->mesh(std::string(who.head))) {
        return {};
    }
    const uint16_t first_names = (uint16_t)model->names.size();
    int dyed = 0;

    // A texture as the meshes of one place wear it: its name's number, a new one if the outfit changes it there. MP2 and
    // MP3 draw one texture for all of a name among the models loaded together, so a new one's name is this outfit's. The
    // face's keeps its name, by which the games put on another expression.
    std::map<std::pair<uint16_t, uint8_t>, uint16_t> worn;
    auto texture_on = [&](uint16_t id, uint8_t place) -> uint16_t {
        const auto [at, added] = worn.try_emplace({ id, place }, id);
        const Model::Chunk* texture = added ? model->chunk("BMP1", id) : nullptr;
        if (!texture || texture->data.size() <= 17 || id >= first_names) {
            return at->second;
        }
        const Model::Chunk* palette = model->chunk("PAL1", u16(texture->data, 9));
        if (!palette || palette->data.size() < 4 + 4 * (size_t)u16(palette->data, 2)) {
            return id;
        }
        const std::string name = model->names[id];
        const bool face = name.find("_0_DEF") != std::string::npos;
        Bytes pixels = texture->data, palettes = palette->data;
        const Bytes was = palettes;
        std::vector<bool> cap(u16(palettes, 2));
        bool changed = false;
        for (size_t i = 0; i < cap.size(); i++) {
            uint8_t* c = &palettes[4 + 4 * i];
            const int piece = piece_of(who, c, [&](int p) {
                return (who.pieces[p].on & place) && (!face || who.pieces[p].face); });
            if (piece >= 0 && colours[piece] != OWN) {
                dye(c, who.pieces[piece], colours[piece]);
                changed = true;
                cap[i] = place == HEAD;
            }
        }
        if (!changed) {
            return id;
        }
        dyed++;
        const uint16_t palette_id = u16(palettes, 0);
        if (face) {
            model->chunk("PAL1", palette_id)->data = palettes;
            return id;
        }
        if (who.letter && place == HEAD) {
            keep_letter(pixels, palettes, was, cap);
        }
        const uint16_t made = (uint16_t)model->names.size();
        const std::string prefix = "o" + std::to_string(outfit) + (place == HEAD ? "h" : place == SLEEVES ? "a" : "b");
        model->names.push_back(prefix + name);
        model->names.push_back(prefix + "p" + name);
        set16(pixels, 0, made);
        set16(pixels, 9, (uint16_t)(made + 1));
        set16(palettes, 0, (uint16_t)(made + 1));
        auto put = [&](const char* tag, Bytes data) {
            const auto last = std::find_if(model->chunks.rbegin(), model->chunks.rend(),
                [&](const Model::Chunk& c) { return c.tag == tag; });
            model->chunks.insert(last.base(), { tag, std::move(data) });
        };
        put("BMP1", std::move(pixels));
        put("PAL1", std::move(palettes));
        return worn[{ id, place }] = made;
    };

    std::vector<uint8_t> place(model->faces.size(), BODY);
    for (const Mesh& m : model->meshes) {
        const bool arm = std::any_of(who.arms.begin(), who.arms.end(), [&](std::string_view a) { return !a.empty() && m.name == a; });
        std::fill_n(place.begin() + m.first, m.count, m.name == who.head ? HEAD : arm ? SLEEVES : BODY);
    }
    Bytes faces = model->chunk("FAC1")->data, attributes = model->chunk("ATR1")->data;
    std::map<std::pair<int, uint16_t>, int> made; // an attribute with another texture: the one made for it
    size_t at = 7;
    for (size_t i = 0; i < model->faces.size(); i++) {
        const Face& f = model->faces[i];
        at += 2 + 12 * f.corners.size() + 4;
        if (f.attribute < 0) {
            continue;
        }
        const uint16_t id = u16(attributes, 2 + 13 * f.attribute + 10), now = texture_on(id, place[i]);
        if (now == id) {
            continue;
        }
        const auto [entry, added] = made.try_emplace({ f.attribute, now }, u16(attributes, 0));
        if (added) {
            const Bytes like(attributes.begin() + 2 + 13 * f.attribute, attributes.begin() + 15 + 13 * f.attribute);
            attributes.resize(2 + 13 * (size_t)u16(attributes, 0));
            attributes.insert(attributes.end(), like.begin(), like.end());
            set16(attributes, attributes.size() - 3, now);
            set16(attributes, 0, (uint16_t)(u16(attributes, 0) + 1));
        }
        set16(faces, at - 2, (uint16_t)entry->second);
    }
    model->chunk("FAC1")->data = std::move(faces);
    model->chunk("ATR1")->data = std::move(attributes);

    // The parts with no texture, by their materials' colours.
    Bytes& materials = model->chunk("COL1")->data;
    for (size_t c = 0; c < u16(materials, 0); c++) {
        const int piece = piece_of(who, &materials[2 + 4 * c], [&](int p) {
            return (who.pieces[p].on & BODY) && who.pieces[p].value > 0; });
        if (piece >= 0 && colours[piece] != OWN) {
            dye(&materials[2 + 4 * c], who.pieces[piece], colours[piece]);
            dyed++;
        }
    }
    if (dyed == 0) {
        return {};
    }

    // The textures no face wears any more go, with their palettes. The games' loaders look up every attribute's texture,
    // a face's or not, and hang on one that is not there: an attribute left on a texture that goes takes one made from it.
    std::vector<uint16_t> used, palettes;
    for (const auto& [key, id] : worn) {
        used.push_back(id);
    }
    Bytes& entries = model->chunk("ATR1")->data;
    for (size_t a = 0; a < u16(entries, 0); a++) {
        const size_t names = 2 + 13 * a + 10;
        const uint16_t id = u16(entries, names);
        if (std::find(used.begin(), used.end(), id) != used.end()) {
            continue;
        }
        const auto instead = worn.lower_bound({ id, (uint8_t)0 });
        if (instead != worn.end() && instead->first.first == id) {
            set16(entries, names, instead->second);
        } else {
            used.push_back(id);
        }
    }
    const auto has = [](const std::vector<uint16_t>& in, uint16_t id) { return std::find(in.begin(), in.end(), id) != in.end(); };
    std::erase_if(model->chunks, [&](const Model::Chunk& c) { return c.tag == "BMP1" && !has(used, u16(c.data, 0)); });
    for (const Model::Chunk& c : model->chunks) {
        if (c.tag == "BMP1") {
            palettes.push_back(u16(c.data, 9));
        }
    }
    std::erase_if(model->chunks, [&](const Model::Chunk& c) { return c.tag == "PAL1" && !has(palettes, u16(c.data, 0)); });

    Bytes strg;
    add16(strg, (uint16_t)model->names.size());
    for (const std::string& n : model->names) {
        strg.push_back((uint8_t)n.size());
    }
    for (const std::string& n : model->names) {
        strg.insert(strg.end(), n.begin(), n.end());
    }
    model->chunk("STRG")->data = std::move(strg);
    Bytes out{ 'F', 'O', 'R', 'M', 0, 0, 0, 0, 'H', 'B', 'I', 'N' };
    for (const Model::Chunk& c : model->chunks) {
        out.insert(out.end(), c.tag.begin(), c.tag.end());
        add32(out, (uint32_t)c.data.size());
        out.insert(out.end(), c.data.begin(), c.data.end());
        out.resize(out.size() + (out.size() & 1));
    }
    const uint32_t size = (uint32_t)out.size() - 8;
    for (int i = 0; i < 4; i++) {
        out[4 + i] = (uint8_t)(size >> (24 - 8 * i));
    }
    return out;
}

std::vector<uint8_t> combined_outfit_face(const std::vector<uint8_t>& picture, int character, int outfit) {
    if (character < 0 || character > 7 || outfit < 0 || outfit >= OUTFITS || picture.size() < 0x1C) {
        return {};
    }
    const Dresser& who = DRESSERS[character];
    const uint32_t* colours = OUTFIT_COLOURS[outfit][character];
    const size_t palette = u32(picture, 0xC), count = picture[0x1A];
    if (palette + 2 * count > picture.size()) {
        return {};
    }
    Bytes out = picture;
    bool changed = false;
    for (size_t at = palette; at < palette + 2 * count; at += 2) {
        const uint16_t was = u16(out, at);
        uint8_t c[3] = { (uint8_t)((was >> 11) * 255 / 31), (uint8_t)((was >> 6 & 31) * 255 / 31), (uint8_t)((was >> 1 & 31) * 255 / 31) };
        const int piece = piece_of(who, c, [&](int p) { return who.pieces[p].face; });
        if (piece >= 0 && colours[piece] != OWN) {
            dye(c, who.pieces[piece], colours[piece]);
            set16(out, at, (uint16_t)((c[0] >> 3) << 11 | (c[1] >> 3) << 6 | (c[2] >> 3) << 1 | (was & 1)));
            changed = true;
        }
    }
    return changed ? out : Bytes();
}
