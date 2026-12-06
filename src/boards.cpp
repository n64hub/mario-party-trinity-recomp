// Boards from MP1 and MP2, played in MP3: the program's side (mp3-patches/boards.c is MP3's).
//
// A guest board is rebuilt in MP3: its map, spaces and paths are its own game's data, read from that game's ROM at run
// time, and its events run as MP3 code on MP3's rules. MP3 plays it in the overlay of one of its own boards (the host,
// Chilly Waters), whose setup the patches replace while a guest board is chosen.
//
// MP3 reads the guest's files with its own code: its DMA, its file system's decoder and its background streaming. So
// the guest game's ROM is mapped into MP3's cartridge space, after MP3's own, at GUEST_ROM (MP2's at 0x02000000), and
// a guest file's ROM address is the guest's own plus that.
//
// What MP3 needs of a guest board (its background, its board file, where its stars, Toad, Boos, banks and shop are,
// and its events: how its paths join and fork, and its own ones) is read here from the guest's board overlay, at the
// offsets each board's entry below gives (the same ones Party Planner 64 reads), and handed to the patches by
// combined_board_info.
//
// The guest boards' music and the sound effects their events play are MP2's, merged into MP3's banks at the ROM's load
// (merge_sfx: only the effects guest_sounds lists, for the room MP3's audio heap has; combined_board_sound gives an
// event MP3's number for MP2's effect).
//
//   COMBINED_BOARD   a guest board for every new party, for a test: mp2-western-land (or its number, 1); a party
//                    resumed from a save plays the board it saved (mp3-patches/boards.c's GUEST_SAVE_BYTE)
//   COMBINED_BOARD_START  and a space of it (0x5E), for a test: every player starts the party one space before
//   COMBINED_BOARD_KEY    and with a Skeleton Key
//   COMBINED_BOARD_COINS  and with 40 coins
//   COMBINED_BOARD_HAPPEN and its blue spaces ? ones (the board's happening on each)
//   COMBINED_BOARD_BOMB   and the first player with a Bowser Bomb (Bowser walks from Baby Bowser's space at the round's
//                         end)

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "recomp.h"
#include "librecomp/game.hpp"
#include "mainfs.h"
#include "roms.h"

#if defined(__linux__)
#include <csignal>
#include <execinfo.h>
#include <unistd.h>
#endif

namespace {
    constexpr uint32_t GUEST_ROM = 0x02000000; // MP2's ROM's place in MP3's cartridge space

    // MP2's (US).
    constexpr uint32_t MP2_MAINFS = 0x0041DD30;
    constexpr uint32_t MP2_HVQFS = 0x01164160;
    constexpr uint16_t MP2_BOARD_DIR = 10;

    // What a guest event is to MP3 (mp3-patches/boards.c's GuestEvent's kind).
    enum Kind : int16_t {
        MERGE = 1,  // a path's end joins another: a, the path; b, the space on it
        SPLIT = 2,  // a fork: a, the left path; b, the right
        STAR = 3,
        BOO = 4,
        BANK = 5,
        SHOP = 6,
        OWN = 7,    // the board's own: fn, the guest's routine, its address
        GATE = 8,   // a gate a Skeleton Key opens: a, the path past it shut; b, the path through it
    };

    struct BoardEntry {
        const char* name;
        uint32_t overlay_rom, overlay_vram;
        uint16_t board_file, bg;
        uint32_t table_refs[3][2];  // where the overlay loads each event table's address (lui, addiu)
        uint32_t stars_at, toads_at, star_count;
        uint32_t boos_at, boo_count, banks_at, bank_coins_at, bank_count, shops_at, shop_count;
        // The overlay's routines for the events every board has.
        uint32_t star_fn, boo_fn, bank_fn, shop_fn;
        uint16_t music;             // MP2's sequence (its overlay's HuAudSeqPlay)
        // Its gates (Western Land's two), each its routine, the path it takes shut and the one through it open (MP2's
        // routine's own MBMoveNextMasuSet calls).
        uint32_t gate_fns[2];
        int16_t gate_shut[2], gate_open[2];
    };

    const BoardEntry boards[] = {
        { "mp2-western-land", 0x297AD0, 0x80102800, 64, 2,
          { { 0x33EC, 0x33F4 }, { 0x33F8, 0x3400 }, { 0x3404, 0x340C } },
          0xF184, 0xF194, 7, 0xF268, 2, 0xF388, 0xF26C, 2, 0xF38C, 1,
          0x80108E0C, 0x8010BA48, 0x8010964C, 0x80109B30, 8,
          { 0x80108424, 0x8010871C }, { 0x0E, 0x11 }, { 0x0F, 0x12 } },
    };
    constexpr int board_count = sizeof(boards) / sizeof(boards[0]);

    std::vector<uint8_t> guest_rom;
    bool mapped = false;
    int chosen = 0; // the guest board, 1-based (0: MP3's own)
    bool forced = false; // chosen by COMBINED_BOARD, which board select doesn't change

    // Board select's MP2 set (mp3-patches/board_select.c), in MP2's own order: each board's name here and its MP2
    // message, its name, difficulty and story as MP2's board select shows them (Bowser Land, which MP2's hasn't, its
    // host's welcome).
    // Each one's picture is MP2's board select's, its main file system's dir 9 file `picture`.
    struct Slot {
        const char* name;
        uint16_t message;
        uint16_t picture;
    };
    const Slot slots[6] = {
        { "mp2-western-land", 0xC5, 30 }, { "mp2-pirate-land", 0xC6, 31 }, { "mp2-horror-land", 0xC9, 32 },
        { "mp2-space-land", 0xC7, 33 }, { "mp2-mystery-land", 0xC8, 34 }, { "mp2-bowser-land", 0xDC, 35 },
    };

    // MP2's (US) messages: a table of 1787 offsets in an uncompressed bank, each a size and its text.
    constexpr uint32_t MP2_MESSAGES = 0x1142DD0;

    uint32_t word(uint32_t at) {
        if (at + 4 > guest_rom.size()) return 0;
        return (uint32_t(guest_rom[at]) << 24) | (uint32_t(guest_rom[at + 1]) << 16) | (uint32_t(guest_rom[at + 2]) << 8) |
            guest_rom[at + 3];
    }
    int16_t half(uint32_t at) {
        if (at + 2 > guest_rom.size()) return -1;
        return (int16_t)((guest_rom[at] << 8) | guest_rom[at + 1]);
    }

