#!/usr/bin/env bash
# Patches the two games' runtimes: N64Recomp-browser's patches into each game's lib/ (as each game's own build does),
# then runtime-patches/slots.patch into the host game's N64ModernRuntime (MP3's), which the combined program links.
# MP2's own lib/ is built only for its game code and headers; the slot patch adds declarations, no layouts, so MP2's
# objects built without it link against MP3's patched runtime. Safe to run again: apply.cmake puts a runtime it finds changed back first, so the patch goes on a clean one.
set -euo pipefail
cd "$(dirname "$0")/.."
for game in lib/mario-party-3-recomp lib/mario-party-2-recomp; do
    (cd "$game" && cmake -P lib/N64Recomp-browser/patches/apply.cmake lib)
done
rt=lib/mario-party-3-recomp/lib/N64ModernRuntime
patch="$PWD/runtime-patches/slots.patch"
if git -C "$rt" apply --reverse --check "$patch" 2> /dev/null; then
    echo "slots.patch: in already"
else
    git -C "$rt" apply --whitespace=nowarn "$patch"
    echo "slots.patch: applied"
fi
