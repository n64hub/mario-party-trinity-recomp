// The three games' logos, read from each game's own ROM as the program runs (none is in this repo, nor anything made
// from a ROM), for MP3's code to draw: mp3-patches/roulette.c marks each minigame of its lists with its game's.
//
//   MP3: its data file system's file 0x10/2 (its title's logo), 274x94, 32-bit with its alpha.
//   MP1: file 9/114, 188x74, 32-bit on black, and file 9/115, 8-bit intensity, its alpha.
//   MP2: no file holds its logo alone. Its title's picture (background 0x3E of its ROM's backgrounds, 320x240 in 5x5
//        HVQ tiles of 64x48) has it, and file 0xE/0x1B is a patch of that picture without it, 262x82 at (28, 29): the
//        logo, with the white cloud it sits on, is where the two differ, cut as lib/mario-party-2-recomp's
//        patches/title.c cuts it. The tiles are decoded by MP2's own decoder, its recompiled func_80096C10 (its colour
//        tables), func_80096708 (the picture's start) and func_80096188 (a tile), which tools/build.sh keeps as
//        mp2_* (on Windows every MP2 name is mp2_*), run on a memory of their own: MP2's main code and data copied
//        in, the picture beside.
//
// Game 0 is the combined game's title logo, made from MP3's (title_logo below, for mp3-patches/title.c): its MARIO
// PARTY lettering without the 3, a 1 2 3 in the three games' colours and a TRINITY ribbon, the lettering drawn from
// strokes in this file, no font.
//
// Each is read once, at its first use, then kept. The guests' ROMs are the ones MP3's boot keeps (src/boards.cpp's
// combined_boards_guest_rom), read where their boots read them (src/roms.h's read_guest) only if it has none; MP3's
// is the running one. Neither is copied: a whole ROM read or copied on the game thread, at board select, is a hitch.
// COMBINED_LOGO_DUMP=<dir> writes each logo read there as a .tga (title_logo.tga game 0's), and MP2's whole title
// picture and the patch MP2 draws over its logo (mp2_title_patch.tga), to check them by.

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "recomp.h"
#include "librecomp/game.hpp"
#include "mainfs.h"
#include "roms.h"
#include "title_pictures.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/same_math.h"

