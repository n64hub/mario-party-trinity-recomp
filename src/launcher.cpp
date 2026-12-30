// What the launcher's village (src/village.cpp) does. The program runs three games, so it needs three ROMs: the lookout
// tower opens Install Games, which has a row for each with whether it is in and one "Load ROMs" that takes any of them,
// one or several at a time and in any order, and the well starts the game only once all three are in. With them all in,
// the tower is the Mods menu. Each ROM is told by its hash (a byteswapped .v64/.n64 is turned big-endian first, as
// MP3's own check does) and kept in the config folder as <game id>.z64, where MP3 keeps its own; a later start asks for
// nothing. What is refused, and why, is said in the launcher itself: no message box, which on Windows opens behind the
// game's window and stops its drawing until it is found.
//
// runtime-patches/launcher.patch calls combined_launcher_options from MP3's on_launcher_init, in place of MP3's own.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "recompui/recompui.h"
#include "recompui/config.h"
#include "base/ui_launcher.h"
#include "elements/ui_button.h"
#include "elements/ui_label.h"
#include "util/file.h"
#include "librecomp/game.hpp"
#include "librecomp/mods.hpp"
#include "ultramodern/ultramodern.hpp"

#define XXH_INLINE_ALL
#include "xxHash/xxhash.h"

#include "game_options.h"
#include "roms.h"
#include "update_page.h"
#include "village.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/menu.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/room_overlay.h"