    // MP2's message id as MP3's window draws it (0x0B to 0x00). The two games' window codes and fonts are one but for a
    // few bytes: MP2's icon code 0x18 and its argument, which MP3 hasn't; two colours MP3 hasn't or has as others; and
    // two glyphs MP3 has others at (MP2's blank 0xE4, and its 0xD4, a c).
    std::string mp2_message(int id) {
        std::string out;
        const uint32_t count = word(MP2_MESSAGES);
        if (id >= 0 && (uint32_t)id < count && count < 0x10000) {
            const uint32_t at = MP2_MESSAGES + word(MP2_MESSAGES + 4 + id * 4);
            const uint32_t size = (uint16_t)half(at);
            for (uint32_t i = 0; i < size && at + 2 + i < guest_rom.size(); i++) {
                uint8_t c = guest_rom[at + 2 + i];
                if (c == 0x00) break;
                switch (c) {
                    case 0x18: i++; continue;
                    case 0x04: c = 0x03; break;
                    case 0x06: c = 0x02; break;
                    case 0xD4: c = 'c'; break;
                    case 0xE4: continue;
                    default: break;
                }
                out.push_back((char)c);
            }
        }
        if (out.empty()) out.push_back(0x0B);
        return out;
    }

    uint32_t be32_of(const std::vector<uint8_t>& d, size_t at) {
        return at + 4 > d.size() ? 0 : (uint32_t)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3];
    }
    uint16_t be16_of(const std::vector<uint8_t>& d, size_t at) {
        return at + 2 > d.size() ? 0 : (uint16_t)(d[at] << 8 | d[at + 1]);
    }

    // MP1's (US) boards on board select, in its own order: DK's Jungle Adventure, Peach's Birthday Cake, Yoshi's Tropical
    // Island, Wario's Battle Canyon, Luigi's Engine Room, Mario's Rainbow Castle, Bowser's Magma Mountain, Eternal Star.
    // Each one's text is MP1's board select's, its message (a table at MP1_MESSAGES as MP2's: u32 count, u32 offsets
    // from it, each a u16 size and its text); its picture is MP1's board select's, a model file (an IFF FORM) in dir 9
    // whose four 64x32 textures (BMP1, 8-bit, each with its palette, PAL1, of RGBA32 colours) are its picture's quarters
    // in their order, left to right and down.
    constexpr uint32_t MP1_MAINFS = 0x31C7E0;
    constexpr uint32_t MP1_MESSAGES = 0xFCB860;
    constexpr int MP1_BOARDS = 8;
    constexpr uint16_t mp1_messages[MP1_BOARDS] = { 652, 653, 654, 655, 656, 657, 658, 660 };
    constexpr uint16_t mp1_pictures[MP1_BOARDS] = { 17, 20, 18, 19, 21, 22, 23, 24 };

    // MP3's look for a board's name in board select: green, set off (0x0F to 0x16), then back to the window's colour
    // (0x19); and for its difficulty, red, set off. Its stars are ';' (and '{' a colon), in MP2's font as in MP3's.
    const char NAME_START[] = "\x05\x0F";
    const char DIFFICULTY_START[] = "\x03\x0F";
    const char LOOK_END[] = "\x16\x19";

    // MP1's board text as MP3's board select shows its own: the name, its difficulty's stars beside it, and the blurb. MP1's own is the name (0x05 to 0x02, its colour's end), the blurb, and a fourth line, "Map
    // Difficulty" and its stars ('*', in 0x06's colour), which MP3's three-line window would leave on a page it doesn't
    // turn to. Their font and codes are otherwise one (0x10 a space in both).
    std::string mp1_text(const std::vector<uint8_t>& rom, int id) {
        std::string raw;
        const uint32_t count = be32_of(rom, MP1_MESSAGES);
        if (id >= 0 && (uint32_t)id < count && count < 0x10000) {
            const uint32_t at = MP1_MESSAGES + be32_of(rom, MP1_MESSAGES + 4 + id * 4);
            const uint32_t size = be16_of(rom, at);
            for (uint32_t i = 0; i < size && at + 2 + i < rom.size() && rom[at + 2 + i] != 0x00; i++) {
                raw.push_back((char)rom[at + 2 + i]);
            }
        }
        const size_t name = raw.find('\x05'), name_end = raw.find('\x02');
        const size_t blurb = raw.find('\x0A'), difficulty = raw.find('\x06');
        if (name == std::string::npos || name_end == std::string::npos || blurb == std::string::npos || blurb < name_end) {
            return raw.empty() ? std::string(1, '\x0B') : raw;
        }
        std::string out = "\x0B";
        out += NAME_START + raw.substr(name + 1, name_end - name - 1) + LOOK_END;
        if (difficulty != std::string::npos) {
            const size_t stars = std::count(raw.begin() + difficulty, raw.end(), '*');
            out += std::string("\x10\x10") + DIFFICULTY_START + std::string(stars, ';') + LOOK_END;
        }
        // The blurb, to the line that holds the difficulty.
        size_t blurb_end = difficulty != std::string::npos ? raw.rfind('\x0A', difficulty) : raw.size();
        if (blurb_end == std::string::npos || blurb_end < blurb) blurb_end = raw.size();
        out += raw.substr(blurb, blurb_end - blurb);
        return out;
    }

    std::vector<uint8_t> mp1_picture(const std::vector<uint8_t>& rom, int file) {
        const std::vector<uint8_t> form = mainfs::file(rom, MP1_MAINFS, 9, file);
        if (form.size() < 12 || std::memcmp(form.data(), "FORM", 4) != 0) return {};
        std::vector<std::pair<size_t, uint32_t>> bmps; // each texture's data and size
        std::map<uint16_t, size_t> palettes;           // each palette's data by its number
        for (size_t at = 12; at + 8 <= form.size();) {
            const uint32_t n = be32_of(form, at + 4);
            if (at + 8 + n > form.size()) break;
            if (std::memcmp(&form[at], "BMP1", 4) == 0) bmps.push_back({ at + 8, n });
            if (std::memcmp(&form[at], "PAL1", 4) == 0) palettes[be16_of(form, at + 8)] = at + 8;
            at += 8 + n + (n & 1);
        }
        constexpr int TW = 64, TH = 32, W = 2 * TW, H = 2 * TH;
        if (bmps.size() != 4) return {};
        std::vector<uint8_t> rgba((size_t)W * H * 4);
        for (int t = 0; t < 4; t++) {
            // A texture: u16 its number, u8 its format (1: 8-bit), ..., u16 width at +5, height at +7, palette at +9,
            // its pixels at +17.
            const size_t b = bmps[t].first;
            const auto pal = palettes.find(be16_of(form, b + 9));
            if (form[b + 2] != 1 || be16_of(form, b + 5) != TW || be16_of(form, b + 7) != TH || pal == palettes.end() ||
                bmps[t].second < 17 + TW * TH) {
                return {};
            }
            const size_t colours = pal->second + 4;
            const int x0 = (t % 2) * TW, y0 = (t / 2) * TH;
            for (int y = 0; y < TH; y++) {
                for (int x = 0; x < TW; x++) {
                    const size_t c = colours + 4 * form[b + 17 + y * TW + x];
                    if (c + 4 > form.size()) return {};
                    std::copy(form.begin() + c, form.begin() + c + 4, rgba.begin() + ((size_t)(y0 + y) * W + x0 + x) * 4);
                }
            }
        }
        return mainfs::sprite_file(W, H, rgba);
    }

    // MP1's boards' texts and pictures, read from its ROM at their first use (where its boot reads it), the ROM let go.
    struct Mp1Boards {
        bool read = false;
        std::string text[MP1_BOARDS];
        std::vector<uint8_t> picture[MP1_BOARDS];
    };
    const Mp1Boards& mp1_boards() {
        static Mp1Boards mp1;
        static bool tried = false;
        if (!tried) {
            tried = true;
            std::string error;
            const std::vector<uint8_t> rom = combined_roms::read_guest(combined_roms::MP1, &error);
            if (rom.empty()) {
                fprintf(stderr, "[combined] boards: MP1's ROM: %s; no MP1 boards on board select\n", error.c_str());
                return mp1;
            }
            mp1.read = true;
            for (int i = 0; i < MP1_BOARDS; i++) {
                mp1.text[i] = mp1_text(rom, mp1_messages[i]);
                mp1.picture[i] = mp1_picture(rom, mp1_pictures[i]);
                if (mp1.picture[i].empty()) {
                    fprintf(stderr, "[combined] boards: MP1's board picture %d could not be read\n", mp1_pictures[i]);
                }
            }
        }
        return mp1;
    }

    struct Event {
        int16_t space, kind, act, exec, a, b;
        uint32_t fn;
    };

    // A path's end joining another (MP2's, 9 words): li a0,-1; li a1,path; jal (next space); li a2,index | move a2,zero.
    bool is_merge(uint32_t at, int16_t& path, int16_t& index) {
        const uint32_t a1 = word(at + 0x0C), a2 = word(at + 0x14);
        if (word(at) != 0x27BDFFE8 || word(at + 0x04) != 0xAFBF0010 || word(at + 0x08) != 0x2404FFFF ||
            (word(at + 0x10) >> 26) != 3 || word(at + 0x18) != 0x8FBF0010 || word(at + 0x1C) != 0x03E00008 ||
            word(at + 0x20) != 0x27BD0018) {
            return false;
        }
        if ((a1 >> 16) == 0x2405) path = (int16_t)(a1 & 0xFFFF);
        else if (a1 == 0x00002821) path = 0;
        else return false;
        if ((a2 >> 16) == 0x2406) index = (int16_t)(a2 & 0xFFFF);
        else if (a2 == 0x00003021) index = 0;
        else return false;
        return true;
    }

    // A fork (MP2's): the player's choice of two paths, li a1,left at +0xE8, li a1,right at +0xEC, before the jal.
    bool is_split(uint32_t at, int16_t& left, int16_t& right) {
        const uint32_t l = word(at + 0xE8), r = word(at + 0xEC);
        if (word(at) != 0x27BDFFD8 || word(at + 0x14) != 0x2404FFFF || word(at + 0x18) != 0x2405FFFF ||
            (l >> 16) != 0x2405 || (r >> 16) != 0x2405 || (word(at + 0xF0) >> 26) != 3) {
            return false;
        }
        left = (int16_t)(l & 0xFFFF);
        right = (int16_t)(r & 0xFFFF);
        return true;
    }

    std::vector<Event> read_events(const BoardEntry& b) {
        std::vector<Event> events;
        auto rom_of = [&](uint32_t vram) { return b.overlay_rom + (vram - b.overlay_vram); };
        for (const auto& ref : b.table_refs) {
            const uint32_t hi = word(b.overlay_rom + ref[0]) & 0xFFFF;
            const int32_t lo = (int16_t)(word(b.overlay_rom + ref[1]) & 0xFFFF);
            const uint32_t table = (hi << 16) + lo;
            for (uint32_t at = rom_of(table); events.size() < 96; at += 8) {
                const int16_t space = half(at);
                const uint32_t list = word(at + 4);
                if (list == 0) break;
                for (uint32_t e = rom_of(list); word(e + 4) != 0 && events.size() < 96; e += 8) {
                    Event ev{ space, OWN, half(e), half(e + 2), 0, 0, word(e + 4) };
                    if (ev.fn == b.star_fn) ev.kind = STAR;
                    else if (ev.fn == b.boo_fn) ev.kind = BOO;
                    else if (ev.fn == b.bank_fn) ev.kind = BANK;
                    else if (ev.fn == b.shop_fn) ev.kind = SHOP;
                    else if (ev.fn == b.gate_fns[0] || ev.fn == b.gate_fns[1]) {
                        const int g = ev.fn == b.gate_fns[0] ? 0 : 1;
                        ev.kind = GATE;
                        ev.a = b.gate_shut[g];
                        ev.b = b.gate_open[g];
                    }
                    else if (is_merge(rom_of(ev.fn), ev.a, ev.b)) ev.kind = MERGE;
                    else if (is_split(rom_of(ev.fn), ev.a, ev.b)) ev.kind = SPLIT;
                    events.push_back(ev);
                }
            }
        }
        return events;
    }

    bool tracing = false;

