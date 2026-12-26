// The castle's Sound Room (Peach's Castle, MP3's option overlay): the pages Toad's Music Box and the Parrot Box have for
// MP2's and MP1's songs and sounds (mp3-patches/music_room.c shows them). They are the guests' own lists: MP2's Option
// House has an Orange Play List (songs) and a Blue Play List (sounds), whose pages and names are its messages; MP1's has
// a Juke Box, its songs' names in the order of its shop, nine to a page here, and a Talking Parrot, whose voices it
// says one after another with no names, so they are named here as MP2 names its own. What a guest sells, or gives for
// what was done in it, is all here from the start: its Option House isn't in this program.
//
// The songs and sounds are merged into MP3's banks by src/boards.cpp (merge_music, merge_sfx).

#include <cstdio>
#include <iterator>
#include <string>

#include "music_room.h"
#include "room_books.h"

namespace music_room {
namespace {
    constexpr int ROWS = 9;    // a page's, as MP3's
    constexpr int TEXT = 64;   // a text's bytes, its end's 0 one of them
    constexpr int MP1 = 1, MP2 = 2;

    // A page of MP2's: its message (the title, then a line for each) and what each line plays.
    struct Mp2Page { uint16_t message; std::vector<uint16_t> ids; };

    const std::vector<Mp2Page> mp2_songs = {
        { 0x42F, { 9, 8, 10, 12, 11, 50, 5 } },
        { 0x430, { 14, 58, 17, 18, 61, 35 } },
        { 0x431, { 19, 37, 15, 16, 59, 60 } },
        { 0x432, { 22, 27, 28, 29, 30, 31, 32, 33, 34 } },
        { 0x433, { 36, 38, 39, 40, 41, 42, 43, 20, 21 } },
        { 0x436, { 2, 1, 64, 65, 3, 4, 7 } },
        { 0x434, { 51, 52, 54 } },
        { 0x435, { 56, 73, 74, 75, 76, 77, 78, 79 } },
        { 0x437, { 13, 62, 6 } },
    };

    const std::vector<Mp2Page> mp2_sounds = {
        { 0x677, { 0x3AA, 0x3AD, 0x3B1, 0x3B2, 0x3B3, 0x3B4 } },
        { 0x678, { 0x397, 0x398, 0x399, 0x3A0, 0x39F, 0x3A8 } },
        { 0x679, { 0x3BA, 0x3B9, 0x3CA, 0x3BF, 0x3C0, 0x3C1, 0x3C2, 0x3C4, 0x3C3 } },
        { 0x67A, { 0x3EE, 0x3F4, 0x3F2, 0x3F7, 0x3F8, 0x3F3, 0x3FA, 0x3FC } },
        { 0x67B, { 0x3E0, 0x3CF, 0x3D1, 0x3D2, 0x3D3, 0x3E1, 0x3D8, 0x3DA, 0x3E7 } },
        { 0x67C, { 0xCE, 0xCF, 0xD0, 0xD8, 0xD6, 0xD3, 0xD7, 0xD9, 0xDA } },
        { 0x67D, { 0x10A, 0xF5, 0x103, 0xFC, 0x111 } },
        { 0x67E, { 0x10B, 0xF6, 0x104, 0xFD, 0x112 } },
        { 0x67F, { 0x10C, 0xF7, 0x105, 0xFE, 0x113 } },
        { 0x680, { 0x10D, 0xF8, 0x106, 0xFF, 0x114 } },
        { 0x681, { 0x10E, 0xF9, 0x107, 0x100, 0x115 } },
        { 0x682, { 0x10F, 0xFA, 0x108, 0x101, 0x116 } },
        { 0x683, { 0x121, 0x11E, 0x11F, 0x120 } },
        { 0x684, { 0x122, 0x123, 0x124, 0x125, 0x363 } },
        { 0x685, { 0xE6, 0xE8, 0xEB, 0xE5, 0xE3, 0xEA } },
        { 0x686, { 0x404, 0x408, 0x409, 0x40F, 0x406, 0x407, 0x40D, 0x40C, 0x40B } },
    };

