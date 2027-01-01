// The extra characters (src/extra_characters.h) on MP3's character select and in the party that is playing, and the
// select's bar for what is the whole party's (mp3-patches/extra_squares.c, mp3-patches/select_bar.c). They plug into what
// MP3 has for its skins (lib/mario-party-3-recomp's src/game/character_mods.h, set_more): the files and the text the game
// reads are made over here for the extra ones, and the parties that have some are kept in the same character_skins.txt.
//
// An online match has the game's own characters, as it has no skins (character_mods.cpp says why): on() is false there.
#include <algorithm>
#include <array>
#include <cctype>
#include <map>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <vector>

#include "recomp.h"
#include "librecomp/game.hpp"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/rewind_keep.h"
#include "../lib/mario-party-3-recomp/src/game/character_mods.h"
#include "../lib/mario-party-3-recomp/src/game/rom_files.h"
#include "../lib/mario-party-3-recomp/src/game/select_labels.h"
#include "bank.h"
#include "party_extras.h"
#include "select_extras.h"

namespace {
    namespace mods = mp3_character_mods;

    constexpr gpr SAVE_PLACE = (gpr)(int32_t)0x800A1E81; // which of the cartridge's saves is played
    constexpr gpr PLAYERS_CHARACTER = (gpr)(int32_t)0x800D110B; // the first player's (GwPlayer's chr)
    constexpr int PLAYER_SIZE = 0x38;
    constexpr uint32_t SIGN_NAMES = 0xA2010; // the table of the eight's names on the signs, in the game's file

    // The extra characters of the party that is playing, by the character each one plays as, and those of the parties that
    // were started, by their save's place and which characters they have (a bit each).
    constexpr mp3_extra::Plays NO_EXTRAS = {-1, -1, -1, -1, -1, -1, -1, -1};
    mp3_extra::Plays extra_of = NO_EXTRAS;
    std::map<std::pair<int, int>, mp3_extra::Plays> parties;
    std::array<int, 4> look_of{}; // on the character select, which of its characters each extra square is
    mods::Records sign_original; // the game's own bytes, where the extra characters' names have written
    std::map<std::string, uint32_t> made; // the places already made, by what they were made from

    // How many extra squares there are, and the character one of them is now, -1 for no such square.
    int square_count() {
        return int(std::min(mp3_extra::squares().size(), look_of.size()));
    }
    int extra_at(int square) {
        return square < 0 || square >= square_count() ? -1 : mp3_extra::squares()[square][look_of[square]];
    }

    // text into the game's memory at to, at most room bytes with the zero that ends it.
    void put_text(uint8_t* rdram, gpr to, const std::string& s, size_t room) {
        size_t n = std::min(s.size(), room - 1);
        for (size_t i = 0; i < n; i++) MEM_B(i, to) = s[i];
        MEM_B(n, to) = 0;
    }

    // The party's place in parties: its save's place on the cartridge, and its four characters.
    template <typename Character>
    std::pair<int, int> party(uint8_t* rdram, Character character) {
        int characters = 0;
        for (int i = 0; i < 4; i++) characters |= 1 << (character(i) & 7);
        return {MEM_B(0, SAVE_PLACE), characters};
    }

    // The place of a file made for the extra characters who play, 0 for the game's own.
    uint32_t file_for(const mp3_extra::Plays& plays, uint32_t dir, uint32_t file) {
        std::string key;
        for (int c = 0; c < 8; c++) {
            if (plays[c] >= 0 && mp3_extra::shows(c, dir, file))
                key += " " + std::to_string(c) + "=" + std::to_string(plays[c]);
        }
        if (key.empty()) return 0;
        auto [it, isnew] = made.try_emplace("file " + std::to_string(dir) + "/" + std::to_string(file) + key, 0);
        if (isnew) {
            std::vector<uint8_t> data = mp3_extra::make(recomp::get_rom(), plays, dir, file);
            if (!data.empty()) it->second = mods::give(std::move(data));
        }
        return it->second;
    }

    uint32_t party_file(uint32_t dir, uint32_t file) {
        return file_for(extra_of, dir, file);
    }

    // The same for a group of text, by its language's place, with their names: from the one at `place`, 0 for the game's.
    uint32_t party_text(uint32_t strings, uint32_t group, uint32_t place) {
        if (extra_of == NO_EXTRAS) return place;
        std::string key = "names " + std::to_string(strings) + "/" + std::to_string(group) + " " + std::to_string(place);
        for (int e : extra_of) key += " " + std::to_string(e);
        auto [it, isnew] = made.try_emplace(key, place);
        if (isnew) {
            const std::vector<uint8_t>* given = place == 0 ? nullptr : mods::given(place);
            std::vector<uint8_t> data = mp3_extra::with_names(
                given ? *given : mp3::read_text(recomp::get_rom(), strings, group), extra_of);
            if (!data.empty()) it->second = mods::give(std::move(data));
        }
        return it->second;
    }

