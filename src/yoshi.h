#pragma once
#include <cstdint>
#include <span>
#include <string_view>

// Yoshi's colours from the coin bank (src/bank.cpp keeps which are bought and the one put on, mp3-patches/records.c
// sells them): 0 to COMBINED_YOSHIS - 1, in the bank's order; -1 is his own green.
constexpr int COMBINED_YOSHIS = 10;

// `file`, a file of one of the three games as it is unpacked, with what is Yoshi's in it in colour `colour`, of the
// same size and layout; false, and nothing changed, if there is nothing of him in it.
bool combined_yoshi_recolour(std::span<uint8_t> file, int colour);
// A picture of his, or a model, with this skin and these shoes (RGB) instead.
bool combined_yoshi_repaint(std::span<uint8_t> file, uint32_t skin, uint32_t shoes);
