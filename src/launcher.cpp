// What the launcher's village (src/village.cpp) does. The program runs three games, so it needs three ROMs: the lookout
// tower opens the Install Game / Mods screen (src/install_page.cpp), which has a card for each and takes any of them on
// any card, one or several at a time and in any order, and the well starts the game only once all three are in. A ROM
// dropped on the window is taken too. Each is told by its hash (a byteswapped .v64/.n64 is turned big-endian first, as
// MP3's own check does) and kept in the config folder as <game id>.z64, where MP3 keeps its own; a later start asks for
// nothing. What is refused, and why, is said on that screen: no message box, which on Windows opens behind the game's
// window and stops its drawing until it is found.
//
// With the Launcher option at Skip (src/settings.cpp) the launcher's first frame starts the game instead, where all three
// ROMs are in: not when the program was started for the launcher (--launcher, which Exit to Launcher gives, a button
// runtime-patches/quit.patch adds to the question asked before quitting a game), and not when the last such start never
// got anywhere, so that a mod the game crashes with can still be turned off.
//
// runtime-patches/launcher.patch calls combined_launcher_options from MP3's on_launcher_init, in place of MP3's own.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <list>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "recompui/recompui.h"
#include "recompui/config.h"
#include "base/ui_launcher.h"
#include "elements/ui_label.h"
#include "elements/ui_modal.h"
#include "util/file.h"
#include "librecomp/game.hpp"
#include "librecomp/mods.hpp"
#include "ultramodern/ultramodern.hpp"

#define XXH_INLINE_ALL
#include "xxHash/xxhash.h"

#include "game_options.h"
#include "install_page.h"
#include "roms.h"
#include "update_page.h"
#include "updater.h"
#include "village.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/engine_native.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/menu.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/room_overlay.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/ui_ticker.h"

void combined_online_init(); // src/online.cpp
bool combined_launcher_skipped(); // src/settings.cpp

#ifndef MP_PROGRAM_NAME
#define MP_PROGRAM_NAME "Mario Party Trinity: Recompiled"
#endif

namespace combined_roms {

    namespace {
        const Info infos[GameCount] = {
            { u8"marioparty3.n64.us.1.0", "Mario Party 3", "MarioParty3", 0x39f865d6ec68e629ULL, nullptr, nullptr },
            { u8"marioparty2.n64.us.1.0", "Mario Party 2", "MarioParty2", 0xd2dbfb3b4d7a5e81ULL,
              "COMBINED_MP2_ROM", "marioparty2.us.z64" },
            { u8"marioparty.n64.us.1.0", "Mario Party", "MarioParty", 0x19f905a0cbc9fe8fULL,
              "COMBINED_MP1_ROM", "marioparty.us.z64" },
        };

        std::vector<uint8_t> read_file(const std::filesystem::path& path) {
            std::ifstream file(path, std::ios::binary);
            if (!file.good()) {
                return {};
            }
            std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            bytes.shrink_to_fit(); // read piece by piece, it has room for more; boards.cpp keeps two of them
            return bytes;
        }

        enum class Read { Good, Unreadable, NotARom, WrongVersion, NotOurs };

