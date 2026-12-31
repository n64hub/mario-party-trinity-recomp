// The guest boards' records: how often a party was finished on each and which character won it (src/board_records.cpp).
#pragma once

#include <string>

namespace combined_board_records {
    // For an online match's files (src/combined.cpp's combined_own_files and combined_use_own_files): this player's own
    // (or the match's, as they are now), a line each; the host's to come in place of them, for the rest of the run; and
    // one of the host's lines (false: not one of these).
    std::string own_lines(bool in_match);
    void use_hosts();
    bool use_line(const std::string& line);
    // The parties finished on the guest board of that name in the program's files.
    int games(const std::string& board);
}

// src/boards.cpp's: a guest board's name in the program's files by its number (1-based, null past them), and back (0:
// no such board).
const char* combined_board_file_name(int guest);
int combined_board_by_file_name(const std::string& name);