#if defined(__linux__)
    // A crash's backtrace (COMBINED_BOARD_TRACE), with where the program is loaded, for addr2line or nm.
    void crashed(int sig, siginfo_t* info, void*) {
        char line[160];
        int n = snprintf(line, sizeof(line), "[combined] board trace: signal %d at %p\n", sig, info->si_addr);
        (void)!write(2, line, n);
        void* frames[48];
        backtrace_symbols_fd(frames, backtrace(frames, 48), 2);
        FILE* maps = fopen("/proc/self/maps", "r");
        if (maps != nullptr) {
            char map[512];
            for (int i = 0; i < 4 && fgets(map, sizeof(map), maps) != nullptr; i++) fputs(map, stderr);
            fclose(maps);
        }
        raise(sig);
    }
#endif

    std::vector<uint8_t> read_file(const char* path) {
        std::ifstream file(path, std::ios::binary);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    // The music. MP3's sequence player reads its songs from one music bank (MBF0, at MP3_MBF0): a table of songs, each
    // its MIDI and which of the bank file's instrument banks it plays with, then the bank file (B1, libaudio's
    // ALBankFile, offsets from its start) and the wave table its samples are in (in ROM, read as they play). Its table and
    // bank file are read once, at MP3's boot. So the guest boards' songs are made MP3's own here, before that: MP3's bank
    // is remade in its place with each guest board's song added after MP3's (guest_songs), and a bank file of MP3's
    // instrument banks and the ones those songs play with. A guest song's MIDI and samples stay in the guest's ROM, at
    // offsets from MP3's bank and wave table; what no longer fits in place (the bank file, and the MIDIs the longer
    // table covers) goes past the end of the cartridge space.
    constexpr uint32_t MP3_MBF0 = 0x01881C40, MP2_MBF0 = 0x01750450;
    constexpr gpr MP3_MUSIC_STATE = (gpr)(int32_t)0x800A97B8; // the sequence player's state, once MP3 has read its bank
    int16_t guest_songs[16]; // MP3's song of each board's (boards[]), -1 without

    uint32_t get32(const std::vector<uint8_t>& v, uint32_t at) {
        return (uint32_t(v[at]) << 24) | (uint32_t(v[at + 1]) << 16) | (uint32_t(v[at + 2]) << 8) | v[at + 3];
    }
    void put32(std::vector<uint8_t>& v, uint32_t at, uint32_t value) {
        v[at] = value >> 24; v[at + 1] = value >> 16; v[at + 2] = value >> 8; v[at + 3] = value;
    }

    // Instrument banks copied out of a bank file (from, in rom) into a new one (out), each object once, 16-aligned,
    // its offsets the new file's, and its samples' (offsets in a wave table) moved by wave_delta.
    struct BankCopy {
        const std::vector<uint8_t>& rom;
        uint32_t from;
        uint32_t wave_delta;
        std::vector<uint8_t>& out;
        std::map<uint32_t, uint32_t> done;

        uint32_t r32(uint32_t off) const { return get32(rom, from + off); }
        uint32_t copy(uint32_t off, uint32_t size) {
            const auto it = done.find(off);
            if (it != done.end()) return it->second;
            const uint32_t at = (out.size() + 15) & ~15u;
            out.resize(at + size, 0);
            std::memcpy(out.data() + at, rom.data() + from + off, size);
            done[off] = at;
            return at;
        }
        uint32_t wave(uint32_t off) {
            if (done.count(off)) return done[off];
            const uint32_t at = copy(off, 20);
            put32(out, at, r32(off) + wave_delta);
            const uint8_t type = rom[from + off + 8];
            const uint32_t loop = r32(off + 12);
            if (type == 0) { // ADPCM: its loop and its codebook
                if (loop) put32(out, at + 12, copy(loop, 44));
                if (const uint32_t book = r32(off + 16)) put32(out, at + 16, copy(book, 8 + r32(book) * r32(book + 4) * 16));
            } else if (loop) { // raw
                put32(out, at + 12, copy(loop, 12));
            }
            return at;
        }
        uint32_t sound(uint32_t off) {
            if (done.count(off)) return done[off];
            const uint32_t at = copy(off, 16);
            if (const uint32_t env = r32(off)) put32(out, at, copy(env, 16));
            if (const uint32_t keymap = r32(off + 4)) put32(out, at + 4, copy(keymap, 8));
            if (const uint32_t w = r32(off + 8)) put32(out, at + 8, wave(w));
            return at;
        }
        uint32_t instrument(uint32_t off) {
            if (done.count(off)) return done[off];
            const uint32_t n = (uint16_t)(r32(off + 12) & 0xFFFF);
            const uint32_t at = copy(off, 16 + 4 * n);
            for (uint32_t i = 0; i < n; i++) {
                if (const uint32_t s = r32(off + 16 + 4 * i)) put32(out, at + 16 + 4 * i, sound(s));
            }
            return at;
        }
        uint32_t bank(uint32_t off) {
            const uint32_t n = r32(off) >> 16;
            const uint32_t at = copy(off, 12 + 4 * n);
            if (const uint32_t percussion = r32(off + 8)) put32(out, at + 8, instrument(percussion));
            for (uint32_t i = 0; i < n; i++) {
                if (const uint32_t inst = r32(off + 12 + 4 * i)) put32(out, at + 12 + 4 * i, instrument(inst));
            }
            return at;
        }
    };

    void merge_music(std::vector<uint8_t>& rom) {
        for (auto& song : guest_songs) song = -1;
        const uint32_t host = MP3_MBF0, guest = GUEST_ROM + MP2_MBF0;
        if (get32(rom, host) != 0x4D424630 || get32(rom, guest) != 0x4D424630) { // "MBF0"
            fprintf(stderr, "[combined] boards: no music bank where MP3's or MP2's should be, MP3's songs alone\n");
            return;
        }
        const uint32_t host_count = get32(rom, host + 4), guest_count = get32(rom, guest + 4);
        auto entry = [&](uint32_t bank, uint32_t i) { return bank + 0x40 + 16 * i; };
        for (uint32_t i = 0; i < host_count; i++) if (rom[entry(host, i) + 3] != 0) return; // one bank file each, as both have
        for (uint32_t i = 0; i < guest_count; i++) if (rom[entry(guest, i) + 3] != 0) return;
        const uint32_t host_files = entry(host, host_count), guest_files = entry(guest, guest_count);
        const uint32_t host_b1 = host + get32(rom, host_files), host_tbl = host + get32(rom, host_files + 8);
        const uint32_t host_b1_size = get32(rom, host_files + 4), host_tbl_size = get32(rom, host_files + 12);
        const uint32_t guest_b1 = guest + get32(rom, guest_files), guest_tbl = guest + get32(rom, guest_files + 8);

        // The songs added, each board's once, and the guest's instrument banks they play with.
        std::vector<uint32_t> songs, banks;
        for (int i = 0; i < board_count; i++) {
            const uint32_t song = boards[i].music;
            if (song >= guest_count) continue;
            auto at = std::find(songs.begin(), songs.end(), song);
            if (at == songs.end()) at = songs.insert(songs.end(), song);
            guest_songs[i] = (int16_t)(host_count + (at - songs.begin()));
            const uint32_t bank = rom[entry(guest, song) + 2];
            if (std::find(banks.begin(), banks.end(), bank) == banks.end()) banks.push_back(bank);
        }
        if (songs.empty()) return;

        // The new bank file: MP3's banks, then the guest's, past the end of the cartridge space.
        const uint32_t host_banks = get32(rom, host_b1) & 0xFFFF;
        std::vector<uint8_t> b1(4 + 4 * (host_banks + banks.size()), 0);
        put32(b1, 0, 0x42310000 | (uint32_t)(host_banks + banks.size()));
        BankCopy host_copy{ rom, host_b1, 0, b1, {} };
        for (uint32_t i = 0; i < host_banks; i++) put32(b1, 4 + 4 * i, host_copy.bank(get32(rom, host_b1 + 4 + 4 * i)));
        BankCopy guest_copy{ rom, guest_b1, guest_tbl - host_tbl, b1, {} };
        for (size_t i = 0; i < banks.size(); i++) {
            put32(b1, 4 + 4 * (host_banks + i), guest_copy.bank(get32(rom, guest_b1 + 4 + 4 * banks[i])));
        }

        // The table, longer by the songs added: MP3's MIDIs it would cover go past the end too.
        const uint32_t count = host_count + songs.size();
        const uint32_t old_end = host_files + 16, new_end = entry(host, count) + 16;
        uint32_t past = (rom.size() + 15) & ~15u;
        std::vector<uint8_t> table(new_end - host, 0);
        std::memcpy(table.data(), rom.data() + host, 0x40 + 16 * host_count);
        put32(table, 4, count);
        std::vector<std::pair<uint32_t, std::vector<uint8_t>>> moved;
        std::map<uint32_t, uint32_t> moved_to; // a MIDI several songs share (MP3's silent one: 47) moved once
        for (uint32_t i = 0; i < host_count; i++) {
            const uint32_t at = 0x40 + 16 * i, midi = get32(table, at + 8), size = get32(table, at + 12);
            if (midi == 0 || host + midi >= new_end || host + midi + size <= old_end) continue;
            if (!moved_to.count(midi)) {
                moved_to[midi] = past;
                moved.emplace_back(past, std::vector<uint8_t>(rom.begin() + host + midi, rom.begin() + host + midi + size));
                past = (past + size + 15) & ~15u;
            }
            put32(table, at + 8, moved_to[midi] - host);
        }
        for (size_t i = 0; i < songs.size(); i++) {
            const uint32_t at = 0x40 + 16 * (host_count + i);
            std::memcpy(table.data() + at, rom.data() + entry(guest, songs[i]), 16);
            table[at + 2] = (uint8_t)(host_banks + (std::find(banks.begin(), banks.end(), rom[entry(guest, songs[i]) + 2]) - banks.begin()));
            put32(table, at + 8, guest + get32(rom, entry(guest, songs[i]) + 8) - host);
        }
        const uint32_t b1_at = past;
        put32(table, new_end - host - 16, b1_at - host);
        put32(table, new_end - host - 12, b1.size());
        put32(table, new_end - host - 8, host_tbl - host);
        put32(table, new_end - host - 4, host_tbl_size);
        if (host_tbl < new_end || host_b1 < new_end) {
            fprintf(stderr, "[combined] boards: MP3's music bank isn't laid out as expected, MP3's songs alone\n");
            for (auto& song : guest_songs) song = -1;
            return;
        }

        rom.resize(b1_at + b1.size(), 0);
        for (const auto& [at, midi] : moved) std::memcpy(rom.data() + at, midi.data(), midi.size());
        std::memcpy(rom.data() + b1_at, b1.data(), b1.size());
        std::memcpy(rom.data() + host, table.data(), table.size());
        fprintf(stderr, "[combined] boards: MP3's music with %zu of MP2's songs (%zu instrument banks, %zu MIDIs moved): "
            "a bank file of %zu bytes (MP3's %u)\n", songs.size(), banks.size(), moved.size(), b1.size(), host_b1_size);
    }

    // The sound effects. MP3's driver plays an effect from one bank (SBF0, at MP3_SBF0), which both games' is laid out
    // as: "SBF0", the effect count, and at 0x40 where its sections are (offsets from the bank's start). Its sounds
    // section starts with a 16-byte entry per sound (its envelope's and wave's offsets in the section, at 0 and 8),
    // then their records (libaudio's ALEnvelope, ALWaveTable, ALADPCMloop and ALADPCMBook); a wave's samples are at its
    // offset in the bank's wave section, in ROM, read as they play. Its effects section starts with an offset per
    // effect, then their records (a count of layers at 0 and, from 8, each layer's 8 bytes: a word and its script's
    // offset at 4) and scripts, bytecode whose 0x92 and 0x93 name a sound and 0x83 and 0x84 jump and call (relative
    // to the instruction). Both sections are read into MP3's audio heap when it boots, after this, and the heap has
    // little room left then (0x2BD0 bytes of 0x80000), far from enough for all of MP2's. So the MP2 effects the guest
    // boards' events play (guest_sounds) are made MP3's here: both sections are remade past the end of the cartridge
    // space with them after MP3's, each with only the script it runs and the sounds those name, its waves read from
    // MP2's wave section. An event plays guest_sounds[i] as MP3's effect sfx_base + i (combined_board_sound).
    constexpr uint32_t MP3_SBF0 = 0x01A56870, MP2_SBF0 = 0x0190A090;
    constexpr uint32_t SFX_ROOM = 0x2000; // what the sections may grow by: the heap's room, less a margin
    constexpr uint16_t guest_sounds[] = {
        0x0C, 0x0D, // Western Land: the direction block's forward and back
    };
    constexpr int guest_sound_count = sizeof(guest_sounds) / sizeof(guest_sounds[0]);
    int sfx_base = -1; // MP3's effect of guest_sounds[0], -1 without

    // The length of a script instruction's operands, by its opcode (the byte with its top bit set; without it, a
    // MIDI-style delay follows the byte first), -1 for none known. Read from the driver's jump table at 0x800A67E0.
    int sfx_operands(uint8_t op) {
        switch (op) {
        case 0x80: case 0x81: case 0x91: case 0xA5: case 0xC1: case 0xC3: case 0xC5: return 0;
        case 0x94: case 0x95: case 0x96: case 0x97: case 0x9B: case 0xB0: case 0xB1: case 0xD0: case 0xD8: case 0xD9:
        case 0xDA: return 1;
        case 0x90: case 0x92: case 0x93: case 0x99: case 0x9A: case 0xA1: case 0xA4: case 0xB5: return 2;
        case 0x82: case 0xA3: case 0xC0: case 0xC2: case 0xD1: case 0xD2: return 3;
        case 0x83: case 0x84: case 0xA0: case 0xB2: case 0xB3: case 0xB4: return 4;
        case 0xA2: case 0xC4: return 5;
        default: return -1;
        }
    }

    void merge_sfx(std::vector<uint8_t>& rom) {
        sfx_base = -1;
        const uint32_t host = MP3_SBF0, guest = GUEST_ROM + MP2_SBF0;
        if (get32(rom, host) != 0x53424630 || get32(rom, guest) != 0x53424630) { // "SBF0"
            fprintf(stderr, "[combined] boards: no sound bank where MP3's or MP2's should be, MP3's sound effects alone\n");
            return;
        }
        struct Bank {
            uint32_t sounds, sound_at, sound_size, wave_at, effects, fx_at, fx_size;
        };
        auto read = [&](uint32_t at) {
            auto d = [&](int i) { return get32(rom, at + 0x40 + 4 * i); };
            return Bank{ d(1), at + d(2), d(3), at + d(5), d(7), at + d(8), d(9) };
        };
        const Bank h = read(host), g = read(guest);

        // The instructions the guest's effects run (by their offset in its effects section, with their length), and
        // the sounds those name, each its new number.
        std::map<uint32_t, uint32_t> code, code_to, sounds;
        std::vector<uint32_t> records;
        for (const uint16_t x : guest_sounds) {
            const uint32_t at = x < g.effects ? get32(rom, g.fx_at + 4 * x) : 0;
            if (at == 0 || at >= g.fx_size) {
                fprintf(stderr, "[combined] boards: MP2 has no sound effect 0x%X, MP3's sound effects alone\n", x);
                return;
            }
            if (std::find(records.begin(), records.end(), at) == records.end()) records.push_back(at);
            std::vector<uint32_t> todo;
            for (uint32_t layer = 0; layer < rom[g.fx_at + at]; layer++) todo.push_back(get32(rom, g.fx_at + at + 12 + 8 * layer));
            while (!todo.empty()) {
                uint32_t p = todo.back();
                todo.pop_back();
                while (!code.count(p)) {
                    if (p >= g.fx_size) {
                        fprintf(stderr, "[combined] boards: MP2's sound effect 0x%X runs off its section, MP3's sound effects alone\n", x);
                        return;
                    }
                    const uint32_t from = g.fx_at + p;
                    uint32_t q = p + 1;
                    if (!(rom[from] & 0x80)) {
                        while (q < g.fx_size && (rom[g.fx_at + q] & 0x80)) q++;
                        q++;
                    }
                    const uint8_t op = rom[from] | 0x80;
                    const int n = sfx_operands(op);
                    if (n < 0 || q + n > g.fx_size) {
                        fprintf(stderr, "[combined] boards: MP2's sound effect 0x%X has an instruction 0x%02X not known, MP3's sound effects alone\n", x, rom[from]);
                        return;
                    }
                    code[p] = q + n - p;
                    if (op == 0x92 || op == 0x93) sounds.emplace(((rom[g.fx_at + q] << 8) | rom[g.fx_at + q + 1]) & 0x7FFF, 0);
                    if (op == 0x83 || op == 0x84) todo.push_back(p + get32(rom, g.fx_at + q));
                    if (op == 0x80 || op == 0x83) break;
                    p = q + n;
                }
            }
        }
        for (const auto& [sound, to] : sounds) {
            if (sound >= g.sounds) {
                fprintf(stderr, "[combined] boards: MP2's sound effects name a sound 0x%X it hasn't, MP3's sound effects alone\n", sound);
                return;
            }
        }

        // The sounds: MP3's entries and the guest's after them, then MP3's records where they were from its entries'
        // end, then the guest's, each record once, its waves read from the guest's wave section.
        const uint32_t total_sounds = h.sounds + sounds.size();
        const uint32_t h_records = 16 * h.sounds, h_to = (16 * total_sounds + 15) & ~15u, h_moved = h_to - h_records;
        std::vector<uint8_t> snd(h_to + h.sound_size - h_records, 0);
        std::memcpy(snd.data(), rom.data() + h.sound_at, h_records);
        std::memcpy(snd.data() + h_to, rom.data() + h.sound_at + h_records, h.sound_size - h_records);
        std::vector<bool> host_waves(snd.size(), false);
        for (uint32_t i = 0; i < h.sounds; i++) {
            const uint32_t env = get32(snd, 16 * i), wave = get32(snd, 16 * i + 8);
            if (env) put32(snd, 16 * i, env + h_moved);
            if (!wave) continue;
            put32(snd, 16 * i + 8, wave + h_moved);
            const uint32_t at = wave + h_moved;
            if (host_waves[at]) continue;
            host_waves[at] = true;
            if (const uint32_t loop = get32(snd, at + 12)) put32(snd, at + 12, loop + h_moved);
            if (snd[at + 8] == 0) { // ADPCM: its codebook
                if (const uint32_t book = get32(snd, at + 16)) put32(snd, at + 16, book + h_moved);
            }
        }
        std::map<uint32_t, uint32_t> copied;
        auto copy = [&](uint32_t off, uint32_t size) {
            if (copied.count(off)) return copied[off];
            const uint32_t at = (snd.size() + 15) & ~15u;
            snd.resize(at + size, 0);
            std::memcpy(snd.data() + at, rom.data() + g.sound_at + off, size);
            return copied[off] = at;
        };
        auto g32 = [&](uint32_t off) { return get32(rom, g.sound_at + off); };
        uint32_t next = h.sounds;
        for (auto& [sound, to] : sounds) {
            to = next++;
            const uint32_t entry = 16 * to, from = 16 * sound;
            std::memcpy(snd.data() + entry, rom.data() + g.sound_at + from, 16);
            if (const uint32_t env = g32(from)) put32(snd, entry, copy(env, 16));
            const uint32_t wave = g32(from + 8);
            if (!wave) continue;
            const bool again = copied.count(wave) != 0;
            const uint32_t at = copy(wave, 20);
            put32(snd, entry + 8, at);
            if (again) continue;
            put32(snd, at, g32(wave) + (g.wave_at - h.wave_at));
            if (const uint32_t loop = g32(wave + 12)) put32(snd, at + 12, copy(loop, rom[g.sound_at + wave + 8] == 0 ? 44 : 12));
            if (rom[g.sound_at + wave + 8] == 0) {
                if (const uint32_t book = g32(wave + 16)) put32(snd, at + 16, copy(book, 8 + g32(book) * g32(book + 4) * 16));
            }
        }

        // The effects: MP3's offsets and the guest's after them, MP3's records and scripts where they were from its
        // offsets' end, then the guest's records and the instructions they run, in their order, their sounds and
        // jumps made the new ones.
        const uint32_t total_effects = h.effects + guest_sound_count;
        const uint32_t h_table = 4 * h.effects, fh_to = (4 * total_effects + 15) & ~15u, f_moved = fh_to - h_table;
        std::vector<uint8_t> fx(fh_to + h.fx_size - h_table, 0);
        std::memcpy(fx.data() + fh_to, rom.data() + h.fx_at + h_table, h.fx_size - h_table);
        std::vector<bool> host_records(fx.size(), false);
        for (uint32_t i = 0; i < h.effects; i++) {
            const uint32_t off = get32(rom, h.fx_at + 4 * i);
            if (!off) continue;
            const uint32_t at = off + f_moved;
            put32(fx, 4 * i, at);
            if (host_records[at]) continue;
            host_records[at] = true;
            for (uint32_t layer = 0; layer < fx[at]; layer++) put32(fx, at + 12 + 8 * layer, get32(fx, at + 12 + 8 * layer) + f_moved);
        }
        std::map<uint32_t, uint32_t> record_to;
        for (const uint32_t at : records) {
            const uint32_t size = 8 + 8 * rom[g.fx_at + at], to = (fx.size() + 15) & ~15u;
            fx.resize(to + size, 0);
            std::memcpy(fx.data() + to, rom.data() + g.fx_at + at, size);
            record_to[at] = to;
        }
        for (const auto& [p, size] : code) {
            code_to[p] = fx.size();
            fx.insert(fx.end(), rom.begin() + g.fx_at + p, rom.begin() + g.fx_at + p + size);
        }
        for (const auto& [p, size] : code) {
            const uint32_t at = code_to[p];
            uint32_t q = at + 1;
            if (!(fx[at] & 0x80)) {
                while (fx[q] & 0x80) q++;
                q++;
            }
            const uint8_t op = fx[at] | 0x80;
            if (op == 0x92 || op == 0x93) {
                const uint16_t sound = (fx[q] << 8) | fx[q + 1];
                const uint16_t now = (sound & 0x8000) | sounds[sound & 0x7FFF];
                fx[q] = now >> 8;
                fx[q + 1] = now & 0xFF;
            }
            if (op == 0x83 || op == 0x84) put32(fx, q, code_to[p + get32(rom, g.fx_at + p + (q - at))] - at);
        }
        for (const auto& [at, to] : record_to) {
            for (uint32_t layer = 0; layer < fx[to]; layer++) put32(fx, to + 12 + 8 * layer, code_to[get32(fx, to + 12 + 8 * layer)]);
        }
        for (int i = 0; i < guest_sound_count; i++) put32(fx, 4 * (h.effects + i), record_to[get32(rom, g.fx_at + 4 * guest_sounds[i])]);

        const uint32_t grown = (snd.size() - h.sound_size) + (fx.size() - h.fx_size);
        if (grown > SFX_ROOM) {
            fprintf(stderr, "[combined] boards: MP2's sound effects would take 0x%X bytes of MP3's audio heap, more than "
                "its 0x%X, MP3's sound effects alone\n", grown, SFX_ROOM);
            return;
        }

        // Both past the end of the cartridge space, and MP3's bank told where they are and how many.
        const uint32_t snd_at = (rom.size() + 15) & ~15u, fx_at = (snd_at + snd.size() + 15) & ~15u;
        rom.resize(fx_at + fx.size(), 0);
        std::memcpy(rom.data() + snd_at, snd.data(), snd.size());
        std::memcpy(rom.data() + fx_at, fx.data(), fx.size());
        put32(rom, host + 4, total_effects);
        put32(rom, host + 0x40 + 4 * 1, total_sounds);
        put32(rom, host + 0x40 + 4 * 2, snd_at - host);
        put32(rom, host + 0x40 + 4 * 3, snd.size());
        put32(rom, host + 0x40 + 4 * 7, total_effects);
        put32(rom, host + 0x40 + 4 * 8, fx_at - host);
        put32(rom, host + 0x40 + 4 * 9, fx.size());
        sfx_base = (int)h.effects;
        fprintf(stderr, "[combined] boards: MP3's sound effects with %d of MP2's from 0x%X (%zu sounds, %zu instructions): "
            "0x%X bytes more of its audio heap\n", guest_sound_count, h.effects, sounds.size(), code.size(), grown);
    }
}

