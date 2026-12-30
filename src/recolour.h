#pragma once
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

// What src/yoshi.cpp and src/character_colours.cpp share: colours read from and written to a game's files where they lie,
// and a palette made to hold the ones its pixels become.
namespace recolour {
    struct Rgb {
        float c[3];
        bool operator==(const Rgb&) const = default;
    };

    // 0 at `from`, 1 at `to` and past it.
    inline float ramp(float v, float from, float to) { return std::clamp((v - from) / (to - from), 0.0f, 1.0f); }

    inline uint16_t u16(std::span<const uint8_t> d, size_t at) { return at + 2 > d.size() ? 0 : (uint16_t)(d[at] << 8 | d[at + 1]); }
    inline uint32_t u32(std::span<const uint8_t> d, size_t at) { return (uint32_t)u16(d, at) << 16 | u16(d, at + 2); }

    // Colours as the files have them: RGBA5551 in pictures, RGBA8888 in models.
    struct Rgba16 {
        static constexpr size_t SIZE = 2;
        static Rgb read(const uint8_t* p) {
            const int v = p[0] << 8 | p[1];
            return { { (v >> 11) * 255 / 31.0f, (v >> 6 & 31) * 255 / 31.0f, (v >> 1 & 31) * 255 / 31.0f } };
        }
        static void write(uint8_t* p, const Rgb& c) {
            auto five = [&](int i) { return (int)std::lround(std::clamp(c.c[i], 0.0f, 255.0f) * 31 / 255); };
            const int v = five(0) << 11 | five(1) << 6 | five(2) << 1 | (p[1] & 1);
            p[0] = (uint8_t)(v >> 8);
            p[1] = (uint8_t)v;
        }
    };
    struct Rgba32 {
        static constexpr size_t SIZE = 4;
        static Rgb read(const uint8_t* p) { return { { (float)p[0], (float)p[1], (float)p[2] } }; }
        static void write(uint8_t* p, const Rgb& c) {
            for (int i = 0; i < 3; i++) {
                p[i] = (uint8_t)std::lround(std::clamp(c.c[i], 0.0f, 255.0f));
            }
        }
    };

    // Pixels of 4 or 8 bits, each an entry of a palette.
    struct Pixels {
        std::span<uint8_t> data;
        int bits;
        size_t count() const { return data.size() * 8 / bits; }
        int get(size_t i) const { return bits == 8 ? data[i] : data[i / 2] >> (i % 2 ? 0 : 4) & 15; }
        void set(size_t i, int v) {
            uint8_t& at = data[bits == 8 ? i : i / 2];
            at = bits == 8 ? (uint8_t)v : i % 2 ? (uint8_t)((at & 0xF0) | v) : (uint8_t)((at & 0x0F) | v << 4);
        }
    };

    // The pixels of `parts`, all in one palette, in the colour `turn` (of a pixel's colour, part and number) gives each,
    // in the `colours` entries `palette` has. An entry whose pixels all turn alike turns itself; where some do and
    // others don't (a mouth's red and a shoe's, another character's green) both need one, and if there are too few, the
    // two colours it shows least on become one. `weight` is how much a pixel (part and number) counts
    // there; with one, colours far apart count as further still, so a small dark spot isn't lost to a large shade.
    struct Alike { float operator()(size_t, size_t) const { return 1; } };
    template <typename Format, typename Turn, typename Weight = Alike>
    bool recolour_pixels(std::span<Pixels> parts, std::span<uint8_t> palette, int colours, Turn&& turn, Weight weight = {}) {
        struct Ink { Rgb colour; int from; float count; int into; };
        colours = std::min({ colours, (int)(palette.size() / Format::SIZE), 256 });
        for (const Pixels& p : parts) {
            colours = std::min(colours, 1 << p.bits);
        }
        std::vector<Ink> inks;
        std::vector<std::vector<int>> of(colours); // the inks each entry's pixels have become
        std::vector<std::vector<int>> ink(parts.size()); // each part's pixels'
        bool changed = false;
        for (size_t part = 0; part < parts.size(); part++) {
            ink[part].assign(parts[part].count(), -1);
            for (size_t i = 0; i < ink[part].size(); i++) {
                const int entry = parts[part].get(i);
                if (entry >= colours) {
                    continue;
                }
                const Rgb was = Format::read(&palette[entry * Format::SIZE]), now = turn(was, part, i);
                changed = changed || !(now == was);
                int& mine = ink[part][i];
                for (int k : of[entry]) {
                    if (inks[k].colour == now) {
                        mine = k;
                    }
                }
                if (mine < 0) {
                    mine = (int)inks.size();
                    of[entry].push_back(mine);
                    inks.push_back({ now, entry, 0, -1 });
                }
                inks[mine].count += weight(part, i);
            }
        }
        if (!changed) {
            return false;
        }
        const auto seen = [&](int entry) { return (palette[entry * Format::SIZE + Format::SIZE - 1] & (Format::SIZE == 2 ? 1 : 255)) != 0; };
        // Each ink's nearest after it, looked for again only where that one or it has changed: a merged ink counts for more,
        // so it comes no nearer to the others.
        struct Near { float d; size_t to; };
        std::vector<Near> near(inks.size(), { 1e30f, 0 });
        const auto look = [&](size_t i) {
            near[i] = { 1e30f, 0 };
            for (size_t j = i + 1; j < inks.size() && inks[i].into < 0; j++) {
                if (inks[j].into >= 0 || seen(inks[i].from) != seen(inks[j].from)) {
                    continue;
                }
                float d = 0;
                for (int c = 0; c < 3; c++) {
                    d += (inks[i].colour.c[c] - inks[j].colour.c[c]) * (inks[i].colour.c[c] - inks[j].colour.c[c]);
                }
                d *= (std::is_same_v<Weight, Alike> ? 1 : std::sqrt(d)) * std::min(inks[i].count, inks[j].count);
                if (d < near[i].d) {
                    near[i] = { d, j };
                }
            }
        };
        for (size_t i = 0; inks.size() > (size_t)colours && i < inks.size(); i++) {
            look(i);
        }
        for (size_t left = inks.size(); left > (size_t)colours; left--) {
            size_t a = 0, b = 0;
            float least = 1e30f;
            for (size_t i = 0; i < inks.size(); i++) {
                if (near[i].d < least) {
                    least = near[i].d, a = i, b = near[i].to;
                }
            }
            if (b == 0) {
                return false; // no two alike in what is seen of them: as it was
            }
            if (inks[a].count < inks[b].count) {
                std::swap(a, b);
            }
            inks[a].count += inks[b].count;
            inks[b].into = (int)a;
            for (size_t i = 0; i < inks.size(); i++) {
                if (i == a || i == b || (near[i].d < 1e30f && (near[i].to == a || near[i].to == b))) {
                    look(i);
                }
            }
        }
        // Each ink's entry: its own where it is free, else one no ink has.
        std::vector<int> entry(inks.size(), -1);
        std::vector<bool> taken(colours);
        for (size_t i = 0; i < inks.size(); i++) {
            if (inks[i].into < 0 && !taken[inks[i].from]) {
                entry[i] = inks[i].from;
                taken[inks[i].from] = true;
            }
        }
        const std::vector<uint8_t> was(palette.begin(), palette.end());
        for (size_t i = 0; i < inks.size(); i++) {
            if (inks[i].into >= 0) {
                continue;
            }
            if (entry[i] < 0) {
                entry[i] = (int)(std::find(taken.begin(), taken.end(), false) - taken.begin());
                taken[entry[i]] = true;
            }
            uint8_t* to = &palette[entry[i] * Format::SIZE];
            std::copy_n(&was[inks[i].from * Format::SIZE], Format::SIZE, to); // its alpha
            Format::write(to, inks[i].colour);
        }
        for (size_t part = 0; part < parts.size(); part++) {
            for (size_t i = 0; i < ink[part].size(); i++) {
                int k = ink[part][i];
                while (k >= 0 && inks[k].into >= 0) {
                    k = inks[k].into;
                }
                if (k >= 0) {
                    parts[part].set(i, entry[k]);
                }
            }
        }
        return true;
    }

