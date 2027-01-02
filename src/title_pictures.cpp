// MP1's title pictures are 320x240 each, and a window wider than 4:3 shows more at their sides. Nothing in the ROM has
// it, so each side is painted from the picture itself (n64hub/mario-party-trinity-recomp#1182): patches of its clean
// parts (sky, wall, sand, leaves), none with a character or a landmark in it, laid outward from its edge in bands, each
// where it fits what it lies over best, and cut along the line where the two differ least (image quilting). Each
// picture's recipe says which parts are clean and which band each may fill; what an edge cuts through the middle of (a
// cream swirl, a palm's leaves) is finished by a stamp over the join.

#include "title_pictures.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>

namespace {

using title_pictures::H;
using title_pictures::W;
using title_pictures::WIDE;
using title_pictures::WING;

// A clean part of the picture, [x0, x1) by [y0, y1).
struct Part {
    int x0, y0, x1, y1;
};

// Rows [y0, y1) of a side, filled with patches `width` wide of the parts, each lying `over` pixels over the one before.
struct Band {
    int y0, y1;
    int width, over;
    int soft;   // how wide a patch's edge fades into what it lies over, in pixels: 1 a cut
    int drift;  // what a row's distance from where the patch was in the picture costs: high for what has a height
    int tint;   // how much a patch's colours may be moved to match, of 255
    int ridge;  // how far up and down the band's upper edge wanders, 0 where it fits best
    std::vector<Part> parts;
    bool turn = true; // patches may be used mirrored
    int light = 256;  // how light the parts are laid, of 256
};

// A piece of the picture laid over a join, inside the outline `shape` (in the picture's columns and rows, left of 0 or
// right of W on its sides): each pixel taken from `across` columns and `down` rows further on, or, mirrored, from the
// column as far the other side of across / 2.
enum class Key { All, Leaf, Cloud };
struct Point {
    int x, y;
};
struct Stamp {
    std::vector<Point> shape;
    int across, down;
    bool mirrored = false;
    Key key = Key::All;
};

struct Side {
    std::vector<Band> bands;
    std::vector<Stamp> stamps;
    std::vector<Stamp> under; // laid before the bands, over what they shouldn't go on from
};

struct Recipe {
    Side left, right;
    int shade = 0; // how dark the sides grow outward, of 256
};

#include "title_recipes.inc"

// The same numbers on every computer.
struct Dice {
    uint32_t state;
    int roll(int n) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return n > 0 ? (int)(state % (uint32_t)n) : 0;
    }
};

using Pixel = std::array<int16_t, 3>;

struct Canvas {
    int w, h;
    std::vector<Pixel> at;
    Canvas(int w_, int h_) : w(w_), h(h_), at((size_t)w_ * h_) {}
    Pixel& operator()(int x, int y) { return at[(size_t)y * w + x]; }
    const Pixel& operator()(int x, int y) const { return at[(size_t)y * w + x]; }
};

int differs(const Pixel& a, const Pixel& b) {
    int d = 0;
    for (int c = 0; c < 3; c++) {
        d += (a[c] - b[c]) * (a[c] - b[c]);
    }
    return d;
}

// The line down `length` rows of `across` columns that crosses the least cost: a column for each row.
std::vector<int> cut(const std::vector<int>& cost, int across, int length) {
    std::vector<int> sum(cost);
    for (int i = 1; i < length; i++) {
        for (int j = 0; j < across; j++) {
            int best = sum[(size_t)(i - 1) * across + j];
            if (j > 0) best = std::min(best, sum[(size_t)(i - 1) * across + j - 1]);
            if (j + 1 < across) best = std::min(best, sum[(size_t)(i - 1) * across + j + 1]);
            sum[(size_t)i * across + j] += best;
        }
    }
    std::vector<int> line(length);
    for (int i = length - 1; i >= 0; i--) {
        const int from = i == length - 1 ? 0 : std::max(0, line[i + 1] - 1);
        const int to = i == length - 1 ? across : std::min(across, line[i + 1] + 2);
        line[i] = from;
        for (int j = from; j < to; j++) {
            if (sum[(size_t)i * across + j] < sum[(size_t)i * across + line[i]]) line[i] = j;
        }
    }
    return line;
}

// How much of a patch shows `past` pixels past its cut, of 256.
int shows(int past, int soft) {
    return soft <= 1 ? (past >= 0 ? 256 : 0) : std::clamp((2 * past + soft) * 128 / soft, 0, 256);
}

