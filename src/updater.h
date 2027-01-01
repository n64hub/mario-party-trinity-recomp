// Newer releases of the program: looking for one, its notes, and putting it in this one's place (src/updater.cpp). The
// launcher's page for it is src/update_page.cpp.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace updater {
    struct Release {
        std::string version;   // "0.2.13", from its tag
        std::string notes;     // Markdown, as GitHub has it: text from the network, never put on the page as markup
        std::string archive;   // this system's archive: its address, SHA-256 and size. Empty when it has none.
        std::string sha256;
        uint64_t size = 0;
        bool newer = false;    // than this program
    };

    enum class Phase {
        Idle,
        Looking,
        Looked,       // releases() has them
        NoAnswer,     // why
        Downloading,  // got of size
        Installing,   // being checked, unpacked and put in place: it can no longer be stopped
        Installed,    // restart() is next
        Failed,       // why; the program is as it was
    };

    struct View {
        Phase phase = Phase::Idle;
        std::string why;
        uint64_t got = 0;
        uint64_t size = 0;
    };

    enum class Way {
        Here,      // install() can do it
        Launcher,  // the launcher that started the program updates it (RecompLauncher, Quiver Launcher)
        Page,      // a page in a browser, which is the site's newest each time it opens: only the notes are looked for
        ByHand,    // not a release's own folder (a build run from its repository), or a system releases have no build for
    };

    // From main(), once the working directory is the program's and before anything reads its files: finishes or undoes
    // an update that was cut short, and clears an older one's leftovers. False when it was asked for the version alone
    // (--version), which it has printed: the program is to end.
    bool begin(int argc, char** argv);
    // From main()'s end: stops a download, waits for an installation, and starts the new version if restart() was called.
    void end();

    Way way();
    View view();
    // Newest first. Only changes while Looking.
    std::vector<Release> releases();
    // Asks GitHub for the releases, on a thread of its own. Nothing when it is at it already or has them.
    void look();
    // Downloads the newest release, checks it, and puts it in this program's place, on a thread of its own.
    void install();
    // Ends a download. Nothing once it is Installing.
    void cancel();
    // The program is to start again as it ends (end()).
    void restart();
    // The program is to start again as it ends with its launcher open, whatever the Launcher option says (--launcher), and
    // with none of this start's arguments, which may be a match's.
    void restart_in_launcher();
    // It was started so: with --launcher.
    bool launcher_asked();
    // Where the releases are, for a browser.
    std::string page();
}
