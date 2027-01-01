#pragma once
#include <cstdint>
#include <span>

// The characters' colours from the coin bank (src/bank.cpp keeps which are bought and the ones put on, mp3-patches/records.c
// sells them): 0 to COMBINED_CHARACTER_COLOURS - 1 in the bank's order, -1 a character's own. Yoshi's are src/yoshi.h's.
constexpr int COMBINED_CHARACTER_COLOURS = 5;

// `file`, a file of one of the three games as it is unpacked, with each of MP3's eight characters in their colour of
// `colours`, of the same size and layout; false, and nothing changed, if there is nothing to change in it. A picture of one
// in an outfit of `outfits` (src/costumes.h's combined_outfit; -1 none) is in the outfit's colours instead.
bool combined_character_recolour(std::span<uint8_t> file, const int (&colours)[8], const int (&outfits)[8]);

// Whose portrait on MP3's character select `file` is, unpacked, 0 to 7; -1 no such portrait.
int combined_select_portrait(std::span<const uint8_t> file);
// The outfit character `chr` is dressed in, in the scene that runs, of any of the three games; -1 none (src/combined.cpp).
int combined_outfit_on(int chr);

// MP3's RDRAM while MP1 or MP2 runs, null while MP3 does (src/combined.cpp).
uint8_t* combined_mp3_parked();
// Whether the scene MP3 is in, in its RDRAM, is the Mini-Game Room's from Party Mode, its character select and minigames
// with it (src/combined.cpp).
bool combined_mp3_in_room(uint8_t* rdram);
