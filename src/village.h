// The launcher's village (src/village.cpp): its picture, the places in it that are the launcher's menu, the bar under
// them, and the same village behind the program's other menus.
#pragma once

#include <functional>
#include <string>

#include "recompui/recompui.h" // before the next, which includes it and is included by it
#include "base/ui_launcher.h"

namespace village {
    // From left to right in the picture, the order Left and Right go in.
    enum Place { Controls, Online, News, Start, Exit, Tower, Options, PlaceCount };

    // As the launcher is made: the picture, in place of the launcher's own background and title.
    void build(recompui::LauncherMenu* menu, recompui::GameOptionsMenu* options);
    // One of the menu's options becomes a place. A place without one has no sign and is passed over.
    void add(Place place, recompui::GameOption* option);
    // Once every place is added: the signs' lights and the bar. `news` is what X does.
    void finish(std::function<void()> news);
    // From the launcher's frame callback.
    void tick();
    // From there too, and before the launcher is skipped: the village behind the settings, and what they look at every frame.
    void behind_settings();

    // Whether it has been up for a moment. The other menus' Back is over the bridge, so a double-click on it would exit.
    bool settled();

    // Goes to a place, as Left and Right do.
    void go(Place place);
    // What a pad or the keys start on.
    void first(Place place);
    // The bar's words on the ROMs: how many of the games are ready.
    void ready(int games, int of);
    // A newer version's offer, over the bulletin board.
    void offer(const std::string& text);

    // The village without its signs behind another of the program's menus, darkened by `dim` (0 to 255). It fills
    // `parent`, which must be positioned, and is there from the next frame.
    void behind(recompui::Element* parent, int dim);
    // Words that stand on the picture itself get a dark edge, to be read on any part of it.
    void outlined(recompui::Element* words);
}