// Maps MP2's ROM into MP3's cartridge space (on MP3's game thread, with MP3's slot in place, before any board).
void combined_boards_map_roms() {
    if (mapped) return;
    mapped = true;
    const char* path = std::getenv("COMBINED_MP2_ROM");
    guest_rom = read_file(path != nullptr ? path : "marioparty2.us.z64");
    if (guest_rom.size() < 0x1000 || guest_rom[0] != 0x80 || guest_rom[1] != 0x37) {
        fprintf(stderr, "[combined] boards: MP2's ROM not found, MP3's boards alone\n");
        guest_rom.clear();
        return;
    }
    const auto own = recomp::get_rom();
    if (own.size() > GUEST_ROM) {
        fprintf(stderr, "[combined] boards: MP3's ROM is larger than 0x%08X, MP3's boards alone\n", GUEST_ROM);
        guest_rom.clear();
        return;
    }
    std::vector<uint8_t> rom(GUEST_ROM + guest_rom.size(), 0);
    std::memcpy(rom.data(), own.data(), own.size());
    std::memcpy(rom.data() + GUEST_ROM, guest_rom.data(), guest_rom.size());
    merge_music(rom);
    merge_sfx(rom);
    recomp::set_rom_contents(std::move(rom));

    if (const char* board = std::getenv("COMBINED_BOARD")) {
        for (int i = 0; i < board_count; i++) {
            if (std::strcmp(board, boards[i].name) == 0 || std::atoi(board) == i + 1) chosen = i + 1;
        }
        forced = chosen != 0;
    }
    fprintf(stderr, "[combined] boards: MP2's ROM mapped at 0x%08X; the guest board: %s\n", GUEST_ROM,
        chosen ? boards[chosen - 1].name : "none");
    tracing = std::getenv("COMBINED_BOARD_TRACE") != nullptr;
#if defined(__linux__)
    if (tracing) {
        struct sigaction sa{};
        sa.sa_sigaction = crashed;
        sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
        sigaction(SIGSEGV, &sa, nullptr);
        sigaction(SIGBUS, &sa, nullptr);
    }
#endif
}

