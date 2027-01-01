// The Mini-Game Room's guest books (mp3-patches/minigame_room.c): what each one's window shows beside its name, as
// MP3's own books do, a picture of the minigame and what to do in it.
//
// The words are the guest game's own rules, from its ROM's explanation screen: MP2's by its table of four message ids
// a minigame (rules, controls, the other side's controls, a hint), MP1's by its message bank's order, and MP2's Duels',
// which that table has a placeholder for, from the window each Duel opens with (MP2_DUEL_RULES). They are wrapped here
// to the window's width beside the picture, MP3's own books' four lines under the name; where they are longer the
// sentences past the fourth line are left out.
//
// Neither ROM has a picture of its minigames (their explanation screens play the minigame itself), so the program takes
// one as the player plays it: a picture of the game every two seconds while a guest's minigame runs, less often as it
// goes on and none while it is paused (frame), one from its middle kept as it ends (end), in minigame_pictures/ beside
// the launcher's ROMs, on this PC only. The next play's takes its place. The renderer leaves what it draws out of RDRAM
// (MP3's main.cpp, a second draw of every frame), so it copies only the few frames before each picture there
// (runtime-patches/renderer.patch): a busy PC takes some milliseconds longer over each of those. A minigame that
// came up in a party has one, but not one bought with the coin bank's coins and not played yet, one that came up before
// the program took them, or MP2's Driver's Ed, open from the start: there its game's logo stands in the picture's place
// until it is played (again).
//
// Mini-Game Room Pictures (src/settings.cpp) set to Show Only or Off, none is taken, the renderer copies nothing and no
// file is written, so those already kept stay as they are. Show Only shows them still, Off none.
//
// The room is part of an online match, the same on every PC, and the pictures are each player's own: in a match none is
// shown. None is taken in one either: what the renderer copies is each PC's own drawing, and the guests' framebuffers
// are in the memory a match compares between them (src/online.cpp).

#include "room_books.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "librecomp/game.hpp"
#include "recompui/renderer.h"

#include "rewind_state.h"

extern "C" void osViGetNextFramebuffer_recomp(uint8_t* rdram, recomp_context* ctx);

namespace {
    constexpr gpr addr(uint32_t a) { return (gpr)(int32_t)a; }

    // MP3's preview pictures (func_80116C18_mgmode's buffers): 128x96, RGBA5551.
    constexpr int WIDTH = 128, HEIGHT = 96;
    constexpr size_t PIXELS = (size_t)WIDTH * HEIGHT;
    using Picture = std::vector<uint16_t>; // PIXELS of them

    // The guests' framebuffers, and what of one is the picture: MP2's and MP1's leave a black edge for a TV's border.
    constexpr int SCREEN_W = 320, SCREEN_H = 240;
    constexpr int EDGE_X = 16, EDGE_Y = 12;

    // The minigame being played, a picture of it every `every` frames (at 30 a second), which doubles, every other
    // picture dropped, when there are MOST. The renderer copies what it draws to RDRAM from RAM frames before each: the
    // frames queued by then come first. frame() runs on the guest's scheduler thread, begin() and end() on its main.
    constexpr size_t MOST = 8;
    constexpr int EVERY = 60, RAM = 6;
    std::mutex mutex;
    struct Play {
        bool on = false;
        int game = 0, id = 0;
        bool duel = false;
        int32_t overlay = -1;
        int every = EVERY;
        long frames = 0;
        std::vector<std::shared_ptr<const Picture>> taken;

        // For rewind's copies of it (rewind_keep.h in MP3's engine), which share the pictures.
        bool operator==(const Play&) const = default;
        bool same(const Play& other) const { return *this == other; }
        size_t size_outside() const { return taken.size() * sizeof(taken[0]); }
    } play;

    bool to_ram = false; // whether the renderer does
    void render_to_ram(bool on) {
        to_ram = on;
        recompui::renderer::set_render_to_ram(on);
    }

    // For rewind and a start over (rewind_state.h) to put back, the renderer's copying off, for frame() to turn on again.
    fresh_start::Keep keep(play);
    class KeptToRam final : public mp_rewind::Kept {
    public:
        KeptToRam() { fresh_start::add(this); }
        std::shared_ptr<const void> copy() const override { return nullptr; }
        void put_back(const void*) override {
            if (to_ram) render_to_ram(false);
        }
    } to_ram_kept;

    // Whether the minigame's pictures are being taken, with the mutex held. Mini-Game Room Pictures set to Off or
    // Show Only as it is played drops what was taken of it, and set back to On it waits for the next minigame.
    bool taking() {
        if (play.on && !combined_room_pictures_taken()) {
            play = {};
            render_to_ram(false);
        }
        return play.on;
    }

