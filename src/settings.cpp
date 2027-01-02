// The program's own graphics options, for what a guest draws or the program adds that MP3 has no setting of, shown with
// all others on the Game Options screen (src/game_options.cpp, which lists them): runtime-patches/config.patch calls combined_graphics_options from MP3's init_config, after Input Lag, where
// cmake/inject.cmake defines COMBINED_SETTINGS. A guest's own init_config, which adds its options, never runs here, so
// its switch is answered from here instead (tools/guest_settings.txt names it).
//
// See-Through Models: how Mario Party 2 draws a model it draws see-through (src/game/faded_models.cpp and
// src/game/crane_game_wash.cpp in lib/mario-party-2-recomp), with MP2's own wording and values. Smooth draws
// each pixel once, at the model's nearest surface; Original blends a surface over the one behind it, so overlaps, seams
// and edges show as light and dark lines (Crane Game's pipe under the beam's light). MP2 asks its switch,
// mp2_see_through_smooth, for each part it draws, so it is kept in an atomic the option's callback sets. Original from
// the start (#938, clintosfan's), where MP2's own is Smooth, but for a page (below).
//
// Mini-Game Room Pictures: whether src/room_books.cpp takes and keeps the pictures in the Mini-Game Room's Mario Party 1
// and 2 books (On), and whether it shows those there are (On, Show Only). cmake/inject.cmake has it for the launchers
// too, in the same words.
//
// Costumes in Minigames: whether a party on a board with costumes, or one in an outfit, there or in the Mini-Game Room,
// keeps them on in its minigames (party_costumes in src/combined.cpp). On from the start (#938); Off is as the games
// themselves have it. Also in cmake/inject.cmake, and a setting an online match's players must share
// (src/online.cpp), as the models are in the game's memory.
//
// Costumes on Boards: on which boards with a costume a party wears it (board_costume and own_board_costume in
// src/boards.cpp): All, on all of them, from the start; Original, on MP2's own alone; Off, on none, MP2's neither
// (#1143). Where nobody has one, nobody has it in the minigames either. In the same places as Costumes in Minigames. It
// was On and Off once: a saved On is none of these, so it is the default, All, and a saved Off is Off on MP2's too.
//
// The general options (combined_general_options, called there as the graphics ones are) begin with New Characters, hidden
// among them (src/party_extras.cpp: the character select changes it). Check for Updates is another: whether the
// launcher looks for a newer version as the program starts (src/update_page.cpp). Not there when another launcher
// started the program, which updates it itself, nor on a page. The general rumble strength and stick deadzone are hidden: each player has
// their own on the Controls tab (src/controls_page.cpp), and until one is set there it is what the hidden one holds.
//
// Launcher and Title Screen, general options too, shown under Quick Options (#1051, clintosfan's): each leaves out a
// screen on the way into the game once it is at Skip, and is Original until then. Launcher is this PC's own matter
// (combined_launcher_skipped, src/launcher.cpp) and not there on a page, which a browser opens with a press. Title Screen
// (combined_title_skipped, mp3-patches/title.c) changes what the game does, so an online match's players share the
// host's (src/online.cpp). In cmake/inject.cmake for the launchers too.
//
// Options that are not the program's own but start otherwise than in MP3 (#938, clintosfan's; start_at): Message Box Text
// at Hide During Animation, and Window Mode at Fullscreen, but not on a page, where a browser only goes full screen when
// the player asks. Texture Filtering starts at the frontend's own Original, since runtime-patches/config.patch leaves out
// the engine's Nearest. cmake/inject.cmake has every default here for the launchers too. A page is built with the
// shaders of Texture Filtering and See-Through Models at each of their settings (docs/web.md).
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <variant>
#include <vector>

#include "recomp.h"
#include "recompui/config.h"
#include "party_extras.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/match_settings.h"