// combined_board_trace(what, a, b, c): one line of the guest board's events on stderr, with COMBINED_BOARD_TRACE.
extern "C" void combined_board_trace(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    if (tracing) {
        fprintf(stderr, "[combined] board trace %d: %d %d %d\n", (int)(int32_t)ctx->r4, (int)(int32_t)ctx->r5,
            (int)(int32_t)ctx->r6, (int)(int32_t)ctx->r7);
        fflush(stderr);
    }
}

// combined_board_guest(): the guest board this party plays (1-based), 0 for MP3's own.
extern "C" void combined_board_guest(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = guest_rom.empty() ? 0 : chosen;
}

// combined_board_slot(game, slot, char text[256]): board select's board of a guest game (2 MP2, 1 MP1) in a slot (MP2's
// 0 to 5, MP1's 0 to 7, each game's own order), its text in text and its guest number (0: not made yet); -1, without
// that game's ROM or past its boards, for none.
extern "C" void combined_board_slot(uint8_t* rdram, recomp_context* ctx) {
    const int game = (int)(int32_t)ctx->r4;
    const int slot = (int)(int32_t)ctx->r5;
    const gpr text = ctx->r6;
    std::string s;
    int guest = 0;
    if (game == 2) {
        if (guest_rom.empty() || slot < 0 || slot >= 6) {
            ctx->r2 = (gpr)(int64_t)-1;
            return;
        }
        s = mp2_message(slots[slot].message);
        // Its name (in MP2's 0x06, which mp2_message makes 0x02, to 0x19) and its difficulty (0x04, made 0x03, to the
        // line's end, its stars past a 0x19) in MP3's look.
        if (s.size() > 2 && s[1] == '\x02') {
            const size_t end = s.find('\x19');
            if (end != std::string::npos) s = std::string("\x0B") + NAME_START + s.substr(2, end - 2) + LOOK_END + s.substr(end + 1);
        }
        const size_t difficulty = s.find('\x03');
        if (difficulty != std::string::npos) {
            size_t end = s.find('\x0A', difficulty);
            if (end == std::string::npos) end = s.size();
            std::string line = s.substr(difficulty + 1, end - difficulty - 1);
            line.erase(std::remove(line.begin(), line.end(), '\x19'), line.end());
            s = s.substr(0, difficulty) + DIFFICULTY_START + line + LOOK_END + s.substr(end);
        }
        for (int i = 0; i < board_count; i++) {
            if (std::strcmp(boards[i].name, slots[slot].name) == 0) guest = i + 1;
        }
    } else {
        const Mp1Boards& mp1 = mp1_boards();
        if (game != 1 || !mp1.read || slot < 0 || slot >= MP1_BOARDS) {
            ctx->r2 = (gpr)(int64_t)-1;
            return;
        }
        s = mp1.text[slot];
    }
    if (s.size() > 255) s.resize(255);
    for (size_t i = 0; i < s.size(); i++) MEM_B(i, text) = (int8_t)s[i];
    MEM_B(s.size(), text) = 0;
    ctx->r2 = guest;
}