    // MP1's Juke Box's songs in its order, each with its name's message.
    struct Mp1Song { uint16_t id, message; };
    constexpr Mp1Song mp1_songs[] = {
        { FILE_2 | 6, 0x487 }, { FILE_2 | 1, 0x45C }, { 42, 0x485 }, { 2, 0x45D }, { 4, 0x45F }, { 5, 0x460 },
        { 6, 0x461 }, { 7, 0x462 }, { 3, 0x45E }, { 17, 0x46C }, { 43, 0x486 }, { 8, 0x463 }, { 9, 0x464 }, { 10, 0x465 },
        { 11, 0x466 }, { 12, 0x467 }, { 13, 0x468 }, { 21, 0x470 }, { 26, 0x475 }, { 27, 0x476 }, { 28, 0x477 },
        { 25, 0x474 }, { 29, 0x478 }, { 30, 0x479 }, { 35, 0x47E }, { 38, 0x481 }, { 31, 0x47A }, { 32, 0x47B },
        { 37, 0x480 }, { 33, 0x47C }, { 39, 0x482 }, { 34, 0x47D }, { 36, 0x47F }, { 19, 0x46E }, { 18, 0x46D },
        { 16, 0x46B }, { 14, 0x469 }, { FILE_2 | 2, 0x483 }, { FILE_2 | 3, 0x484 }, { 49, 0x48C }, { 65, 0x48D },
        { 47, 0x48A }, { 48, 0x48B }, { 15, 0x46A }, { FILE_2 | 5, 0x46F },
    };

    // MP1's Talking Parrot's voices.
    struct Mp1Page { const char* title; std::vector<std::pair<uint16_t, const char*>> rows; };

    std::vector<Mp1Page> mp1_sounds_make() {
        std::vector<Mp1Page> pages = { { "Mini-Game Voices", { { 0x41A, "Start" }, { 0x41B, "Ready" }, { 0x41C, "Go" },
            { 0x421, "Finish" }, { 0x420, "Goal" }, { 0x41E, "New Record" }, { 0x425, "Time Up" }, { 0x422, "Miss" },
            { 0x423, "Draw" } } } };
        constexpr const char* characters[] = { "Mario", "Luigi", "Peach", "Yoshi", "Wario", "Donkey Kong" };
        for (uint16_t i = 0; i < std::size(characters); i++) {
            pages.push_back({ characters[i], { { (uint16_t)(0x443 + i), "Getting a Star" },
                { (uint16_t)(0x458 + i), "Winning a Mini-Game" }, { (uint16_t)(0x44A + i), "Losing a Mini-Game" },
                { (uint16_t)(0x451 + i), "Cheer" }, { (uint16_t)(0x45F + i), "Hurt" } } });
        }
        pages.push_back({ "Toad", { { 0x468, "OK" }, { 0x465, "Joy" }, { 0x466, "More Joy" }, { 0x467, "Disappointment" } } });
        pages.push_back({ "Bowser", { { 0x469, "Laugh" }, { 0x46A, "Roar" }, { 0x46B, "Loud Roar" } } });
        pages.push_back({ "Other Voices", { { 0x43B, "Koopa Troopa" }, { 0x43A, "Boo" }, { 0x41D, "Strike" } } });
        return pages;
    }
    const std::vector<Mp1Page> mp1_sounds = mp1_sounds_make();

    std::vector<int16_t> numbers[2][3]; // by kind and game: list's, as MP3 plays them

    // A page as MP3 shows it: its title, and its rows' names, each with where it is in list.
    struct Page { std::string title; std::vector<std::string> rows; size_t first = 0; };

    // Words of this file's in MP3's font: its space, its hyphen.
    std::string font(const std::string& text) {
        std::string out;
        for (const char c : text) out += c == ' ' ? '\x10' : c == '-' ? '=' : c;
        return out;
    }

