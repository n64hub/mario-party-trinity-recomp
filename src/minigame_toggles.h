// The player's choice of minigames for a party (src/minigame_toggles.cpp).
#pragma once

#include <string>

namespace combined_minigame_toggles {
    // For an online match's files, as combined_board_records' (src/board_records.h): this player's own choice (or the
    // match's, as it is now), a line for each part that is not as it starts out; the host's to come in place of it for
    // the rest of the run; and one of the host's lines (false: not one of these).
    std::string own_lines(bool in_match);
    void use_hosts();
    bool use_line(const std::string& line);
}
