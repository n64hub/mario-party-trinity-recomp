// The launcher's first screen, in place of MP3's own options (runtime-patches/launcher.patch calls
// combined_launcher_options from MP3's on_launcher_init). The program runs three games, so it asks for three ROMs:
// a row for each with whether it is in, one "Load ROMs" that takes any of them, one or several at a time and in any
// order, and "Start Game" only once all three are in. Each ROM is told by its hash (a byteswapped .v64/.n64 is turned
// big-endian first, as MP3's own check does) and kept in the config folder as <game id>.z64, where MP3 keeps its
// own; a later start asks for nothing. What is refused, and why, is said in the launcher itself: no message box,
// which on Windows opens behind the game's window and stops its drawing until it is found.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <list>
#include <string>
#include <string_view>
#include <vector>

#include "recompui/recompui.h"
#include "base/ui_launcher.h"
#include "elements/ui_label.h"
#include "util/file.h"
#include "librecomp/game.hpp"
#include "librecomp/mods.hpp"

#define XXH_INLINE_ALL
#include "xxHash/xxhash.h"

#include "roms.h"
#include "update_page.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/menu.h"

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

        struct Launcher {
            recompui::GameOptionsMenu* menu = nullptr;
            recompui::GameOption* primary = nullptr;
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
                for (int g = 0; g < GameCount; g++) {
                    rows[g]->set_text(std::string(infos[g].display_name) + (in[g] ? ": found" : ": missing"));
                    rows[g]->set_color(in[g] ? recompui::theme::color::Success : recompui::theme::color::Danger);
                }
                primary->set_title(all_in() ? "Start Game" : "Load ROMs");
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

            void pressed() {
                // Checked again: a ROM can have gone from the folder since the launcher opened.
                check();
                if (all_in()) {
                    start();
                    return;
                }
                show();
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
    }
}

void combined_launcher_options(recompui::GameOptionsMenu* menu, const recomp::GameEntry& game) {
    using namespace combined_roms;
    Launcher& l = launcher;
    l.menu = menu;
    l.game_id = game.game_id;
    l.mod_game_id = game.mod_game_id;
    l.display_name = game.display_name;
    l.thumbnail = game.thumbnail_bytes;

    recompui::ContextId context = recompui::get_current_context();
    // The ROMs' rows and the message under them stand below the picture's red circle, clear of its shadow. The menu ends
    // a quarter up from the window's bottom, inside the circle, which ends at 81% of the window's height in any window:
    // the picture is as high as the window, and so are the 1080 dp the margin is measured in. Part of the menu, so they
    // go when it does, but out of its flow, so the options stay where they are.
    recompui::Element* roms = context.create_element<recompui::Element>(menu, 0, "div", false);
    roms->set_position(recompui::Position::Absolute);
    roms->set_top(100.0f, recompui::Unit::Percent);
    roms->set_left(0.0f);
    roms->set_width(100.0f, recompui::Unit::Percent);
    roms->set_margin_top(104.0f);
    roms->set_display(recompui::Display::Flex);
    roms->set_flex_direction(recompui::FlexDirection::Column);
    roms->set_align_items(recompui::AlignItems::Center);
    roms->set_gap(8.0f);
    for (Game g : reading_order) {
        l.rows[g] = context.create_element<recompui::Label>(roms, std::string(), recompui::theme::Typography::LabelSM);
    }
    l.message = context.create_element<recompui::Label>(roms, std::string(), recompui::LabelStyle::Small);
    l.message->set_text_align(recompui::TextAlign::Center);
    l.message->set_color(recompui::theme::color::Warning);

    l.primary = menu->add_option("Load ROMs", [] { launcher.pressed(); });
    l.primary->set_as_primary_focus(true);
    context.set_autofocus_element(l.primary);
    // Online, as in MP3's own launcher (lib/mario-party-engine's docs/netplay.md, The Online menu). src/online.cpp
    // first gives the engine every game's hooks.
    combined_online_init();
    mp_netplay_menu::add_option(menu, game.game_id, game.mod_game_id);
    menu->add_setup_controls_option();
    menu->add_settings_option();
    menu->add_mods_option();
    menu->add_exit_option();

    l.check();
    l.say(l.all_in() ? "" : "Load the US ROM of each game (.z64, .v64 or .n64).");
    l.show();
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
// missed: here it is in the size of the ROMs' rows, in words, on a dark plate.
void combined_launcher_version(recompui::LauncherMenu* menu) {
    recompui::Label* label = VersionLabel::of(menu);
    label->set_text("Version " + recomp::get_project_version().to_string());
    label->set_typography(recompui::theme::Typography::LabelSM);
    label->set_color(recompui::theme::color::Text);
    label->set_background_color(recompui::Color{ 0, 0, 0, 160 });
    label->set_border_radius(8.0f);
    label->set_padding(8.0f);
    label->set_left(24.0f);
    label->set_bottom(24.0f);
    update_page::add(menu);
}

void combined_launcher_update() {
    update_page::tick();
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