extern "C" void mp2_func_80096C10_97810(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp2_func_80096708_97308(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp2_func_80096188_96D88(uint8_t* rdram, recomp_context* ctx);
extern "C" void hvqMpsInit1(uint8_t* rdram, recomp_context* ctx); // MP3's own three
extern "C" void hvqMpsDecodeStart1(uint8_t* rdram, recomp_context* ctx);
extern "C" void hvqMpsDecode1(uint8_t* rdram, recomp_context* ctx);
bool combined_with_mp2_tables(const std::function<void()>& f); // src/combined.cpp's
const std::vector<uint8_t>& combined_boards_guest_rom(combined_roms::Game game); // src/boards.cpp's

namespace {
    // A picture, its pixels' colours straight (not multiplied by their alpha), RGBA in rows.
    struct Image {
        int w = 0, h = 0;
        std::vector<uint8_t> rgba;
        bool empty() const { return w <= 0 || h <= 0; }
    };

    uint32_t be32(const std::vector<uint8_t>& d, size_t at) {
        return at + 4 > d.size() ? 0 : (uint32_t)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3];
    }
    uint16_t be16(const std::vector<uint8_t>& d, size_t at) {
        return at + 2 > d.size() ? 0 : (uint16_t)(d[at] << 8 | d[at + 1]);
    }

    using mainfs::Reader;
    using mainfs::held;

    // A guest's ROM, as MP3's boot keeps it, else where its boot reads it from (src/roms.h), or why not in the log.
    Reader guest_rom(combined_roms::Game game) {
        const std::vector<uint8_t>& kept = combined_boards_guest_rom(game);
        if (!kept.empty()) {
            return mainfs::viewed(kept);
        }
        std::string error;
        std::vector<uint8_t> rom = combined_roms::read_guest(game, &error);
        if (rom.empty()) {
            std::fprintf(stderr, "[logos] %s's ROM: %s\n", combined_roms::info(game).display_name, error.c_str());
        }
        return held(std::move(rom));
    }

    // The running ROM (MP3's, with the guests' mapped past it), viewed where it is: a copy would be 70 MB.
    Reader running_rom() {
        const std::span<const uint8_t> rom = recomp::get_rom();
        return [rom](size_t at, size_t n) {
            if (at >= rom.size()) {
                return std::vector<uint8_t>{};
            }
            return std::vector<uint8_t>(rom.begin() + at, rom.begin() + std::min(at + n, rom.size()));
        };
    }

    // A sprite file's first image (the games' format: +0x14 u16 width, height, +0x18 u16 format, +0x20 u32 the pixels'
    // offset): its size and pixels' offset if it is of format `format` and whole.
    bool sprite_image(const std::vector<uint8_t>& d, uint16_t format, int bytes_per_pixel, int& w, int& h, size_t& at) {
        w = be16(d, 0x14);
        h = be16(d, 0x16);
        at = be32(d, 0x20);
        return be16(d, 0x18) == format && w > 0 && h > 0 && at + (size_t)w * h * bytes_per_pixel <= d.size();
    }

    constexpr uint32_t MP1_FS = 0x31C7E0, MP2_FS = 0x41DD30, MP3_FS = 0x557E20;
    constexpr uint16_t RGBA32 = 0x20, I8 = 0x8008;

    Image mp3_logo() {
        const std::vector<uint8_t> d = mainfs::file(running_rom(), MP3_FS, 0x10, 2);
        Image out;
        size_t at;
        if (!sprite_image(d, RGBA32, 4, out.w, out.h, at)) {
            return {};
        }
        out.rgba.assign(d.begin() + at, d.begin() + at + (size_t)out.w * out.h * 4);
        return out;
    }

    Image mp1_logo() {
        const Reader read = guest_rom(combined_roms::MP1);
        const std::vector<uint8_t> colour = mainfs::file(read, MP1_FS, 9, 114), alpha = mainfs::file(read, MP1_FS, 9, 115);
        Image out;
        int aw, ah;
        size_t at, alpha_at;
        if (!sprite_image(colour, RGBA32, 4, out.w, out.h, at) || !sprite_image(alpha, I8, 1, aw, ah, alpha_at) ||
            aw != out.w || ah != out.h) {
            return {};
        }
        out.rgba.assign(colour.begin() + at, colour.begin() + at + (size_t)out.w * out.h * 4);
        for (size_t i = 0; i < (size_t)out.w * out.h; i++) {
            out.rgba[i * 4 + 3] = alpha[alpha_at + i];
        }
        return out;
    }

    // One of MP2's or MP3's backgrounds of a picture's size, 320x240 RGBA5551, by its game's own decoder, or empty.
    struct Pictures {
        const char* name;
        uint32_t backgrounds; // where its ROM has them
        uint32_t main_size;   // its main code and data's (its .entry and .main sections, ROM 0x1000 at 0x80000400)
        void (*tables)(uint8_t*, recomp_context*);
        void (*start)(uint8_t*, recomp_context*);
        void (*tile)(uint8_t*, recomp_context*);
    };
    constexpr Pictures MP2_PICTURES{ "MP2", 0x1164160, 0x60 + 0xD4790, mp2_func_80096C10_97810, mp2_func_80096708_97308,
        mp2_func_80096188_96D88 };
    constexpr Pictures MP3_PICTURES{ "MP3", 0x128CC60, 0x60 + 0xA8690, hvqMpsInit1, hvqMpsDecodeStart1, hvqMpsDecode1 };
    constexpr int PICTURE_W = 320, PICTURE_H = 240;
    std::vector<uint16_t> background_picture(const Reader& read, const Pictures& game, uint32_t index) {
        // The backgrounds: u32 count, u32 offsets from the start. One: u32 parts, u32 offsets from its start, the
        // last its end; its first part u32 tile width, height, columns, rows; its second the decoder's "HVQ-MPS 1.1"
        // start; then each tile in rows from the bottom up, "HVQS" and its data.
        const uint32_t BACKGROUNDS = game.backgrounds;
        const uint32_t count = be32(read(BACKGROUNDS, 4), 0);
        if (count <= index + 1 || count > 0x1000) {
            return {};
        }
        const std::vector<uint8_t> table = read(BACKGROUNDS + 4, 4 * count);
        const uint32_t start = be32(table, 4 * index), end = be32(table, 4 * (index + 1));
        if (end <= start || end - start > 0x100000) {
            return {};
        }
        const std::vector<uint8_t> map = read(BACKGROUNDS + start, end - start);
        const uint32_t parts = be32(map, 0);
        if (parts < 3 || 4 + 4 * parts > map.size()) {
            return {};
        }
        const uint32_t head = be32(map, 4);
        const int tile_w = (int)be32(map, head), tile_h = (int)be32(map, head + 4);
        const int columns = (int)be32(map, head + 8), rows = (int)be32(map, head + 12);
        if (tile_w != 64 || tile_h != 48 || columns * tile_w != PICTURE_W || rows * tile_h != PICTURE_H ||
            parts < 2 + (uint32_t)(columns * rows)) {
            return {};
        }

        // The decoder's memory: its game's main and its zeroed data past it, then the picture, a tile's output and the
        // decoder's work at addresses of their own, below a stack. As the runtime's rdram: each word's bytes swapped.
        constexpr uint32_t BASE = 0x80000000, MAIN = 0x80000400, MAIN_ROM = 0x1000;
        constexpr uint32_t PICTURE = 0x80400000, TILE = 0x80500000, WORK = 0x80600000, STACK = 0x807FFF00;
        std::vector<uint8_t> memory(0x800000);
        auto put = [&](uint32_t to, const std::vector<uint8_t>& bytes) {
            for (size_t i = 0; i < bytes.size(); i++) {
                memory[(to - BASE + i) ^ 3] = bytes[i];
            }
        };
        const std::vector<uint8_t> main = read(MAIN_ROM, game.main_size);
        if (main.size() != game.main_size) {
            return {};
        }
        put(MAIN, main);
        put(PICTURE, map);
        auto call = [&](void (*f)(uint8_t*, recomp_context*), uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3) {
            recomp_context ctx{};
            ctx.f_odd = &ctx.f0.u32h;
            ctx.r4 = (gpr)(int32_t)a0;
            ctx.r5 = (gpr)(int32_t)a1;
            ctx.r6 = (gpr)(int32_t)a2;
            ctx.r7 = (gpr)(int32_t)a3;
            ctx.r29 = (gpr)(int32_t)STACK;
            f(memory.data(), &ctx);
        };
        const uint32_t mps = be32(map, 8);
        if (std::memcmp(map.data() + std::min<size_t>(mps, map.size() - 11), "HVQ-MPS 1.1", 11) != 0) {
            return {};
        }
        for (int t = 0; t < columns * rows; t++) {
            if (be32(map, be32(map, 4 + 4 * (2 + t))) != 0x48565153) { // "HVQS"
                return {};
            }
        }
        // A tile's decoding calls on through function pointers it set (0x800945F0, 0x80094058), which the runtime
        // finds in the running game's tables: MP2's, for the while, if it is MP2's (MP3 runs as this is called).
        std::vector<uint16_t> picture((size_t)PICTURE_W * PICTURE_H);
        const auto decode = [&] {
            call(game.tables, 0xFF, 0, 0, 0); // its colour tables, as the game makes them first (opaque)
            call(game.start, PICTURE + mps, 0, 0, 0);
            for (int t = 0; t < columns * rows; t++) {
                const uint32_t at = be32(map, 4 + 4 * (2 + t));
                call(game.tile, PICTURE + at + 4, TILE, tile_w, WORK);
                // Its rows from the bottom up.
                const int x0 = (t % columns) * tile_w, y0 = (rows - 1 - t / columns) * tile_h;
                for (int y = 0; y < tile_h; y++) {
                    for (int x = 0; x < tile_w; x++) {
                        const size_t from = (TILE - BASE + 2 * (y * tile_w + x)) ^ 2;
                        picture[(size_t)(y0 + y) * PICTURE_W + x0 + x] = (uint16_t)(memory[from] | memory[from + 1] << 8);
                    }
                }
            }
        };
        if (&game == &MP3_PICTURES) {
            decode();
        } else if (!combined_with_mp2_tables(decode)) {
            std::fprintf(stderr, "[logos] %s's picture %u: %s is not there to decode it\n", game.name, index, game.name);
            return {};
        }
        return picture;
    }

    // MP2's title picture.
    constexpr int TITLE_W = PICTURE_W, TITLE_H = PICTURE_H;
    std::vector<uint16_t> mp2_title_picture(const Reader& read) {
        return background_picture(read, MP2_PICTURES, 0x3E);
    }

    void dump(const Image& image, const char* name);

    Image mp2_logo() {
        const Reader read = guest_rom(combined_roms::MP2);
        const std::vector<uint16_t> picture = mp2_title_picture(read);
        if (picture.empty()) {
            fprintf(stderr, "[combined] MP2's title picture could not be read: no MP2 logo\n");
            return {};
        }
        if (std::getenv("COMBINED_LOGO_DUMP") != nullptr) {
            Image whole{ TITLE_W, TITLE_H, std::vector<uint8_t>((size_t)TITLE_W * TITLE_H * 4) };
            for (size_t i = 0; i < picture.size(); i++) {
                for (int c = 0; c < 3; c++) {
                    const int v = (picture[i] >> (11 - c * 5)) & 0x1F;
                    whole.rgba[i * 4 + c] = (uint8_t)(v << 3 | v >> 2);
                }
                whole.rgba[i * 4 + 3] = 0xFF;
            }
            dump(whole, "mp2_title");
        }
        // The patch over the logo's area, without it (patches/title.c's PATCH_*).
        constexpr int X = 28, Y = 29, W = 262, H = 82, DIFFERS = 24;
        const std::vector<uint8_t> file = mainfs::file(read, MP2_FS, 0xE, 0x1B);
        int pw, ph;
        size_t at;
        if (!sprite_image(file, RGBA32, 4, pw, ph, at) || pw != W || ph != H) {
            fprintf(stderr, "[combined] MP2's title patch could not be read: no MP2 logo\n");
            return {};
        }
        if (std::getenv("COMBINED_LOGO_DUMP") != nullptr) {
            dump(Image{ W, H, std::vector<uint8_t>(file.begin() + at, file.begin() + at + (size_t)W * H * 4) },
                "mp2_title_patch");
        }
        auto under = [&](int x, int y, int c) {
            const int v = (picture[(size_t)(Y + y) * TITLE_W + X + x] >> (11 - c * 5)) & 0x1F;
            return v << 3 | v >> 2;
        };
        enum : uint8_t { CUT_DIFFERS = 1, CUT_NEAR = 2, CUT_LOGO = 4, CUT_OUTSIDE = 8 };
        std::vector<uint8_t> cut((size_t)W * H);
        auto at_ = [&](int x, int y) -> uint8_t& { return cut[(size_t)y * W + x]; };
        auto neighbour = [&](int x, int y, uint8_t mark) {
            return (x > 0 && (at_(x - 1, y) & mark)) || (x < W - 1 && (at_(x + 1, y) & mark)) ||
                (y > 0 && (at_(x, y - 1) & mark)) || (y < H - 1 && (at_(x, y + 1) & mark));
        };
        auto spread = [&](uint8_t through, uint8_t mark) {
            bool changed = false;
            for (int pass = 0; pass < 2; pass++) {
                for (int n = 0; n < W * H; n++) {
                    const int i = pass == 0 ? n : W * H - 1 - n, x = i % W, y = i / W;
                    if ((at_(x, y) & through) && !(at_(x, y) & mark) && neighbour(x, y, mark)) {
                        at_(x, y) |= mark;
                        changed = true;
                    }
                }
            }
            return changed;
        };
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                const uint8_t* p = &file[at + ((size_t)y * W + x) * 4];
                for (int c = 0; c < 3; c++) {
                    if (std::abs(p[c] - under(x, y, c)) > DIFFERS) {
                        at_(x, y) = CUT_DIFFERS | CUT_NEAR;
                    }
                }
            }
        }
        for (int y = 0; y < H; y++) { // a pixel wider
            for (int x = 0; x < W; x++) {
                if (neighbour(x, y, CUT_DIFFERS)) {
                    at_(x, y) |= CUT_NEAR;
                }
            }
        }
        for (int x = 0; x < W; x++) { // the region joined to the middle row's
            if (at_(x, H / 2) & CUT_NEAR) {
                at_(x, H / 2) |= CUT_LOGO;
            }
        }
        while (spread(CUT_NEAR, CUT_LOGO)) {
        }
        for (int y = 0; y < H; y++) { // and its holes: outside is what the edges reach without crossing it
            for (int x = 0; x < W; x++) {
                if (!(at_(x, y) & CUT_LOGO)) {
                    at_(x, y) |= CUT_NEAR;
                    if (x == 0 || y == 0 || x == W - 1 || y == H - 1) {
                        at_(x, y) |= CUT_OUTSIDE;
                    }
                } else {
                    at_(x, y) &= ~CUT_NEAR;
                }
            }
        }
        while (spread(CUT_NEAR, CUT_OUTSIDE)) {
        }
        // That still has bits of the scene round the logo (#254): the title's scene, behind the logo, isn't the
        // patch's, so where it peeks out from behind the logo's cloud (a rock and a planet over it, the dice, palms
        // and a house under it) it differs, touches the logo and stays. The logo ends at its cloud's rim, pale blue to
        // white: from the edges, the outside goes on through every pixel that isn't, the largest piece left is the
        // logo (a star on the middle row is a piece of its own), and its holes (the letters) are filled.
        auto rim = [&](int i) {
            const int x = i % W, y = i / W;
            return under(x, y, 0) >= 80 && under(x, y, 1) >= 170 && under(x, y, 2) >= 190;
        };
        auto flood = [&](std::vector<int>& stack, auto enters) {
            while (!stack.empty()) {
                const int i = stack.back(), x = i % W, y = i / W;
                stack.pop_back();
                const int next[4] = { x > 0 ? i - 1 : -1, x < W - 1 ? i + 1 : -1, y > 0 ? i - W : -1, y < H - 1 ? i + W : -1 };
                for (const int j : next) {
                    if (j >= 0 && enters(j)) {
                        stack.push_back(j);
                    }
                }
            }
        };
        auto from_edges = [&](std::vector<uint8_t>& reached, auto through) {
            std::vector<int> stack;
            auto enters = [&](int i) {
                if (reached[i] || !through(i)) {
                    return false;
                }
                reached[i] = 1;
                return true;
            };
            for (int i = 0; i < W * H; i++) {
                const int x = i % W, y = i / W;
                if ((x == 0 || y == 0 || x == W - 1 || y == H - 1) && enters(i)) {
                    stack.push_back(i);
                }
            }
            flood(stack, enters);
        };
        std::vector<uint8_t> beyond((size_t)W * H), outside((size_t)W * H);
        from_edges(beyond, [&](int i) { return (cut[i] & CUT_OUTSIDE) || !rim(i); });
        std::vector<int> piece((size_t)W * H, -1);
        int pieces = 0, largest = -1;
        size_t largest_size = 0;
        for (int i = 0; i < W * H; i++) {
            if (beyond[i] || piece[i] >= 0) {
                continue;
            }
            size_t size = 1;
            std::vector<int> stack{ i };
            piece[i] = pieces;
            flood(stack, [&](int j) {
                if (beyond[j] || piece[j] >= 0) {
                    return false;
                }
                piece[j] = pieces;
                size++;
                return true;
            });
            if (size > largest_size) {
                largest_size = size;
                largest = pieces;
            }
            pieces++;
        }
        from_edges(outside, [&](int i) { return piece[i] != largest; });
        Image out{ W, H, std::vector<uint8_t>((size_t)W * H * 4) };
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                uint8_t* p = &out.rgba[((size_t)y * W + x) * 4];
                for (int c = 0; c < 3; c++) {
                    p[c] = (uint8_t)under(x, y, c);
                }
                p[3] = outside[(size_t)y * W + x] ? 0 : 0xFF;
            }
        }
        return out;
    }

    void dump(const Image& image, const char* name) {
        const char* dir = std::getenv("COMBINED_LOGO_DUMP");
        if (dir == nullptr || image.empty()) {
            return;
        }
        const std::string path = std::string(dir) + "/" + name + ".tga";
        std::ofstream file(path, std::ios::binary);
        const uint8_t head[18] = { 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, (uint8_t)image.w, (uint8_t)(image.w >> 8),
            (uint8_t)image.h, (uint8_t)(image.h >> 8), 32, 0x28 }; // 32-bit, its rows from the top
        file.write((const char*)head, sizeof(head));
        for (size_t i = 0; i < (size_t)image.w * image.h; i++) {
            const uint8_t* p = &image.rgba[i * 4];
            const uint8_t bgra[4] = { p[2], p[1], p[0], p[3] };
            file.write((const char*)bgra, 4);
        }
        fprintf(stderr, "[combined] logo %s: %dx%d, %s\n", name, image.w, image.h, path.c_str());
    }

    // The logo cropped to its opaque part and made to fit `max_w` x `max_h`, its shape kept (an area average of its
    // pixels, weighted by their alpha), its width then made a multiple of 4 with clear columns either side.
    Image fit(const Image& in, int max_w, int max_h) {
        int x0 = in.w, y0 = in.h, x1 = -1, y1 = -1;
        for (int y = 0; y < in.h; y++) {
            for (int x = 0; x < in.w; x++) {
                if (in.rgba[((size_t)y * in.w + x) * 4 + 3] >= 16) {
                    x0 = std::min(x0, x); x1 = std::max(x1, x);
                    y0 = std::min(y0, y); y1 = std::max(y1, y);
                }
            }
        }
        if (x1 < 0 || max_w <= 0 || max_h <= 0) {
            return {};
        }
        const int cw = x1 - x0 + 1, ch = y1 - y0 + 1;
        const double scale = std::min({ 1.0, (double)max_w / cw, (double)max_h / ch });
        const int ow = std::max(1, (int)std::lround(cw * scale)), oh = std::max(1, (int)std::lround(ch * scale));
        // Each output pixel's share of each source pixel, along one axis.
        struct Share { int from; double weight; };
        auto shares = [](int source, int out) {
            std::vector<std::vector<Share>> all(out);
            const double step = (double)source / out;
            for (int o = 0; o < out; o++) {
                const double a = o * step, b = (o + 1) * step;
                for (int s = (int)a; s < source && s < b; s++) {
                    const double w = std::min<double>(s + 1, b) - std::max<double>(s, a);
                    if (w > 0) {
                        all[o].push_back({ s, w });
                    }
                }
            }
            return all;
        };
        const auto xs = shares(cw, ow), ys = shares(ch, oh);
        const int pad = (4 - ow % 4) % 4, left = pad / 2;
        Image out{ ow + pad, oh, std::vector<uint8_t>((size_t)(ow + pad) * oh * 4) };
        for (int oy = 0; oy < oh; oy++) {
            for (int ox = 0; ox < ow; ox++) {
                double colour[3]{}, alpha = 0, area = 0;
                for (const Share& sy : ys[oy]) {
                    for (const Share& sx : xs[ox]) {
                        const uint8_t* p = &in.rgba[((size_t)(y0 + sy.from) * in.w + x0 + sx.from) * 4];
                        const double w = sx.weight * sy.weight, a = w * p[3];
                        for (int c = 0; c < 3; c++) {
                            colour[c] += a * p[c];
                        }
                        alpha += a;
                        area += w;
                    }
                }
                uint8_t* q = &out.rgba[((size_t)oy * out.w + left + ox) * 4];
                for (int c = 0; c < 3; c++) {
                    q[c] = alpha > 0 ? (uint8_t)std::lround(std::clamp(colour[c] / alpha, 0.0, 255.0)) : 0;
                }
                q[3] = area > 0 ? (uint8_t)std::lround(std::clamp(alpha / area, 0.0, 255.0)) : 0;
            }
        }
        return out;
    }

    // The title's lettering and ribbon are drawn here from strokes, rounded at their ends and joints, so that no font
    // is needed: each glyph is polylines in a box 1 high (y down), with its advance.
    struct Glyph {
        char c;
        float advance;
        std::vector<std::vector<std::pair<float, float>>> lines;
    };

    const Glyph* glyph(char c) {
        static const std::vector<Glyph> glyphs = {
            { '1', 0.46f, { { { 0.08f, 0.2f }, { 0.3f, 0.0f }, { 0.3f, 1.0f } } } },
            { '2', 0.62f, { { { 0.04f, 0.24f }, { 0.13f, 0.07f }, { 0.3f, 0.0f }, { 0.47f, 0.07f }, { 0.55f, 0.24f },
                              { 0.5f, 0.42f }, { 0.04f, 1.0f }, { 0.58f, 1.0f } } } },
            { '3', 0.62f, { { { 0.04f, 0.12f }, { 0.2f, 0.0f }, { 0.4f, 0.0f }, { 0.54f, 0.12f }, { 0.54f, 0.32f },
                              { 0.4f, 0.46f }, { 0.24f, 0.46f } },
                            { { 0.4f, 0.46f }, { 0.57f, 0.6f }, { 0.57f, 0.84f }, { 0.42f, 1.0f }, { 0.2f, 1.0f },
                              { 0.03f, 0.88f } } } },
            { 'A', 0.64f, { { { 0.0f, 1.0f }, { 0.3f, 0.0f }, { 0.6f, 1.0f } }, { { 0.12f, 0.66f }, { 0.48f, 0.66f } } } },
            { 'B', 0.62f, { { { 0.0f, 0.48f }, { 0.36f, 0.48f }, { 0.5f, 0.36f }, { 0.5f, 0.12f }, { 0.36f, 0.0f },
                              { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 0.4f, 1.0f }, { 0.56f, 0.86f }, { 0.56f, 0.62f },
                              { 0.4f, 0.48f } } } },
            { 'K', 0.62f, { { { 0.0f, 0.0f }, { 0.0f, 1.0f } }, { { 0.54f, 0.0f }, { 0.0f, 0.58f } },
                            { { 0.2f, 0.38f }, { 0.58f, 1.0f } } } },
            { 'T', 0.62f, { { { 0.0f, 0.0f }, { 0.6f, 0.0f } }, { { 0.3f, 0.0f }, { 0.3f, 1.0f } } } },
            { 'R', 0.62f, { { { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 0.38f, 0.0f }, { 0.54f, 0.12f }, { 0.54f, 0.36f },
                              { 0.38f, 0.5f }, { 0.0f, 0.5f } },
                            { { 0.3f, 0.5f }, { 0.58f, 1.0f } } } },
            { 'I', 0.3f, { { { 0.08f, 0.0f }, { 0.08f, 1.0f } } } },
            { 'L', 0.56f, { { { 0.04f, 0.0f }, { 0.04f, 1.0f }, { 0.52f, 1.0f } } } },
            { 'N', 0.62f, { { { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 0.56f, 1.0f }, { 0.56f, 0.0f } } } },
            { 'O', 0.7f, { { { 0.18f, 0.0f }, { 0.44f, 0.0f }, { 0.6f, 0.16f }, { 0.6f, 0.84f }, { 0.44f, 1.0f },
                             { 0.18f, 1.0f }, { 0.02f, 0.84f }, { 0.02f, 0.16f }, { 0.18f, 0.0f } } } },
            { 'F', 0.54f, { { { 0.54f, 0.0f }, { 0.04f, 0.0f }, { 0.04f, 1.0f } }, { { 0.04f, 0.48f }, { 0.46f, 0.48f } } } },
            { 'Y', 0.64f, { { { 0.0f, 0.0f }, { 0.3f, 0.5f }, { 0.6f, 0.0f } }, { { 0.3f, 0.5f }, { 0.3f, 1.0f } } } },
        };
        for (const Glyph& g : glyphs) {
            if (g.c == c) {
                return &g;
            }
        }
        return nullptr;
    }

    struct Segment { float x0, y0, x1, y1; };

    float distance(const Segment& s, float x, float y) {
        const float dx = s.x1 - s.x0, dy = s.y1 - s.y0, len = dx * dx + dy * dy;
        const float t = len > 0 ? std::clamp(((x - s.x0) * dx + (y - s.y0) * dy) / len, 0.0f, 1.0f) : 0.0f;
        return mp::same_math::hypot(x - (s.x0 + t * dx), y - (s.y0 + t * dy));
    }

    // Paints colour over `image` where `outside(x, y)` (its distance past the shape's edge, in pixels: 0 or less is
    // inside) says, with half a pixel of antialiasing, straight alpha over straight alpha.
    // Only the pixels in [x0, x1) x [y0, y1) are looked at, the whole image by default.
    struct Box { int x0 = 0, y0 = 0, x1 = 1 << 30, y1 = 1 << 30; };
    void paint(Image& image, const std::function<float(float, float)>& outside, const uint8_t colour[4], Box box = {}) {
        for (int y = std::max(box.y0, 0); y < std::min(box.y1, image.h); y++) {
            for (int x = std::max(box.x0, 0); x < std::min(box.x1, image.w); x++) {
                const float cover = std::clamp(0.5f - outside(x + 0.5f, y + 0.5f), 0.0f, 1.0f);
                if (cover <= 0) {
                    continue;
                }
                uint8_t* p = &image.rgba[((size_t)y * image.w + x) * 4];
                const float a = cover * colour[3] / 255.0f, under = p[3] / 255.0f * (1 - a), out = a + under;
                for (int c = 0; c < 3; c++) {
                    p[c] = (uint8_t)std::lround((colour[c] * a + p[c] * under) / out);
                }
                p[3] = (uint8_t)std::lround(out * 255);
            }
        }
    }

    // Text's strokes, `height` pixels high, from (x, y) its top left, turned by `turn` radians about (cx, cy).
    std::vector<Segment> text_strokes(const char* text, float x, float y, float height, float gap, float turn = 0,
                                      float cx = 0, float cy = 0) {
        std::vector<Segment> out;
        const float c = mp::same_math::cos(turn), s = mp::same_math::sin(turn);
        auto at = [&](float px, float py) {
            return std::pair<float, float>{ cx + (px - cx) * c - (py - cy) * s, cy + (px - cx) * s + (py - cy) * c };
        };
        for (const char* p = text; *p; p++) {
            const Glyph* g = glyph(*p);
            if (g == nullptr) {
                x += height * 0.4f;
                continue;
            }
            for (const auto& line : g->lines) {
                for (size_t i = 0; i + 1 < line.size(); i++) {
                    const auto a = at(x + line[i].first * height, y + line[i].second * height);
                    const auto b = at(x + line[i + 1].first * height, y + line[i + 1].second * height);
                    out.push_back({ a.first, a.second, b.first, b.second });
                }
            }
            x += g->advance * height + gap;
        }
        return out;
    }

    float text_width(const char* text, float height, float gap) {
        float w = 0;
        for (const char* p = text; *p; p++) {
            const Glyph* g = glyph(*p);
            w += (g ? g->advance * height : height * 0.4f) + (p[1] ? gap : 0);
        }
        return w;
    }

    float nearest(const std::vector<Segment>& strokes, float x, float y) {
        float d = 1e9f;
        for (const Segment& s : strokes) {
            d = std::min(d, distance(s, x, y));
        }
        return d;
    }

    // Paints colour over `image` within `width` pixels of `strokes`, looking only at the pixels around them: each pixel
    // measures its distance to every stroke, which over the whole title logo took 30-75 ms on the game thread.
    void paint_strokes(Image& image, const std::vector<Segment>& strokes, float width, const uint8_t colour[4]) {
        if (strokes.empty()) {
            return;
        }
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (const Segment& s : strokes) {
            x0 = std::min({ x0, s.x0, s.x1 }), y0 = std::min({ y0, s.y0, s.y1 });
            x1 = std::max({ x1, s.x0, s.x1 }), y1 = std::max({ y1, s.y0, s.y1 });
        }
        const float pad = width + 1;
        paint(image, [&](float x, float y) { return nearest(strokes, x, y) - width; }, colour,
              Box{ (int)std::floor(x0 - pad), (int)std::floor(y0 - pad), (int)std::ceil(x1 + pad) + 1, (int)std::ceil(y1 + pad) + 1 });
    }

    // A rounded box's distance outside its edge, centred on (cx, cy), half w by half h, its corners of radius r.
    float box_outside(float x, float y, float cx, float cy, float hw, float hh, float r) {
        const float qx = std::abs(x - cx) - hw + r, qy = std::abs(y - cy) - hh + r;
        return mp::same_math::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - r;
    }

    // MP3's logo without its 3, the MARIO PARTY lettering and its TM whole. The letters' white outlines touch the 3's,
    // so no column parts them (a cut at one left a sliver of the 3's outline by the Y's foot): the 3's body, its
    // coloured and dark pixels, is the piece of those found from the logo's right edge, which white alone parts from
    // the Y's and the TM's, and each pixel left (the white outlines, the soft edge) goes with the body it is nearest.
    // Empty if the 3's body reaches past the logo's middle, which MP3's US logo's doesn't.
    Image logo_without_three(const Image& mp3) {
        const int w = mp3.w, h = mp3.h;
        auto at = [&](int x, int y) { return &mp3.rgba[((size_t)y * w + x) * 4]; };
        auto body = [&](int x, int y) {
            const uint8_t* p = at(x, y);
            return p[3] >= 16 && !(p[0] > 200 && p[1] > 200 && p[2] > 200);
        };
        enum : uint8_t { NONE, LETTERS, THREE };
        std::vector<uint8_t> owner((size_t)w * h, NONE);
        std::deque<std::pair<int, int>> todo;
        for (int x = w - 1; x >= 0 && todo.empty(); x--) { // the 3: the body nearest the right edge, at mid height
            if (body(x, h / 2)) {
                owner[(size_t)(h / 2) * w + x] = THREE;
                todo.push_back({ x, h / 2 });
            }
        }
        const int step[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        int three_x = w;
        while (!todo.empty()) {
            const auto [x, y] = todo.front();
            todo.pop_front();
            three_x = std::min(three_x, x);
            for (const auto& d : step) {
                const int nx = x + d[0], ny = y + d[1];
                if (nx >= 0 && nx < w && ny >= 0 && ny < h && owner[(size_t)ny * w + nx] == NONE && body(nx, ny)) {
                    owner[(size_t)ny * w + nx] = THREE;
                    todo.push_back({ nx, ny });
                }
            }
        }
        if (three_x < w / 2) {
            return {};
        }
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                if (owner[(size_t)y * w + x] == NONE && body(x, y)) {
                    owner[(size_t)y * w + x] = LETTERS;
                }
                if (owner[(size_t)y * w + x] != NONE) {
                    todo.push_back({ x, y });
                }
            }
        }
        while (!todo.empty()) { // every bodies' pixels at once, out over the rest: each goes with the nearest
            const auto [x, y] = todo.front();
            todo.pop_front();
            for (const auto& d : step) {
                const int nx = x + d[0], ny = y + d[1];
                if (nx >= 0 && nx < w && ny >= 0 && ny < h && owner[(size_t)ny * w + nx] == NONE && at(nx, ny)[3] > 0) {
                    owner[(size_t)ny * w + nx] = owner[(size_t)y * w + x];
                    todo.push_back({ nx, ny });
                }
            }
        }
        Image out = mp3;
        for (size_t i = 0; i < owner.size(); i++) {
            if (owner[i] != LETTERS) {
                std::memset(&out.rgba[i * 4], 0, 4);
            }
        }
        return out;
    }

    // The combined game's title logo, made from MP3's: its MARIO PARTY lettering without the 3, a 1 2 3 in red, green
    // and blue (the three games, in their order) at its right, tilted, and a red ribbon with TRINITY under it, all on
    // a soft shadow. In MP3's logo's pixels, which the title draws as it drew MP3's.
    Image title_logo(const Image& mp3) {
        if (mp3.empty()) {
            return {};
        }
        const int keep = (int)std::lround(mp3.w * 0.83); // MARIO PARTY and its TM: the 3 is to their right
        const int W = mp3.w + 96, H = mp3.h + 36, ox = 4, oy = 4;
        Image out{ W, H, std::vector<uint8_t>((size_t)W * H * 4) };
        Image lettering = logo_without_three(mp3);
        if (lettering.empty()) { // not the logo looked for: its columns left of the 3, as near as they can be told
            fprintf(stderr, "[combined] title logo: MP3's 3 not parted from its lettering, cut at a column\n");
            lettering = mp3;
            for (int y = 0; y < mp3.h; y++) {
                std::memset(&lettering.rgba[((size_t)y * mp3.w + keep) * 4], 0, (size_t)(mp3.w - keep) * 4);
            }
        }
        for (int y = 0; y < mp3.h; y++) {
            std::memcpy(&out.rgba[((size_t)(y + oy) * W + ox) * 4], &lettering.rgba[(size_t)y * mp3.w * 4], (size_t)mp3.w * 4);
        }
        // 1 2 3, tilted 8 degrees up to the right, over the lettering's end.
        const float dh = 40, dgap = 7, turn = -10 * 3.14159265f / 180;
        const float bx = ox + keep + 50, by = oy + 42;
        const float bw = text_width("123", dh, dgap);
        const uint8_t white[4] = { 255, 255, 255, 255 }, edge[4] = { 70, 20, 10, 255 };
        const uint8_t digit[3][4] = { { 230, 50, 40, 255 }, { 40, 160, 60, 255 }, { 40, 90, 220, 255 } };
        std::vector<Segment> digits[3];
        std::vector<Segment> all_digits;
        {
            float x = bx - bw / 2;
            const char* names[3] = { "1", "2", "3" };
            for (int i = 0; i < 3; i++) {
                digits[i] = text_strokes(names[i], x, by - dh / 2, dh, 0, turn, bx, by);
                all_digits.insert(all_digits.end(), digits[i].begin(), digits[i].end());
                x += glyph(names[i][0])->advance * dh + dgap;
            }
        }
        const float dr = dh * 0.14f; // the digits' strokes' half width
        paint_strokes(out, all_digits, dr + 3.2f, edge);
        paint_strokes(out, all_digits, dr + 2.2f, white);
        for (int i = 0; i < 3; i++) {
            paint_strokes(out, digits[i], dr, digit[i]);
        }
        // The ribbon: a red band with a gold edge, its tails' notched ends behind it, and TRINITY in gold on it,
        // centred under the lettering and the digits together (the logo the title centres), its top 2 below the
        // lettering's lowest pixel over its width.
        const float rh = 17, rgap = 4, rw = text_width("TRINITY", rh, rgap);
        const float hw = rw / 2 + 14, hh = rh / 2 + 7;
        int left = W, right = -1;
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                if (out.rgba[((size_t)y * W + x) * 4 + 3] >= 16) {
                    left = std::min(left, x);
                    right = std::max(right, x);
                }
            }
        }
        const float rcx = (left + right + 1) / 2.0f, reach = hw + 4 + 12; // the tails' far ends
        int bottom = oy;
        for (int y = 0; y < H; y++) {
            for (int x = std::max(0, (int)(rcx - reach)); x < std::min(W, (int)(rcx + reach) + 1); x++) {
                if (out.rgba[((size_t)y * W + x) * 4 + 3] >= 16) {
                    bottom = std::max(bottom, y);
                }
            }
        }
        const float rcy = bottom + 3 + hh;
        const uint8_t tail[4] = { 130, 12, 24, 255 }, band[4] = { 205, 32, 42, 255 }, gold[4] = { 255, 222, 110, 255 };
        const uint8_t ink[4] = { 255, 240, 130, 255 }, dark[4] = { 90, 20, 0, 255 };
        for (int side = -1; side <= 1; side += 2) {
            const float tx = rcx + side * (hw + 4);
            paint(out, [&](float x, float y) {
                const float th = hh - 2, body = box_outside(x, y, tx, rcy + 4, 12, th, 1);
                // a V cut 8 deep into the tail's far end, at its middle
                const float beyond = side * (x - tx), cut = 12 - 8 * (1 - std::min(std::abs(y - (rcy + 4)) / th, 1.0f));
                return std::max(body, beyond - cut);
            }, tail);
        }
        paint(out, [&](float x, float y) { return box_outside(x, y, rcx, rcy, hw, hh, 5); }, gold);
        paint(out, [&](float x, float y) { return box_outside(x, y, rcx, rcy, hw - 2, hh - 2, 4); }, band);
        const std::vector<Segment> letters = text_strokes("TRINITY", rcx - rw / 2, rcy - rh / 2, rh, rgap);
        const float lr = rh * 0.15f;
        paint_strokes(out, letters, lr + 1.4f, dark);
        paint_strokes(out, letters, lr, ink);
        // The shadow: the whole picture's alpha, blurred and moved down, under it.
        std::vector<float> a((size_t)W * H), b((size_t)W * H);
        for (size_t i = 0; i < a.size(); i++) {
            a[i] = out.rgba[i * 4 + 3] / 255.0f;
        }
        for (int pass = 0; pass < 3; pass++) { // three box blurs of radius 1: near a gaussian
            for (int y = 0; y < H; y++) {
                for (int x = 0; x < W; x++) {
                    float sum = 0;
                    for (int k = -1; k <= 1; k++) {
                        sum += a[(size_t)y * W + std::clamp(x + k, 0, W - 1)];
                    }
                    b[(size_t)y * W + x] = sum / 3;
                }
            }
            for (int y = 0; y < H; y++) {
                for (int x = 0; x < W; x++) {
                    float sum = 0;
                    for (int k = -1; k <= 1; k++) {
                        sum += b[(size_t)std::clamp(y + k, 0, H - 1) * W + x];
                    }
                    a[(size_t)y * W + x] = sum / 3;
                }
            }
        }
        Image shadowed{ W, H, std::vector<uint8_t>((size_t)W * H * 4) };
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                const float sa = y >= 2 ? a[(size_t)(y - 2) * W + x] * 0.6f : 0;
                const uint8_t* p = &out.rgba[((size_t)y * W + x) * 4];
                uint8_t* q = &shadowed.rgba[((size_t)y * W + x) * 4];
                const float fa = p[3] / 255.0f, under = sa * (1 - fa), all = fa + under;
                for (int c = 0; c < 3; c++) {
                    q[c] = all > 0 ? (uint8_t)std::lround(p[c] * fa / all) : 0;
                }
                q[3] = (uint8_t)std::lround(all * 255);
            }
        }
        return shadowed;
    }

    // Each game's logo, whole, read at its first use (1 MP1, 2 MP2, 3 MP3).
    const Image& logo(int game) {
        static Image logos[4];
        static bool read[4];
        if (game < 0 || game > 3) {
            static const Image none;
            return none;
        }
        if (!read[game]) {
            read[game] = true;
            const auto start = std::chrono::steady_clock::now();
            logos[game] = game == 0 ? title_logo(logo(3)) : game == 1 ? mp1_logo() : game == 2 ? mp2_logo() : mp3_logo();
            if (logos[game].empty()) {
                fprintf(stderr, "[combined] MP%d's logo could not be read from its ROM: none drawn\n", game == 0 ? 3 : game);
            }
            const char* names[] = { "title_logo", "mp1_logo", "mp2_logo", "mp3_logo" };
            fprintf(stderr, "[combined] %s made in %.1f ms\n", names[game],
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
            dump(logos[game], names[game]);
        }
        return logos[game];
    }
}

