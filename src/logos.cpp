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
// Each is read once, at its first use, then kept. The guests' ROMs are read where their boots read them
// (src/roms.h's read_guest: the stored copies the launcher keeps); MP3's is the running one.
// COMBINED_LOGO_DUMP=<dir> writes each logo read there as a .tga, and MP2's whole title picture, to check them by.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

#include "recomp.h"
#include "librecomp/game.hpp"
#include "roms.h"

extern "C" void mp2_func_80096C10_97810(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp2_func_80096708_97308(uint8_t* rdram, recomp_context* ctx);
extern "C" void mp2_func_80096188_96D88(uint8_t* rdram, recomp_context* ctx);
bool combined_with_mp2_tables(const std::function<void()>& f); // src/combined.cpp's

namespace {
    // A picture, its pixels' colours straight (not multiplied by their alpha), RGBA in rows.
    struct Image {
        int w = 0, h = 0;
        std::vector<uint8_t> rgba;
        bool empty() const { return w <= 0 || h <= 0; }
    };

    // A ROM's bytes from `at`, `n` of them (fewer at its end, none past it).
    using Reader = std::function<std::vector<uint8_t>(size_t at, size_t n)>;

    uint32_t be32(const std::vector<uint8_t>& d, size_t at) {
        return at + 4 > d.size() ? 0 : (uint32_t)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3];
    }
    uint16_t be16(const std::vector<uint8_t>& d, size_t at) {
        return at + 2 > d.size() ? 0 : (uint16_t)(d[at] << 8 | d[at + 1]);
    }

    // A reader of bytes held.
    Reader held(std::vector<uint8_t> bytes) {
        auto kept = std::make_shared<std::vector<uint8_t>>(std::move(bytes));
        return [kept](size_t at, size_t n) {
            if (at >= kept->size()) {
                return std::vector<uint8_t>{};
            }
            return std::vector<uint8_t>(kept->begin() + at, kept->begin() + std::min(at + n, kept->size()));
        };
    }

    // A guest's ROM, where its boot reads it from (src/roms.h), or why not in the log.
    Reader guest_rom(combined_roms::Game game) {
        std::string error;
        std::vector<uint8_t> rom = combined_roms::read_guest(game, &error);
        if (rom.empty()) {
            std::fprintf(stderr, "[logos] %s's ROM: %s\n", combined_roms::info(game).display_name, error.c_str());
        }
        return held(std::move(rom));
    }

    Reader running_rom() {
        const std::span<const uint8_t> rom = recomp::get_rom();
        return held(std::vector<uint8_t>(rom.begin(), rom.end()));
    }

    // The data file system the three games share (each main's DataRead's): u32 dirs, u32 offsets from its start; a dir
    // u32 files, u32 offsets from the dir's start; a file u32 size, u32 compression (0 none, 1 LZSS: all the logos'),
    // its data. Dir `dir`'s file `f`, decoded, or empty.
    std::vector<uint8_t> fs_file(const Reader& read, uint32_t fs, uint32_t dir, uint32_t f) {
        if (dir >= be32(read(fs, 4), 0)) {
            return {};
        }
        const uint32_t d = fs + be32(read(fs + 4 + 4 * dir, 4), 0);
        if (f >= be32(read(d, 4), 0)) {
            return {};
        }
        const uint32_t at = d + be32(read(d + 4 + 4 * f, 4), 0);
        const std::vector<uint8_t> head = read(at, 8);
        const uint32_t size = be32(head, 0), compression = be32(head, 4);
        if (head.size() < 8 || size > 0x100000) {
            return {};
        }
        if (compression == 0) {
            std::vector<uint8_t> out = read(at + 8, size);
            return out.size() == size ? out : std::vector<uint8_t>{};
        }
        if (compression != 1) {
            return {};
        }
        const std::vector<uint8_t> src = read(at + 8, size + size / 8 + 16); // LZSS's most
        std::vector<uint8_t> out;
        out.reserve(size);
        uint8_t window[1024]{};
        size_t w = 0x3BE, i = 0;
        while (out.size() < size && i < src.size()) {
            const uint8_t flags = src[i++];
            for (int bit = 0; bit < 8 && out.size() < size && i < src.size(); bit++) {
                if (flags & (1 << bit)) {
                    out.push_back(window[w] = src[i++]);
                    w = (w + 1) & 0x3FF;
                    continue;
                }
                if (i + 2 > src.size()) {
                    return {};
                }
                const size_t from = src[i] | (src[i + 1] & 0xC0) << 2;
                const int count = (src[i + 1] & 0x3F) + 3;
                i += 2;
                for (int k = 0; k < count; k++) {
                    out.push_back(window[w] = window[(from + k) & 0x3FF]);
                    w = (w + 1) & 0x3FF;
                }
            }
        }
        return out.size() == size ? out : std::vector<uint8_t>{};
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
        const std::vector<uint8_t> d = fs_file(running_rom(), MP3_FS, 0x10, 2);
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
        const std::vector<uint8_t> colour = fs_file(read, MP1_FS, 9, 114), alpha = fs_file(read, MP1_FS, 9, 115);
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

    // MP2's title picture, 320x240 RGBA5551, by its own decoder, or empty.
    constexpr int TITLE_W = 320, TITLE_H = 240;
    std::vector<uint16_t> mp2_title_picture(const Reader& read) {
        // MP2's backgrounds: u32 count, u32 offsets from the start. One: u32 parts, u32 offsets from its start, the
        // last its end; its first part u32 tile width, height, columns, rows; its second the decoder's "HVQ-MPS 1.1"
        // start; then each tile in rows from the bottom up, "HVQS" and its data.
        constexpr uint32_t BACKGROUNDS = 0x1164160, TITLE = 0x3E;
        const uint32_t count = be32(read(BACKGROUNDS, 4), 0);
        if (count <= TITLE + 1 || count > 0x1000) {
            return {};
        }
        const std::vector<uint8_t> table = read(BACKGROUNDS + 4, 4 * count);
        const uint32_t start = be32(table, 4 * TITLE), end = be32(table, 4 * (TITLE + 1));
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
        if (tile_w != 64 || tile_h != 48 || columns * tile_w != TITLE_W || rows * tile_h != TITLE_H ||
            parts < 2 + (uint32_t)(columns * rows)) {
            return {};
        }

        // The decoder's memory: MP2's main (its .entry and .main sections, ROM 0x1000 at 0x80000400) and its zeroed
        // data past them, then the picture, a tile's output and the decoder's work at addresses of their own, below a
        // stack. As the runtime's rdram: each word's bytes swapped.
        constexpr uint32_t BASE = 0x80000000, MAIN = 0x80000400, MAIN_ROM = 0x1000, MAIN_SIZE = 0x60 + 0xD4790;
        constexpr uint32_t PICTURE = 0x80400000, TILE = 0x80500000, WORK = 0x80600000, STACK = 0x807FFF00;
        std::vector<uint8_t> memory(0x800000);
        auto put = [&](uint32_t to, const std::vector<uint8_t>& bytes) {
            for (size_t i = 0; i < bytes.size(); i++) {
                memory[(to - BASE + i) ^ 3] = bytes[i];
            }
        };
        const std::vector<uint8_t> main = read(MAIN_ROM, MAIN_SIZE);
        if (main.size() != MAIN_SIZE) {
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
        // finds in the running game's tables: MP2's, for the while.
        std::vector<uint16_t> picture((size_t)TITLE_W * TITLE_H);
        const bool ran = combined_with_mp2_tables([&] {
            call(mp2_func_80096C10_97810, 0xFF, 0, 0, 0); // its colour tables, as MP2 makes them first (opaque)
            call(mp2_func_80096708_97308, PICTURE + mps, 0, 0, 0);
            for (int t = 0; t < columns * rows; t++) {
                const uint32_t at = be32(map, 4 + 4 * (2 + t));
                call(mp2_func_80096188_96D88, PICTURE + at + 4, TILE, tile_w, WORK);
                // Its rows from the bottom up.
                const int x0 = (t % columns) * tile_w, y0 = (rows - 1 - t / columns) * tile_h;
                for (int y = 0; y < tile_h; y++) {
                    for (int x = 0; x < tile_w; x++) {
                        const size_t from = (TILE - BASE + 2 * (y * tile_w + x)) ^ 2;
                        picture[(size_t)(y0 + y) * TITLE_W + x0 + x] = (uint16_t)(memory[from] | memory[from + 1] << 8);
                    }
                }
            }
        });
        if (!ran) {
            std::fprintf(stderr, "[logos] MP2's title picture: MP2 is not there to decode it\n");
            return {};
        }
        return picture;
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
        const std::vector<uint8_t> file = fs_file(read, MP2_FS, 0xE, 0x1B);
        int pw, ph;
        size_t at;
        if (!sprite_image(file, RGBA32, 4, pw, ph, at) || pw != W || ph != H) {
            fprintf(stderr, "[combined] MP2's title patch could not be read: no MP2 logo\n");
            return {};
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
        Image out{ W, H, std::vector<uint8_t>((size_t)W * H * 4) };
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                uint8_t* p = &out.rgba[((size_t)y * W + x) * 4];
                for (int c = 0; c < 3; c++) {
                    p[c] = (uint8_t)under(x, y, c);
                }
                p[3] = (at_(x, y) & CUT_OUTSIDE) ? 0 : 0xFF;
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

    // Each game's logo, whole, read at its first use (1 MP1, 2 MP2, 3 MP3).
    const Image& logo(int game) {
        static Image logos[4];
        static bool read[4];
        if (game < 1 || game > 3) {
            static const Image none;
            return none;
        }
        if (!read[game]) {
            read[game] = true;
            logos[game] = game == 1 ? mp1_logo() : game == 2 ? mp2_logo() : mp3_logo();
            if (logos[game].empty()) {
                fprintf(stderr, "[combined] MP%d's logo could not be read from its ROM: none drawn\n", game);
            }
            const char* names[] = { "", "mp1_logo", "mp2_logo", "mp3_logo" };
            dump(logos[game], names[game]);
        }
        return logos[game];
    }
}

// combined_logo(game, dst, max_w, max_h), a native at 0x8F000F14 (mp3-patches/roulette.c declares it): game's logo (1
// MP1, 2 MP2, 3 MP3) cropped to its opaque part and fit in max_w x max_h pixels, written at dst as an MP3 sprite file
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
    const uint32_t pixels = 0x2C, size = pixels + (uint32_t)image.w * image.h * 4;
    ctx->r2 = (gpr)(int32_t)size;
    if ((uint32_t)dst == 0) {
        return;
    }
    std::vector<uint8_t> file(size);
    auto u32 = [&](size_t at, uint32_t v) { file[at] = v >> 24; file[at + 1] = v >> 16; file[at + 2] = v >> 8; file[at + 3] = (uint8_t)v; };
    auto u16 = [&](size_t at, uint16_t v) { file[at] = v >> 8; file[at + 1] = (uint8_t)v; };
    // The header's words as MP3's own logo file has them: 0x20, the pixels' offset twice, the file's end (where a
    // palette would be), one image.
    u32(0x00, 0x20);
    u32(0x04, pixels);
    u32(0x08, pixels);
    u32(0x0C, size);
    u16(0x10, 1);
    u16(0x14, (uint16_t)image.w);
    u16(0x16, (uint16_t)image.h);
    u16(0x18, 0x20);                 // RGBA32
    u32(0x20, pixels);               // the image: its pixels, size and centre
    u16(0x24, (uint16_t)image.w);
    u16(0x26, (uint16_t)image.h);
    u16(0x28, (uint16_t)(image.w / 2));
    u16(0x2A, (uint16_t)(image.h / 2));
    std::copy(image.rgba.begin(), image.rgba.end(), file.begin() + pixels);
    for (uint32_t i = 0; i < size; i++) {
        MEM_B(i, dst) = (int8_t)file[i];
    }
}
