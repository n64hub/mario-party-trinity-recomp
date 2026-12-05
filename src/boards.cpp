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
//   COMBINED_BOARD   a guest board for every party, for a test: mp2-western-land (or its number, 1)

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "recomp.h"
#include "librecomp/game.hpp"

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
        // The board's own forks MP3 doesn't have yet (Western Land's gates), each its routine and the path it takes
        // when it doesn't ask: until it does, a join to that path.
        uint32_t gate_fns[2];
        int16_t gate_paths[2];
    };

    const BoardEntry boards[] = {
        { "mp2-western-land", 0x297AD0, 0x80102800, 64, 2,
          { { 0x33EC, 0x33F4 }, { 0x33F8, 0x3400 }, { 0x3404, 0x340C } },
          0xF184, 0xF194, 7, 0xF268, 2, 0xF388, 0xF26C, 2, 0xF38C, 1,
          0x80108E0C, 0x8010BA48, 0x8010964C, 0x80109B30, 8,
          { 0x80108424, 0x8010871C }, { 0x0E, 0x11 } },
    };
    constexpr int board_count = sizeof(boards) / sizeof(boards[0]);

    std::vector<uint8_t> guest_rom;
    bool mapped = false;
    int chosen = 0; // the guest board, 1-based (0: MP3's own)

    uint32_t word(uint32_t at) {
        if (at + 4 > guest_rom.size()) return 0;
        return (uint32_t(guest_rom[at]) << 24) | (uint32_t(guest_rom[at + 1]) << 16) | (uint32_t(guest_rom[at + 2]) << 8) |
            guest_rom[at + 3];
    }
    int16_t half(uint32_t at) {
        if (at + 2 > guest_rom.size()) return -1;
        return (int16_t)((guest_rom[at] << 8) | guest_rom[at + 1]);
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
                        ev.kind = MERGE;
                        ev.a = b.gate_paths[ev.fn == b.gate_fns[0] ? 0 : 1];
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
    recomp::set_rom_contents(std::move(rom));

    if (const char* board = std::getenv("COMBINED_BOARD")) {
        for (int i = 0; i < board_count; i++) {
            if (std::strcmp(board, boards[i].name) == 0 || std::atoi(board) == i + 1) chosen = i + 1;
        }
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
    }
}

// combined_board_guest(): the guest board this party plays (1-based), 0 for MP3's own.
extern "C" void combined_board_guest(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = guest_rom.empty() ? 0 : chosen;
}

// combined_board_info(GuestBoard* out): the guest board's data, in mp3-patches/boards.c's GuestBoard.
extern "C" void combined_board_info(uint8_t* rdram, recomp_context* ctx) {
    const gpr out = ctx->r4;
    ctx->r2 = 0;
    if (guest_rom.empty() || chosen == 0) return;
    const BoardEntry& b = boards[chosen - 1];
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
    h(0x48, b.music);

    const auto events = read_events(b);
    h(0x46, (int16_t)events.size());
    int counts[8]{};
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
    fprintf(stderr, "[combined] boards: %s: %zu events (%d joins, %d forks, %d stars, %d Boos, %d banks, %d shops, %d its own)\n",
        b.name, events.size(), counts[MERGE], counts[SPLIT], counts[STAR], counts[BOO], counts[BANK], counts[SHOP],
        counts[OWN]);
    ctx->r2 = 1;
}
