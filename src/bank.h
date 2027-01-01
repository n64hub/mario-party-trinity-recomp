// The coin bank's costumes and the characters' colours, its special bank, and what it held (src/bank.cpp), for the
// boards, for its scene and for an online match's files.

#pragma once

#include <string>

namespace combined_bank {
    // The bought costume MP3's character `chr` (0 to 7) wears on every board, in board_costume's numbers
    // (src/boards.cpp), the host's in an online match; -1 none.
    int worn(int chr);
    // Which board's outfit that is (combined_outfit's number), -1 none of them.
    int outfit(int chr);
    // The outfit `chr` has in the files read just now for the shop's preview, worn or not; -1 none.
    void show_outfit(int chr, int outfit);
    int shown_outfit(int chr);
    // The bought colour MP3's character `chr` (0 to 7) has, the host's in an online match; -1 their own, as all have
    // in a `party` whose outfit is Off. Yoshi's are src/yoshi.h's, the others' src/character_colours.h's.
    int colour(int chr, bool party);
    // To choose on MP3's character select, by its L, R and Z (lib/mario-party-3-recomp's character_mods.h), with what
    // src/select_extras.h has beside them.
    void offer_looks();
    // And Start for the outfits that the whole party wears instead of their own, in the bar over its panel: how many there
    // are to choose, 0 in an online match, and the one it wears, from 1, or 0 for none. 0 has a name too: what the bar says
    // while each wears their own.
    int party_outfits();
    int party_outfit();
    void party_wear(int outfit);
    const char* party_outfit_name(int outfit);
    // The special banks, in the order they are sold in: MP1's Lucky Box and Casino Box, and the program's two.
    enum { LUCKY_BOX, CASINO_BOX, PLAYER_BANK, WINNER_BANK, SPECIALS };
    // The one in use, the host's in an online match; -1 the plain bank, or no MP1 to play its scene.
    int special();
    // What it gave the last party, the Casino Box's bet not among it.
    int extra();
    // The Casino Box's bet, as its scene ended: the party's coins once more, 0, or less than 0 for half of them.
    void bet(int won);
    // The coins the bank held before the banked ones went in, for the scene that shows them going in
    // (combined_bank_scene); 0 in an online match, whose scene is the same on every PC.
    int before(int banked);

    // For an online match's files (src/combined.cpp's combined_own_files and combined_use_own_files): this player's own
    // as lines, none on as the match's are to come, and one of the host's lines, false for another's.
    std::string own_lines();
    void use_hosts();
    bool use_line(const std::string& line);
}
