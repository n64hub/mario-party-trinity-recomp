// The guests' pages of the castle's Sound Room (src/music_room.cpp): what src/boards.cpp's merges add to MP3's songs and
// sound effects for them, and where each came to be.
#pragma once

#include <cstdint>
#include <vector>

namespace combined_music_room {
    enum Kind { SONGS, SOUNDS };

    // A guest's (game 2 MP2, 1 MP1) songs or sounds in the order of its pages, by its own game's numbers. MP1 has two
    // song files: a song of its second has FILE_2 set.
    constexpr uint16_t FILE_2 = 0x100;
    std::vector<uint16_t> list(Kind kind, int game);

    // What MP3 plays each as, in list's order; empty with none (no ROM of that game, or no merge), its pages gone.
    void set(Kind kind, int game, std::vector<int16_t> numbers);
}