// combined_logo(game, dst, max_w, max_h), a native at 0x8F000F14 (mp3-patches/roulette.c declares it): game's logo (1
// MP1, 2 MP2, 3 MP3, 0 the combined title's) cropped to its opaque part and fit in max_w x max_h pixels, written at dst as an MP3 sprite file
// of one 32-bit image (as its own logo's file, 0x10/2), which func_80055810_main makes a sprite of; its size in bytes,
// 0 if the logo can't be read. dst 0: the size alone, to allocate. The image's width and height are the file's u16s
// at +0x14 and +0x16, its centre the image's middle.
extern "C" void combined_logo(uint8_t* rdram, recomp_context* ctx) {
    const int game = (int32_t)ctx->r4;
    const gpr dst = ctx->r5;
    const int max_w = (int32_t)ctx->r6, max_h = (int32_t)ctx->r7;
    const Image& whole = logo(game);
    const Image image = whole.empty() ? Image{} : fit(whole, std::min(max_w, 1024), std::min(max_h, 1024));
    if (image.empty()) {
        ctx->r2 = 0;
        return;
    }
    const std::vector<uint8_t> file = mainfs::sprite_file(image.w, image.h, image.rgba);
    const uint32_t size = (uint32_t)file.size();
    ctx->r2 = (gpr)(int32_t)size;
    if ((uint32_t)dst == 0) {
        return;
    }
    for (uint32_t i = 0; i < size; i++) {
        MEM_B(i, dst) = (int8_t)file[i];
    }
}