bool inside(const std::vector<Point>& shape, int x, int y) {
    bool in = false;
    for (size_t i = 0, j = shape.size() - 1; i < shape.size(); j = i++) {
        const Point &a = shape[i], &b = shape[j];
        if ((a.y > y) != (b.y > y)) {
            // x < a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y), without the division.
            const int left = (x - a.x) * (b.y - a.y), right = (b.x - a.x) * (y - a.y);
            if (b.y > a.y ? left < right : left > right) in = !in;
        }
    }
    return in;
}

bool keyed(const Pixel& p, Key key) {
    switch (key) {
    case Key::Leaf: return p[2] < p[1] && p[2] < 170;
    case Key::Cloud: return p[0] > 90 && p[2] > 170;
    default: return true;
    }
}

// The picture and its right side, INNER of the picture's columns first. For the left side all is mirrored.
constexpr int INNER = 28;
Canvas painted(const Canvas& picture, const Side& side, bool left, int shade, uint32_t seed) {
    Canvas out(INNER + WING, H);
    std::vector<uint8_t> drawn((size_t)out.w * H);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < INNER; x++) {
            out(x, y) = picture(left ? INNER - 1 - x : W - INNER + x, y);
            drawn[(size_t)y * out.w + x] = 1;
        }
    }
    const auto lay = [&](const std::vector<Stamp>& stamps) {
        for (const Stamp& stamp : stamps) {
            for (int y = 0; y < H; y++) {
                for (int to = 0; to < out.w; to++) {
                    const int x = left ? INNER - 1 - to : W - INNER + to;
                    if (!inside(stamp.shape, x, y)) continue;
                    const int px = stamp.mirrored ? stamp.across - x : x + stamp.across, py = y + stamp.down;
                    if (px < 0 || px >= W || py < 0 || py >= H || !keyed(picture(px, py), stamp.key)) continue;
                    out(to, y) = picture(px, py);
                }
            }
        }
    };
    lay(side.under);
    struct Used {
        int x, part_x, part_y;
        bool mirrored;
    };
    Dice dice{ seed };
    for (const Band& band : side.bands) {
        const int h = band.y1 - band.y0;
        std::vector<Used> used;
        Canvas dimmed(0, 0);
        if (band.light != 256) {
            dimmed = picture;
            for (Pixel& p : dimmed.at) {
                for (int16_t& c : p) c = (int16_t)(c * band.light >> 8);
            }
        }
        for (int x = INNER - band.over; x + band.over < out.w; x += band.width - band.over) {
            const int w = std::min(band.width, out.w - x);
            struct Found {
                int64_t cost;
                int x, y;
                bool mirrored;
                std::array<int, 3> tint;
            };
            std::vector<Found> found;
            const Canvas& parts = band.light == 256 ? picture : dimmed;
            const auto source = [&](int px, int py, bool mirrored, int i, int j) -> const Pixel& {
                return parts(mirrored ? px + w - 1 - i : px + i, py + j);
            };
            for (const Part& part : band.parts) {
                for (int mirrored = 0; mirrored < (band.turn ? 2 : 1); mirrored++) {
                    for (int py = part.y0; py + h <= part.y1; py++) {
                        for (int px = part.x0; px + w <= part.x1; px++) {
                            // The mirrored canvas takes the picture's own way round mirrored.
                            const bool turned = (mirrored != 0) != left;
                            std::array<int, 3> sum{};
                            int64_t squares = 0;
                            int n = 0;
                            for (int j = (px + py) & 1; j < h; j += 2) {
                                for (int i = j / 2 % 2; i < w; i += 2) {
                                    if (!drawn[(size_t)(band.y0 + j) * out.w + x + i]) continue;
                                    const Pixel &a = out(x + i, band.y0 + j), &b = source(px, py, turned, i, j);
                                    for (int c = 0; c < 3; c++) {
                                        const int d = a[c] - b[c];
                                        sum[c] += d;
                                        squares += d * d;
                                    }
                                    n++;
                                }
                            }
                            if (n == 0) continue;
                            Found f{ 0, px, py, turned, {} };
                            for (int c = 0; c < 3; c++) {
                                const int t = f.tint[c] = std::clamp(sum[c] / n, -band.tint, band.tint);
                                squares += (int64_t)n * t * t - 2 * (int64_t)t * sum[c];
                            }
                            f.cost = squares / n + std::abs(py - band.y0) * band.drift;
                            for (const Used& u : used) {
                                if (std::abs(u.part_x - px) < band.width / 2 && std::abs(u.part_y - py) < h / 3 + 1) {
                                    const int near = std::max(1, (x - u.x) / std::max(1, band.width - band.over));
                                    f.cost += (u.mirrored == turned ? 900 : 700) / near;
                                }
                            }
                            found.push_back(f);
                        }
                    }
                }
            }
            if (found.empty()) break;
            int64_t least = std::numeric_limits<int64_t>::max();
            for (const Found& f : found) least = std::min(least, f.cost);
            std::vector<Found> fits;
            for (const Found& f : found) {
                if (f.cost <= least + least / 12 + 2) fits.push_back(f);
            }
            const Found f = fits[dice.roll((int)fits.size())];
            used.push_back({ x, f.x, f.y, f.mirrored });

            const auto patch = [&](int i, int j) {
                Pixel p = source(f.x, f.y, f.mirrored, i, j);
                for (int c = 0; c < 3; c++) p[c] = (int16_t)std::clamp(p[c] + f.tint[c], 0, 255);
                return p;
            };
            std::vector<int> mask((size_t)w * h, 256);
            // Down its inner side.
            const int over = std::min(band.over, w);
            std::vector<int> cost((size_t)over * h);
            for (int j = 0; j < h; j++) {
                for (int i = 0; i < over; i++) {
                    cost[(size_t)j * over + i] = differs(out(x + i, band.y0 + j), patch(i, j));
                }
            }
            std::vector<int> line = cut(cost, over, h);
            for (int j = 0; j < h; j++) {
                for (int i = 0; i < over; i++) {
                    mask[(size_t)j * w + i] = shows(i - line[j], band.soft);
                }
            }
            // And along its upper edge, over the band above.
            int deep = 0;
            while (deep < h && x + w - 1 < out.w && drawn[(size_t)(band.y0 + deep) * out.w + x + w - 1]) deep++;
            if (deep > 0 && deep < h) {
                std::vector<int> edge((size_t)deep * w);
                for (int i = 0; i < w; i++) {
                    // A ridge: a line of its own up and down, the same for every patch of the band.
                    const int at = x + i;
                    const int wave = ((at * 7) % 46 < 23 ? (at * 7) % 46 : 46 - (at * 7) % 46) +
                        ((at * 3) % 38 < 19 ? (at * 3) % 38 : 38 - (at * 3) % 38);
                    const int ridge = band.ridge ? std::min(deep - 1, wave * band.ridge / 42) : 0;
                    for (int j = 0; j < deep; j++) {
                        edge[(size_t)i * deep + j] = band.ridge ? std::abs(j - ridge)
                                                                : differs(out(x + i, band.y0 + j), patch(i, j));
                    }
                }
                line = cut(edge, deep, w);
                for (int i = 0; i < w; i++) {
                    for (int j = 0; j < deep; j++) {
                        int& m = mask[(size_t)j * w + i];
                        m = std::min(m, shows(j - line[i], band.soft));
                    }
                }
            }
            for (int j = 0; j < h; j++) {
                for (int i = 0; i < w; i++) {
                    uint8_t& was = drawn[(size_t)(band.y0 + j) * out.w + x + i];
                    const int m = was ? mask[(size_t)j * w + i] : 256;
                    Pixel& to = out(x + i, band.y0 + j);
                    const Pixel p = patch(i, j);
                    for (int c = 0; c < 3; c++) to[c] = (int16_t)((to[c] * (256 - m) + p[c] * m + 128) >> 8);
                    was = 1;
                }
            }
        }
    }
    lay(side.stamps);
    if (shade) {
        for (int y = 0; y < H; y++) {
            for (int x = INNER; x < out.w; x++) {
                const int light = 256 - shade * std::min(x - INNER, 100) / 100;
                for (int c = 0; c < 3; c++) out(x, y)[c] = (int16_t)(out(x, y)[c] * light >> 8);
            }
        }
    }
    return out;
}

} // namespace

std::vector<uint8_t> title_pictures::widened(const std::vector<uint8_t>& picture, int which) {
    std::vector<uint8_t> wide((size_t)WIDE * H * 3, 0xFF);
    if (picture.size() < (size_t)W * H * 3) return wide;
    Canvas in(W, H);
    for (size_t i = 0; i < in.at.size(); i++) {
        for (int c = 0; c < 3; c++) in.at[i][c] = picture[i * 3 + c];
    }
    const auto put = [&](int x, int y, const Pixel& p) {
        for (int c = 0; c < 3; c++) wide[((size_t)y * WIDE + x) * 3 + c] = (uint8_t)std::clamp<int>(p[c], 0, 255);
    };
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) put(WING + x, y, in(x, y));
    }
    if (which < 0 || which >= (int)recipes().size()) return wide; // everyone, on white
    const Recipe& recipe = recipes()[which];
    for (const bool left : { true, false }) {
        const Canvas side = painted(in, left ? recipe.left : recipe.right, left, recipe.shade, left ? 77u : 1234u);
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < side.w; x++) {
                put(left ? WING + INNER - 1 - x : WING + W - INNER + x, y, side(x, y));
            }
        }
    }
    return wide;
}