        // The ROM turned big-endian, and which of the three it is (GameCount when none). A game's name in the header
        // with another hash is that game in another version (another region, or a hack).
        Read identify(std::vector<uint8_t>& rom, Game& game) {
            game = GameCount;
            if (rom.empty()) {
                return Read::Unreadable;
            }
            if (rom.size() < 0x1000) {
                return Read::NotARom;
            }
            rom.resize((rom.size() + 3) & ~size_t(3));
            size_t index_xor;
            if (rom[0] == 0x80 && rom[1] == 0x37 && rom[2] == 0x12 && rom[3] == 0x40) {
                index_xor = 0; // .z64
            } else if (rom[0] == 0x37 && rom[1] == 0x80 && rom[2] == 0x40 && rom[3] == 0x12) {
                index_xor = 1; // .v64, 16-bit swapped
            } else if (rom[0] == 0x40 && rom[1] == 0x12 && rom[2] == 0x37 && rom[3] == 0x80) {
                index_xor = 3; // .n64, 32-bit little-endian
            } else {
                return Read::NotARom;
            }
            if (index_xor != 0) {
                for (size_t at = 0; at < rom.size(); at += 4) {
                    const uint8_t b[4] = { rom[at], rom[at + 1], rom[at + 2], rom[at + 3] };
                    for (size_t i = 0; i < 4; i++) {
                        rom[at + (i ^ index_xor)] = b[i];
                    }
                }
            }
            const uint64_t hash = XXH3_64bits(rom.data(), rom.size());
            for (int g = 0; g < GameCount; g++) {
                if (hash == infos[g].hash) {
                    game = Game(g);
                    return Read::Good;
                }
            }
            std::string_view name(reinterpret_cast<const char*>(rom.data()) + 0x20, 20);
            while (!name.empty() && (name.back() == ' ' || name.back() == '\0')) {
                name.remove_suffix(1);
            }
            for (int g = 0; g < GameCount; g++) {
                if (name == infos[g].header_name) {
                    game = Game(g);
                    return Read::WrongVersion;
                }
            }
            return Read::NotOurs;
        }

        std::string file_name(const std::filesystem::path& path) {
            const std::u8string name = path.filename().u8string();
            return std::string(name.begin(), name.end());
        }

        // What a person reads about a file that is not one of the three as this program needs it.
        std::string refusal(Read read, Game game, const std::string& what) {
            switch (read) {
                case Read::Unreadable:
                    return what + " could not be read.";
                case Read::NotARom:
                    return what + " is not an N64 ROM.";
                case Read::WrongVersion:
                    return what + " is " + infos[game].display_name + ", but not the US version.";
                case Read::NotOurs:
                    return what + " is not Mario Party, Mario Party 2 or Mario Party 3.";
                case Read::Good:
                    break;
            }
            return {};
        }

        // The path a variable holds, empty when it is not set. Windows' own is read: getenv's copy is in the ANSI code
        // page, which loses a folder's name in another script.
        std::filesystem::path from_variable(const char* name) {
#ifdef _WIN32
            const wchar_t* value = _wgetenv(std::filesystem::path(name).c_str());
#else
            const char* value = std::getenv(name);
#endif
            return value != nullptr ? std::filesystem::path(value) : std::filesystem::path();
        }

        bool stored_valid(Game game) {
            if (game == MP3 && recomp::is_rom_valid(infos[MP3].game_id)) {
                return true;
            }
            std::vector<uint8_t> rom = read_file(stored_path(game));
            Game found;
            return identify(rom, found) == Read::Good && found == game;
        }
    }

    const Info& info(Game game) {
        return infos[game];
    }

    std::filesystem::path stored_path(Game game) {
        return recomp::get_config_path() / (std::u8string(infos[game].game_id) + u8".z64");
    }

    std::vector<uint8_t> read_guest(Game game, std::string* error) {
        const Info& in = infos[game];
        const std::filesystem::path given = from_variable(in.env);
        std::string why;
        for (const std::filesystem::path& path : { given, stored_path(game), std::filesystem::path(in.local_name) }) {
            // A given file that is not there is refused as one that can't be read; the others are only looked for.
            std::error_code ec;
            if (path.empty() || (path != given && !std::filesystem::exists(path, ec))) {
                continue;
            }
            std::vector<uint8_t> rom = read_file(path);
            Game found;
            const Read read = identify(rom, found);
            if (read == Read::Good && found == game) {
                return rom;
            }
            if (why.empty()) {
                const std::string what = std::string(in.display_name) + "'s ROM (" + file_name(path) + ")";
                why = read == Read::Good ? what + " is " + infos[found].display_name + "." : refusal(read, found, what);
            }
        }
        if (error != nullptr) {
            *error = why.empty() ? std::string(in.display_name) + "'s ROM has not been loaded." : why;
        }
        return {};
    }

