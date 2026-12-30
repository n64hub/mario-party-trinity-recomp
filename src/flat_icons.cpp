#include "flat_icons.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

#include "../lib/mario-party-3-recomp/src/game/models.h"
#include "../lib/mario-party-3-recomp/src/game/rom_files.h"

namespace {
    using namespace flat_icons;

    // What a pixel of a head becomes: the character's colour, bare (the block's colour in MP2's icons, the character's in
    // MP1's), or a mark, of the lines' colour.
    enum Part : uint8_t { NOTHING, COLOUR, COLOUR2, BARE, BARE2, INK };
    struct Head {
        int w = 0, h = 0;
        std::vector<uint8_t> parts;
    };

    // What a model's colours become: those from one hue to another (in degrees), of so much colour, and so light. A line
    // goes between any two parts, so a second one of either kind (a nose, a spot) is told from the first by that alone.
    struct Rule {
        Part part;
        float from = 0, to = 360;
        float grey = 0, vivid = 1;
        float dark = 0, light = 1;
    };
    struct Look {
        float yaw, pitch;     // how the head is turned, in degrees; more yaw is further to the left
        uint32_t mp1, mp2;    // its colour on MP1's orange blocks and on MP2's yellow ones
        float mark;           // how much a mark is thickened, in pixels
        float least;          // a patch smaller than this, of all of the head, is as what is around it: an emblem
        bool lines;           // whether MP1's has the lines between its parts, or its marks alone as its Mario and Peach
        Rule rules[5];        // the first that fits; else BARE
        float marks = 0;      // the marks with their middle higher than this, of its height, are none: brows and eyes
    };
    constexpr Rule none{ BARE };
#define TOAD(from, to) { { INK, 0, 360, 0, 1, 0, 0.25f }, { COLOUR2, from, to, 0.3f }, { COLOUR, 0, 360, 0, 0.3f }, none, none }
#define BABY_BOWSER(from, to) { { INK, 0, 360, 0, 1, 0, 0.15f }, { INK, -20, 20, 0.6f, 1, 0, 0.4f }, \
        { COLOUR, from, to, 0.3f, 1, 0.35f }, { COLOUR, -20, 32, 0.6f }, none }
    constexpr Look LOOKS[] = {
        { 60, 5, 0x9530D8, 0x8E28D8, 1.3f, 0.08f, false, { { INK, 0, 360, 0, 1, 0, 0.17f }, { COLOUR, 230, 290, 0.4f },
            { BARE2, 310, 355, 0.5f }, none, none }, 0.55f }, // Waluigi
        { 40, 0, 0xCF5208, 0xF07010, 0.5f, 0.05f, false, { { INK, 215, 250, 0.4f }, { COLOUR, 5, 40, 0.75f }, { COLOUR2, 0, 360, 0, 0.15f },
            { COLOUR2, -20, 4, 0.7f }, { COLOUR2, 140, 200, 0.4f } } }, // Daisy
        { 25, 0, 0x2860F0, 0x2860F0, 0.35f, 0.04f, true, TOAD(200, 250) },         // Toad, blue
        { 25, 0, 0x20D8B0, 0x10C8A0, 0.35f, 0.04f, true, TOAD(140, 190) },         // Battle T
        { 52, 0, 0x6010A0, 0x6010A0, 0.3f, 0.03f, true, BABY_BOWSER(250, 300) },   // Baby Bowser, with a purple shell
        { 52, 0, 0xA01020, 0xA01020, 0.3f, 0.03f, true, BABY_BOWSER(-30, 0) },     // with a red shell
        { 52, 0, 0x2040B0, 0x2040B0, 0.3f, 0.03f, true, BABY_BOWSER(200, 250) },   // with a blue one
        { 40, 0, 0xF8E028, 0xF8B000, 0.3f, 0.03f, true, { { INK, 0, 360, 0, 1, 0, 0.2f }, { BARE2, 180, 205, 0.6f },
            { COLOUR, -319, 17, 0.45f }, { COLOUR, 0, 360, 0, 0.2f }, none } }, // Belltop
        { 25, 0, 0xF8D020, 0xF8B000, 0.35f, 0.04f, true, TOAD(38, 60) },           // Toad, yellow
    };
