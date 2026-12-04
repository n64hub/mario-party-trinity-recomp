// MP2's minigames played from an MP3 party. MP3 is the program (its own main.cpp, launcher and settings), and MP2's
// game, linked in as build/mp2_all.o (tools/build.sh), is a second game in slot 1 of the runtime's slots
// (runtime-patches/slots.patch). Both games stay alive: a game's threads are host threads, so a copy of its RDRAM could
// not be resumed, and switching between them is a swap of their state.
//
// MP2 boots once, at MP3's first frame, and runs only its core init: its first trip to an overlay (its boot leaving for
// the logos, 0x57) reaches the hook at its omOvlGotoEx (mp2_goto_hook), which parks it there and switches back to MP3.
// Nothing of it has been shown or heard by then.
//
// MP3's roulette (mp3-patches/roulette.c) draws a free-for-all, 1 vs 3 or 2 vs 2 minigame from one pool of the kind,
// MP3's and MP2's, each shown by its own name, and tells this program which it landed on (combined_roulette_landed).
// MP3's board leaves for a minigame with the screen faded to black and its music faded out, by its boardcall overlay
// (0x47) calling the minigame's instructions (0x70) (lib/marioparty3's ovl_80_shared_board). For a party's minigame
// MP2 plays (a 4-player, 1 vs 3 or 2 vs 2 one of MP2's the roulette landed on, and a Battle, Item or Duel), the hook at
// MP3's omOvlGotoEx (__wrap_mp_survey_goto, the linker's --wrap of MP3's survey hook) switches to MP2 there instead,
// with MP3's players: their characters, controllers, which ones the computer plays and how well, and what the kind
// needs (the Battle's pot, the Item minigame's player, the Duel's two). MP2 takes them where it was parked and goes to
// the minigame as its own board would: its explanation screen (0x5F/0x60), or for a Duel its overlay. When the
// minigame leaves, the hook reads its outcome from MP2's memory, parks MP2 there for the next one and switches back,
// and MP3 goes on as after its own minigame of that kind, which pays by its own rules:
//
//   kind          from MP2 (gPlayers)              into MP3 (GwPlayer)            MP3 goes to
//   4P, 1v3, 2v2  coins_mg, coins_mg_bonus         gameCoin, bonusCoin            its minigame results (0x71)
//   Battle        each one's place (coins_mg_bonus) bonusCoin, 0 first            its Battle results (0x74): the pot
//   Item          the item won (coins_mg_bonus)    the player's bonusCoin, MP3's ID the board, which gives it
//   Duel          the winner (0x800FC880)          bonusCoin, 10 the winner's     the board, which pays the stake
//
// A Duel plays without MP2's wager (as from its debug menu, not Mario Land): MP3's board has taken the stake and pays it.
//
// Each game's values cross only here, in its own layout, by the plain struct between them.
//
//   COMBINED_MP2            the roulette's pools: 0 MP3's minigames alone (and MP3's own Battle, Item and Duel), 1
//                           MP3's and MP2's (1), 2 MP2's alone (for a test, an MP2 one every time)
//   COMBINED_MP2_MINIGAME   the MP2 Battle, Item or Duel minigame played, its ID (GwSystem's chosenMinigameIndex), in
//                           place of MP2's of the same kind, when it is of that kind: Battle 0x08 (Bumper Balloon Cars),
//                           Item 0x04 (Hammer Slammer), Duel 0x3B (Western Land's)
//   COMBINED_MP2_ROM        MP2's ROM (marioparty2.us.z64 in the working directory)
//
// Each step prints its time, the process's memory and both games' frame counts to stderr, "[combined] ...".

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <cstring>
#include <fstream>
#include <span>
#include <string>
#include <vector>

#include "recomp.h"
#include "ultramodern/ultra64.h"
#include "ultramodern/ultramodern.hpp"
#include "librecomp/game.hpp"
#include "librecomp/rsp.hpp"

extern "C" void mp2_register_overlays();
extern "C" void mp2_register_patches();
extern "C" void mp2_recomp_entrypoint(uint8_t* rdram, recomp_context* ctx);
extern "C" gpr mp2_get_entrypoint_address();
extern "C" RspExitReason mp2_aspMain_run(uint8_t* rdram, uint32_t ucode_addr);
extern "C" void mp2_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
extern "C" void __real_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat);
// MP3's main.cpp's reading of the audio queue (osAiGetLength's): the frames queued less a retrace.
size_t get_frames_remaining();

namespace {
    const std::u8string mp2_game_id = u8"marioparty2.n64.us.1.0";

    constexpr gpr addr(uint32_t a) { return (gpr)(int32_t)a; }

    // The kinds of minigame MP2 plays for MP3, in neither's numbering.
    enum class Kind { None, FourPlayer, OneVsThree, TwoVsTwo, Battle, Item, Duel };
    constexpr const char* kind_names[] = { "none", "4-player", "1 vs 3", "2 vs 2", "Battle", "Item", "Duel" };

    // The items an Item minigame gives, in MP2's numbering (its gPlayers' item).
    enum class Item { None = -1, Mushroom, SkeletonKey, PlunderChest, BowserBomb, DuelingGlove, WarpBlock,
        GoldenMushroom, BooBell, BowserSuit, MagicLamp, Count };