    std::filesystem::path path(int game, int id) {
        char name[32];
        std::snprintf(name, sizeof(name), "mp%d-%02x.bin", game, id);
        return recomp::get_config_path() / "minigame_pictures" / name;
    }

    // The pictures read or kept so far; an empty one for a minigame that has none.
    std::map<std::pair<int, int>, Picture>& kept() {
        static std::map<std::pair<int, int>, Picture> pictures;
        return pictures;
    }

    const Picture& picture(int game, int id) {
        const auto it = kept().find({ game, id });
        if (it != kept().end()) return it->second;
        Picture read;
        std::ifstream in(path(game, id), std::ios::binary);
        std::vector<char> bytes(PIXELS * 2 + 1);
        in.read(bytes.data(), (std::streamsize)bytes.size());
        if ((size_t)in.gcount() == PIXELS * 2) {
            for (size_t i = 0; i < PIXELS; i++) {
                read.push_back((uint16_t)((uint8_t)bytes[2 * i] << 8 | (uint8_t)bytes[2 * i + 1]));
            }
        } else if (game == 1 && combined_room_mp1_minigame(id) != id) {
            // A track of Slot Car Derby not played from the room yet: a party's, whichever it was. Not kept as this
            // one's, as a party can take a newer.
            return picture(game, combined_room_mp1_minigame(id));
        }
        return kept()[{ game, id }] = std::move(read);
    }

    // The framebuffer at fb (RGBA5551), its edge cut, as a picture: each pixel the average of the ones it covers.
    Picture shrink(uint8_t* rdram, gpr fb) {
        constexpr float SX = (float)(SCREEN_W - 2 * EDGE_X) / WIDTH, SY = (float)(SCREEN_H - 2 * EDGE_Y) / HEIGHT;
        Picture out(PIXELS);
        for (int y = 0; y < HEIGHT; y++) {
            const float top = EDGE_Y + y * SY, bottom = top + SY;
            for (int x = 0; x < WIDTH; x++) {
                const float left = EDGE_X + x * SX, right = left + SX;
                float sum[3] = {}, all = 0;
                for (int sy = (int)top; sy < bottom; sy++) {
                    const float h = std::min(bottom, sy + 1.0f) - std::max(top, (float)sy);
                    for (int sx = (int)left; sx < right; sx++) {
                        const float a = h * (std::min(right, sx + 1.0f) - std::max(left, (float)sx));
                        const uint16_t c = (uint16_t)MEM_HU((sy * SCREEN_W + sx) * 2, fb);
                        sum[0] += a * (c >> 11 & 31);
                        sum[1] += a * (c >> 6 & 31);
                        sum[2] += a * (c >> 1 & 31);
                        all += a;
                    }
                }
                uint16_t c = 1;
                for (int k = 0; k < 3; k++) c |= (uint16_t)std::lround(sum[k] / all) << (11 - 5 * k);
                out[(size_t)y * WIDTH + x] = c;
            }
        }
        return out;
    }

    // How much there is to see in a picture: the spread of its brightness (0 to 31), 0 for a black or flat one, low for
    // one half faded out.
    float spread(const Picture& p) {
        double sum = 0, squares = 0;
        for (const uint16_t c : p) {
            const double v = 0.30 * (c >> 11 & 31) + 0.59 * (c >> 6 & 31) + 0.11 * (c >> 1 & 31);
            sum += v;
            squares += v * v;
        }
        const double mean = sum / PIXELS;
        return (float)std::sqrt(std::max(0.0, squares / PIXELS - mean * mean));
    }

    // MP3's window text codes: a space, and those that take no room.
    constexpr char SPACE = '\x10', INDENT = '\x1A';
    // The room for the words: beside the picture, past ten of MP3's wide indents, as wide as MP3's own books' widest
    // line; and with no picture, the window's.
    constexpr int INDENTS = 10, BESIDE = 160, WHOLE = 240, LINES = 4;
    constexpr gpr FONT_WIDTHS = addr(0x800A2194); // MP3's font: a byte a character

    int text_width(uint8_t* rdram, const std::string& s) {
        int w = 0;
        for (const char c : s) w += MEM_BU((uint8_t)c, FONT_WIDTHS);
        return w;
    }

    std::vector<std::string> wrap(uint8_t* rdram, const std::string& words, int width) {
        std::vector<std::string> lines(1);
        size_t at = 0;
        while (at < words.size()) {
            const size_t end = std::min(words.find(SPACE, at), words.size());
            const std::string word = words.substr(at, end - at);
            at = end + 1;
            const std::string with = lines.back().empty() ? word : lines.back() + SPACE + word;
            if (!lines.back().empty() && text_width(rdram, with) > width) {
                lines.push_back(word);
            } else {
                lines.back() = with;
            }
        }
        return lines;
    }

