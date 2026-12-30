// The program's own Controls tab (src/controls_page.cpp), in place of RecompFrontend's: MP3's config.cpp calls this
// before the settings are loaded (runtime-patches/config.patch).
#pragma once

void combined_create_controls_tab();