    // MP3's (lib/marioparty3: include/game/gamework_data.h, src/objmain.c, include/common_structs.h,
    // ovl_80_shared_board).
    namespace mp3 {
        constexpr gpr OMOVL = addr(0x800CE200);          // the overlay running (omOvlGotoEx's last)
        constexpr gpr OMOVLHISIDX = addr(0x800A1768);    // s16, omovlhis's top
        constexpr gpr OMOVLHIS = addr(0x800D2010);       // omOvlHisData[12]: s32 overlay, s16 event, u16 stat
        constexpr int OMOVLHIS_SIZE = 0x08;
        constexpr gpr PLAYERS = addr(0x800D1108);        // GwPlayer[4]
        constexpr int PLAYER_SIZE = 0x38;
        constexpr int CPU_DIFFICULTY = 0x01, PORT = 0x02, CHR = 0x03, STAT = 0x04; // STAT bit 0: the computer plays
        constexpr int GAME_COIN = 0x06, BONUS_COIN = 0x08, COIN = 0x0A;
        constexpr gpr PLAY_MODE = addr(0x800CD058);      // GwSystem's, bit 1: Duel mode (its own duels, 0x73)
        constexpr gpr CURRENT_PLAYER = addr(0x800CD067); // s8, GwSystem's: whose turn it is
        constexpr gpr MINIGAME_INDEX = addr(0x800CD068); // GwSystem's, the minigame's overlay (1 to 0x46)
        constexpr gpr DUEL_OPPONENT = addr(0x800CD0B0);  // s16, GwSystem's unk_58: the Duel's other player
        constexpr gpr DUEL_STAKE = addr(0x800CD0B2);     // s16, the coins each puts in
        constexpr gpr BATTLE_POT = addr(0x800CC698);     // s16, the Battle's coins
        constexpr gpr MINIGAME_TABLE = addr(0x800A6D44); // MinigameTable[], 0x14 bytes each, the type its first byte
        constexpr int MINIGAME_SIZE = 0x14;
        constexpr int GROUP = 0x00;                      // the team
        // The table's types, not the roulette's kinds (enums.h's MINIGAME_TYPE, 0 4P 1 1v3 2 2v2): its 1 vs 3
        // minigames (1 to 0x0A) are 2, its 2 vs 2 ones (0x0B to 0x14) 1.
        constexpr int TYPE_4P = 0, TYPE_1V3 = 2, TYPE_2V2 = 1, TYPE_BATTLE = 3, TYPE_DUEL = 4, TYPE_ITEM = 5;
        constexpr int32_t BOARDCALL = 0x47, INSTRUCTIONS = 0x70, RESULTS = 0x71, BATTLE_RESULTS = 0x74;
        constexpr int32_t RESULTS_STAT = 0x12;           // what the instructions leave for a party minigame's results
        constexpr int16_t DUEL_WIN = 10;                 // the winner's bonusCoin (MBKettouResultExec)
        // MP3's item for each of MP2's, by name. The Bowser Bomb (Bowser coming at the end of the turn, then gone) has
        // none, and gives nothing until it is MP3's too.
        constexpr int8_t ITEMS[(int)Item::Count] = { 0, 1, 6, -1, 8, 5, 10, 11, 13, 14 };
        Kind kind(int type) {
            switch (type) {
            case TYPE_4P: return Kind::FourPlayer;
            case TYPE_1V3: return Kind::OneVsThree;
            case TYPE_2V2: return Kind::TwoVsTwo;
            case TYPE_BATTLE: return Kind::Battle;
            case TYPE_DUEL: return Kind::Duel;
            case TYPE_ITEM: return Kind::Item;
            default: return Kind::None;
            }
        }
    }

    // MP2's (lib/marioparty2: include/common_structs.h, src/objmain.c, src/68990.c, ovl_00_Debug, ovl_5F_name).
    namespace mp2 {
        constexpr gpr OMOVL = addr(0x800FA63C);          // the overlay running
        constexpr gpr PLAYERS = addr(0x800FD2C0);        // gPlayers[4]
        constexpr int PLAYER_SIZE = 0x34;
        constexpr int GROUP = 0x00, CPU_DIFFICULTY = 0x01, PORT = 0x03, CHARACTER = 0x04;
        constexpr int FLAGS = 0x06;                      // s16, bit 0: the computer plays
        constexpr int COINS = 0x08, COINS_MG = 0x0A, COINS_MG_BONUS = 0x0C, ITEM = 0x19;
        constexpr gpr CURRENT_PLAYER = addr(0x800F93C6); // s16, GwSystem's current_player_index
        constexpr gpr CURRENT_BOARD = addr(0x800F93AA);  // s16, GwSystem's current_board_index: the Duel's stage
        constexpr gpr MINIGAME_INDEX = addr(0x800F93C8); // GwSystem's chosenMinigameIndex
        constexpr gpr SKIP_EXPLANATION = addr(0x800F93CD); // GwSystem's unk_25
        constexpr gpr BATTLE_POT = addr(0x800F9208);     // u16, the Battle's coins, as its explanation shows them
        constexpr gpr DUEL_OPPONENTS = addr(0x800F8D1A); // s16, a bit for each player the challenger may pick
        constexpr gpr DUEL_CHALLENGER = addr(0x800F8D1C); // s16, the challenger's bit
        constexpr gpr DUEL_WINNER = addr(0x800FC880);    // s32, the winner's index, -1 a draw
        constexpr gpr DUEL_LOSER = addr(0x800F8C5C);     // s32
        constexpr gpr FLAGS_ARRAY = addr(0x800F8CD8);    // _SetFlag's bits, 8 a byte
        constexpr int FLAG_NO_RESULTS = 0xC, FLAG_NO_RESULTS_2 = 0x13; // either sends the minigame back, not to 0x70
        // A Duel started from Mario Land (0x5B), the only one to set it: clear, a duel plays without a wager, taking
        // and paying no coins of its own (each duel's init reads it into its mode word).
        constexpr int FLAG_DUEL_WAGER = 0x17;
        constexpr int FLAG_DEBUG = 0x19;                 // the debug menu's: a duel's masks and mode from its buttons
        constexpr gpr MINIGAME_TABLE = addr(0x800CAD90); // D_800CAD90, 8 bytes an ID from 1: s32 overlay, u8 type
        constexpr int MINIGAME_SIZE = 0x08;
        constexpr int TYPE_4P = 0, TYPE_1V3 = 1, TYPE_2V2 = 2, TYPE_BATTLE = 3, TYPE_ITEM = 4, TYPE_DUEL = 7;
        constexpr int DUEL_FIRST = 0x3B;                 // the Duels, one a board, in the boards' order
        constexpr int32_t EXPLANATION_STAT = 0x84;       // as the debug menu goes there
        constexpr int32_t DUEL_STAT = 0x192;             // as a board starts its Duel
        constexpr int CHARACTERS = 6;                    // Mario, Luigi, Peach, Yoshi, Wario, DK: as MP3's first six
        int32_t explanation(int id) { return id < 30 ? 0x5F : 0x60; }
        Kind kind(int type) {
            switch (type) {
            case TYPE_4P: return Kind::FourPlayer;
            case TYPE_1V3: return Kind::OneVsThree;
            case TYPE_2V2: return Kind::TwoVsTwo;
            case TYPE_BATTLE: return Kind::Battle;
            case TYPE_ITEM: return Kind::Item;
            case TYPE_DUEL: return Kind::Duel;
            default: return Kind::None;
            }
        }
        // Each kind's, when COMBINED_MP2_MINIGAME is not one of it.
        int default_minigame(Kind kind) {
            switch (kind) {
            case Kind::FourPlayer: return 0x33;
            case Kind::OneVsThree: return 0x47;
            case Kind::TwoVsTwo: return 0x42;
            case Kind::Battle: return 0x08;
            case Kind::Item: return 0x04;
            case Kind::Duel: return 0x3B;
            default: return 0;
            }
        }
    }