    std::vector<uint8_t> read_guest_or_quit(Game game) {
        std::string error;
        std::vector<uint8_t> rom = read_guest(game, &error);
        if (rom.empty()) {
            fprintf(stderr, "[combined] %s\n", error.c_str());
            error_box(MP_PROGRAM_NAME, error + "\n\nStart the program again and load " + infos[game].display_name +
                "'s ROM (US) in its launcher.");
            // _Exit, not exit: this is the guest's start thread while MP3's and the renderer's threads run, and
            // exit's static destructors pulled their state from under them (an access violation on Windows).
            fflush(stderr);
            std::_Exit(1);
        }
        return rom;
    }

    namespace {
        // The order a person reads the games in; Game's own has MP3, the program's base, first.
        constexpr Game reading_order[GameCount] = { MP1, MP2, MP3 };

        struct Launcher {
            bool in[GameCount] = {};
            std::string said;         // what became of the last files
            bool refused = false;     // one of them was
            unsigned revision = 0;    // of `in` and `said`
            unsigned shown = 0;       // the village's
            std::mutex waiting_mutex; // files are dropped on SDL's thread
            std::list<std::filesystem::path> waiting;
            std::u8string game_id;
            std::string mod_game_id;
            std::string display_name;
            std::span<const char> thumbnail;

            bool all_in() const {
                return in[MP3] && in[MP2] && in[MP1];
            }

            // A guest counts as in when its variable or the working directory has it too, as its boot reads them.
            void check() {
                in[MP3] = stored_valid(MP3);
                in[MP2] = !read_guest(MP2).empty();
                in[MP1] = !read_guest(MP1).empty();
            }

            int count() const {
                return int(std::count(std::begin(in), std::end(in), true));
            }

            std::string missing() const {
                std::string names;
                int left = GameCount - count();
                for (Game g : reading_order) {
                    if (!in[g]) {
                        left--;
                        names += std::string(names.empty() ? "" : left > 0 ? ", " : " and ") + infos[g].display_name;
                    }
                }
                return names;
            }

            void take(const std::list<std::filesystem::path>& paths) {
                std::string wrong;
                std::set<Game> loaded;
                for (const std::filesystem::path& path : paths) {
                    std::vector<uint8_t> rom = read_file(path);
                    Game game;
                    const Read read = identify(rom, game);
                    if (read != Read::Good) {
                        wrong += (wrong.empty() ? "" : " ") + refusal(read, game, file_name(path));
                        continue;
                    }
                    std::error_code ec;
                    std::filesystem::create_directories(recomp::get_config_path(), ec);
                    bool stored;
                    if (game == MP3) {
                        // MP3's own store, which its start reads back.
                        stored = recomp::select_rom(path, infos[MP3].game_id) == recomp::RomValidationError::Good;
                    } else {
                        std::ofstream out(stored_path(game), std::ios::binary);
                        out.write(reinterpret_cast<const char*>(rom.data()), std::streamsize(rom.size()));
                        stored = out.good();
                    }
                    if (stored) {
                        loaded.insert(game);
                    } else {
                        wrong += (wrong.empty() ? "" : " ") + std::string(infos[game].display_name) +
                            "'s ROM could not be saved in " + file_name(recomp::get_config_path()) + ".";
                    }
                }
                check();
                refused = !wrong.empty();
                said = refused ? wrong : loaded.empty() ? ""
                    : loaded.size() == 1 ? std::string(infos[*loaded.begin()].display_name) + "'s ROM is in."
                    : std::to_string(loaded.size()) + " ROMs are in.";
                revision++;
            }

            void start() {
                recompui::update_game_mod_id(mod_game_id);
                if (recomp::mods::game_mode_count(mod_game_id, false) > 0) {
                    recompui::get_launcher_menu()->show_game_mode_menu(game_id, display_name, thumbnail);
                } else {
                    recomp::start_game(game_id, {});
                    recompui::hide_all_contexts();
                }
            }