// MP1's title picture `which`, its files 0xA/0x17C to 0x182 (16-bit colour), with its sides painted on
// (src/title_pictures.cpp), RGB. Each made at its first use and kept; empty if it can't be read.
namespace {
    const std::vector<uint8_t>& title_picture(int which) {
        using namespace title_pictures;
        static std::array<std::vector<uint8_t>, PICTURES> made;
        static std::array<bool, PICTURES> tried{};
        which = std::clamp(which, 0, PICTURES - 1);
        if (tried[which]) {
            return made[which];
        }
        tried[which] = true;
        const auto start = std::chrono::steady_clock::now();
        const std::vector<uint8_t> d = mainfs::file(guest_rom(combined_roms::MP1), MP1_FS, 0xA, 0x17C + which);
        int w, h;
        size_t at;
        if (!sprite_image(d, 0x10, 2, w, h, at) || w != W || h != H) {
            fprintf(stderr, "[combined] MP1's title picture %d could not be read from its ROM\n", which);
            return made[which];
        }
        std::vector<uint8_t> rgb((size_t)W * H * 3);
        for (size_t i = 0; i < (size_t)W * H; i++) {
            const uint16_t c = be16(d, at + i * 2);
            for (int n = 0; n < 3; n++) {
                const int five = (c >> (11 - 5 * n)) & 0x1F;
                rgb[i * 3 + n] = (uint8_t)(five << 3 | five >> 2);
            }
        }
        made[which] = widened(rgb, which);
        fprintf(stderr, "[combined] MP1's title picture %d made wide in %.1f ms\n", which,
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        return made[which];
    }
}

// combined_title_piece(picture, piece, dst), a native at 0x8F00106C (mp1-patches/title.c declares it): one of the
// pieces, from the left, that MP1's title picture with its sides is drawn in, as an MP1 sprite file of one 16-bit image
// (as the picture's own file; the two games' sprite files are alike), written at dst; its size in bytes, 0 if there is
// none. dst 0: the size alone, to allocate.
extern "C" void combined_title_piece(uint8_t* rdram, recomp_context* ctx) {
    constexpr int PIECES = 8, PIECE_W = 108; // mp1-patches/title.c's
    static_assert(PIECES * PIECE_W == title_pictures::WIDE);
    constexpr uint32_t PIXELS = 0x2C, SIZE = PIXELS + PIECE_W * title_pictures::H * 2;
    const int piece = (int32_t)ctx->r5;
    const gpr dst = ctx->r6;
    const std::vector<uint8_t>& picture = title_picture((int32_t)ctx->r4);
    ctx->r2 = 0;
    if (picture.empty() || piece < 0 || piece >= PIECES) {
        return;
    }
    ctx->r2 = SIZE;
    if ((uint32_t)dst == 0) {
        return;
    }
    // The header's words as the picture's own file has them.
    for (uint32_t i = 0; i < PIXELS; i += 4) {
        MEM_W(i, dst) = 0;
    }
    MEM_W(0x00, dst) = 0x20;
    MEM_W(0x04, dst) = PIXELS;
    MEM_W(0x08, dst) = PIXELS;
    MEM_W(0x0C, dst) = SIZE;
    MEM_H(0x10, dst) = 1;
    MEM_H(0x14, dst) = PIECE_W;
    MEM_H(0x16, dst) = title_pictures::H;
    MEM_H(0x18, dst) = 0x10; // RGBA16
    MEM_W(0x20, dst) = PIXELS;
    MEM_H(0x24, dst) = PIECE_W;
    MEM_H(0x26, dst) = title_pictures::H;
    MEM_H(0x28, dst) = PIECE_W / 2;
    MEM_H(0x2A, dst) = title_pictures::H / 2;
    for (int y = 0; y < title_pictures::H; y++) {
        for (int x = 0; x < PIECE_W; x++) {
            const uint8_t* p = &picture[((size_t)y * title_pictures::WIDE + piece * PIECE_W + x) * 3];
            const uint16_t c = (uint16_t)((p[0] >> 3) << 11 | (p[1] >> 3) << 6 | (p[2] >> 3) << 1 | 1);
            MEM_H(PIXELS + (y * PIECE_W + x) * 2, dst) = (int16_t)c;
        }
    }
}

// The menus' backdrops in each game's colour (the look chosen for them: MP1's pages orange, MP2's green, MP3's as they are).
// Board select's backdrop is a model, MP3's file 0x14/4: a 64x64 4-bit texture whose 16 colours are its FORM's PAL1, a
// u16 number, u16 count and RGBA32 colours. The model loader (asm in the decomp) makes them the N64's RGBA16 colours
// somewhere of its own, which is what is drawn; that copy is found by its colours once the model is made, and a page
// turned writes it in that page's game's hues. A copy written is checked to still hold what was written last before it
// is written again, so a screen gone (its memory freed and used again) is never written to.
namespace {
    struct BackdropPalette {
        std::vector<uint32_t> rgba32;     // the file's colours, as made
        std::vector<gpr> copies;          // where the loader's RGBA16 copies are
        std::vector<uint16_t> written;    // what they hold now
        bool searched = false;            // the copies looked for, once the model is made
    };
    std::vector<BackdropPalette> backdrop_palettes;

