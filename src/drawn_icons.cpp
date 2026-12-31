#include "drawn_icons.h"

#include <span>

namespace {
    using namespace drawn_icons;

    constexpr int DRAWN = 31; // they were drawn 31x31: the last row and column are the block's

    // The pixels drawn by hand: a letter is the ink of that number from 'a', and '.' the game's own icon's.
    constexpr uint32_t WALUIGI_INKS[] = { 0x39215A, 0xFFB500, 0x7321CE, 0xFFA500, 0x733129, 0x210042, 0x3A084A, 0x6318AD, 0x5A3131, 0x945221, 0x4A213A, 0xAD6319, 0xDE8C08 };
    constexpr const char* WALUIGI_ROWS[DRAWN] = {
        "...............................",
        "...............................",
        "...............................",
        "...............................",
        ".............a..aa.............",
        "...........a......a...b........",
        "...................a...........",
        "..........a........a...........",
        "......caa...........a..........",
        "......................aa.......",
        ".......................aaa.....",
        "..........................a....",
        ".....de..a.....................",
        "...dddd.ff.................a...",
        "..ddddeff..................a...",
        "..ddefgga......................",
        "..deffa........h...............",
        "..e.fa.....h..hh...............",
        "..f.h.....g.ghiff.......af.....",
        ".efaaa..gg..hgffg.......a..d...",
        "..ef....fffggffg.......aa.ddd..",
        "...ddj.fffffffg.......kffedd...",
        "....ddffgifffgi.......ffjddd...",
        "....djffa.igg.......hif.ldd....",
        "....defa...hhhhhhhhhhg.gmd.....",
        "....df.hhhhhhhhhhhhifffl.......",
        "....ffhhhhhhhaafgffffil........",
        "....fgahhhaagffiiiggjmd........",
        ".....ffaaifffj....dd...........",
        "......kfffffi..................",
        "......mjiii....................",
    };
    constexpr uint32_t DAISY_INKS[] = { 0x6B3129, 0x944A17, 0x944273, 0xA54A7B, 0xFF7F27, 0xB55A1C, 0x210042, 0x5A2131, 0xB56B19, 0x310842, 0xFFA500 };
    constexpr const char* DAISY_ROWS[DRAWN] = {
        "...............................",
        "...............................",
        "...............................",
        "...............................",
        "...............................",
        ".................a.............",
        ".............b..b..............",
        ".............c.d...............",
        "........d...b....e.............",
        "..................a............",
        "...................f...........",
        "...............................",
        "....................f..........",
        ".....................b.........",
        ".....................a.........",
        ".......f.......................",
        ".......f.......................",
        ".......f.......................",
        "......c......ghg..........agi..",
        "............ejah.....f....gig..",
        ".............gag......f...feg..",
        ".......................ffeegg..",
        "........................eeega..",
        "...........b.......f...eebfg...",
        ".........bb.......b.f..eeiga...",
        "................b...f..igga....",
        "..............b....gggag.......",
        "...................ig.gakk.....",
        "....................kiikk......",
        ".............kkk.....kkkk......",
        "......................kk.......",
    };

    struct Icon {
        int frame;             // the game's own icon it is made from
        int right, down;       // the pixel at (x, y) is that icon's at (x + right, y + down)
        bool (*filled)(int r, int g, int b); // whether a colour of that icon is what it is filled with, and not a line's or the block's
        uint32_t colour, edge; // what that becomes: the character's colour, and from so dark as `lit` where it meets a line
        int lit, dark;         // the least red of each; a darker one stays
        const char* const* rows;
        std::span<const uint32_t> inks;
    };
    constexpr Icon DRAWINGS[ICONS] = {
        { 4, 0, 2, [](int r, int g, int) { return g * 10 >= r * 7; }, 0x6318AD, 0x6318AD, 60, 60, WALUIGI_ROWS, WALUIGI_INKS }, // Wario's yellow
        { 2, 1, 0, [](int r, int g, int b) { return b > g && r > b; }, 0xFF7F27, 0xB55A1C, 220, 132, DAISY_ROWS, DAISY_INKS }, // Peach's pink
    };
}

std::vector<uint32_t> drawn_icons::draw(int icon, const std::function<uint32_t(int, int, int)>& game, uint32_t block) {
    const Icon& of = DRAWINGS[icon];
    std::vector<uint32_t> out(SIZE * SIZE, block);
    for (int y = 0; y < DRAWN; y++) {
        for (int x = 0; x < DRAWN; x++) {
            uint32_t& c = out[y * SIZE + x];
            if (of.rows[y][x] != '.') {
                c = of.inks[of.rows[y][x] - 'a'];
            }
            else if (x + of.right < SIZE && y + of.down < SIZE) {
                c = game(of.frame, x + of.right, y + of.down);
                const int r = c >> 16 & 0xFF;
                if (r >= of.dark && of.filled(r, c >> 8 & 0xFF, c & 0xFF)) {
                    c = r >= of.lit ? of.colour : of.edge;
                }
            }
        }
    }
    return out;
}