            // The well. Checked again: a ROM can have gone from the folder since the launcher opened.
            void pressed() {
                check();
                if (all_in()) {
                    start();
                    return;
                }
                village::go(village::Tower);
                tower();
            }

            // The tower.
            void tower() {
                // It reads every ROM, which takes a second, and a game that runs has read its own already.
                if (!ultramodern::is_game_started()) {
                    check();
                }
                revision++;
                install_page::opening();
                settings(recompui::config::mods::id);
            }

            // Every frame of the village: what the screen changed, back from it. With the last ROM in there is nothing
            // left to do at the tower, so it is on to the well, lit now.
            void tick() {
                if (shown != revision) {
                    shown = revision;
                    const bool completed = all_in() && !ready;
                    ready = all_in();
                    village::ready(count(), GameCount);
                    if (completed) {
                        village::go(village::Start);
                    }
                }
            }
            bool ready = false;

            // One of the settings' menus, as RecompFrontend's own options open them.
            void settings(const std::string& tab) {
                recompui::update_game_mod_id(mod_game_id);
                recompui::config::set_tab(tab);
                recompui::hide_all_contexts();
                recompui::config::open();
            }

            void wait_for(std::list<std::filesystem::path> paths) {
                std::lock_guard lock(waiting_mutex);
                waiting.splice(waiting.end(), paths);
            }
        };

        Launcher launcher;

        // Files dropped on the window: the ROMs among them are the launcher's, and the rest are mods to install.
        void take_dropped(std::list<std::filesystem::path>& files) {
            std::list<std::filesystem::path> roms;
            for (auto at = files.begin(); at != files.end();) {
                const auto next = std::next(at);
                std::string kind = at->extension().string();
                std::transform(kind.begin(), kind.end(), kind.begin(), [](unsigned char c) { return char(std::tolower(c)); });
                if (kind == ".z64" || kind == ".v64" || kind == ".n64") {
                    roms.splice(roms.end(), files, at);
                }
                at = next;
            }
            install_page::opening();
            launcher.wait_for(std::move(roms));
        }
    }

    bool is_in(Game game) {
        return launcher.in[game];
    }

    std::string status(Tone& tone) {
        const Launcher& l = launcher;
        tone = l.refused ? Tone::Refused : l.all_in() ? Tone::Good : Tone::Missing;
        const std::string rest = l.all_in() ? "All three games are ready." : "Still needed: " + l.missing() + ".";
        if (!l.said.empty()) {
            return l.refused ? l.said : l.said + " " + rest;
        }
        return l.all_in() ? rest : rest + " Any US ROM of them will do (.z64, .v64 or .n64).";
    }

    unsigned revision() {
        return launcher.revision;
    }

    void ask() {
        recompui::file::open_file_dialog_multiple([](bool success, const std::list<std::filesystem::path>& paths) {
            if (!success) {
                return;
            }
#ifdef __EMSCRIPTEN__
            // The page's copies of what was picked, in memory, are deleted as this returns: they are moved, and deleted once
            // read (take_waiting).
            static int picked = 0;
            const std::filesystem::path folder = "/tmp/roms-" + std::to_string(++picked);
            std::error_code ec;
            std::filesystem::create_directories(folder, ec);
            std::list<std::filesystem::path> moved;
            for (const std::filesystem::path& path : paths) {
                moved.push_back(folder / path.filename());
                std::filesystem::rename(path, moved.back(), ec);
            }
            launcher.wait_for(std::move(moved));
#else
            launcher.wait_for(paths);
#endif
        });
    }

    void take_waiting() {
        std::list<std::filesystem::path> paths;
        {
            std::lock_guard lock(launcher.waiting_mutex);
            paths.swap(launcher.waiting);
        }
        // A game that runs has read its own already.
        if (!paths.empty() && !ultramodern::is_game_started()) {
            launcher.take(paths);
        }
#ifdef __EMSCRIPTEN__
        for (const std::filesystem::path& path : paths) {
            std::error_code ec;
            std::filesystem::remove(path, ec);
        }
#endif
    }