    void undo(uint8_t* rdram) {
        mods::write_back(rdram, sign_original);
    }

    void reset() {
        extra_of = NO_EXTRAS;
        look_of = {};
    }

    void save(std::ostream& to) {
        for (const auto& [party, plays] : parties) {
            to << "party " << party.first << " " << party.second;
            for (int e : plays) to << " " << e;
            to << "\n";
        }
    }

    bool load(const std::string& text) {
        if (!text.starts_with("party ")) return false;
        std::istringstream line(text.substr(6));
        std::pair<int, int> party;
        mp3_extra::Plays plays;
        line >> party.first >> party.second;
        for (int& e : plays) line >> e;
        bool good = !line.fail();
        for (int e : plays) good = good && e >= -1 && e < mp3_extra::Count;
        if (good) parties[party] = plays;
        return true;
    }

    // Who plays goes back with a rewind and a loaded state (the engine's rewind_keep.h), beside MP3's skins.
    class KeptExtras final : public mp_rewind::Kept {
    public:
        std::shared_ptr<const void> copy() const override {
            if (last == nullptr || *last != now()) last = std::make_shared<const Chosen>(now());
            return last;
        }

        void put_back(const void* copy) override {
            const Chosen& then = *static_cast<const Chosen*>(copy);
            extra_of = then.extras;
            look_of = then.looks;
            if (then.shown != party_extras::on()) party_extras::set(then.shown);
        }

    private:
        struct Chosen {
            mp3_extra::Plays extras;
            std::array<int, 4> looks;
            bool shown;
            bool operator==(const Chosen&) const = default;
        };
        static Chosen now() {
            return {extra_of, look_of, party_extras::on()};
        }
        mutable std::shared_ptr<const Chosen> last;
    };
    KeptExtras kept_extras;
}

void combined_select_extras::offer() {
    mods::set_more({ undo, reset, party_file, party_text, save, load });
}

mp3_extra::Plays combined_select_extras::playing() {
    return mods::on() ? extra_of : NO_EXTRAS;
}

// s32 combined_board_outfit(s32 step): the outfit the whole party wears, after the next one (step 1) or the one before
// (-1) is put on, from 0, -1 for none and -2 when there is none to choose. After the last comes none.
extern "C" void combined_board_outfit(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int step = int(ctx->r4), count = combined_bank::party_outfits() + 1;
    ctx->r2 = gpr(int64_t(-2));
    if (count < 2) return;
    if (step) combined_bank::party_wear((combined_bank::party_outfit() + count + (step < 0 ? -1 : 1)) % count);
    ctx->r2 = gpr(int64_t(combined_bank::party_outfit() - 1));
}

// s32 combined_select_label(s32 kind, s32 what): as MP3's mp3_label, the next picture the game reads is one of the
// select's, until mp3_label is told -1. 0 is the word for an extra character that is experimental, `what` its square, and
// then come the pieces of the bar over the panel (mp3-patches/select_bar.c): its frame's left side, middle and right side,
// for `what` lines, the Start button, the title of the party's outfit and its name, whose picture is as wide for each of
// them, the title of the new characters, the word when any of them is experimental, and On (`what` 1) or Off. Gives how
// wide it is in its own pixels, 0 when there is none.
extern "C" void combined_select_label(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    static std::map<std::string, std::pair<uint32_t, int>> labels; // place and width
    const int kind = int(ctx->r4), what = int(ctx->r5) & 7;
    enum { EXPERIMENTAL, LEFT, MIDDLE, RIGHT, START, PARTY_TITLE, PARTY_NAME, NEW_TITLE, NEW_EXPERIMENTAL, STATE, KINDS };
    mods::show(0);
    ctx->r2 = 0;
    const int outfits = combined_bank::party_outfits();
    if (kind < 0 || kind >= KINDS || ((kind == PARTY_TITLE || kind == PARTY_NAME) && outfits <= 0)) return;
    if (kind == EXPERIMENTAL && (extra_at(what) < 0 || !mp3_extra::experimental(extra_at(what)))) return;
    if (kind == NEW_EXPERIMENTAL) {
        bool any = false;
        for (const std::vector<int>& square : mp3_extra::squares()) {
            any = any || std::any_of(square.begin(), square.end(), mp3_extra::experimental);
        }
        if (!any) return;
    }
    std::string name, key = std::to_string(kind) + " ";
    std::vector<std::string> names;
    if (kind == PARTY_NAME) {
        for (int i = 0; i <= outfits; i++) {
            key += names.emplace_back(combined_bank::party_outfit_name(i)) + "/";
        }
        name = names[std::clamp(combined_bank::party_outfit(), 0, outfits)];
    } else if ((kind >= LEFT && kind <= RIGHT) || kind == STATE) {
        key += std::to_string(what);
    }
    auto [it, isnew] = labels.try_emplace(key + name);
    if (isnew) {
        std::span<const uint8_t> rom = recomp::get_rom();
        mp3::Label l;
        switch (kind) {
            case START: l = mp3::button_label(rom, mp3::Button::Start); break;
            case LEFT: l = mp3::frame_label(rom, mp3::Part::Left, what); break;
            case MIDDLE: l = mp3::frame_label(rom, mp3::Part::Middle, what); break;
            case RIGHT: l = mp3::frame_label(rom, mp3::Part::Right, what); break;
            case PARTY_TITLE: l = mp3::bar_label(rom, "Board Outfits:"); break;
            case PARTY_NAME: l = mp3::bar_label(rom, name, names); break;
            case NEW_TITLE: l = mp3::bar_label(rom, "New Characters"); break;
            case STATE: l = mp3::state_label(rom, what != 0); break;
            default: l = mp3::words_label(rom, "", "Experimental"); break;
        }
        if (!l.file.empty()) it->second = {mods::give(std::move(l.file)), l.width};
    }
    mods::show(it->second.first);
    ctx->r2 = it->second.second;
}