// combined_board_picture(game, slot, dst): the picture of a guest game's board (as combined_board_slot numbers them) as
// MP3's board select shows its own, an MP3 sprite file of one image written at dst; its size in bytes, 0 for none. dst
// 0: the size alone, to allocate. MP2's is its own board select's (64x48, a sprite file MP3 reads as it is), MP1's its
// own's (128x64, put together from its model's four textures).
extern "C" void combined_board_picture(uint8_t* rdram, recomp_context* ctx) {
    const int game = (int)(int32_t)ctx->r4;
    const int slot = (int)(int32_t)ctx->r5;
    const gpr dst = ctx->r6;
    const std::vector<uint8_t>* file = nullptr;
    if (game == 2 && slot >= 0 && slot < 6) {
        static std::vector<uint8_t> mp2_pictures[6];
        static bool mp2_read[6];
        if (!mp2_read[slot] && !guest_rom.empty()) {
            mp2_read[slot] = true;
            mp2_pictures[slot] = mainfs::file(guest_rom, MP2_MAINFS, 9, slots[slot].picture);
            if (mp2_pictures[slot].size() < 0x30) {
                fprintf(stderr, "[combined] boards: MP2's picture of %s could not be read\n", slots[slot].name);
                mp2_pictures[slot].clear();
            }
        }
        file = &mp2_pictures[slot];
    } else if (game == 1 && slot >= 0 && slot < MP1_BOARDS) {
        file = &mp1_boards().picture[slot];
    }
    if (file == nullptr || file->empty()) {
        ctx->r2 = 0;
        return;
    }
    ctx->r2 = (gpr)(int32_t)file->size();
    if ((uint32_t)dst != 0) {
        for (size_t i = 0; i < file->size(); i++) MEM_B(i, dst) = (int8_t)(*file)[i];
    }
}