    // A minigame's rules as its game has them, in MP3's codes, on one line.
    std::string rules(int game, int id) {
        // MP2's explanation screen's messages: four u16s a minigame, from 1, the first its rules.
        constexpr uint32_t MP2_RULES = 0x3BC8B0;
        // Its Duels' own windows, from minigame 0x3B: a title, an empty line, the rules, an empty line, "Start Game".
        constexpr int MP2_DUEL = 0x3B;
        constexpr uint16_t MP2_DUEL_RULES[] = { 0x219, 0x21A, 0x224, 0x21B, 0x21D, 0x220 };
        constexpr int MP1_RULES = 0x2E8; // MP1's, by its minigame's id
        int message;
        id = game == 2 ? combined_room_mp2_minigame(id) : combined_room_mp1_minigame(id);
        const bool duel = game == 2 && id >= MP2_DUEL && id < MP2_DUEL + (int)std::size(MP2_DUEL_RULES);
        if (duel) {
            message = MP2_DUEL_RULES[id - MP2_DUEL];
        } else if (game == 2) {
            message = combined_guest_half(2, MP2_RULES + (uint32_t)(id - 1) * 8);
        } else {
            message = MP1_RULES + id;
        }
        std::vector<std::string> lines(1);
        for (const char c : combined_guest_message(game, message)) {
            if (c == '\x0A') {
                lines.emplace_back();
            } else if (c != '\x0B') {
                lines.back() += c == ' ' || c == INDENT ? SPACE : c;
            }
        }
        auto empty = [](const std::string& s) { return s.find_first_not_of(SPACE) == std::string::npos; };
        size_t first = 0, last = lines.size();
        if (duel) {
            while (first < last && !empty(lines[first])) first++;
            while (last > first && !empty(lines[last - 1])) last--;
        }
        std::string out;
        for (size_t i = first; i < last; i++) {
            // MP2's Item minigames' last line, a button (0xFE) for the items' explanations.
            if (lines[i].find('\xFE') != std::string::npos) continue;
            for (const char c : lines[i] + SPACE) {
                if (c != SPACE || (!out.empty() && out.back() != SPACE)) out += c;
            }
        }
        while (!out.empty() && out.back() == SPACE) out.pop_back();
        // An ASCII ? or . crashes MP3's text.
        for (char& c : out) c = c == '?' ? '\xC3' : c == '.' ? '\x85' : c;
        return out;
    }

    // Where each of the words' sentences ends: past a . ! or ? (or several), at the end or before a capital or a button
    // (MP3's ! " ' ( & + draw A, B, the C Buttons, the stick, Z and Start), so not after "Totem Bros." in one.
    std::vector<size_t> sentences(const std::string& s) {
        auto stop = [](char c) { return c == '\x85' || c == '\xC2' || c == '\xC3'; };
        std::vector<size_t> ends;
        for (size_t i = 0; i < s.size(); i++) {
            if (!stop(s[i]) || (i + 1 < s.size() && stop(s[i + 1]))) continue;
            size_t next = i + 1;
            while (next < s.size() && ((uint8_t)s[next] < 0x20)) next++; // a space, or a colour's codes
            if (next == s.size() || (s[next] >= 'A' && s[next] <= 'Z') ||
                std::string("!\"'(&+").find(s[next]) != std::string::npos) {
                ends.push_back(i + 1);
            }
        }
        if (ends.empty() || ends.back() < s.size()) ends.push_back(s.size());
        return ends;
    }
}

void combined_room_books::begin(int game, int id, bool duel) {
    std::lock_guard lock{ mutex };
    play = {};
    play.on = combined_room_pictures_taken() && !combined_room_online();
    play.game = game;
    play.id = id;
    play.duel = duel;
}

void combined_room_books::frame(uint8_t* rdram, int32_t overlay, bool paused) {
    std::lock_guard lock{ mutex };
    if (!taking()) return;
    if (overlay != play.overlay) {
        play.overlay = overlay;
        play.every = EVERY;
        play.frames = 0;
        play.taken.clear();
        render_to_ram(false);
    }
    if (paused) {
        // Its time stands still, or a long pause would be the middle of the play, and its picture the pause window
        // (#1067). A copy under way starts over once it goes on: the pictures on the screen until then have the window.
        play.frames -= std::max(0L, play.frames % play.every - (play.every - 1 - RAM));
        if (to_ram) render_to_ram(false);
        return;
    }
    const int left = play.every - 1 - (int)(play.frames++ % play.every);
    if (left <= RAM && !to_ram) render_to_ram(true);
    if (left != 0) return;
    render_to_ram(false);
    // The picture on the screen: the one queued now isn't it yet (the hook is at osViSwapBuffer's start).
    recomp_context ctx{};
    ctx.f_odd = &ctx.f0.u32h;
    osViGetNextFramebuffer_recomp(rdram, &ctx);
    const uint32_t fb = (uint32_t)ctx.r2 & 0x1FFFFFFF;
    if (fb == 0 || fb + SCREEN_W * SCREEN_H * 2 > 0x800000) return;
    play.taken.push_back(std::make_shared<const Picture>(shrink(rdram, addr(0x80000000 | fb))));
    if (play.taken.size() == MOST) {
        for (size_t i = 0; i < MOST / 2; i++) play.taken[i] = std::move(play.taken[2 * i + 1]);
        play.taken.resize(MOST / 2);
        play.every *= 2;
    }
}

