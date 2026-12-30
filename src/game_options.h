// The Game Options screen (src/game_options.cpp), in place of RecompFrontend's General, Graphics and Sound tabs, whose
// settings and files are kept.
#pragma once

#include <string>

// MP3's config.cpp calls these (runtime-patches/config.patch): the first before it creates any other tab, since the menu
// opens on its first one, and the second once the three tabs are there, to hide them.
void combined_create_options_tab();
void combined_hide_option_tabs();

namespace game_options {
    inline const std::string id = "game_options";

    // Before the menu is opened on this screen from outside it (src/launcher.cpp): the first option is chosen then. Or
    // before it comes back from the Controls tab (src/controls_page.cpp), to Map Inputs, which had opened that.
    void opening(bool at_map_inputs = false);
    // A text of the engine's or of RecompFrontend's with the three tabs' names in it, as this screen has them.
    std::string reworded(std::string text);
}
