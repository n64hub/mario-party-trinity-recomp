// The Install Game / Mods screen (src/install_page.cpp), in place of RecompFrontend's Mods tab, whose id it keeps: files
// dropped on the window open that one.
#pragma once

// MP3's config.cpp calls this in place of RecompFrontend's own (runtime-patches/config.patch).
void combined_create_install_tab();

namespace install_page {
    // Before the menu is opened on this screen from outside it (src/launcher.cpp): the button to use first is chosen
    // then. On any thread.
    void opening();
}
