#pragma once
#include <cstdint>
#include <vector>

// Colours (RGB) of a hue from `from` to `to` degrees (`from` below 0 for a span over red) made hue `hue`, their
// saturation and value times these. Greys (saturation under `grey`) stay.
struct HueTurn { int from, to, hue; float saturation, value; };
void combined_turn_hue(uint8_t* colour, const HueTurn& hue, float grey = 0.2f);

// `costume` (Luigi's for Waluigi, Peach's for Daisy: MP2's model for costume board `board`, 0 western, pirate, horror,
// space, mystery, decoded) worn by MP3's model `guest_model` (decoded) of guest 0 Waluigi, 1 Daisy: a decoded model.
// Empty if one of them is not as expected.
std::vector<uint8_t> combined_costume(const std::vector<uint8_t>& guest_model, const std::vector<uint8_t>& costume,
    int guest, int board);
