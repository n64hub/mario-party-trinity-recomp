#ifndef __FLAT_ICONS_H__
#define __FLAT_ICONS_H__

#include <array>
#include <cstdint>
#include <span>
#include <vector>

// The icons Chance Time's blocks show of the characters MP1 and MP2 have not (combined.cpp's chance_icons): Waluigi's,
// Daisy's and Party Extras' characters', but the first two's on MP1's (drawn_icons.h). Each is made as MP3's ROM
// is read, from the head of the model the character has there, seen from the side and made flat in the way of the game's own six: one colour in a dark line.
namespace flat_icons {
    constexpr int SIZE = 32;
    constexpr int GUESTS = 2; // Waluigi and Daisy; then Party Extras' characters, by their look
    enum class Style { MP1, MP2 };

    // The head for `icon` (0 Waluigi, 1 Daisy, then the looks), kept for draw. A look's is of `model`, on its joint `top`.
    void take(std::span<const uint8_t> mp3_rom, int icon, std::span<const uint8_t> model = {}, int top = -1);

    // The icon, 32x32 pixels (0xRRGGBB), on a block of colour `block` with lines of colour `line`. Empty if there was no
    // head to take.
    std::vector<uint32_t> draw(int icon, Style style, uint32_t block, uint32_t line);
}

#endif