    uint16_t rgba16(uint32_t c) {
        return (uint16_t)(((c >> 27) & 0x1F) << 11 | ((c >> 19) & 0x1F) << 6 | ((c >> 11) & 0x1F) << 1 | ((c & 0xFF) >= 0x80));
    }

    // A colour of the backdrop's blue-purple band (hues 200 to 300, saturation 0.25 up) turned to the game's hue, its
    // place in the band kept, closer together (the mock-ups'); one outside the band (its white glints) as it is.
    uint32_t game_hue(uint32_t c, int game) {
        static const float hue[] = { -1, 20, 140, -1 };
        if (game < 0 || game > 3 || hue[game] < 0) {
            return c;
        }
        const float r = (c >> 24) / 255.0f, g = ((c >> 16) & 0xFF) / 255.0f, b = ((c >> 8) & 0xFF) / 255.0f;
        const float mx = std::max({ r, g, b }), mn = std::min({ r, g, b }), d = mx - mn;
        if (mx <= 0 || d / mx < 0.25f) {
            return c;
        }
        float h = mx == r ? std::fmod((g - b) / d + 6.0f, 6.0f) : mx == g ? (b - r) / d + 2.0f : (r - g) / d + 4.0f;
        h *= 60.0f;
        if (h < 200.0f || h > 300.0f) {
            return c;
        }
        h = std::fmod(hue[game] + (h - 237.5f) * 0.6f + 360.0f, 360.0f) / 60.0f;
        const float s = d / mx, v = mx, f = h - std::floor(h);
        const float p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
        float o[3];
        switch ((int)h % 6) {
            case 0: o[0] = v; o[1] = t; o[2] = p; break;
            case 1: o[0] = q; o[1] = v; o[2] = p; break;
            case 2: o[0] = p; o[1] = v; o[2] = t; break;
            case 3: o[0] = p; o[1] = q; o[2] = v; break;
            case 4: o[0] = t; o[1] = p; o[2] = v; break;
            default: o[0] = v; o[1] = p; o[2] = q; break;
        }
        auto byte = [](float x) { return (uint32_t)std::lround(std::clamp(x, 0.0f, 1.0f) * 255.0f); };
        return byte(o[0]) << 24 | byte(o[1]) << 16 | byte(o[2]) << 8 | (c & 0xFF);
    }