    long env_or(const char* name, long fallback) {
        const char* value = std::getenv(name);
        return value != nullptr && *value != '\0' ? std::strtol(value, nullptr, 0) : fallback;
    }

    const auto started = std::chrono::steady_clock::now();

    double seconds() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    }

    // The process's memory, MiB: all of it, anonymous (heaps, both RDRAMs, the renderer's own), file-backed (the
    // program and its libraries) and shared (the graphics driver's mappings).
    std::string memory() {
        std::ifstream status("/proc/self/status");
        std::string line;
        long rss = -1, anon = -1, file = -1, shmem = -1;
        while (std::getline(status, line)) {
            auto field = [&](const char* name, long& out) {
                if (line.rfind(name, 0) == 0) {
                    out = std::strtol(line.c_str() + std::strlen(name), nullptr, 10) / 1024;
                }
            };
            field("VmRSS:", rss);
            field("RssAnon:", anon);
            field("RssFile:", file);
            field("RssShmem:", shmem);
        }
        char text[128];
        snprintf(text, sizeof(text), "RSS %ld MiB (anon %ld, file %ld, shmem %ld)", rss, anon, file, shmem);
        return text;
    }

    // Daisy and Waluigi in MP2's minigames (docs/characters.md). MP2 reads all of a character's things (models,
    // motions, pictures) as `dir << 16 | file`, the dir from its character table's row, and its DataRead finds a dir
    // through DataDirTbl, a table in RAM of each dir's offset from the file system's start. So each of the two has a dir
    // of their own, appended to MP2's ROM as it is loaded: a copy of Peach's dir (Daisy, who has Peach's skeleton, as
    // MP3 plays her) or Luigi's (Waluigi, the male one), every motion of it theirs, with its models and pictures MP3's
    // Daisy's or Waluigi's, as MP3's ROM holds them (MP2 reads the same FORM models, pictures and compressions). A
    // Daisy or Waluigi player still plays as an MP2 character no other player has (the stand-in, so every six-row table
    // stays valid), and for the minigame the stand-in's DataDirTbl entry is that dir and its row's scale MP3's, 1.0.
    // Both are put back when the minigame leaves.
    namespace guest_dirs {
        constexpr uint32_t MP2_FS = 0x41DD30, MP3_FS = 0x557E20; // each game's file system in its ROM
        constexpr gpr DATA_ROM_ADDR = addr(0x800D81C0);   // the file system's ROM address
        constexpr gpr DATA_DIR_TBL = addr(0x800D81C8);    // s32*, each dir's offset from it
        constexpr gpr DATA_FILE_ROM_ADDR = addr(0x800D81CC); // the dir DataDirInit read last (its file table kept)
        constexpr gpr CHARACTER_TABLE = addr(0x800CD43C); // 0x18 a row: dir << 16, models, scale (float, +0x10)
        constexpr int ROW_SIZE = 0x18, SCALE = 0x10;
        constexpr uint32_t ONE = 0x3F800000;              // 1.0f: MP3's Daisy's and Waluigi's scale
        constexpr uint32_t DIR_FILES = 236;               // a character's dir in MP2

        // MP2's file in the made-up dir, MP3's in the character's MP3 dir. MP2's models: 0xD1 high, 0xD2 medium, 0xD3
        // low, and ten more in pairs, low then high, with the same skeleton; its pictures 0xDE-0xEB (the faces table,
        // 0x800C9A70, is 0xDF-0xE8 of the dir). Daisy's MP3 dir has her fourteen in MP2's order; Waluigi's has nine, as
        // MP3's Luigi, whose match MP2's Luigi's 0xDE-0xE2, 0xE6, 0xE9-0xEB byte for byte: the five MP3 dropped are
        // taken from their neighbours.
        struct File { uint16_t mp2, mp3; };
        struct Guest {
            const char* name;
            int mp3_character;   // MP3's numbering: Waluigi 6, Daisy 7
            int source_dir;      // MP2's dir of the motions: Peach's 7, Luigi's 3
            int mp3_dir;         // MP3's: Waluigi 8, Daisy 9
            std::vector<File> files;
            std::vector<std::vector<uint8_t>> bytes; // MP3's files, taken while MP3 runs (boot_mp2)
            uint32_t dir = 0;    // the made-up dir, its offset from MP2's file system's start; 0 none
        };
        std::vector<File> files(uint16_t high, uint16_t medium, uint16_t low, std::initializer_list<uint16_t> pictures) {
            std::vector<File> out{ { 0xD1, high }, { 0xD2, medium }, { 0xD3, low } };
            for (uint16_t f = 0xD4; f <= 0xDD; f++) {
                out.push_back({ f, (f & 1) ? high : low });
            }
            uint16_t f = 0xDE;
            for (uint16_t picture : pictures) {
                out.push_back({ f++, picture });
            }
            return out;
        }
        Guest guests[] = {
            { "Waluigi", 6, 3, 8, files(0xA0, 0xA1, 0xA2,
                { 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA7, 0xA7, 0xA8, 0xA8, 0xA9, 0xA9, 0xAA, 0xAA, 0xAB }) },
            { "Daisy", 7, 7, 9, files(0x00, 0x01, 0x03,
                { 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27 }) },
        };

        uint32_t be32(std::span<const uint8_t> rom, size_t at) {
            return at + 4 <= rom.size() ?
                (uint32_t)rom[at] << 24 | (uint32_t)rom[at + 1] << 16 | (uint32_t)rom[at + 2] << 8 | rom[at + 3] : 0;
        }
        void put_be32(std::vector<uint8_t>& rom, size_t at, uint32_t value) {
            for (int i = 0; i < 4; i++) {
                rom[at + i] = (uint8_t)(value >> (24 - 8 * i));
            }
        }
        // A dir's place in a ROM, [start, end): up to the next dir, or the ROM's end. {0, 0} if there is none.
        std::pair<size_t, size_t> dir_range(std::span<const uint8_t> rom, uint32_t fs, int dir) {
            const uint32_t dirs = be32(rom, fs);
            if (dir < 0 || (uint32_t)dir >= dirs || dirs > 0x400) {
                return { 0, 0 };
            }
            const size_t start = fs + be32(rom, fs + 4 + 4 * dir);
            const size_t end = (uint32_t)dir + 1 < dirs ? fs + be32(rom, fs + 8 + 4 * dir) : rom.size();
            return start < end && end <= rom.size() ? std::pair{ start, end } : std::pair<size_t, size_t>{ 0, 0 };
        }
        // A file as the file system holds it (its decoded size, its compression, its data): up to the next file of its
        // dir, or the dir's end. Empty if there is none.
        std::vector<uint8_t> file_bytes(std::span<const uint8_t> rom, uint32_t fs, int dir, int file) {
            const auto [dir_start, dir_end] = dir_range(rom, fs, dir);
            const uint32_t count = be32(rom, dir_start);
            if (dir_end == 0 || (uint32_t)file >= count || dir_start + 4 + 4 * (size_t)count > dir_end) {
                return {};
            }
            const size_t start = dir_start + be32(rom, dir_start + 4 + 4 * file);
            size_t end = dir_end;
            for (uint32_t f = 0; f < count; f++) {
                const size_t other = dir_start + be32(rom, dir_start + 4 + 4 * f);
                if (other > start && other < end) {
                    end = other;
                }
            }
            if (start + 8 > end || be32(rom, start + 4) > 5) { // DecodeData's six kinds
                return {};
            }
            return std::vector<uint8_t>(rom.begin() + start, rom.begin() + end);
        }

        // On MP3's thread, MP3's ROM in place: their files.
        void take_mp3_files() {
            const std::span<const uint8_t> rom = recomp::get_rom();
            for (Guest& g : guests) {
                g.bytes.clear();
                for (const File& f : g.files) {
                    g.bytes.push_back(file_bytes(rom, MP3_FS, g.mp3_dir, f.mp3));
                }
            }
        }

        // MP2's ROM as it is loaded: their dirs after it.
        void append_dirs(std::vector<uint8_t>& rom) {
            for (Guest& g : guests) {
                g.dir = 0;
                const auto [source, source_end] = dir_range(rom, MP2_FS, g.source_dir);
                bool whole = source_end != 0 && be32(rom, source) == DIR_FILES && g.bytes.size() == g.files.size();
                for (const auto& bytes : g.bytes) {
                    whole = whole && !bytes.empty();
                }
                if (!whole) {
                    fprintf(stderr, "[combined] MP2: no dir for %s (a ROM not the US one?): the stand-in plays as itself\n",
                        g.name);
                    continue;
                }
                const std::vector<uint8_t> copy(rom.begin() + source, rom.begin() + source_end);
                rom.resize((rom.size() + 15) & ~(size_t)15);
                const size_t at = rom.size();
                rom.insert(rom.end(), copy.begin(), copy.end());
                for (size_t i = 0; i < g.files.size(); i++) {
                    rom.resize((rom.size() + 15) & ~(size_t)15);
                    put_be32(rom, at + 4 + 4 * g.files[i].mp2, (uint32_t)(rom.size() - at));
                    rom.insert(rom.end(), g.bytes[i].begin(), g.bytes[i].end());
                }
                g.dir = (uint32_t)(at - MP2_FS);
                g.bytes.clear();
                fprintf(stderr, "[combined] MP2: %s's dir at ROM 0x%zX, 0x%zX bytes\n", g.name, at, rom.size() - at);
            }
        }

        // DataDirInit keeps the last dir's file table, and reads another's when asked for a dir at another address:
        // one at none (not the file system's own, which it would free) makes it read the next one asked for.
        void forget_file_table(uint8_t* rdram) {
            if (MEM_W(0, DATA_FILE_ROM_ADDR) != MEM_W(0, DATA_ROM_ADDR)) {
                MEM_W(0, DATA_FILE_ROM_ADDR) = 0;
            }
        }

        struct Dressed { int dir; uint32_t entry; uint32_t scale; gpr row; };
        std::vector<Dressed> dressed;

        // MP2's character `stand_in` played by MP3's `character`: Daisy's or Waluigi's things for its dir.
        void dress(uint8_t* rdram, int stand_in, int character) {
            for (const Guest& g : guests) {
                if (g.mp3_character != character || g.dir == 0) {
                    continue;
                }
                const gpr row = CHARACTER_TABLE + stand_in * ROW_SIZE;
                const int dir = (int)((uint32_t)MEM_W(0, row) >> 16);
                const gpr table = (gpr)(int32_t)MEM_W(0, DATA_DIR_TBL);
                dressed.push_back({ dir, (uint32_t)MEM_W(dir * 4, table), (uint32_t)MEM_W(SCALE, row), row });
                MEM_W(dir * 4, table) = g.dir;
                MEM_W(SCALE, row) = ONE;
                forget_file_table(rdram);
                fprintf(stderr, "[combined] MP2's character %d (dir %d) is %s for this minigame\n", stand_in, dir, g.name);
            }
        }

        void undress(uint8_t* rdram) {
            const gpr table = (gpr)(int32_t)MEM_W(0, DATA_DIR_TBL);
            for (auto d = dressed.rbegin(); d != dressed.rend(); ++d) {
                MEM_W(d->dir * 4, table) = d->entry;
                MEM_W(SCALE, d->row) = d->scale;
            }
            if (!dressed.empty()) {
                forget_file_table(rdram);
            }
            dressed.clear();
        }
    }

    RspUcodeFunc* mp2_get_rsp_microcode(const OSTask* task) {
        if (task->t.type == M_AUDTASK) {
            return mp2_aspMain_run;
        }
        fprintf(stderr, "[combined] MP2: unknown task %" PRIu32 "\n", task->t.type);
        return nullptr;
    }

    // Slot 1's game, registered on its first switch, on its own start thread, with slot 1's tables in place.
    void register_mp2(uint8_t* rdram) {
        (void)rdram;
        mp2_register_overlays();
        mp2_register_patches();
        recomp::rsp::set_callbacks({ .get_rsp_microcode = mp2_get_rsp_microcode });

        const char* path = std::getenv("COMBINED_MP2_ROM");
        std::ifstream file(path != nullptr ? path : "marioparty2.us.z64", std::ios::binary);
        std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        if (rom.size() < 0x1000 || rom[0] != 0x80 || rom[1] != 0x37) {
            fprintf(stderr, "[combined] MP2's ROM (big-endian .z64) not found: COMBINED_MP2_ROM\n");
            std::exit(1);
        }
        guest_dirs::append_dirs(rom);
        recomp::set_rom_contents(std::move(rom));
    }

    // What crosses between the games, in neither's layout.
    struct Player {
        int group = 0;     // the team (1 vs 3: the one 0, the three 1; 2 vs 2: 0 and 1)
        int character = 0; // 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 DK (both games)
        int port = 0;
        bool computer = false;
        int difficulty = 0;
        int coins = 0;     // before the minigame
        int won = 0;       // won in the minigame (4P, 1 vs 3, 2 vs 2)
        int bonus = 0;     // 10 for a win (4P, 1 vs 3, 2 vs 2)
        int place = 0;     // 0 first (Battle)
    };
    struct Minigame {
        Kind kind = Kind::None;
        int id = 0;        // MP2's
        Player players[4];
        int pot = 0;       // Battle: the coins split
        int player = 0;    // Item: whose minigame; Duel: the challenger
        int opponent = 0;  // Duel
        int stake = 0;     // Duel: each one's coins
        Item item = Item::None; // Item: what the player won
        int winner = -1;   // Duel: -1 a draw
    };
    Minigame minigame;
    int landed = 0; // the MP2 minigame the roulette landed on, its ID, until MP3 leaves for it (0: MP3's)

    enum class Mp2 { Off, Booting, Parked, Playing };
    Mp2 mp2_state = Mp2::Off;
    long frames[ultramodern::slots::max_slots]{};
    std::chrono::steady_clock::time_point mark;
    long mark_frame = 0;

    double ms_since(std::chrono::steady_clock::time_point then) {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - then).count();
    }

    void switch_slot(uint8_t* rdram, int to, const char* why) {
        fprintf(stderr, "[combined] %.3f s: %s: switch %d -> %d at MP3 frame %ld, MP2 frame %ld, %s\n", seconds(), why,
            ultramodern::slots::active(), to, frames[0], frames[1], memory().c_str());
        recomp::slots::switch_to(rdram, to);
        fprintf(stderr, "[combined] %.3f s: back in %d, the switch back %" PRIu64 " us, %s\n", seconds(),
            ultramodern::slots::active(), recomp::slots::last_switch_us(), memory().c_str());
    }

    // MP2's own reading of the audio queue (its main.cpp's get_frames_remaining), from MP3's, while MP2 runs
    // (ultramodern::slots::set_frames_remaining): the frames queued less three retraces, and never more than one. MP2's
    // audio manager makes each buffer a retrace's frames less this, so it keeps about two retraces more queued than
    // with MP3's, which left it 7 ms: every stall of its audio thread longer than that played silence.
    size_t mp2_frames_remaining() {
        const size_t retrace = ultramodern::slots::audio_frequency() / 60;
        const size_t queued_less_one = get_frames_remaining();
        const size_t remaining = queued_less_one > 2 * retrace ? queued_less_one - 2 * retrace : 0;
        return remaining < retrace ? remaining : retrace;
    }

    void boot_mp2(uint8_t* rdram) {
        static recomp::GameEntry entry{
            .rom_hash = 0xd2dbfb3b4d7a5e81ULL,
            .internal_name = "MarioParty2",
            .display_name = "Mario Party 2",
            .game_id = mp2_game_id,
            .mod_game_id = "marioparty2",
            .save_type = recomp::SaveType::Eep4k,
            .is_enabled = false,
            .entrypoint_address = mp2_get_entrypoint_address(),
            .entrypoint = mp2_recomp_entrypoint,
        };
        recomp::register_game(entry);
        guest_dirs::take_mp3_files();
        recomp::slots::set_slot_game(1, mp2_game_id, register_mp2);
        ultramodern::slots::set_frames_remaining(1, mp2_frames_remaining);
        mp2_state = Mp2::Booting;
        mark = std::chrono::steady_clock::now();
        switch_slot(rdram, 1, "MP2's boot");
    }

    void frame_hook(uint8_t* rdram) {
        const int slot = ultramodern::slots::active();
        frames[slot]++;
        static const bool enabled = env_or("COMBINED_MP2", 1) != 0;
        if (slot == 0 && mp2_state == Mp2::Off && enabled) {
            boot_mp2(rdram);
        }
    }

    const bool hooked = [] {
        ultramodern::slots::set_frame_hook(frame_hook);
        return true;
    }();

    long pools() {
        static const long mode = env_or("COMBINED_MP2", 1);
        return mode;
    }

    void set_flag(uint8_t* rdram, gpr flags, int flag, bool on) {
        const uint8_t bit = 1 << (flag % 8);
        uint8_t& byte = (uint8_t&)MEM_B(flag / 8, flags);
        byte = on ? (byte | bit) : (byte & ~bit);
    }
}

