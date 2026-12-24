// A report of a start that got stuck (src/start_watch.cpp).
#pragma once

#include <filesystem>
#include <string>

namespace start_watch {
    // From main(), before the window: the folder for its report, and the program's name and version.
    void begin(const std::filesystem::path& folder, const std::string& program);
    // From the launcher's frame callback: the window has drawn.
    void drew();
    // From a game's pad flush, once a frame: the game runs, and the watch is over.
    void running();
}
