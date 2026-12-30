// The program's own Controls tab (src/controls_page.cpp), in place of RecompFrontend's: MP3's config.cpp calls this
// before the settings are loaded (runtime-patches/config.patch).
#pragma once

void combined_create_controls_tab();

namespace controls_page {
    // Once the menu has been put on this tab from Game Options' Map Inputs: Back goes there again, and not out of the menu.
    void from_options();
}
