#ifndef __DRAWN_ICONS_H__
#define __DRAWN_ICONS_H__

#include <cstdint>
#include <functional>
#include <vector>

// Waluigi's and Daisy's icons on MP1's Chance Time blocks, as EmotionalDaisy drew them (#950) from two of the game's own:
// Wario's and Peach's. No picture is here: each is told as where the game's own icon goes, what its colour becomes, and the
// pixels drawn by hand over that. The other icons made for the blocks are flat_icons.h's.
namespace drawn_icons {
    constexpr int SIZE = 32;
    constexpr int ICONS = 2; // Waluigi, Daisy: as flat_icons.h's first

    // The icon, 32x32 pixels (0xRRGGBB). `game` gives the colour at (x, y) of the frame of one of the game's own icons (0
    // Mario's to 5 DK's) and `block` is the block's.
    std::vector<uint32_t> draw(int icon, const std::function<uint32_t(int frame, int x, int y)>& game, uint32_t block);
}

#endif