// The roulette's natives (mp3-patches/roulette.c). combined_roulette_mp2(): its pools' MP2 part, 0 none, 1 MP2's with
// MP3's, 2 MP2's alone (COMBINED_MP2), none while MP2 is not there to play them.
extern "C" void combined_roulette_mp2(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = mp2_state == Mp2::Off ? 0 : pools();
}

// combined_roulette_landed(id): the minigame it landed on, its MP2 ID, or 0 for MP3's.
extern "C" void combined_roulette_landed(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    landed = (int32_t)ctx->r4;
    if (landed != 0) {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on MP2's minigame 0x%02X\n", seconds(), landed);
    } else {
        fprintf(stderr, "[combined] %.3f s: the roulette landed on one of MP3's\n", seconds());
    }
}

// MP2's omOvlGotoEx, at its start (its survey hook, renamed by tools/build.sh): where MP2 waits between minigames.
extern "C" void mp2_goto_hook(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    mp2_survey_goto(rdram, overlay, event, stat);
    const int32_t to = (int32_t)*overlay;
    const int32_t from = (int32_t)MEM_W(0, mp2::OMOVL);
    static int32_t playing = -1; // the minigame's overlay
    if (mp2_state == Mp2::Booting) {
        fprintf(stderr, "[combined] %.3f s: MP2 booted in %.1f ms, %ld frames, its first trip to 0x%02X: parked there\n",
            seconds(), ms_since(mark), frames[1], to);
    }
    else if (mp2_state == Mp2::Playing && from == playing) {
        guest_dirs::undress(rdram);
        // Its outcome, as MP2's own board would read it: a Battle's places and an Item minigame's item are in
        // coins_mg_bonus, the Battle's results (0x6F) not yet run; a Duel's winner is the duel's own.
        for (int i = 0; i < 4; i++) {
            const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
            Player& p = minigame.players[i];
            p.won = (int16_t)MEM_H(mp2::COINS_MG, player);
            p.bonus = (int16_t)MEM_H(mp2::COINS_MG_BONUS, player);
            p.place = p.bonus;
        }
        if (minigame.kind == Kind::Item) {
            const int item = minigame.players[minigame.player].bonus;
            minigame.item = item >= 0 && item < (int)Item::Count ? (Item)item : Item::None;
        }
        if (minigame.kind == Kind::Duel) {
            const int winner = (int32_t)MEM_W(0, mp2::DUEL_WINNER);
            minigame.winner = winner == minigame.player || winner == minigame.opponent ? winner : -1;
        }
        fprintf(stderr, "[combined] %.3f s: MP2's %s minigame %d (overlay 0x%02X) over after %.1f s, %ld frames, on to"
            " 0x%02X: coins %d+%d %d+%d %d+%d %d+%d, item %d, winner %d (loser %d)\n", seconds(),
            kind_names[(int)minigame.kind], minigame.id, from, ms_since(mark) / 1000, frames[1] - mark_frame, to,
            minigame.players[0].won, minigame.players[0].bonus, minigame.players[1].won, minigame.players[1].bonus,
            minigame.players[2].won, minigame.players[2].bonus, minigame.players[3].won, minigame.players[3].bonus,
            (int)minigame.item, (int32_t)MEM_W(0, mp2::DUEL_WINNER), (int32_t)MEM_W(0, mp2::DUEL_LOSER));
    }
    else {
        return;
    }

    mp2_state = Mp2::Parked;
    switch_slot(rdram, 0, "MP2 parked");

    // MP3 asked for a minigame: this trip goes to it instead, with MP3's players, as MP2's board would.
    mp2_state = Mp2::Playing;
    const double resumed_ms = ms_since(mark); // since MP3 asked
    mark = std::chrono::steady_clock::now();
    mark_frame = frames[1];
    // MP2's minigame of the kind MP3 asked for: COMBINED_MP2_MINIGAME's when it is one, else the kind's own.
    auto row = [&](int id) { return mp2::MINIGAME_TABLE + (id - 1) * mp2::MINIGAME_SIZE; };
    if (minigame.id < 1 || minigame.id > 0x60 || mp2::kind(MEM_B(4, row(minigame.id))) != minigame.kind) {
        minigame.id = mp2::default_minigame(minigame.kind);
    }
    playing = (int32_t)MEM_W(0, row(minigame.id));

    bool taken[mp2::CHARACTERS]{};
    for (const Player& p : minigame.players) {
        if (p.character < mp2::CHARACTERS) {
            taken[p.character] = true;
        }
    }
    for (int i = 0; i < 4; i++) {
        const Player& p = minigame.players[i];
        int character = p.character;
        // MP3's own two (Waluigi, Daisy), MP2 has not: a character of MP2's no other player has.
        for (int c = 0; character >= mp2::CHARACTERS && c < mp2::CHARACTERS; c++) {
            if (!taken[c]) {
                taken[c] = true;
                character = c;
                guest_dirs::dress(rdram, c, p.character);
            }
        }
        const gpr player = mp2::PLAYERS + i * mp2::PLAYER_SIZE;
        MEM_B(mp2::GROUP, player) = p.group;
        MEM_B(mp2::CPU_DIFFICULTY, player) = p.difficulty;
        MEM_B(mp2::PORT, player) = p.port;
        MEM_B(mp2::CHARACTER, player) = character;
        MEM_H(mp2::FLAGS, player) = (MEM_H(mp2::FLAGS, player) & ~1) | (p.computer ? 1 : 0);
        MEM_H(mp2::COINS, player) = (int16_t)p.coins;
        MEM_H(mp2::COINS_MG, player) = 0;
        MEM_H(mp2::COINS_MG_BONUS, player) = 0;
        MEM_B(mp2::ITEM, player) = (uint8_t)-1;
    }
    MEM_H(0, mp2::MINIGAME_INDEX) = (int16_t)minigame.id;
    MEM_B(0, mp2::SKIP_EXPLANATION) = 0;
    set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_NO_RESULTS, false);
    set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_NO_RESULTS_2, false);
    *event = 0;
    switch (minigame.kind) {
    case Kind::Battle:
        MEM_H(0, mp2::BATTLE_POT) = (int16_t)minigame.pot;
        break;
    case Kind::Item:
        // Its explanation makes the teams: the player alone.
        MEM_H(0, mp2::CURRENT_PLAYER) = (int16_t)minigame.player;
        break;
    case Kind::Duel:
        // Not by its explanation, which plays player 1 against all three: by the duel, as MP2's board starts it,
        // the challenger's pick of the one opponent.
        MEM_H(0, mp2::CURRENT_PLAYER) = (int16_t)minigame.player;
        MEM_H(0, mp2::CURRENT_BOARD) = (int16_t)(minigame.id - mp2::DUEL_FIRST);
        MEM_H(0, mp2::DUEL_CHALLENGER) = (int16_t)(1 << minigame.player);
        MEM_H(0, mp2::DUEL_OPPONENTS) = (int16_t)(1 << minigame.opponent);
        // MP3's board takes and pays the stake: the duel without a wager of its own.
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_DUEL_WAGER, false);
        set_flag(rdram, mp2::FLAGS_ARRAY, mp2::FLAG_DEBUG, false);
        // Not every duel sets these before it is decided: one that ends without (a reset's way out) is a draw.
        MEM_W(0, mp2::DUEL_WINNER) = -1;
        MEM_W(0, mp2::DUEL_LOSER) = -1;
        *overlay = playing;
        *stat = mp2::DUEL_STAT;
        break;
    default:
        break;
    }
    if (minigame.kind != Kind::Duel) {
        *overlay = mp2::explanation(minigame.id);
        *stat = mp2::EXPLANATION_STAT;
    }
    fprintf(stderr, "[combined] %.3f s: MP2 resumed %.1f ms after MP3 asked, for its %s minigame 0x%02X (overlay 0x%02X), to"
        " 0x%02X\n", seconds(), resumed_ms, kind_names[(int)minigame.kind], minigame.id, playing, (int)*overlay);
}

