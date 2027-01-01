// What the program has on the character select beside the game's eight and their own looks (src/select_extras.cpp): the
// extra characters a party has (src/extra_characters.h) and its one outfit.
#pragma once

#include "extra_characters.h"

namespace combined_select_extras {
    void offer(); // before the game starts
    // The extra character of the party that is playing in each one's place, none in an online match.
    mp3_extra::Plays playing();
}