void combined_online_init(); // src/online.cpp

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
            return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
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

        void close_install();

        // Install Games, over the darkened village: a pad's B and Escape close it, as Back does.
        class Install : public recompui::Element {
        public:
            Install(recompui::ResourceId rid, recompui::Element* parent)
                : Element(rid, parent, recompui::Events(recompui::EventType::MenuAction)) {
                set_position(recompui::Position::Absolute);
                set_inset(0.0f);
                set_display(recompui::Display::Flex);
                set_flex_direction(recompui::FlexDirection::Column);
                set_align_items(recompui::AlignItems::Center);
                set_justify_content(recompui::JustifyContent::Center);
                set_background_color(recompui::Color{ 6, 12, 34, 150 });
            }

        protected:
            void process_event(const recompui::Event& e) override {
                if (e.type == recompui::EventType::MenuAction) {
                    const recompui::MenuAction action = std::get<recompui::EventMenuAction>(e.variant).action;
                    if (action == recompui::MenuAction::Back || action == recompui::MenuAction::Toggle) {
                        close_install();
                    }
                }
            }
            std::string_view get_type_name() override { return "InstallGames"; }
        };

        struct Launcher {
            Install* install = nullptr;
            recompui::Button* load = nullptr;
            recompui::Label* rows[GameCount] = {};
            recompui::Label* message = nullptr;
            bool in[GameCount] = {};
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

            void show() {
                int ready = 0;
                for (int g = 0; g < GameCount; g++) {
                    rows[g]->set_text(std::string(infos[g].display_name) + (in[g] ? ": found" : ": missing"));
                    rows[g]->set_color(in[g] ? recompui::theme::color::Success : recompui::theme::color::Danger);
                    ready += in[g] ? 1 : 0;
                }
                village::ready(ready, GameCount);
            }

            void open_install() {
                show();
                say(all_in() ? "" : "Load the US ROM of each game (.z64, .v64 or .n64).");
                village::covered(true);
                install->display_show();
                load->focus();
            }

            void say(const std::string& text) {
                message->set_text(text);
                message->set_display(text.empty() ? recompui::Display::None : recompui::Display::Block);
            }

            void take(const std::list<std::filesystem::path>& paths) {
                std::string said;
                for (const std::filesystem::path& path : paths) {
                    std::vector<uint8_t> rom = read_file(path);
                    Game game;
                    const Read read = identify(rom, game);
                    if (read != Read::Good) {
                        said += (said.empty() ? "" : " ") + refusal(read, game, file_name(path));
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
                    if (!stored) {
                        said += (said.empty() ? "" : " ") + std::string(infos[game].display_name) +
                            "'s ROM could not be saved in " + file_name(recomp::get_config_path()) + ".";
                    }
                }
                check();
                if (said.empty() && !all_in()) {
                    std::string missing;
                    for (Game g : reading_order) {
                        if (!in[g]) {
                            missing += (missing.empty() ? "" : " and ") + std::string(infos[g].display_name);
                        }
                    }
                    said = "Still needed: " + missing + ".";
                }
                say(said);
                show();
                if (all_in() && said.empty()) {
                    // Nothing left to do here: on to the well, lit now.
                    close_install();
                    village::go(village::Start);
                }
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
                open_install();
            }

            // The tower.
            void tower() {
                check();
                if (all_in()) {
                    settings(recompui::config::mods::id);
                    return;
                }
                open_install();
            }

            // One of the settings' menus, as RecompFrontend's own options open them.
            void settings(const std::string& tab) {
                recompui::update_game_mod_id(mod_game_id);
                recompui::config::set_tab(tab);
                recompui::hide_all_contexts();
                recompui::config::open();
            }

            void ask() {
                recompui::file::open_file_dialog_multiple(
                    [this](bool success, const std::list<std::filesystem::path>& paths) {
                        recompui::ContextId context = recompui::get_launcher_context_id();
                        const bool opened = context.open_if_not_already();
                        if (success) {
                            take(paths);
                        }
                        if (opened) {
                            context.close();
                        }
                    });
            }
        };

        Launcher launcher;

        void close_install() {
            launcher.install->display_hide();
            village::covered(false);
            village::go(village::Tower);
        }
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
    mp_netplay_menu::set_room_backdrop([](recompui::Element* parent) { village::behind(parent, 110); });
    mp_netplay_menu::add_option(options, game.game_id, game.mod_game_id, true);
    if (options->get_options().size() > before) {
        village::add(village::Online, options->get_options().back());
    }
    village::add(village::News, options->add_option("What's New", update_page::open));
    village::add(village::Start, options->add_option("Start Game", [] { launcher.pressed(); }));
    village::add(village::Exit, options->add_option("Exit", [] { ultramodern::quit(); }));
    village::add(village::Tower, options->add_option("Install Game / Mods", [] { launcher.tower(); }));
    village::add(village::Options, options->add_option("Game Options", [] {
        game_options::opening();
        launcher.settings(game_options::id);
    }));
    village::finish(update_page::open);

    recompui::ContextId context = recompui::get_current_context();
    l.install = context.create_element<Install>(village::panel_parent());
    recompui::Element* panel = context.create_element<recompui::Element>(l.install, 0, "div", false);
    panel->set_display(recompui::Display::Flex);
    panel->set_flex_direction(recompui::FlexDirection::Column);
    panel->set_align_items(recompui::AlignItems::Center);
    panel->set_gap(16.0f);
    panel->set_width(760.0f);
    panel->set_max_width(90.0f, recompui::Unit::Percent);
    panel->set_padding(32.0f);
    panel->set_border_radius(16.0f);
    panel->set_border_width(2.0f);
    panel->set_border_color(recompui::Color{ 70, 130, 235, 255 });
    panel->set_background_color(recompui::Color{ 8, 16, 44, 240 });
    context.create_element<recompui::Label>(panel, std::string("Install Games"), recompui::theme::Typography::Header3);
    for (Game g : reading_order) {
        l.rows[g] = context.create_element<recompui::Label>(panel, std::string(), recompui::theme::Typography::LabelSM);
    }
    l.message = context.create_element<recompui::Label>(panel, std::string(), recompui::theme::Typography::Body);
    l.message->set_text_align(recompui::TextAlign::Center);
    l.message->set_color(recompui::theme::color::Warning);
    recompui::Element* row = context.create_element<recompui::Element>(panel, 0, "div", false);
    row->set_display(recompui::Display::Flex);
    row->set_flex_direction(recompui::FlexDirection::Row);
    row->set_gap(16.0f);
    row->set_margin_top(8.0f);
    row->set_as_navigation_container(recompui::NavigationType::Horizontal);
    row->set_nav_wrapping(true);
    auto button = [&](const char* text, recompui::ButtonStyle style, std::function<void()> pressed) {
        auto* b = context.create_element<recompui::Button>(row, std::string(text), style, recompui::ButtonSize::Medium);
        b->add_pressed_callback(std::move(pressed));
        return b;
    };
    l.load = button("Load ROMs", recompui::ButtonStyle::Primary, [] { launcher.ask(); });
    button("Mods", recompui::ButtonStyle::Secondary, [] { launcher.settings(recompui::config::mods::id); });
    button("Back", recompui::ButtonStyle::Tertiary, close_install);
    l.install->display_hide();

    l.check();
    l.show();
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

void combined_launcher_update() {
    update_page::tick();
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
