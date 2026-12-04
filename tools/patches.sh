#!/usr/bin/env bash
# The combined program's own patches of each game (mp2-patches/*.c, mp3-patches/*.c), in that game's patches/ for its
# build here only, as combined_*.c, which its Makefile takes:
#   tools/patches.sh <mp2|mp3> in    copy them in, before the game's build (tools/build.sh, tools/build_windows.sh)
#   tools/patches.sh <mp2|mp3> out   take them out again, before a plain build of the game
# A plain build's patches.elf is linked again without them: its Makefile relinks for a newer object, not for one gone.
set -euo pipefail
cd "$(dirname "$0")/.."
case "${1:-}" in
mp2) game=lib/mario-party-2-recomp ;;
mp3) game=lib/mario-party-3-recomp ;;
*) echo "usage: tools/patches.sh <mp2|mp3> <in|out>"; exit 1 ;;
esac
changed=0
for f in "$1"-patches/*.c; do
    [ -e "$f" ] || continue
    dest=$game/patches/combined_$(basename "$f")
    if [ "$2" = in ]; then
        cmp -s "$f" "$dest" || { cp "$f" "$dest"; changed=1; }
    elif [ -e "$dest" ]; then
        rm -f "$dest" "${dest%.c}.o" "${dest%.c}.d"
        changed=1
    fi
done
if [ $changed = 1 ]; then rm -f $game/patches/patches.elf; fi