    void forget_last() {
        launcher.said.clear();
        launcher.refused = false;
        launcher.revision++;
    }
}

// Online Play in the settings' strip. Its screen is the engine's, over the whole window with a strip of its own that
// looks the same (combined_launcher_options gives it the tabs), so this tab only opens it. In a game too (#1156), where
// Back closes it and the settings, to the game.
namespace {
    const std::string online_tab = "online_play";
    bool online_on = false;   // the launcher has Online Play
    bool online_here = false; // the settings are on its tab

    // Once online play's screen has taken the settings' place, they are closed and off its tab: the next time they open
    // on another one. From the screen's own tick, as nothing of the settings' runs while they are hidden.
    void leave_online_tab() {
        if (online_here && !recompui::is_context_shown(recompui::config::get_config_context_id())) {
            recompui::config::close();
            recompui::config::set_tab(game_options::id);
            online_here = false;
        }
    }
}

void combined_create_online_tab() {
    recompui::config::create_tab(
        "Online Play",
        online_tab,
        [](recompui::ContextId context, recompui::Element* parent) {
            online_here = true;
            recompui::config::get_config_modal()->set_full_window(true, false);
            auto* ticker = context.create_element<mp_netplay_menu::Ticker>(parent);
            // Again until it opens: it may still be closing from the last time.
            ticker->tick = [] {
                if (online_here && !mp_netplay_menu::room_showing()) {
                    mp_netplay_menu::show_room();
                }
            };
            ticker->queue_update();
        },
        nullptr,
        [](recompui::TabCloseContext) { online_here = false; });
}

// Every frame of the settings. Not in a match, nor over the screen that a game's own menu opened, nor in a game on a web
// page, which can't start the game again into a match: the screen doesn't open there.
void combined_online_tab_shown() {
    static int shown = -1;
    const bool opens = ultramodern::is_game_started()
        ? mp_netplay_menu::game_pages_on() && !mp_netplay::session() && (online_here || !mp_netplay_menu::room_showing())
        : true;
    const bool show = online_on && opens;
    if (shown != int(show)) {
        shown = int(show);
        recompui::config::set_tab_visible(online_tab, show);
    }
}

void combined_launcher_options(recompui::LauncherMenu* menu, recompui::GameOptionsMenu* options,
    const recomp::GameEntry& game) {
    using namespace combined_roms;
    Launcher& l = launcher;
    l.game_id = game.game_id;
    l.mod_game_id = game.mod_game_id;
    l.display_name = game.display_name;
    l.thumbnail = game.thumbnail_bytes;

    village::build(menu, options);
    village::add(village::Controls, options->add_option("Controls", [] {
        launcher.settings(recompui::config::controls::id);
    }));
    // The observatory is online play's (lib/mario-party-engine's docs/netplay.md, Online play's screen), which opens over
    // the village; with MPNET_ONLINE=0 it has no sign. src/online.cpp first gives the engine every game's hooks.
    combined_online_init();
    const size_t before = options->get_options().size();
    mp_netplay_menu::set_room_backdrop([](recompui::Element* parent) {
        village::behind(parent, 0);
        auto* ticker = recompui::get_current_context().create_element<mp_netplay_menu::Ticker>(parent);
        ticker->tick = leave_online_tab;
        ticker->queue_update();
    });
    // The settings' strip, over online play's screen too (#889).
    mp_netplay_menu::set_room_tabs({
        { "Game Options", [] {
            game_options::opening();
            launcher.settings(game_options::id);
        } },
        { "Controls", [] { launcher.settings(recompui::config::controls::id); } },
        { "Install Game / Mods", [] { launcher.tower(); } },
        { "Online Play", nullptr },
    });
    mp_netplay_menu::add_option(options, game.game_id, game.mod_game_id, true);
    if (options->get_options().size() > before) {
        village::add(village::Online, options->get_options().back());
        online_on = true;
    }
    village::add(village::News, options->add_option("What's New", update_page::open));
    village::add(village::Start, options->add_option("Start Game", [] { launcher.pressed(); }));
#ifndef __EMSCRIPTEN__
    // Not on a page, which a program that ends leaves dead: there the bridge has no sign.
    village::add(village::Exit, options->add_option("Exit", [] {
        if (village::settled()) {
            ultramodern::quit();
        }
    }));
#endif
    village::add(village::Tower, options->add_option("Install Game / Mods", [] { launcher.tower(); }));
    village::add(village::Options, options->add_option("Game Options", [] {
        game_options::opening();
        launcher.settings(game_options::id);
    }));
    village::finish(update_page::open);

    recompui::set_drop_handler(take_dropped);
#ifndef __EMSCRIPTEN__
    recompui::set_quit_alternative("Exit to Launcher", [] {
        updater::restart_in_launcher();
        ultramodern::quit();
    });
#endif

    l.check();
    l.ready = l.all_in();
    village::ready(l.count(), GameCount);
    // Without the ROMs there is nothing to start: the tower first.
    village::first(l.all_in() ? village::Start : village::Tower);
}

