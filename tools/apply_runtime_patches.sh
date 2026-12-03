#!/usr/bin/env bash
# Patches the two games' runtimes: N64Recomp-browser's patches into each game's lib/ (as each game's own build does),
# then runtime-patches/slots.patch into the host game's N64ModernRuntime (MP3's), which the combined program links.
# MP2's own lib/ is built only for its game code and headers; the slot patch adds declarations, no layouts, so MP2's
# objects built without it link against MP3's patched runtime. Safe to run again: a patch already in is left alone, and an older one swapped for it.
set -euo pipefail
cd "$(dirname "$0")/.."
for game in lib/mario-party-3-recomp lib/mario-party-2-recomp; do
    (cd "$game" && cmake -P lib/N64Recomp-browser/patches/apply.cmake lib)
done
rt=lib/mario-party-3-recomp/lib/N64ModernRuntime
patch="$PWD/runtime-patches/slots.patch"
# The copy of the patch last applied, kept in the runtime's .git dir: a changed patch takes the old one out first.
applied="$(git -C "$rt" rev-parse --absolute-git-dir)/slots-applied.patch"
if [ -f "$applied" ] && ! cmp -s "$applied" "$patch"; then
    git -C "$rt" apply --reverse --whitespace=nowarn "$applied"
    rm "$applied"
    echo "slots.patch: the older one taken out"
fi
if git -C "$rt" apply --reverse --check "$patch" 2> /dev/null; then
    echo "slots.patch: in already"
else
    git -C "$rt" apply --whitespace=nowarn "$patch"
    echo "slots.patch: applied"
fi
cp "$patch" "$applied"