#undef TOAD
#undef BABY_BOWSER
    Head heads[std::size(LOOKS)];

    Part part_of(uint32_t rgba, const Look& look) {
        if ((rgba & 0xFF) < 128) {
            return NOTHING;
        }
        const float r = (rgba >> 24) / 255.0f, g = (rgba >> 16 & 0xFF) / 255.0f, b = (rgba >> 8 & 0xFF) / 255.0f;
        const float light = std::max({ r, g, b }), chroma = light - std::min({ r, g, b });
        const float vivid = light <= 0 ? 0 : chroma / light;
        float hue = chroma <= 0 ? 0 : light == r ? (g - b) / chroma : light == g ? (b - r) / chroma + 2 : (r - g) / chroma + 4;
        hue = std::fmod(hue * 60 + 360, 360.0f);
        for (const Rule& of : look.rules) {
            const auto in = [&](float h) { return h >= of.from && h <= of.to; };
            if ((in(hue) || in(hue - 360)) && vivid >= of.grey && vivid <= of.vivid && light >= of.dark && light <= of.light) {
                return of.part;
            }
        }
        return BARE;
    }

    // The patches smaller than `least` pixels made what most of their edge is on; of marks, those smaller than `mark` and
    // those with their middle above the row `top`.
    void tidy(Head& head, size_t least, size_t mark, float top) {
        for (const bool marks : { true, false }) {
            std::vector<bool> seen(head.parts.size());
            for (size_t first = 0; first < head.parts.size(); first++) {
                const uint8_t part = head.parts[first];
                if (seen[first] || part == NOTHING || (part == INK) != marks) {
                    continue;
                }
                std::vector<size_t> patch{ first };
                size_t edge[INK + 1]{}, rows = 0;
                seen[first] = true;
                for (size_t i = 0; i < patch.size(); i++) {
                    const int x = (int)(patch[i] % head.w), y = (int)(patch[i] / head.w);
                    rows += y;
                    for (const auto& [u, v] : { std::pair{ x - 1, y }, { x + 1, y }, { x, y - 1 }, { x, y + 1 } }) {
                        if (u < 0 || v < 0 || u >= head.w || v >= head.h) {
                            continue;
                        }
                        const size_t k = (size_t)v * head.w + u;
                        if (head.parts[k] != part) {
                            edge[head.parts[k]]++;
                        }
                        else if (!seen[k]) {
                            seen[k] = true;
                            patch.push_back(k);
                        }
                    }
                }
                const bool small = patch.size() < (marks ? mark : part == COLOUR || part == BARE ? least : least / 2);
                if ((small || (marks && rows < top * patch.size())) && edge[COLOUR] + edge[COLOUR2] + edge[BARE] + edge[BARE2] > 0) {
                    const uint8_t to = part == COLOUR2 && edge[COLOUR] > 0 ? (uint8_t)COLOUR : (uint8_t)(std::max_element(edge + COLOUR, edge + INK) - edge);
                    for (size_t k : patch) {
                        head.parts[k] = to;
                    }
                }
            }
        }
    }
}

void flat_icons::take(std::span<const uint8_t> rom, int icon, std::span<const uint8_t> model, int top) {
    struct Own { uint32_t dir, file; int top; };
    constexpr Own OWN[GUESTS] = { { 8, 0xA0, 12 }, { 9, 0, 13 } };
    constexpr int DRAWN = 216;
    if (icon < 0 || icon >= (int)std::size(LOOKS)) {
        return;
    }
    std::vector<uint8_t> own;
    if (icon < GUESTS) {
        top = OWN[icon].top;
        own = mp3::read_file(rom, OWN[icon].dir, OWN[icon].file);
        if (own.size() < 4) {
            return;
        }
        own = mp3::joined(own, top);
        model = own;
    }
    const Look& look = LOOKS[icon];
    std::vector<mp3::Joint> joints = mp3::read_joints(model);
    if (top < 0 || top >= (int)joints.size()) {
        return;
    }
    // Turned by itself, whatever it hangs on.
    joints[top].parent = -1;
    joints[top].turn = { look.pitch, -look.yaw - 25, 0 };
    const mp3::Picture p = mp3::draw_model(model, joints, top, DRAWN, DRAWN);
    Head out{ p.w, p.h, {} };
    out.parts.reserve(p.rgba.size());
    for (uint32_t c : p.rgba) {
        out.parts.push_back(part_of(c, look));
    }
    const size_t all = out.parts.size() - std::count(out.parts.begin(), out.parts.end(), NOTHING);
    tidy(out, (size_t)(look.least * all), all / 800, look.marks * out.h);
    heads[icon] = std::move(out);
}