    uint32_t rdram_u8(uint8_t* rdram, gpr at) { return (uint8_t)MEM_B(0, at); }
    uint32_t rdram_be32(uint8_t* rdram, gpr at) {
        return rdram_u8(rdram, at) << 24 | rdram_u8(rdram, at + 1) << 16 | rdram_u8(rdram, at + 2) << 8 | rdram_u8(rdram, at + 3);
    }

    constexpr gpr RDRAM_START = (gpr)(int32_t)0x80000000;
    constexpr uint32_t RDRAM_SIZE = 0x800000;

    // The file's palettes, read before the model is made (the loader may change the file as it makes it).
    void backdrop_read(uint8_t* rdram, gpr form) {
        backdrop_palettes.clear();
        if (rdram_be32(rdram, form) != 0x464F524D) { // "FORM"
            fprintf(stderr, "[combined] menu backdrop: its file isn't a FORM (%08X): left as it is\n",
                rdram_be32(rdram, form));
            return;
        }
        const uint32_t size = rdram_be32(rdram, form + 4);
        for (uint32_t at = 12; size < 0x100000 && at + 8 <= size + 8;) {
            const uint32_t type = rdram_be32(rdram, form + at), n = rdram_be32(rdram, form + at + 4);
            if (type == 0x50414C31 && n >= 4) { // "PAL1"
                BackdropPalette p;
                const uint32_t count = rdram_be32(rdram, form + at + 8) & 0xFFFF;
                for (uint32_t i = 0; i < count && 4 + 4 * i + 4 <= n; i++) {
                    p.rgba32.push_back(rdram_be32(rdram, form + at + 12 + 4 * i));
                }
                if (!p.rgba32.empty() && p.rgba32.size() <= 256) {
                    backdrop_palettes.push_back(std::move(p));
                }
            }
            at += 8 + n + (n & 1);
        }
        if (backdrop_palettes.empty()) {
            fprintf(stderr, "[combined] menu backdrop: no palette in its file: left as it is\n");
        }
    }

    // The loader's RGBA16 copies of the palettes, looked for once the model is made.
    void backdrop_search(uint8_t* rdram) {
        for (BackdropPalette& p : backdrop_palettes) {
            if (p.searched) {
                continue;
            }
            p.searched = true;
            std::vector<uint16_t> want(p.rgba32.size());
            std::transform(p.rgba32.begin(), p.rgba32.end(), want.begin(), rgba16);
            const uint32_t len = (uint32_t)want.size() * 2;
            for (uint32_t off = 0; off + len <= RDRAM_SIZE; off += 2) {
                if ((uint16_t)MEM_H(0, RDRAM_START + off) != want[0]) {
                    continue;
                }
                uint32_t i = 1;
                while (i < want.size() && (uint16_t)MEM_H(2 * i, RDRAM_START + off) == want[i]) {
                    i++;
                }
                if (i == want.size()) {
                    p.copies.push_back(RDRAM_START + off);
                }
            }
            p.written = want;
            fprintf(stderr, "[combined] menu backdrop: a palette of %zu colours, %zu copies of it drawn from\n",
                p.rgba32.size(), p.copies.size());
        }
    }

    void backdrop_colour(uint8_t* rdram, int game) {
        backdrop_search(rdram);
        for (BackdropPalette& p : backdrop_palettes) {
            std::vector<uint16_t> now(p.rgba32.size());
            for (size_t i = 0; i < now.size(); i++) {
                now[i] = rgba16(game_hue(p.rgba32[i], game));
            }
            std::erase_if(p.copies, [&](gpr at) {
                for (size_t i = 0; i < p.written.size(); i++) {
                    if ((uint16_t)MEM_H(2 * i, at) != p.written[i]) {
                        return true;
                    }
                }
                return false;
            });
            for (gpr at : p.copies) {
                for (size_t i = 0; i < now.size(); i++) {
                    MEM_H(2 * i, at) = (int16_t)now[i];
                }
            }
            p.written = now;
        }
    }
}

// combined_menu_colour(game, form), a native at 0x8F000F68 (mp3-patches/logo_title.c declares it): form not 0, a menu
// backdrop's model file about to make a model (mp3-patches/boards.c's func_8000B108_main), its palettes read; else the
// backdrop in game's colour (1 MP1, 2 MP2, 3 MP3; 0 MP3's too), its palettes' copies looked for at the first call
// after the model is made.
extern "C" void combined_menu_colour(uint8_t* rdram, recomp_context* ctx) {
    const int game = (int32_t)ctx->r4;
    const gpr form = ctx->r5;
    if ((uint32_t)form != 0) {
        backdrop_read(rdram, form);
        return;
    }
    backdrop_colour(rdram, game);
}

// The page tabs (the menus' chosen look): a strip of the games' logos in place of the page windows' "L logo R", the page's
// game's tab big and lit in the middle, the previous and next pages' small and dim either side, and the L and R
// buttons' badges at the strip's ends. Each a sprite of its own (one picture of the strip would not fit the temp heap).
namespace {
    // `src` laid over `dst` with its top left at (x, y), its colours times `bright` and its alpha times `alpha`.
    void over(Image& dst, const Image& src, int x, int y, float bright = 1, float alpha = 1) {
        for (int sy = 0; sy < src.h; sy++) {
            for (int sx = 0; sx < src.w; sx++) {
                const int dx = x + sx, dy = y + sy;
                if (dx < 0 || dy < 0 || dx >= dst.w || dy >= dst.h) {
                    continue;
                }
                const uint8_t* s = &src.rgba[((size_t)sy * src.w + sx) * 4];
                uint8_t* d = &dst.rgba[((size_t)dy * dst.w + dx) * 4];
                const float a = s[3] / 255.0f * alpha, under = d[3] / 255.0f * (1 - a), out = a + under;
                if (out <= 0) {
                    continue;
                }
                for (int c = 0; c < 3; c++) {
                    d[c] = (uint8_t)std::lround(std::clamp((s[c] * bright * a + d[c] * under) / out, 0.0f, 255.0f));
                }
                d[3] = (uint8_t)std::lround(out * 255);
            }
        }
    }

