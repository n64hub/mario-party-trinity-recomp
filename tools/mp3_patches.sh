#!/usr/bin/env bash
# The combined program's own MP3 patches (mp3-patches/*.c), in MP3's patches/ for its build only, as combined_*.c,
# which its Makefile takes:
#   tools/mp3_patches.sh in    copy them in, before the combined build (tools/build.sh, tools/build_windows.sh)
#   tools/mp3_patches.sh out   take them out again, before a plain MP3 build
# A plain build's patches.elf is linked again without them: its Makefile relinks for a newer object, not for one gone.
set -euo pipefail
cd "$(dirname "$0")/.."
mp3=lib/mario-party-3-recomp
changed=0
for f in mp3-patches/*.c; do
    dest=$mp3/patches/combined_$(basename "$f")
    if [ "$1" = in ]; then
        cmp -s "$f" "$dest" || { cp "$f" "$dest"; changed=1; }
    elif [ -e "$dest" ]; then
        rm -f "$dest" "${dest%.c}.o" "${dest%.c}.d"
        changed=1
    fi
done
if [ $changed = 1 ]; then rm -f $mp3/patches/patches.elf; fi
