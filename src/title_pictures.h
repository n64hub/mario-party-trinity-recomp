// MP1's seven title pictures with their sides painted on, for a window wider than 4:3 (title_pictures.cpp).

#pragma once

#include <cstdint>
#include <vector>

namespace title_pictures {

constexpr int W = 320, H = 240;
constexpr int WING = 272;              // each side's width: a window of 3.6:1 is filled
constexpr int WIDE = W + 2 * WING;
constexpr int PICTURES = 7;            // as MP1's table: Mario, Luigi, Peach, Yoshi, Wario, Donkey Kong, everyone

// `picture` (W x H, RGB in rows) with both sides painted on from clean parts of itself: WIDE x H, RGB. The same bytes
// on every computer: whole numbers only, since an online match compares the game's memory.
std::vector<uint8_t> widened(const std::vector<uint8_t>& picture, int which);

} // namespace title_pictures
