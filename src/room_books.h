// The Mini-Game Room's guest books: their pictures and words (src/room_books.cpp).
#pragma once

#include <cstdint>
#include <string>

#include "recomp.h"

namespace combined_room_books {
    // src/combined.cpp's calls, for a guest's minigame (game 2 MP2, 1 MP1, id that game's): MP3 left for it; each
    // picture it shows, with the guest's overlay running; its explanation's instead, where a practice goes back to (its
    // pictures, with its "QUIT", are none of the minigame's own); and it is over.
    void begin(int game, int id, bool duel);
    void frame(uint8_t* rdram, int32_t overlay);
    void explanation_frame();
    void end();
}

// src/boards.cpp's: a guest's message in MP3's codes, and a u16 of its ROM (-1 past its end).
std::string combined_guest_message(int game, int id);
int combined_guest_half(int game, uint32_t at);
// src/combined.cpp's: whether this run plays by an online host's files, its room the same on every PC.
bool combined_room_online();
// src/settings.cpp's: whether Mini-Game Room Pictures is On.
bool combined_room_pictures_on();
