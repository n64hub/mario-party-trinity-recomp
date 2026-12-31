// The guest boards' records, for the green computer in Peach's Castle (mp3-patches/records.c): how often a party was
// finished on each of MP1's and MP2's boards, and how often each character won there. MP3 keeps the same for its own
// boards in its save (GWPlayNumInc, GWCharPlayNumInc), which has room for those only: a guest board is played on MP3's
// host board, so its games were counted as Chilly Waters'. They are kept in a file beside the launcher's ROMs, as the
// guests' minigame records are ("mp2-horror-land 3 1 0 0 2 0 0 0 0" a line: the board, its games, then each character's
// wins in MP3's order), each number 0 to 99 as MP3's computer shows them.
//
// In an online match they are the host's, as the minigame records are (src/combined.cpp's own_files_online): nothing is
// written over this player's own for the rest of the run.

#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <system_error>

#include "recomp.h"
#include "librecomp/game.hpp"

#include "board_records.h"
#include "rewind_state.h"
#include "../lib/mario-party-3-recomp/src/game/character_mods.h"

namespace {
    constexpr int CHARACTERS = 8;
    constexpr int MOST = 99;
    using Counts = std::array<uint8_t, 1 + CHARACTERS>; // the games, then each character's wins

    bool online = false;

    std::filesystem::path path() {
        return recomp::get_config_path() / "board_records.txt";
    }

    // A line's board (its number) and counts into to; false where it does not read as one.
    bool read_line(const std::string& line, std::map<int, Counts>& to) {
        std::istringstream in(line);
        std::string name;
        in >> name;
        const int guest = combined_board_by_file_name(name);
        Counts counts{};
        for (uint8_t& count : counts) {
            int value;
            if (!(in >> value) || value < 0 || value > MOST) {
                return false;
            }
            count = (uint8_t)value;
        }
        if (guest == 0) {
            return false;
        }
        to[guest] = counts;
        return true;
    }

    std::string line_of(int guest, const Counts& counts) {
        std::string line = combined_board_file_name(guest);
        for (const uint8_t count : counts) {
            line += ' ' + std::to_string(count);
        }
        return line;
    }

    std::map<int, Counts>& kept() {
        static std::map<int, Counts> records = [] {
            std::map<int, Counts> read;
            std::ifstream in(path());
            std::string line;
            while (std::getline(in, line)) {
                read_line(line, read);
            }
            return read;
        }();
        return records;
    }

    // This player's own, set aside while a match plays by the host's.
    std::map<int, Counts>& own() {
        static std::map<int, Counts> records;
        return records;
    }

    void save() {
        if (online) {
            return;
        }
        std::error_code ec;
        std::filesystem::create_directories(recomp::get_config_path(), ec);
        std::ofstream out(path(), std::ios::trunc);
        for (const auto& [guest, counts] : kept()) {
            out << line_of(guest, counts) << '\n';
        }
        out.close();
        if (!out) {
            fprintf(stderr, "[combined] the boards' records could not be written to %s\n", path().string().c_str());
        }
    }

    KeptRecords records_kept(kept, save); // for rewind: a party taken back isn't counted
}

std::string combined_board_records::own_lines(bool in_match) {
    std::string lines;
    for (const auto& [guest, counts] : online && !in_match ? own() : kept()) {
        lines += "B " + line_of(guest, counts) + '\n';
    }
    return lines;
}

void combined_board_records::use_hosts() {
    if (!online) {
        own() = kept();
    }
    online = true;
    kept().clear();
}

bool combined_board_records::use_line(const std::string& line) {
    return line.rfind("B ", 0) == 0 && read_line(line.substr(2), kept());
}

int combined_board_records::games(const std::string& board) {
    const auto it = kept().find(combined_board_by_file_name(board));
    return it != kept().end() ? it->second[0] : 0;
}

// combined_board_count(guest, chr): a party on that guest board is over, won by MP3's character chr.
extern "C" void combined_board_count(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int guest = (int32_t)ctx->r4;
    const int chr = (int32_t)ctx->r5;
    if (combined_board_file_name(guest) == nullptr) {
        return;
    }
    Counts& counts = kept()[guest];
    if (counts[0] < MOST) {
        counts[0]++;
    }
    // A Party Extras character's win is not one for the character in whose place it plays, as in MP3's own count.
    if (chr >= 0 && chr < CHARACTERS && mp3_character_mods::extras()[chr] < 0 && counts[1 + chr] < MOST) {
        counts[1 + chr]++;
    }
    fprintf(stderr, "[combined] %s: %d games finished, this one won by character %d\n", combined_board_file_name(guest),
        counts[0], chr);
    save();
}

// combined_board_counts(guest, counts): that guest board's games, then each character's wins, into counts (nine bytes).
extern "C" void combined_board_counts(uint8_t* rdram, recomp_context* ctx) {
    const auto it = kept().find((int32_t)ctx->r4);
    const gpr counts = ctx->r5;
    for (int i = 0; i < 1 + CHARACTERS; i++) {
        MEM_B(i, counts) = it != kept().end() ? (int8_t)it->second[i] : 0;
    }
}