// combined_board_message(id, char text[256]): MP2's message id as MP3's window draws it, for a guest board's own events
// (a 0x11 in it is MP3's insert 0: the caller gives the player's name). 0, with no MP2 ROM.
extern "C" void combined_board_message(uint8_t* rdram, recomp_context* ctx) {
    const int id = (int)(int32_t)ctx->r4;
    const gpr text = ctx->r5;
    if (guest_rom.empty()) {
        MEM_B(0, text) = 0;
        ctx->r2 = 0;
        return;
    }
    std::string s = mp2_message(id);
    if (s.size() > 255) s.resize(255);
    for (size_t i = 0; i < s.size(); i++) MEM_B(i, text) = (int8_t)s[i];
    MEM_B(s.size(), text) = 0;
    ctx->r2 = 1;
}

// combined_board_sound(fx): MP3's sound effect that plays MP2's effect fx, for a guest board's own events; -1, with no
// MP2 ROM or an effect not in guest_sounds (merge_sfx).
extern "C" void combined_board_sound(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int fx = (int)(int32_t)ctx->r4;
    ctx->r2 = (gpr)(int64_t)-1;
    for (int i = 0; sfx_base >= 0 && i < guest_sound_count; i++) {
        if (guest_sounds[i] == fx) ctx->r2 = sfx_base + i;
    }
    if ((int64_t)ctx->r2 < 0 && sfx_base >= 0) {
        fprintf(stderr, "[combined] boards: MP2's sound effect 0x%X isn't one of src/boards.cpp's guest_sounds\n", fx);
    }
}

