#!/usr/bin/env bash
# Patches the three games' runtimes: N64Recomp-browser's patches into each game's lib/ (as each game's own build does),
# then runtime-patches/slots.patch into the host game's N64ModernRuntime (MP3's), which the combined program links,
# runtime-patches/launcher.patch into MP3's main.cpp: its launcher calls src/launcher.cpp's, which asks for all three
# ROMs, and the launcher shows the program's own version (COMBINED_VERSION), where cmake/inject.cmake defines
# COMBINED_LAUNCHER (a plain MP3 build of the same checkout keeps its own), and runtime-patches/config.patch into MP3's
# config.cpp: src/settings.cpp's options are added to its own, and the Controls, Game Options and Install Game / Mods
# screens take the place of its tabs, where inject.cmake defines COMBINED_SETTINGS.
# runtime-patches/renderer.patch goes into MP3's RecompFrontend: its set_render_to_ram, read once as the renderer starts,
# is read before each display list, so src/room_books.cpp can have a few frames copied to RDRAM. And a switch of games
# drops the last game's framebuffers and takes what RDRAM then holds as known (rdram_replaced), as RecompFrontend itself
# does for a save state or rewind (rdram_put_back).
# runtime-patches/controls.patch goes into the same RecompFrontend, for the Controls tab (src/controls_page.cpp): bindings,
# rumble strength and stick deadzone by player also in a game for one, where profiles::set_per_player asks for it, a
# cleared binding told of, and a tab that fills the window. And for Game Options (src/game_options.cpp): such a tab may
# say itself what the buttons do, and a scrolling part of it has a slim bar.
# runtime-patches/mods.patch goes into it too, for Install Game / Mods (src/install_page.cpp): files dropped on the window
# are offered to the program first, which takes the ROMs among them, and the mods' menu can be used by a screen of ours.
# runtime-patches/pages.patch goes into it too, after those: a menu is laid out until it stands before its first frame is
# drawn (the pages place themselves by their own measured size), and closing one draws the launcher in the same frame.
# runtime-patches/quit.patch goes into it last: the question asked before quitting a game can have a third button, which
# src/launcher.cpp makes Exit to Launcher.
# runtime-patches/menu_keys.patch goes into it too, until its N64Recomp-browser has it: an arrow key in the same frame as
# the key that opened a menu is ignored, where it ended the program.
# runtime-patches/engine.patch goes into each game's lib/mario-party-engine, until their pins have it: a process whose game
# thread is ended while it runs ends too, which a start over in the same window needs of a guest parked in one.
# runtime-patches/room.patch goes into MP3's, whose online play screen the program has, until its pin has it: closed before
# a game runs, that screen stands until the launcher does, with no black frame between.
# runtime-patches/launcher_frames.patch goes into MP3's N64ModernRuntime, until its N64Recomp-browser's patch for it has
# the change: before a game runs, a frame of the launcher is queued only once the last one is taken, so that a change of
# the settings never waits behind a pile of them.
# runtime-patches/rt64.patch goes into MP3's RT64, until its N64Recomp-browser has it: a small picture on one that changes
# size, as the arrow on a speech box that opens, goes with it in the frames between the game's own.
# runtime-patches/prebuild.patch goes into it too: of the page's shader list, which has every section for Texture Filtering
# at Original and again at Nearest (docs/web.md), only the player's half is built ahead.
# MP2's and MP1's own lib/ are built only for their game code and headers; the slot patch adds declarations, no
# layouts, so their objects built without it link against MP3's patched runtime. Safe to run again: apply.cmake puts a runtime it finds changed back first, so the patch goes on a clean one.
set -euo pipefail
cd "$(dirname "$0")/.."
# A build host that syncs the checkout runs this too, where there may be no cmake: tools/build.sh runs it again in its
# image, which has one, so nothing is lost by leaving it to that.
command -v cmake > /dev/null || { echo "apply_runtime_patches.sh: no cmake here; tools/build.sh patches in its image"; exit 0; }
for game in lib/mario-party-3-recomp lib/mario-party-2-recomp lib/mario-party-recomp; do
    (cd "$game" && cmake -P lib/N64Recomp-browser/patches/apply.cmake lib)
done
apply() { # <checkout> <patch> [<files the patch alone changes>...]
    local patch="$PWD/runtime-patches/$2"
    if git -C "$1" apply --reverse --check "$patch" 2> /dev/null; then
        echo "$2: in already"
    else
        # A checkout kept from an earlier build may hold the patch as it was then: that file back to its commit first.
        # Only where the patch doesn't go on as the file is, since that drops a change being tried in the same file.
        if [ $# -ge 3 ] && ! git -C "$1" apply --check "$patch" 2> /dev/null; then
            echo "$2: doesn't go on as ${*:3} is, so that is put back to its commit first"
            git -C "$1" checkout -q -- "${@:3}"
        fi
        git -C "$1" apply --whitespace=nowarn "$patch"
        echo "$2: applied"
    fi
}
apply lib/mario-party-3-recomp/lib/N64ModernRuntime slots.patch
apply lib/mario-party-3-recomp/lib/N64ModernRuntime launcher_frames.patch
grep -q pairRiding lib/mario-party-3-recomp/lib/N64Recomp-browser/patches/rt64.patch ||
    apply lib/mario-party-3-recomp/lib/rt64 rt64.patch src/hle/rt64_game_frame.cpp
apply lib/mario-party-3-recomp/lib/rt64 prebuild.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend renderer.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend controls.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend mods.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend pages.patch
apply lib/mario-party-3-recomp/lib/RecompFrontend quit.patch
grep -q 'This should never ever ever happen' lib/mario-party-3-recomp/lib/RecompFrontend/recompui/src/elements/ui_document.cpp &&
    apply lib/mario-party-3-recomp/lib/RecompFrontend menu_keys.patch recompui/src/elements/ui_document.cpp
for game in lib/mario-party-3-recomp lib/mario-party-2-recomp lib/mario-party-recomp; do
    # a pin that has the change already takes no patch
    git -C $game/lib/mario-party-engine grep -q reason_terminated HEAD -- src/process_threads.cpp ||
        apply $game/lib/mario-party-engine engine.patch src/process_threads.cpp
done
git -C lib/mario-party-3-recomp/lib/mario-party-engine grep -q "stands until the launcher does" HEAD -- src/netplay/room_overlay.cpp ||
    apply lib/mario-party-3-recomp/lib/mario-party-engine room.patch src/netplay/room_overlay.cpp
apply lib/mario-party-3-recomp launcher.patch src/main/main.cpp
apply lib/mario-party-3-recomp config.patch src/game/config.cpp