    // A rounded box `w` x `h` game pixels (made `detail` times as fine) of `fill`, inside a `border` `line` wide.
    Image tab_box(float w, float h, float r, float line, const uint8_t fill[4], const uint8_t border[4], int detail) {
        const float d = (float)detail;
        int iw = (int)std::lround(w * d);
        iw += (4 - iw % 4) % 4;
        const int ih = (int)std::lround(h * d);
        Image image{ iw, ih, std::vector<uint8_t>((size_t)iw * ih * 4) };
        const float cx = iw / 2.0f, cy = ih / 2.0f, hw = w * d / 2 - 0.5f, hh = h * d / 2 - 0.5f;
        paint(image, [&](float x, float y) { return box_outside(x, y, cx, cy, hw, hh, r * d); }, border);
        Image inside{ iw, ih, std::vector<uint8_t>((size_t)iw * ih * 4) };
        paint(inside, [&](float x, float y) {
            return box_outside(x, y, cx, cy, hw - line * d, hh - line * d, std::max(0.0f, (r - line) * d));
        }, fill);
        for (size_t i = 0; i < (size_t)iw * ih; i++) { // the fill in place of the border's colour there, not over it
            const float a = inside.rgba[i * 4 + 3] / 255.0f;
            for (int c = 0; c < 4; c++) {
                image.rgba[i * 4 + c] = (uint8_t)std::lround(inside.rgba[i * 4 + c] * a + image.rgba[i * 4 + c] * (1 - a));
            }
        }
        return image;
    }

    Image page_tab(int kind, bool lit, int count, int current, int detail) {
        const float d = (float)detail;
        if (kind == 4 || kind == 5) { // the L or R button's badge
            static const uint8_t fill[4] = { 60, 60, 70, 255 }, border[4] = { 230, 230, 230, 255 };
            static const uint8_t white[4] = { 255, 255, 255, 255 };
            Image image = tab_box(16, 15, 4, 1, fill, border, detail);
            const char* letter = kind == 4 ? "L" : "R";
            const float height = 8 * d, x = (image.w - text_width(letter, height, 0)) / 2, y = (image.h - height) / 2;
            const std::vector<Segment> strokes = text_strokes(letter, x, y, height, 0);
            paint_strokes(image, strokes, 0.85f * d, white);
            return image;
        }
        const Image& whole = logo(kind);
        if (whole.empty()) {
            return {};
        }
        if (lit) {
            static const uint8_t fill[4] = { 255, 250, 232, 235 }, border[4] = { 255, 200, 40, 255 };
            static const uint8_t on[4] = { 255, 170, 0, 255 }, off[4] = { 150, 140, 120, 200 };
            Image image = tab_box(101, 31, 9, 2, fill, border, detail);
            const bool dots = count > 1;
            const Image mark = fit(whole, (int)(83 * d), (int)((dots ? 19 : 23) * d));
            const int top = (int)std::lround((dots ? 3 * d : (image.h - mark.h) / 2.0f));
            over(image, mark, (image.w - mark.w) / 2, top);
            for (int i = 0; dots && i < count; i++) { // the game's pages, the one shown filled
                const float cx = image.w / 2.0f + (i - (count - 1) / 2.0f) * 6 * d, cy = image.h - 4.5f * d;
                paint(image, [&](float x, float y) { return mp::same_math::hypot(x - cx, y - cy) - 1.6f * d; },
                      i == current ? on : off);
            }
            return image;
        }
        static const uint8_t fill[4] = { 20, 20, 60, 140 }, border[4] = { 255, 255, 255, 90 };
        Image image = tab_box(71, 23, 7, 1, fill, border, detail);
        const Image mark = fit(whole, (int)(60 * d), (int)(18 * d));
        over(image, mark, (image.w - mark.w) / 2, (image.h - mark.h) / 2, 0.92f, 235 / 255.0f);
        return image;
    }
}

// combined_logo_tab(kind, dst, look, detail), a native at 0x8F000F6C (mp3-patches/logo_title.c declares it): a page
// tab's picture as an MP3 sprite file (as combined_logo's), `detail` times as fine as the game's pixels. kind 1 to 3 a
// game's tab (look's bit 0 lit; when lit, look's bits 8-15 the game's page count and 16-23 the page shown, dots under
// the logo when more than one), 4 the L button's badge, 5 the R's. Its size in bytes, 0 if it can't be made (the
// game's logo unread); dst 0: the size alone, to allocate.
extern "C" void combined_logo_tab(uint8_t* rdram, recomp_context* ctx) {
    const int kind = (int32_t)ctx->r4;
    const gpr dst = ctx->r5;
    const uint32_t look = (uint32_t)ctx->r6;
    const int detail = std::clamp((int)(int32_t)ctx->r7, 1, 4);
    const Image image = kind < 1 || kind > 5 ? Image{}
        : page_tab(kind, look & 1, (look >> 8) & 0xFF, (look >> 16) & 0xFF, detail);
    dump(image, ("tab" + std::to_string(kind) + ((look & 1) ? "_lit" : "") + "_" + std::to_string((look >> 8) & 0xFF) +
                 "_" + std::to_string((look >> 16) & 0xFF)).c_str());
    if (image.empty()) {
        ctx->r2 = 0;
        return;
    }
    const std::vector<uint8_t> file = mainfs::sprite_file(image.w, image.h, image.rgba);
    const uint32_t size = (uint32_t)file.size();
    ctx->r2 = (gpr)(int32_t)size;
    if ((uint32_t)dst == 0) {
        return;
    }
    for (uint32_t i = 0; i < size; i++) {
        MEM_B(i, dst) = (int8_t)file[i];
    }
}

// Party setup's choice of minigames (mp3-patches/minigame_toggles.c): the games' buttons, the list's own, its ON and OFF
// and its box, which is Tumble's caption box made any size.
namespace {
    enum { TOGGLE_BUTTON = 4, TOGGLE_PILL = 5, TOGGLE_ARROW = 6, TOGGLE_STICK = 7, TOGGLE_BADGE = 8, TOGGLE_BOX = 10,
           TOGGLE_PLAIN = 20, TOGGLE_TAB = 21, TOGGLE_SLASH = 22 };

    Image toggle_button(int game, bool on, int detail) {
        static const uint8_t lit[4] = { 255, 250, 232, 255 }, yellow[4] = { 255, 206, 40, 255 };
        static const uint8_t grey[4] = { 122, 122, 128, 255 }, light[4] = { 196, 196, 200, 255 };
        if (game == TOGGLE_BUTTON) {
            return tab_box(80, 32, 7, 2, lit, yellow, detail);
        }
        const Image& whole = logo(game);
        if (whole.empty()) {
            return {};
        }
        Image image = tab_box(72, 27, 7, 2, on ? lit : grey, on ? yellow : light, detail);
        const Image mark = fit(whole, 60 * detail, 20 * detail);
        over(image, mark, (image.w - mark.w) / 2, (image.h - mark.h) / 2, on ? 1.0f : 0.8f);
        return image;
    }

    // `greyed`, one that can't be changed: grey whether it is ON or OFF, and half the page's own colour, since MP3 draws a
    // 32-bit sprite whole whatever its alpha.
    Image toggle_pill(bool on, bool selected, bool greyed, int detail) {
        static const uint8_t green[4] = { 74, 190, 74, 255 }, dark[4] = { 24, 112, 40, 255 };
        static const uint8_t grey[4] = { 140, 140, 146, 255 }, dim[4] = { 92, 92, 98, 255 };
        static const uint8_t white[4] = { 255, 255, 255, 255 }, pale[4] = { 222, 222, 226, 255 };
        static const uint8_t page[3] = { 255, 239, 231 };
        const float d = (float)detail, h = selected ? 16.0f : 12.0f;
        Image image = tab_box(selected ? 36.0f : 28.0f, h, h / 3, selected ? 2.0f : 1.0f, on && !greyed ? green : grey,
                              (on || selected) && !greyed ? dark : dim, detail);
        const char* text = on ? "ON" : "OFF";
        const float height = (selected ? 7.5f : 6.0f) * d, gap = 1.2f * d;
        paint_strokes(image, text_strokes(text, (image.w - text_width(text, height, gap)) / 2 + 0.2f * d,
                                          (image.h - height) / 2, height, gap),
                      (selected ? 0.8f : 0.65f) * d, on ? white : pale);
        for (size_t i = 0; greyed && i < image.rgba.size(); i++) {
            image.rgba[i] = i % 4 == 3 ? image.rgba[i] : (uint8_t)((image.rgba[i] + page[i % 4]) / 2);
        }
        return image;
    }

    // The slash over a pill that is locked, from its lower left to its upper right and a little past both.
    Image toggle_slash(bool selected, int detail) {
        static const uint8_t grey[4] = { 122, 122, 126, 255 };
        const float d = (float)detail, across = selected ? 42.0f : 35.0f, up = selected ? 17.0f : 14.0f;
        const float length = std::sqrt(across * across + up * up), cx = across / length, cy = -up / length;
        const int w = selected ? 48 : 40, h = selected ? 20 : 16;
        Image image{ w * detail, h * detail, std::vector<uint8_t>((size_t)w * detail * h * detail * 4) };
        paint(image, [=](float x, float y) {
            const float dx = x - w * d / 2, dy = y - h * d / 2;
            return std::max(std::abs(dx * cx + dy * cy) - length * d / 2,
                            std::abs(dy * cx - dx * cy) - (selected ? 1.0f : 0.8f) * d);
        }, grey);
        return image;
    }

    // The list's arrow to the game before or the next: a triangle, orange with a yellow middle.
    Image toggle_arrow(bool right, int detail) {
        static const uint8_t rim[4] = { 206, 92, 20, 255 }, orange[4] = { 255, 150, 32, 255 };
        static const uint8_t yellow[4] = { 255, 222, 74, 255 };
        const float d = (float)detail, middle = 8 * d, slope = 0.85f; // half its height over its length
        Image image{ 12 * detail, 16 * detail, std::vector<uint8_t>((size_t)12 * detail * 16 * detail * 4) };
        const auto triangle = [&](float inset) {
            return [=](float x, float y) {
                const float along = right ? x : 12 * d - x, across = std::abs(y - middle);
                const float side = (across - (10.5f * d - along) * slope) / std::sqrt(1 + slope * slope);
                return std::max(1.5f * d - along, side) + inset * d;
            };
        };
        paint(image, triangle(0), rim);
        paint(image, triangle(1), orange);
        paint(image, triangle(2.2f), yellow);
        return image;
    }