// combined_board_pick(guest): board select's pick, the guest board for the party (0: MP3's own), but for a test's.
extern "C" void combined_board_pick(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int guest = (int)(int32_t)ctx->r4;
    if (!forced && guest >= 0 && guest <= board_count) {
        chosen = guest;
        fprintf(stderr, "[combined] boards: picked %s\n", chosen ? boards[chosen - 1].name : "MP3's own");
    }
}

// combined_board_info(GuestBoard* out, guest): guest board guest's data (1-based, the one the party saved), in
// mp3-patches/boards.c's GuestBoard; 0, with no MP2 ROM or no such board.
extern "C" void combined_board_info(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    const int id = (int)(int32_t)ctx->r5;
    ctx->r2 = 0;
    if (guest_rom.empty() || id < 1 || id > board_count) return;
    const BoardEntry& b = boards[id - 1];
    auto h = [&](int offset, int16_t value) { MEM_H(offset, out) = value; };

    MEM_W(0x00, out) = GUEST_ROM + MP2_HVQFS;
    MEM_W(0x04, out) = GUEST_ROM + MP2_MAINFS;
    h(0x08, b.bg);
    h(0x0A, MP2_BOARD_DIR);
    h(0x0C, b.board_file);
    h(0x0E, b.star_count);
    for (uint32_t i = 0; i < 8; i++) {
        h(0x10 + i * 2, i < b.star_count ? half(b.overlay_rom + b.stars_at + i * 2) : -1);
        h(0x20 + i * 2, i < b.star_count ? half(b.overlay_rom + b.toads_at + i * 2) : -1);
    }
    h(0x30, b.boo_count);
    h(0x36, b.bank_count);
    h(0x40, b.shop_count);
    for (uint32_t i = 0; i < 2; i++) {
        h(0x32 + i * 2, i < b.boo_count ? half(b.overlay_rom + b.boos_at + i * 2) : -1);
        h(0x38 + i * 2, i < b.bank_count ? half(b.overlay_rom + b.banks_at + i * 2) : -1);
        h(0x3C + i * 2, i < b.bank_count ? half(b.overlay_rom + b.bank_coins_at + i * 2) : -1);
        h(0x42 + i * 2, i < b.shop_count ? half(b.overlay_rom + b.shops_at + i * 2) : -1);
    }
    h(0x48, guest_songs[id - 1]);
    const char* start = std::getenv("COMBINED_BOARD_START"); // a test's: the players start one space before it
    const char* key = std::getenv("COMBINED_BOARD_KEY"); // and every player with a Skeleton Key
    const char* coins = std::getenv("COMBINED_BOARD_COINS"); // and 40 coins
    const char* happen = std::getenv("COMBINED_BOARD_HAPPEN"); // and its blue spaces ? ones
    const char* bomb = std::getenv("COMBINED_BOARD_BOMB"); // and the first player with a Bowser Bomb
    h(0x4A, start != nullptr ? (int16_t)((std::strtol(start, nullptr, 0) & 0x7FF) | (key != nullptr ? 0x4000 : 0) |
        (coins != nullptr ? 0x2000 : 0) | (happen != nullptr ? 0x1000 : 0) | (bomb != nullptr ? 0x0800 : 0)) : -1);

    const auto events = read_events(b);
    h(0x46, (int16_t)events.size());
    int counts[9]{};
    for (size_t i = 0; i < events.size(); i++) {
        const Event& e = events[i];
        const gpr at = out + 0x4C + i * 16;
        MEM_H(0x00, at) = e.space;
        MEM_H(0x02, at) = e.kind;
        MEM_H(0x04, at) = e.act;
        MEM_H(0x06, at) = e.exec;
        MEM_H(0x08, at) = e.a;
        MEM_H(0x0A, at) = e.b;
        MEM_W(0x0C, at) = e.fn;
        counts[e.kind]++;
    }
    fprintf(stderr, "[combined] boards: %s: %zu events (%d joins, %d forks, %d stars, %d Boos, %d banks, %d shops, %d gates, %d its own)\n",
        b.name, events.size(), counts[MERGE], counts[SPLIT], counts[STAR], counts[BOO], counts[BANK], counts[SHOP],
        counts[GATE], counts[OWN]);
    ctx->r2 = 1;
}