    // A message's lines, without its codes (its colours and tab stops), its spaces kept, and without the 0x98 that ends
    // MP2's "Door Opening", the only one in these names, which MP3's font has as an É.
    std::vector<std::string> lines(int game, int message) {
        std::vector<std::string> out(1);
        for (const char ch : combined_guest_message(game, message)) {
            const uint8_t c = (uint8_t)ch;
            if (c == 0x0A) out.emplace_back();
            else if (c == 0x10 || (c >= 0x20 && c != 0x98)) out.back() += ch;
        }
        return out;
    }

    int page_count(Kind kind, int game) {
        if (game == MP2) return (int)(kind == SONGS ? mp2_songs : mp2_sounds).size();
        return kind == SONGS ? (int)(std::size(mp1_songs) + ROWS - 1) / ROWS : (int)mp1_sounds.size();
    }

    Page page_of(Kind kind, int game, int page) {
        Page p;
        if (game == MP2) {
            const auto& pages = kind == SONGS ? mp2_songs : mp2_sounds;
            for (int i = 0; i < page; i++) p.first += pages[i].ids.size();
            p.rows = lines(MP2, pages[page].message);
            p.title = p.rows.front();
            p.rows.erase(p.rows.begin());
            p.rows.resize(pages[page].ids.size());
        } else if (kind == SONGS) {
            p.first = ROWS * page;
            p.title = font("Juke Box " + std::to_string(page + 1));
            for (size_t i = p.first; i < std::size(mp1_songs) && i < p.first + ROWS; i++) {
                p.rows.push_back(lines(MP1, mp1_songs[i].message).front());
            }
        } else {
            for (int i = 0; i < page; i++) p.first += mp1_sounds[i].rows.size();
            p.title = font(mp1_sounds[page].title);
            for (const auto& [id, name] : mp1_sounds[page].rows) p.rows.push_back(font(name));
        }
        return p;
    }
}

std::vector<uint16_t> list(Kind kind, int game) {
    std::vector<uint16_t> out;
    if (game == MP2) {
        for (const Mp2Page& page : kind == SONGS ? mp2_songs : mp2_sounds) out.insert(out.end(), page.ids.begin(), page.ids.end());
    } else if (kind == SONGS) {
        for (const Mp1Song& song : mp1_songs) out.push_back(song.id);
    } else {
        for (const Mp1Page& page : mp1_sounds) {
            for (const auto& [id, name] : page.rows) out.push_back(id);
        }
    }
    return out;
}

void set(Kind kind, int game, std::vector<int16_t> to) {
    numbers[kind][game] = std::move(to);
}
}

// combined_music_room(which, page, RoomPage* out): a guest's page (which: its game, 1 MP1 or 2 MP2, and 0x100 for the
// sounds, not the songs), its nine rows' songs or sounds as MP3 plays them (-1: an empty row), then its title and its
// rows' names in MP3's codes; its rows' count. With page -1, how many pages the guest has there, 0 without its ROM.
extern "C" void combined_music_room(uint8_t* rdram, recomp_context* ctx) {
    using namespace music_room;
    const int which = (int)(int32_t)ctx->r4, page = (int)(int32_t)ctx->r5, game = which & 0xFF;
    const Kind kind = which & 0x100 ? SOUNDS : SONGS;
    const gpr out = ctx->r6;
    ctx->r2 = 0;
    if ((game != MP1 && game != MP2) || numbers[kind][game].empty()) return;
    if (page == -1) {
        ctx->r2 = page_count(kind, game);
        return;
    }
    if (page < 0 || page >= page_count(kind, game)) return;
    const Page p = page_of(kind, game, page);
    auto text = [&](int at, std::string s) {
        if (s.size() > TEXT - 1) s.resize(TEXT - 1);
        for (size_t i = 0; i < s.size(); i++) MEM_B(20 + TEXT * at + i, out) = (int8_t)s[i];
        MEM_B(20 + TEXT * at + s.size(), out) = 0;
    };
    text(0, "\x0B\x05\x0F" + p.title + "\x16\x19");
    for (int i = 0; i < ROWS; i++) {
        const bool row = i < (int)p.rows.size();
        MEM_H(2 * i, out) = row ? numbers[kind][game][p.first + i] : -1;
        text(1 + i, "\x0B" + (row ? p.rows[i] : ""));
    }
    ctx->r2 = p.rows.size();
}