    // The green of Bowser's shell, bluer than Luigi's cap and Yoshi's skin: one in a Bowser suit has it behind them.
    inline bool of_shell(const Rgb& c) { return c.c[2] - c.c[0] > 0.2f * c.c[1] && c.c[1] > c.c[2]; }
    inline bool bowser_suit(std::string_view name) {
        return (name.starts_with("c0") && name.substr(4).starts_with("b_1")) || name.starts_with("kuppa_")
            || (name.starts_with("w") && name.substr(2).starts_with("ku_"));
    }

    // Of a face drawn on a ground of one colour (texel `ground`'s): that ground, and the texels it blends into the face's
    // outline by.
    template <typename Colour>
    std::vector<bool> grounds(size_t w, size_t h, size_t ground, Colour&& colour) {
        std::vector<bool> is(w * h);
        for (size_t i = 0; i < w * h; i++) {
            for (size_t n = 0; n < 9; n++) {
                const size_t x = i % w + n % 3, y = i / w + n / 3; // one more than the neighbour's
                is[i] = is[i] || (x >= 1 && y >= 1 && x <= w && y <= h && colour((y - 1) * w + x - 1) == colour(ground));
            }
        }
        return is;
    }

    inline uint32_t hash(std::span<const uint8_t> d) { // FNV-1a
        uint32_t h = 0x811C9DC5;
        for (uint8_t b : d) {
            h = (h ^ b) * 0x01000193;
        }
        return h;
    }

    // What a frame of a picture (its pixels at `at`, of 4 or 8 bits) looks like, whatever numbers its colours have: of 8 by 8
    // fields, whether each is brighter than the one right of it.
    inline uint64_t likeness(std::span<const uint8_t> f, size_t at, int w, int h) {
        const int bits = f[0x19];
        const size_t palette = u32(f, 0xC);
        uint32_t light[64] = {};
        for (size_t i = 0; i < (size_t)w * h; i++) {
            const uint8_t two = f[at + i * bits / 8];
            const int v = u16(f, palette + 2 * (bits == 8 ? two : two >> (i % 2 ? 0 : 4) & 15));
            if (v & 1) {
                light[i / w * 8 / h * 8 + i % w * 8 / w] += 2 * (v >> 11) + 4 * (v >> 6 & 31) + (v >> 1 & 31);
            }
        }
        uint64_t is = 0;
        for (int i = 0; i < 64; i++) {
            is = is << 1 | (light[i] > light[(i & ~7) | ((i + 1) & 7)]);
        }
        return is;
    }

    // Whether that is `like` (0 nothing's). The same face with its colours a little off is 2 bits away at most, and another's
    // in its place 6 at least.
    inline bool alike(std::span<const uint8_t> f, size_t at, int w, int h, uint64_t like) {
        return like != 0 && std::popcount(likeness(f, at, w, h) ^ like) <= 3;
    }
}