namespace {
    enum class SeeThroughModels : uint32_t {
        Smooth,
        Original,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> see_through_models_options = {
        {SeeThroughModels::Smooth, "Smooth", "Smooth"},
        {SeeThroughModels::Original, "Original", "Original"},
    };
    const std::string see_through_models_option = "see_through_models";
    // A first start has no graphics.json and calls no callback: it stands.
    constexpr SeeThroughModels see_through_models_default = SeeThroughModels::Original;
    std::atomic<bool> see_through_smooth{see_through_models_default == SeeThroughModels::Smooth};

    enum class RoomPictures : uint32_t {
        Off,
        ShowOnly,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> room_pictures_options = {
        {RoomPictures::Off, "Off", "Off"},
        {RoomPictures::ShowOnly, "ShowOnly", "Show Only"},
        {RoomPictures::On, "On", "On"},
    };
    const std::string room_pictures_option = "room_pictures";
    constexpr RoomPictures room_pictures_default = RoomPictures::On;
    std::atomic<RoomPictures> room_pictures{room_pictures_default};

    enum class MinigameCostumes : uint32_t {
        Off,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> minigame_costumes_options = {
        {MinigameCostumes::Off, "Off", "Off"},
        {MinigameCostumes::On, "On", "On"},
    };
    const std::string minigame_costumes_option = "minigame_costumes";
    constexpr MinigameCostumes minigame_costumes_default = MinigameCostumes::On;
    std::atomic<bool> minigame_costumes{minigame_costumes_default == MinigameCostumes::On};

    enum class BoardCostumes : uint32_t {
        Off,
        Original,
        All,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> board_costumes_options = {
        {BoardCostumes::Off, "Off", "Off"},
        {BoardCostumes::Original, "Original", "Original"},
        {BoardCostumes::All, "All", "All"},
    };
    const std::string board_costumes_option = "board_costumes";
    constexpr BoardCostumes board_costumes_default = BoardCostumes::All;
    std::atomic<BoardCostumes> board_costumes{board_costumes_default};

    enum class CheckForUpdates : uint32_t {
        Off,
        On,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> check_for_updates_options = {
        {CheckForUpdates::Off, "Off", "Off"},
        {CheckForUpdates::On, "On", "On"},
    };
    const std::string check_for_updates_option = "check_for_updates";
    constexpr CheckForUpdates check_for_updates_default = CheckForUpdates::On;
    std::atomic<bool> check_for_updates{check_for_updates_default == CheckForUpdates::On};

    enum class Screen : uint32_t {
        Original,
        Skip,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> screen_options = {
        {Screen::Original, "Original", "Original"},
        {Screen::Skip, "Skip", "Skip"},
    };
    const std::string launcher_screen_option = "launcher_screen";
    const std::string title_screen_option = "title_screen";
    std::atomic<uint32_t> launcher_screen{uint32_t(Screen::Original)};
    std::atomic<uint32_t> title_screen{uint32_t(Screen::Original)};

    void add_screen_option(recomp::config::Config& general, const std::string& id, const std::string& name,
        const std::string& description, std::atomic<uint32_t>& kept, bool hidden) {
        general.add_enum_option(id, name, description, screen_options, Screen::Original, hidden);
        general.add_option_change_callback(id,
            [&kept](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
                    recomp::config::OptionChangeContext change_context) {
                if (change_context != recomp::config::OptionChangeContext::Temporary) {
                    kept.store(std::get<uint32_t>(cur_value), std::memory_order_relaxed);
                }
            });
    }