// s32 combined_new_characters(s32 set): whether the character select of a party and of the Mini-Game Room shows the extra
// squares, after `set` when that is 0 or 1. -1 when there are none to show.
extern "C" void combined_new_characters(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int set = int(ctx->r4);
    ctx->r2 = gpr(int64_t(-1));
    if (!mods::on() || square_count() == 0) return;
    if (set >= 0) party_extras::set(set != 0);
    ctx->r2 = party_extras::on();
}

// s32 combined_extras(void): how many extra squares such a select can have.
extern "C" void combined_extras(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = mods::on() ? square_count() : 0;
}

// s32 combined_extra_portrait(s32 square, s32 dim): Mario's portrait on the character select, its number for the game to
// read, which is that of the character on the extra square until this is told -1.
extern "C" void combined_extra_portrait(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int extra = extra_at(int(ctx->r4));
    const uint32_t picture = ctx->r5 ? 0x140014 : 0x130036;
    uint32_t place = 0;
    if (extra >= 0 && mods::on()) {
        mp3_extra::Plays one = NO_EXTRAS;
        one[0] = extra;
        place = file_for(one, picture >> 16, picture & 0xFFFF);
    }
    mods::show(place);
    ctx->r2 = picture;
}

// s32 combined_extra_name(s32 square, char* name, char* description): how many characters the extra square can be, and the
// one it is: its name (24 bytes) and description (80), each unless null.
extern "C" void combined_extra_name(uint8_t* rdram, recomp_context* ctx) {
    const int square = int(ctx->r4), extra = extra_at(square);
    const gpr name = ctx->r5, description = ctx->r6;
    ctx->r2 = extra < 0 ? 0 : int(mp3_extra::squares()[square].size());
    if (extra < 0) return;
    if (name) put_text(rdram, name, mp3_extra::name(extra), 24);
    if (description) put_text(rdram, description, mp3_extra::description(extra), 80);
}

// s32 combined_extra_step(s32 square): the extra square's next character; 1 when it changed.
extern "C" void combined_extra_step(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    const int square = int(ctx->r4);
    ctx->r2 = 0;
    if (!mods::on() || extra_at(square) < 0) return;
    const int count = int(mp3_extra::squares()[square].size());
    look_of[square] = (look_of[square] + 1) % count;
    ctx->r2 = count > 1;
}

// s32 combined_extra_voice(s32 id, s32* pitch): the sound effect to play for the game's sound effect id, an extra
// character's own voice for a line of the one it plays as, and its pitch as func_80007BD4_main's.
extern "C" void combined_extra_voice(uint8_t* rdram, recomp_context* ctx) {
    const gpr pitch = ctx->r5;
    const mp3_extra::Voice voice = mp3_extra::voice(combined_select_extras::playing(), int(ctx->r4));
    MEM_W(0, pitch) = voice.pitch;
    ctx->r2 = voice.id;
}

// s32 combined_extra_pick(s32 square): the sound effect as the character on the extra square is picked, its own laugh
// where the eight have theirs.
extern "C" void combined_extra_pick(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    mp3_extra::Plays picked = NO_EXTRAS;
    picked[0] = extra_at(int(ctx->r4));
    ctx->r2 = mp3_extra::voice(picked, mp3_extra::LAUGH + 1).id;
}