namespace {
    // MP3's omOvlReturnEx(1) from the instructions: back to the overlay that called them, the board's boardcall.
    void mp3_return(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
        int16_t index = (int16_t)MEM_H(0, mp3::OMOVLHISIDX) - 1;
        if (index < 0) {
            index = 0;
        }
        MEM_H(0, mp3::OMOVLHISIDX) = index;
        const gpr entry = mp3::OMOVLHIS + index * mp3::OMOVLHIS_SIZE;
        *overlay = (int32_t)MEM_W(0, entry);
        *event = (int16_t)MEM_H(4, entry);
        *stat = (uint16_t)MEM_H(6, entry);
    }

    // The kind MP3's minigame is, when its teams are that kind's: a board's own event (a Game Guy's or Bowser's, one
    // player against the rest) makes its own teams, whatever the minigame's type, and MP3 pays by the type, so a
    // minigame whose teams are not its type's stays MP3's own. A Duel of Duel mode (its own 0x73) stays MP3's too.
    Kind mp3_kind(uint8_t* rdram, int type) {
        int groups[4];
        int team_sizes[4] = {};
        for (int i = 0; i < 4; i++) {
            groups[i] = MEM_B(mp3::GROUP, mp3::PLAYERS + i * mp3::PLAYER_SIZE) & 3;
            team_sizes[groups[i]]++;
        }
        int alone = 0, pairs = 0, threes = 0;
        for (int size : team_sizes) {
            alone += size == 1;
            pairs += size == 2;
            threes += size == 3;
        }
        const int current = (int8_t)MEM_B(0, mp3::CURRENT_PLAYER);
        const int opponent = (int16_t)MEM_H(0, mp3::DUEL_OPPONENT);
        switch (const Kind kind = mp3::kind(type)) {
        case Kind::FourPlayer:
            return alone == 4 ? kind : Kind::None;
        case Kind::OneVsThree:
            return threes == 1 ? kind : Kind::None;
        case Kind::TwoVsTwo:
            return pairs == 2 ? kind : Kind::None;
        case Kind::Battle:
            return kind;
        case Kind::Item:
            // The player alone (0), the others watching (1).
            if (current < 0 || current > 3) {
                return Kind::None;
            }
            for (int i = 0; i < 4; i++) {
                if (groups[i] != (i == current ? 0 : 1)) {
                    return Kind::None;
                }
            }
            return kind;
        case Kind::Duel:
            // The challenger (0) and the one picked (1), the others watching (2), in a party.
            if ((MEM_B(0, mp3::PLAY_MODE) & 2) != 0 || current < 0 || current > 3 || opponent < 0 || opponent > 3 ||
                opponent == current) {
                return Kind::None;
            }
            for (int i = 0; i < 4; i++) {
                if (groups[i] != (i == current ? 0 : i == opponent ? 1 : 2)) {
                    return Kind::None;
                }
            }
            return kind;
        default:
            return Kind::None;
        }
    }
}

