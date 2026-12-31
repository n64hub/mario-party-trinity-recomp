// Which minigames a party draws from, as party setup's Mini-Game screen has them set (mp3-patches/minigame_toggles.c):
// the games Normal Play draws from, the minigames Easy Play does, and whether that list is Normal Play's too. Kept from
// one party to the next in a file beside the launcher's ROMs, a line for each that is not as it starts out: "games 5" (a
// bit each, MP1's the lowest), "easy " and the list's bytes in hex, a bit for each minigame, and "normal 1" (the list is
// Normal Play's too). No such line: every game, the easy set, and Easy Play's alone.
//
// In an online match they are the host's, as the guest boards' records are (src/board_records.cpp): each player's
// program starts the match with the host's, and changes them by the match's own presses, so every roulette is drawn from
// the same minigames. Nothing is written over this player's own for the rest of the run.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "recomp.h"
#include "librecomp/game.hpp"

#include "minigame_toggles.h"
#include "rewind_state.h"

namespace {
    constexpr int GAMES = 7; // all three
    constexpr size_t EASY = 48; // mp3-patches/minigame_toggles.c's: 128 bits for each game

    struct Choice {
        int games = GAMES;
        bool own_easy = false; // the list was changed: easy is it
        std::array<uint8_t, EASY> easy{};
        bool normal = false; // the list is Normal Play's too

        bool operator==(const Choice&) const = default;
    };

    bool online = false;

    std::filesystem::path path() {
        return recomp::get_config_path() / "minigame_choices.txt";
    }

    bool read_line(const std::string& line, Choice& to) {
        if (line.rfind("games ", 0) == 0) {
            if (line.size() < 7 || line[6] < '1' || line[6] > '7' || (line.size() > 7 && line[7] != '\r')) {
                return false;
            }
            to.games = line[6] - '0';
            return true;
        }
        if (line.rfind("normal ", 0) == 0) {
            to.normal = line.size() > 7 && line[7] == '1';
            return true;
        }
        if (line.rfind("easy ", 0) != 0 || line.size() < 5 + EASY * 2) {
            return false;
        }
        std::array<uint8_t, EASY> easy{};
        for (size_t i = 0; i < EASY * 2; i++) {
            const char c = line[5 + i];
            const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (digit < 0) {
                return false;
            }
            easy[i / 2] = (uint8_t)(easy[i / 2] << 4 | digit);
        }
        if (std::all_of(easy.begin(), easy.end(), [](uint8_t b) { return b == 0; })) {
            return false; // nothing to draw from, which the menu never leaves
        }
        to.easy = easy;
        to.own_easy = true;
        return true;
    }

    std::string lines_of(const Choice& choice, const std::string& before) {
        std::string lines;
        if (choice.games != GAMES) {
            lines += before + "games " + std::to_string(choice.games) + '\n';
        }
        if (choice.own_easy) {
            lines += before + "easy ";
            for (const uint8_t byte : choice.easy) {
                char hex[3];
                std::snprintf(hex, sizeof(hex), "%02x", byte);
                lines += hex;
            }
            lines += '\n';
        }
        if (choice.normal) {
            lines += before + "normal 1\n";
        }
        return lines;
    }

    Choice& kept() {
        static Choice choice = [] {
            Choice read;
            std::ifstream in(path());
            std::string line;
            while (std::getline(in, line)) {
                read_line(line, read);
            }
            return read;
        }();
        return choice;
    }

    // This player's own, set aside while a match plays by the host's.
    Choice& own() {
        static Choice choice;
        return choice;
    }

    void save() {
        if (online) {
            return;
        }
        std::error_code ec;
        std::filesystem::create_directories(recomp::get_config_path(), ec);
        std::ofstream out(path(), std::ios::trunc);
        out << lines_of(kept(), "");
        out.close();
        if (!out) {
            fprintf(stderr, "[combined] the choice of minigames could not be written to %s\n", path().string().c_str());
        }
    }

    KeptRecords choice_kept(kept, save); // for rewind: the choice is what the setup's screen taken back shows
}

std::string combined_minigame_toggles::own_lines(bool in_match) {
    return lines_of(online && !in_match ? own() : kept(), "T ");
}

void combined_minigame_toggles::use_hosts() {
    if (!online) {
        own() = kept();
    }
    online = true;
    kept() = Choice{};
}

bool combined_minigame_toggles::use_line(const std::string& line) {
    return line.rfind("T ", 0) == 0 && read_line(line.substr(2), kept());
}

// combined_minigame_choices(choices, put): the choice into the patch's MinigameChoices (its games' bits, whether the
// easy list is the player's own, that list, and whether it is Normal Play's too), or with put from it, and kept.
extern "C" void combined_minigame_choices(uint8_t* rdram, recomp_context* ctx) {
    const gpr choices = ctx->r4;
    Choice& choice = kept();
    if ((int32_t)ctx->r5 == 0) {
        MEM_B(0, choices) = (int8_t)choice.games;
        MEM_B(1, choices) = choice.own_easy ? 1 : 0;
        for (size_t i = 0; i < EASY; i++) {
            MEM_B(2 + i, choices) = (int8_t)choice.easy[i];
        }
        MEM_B(2 + EASY, choices) = choice.normal ? 1 : 0;
        return;
    }
    choice.games = (uint8_t)MEM_B(0, choices);
    choice.own_easy = MEM_B(1, choices) != 0;
    int on = 0;
    for (size_t i = 0; i < EASY; i++) {
        choice.easy[i] = (uint8_t)MEM_B(2 + i, choices);
        for (int b = 0; b < 8; b++) {
            on += choice.easy[i] >> b & 1;
        }
    }
    choice.normal = MEM_B(2 + EASY, choices) != 0;
    fprintf(stderr, "[combined] minigames: Normal Play's games %d%d%d (MP1, MP2, MP3), Easy Play's %d%s%s\n",
        choice.games & 1, choice.games >> 1 & 1, choice.games >> 2 & 1, on, choice.own_easy ? "" : ", the easy set",
        choice.normal ? ", Normal Play's too" : "");
    save();
}