// void combined_extras_play(u8* characters, s32 cancelled, s32 kept): the four players' characters as picked. One from 8 on
// is the extra square's, and becomes that of the eight its character plays as, one that nobody has. Four can always be:
// there are four players, and at most three have others. `kept`: a party's, whose save is gone on with. The Mini-Game
// Room's are for the room alone, and a saved party of the same four keeps its own.
extern "C" void combined_extras_play(uint8_t* rdram, recomp_context* ctx) {
    const gpr characters = ctx->r4;
    const bool cancelled = ctx->r5 != 0, kept = ctx->r6 != 0;
    bool taken[8] = {};
    uint32_t theirs = 0; // the characters they play as, who wear no skin
    extra_of = NO_EXTRAS;
    for (int i = 0; i < 4; i++) {
        const int c = MEM_BU(i, characters);
        if (c < 8) taken[c] = true;
    }
    for (int i = 0; i < 4; i++) {
        const int extra = extra_at(MEM_BU(i, characters) - 8);
        if (extra < 0) continue;
        for (int c : mp3_extra::PLAYS_AS) {
            if (taken[c]) continue;
            taken[c] = true;
            theirs |= 1u << c;
            MEM_B(i, characters) = int8_t(c);
            if (!cancelled) extra_of[c] = extra;
            break;
        }
    }
    if (cancelled) return;
    if (kept) {
        const auto key = party(rdram, [&](int i) { return MEM_BU(i, characters); });
        if (extra_of == NO_EXTRAS) parties.erase(key); else parties[key] = extra_of;
    }
    mods::take_off(rdram, theirs); // and saves the party
}

// void combined_sign_names(char (*names)[16], s32 type): the signs' names of the extra characters, written there and
// pointed to from the game's table, in capitals. The game's have a space on both sides; one too long for the screen with
// them has none. A sign of two, three or four winners has room for WALUIGI beside another name: there it is BABY B, as on
// MP1's and MP2's.
extern "C" void combined_sign_names(uint8_t* rdram, recomp_context* ctx) {
    mods::write_back(rdram, sign_original);
    if (!mods::on()) return;
    mods::Records changes;
    const int type = int(ctx->r5);
    const bool many = type == 0x1E || type == 0x22 || type == 0x23;
    for (int c = 0; c < 8; c++) {
        if (extra_of[c] < 0) continue;
        std::string name = mp3_extra::name(extra_of[c]);
        for (char& l : name) l = char(std::toupper(static_cast<unsigned char>(l)));
        if (many && name.size() > 8) name.resize(name.find(' ') + 2);
        if (name.size() < 10) name = " " + name + " ";
        const gpr at = ctx->r4 + 16 * c;
        put_text(rdram, at, name, 16);
        const uint32_t v = uint32_t(at);
        changes.emplace_back(SIGN_NAMES + 4 * c,
            std::vector<uint8_t>{uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)});
    }
    mods::write(rdram, changes, sign_original);
}

// s32 combined_wide_text(const char* text, char* named): whether a text in wide letters (Shift JIS, two bytes each) begins
// with the name of a character an extra one plays as, and the text (64 bytes) with the extra one's.
extern "C" void combined_wide_text(uint8_t* rdram, recomp_context* ctx) {
    const gpr from = ctx->r4;
    ctx->r2 = 0;
    if (!mods::on() || extra_of == NO_EXTRAS) return;
    std::string text;
    while (text.size() < 63 && MEM_BU(int(text.size()), from)) text += char(MEM_BU(int(text.size()), from));
    const std::string named = mp3_extra::with_wide_name(text, extra_of);
    if (named.empty()) return;
    put_text(rdram, ctx->r5, named, 64);
    ctx->r2 = 1;
}

// mp3-patches/hooks.toml's hook where a party's winner is counted: whether character chr is an extra one's place.
extern "C" int combined_extra_in_place(int chr) {
    return chr >= 0 && chr < 8 && combined_select_extras::playing()[chr] >= 0;
}

// Its hooks where the mode select reads a saved party: the extra characters it was started with.
extern "C" void combined_extras_continue(uint8_t* rdram) {
    if (!mods::on()) return;
    auto it = parties.find(party(rdram, [&](int i) { return MEM_BU(PLAYER_SIZE * i, PLAYERS_CHARACTER); }));
    extra_of = it == parties.end() ? NO_EXTRAS : it->second;
}

// Its hooks in the mode select: nobody plays an extra character outside a party.
extern "C" void combined_extras_leave(uint8_t* rdram) {
    (void)rdram;
    extra_of = NO_EXTRAS;
}