void combined_room_books::explanation_frame() {
    std::lock_guard lock{ mutex };
    if (!taking() || play.overlay < 0) return;
    play.overlay = -1; // the next is from the start again
    play.taken.clear();
    render_to_ram(false);
}

void combined_room_books::end() {
    std::lock_guard lock{ mutex };
    if (!taking()) return;
    play.on = false;
    render_to_ram(false);
    const std::vector<std::shared_ptr<const Picture>> taken = std::move(play.taken);
    // The one nearest the middle, clear of its start and its winners; a Duel's a bit later, as its own rules come first.
    // Not one with much less to see than the others (a flash, a fade).
    std::vector<float> spreads;
    for (const std::shared_ptr<const Picture>& p : taken) spreads.push_back(spread(*p));
    const float most = spreads.empty() ? 0 : *std::max_element(spreads.begin(), spreads.end());
    const float middle = (float)taken.size() * (play.duel ? 0.65f : 0.5f);
    int best = -1;
    for (size_t i = 0; i < taken.size(); i++) {
        if (spreads[i] < 1.5f || spreads[i] < most * 0.6f) continue;
        if (best < 0 || std::abs((float)i + 0.5f - middle) < std::abs((float)best + 0.5f - middle)) best = (int)i;
    }
    if (best < 0) {
        fprintf(stderr, "[combined] MP%d's minigame 0x%02X: no picture for its book, none of %zu shows anything\n",
            play.game, play.id, taken.size());
        return;
    }
    const std::filesystem::path file = path(play.game, play.id);
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    for (const uint16_t c : *taken[(size_t)best]) out.put((char)(c >> 8)).put((char)c);
    out.flush();
    fprintf(stderr, "[combined] MP%d's minigame 0x%02X: a picture for its book, %d of %zu%s\n", play.game, play.id,
        best + 1, taken.size(), out ? "" : ", but its file could not be written");
    kept()[{ play.game, play.id }] = *taken[(size_t)best];
}

// combined_room_picture(game, id, dst): that guest minigame's picture into dst (128x96, RGBA5551, as MP3's previews),
// and 1; 0 with none, in an online match, or with Mini-Game Room Pictures Off. dst 0: whether there is one.
extern "C" void combined_room_picture(uint8_t* rdram, recomp_context* ctx) {
    const gpr dst = ctx->r6;
    std::lock_guard lock{ mutex };
    const bool shown = combined_room_pictures_shown() && !combined_room_online();
    const Picture* p = !shown ? nullptr : &picture((int32_t)ctx->r4, (int32_t)ctx->r5);
    ctx->r2 = p != nullptr && !p->empty() ? 1 : 0;
    if (ctx->r2 == 0 || (uint32_t)dst == 0) return;
    for (size_t i = 0; i < PIXELS; i++) MEM_H(i * 2, dst) = (int16_t)(*p)[i];
}

// combined_room_rules(game, id, beside, text): what that guest minigame's book says under its name, up to four lines of
// MP3's text, each after a new line's code, into text (384 bytes): beside its picture (1), or across the window (0).
extern "C" void combined_room_rules(uint8_t* rdram, recomp_context* ctx) {
    const bool beside = (int32_t)ctx->r6 != 0;
    const gpr text = ctx->r7;
    const std::string words = rules((int32_t)ctx->r4, (int32_t)ctx->r5);
    std::vector<std::string> lines;
    const std::vector<size_t> ends = sentences(words);
    for (size_t i = ends.size(); i > 0; i--) {
        lines = wrap(rdram, words.substr(0, ends[i - 1]), beside ? BESIDE : WHOLE);
        if (lines.size() <= LINES) break;
    }
    if (lines.size() > LINES) lines.resize(LINES);
    std::string out;
    for (const std::string& line : lines) {
        out += '\x0A';
        if (beside) out += std::string(INDENTS, INDENT);
        out += line;
    }
    if (out.size() > 383) out.resize(383);
    for (size_t i = 0; i < out.size(); i++) MEM_B(i, text) = (int8_t)out[i];
    MEM_B(out.size(), text) = 0;
}
