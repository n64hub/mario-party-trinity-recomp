// The three games' ROMs: which file is which game, where each is kept, and reading a guest's at its boot.
// The launcher (src/launcher.cpp) asks for all three and keeps each in the program's config folder as
// <game id>.z64, as MP3's own launcher keeps MP3's; combined.cpp reads MP2's and MP1's from there.
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace combined_roms {

    enum Game { MP3 = 0, MP2 = 1, MP1 = 2, GameCount = 3 };

    struct Info {
        const char8_t* game_id;     // as each game's GameEntry has it
        const char* display_name;   // as a person reads it
        const char* header_name;    // the ROM header's name (0x20), spaces trimmed
        uint64_t hash;              // XXH3 of the big-endian US ROM
        const char* env;            // the variable with the path it is read from first (MP2 and MP1)
        const char* local_name;     // the file in the working directory read last (MP2 and MP1)
    };
    const Info& info(Game game);

    // <config folder>/<game id>.z64
    std::filesystem::path stored_path(Game game);

    // A guest's ROM (MP2 or MP1), big-endian and checked by its hash: the first that is the game of its variable's
    // file, its stored copy and its file in the working directory. So a wrong file given by another launcher
    // (cmake/inject.cmake's recomplauncher.json) does not hide the one loaded here. Empty, with what is wrong with the
    // first there in `error`, when none is the game.
    std::vector<uint8_t> read_guest(Game game, std::string* error = nullptr);

    // read_guest, or a message box naming the game and an exit: what a guest's boot calls.
    std::vector<uint8_t> read_guest_or_quit(Game game);

    // An error box in front of the game's window, on whichever thread.
    void error_box(const std::string& title, const std::string& text);
}