std::vector<uint32_t> flat_icons::draw(int icon, Style style, uint32_t block, uint32_t line) {
    if (icon < 0 || icon >= (int)std::size(LOOKS) || heads[icon].parts.empty()) {
        return {};
    }
    const Head& head = heads[icon];
    // Drawn eight times as big. In pixels of the icon: how big the head is, and how far a line goes around it, to each
    // side of where its colour ends, and around a mark.
    constexpr int FINE = 8, W = SIZE * FINE;
    struct Pen { float size, around, between; };
    const Pen pen = style == Style::MP1 ? Pen{ 24, 2.2f, 0.45f } : Pen{ 28.5f, 1.2f, 0.55f };
    std::vector<uint8_t> parts(W * W);
    const float zoom = pen.size * FINE / std::max(head.w, head.h);
    for (int y = 0; y < W; y++) {
        for (int x = 0; x < W; x++) {
            const int u = (int)std::floor((x + 0.5f - W / 2) / zoom + head.w / 2.0f), v = (int)std::floor((y + 0.5f - W / 2) / zoom + head.h / 2.0f);
            if (u >= 0 && v >= 0 && u < head.w && v < head.h) {
                parts[y * W + x] = head.parts[(size_t)v * head.w + u];
            }
        }
    }
    std::vector<uint8_t> lined(W * W);
    const auto around = [&](float reach, auto&& from, auto&& to) {
        const int r = (int)std::ceil(reach * FINE);
        const float most = reach * FINE * reach * FINE;
        for (int y = 0; y < W; y++) {
            for (int x = 0; x < W; x++) {
                if (reach <= 0 || !from(x, y)) {
                    continue;
                }
                for (int v = std::max(0, y - r); v <= std::min(W - 1, y + r); v++) {
                    for (int u = std::max(0, x - r); u <= std::min(W - 1, x + r); u++) {
                        if ((u - x) * (u - x) + (v - y) * (v - y) <= most && to(parts[v * W + u])) {
                            lined[v * W + u] = 1;
                        }
                    }
                }
            }
        }
    };
    const auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= W || y >= W ? (uint8_t)NOTHING : parts[y * W + x]; };
    const auto borders = [&](int x, int y, auto&& other) { return other(at(x - 1, y)) || other(at(x + 1, y)) || other(at(x, y - 1)) || other(at(x, y + 1)); };
    const auto any = [](uint8_t) { return true; };
    around(pen.around, [&](int x, int y) { return at(x, y) != NOTHING && borders(x, y, [](uint8_t p) { return p == NOTHING; }); },
        [](uint8_t p) { return p == NOTHING; });
    around(style == Style::MP1 && !LOOKS[icon].lines ? 0 : pen.between, [&](int x, int y) {
        const uint8_t own = at(x, y);
        return own != NOTHING && own != INK && borders(x, y, [&](uint8_t p) { return p > own && p != INK; });
    }, any);
    around(LOOKS[icon].mark, [&](int x, int y) { return at(x, y) == INK; }, any);

    const uint32_t own = style == Style::MP1 ? LOOKS[icon].mp1 : LOOKS[icon].mp2;
    std::vector<uint32_t> out;
    for (int i = 0; i < SIZE * SIZE; i++) {
        int lines = 0, colour = 0;
        for (int v = 0; v < FINE; v++) {
            for (int u = 0; u < FINE; u++) {
                const int k = (i / SIZE * FINE + v) * W + i % SIZE * FINE + u;
                lines += lined[k];
                colour += !lined[k] && (parts[k] == COLOUR || parts[k] == COLOUR2 || (parts[k] != NOTHING && style == Style::MP1));
            }
        }
        // In quarters, so that there are few colours.
        constexpr int ALL = FINE * FINE, PARTS = 4;
        lines = (lines * PARTS + ALL / 2) / ALL;
        colour = std::min((colour * PARTS + ALL / 2) / ALL, PARTS - lines);
        uint32_t c = 0;
        for (int shift : { 16, 8, 0 }) {
            const auto of = [&](uint32_t c) { return (int)(c >> shift & 0xFF); };
            c |= (uint32_t)((of(line) * lines + of(own) * colour + of(block) * (PARTS - lines - colour) + PARTS / 2) / PARTS) << shift;
        }
        out.push_back(c);
    }
    return out;
}
