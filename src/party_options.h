// The player's options for a party (src/party_options.cpp).
#pragma once

#include <string>

namespace combined_party_options {
    // MP1's six blocks (0x3F), and on an MP1 board the item shops (0x40) and battle spaces (0x80) too.
    constexpr int BLOCK_BITS = 0x3F;
    constexpr int MP1_BOARD_BITS = 0xFF;
    // The party items (mp3-patches/party_items.h), a bit each in their order.
    constexpr int PARTY_ITEM_BITS = 0x1F;

    // As they start out: on an MP1 board its six blocks on and the item shops and battle spaces, which MP1 hadn't, off;
    // on MP2's and MP3's, whose games haven't the blocks and whose boards have shops and battle spaces of their own, the
    // blocks alone, all off; MP2's Bowser Bomb on, one choice for every board; and an MP1 board's items on, whose item
    // shops are there only with them (the shops' own choice is kept while they are off). A guest board's Game Guy spaces,
    // one choice for MP1's and MP2's, duels on any turn and the party items, one for every board, off.
    struct Options {
        int mp1 = BLOCK_BITS;
        int others = 0;
        bool bomb = true;
        bool items = true;
        bool game_guy = false;
        bool duels = false;
        int party_items = 0;

        bool operator==(const Options&) const = default;
    };

    const Options& now();
    void set(const Options& options); // and kept

    // For an online match's files, as combined_minigame_toggles' (src/minigame_toggles.h): this player's own options
    // (or the match's, as they are now), a line for each that is not as it starts out; the host's to come in place of
    // them for the rest of the run; and one of the host's lines (false: not one of these).
    std::string own_lines(bool in_match);
    void use_hosts();
    bool use_line(const std::string& line);
}
