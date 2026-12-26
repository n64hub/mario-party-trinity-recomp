// A guest board's name for MP3's file select (mp3-patches/file_select.c), whose Party Mode panel names the board of a
// file's suspended party with a picture: one for each of MP3's six boards (file 0x1F/0xB, 76x8, 4-bit), none for a
// guest's. A guest's is put together here from the letters of MP3's own names, those pictures' and the six duel maps'
// (file 0x1F/0xA), read from the player's ROM: every letter but the J, made of the U.

#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "mainfs.h"

namespace panel_names {

constexpr uint32_t MP3_MAINFS = 0x557E20;
constexpr int WIDTH = 76, LETTER_HEIGHT = 8, LINE_PITCH = 9; // the width MP3's names have

// Each guest board's name (src/boards.cpp's BoardEntry) as the panel has it. MP1's are longer than the panel is wide
// but for the last, so they take two lines.
struct Name {
    const char* board;
    const char* text;
};
constexpr Name NAMES[] = {
    { "mp1-dk-jungle-adventure", "DK'S JUNGLE\nADVENTURE" },
    { "mp1-peachs-birthday-cake", "PEACH'S\nBIRTHDAY CAKE" },
    { "mp1-yoshis-tropical-island", "YOSHI'S\nTROPICAL ISLAND" },
    { "mp1-warios-battle-canyon", "WARIO'S\nBATTLE CANYON" },
    { "mp1-luigis-engine-room", "LUIGI'S\nENGINE ROOM" },
    { "mp1-marios-rainbow-castle", "MARIO'S\nRAINBOW CASTLE" },
    { "mp1-bowsers-magma-mountain", "BOWSER'S\nMAGMA MOUNTAIN" },
    { "mp1-eternal-star", "ETERNAL STAR" },
    { "mp2-western-land", "WESTERN LAND" },
    { "mp2-pirate-land", "PIRATE LAND" },
    { "mp2-horror-land", "HORROR LAND" },
    { "mp2-space-land", "SPACE LAND" },
    { "mp2-mystery-land", "MYSTERY LAND" },
    { "mp2-bowser-land", "BOWSER LAND" },
};

inline const char* name_of(const char* board) {
    for (const Name& n : NAMES) {
        if (std::strcmp(n.board, board) == 0) return n.text;
    }
    return nullptr;
}

// Where a letter is: the file (dir 0x1F), its picture in it, and its columns.
struct Letter {
    char c;
    uint8_t file, picture, x, width;
};
constexpr uint8_t BOARDS = 0xB, DUELS = 0xA;
constexpr Letter LETTERS[] = {
    { '\'', BOARDS, 5, 36, 1 }, { 'A', BOARDS, 0, 43, 4 }, { 'B', BOARDS, 1, 23, 4 }, { 'C', BOARDS, 0, 6, 4 },
    { 'D', BOARDS, 1, 1, 4 },   { 'E', BOARDS, 0, 54, 4 }, { 'G', BOARDS, 5, 28, 4 }, { 'H', BOARDS, 0, 11, 4 },
    { 'I', BOARDS, 0, 17, 1 },  { 'J', BOARDS, 5, 19, 4 }, { 'K', DUELS, 5, 30, 4 },  { 'L', BOARDS, 0, 20, 4 },
    { 'M', DUELS, 4, 16, 5 },   { 'N', BOARDS, 2, 24, 4 }, { 'O', BOARDS, 1, 33, 4 }, { 'P', BOARDS, 1, 16, 4 },
    { 'R', BOARDS, 0, 59, 4 },  { 'S', BOARDS, 0, 64, 4 }, { 'T', BOARDS, 0, 48, 5 }, { 'U', BOARDS, 5, 19, 4 },
    { 'V', BOARDS, 4, 49, 5 },  { 'W', BOARDS, 0, 37, 5 }, { 'Y', BOARDS, 0, 30, 4 },
};
constexpr int SPACE = 3;

// The pixels between two letters, as MP3's names have them: one, and one more beside an I, a space's side too (an
// apostrophe's not).
inline int gap(char a, char b) {
    if (a == '\'' || b == '\'') return 1;
    const int beside = a == 'I' || b == 'I' ? 1 : 0;
    return a == ' ' || b == ' ' ? beside : 1 + beside;
}

// A name (capitals, lines split by \n) in the panel's letters on its own ground, as an MP3 sprite file; empty if a
// letter is not to be had.
inline std::vector<uint8_t> picture(const mainfs::Reader& rom, const char* text) {
    const std::vector<uint8_t> files[2] = { mainfs::file(rom, MP3_MAINFS, 0x1F, BOARDS),
                                            mainfs::file(rom, MP3_MAINFS, 0x1F, DUELS) };
    auto half = [](const std::vector<uint8_t>& d, size_t at) {
        return at + 2 > d.size() ? 0u : (uint32_t)d[at] << 8 | d[at + 1];
    };
    // A picture's pixel (4-bit, by the file's own palette) as an RGBA5551 colour.
    auto pixel = [&](const std::vector<uint8_t>& d, int picture, int x, int y) {
        const size_t entry = 0x20 + 12 * (size_t)picture;
        const size_t at = mainfs::be32(d, entry) + ((size_t)y * half(d, entry + 4) + x) / 2;
        const uint8_t two = at < d.size() ? d[at] : 0;
        return half(d, mainfs::be32(d, 0x0C) + 2 * (x & 1 ? two & 0xF : two >> 4));
    };
    for (const std::vector<uint8_t>& d : files) {
        if (half(d, 0x10) != 6 || half(d, 0x26) != (uint32_t)LETTER_HEIGHT || half(d, 0x18) != 4) return {};
    }
    std::vector<std::string> lines(1);
    for (const char* c = text; *c != 0; c++) {
        if (*c == '\n') lines.emplace_back();
        else lines.back().push_back(*c);
    }
    const int height = LINE_PITCH * ((int)lines.size() - 1) + LETTER_HEIGHT;
    std::vector<uint8_t> rgba((size_t)WIDTH * height * 4);
    auto put = [&](int x, int y, uint32_t c) {
        uint8_t* o = &rgba[((size_t)y * WIDTH + x) * 4];
        for (int k = 0; k < 3; k++) {
            const uint32_t v = c >> (11 - 5 * k) & 0x1F;
            o[k] = (uint8_t)(v << 3 | v >> 2);
        }
        o[3] = c & 1 ? 255 : 0;
    };
    const uint32_t ground = half(files[0], mainfs::be32(files[0], 0x0C)); // the pictures' colour 0
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < WIDTH; x++) put(x, y, ground);
    }
    for (size_t line = 0; line < lines.size(); line++) {
        const std::string& s = lines[line];
        std::vector<const Letter*> letters;
        std::vector<int> at;
        int width = 0;
        for (size_t i = 0; i < s.size(); i++) {
            const Letter* letter = nullptr;
            for (const Letter& l : LETTERS) {
                if (l.c == s[i]) letter = &l;
            }
            if (letter == nullptr && s[i] != ' ') return {};
            if (i > 0) width += gap(s[i - 1], s[i]);
            letters.push_back(letter);
            at.push_back(width);
            width += letter != nullptr ? letter->width : SPACE;
        }
        if (width > WIDTH) return {};
        for (size_t i = 0; i < s.size(); i++) {
            const Letter* l = letters[i];
            if (l == nullptr) continue;
            for (int y = 0; y < LETTER_HEIGHT; y++) {
                for (int x = 0; x < l->width; x++) {
                    // The J is the U without its left stroke's upper part.
                    if (l->c == 'J' && y < 5 && x < 2) continue;
                    put((WIDTH - width) / 2 + at[i] + x, (int)line * LINE_PITCH + y,
                        pixel(files[l->file == DUELS], l->picture, l->x + x, y));
                }
            }
        }
    }
    return mainfs::sprite_file(WIDTH, height, rgba);
}

} // namespace panel_names
