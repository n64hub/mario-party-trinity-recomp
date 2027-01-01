// The options of party setup's Party Options page (mp3-patches/party_options.c, src/boards.cpp's combined_mp1_options),
// kept from one party to the next in a file beside the launcher's ROMs, a line for each that is not as it starts out:
// "mp1 47" (an MP1 board's, a bit each), "others 1" (MP2's and MP3's boards'), "bomb 0" (no Bowser Bomb), "items 0" (no
// items on MP1's boards), "gameguy 1" (Game Guy spaces on MP1's and MP2's boards), "duels 1" (a duel on any turn) and
// "partyitems 3" (the party items that can be found, a bit each).
//
// In an online match they are the host's, as the choice of minigames is (src/minigame_toggles.cpp): each player's
// program starts the match with the host's, and changes them by the match's own presses, so the players' boards are the
// same. Nothing is written over this player's own for the rest of the run.

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

#include "librecomp/game.hpp"

#include "party_options.h"
#include "rewind_state.h"

namespace {
    using combined_party_options::Options;

    bool online = false;

    std::filesystem::path path() {
        return recomp::get_config_path() / "party_options.txt";
    }

    bool read_line(const std::string& line, Options& to) {
        std::istringstream words(line);
        std::string name;
        int value = -1;
        if (!(words >> name >> value) || value < 0) {
            return false;
        }
        if (name == "mp1" && value <= combined_party_options::MP1_BOARD_BITS) {
            to.mp1 = value;
        } else if (name == "others" && value <= combined_party_options::BLOCK_BITS) {
            to.others = value;
        } else if (name == "bomb" && value <= 1) {
            to.bomb = value != 0;
        } else if (name == "items" && value <= 1) {
            to.items = value != 0;
        } else if (name == "gameguy" && value <= 1) {
            to.game_guy = value != 0;
        } else if (name == "duels" && value <= 1) {
            to.duels = value != 0;
        } else if (name == "partyitems" && value <= combined_party_options::PARTY_ITEM_BITS) {
            to.party_items = value;
        } else {
            return false;
        }
        return true;
    }

    std::string lines_of(const Options& options, const std::string& before) {
        const Options first;
        std::string lines;
        if (options.mp1 != first.mp1) {
            lines += before + "mp1 " + std::to_string(options.mp1) + '\n';
        }
        if (options.others != first.others) {
            lines += before + "others " + std::to_string(options.others) + '\n';
        }
        if (options.bomb != first.bomb) {
            lines += before + "bomb " + (options.bomb ? "1" : "0") + '\n';
        }
        if (options.items != first.items) {
            lines += before + "items " + (options.items ? "1" : "0") + '\n';
        }
        if (options.game_guy != first.game_guy) {
            lines += before + "gameguy " + (options.game_guy ? "1" : "0") + '\n';
        }
        if (options.duels != first.duels) {
            lines += before + "duels " + (options.duels ? "1" : "0") + '\n';
        }
        if (options.party_items != first.party_items) {
            lines += before + "partyitems " + std::to_string(options.party_items) + '\n';
        }
        return lines;
    }

    Options& kept() {
        static Options options = [] {
            Options read;
            std::ifstream in(path());
            std::string line;
            while (std::getline(in, line)) {
                read_line(line, read);
            }
            return read;
        }();
        return options;
    }

    // This player's own, set aside while a match plays by the host's.
    Options& own() {
        static Options options;
        return options;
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
            fprintf(stderr, "[combined] the party options could not be written to %s\n", path().string().c_str());
        }
    }

    KeptRecords options_kept(kept, save); // for rewind: the options are what the page taken back shows
}

const combined_party_options::Options& combined_party_options::now() {
    return kept();
}

void combined_party_options::set(const Options& options) {
    if (options != kept()) {
        kept() = options;
        save();
    }
}

std::string combined_party_options::own_lines(bool in_match) {
    return lines_of(online && !in_match ? own() : kept(), "O ");
}

void combined_party_options::use_hosts() {
    if (!online) {
        own() = kept();
    }
    online = true;
    kept() = Options{};
}

bool combined_party_options::use_line(const std::string& line) {
    return line.rfind("O ", 0) == 0 && read_line(line.substr(2), kept());
}
