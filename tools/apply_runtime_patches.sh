#!/usr/bin/env bash
# Patches the three games' runtimes: N64Recomp-browser's patches into each game's lib/ (as each game's own build does),
# then runtime-patches/slots.patch into the host game's N64ModernRuntime (MP3's), which the combined program links,
# runtime-patches/launcher.patch into MP3's main.cpp: its launcher calls src/launcher.cpp's, which asks for all three
# ROMs, and the launcher shows the program's own version (COMBINED_VERSION), where cmake/inject.cmake defines
# COMBINED_LAUNCHER (a plain MP3 build of the same checkout keeps its own), and runtime-patches/config.patch into MP3's
# config.cpp: its Graphics tab gets src/settings.cpp's options too, where inject.cmake defines COMBINED_SETTINGS.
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
        [ $# -lt 3 ] || git -C "$1" checkout -q -- "${@:3}"
        git -C "$1" apply --whitespace=nowarn "$patch"
        echo "$2: applied"
    fi
}
apply lib/mario-party-3-recomp/lib/N64ModernRuntime slots.patch
apply lib/mario-party-3-recomp launcher.patch src/main/main.cpp
apply lib/mario-party-3-recomp config.patch src/game/config.cpp
# mario-party-engine's mp_crash_report::fail and the running game's name beside its scene words (src/combined.cpp's
# missing_function), in all three games' engines, so the report's Game is one layout in the program; a game whose
# engine has it already is left as it is. A stopgap: drop these lines and the patch once all three games pin an engine
# with mario-party-engine #175 merged.
for game in lib/mario-party-3-recomp lib/mario-party-2-recomp lib/mario-party-recomp; do
    apply $game/lib/mario-party-engine crash_fail.patch src/crash_report.cpp src/crash_report.h
done
# mario-party-engine's mp_netplay::set_extra_save, in MP3's engine (the one netplay the program links, src/online.cpp):
# the program's own files (the guests' minigame records, the Mini-Game Room's played list) go with the host's save. A
# stopgap: drop this line and the patch once MP3 pins an engine with mario-party-engine #235 merged.
apply lib/mario-party-3-recomp/lib/mario-party-engine extra_save.patch src/netplay/netplay.h src/netplay/session.cpp \
    src/netplay/engine_native.h src/netplay/engine_native.cpp