    // MP1's Control Stick, at one of STICK_TURN steps of a turn, `detail` times as fine and as smooth as MP1's text. MP1
    // has one picture of a stick, its text's own letter for it (its file 0/122: 256 colours, then 10x12 letters from the
    // space, a byte a pixel), which its rules draw beside "Rotate". So its knob, the letter's first five rows, goes
    // around over the rest of it, seen from in front as the letter is, and the shaft reaches up under the knob.
    Image toggle_stick(int step, int detail) {
        constexpr int STICK_TURN = 8, W = 10, H = 12, LETTER = '(' - ' ', KNOB = 5, SHAFT = 3;
        constexpr int EDGE_X = 3, EDGE_Y = 2; // the picture is 4n pixels wide: MP3 loads another width a row too far
        constexpr float WIDE = 1.7f, HIGH = 1.0f; // the knob's way around, in the letter's pixels
        const std::vector<uint8_t> font = mainfs::file(guest_rom(combined_roms::MP1), MP1_FS, 0, 122);
        const size_t palette = mainfs::be32(font, 0), pixels = (size_t)mainfs::be32(font, 4) + LETTER * W * H;
        if (font.empty() || pixels + W * H > font.size() || palette + 2 > font.size()) {
            return {};
        }
        // A letter's pixel, its colour by its cover; the rows of the knob or the others'.
        const auto pixel = [&](int x, int y, bool knob) {
            std::array<float, 4> c{};
            if (!knob && y >= SHAFT && y < KNOB) {
                y = KNOB;
            }
            if (x < 0 || x >= W || y < 0 || y >= H || (y < KNOB) != knob) {
                return c;
            }
            const size_t at = palette + 2 * (size_t)font[pixels + y * W + x];
            const int v = at + 2 > font.size() ? 0 : font[at] << 8 | font[at + 1];
            if (v & 1) {
                c = { (v >> 11 & 31) / 31.0f, (v >> 6 & 31) / 31.0f, (v >> 1 & 31) / 31.0f, 1 };
            }
            return c;
        };
        const auto smooth = [&](float x, float y, bool knob) {
            const float left = std::floor(x), top = std::floor(y), fx = x - left, fy = y - top;
            std::array<float, 4> sum{};
            for (int i = 0; i < 4; i++) {
                const std::array<float, 4> c = pixel((int)left + (i & 1), (int)top + (i >> 1), knob);
                const float part = (i & 1 ? fx : 1 - fx) * (i >> 1 ? fy : 1 - fy);
                for (int j = 0; j < 4; j++) {
                    sum[j] += c[j] * part;
                }
            }
            return sum;
        };
        const float turn = step * 2 * 3.14159265f / STICK_TURN;
        const float dx = WIDE * mp::same_math::cos(turn), dy = HIGH * mp::same_math::sin(turn);
        const int w = (W + 2 * EDGE_X) * detail, h = (H + 2 * EDGE_Y) * detail;
        Image image{ w, h, std::vector<uint8_t>((size_t)w * h * 4) };
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                const float fx = (x + 0.5f) / detail - 0.5f - EDGE_X, fy = (y + 0.5f) / detail - 0.5f - EDGE_Y;
                const std::array<float, 4> base = smooth(fx, fy, false), knob = smooth(fx - dx, fy - dy, true);
                uint8_t* p = &image.rgba[((size_t)y * w + x) * 4];
                const float cover = knob[3] + base[3] * (1 - knob[3]);
                for (int i = 0; i < 3 && cover > 0; i++) {
                    p[i] = (uint8_t)std::lround(255 * std::min(1.0f, (knob[i] + base[i] * (1 - knob[3])) / cover));
                }
                p[3] = (uint8_t)std::lround(255 * std::min(1.0f, cover));
            }
        }
        return image;
    }

    // One of the nine pieces the box is laid out from, 0 to 8 by rows: corners of 16x16, the sides' 4 pixels of their
    // length and 4x4 of its middle, from the caption's own picture (MP3's file 0x87: one image, 8 bits a pixel, its body
    // 1 to 214 across and 1 to 45 down with the tail at its right, so the right side is the left mirrored).
    Image toggle_box(uint8_t* rdram, gpr file, int piece) {
        constexpr int LEFT = 1, TOP = 1, BOTTOM = 45, CORNER = 16, SIDE = 4;
        const int w = MEM_HU(0x14, file), h = MEM_HU(0x16, file);
        const gpr pixels = file + MEM_W(8, file), palette = file + MEM_W(0xC, file);
        if (w < 64 || w > 1024 || h <= BOTTOM || h > 256) {
            return {};
        }
        const int col = piece % 3, row = piece / 3;
        const int pw = col == 1 ? SIDE : CORNER, ph = row == 1 ? SIDE : CORNER;
        Image image{ pw, ph, std::vector<uint8_t>((size_t)pw * ph * 4) };
        for (int y = 0; y < ph; y++) {
            for (int x = 0; x < pw; x++) {
                const int from_x = LEFT + (col == 0 ? x : col == 1 ? 64 + x : CORNER - 1 - x);
                const int from_y = row == 0 ? TOP + y : row == 1 ? TOP + 20 + y : BOTTOM - (CORNER - 1) + y;
                const int at = MEM_BU(from_y * w + from_x, pixels) * 2; // the palette lies at an odd address
                const int c = MEM_BU(at, palette) << 8 | MEM_BU(at + 1, palette);
                uint8_t* p = &image.rgba[((size_t)y * pw + x) * 4];
                for (int i = 0; i < 3; i++) {
                    const int five = c >> (11 - i * 5) & 31;
                    p[i] = (uint8_t)(five << 3 | five >> 2);
                }
                p[3] = c & 1 ? 255 : 0;
            }
        }
        return image;
    }
}

// combined_minigames_picture(kind, dst, look, detail), a native at 0x8F000FDC (mp3-patches/setup_box.c declares
// it): one of its pictures as an MP3 sprite file, as combined_logo_tab's. kind 1 to 3 a game's button (look 1 on, 0
// off), 4 the list's, 5 a minigame's ON or OFF (look's bit 0 on, bit 1 the row chosen, bit 2 greyed out), 6 the list's arrows (look 0 left, 1
// right), 7 MP1's Control Stick turning (look the step, of 8), 8 the page tabs' L or R badge (look 0 L, 1 R), 10 to 18 the
// box's pieces (look the caption's file, read), 20 one plain colour (look, as RGBA), 21 a tab of Party Options (look's
// bit 0 the one open, its width from bit 8 up), 22 the slash over a locked 5 (look 1 the row chosen). Its size in
// bytes, 0 if it can't be made; dst 0: the size alone.
extern "C" void combined_minigames_picture(uint8_t* rdram, recomp_context* ctx) {
    const int kind = (int32_t)ctx->r4;
    const gpr dst = ctx->r5;
    const uint32_t look = (uint32_t)ctx->r6;
    const int detail = std::clamp((int)(int32_t)ctx->r7, 1, 4);
    Image image;
    if (kind >= 1 && kind <= TOGGLE_BUTTON) {
        image = toggle_button(kind, look & 1, detail);
    } else if (kind == TOGGLE_PILL) {
        image = toggle_pill(look & 1, look & 2, look & 4, detail);
    } else if (kind == TOGGLE_ARROW) {
        image = toggle_arrow(look & 1, detail);
    } else if (kind == TOGGLE_STICK) {
        image = toggle_stick(look & 7, detail);
    } else if (kind == TOGGLE_BADGE) {
        image = page_tab(look & 1 ? 5 : 4, false, 0, 0, detail);
    } else if (kind >= TOGGLE_BOX && kind < TOGGLE_BOX + 9) {
        image = toggle_box(rdram, ctx->r6, kind - TOGGLE_BOX);
    } else if (kind == TOGGLE_PLAIN) {
        image = { 4, 4, std::vector<uint8_t>(4 * 4 * 4) };
        for (size_t i = 0; i < image.rgba.size(); i++) {
            image.rgba[i] = (uint8_t)(look >> (24 - i % 4 * 8));
        }
    } else if (kind == TOGGLE_SLASH) {
        image = toggle_slash(look & 1, detail);
    } else if (kind == TOGGLE_TAB) { // in the caption's frame's colour, or a little darker than what is inside it
        static const uint8_t open[4] = { 255, 165, 107, 255 }, shut[4] = { 234, 220, 210, 255 };
        const uint8_t* fill = look & 1 ? open : shut;
        image = tab_box((float)std::clamp(look >> 8, 16u, 200u), 16, 5, 0, fill, fill, detail);
    }
    if (image.empty()) {
        ctx->r2 = 0;
        return;
    }
    if (kind < TOGGLE_BOX) {
        dump(image, ("toggle" + std::to_string(kind) + "_" + std::to_string(look)).c_str());
    }
    const std::vector<uint8_t> file = mainfs::sprite_file(image.w, image.h, image.rgba);
    const uint32_t size = (uint32_t)file.size();
    ctx->r2 = (gpr)(int32_t)size;
    for (uint32_t i = 0; (uint32_t)dst != 0 && i < size; i++) {
        MEM_B(i, dst) = (int8_t)file[i];
    }
}

// For src/combined.cpp's scene_backdrop: MP2's or MP3's (game) background `index`, 320x240 RGBA5551 in rows from the top;
// empty if it is of another size or can't be read. On MP3's game thread, while MP3 runs.
std::vector<uint16_t> combined_background_picture(combined_roms::Game game, uint32_t index) {
    return game == combined_roms::MP2 ? background_picture(guest_rom(game), MP2_PICTURES, index) :
        background_picture(running_rom(), MP3_PICTURES, index);
}