namespace {
    // The launcher's own version label, which LauncherMenu makes and has no getter of.
    struct VersionLabel : recompui::LauncherMenu {
        static recompui::Label* of(recompui::LauncherMenu* menu) {
            return menu->*&VersionLabel::version_label;
        }
    };
}

// The stock launcher has "v0.2.12" in the bottom left corner, small and straight on the picture, where it is easily
// missed: here it is in the village's bar.
void combined_launcher_version(recompui::LauncherMenu* menu) {
    VersionLabel::of(menu)->display_hide();
}

// Here from the start of a game with the launcher skipped until that start is known to be good: found by a later start,
// the game crashed on its way up, or was ended from outside.
static std::filesystem::path skipped_start_path() {
    return recomp::get_config_path() / "launcher_skipped";
}

// A game has run for some seconds (src/combined.cpp's frame_hook), or the program ends by itself (src/updater.cpp).
void combined_launcher_start_went_well() {
    std::error_code ec;
    std::filesystem::remove(skipped_start_path(), ec);
}

// The first frame, and the game is started in the launcher's place.
static bool skip_launcher() {
    static bool looked = false;
    if (std::exchange(looked, true) || !combined_launcher_skipped() || updater::launcher_asked() ||
        ultramodern::is_game_started() || !combined_roms::launcher.all_in()) {
        return false;
    }
    std::error_code ec;
    if (std::filesystem::exists(skipped_start_path(), ec)) {
        std::fprintf(stderr, "[launcher] not skipped: the last start that skipped it ended before the game ran\n");
        combined_launcher_start_went_well();
        return false;
    }
    std::ofstream{ skipped_start_path() };
    std::fprintf(stderr, "[launcher] skipped\n");
    combined_roms::launcher.start();
    return true;
}

void combined_launcher_update() {
    village::behind_settings(); // before the launcher is skipped, as this doesn't run again then
    if (skip_launcher()) {
        return;
    }
    update_page::tick();
    combined_roms::launcher.tick();
    village::tick();
}

// Last, as its macros would reach the UI's headers.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#else
#include "SDL2/SDL.h"
#endif

void combined_roms::error_box(const std::string& title, const std::string& text) {
#ifdef _WIN32
    auto wide = [](const std::string& s) {
        std::wstring w(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), int(w.size()));
        return w;
    };
    // Topmost and brought forward: an unowned box opens behind the game's window, where nobody sees it.
    MessageBoxW(nullptr, wide(text).c_str(), wide(title).c_str(),
        MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND | MB_TASKMODAL);
#else
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title.c_str(), text.c_str(), nullptr);
#endif
}