// MP3's omOvlGotoEx, at its start (its survey hook, by the linker's --wrap): where a board's minigame goes to MP2.
extern "C" void __wrap_mp_survey_goto(uint8_t* rdram, gpr* overlay, gpr* event, gpr* stat) {
    __real_mp_survey_goto(rdram, overlay, event, stat);
    if ((int32_t)*overlay != mp3::INSTRUCTIONS || (int32_t)MEM_W(0, mp3::OMOVL) != mp3::BOARDCALL) {
        return;
    }
    const int index = (int8_t)MEM_B(0, mp3::MINIGAME_INDEX);
    const int type = index >= 1 ? MEM_B((index - 1) * mp3::MINIGAME_SIZE, mp3::MINIGAME_TABLE) : -1;
    const Kind kind = mp3_kind(rdram, type);
    // A 4-player, 1 vs 3 or 2 vs 2 minigame is MP2's when the roulette landed on one of MP2's, MP3's first of the kind
    // standing in for it as the minigame_index; a Battle, Item or Duel always is.
    const bool pooled = kind == Kind::FourPlayer || kind == Kind::OneVsThree || kind == Kind::TwoVsTwo;
    const int id = landed;
    landed = 0;
    if (kind == Kind::None || (pooled && id == 0) || mp2_state != Mp2::Parked) {
        fprintf(stderr, "[combined] %.3f s: MP3's minigame 0x%02X, of type %d%s: MP3's own, %s\n", seconds(), index, type,
            id != 0 ? ", MP2's landed on but its teams or MP2 not there" : "", memory().c_str());
        return;
    }

    minigame = Minigame{
        .kind = kind,
        .id = pooled ? id : (int)env_or("COMBINED_MP2_MINIGAME", 0),
        .pot = (int16_t)MEM_H(0, mp3::BATTLE_POT),
        .player = (int8_t)MEM_B(0, mp3::CURRENT_PLAYER),
        .opponent = (int16_t)MEM_H(0, mp3::DUEL_OPPONENT),
        .stake = (int16_t)MEM_H(0, mp3::DUEL_STAKE),
    };
    for (int i = 0; i < 4; i++) {
        const gpr player = mp3::PLAYERS + i * mp3::PLAYER_SIZE;
        minigame.players[i] = Player{
            .group = MEM_B(mp3::GROUP, player),
            .character = MEM_B(mp3::CHR, player),
            .port = MEM_B(mp3::PORT, player),
            .computer = (MEM_B(mp3::STAT, player) & 1) != 0,
            .difficulty = MEM_B(mp3::CPU_DIFFICULTY, player),
            .coins = (int16_t)MEM_H(mp3::COIN, player),
        };
    }
    fprintf(stderr, "[combined] %.3f s: MP3's %s minigame 0x%02X (type %d) -> MP2's 0x%02X; teams %d%d%d%d, characters"
        " %d %d %d %d, computers %d%d%d%d, player %d, opponent %d, pot %d, stake %d\n", seconds(), kind_names[(int)kind],
        index, type, minigame.id, minigame.players[0].group, minigame.players[1].group, minigame.players[2].group,
        minigame.players[3].group, minigame.players[0].character, minigame.players[1].character,
        minigame.players[2].character, minigame.players[3].character, minigame.players[0].computer,
        minigame.players[1].computer, minigame.players[2].computer, minigame.players[3].computer, minigame.player,
        minigame.opponent, minigame.pot, minigame.stake);

    mark = std::chrono::steady_clock::now();
    switch_slot(rdram, 1, "MP3's minigame");

    // Back with its outcome, as MP3's own minigame of the kind leaves it, and on to what follows that one.
    for (int i = 0; i < 4; i++) {
        const gpr player = mp3::PLAYERS + i * mp3::PLAYER_SIZE;
        const Player& p = minigame.players[i];
        switch (kind) {
        case Kind::Battle:
            // Its results split the pot by the places.
            MEM_H(mp3::GAME_COIN, player) = 0;
            MEM_H(mp3::BONUS_COIN, player) = (int16_t)(p.place >= 0 && p.place <= 3 ? p.place : 3);
            break;
        case Kind::Item:
            // The board gives the player the item in their bonusCoin, -1 none.
            if (i == minigame.player) {
                MEM_H(mp3::GAME_COIN, player) = 0;
                MEM_H(mp3::BONUS_COIN, player) =
                    minigame.item == Item::None ? -1 : mp3::ITEMS[(int)minigame.item];
            }
            break;
        case Kind::Duel:
            // The board pays the stakes to the one whose bonusCoin is 10; neither's, a draw, gives them back.
            MEM_H(mp3::GAME_COIN, player) = 0;
            MEM_H(mp3::BONUS_COIN, player) = i == minigame.winner ? mp3::DUEL_WIN : 0;
            break;
        default:
            // Its results add them to their coins.
            MEM_H(mp3::GAME_COIN, player) = (int16_t)p.won;
            MEM_H(mp3::BONUS_COIN, player) = (int16_t)p.bonus;
            break;
        }
        fprintf(stderr, "[combined] MP3's player %d: %d coins, gameCoin %d, bonusCoin %d\n", i + 1,
            (int16_t)MEM_H(mp3::COIN, player), (int16_t)MEM_H(mp3::GAME_COIN, player),
            (int16_t)MEM_H(mp3::BONUS_COIN, player));
    }
    switch (kind) {
    case Kind::Battle:
        *overlay = mp3::BATTLE_RESULTS;
        *event = 0;
        *stat = mp3::RESULTS_STAT;
        break;
    case Kind::Item:
    case Kind::Duel:
        mp3_return(rdram, overlay, event, stat);
        break;
    default:
        *overlay = mp3::RESULTS;
        *event = 0;
        *stat = mp3::RESULTS_STAT;
        break;
    }
    fprintf(stderr, "[combined] %.3f s: MP3 on to 0x%02X (event %d, stat 0x%X)\n", seconds(), (int)*overlay, (int)*event,
        (int)*stat);
}