    // Another's option, here already, starts at the choice of this key. librecomp takes a default only as an option is
    // added, so it is changed in place, before the saved settings are loaded: the default, which a settings file without
    // the option reads as and Reset to Default sets, and the value held until then.
    void start_at(recomp::config::Config& config, const std::string& id, const std::string& key) {
        auto& schema = const_cast<recomp::config::ConfigSchema&>(config.get_config_schema());
        auto& option = std::get<recomp::config::ConfigOptionEnum>(schema.options.at(schema.options_by_id.at(id)).variant);
        const auto choice = option.find_option_from_string(key);
        if (choice == option.options.end()) {
            std::fprintf(stderr, "settings: %s has no choice %s\n", id.c_str(), key.c_str());
            return;
        }
        option.default_value = choice->value;
        const_cast<recomp::config::ConfigStorage&>(config.get_config_storage()).value_map[id] = choice->value;
    }
}

// MP2's switch (tools/guest_settings.txt): 1 when See-Through Models is Smooth.
extern "C" int mp2_see_through_smooth(void) {
    return see_through_smooth.load(std::memory_order_relaxed);
}

bool combined_room_pictures_taken() {
    return room_pictures.load(std::memory_order_relaxed) == RoomPictures::On;
}

bool combined_room_pictures_shown() {
    return room_pictures.load(std::memory_order_relaxed) != RoomPictures::Off;
}

// Both the host's in an online match (src/online.cpp).
bool combined_minigame_costumes_on() {
    return mp_match_setting(minigame_costumes_option, minigame_costumes.load(std::memory_order_relaxed)) != 0;
}

// Whether a board with a costume has the players wear it: one of MP2's own (`mp2`), or an MP1 or MP3 one.
bool combined_board_costumes_on(bool mp2) {
    const auto setting = static_cast<BoardCostumes>(mp_match_setting(board_costumes_option,
        static_cast<uint32_t>(board_costumes.load(std::memory_order_relaxed))));
    return setting == BoardCostumes::All || (mp2 && setting == BoardCostumes::Original);
}

bool combined_check_for_updates() {
    return check_for_updates.load(std::memory_order_relaxed);
}

bool combined_launcher_skipped() {
    return launcher_screen.load(std::memory_order_relaxed) == uint32_t(Screen::Skip);
}

// mp3-patches/title.c's native: 1 when Title Screen is Skip, the host's in an online match.
extern "C" void combined_title_skipped(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = mp_match_setting(title_screen_option, title_screen.load(std::memory_order_relaxed)) ==
        uint32_t(Screen::Skip);
}

void combined_general_options(recomp::config::Config& general) {
    party_extras::add(general);
    start_at(general, "window_text", "HideDuringAnimation");
    general.update_option_hidden(recompui::config::general::options::rumble_strength, true);
    general.update_option_hidden(recompui::config::general::options::joystick_deadzone, true);
#ifdef __EMSCRIPTEN__
    const bool updated = true; // a page is the site's newest
#else
    const char* launcher = std::getenv("RECOMPLAUNCHER_DATA");
    const bool updated = launcher && *launcher;
#endif
    general.add_enum_option(
        check_for_updates_option,
        "Check for Updates",
        "Whether the program looks for a newer version of itself on GitHub each time it starts."
        "<br/>"
        "<b>On:</b> it looks, and the launcher says so when there is one. Nothing is downloaded until you choose to "
        "update. "
        "<b>Off:</b> it only looks when you open What's New in the launcher.",
        check_for_updates_options,
        check_for_updates_default,
        updated
    );
    general.add_option_change_callback(check_for_updates_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                check_for_updates.store(
                    static_cast<CheckForUpdates>(std::get<uint32_t>(cur_value)) == CheckForUpdates::On,
                    std::memory_order_relaxed);
            }
        });
#ifdef __EMSCRIPTEN__
    const bool page = true;
#else
    const bool page = false;
#endif
    add_screen_option(general, launcher_screen_option, "Launcher (Experimental)",
        "What comes up when the program starts."
        "<br/>"
        "<b>Original:</b> the launcher, where you start the game. "
        "<b>Skip:</b> the game itself, once the ROMs of all three games are in. Mods, updates and ROMs are still in the "
        "launcher: to get there, quit the game and choose Exit to Launcher.",
        launcher_screen, page);
    add_screen_option(general, title_screen_option, "Title Screen (Experimental)",
        "Whether the game opens with its title screen."
        "<br/>"
        "<b>Original:</b> the title screen, until you press Start. "
        "<b>Skip:</b> the choice of a save file comes up in its place.",
        title_screen, false);
}

void combined_graphics_options(recomp::config::Config& graphics) {
#ifndef __EMSCRIPTEN__
    start_at(graphics, recompui::config::graphics::options::wm_option, "Fullscreen");
#endif
    graphics.add_enum_option(
        see_through_models_option,
        "See-Through Models",
        "How a model Mario Party 2 draws see-through is drawn, such as what stands under Crane Game's beam, and the "
        "light the beam casts on the pipe."
        "<br/>"
        "<b>Smooth:</b> each pixel shows the model's nearest surface, blended once. "
        "<b>Original:</b> as on the console, where its surfaces overlap, at its seams and edges, it is blended twice, "
        "which draws light and dark lines over it, at a higher resolution as wide as at the console's.",
        see_through_models_options,
        see_through_models_default
    );
    // Called on load too. The settings also call it for a change they only preview, which is left out: the setting
    // acts on load and on Apply, as the stock options do.
    graphics.add_option_change_callback(see_through_models_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                see_through_smooth.store(
                    static_cast<SeeThroughModels>(std::get<uint32_t>(cur_value)) == SeeThroughModels::Smooth,
                    std::memory_order_relaxed);
            }
        });
    graphics.add_enum_option(
        room_pictures_option,
        "Mini-Game Room Pictures",
        "The pictures in the Mini-Game Room's Mario Party 1 and Mario Party 2 books, which the game takes on this PC as "
        "you play each minigame."
        "<br/>"
        "<b>On:</b> pictures are taken, kept on this PC and shown, each play's in place of the last one's. "
        "<b>Show Only:</b> the pictures you already have are shown and stay as they are, and no new one is taken. "
        "<b>Off:</b> none is taken, saved or shown, and those books have only words. Pictures you already have are kept.",
        room_pictures_options,
        room_pictures_default
    );
    graphics.add_option_change_callback(room_pictures_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                room_pictures.store(static_cast<RoomPictures>(std::get<uint32_t>(cur_value)),
                    std::memory_order_relaxed);
            }
        });
    graphics.add_enum_option(
        board_costumes_option,
        "Costumes on Boards",
        "What the players wear in a party on boards."
        "<br/>"
        "<b>All:</b> costumes on Mario Party 2 boards and matching MP1/MP3 boards (such as pirates on Yoshi's Tropical "
        "Island and Deep Bloober Sea). "
        "<b>Original:</b> costumes on Mario Party 2's own boards only; usual clothes on MP1 and MP3 boards. "
        "<b>Off:</b> usual clothes on all boards, including Mario Party 2. "
        "Takes effect the next time a board loads, such as after a minigame.",
        board_costumes_options,
        board_costumes_default
    );
    graphics.add_option_change_callback(board_costumes_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                board_costumes.store(static_cast<BoardCostumes>(std::get<uint32_t>(cur_value)),
                    std::memory_order_relaxed);
            }
        });
    graphics.add_enum_option(
        minigame_costumes_option,
        "Costumes in Minigames",
        "What the players wear in the minigames of a party and of the Mini-Game Room, where they wear an outfit from "
        "the coin bank or the board's costume, on the boards that Costumes on Boards dresses."
        "<br/>"
        "<b>Off:</b> their usual clothes, as in Mario Party 2. "
        "<b>On:</b> what they wear on the board, in every game's minigames. A minigame that dresses the players itself still "
        "does. It changes from the next minigame on.",
        minigame_costumes_options,
        minigame_costumes_default
    );
    graphics.add_option_change_callback(minigame_costumes_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
           recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                minigame_costumes.store(
                    static_cast<MinigameCostumes>(std::get<uint32_t>(cur_value)) == MinigameCostumes::On,
                    std::memory_order_relaxed);
            }
        });
}
