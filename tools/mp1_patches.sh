#!/usr/bin/env bash
# The combined program's own MP1 patches (mp1-patches/*.c), in MP1's patches/ for its build only, as combined_*.c,
# which its Makefile takes:
#   tools/mp1_patches.sh in    copy them in, before MP1's part of the combined build (tools/build.sh, tools/build_windows.sh)
#   tools/mp1_patches.sh out   take them out again, before a plain MP1 build of the same checkout
# patches.elf is linked again after a change: the Makefile relinks for a newer object, not for one gone.
#
# They patch only functions MP1's own patches and hooks leave alone: the link refuses a function patched twice, and MP1's
# patches.toml one its us.toml hooks (tools/mp3_patches.sh handles both for MP3's, which needs it).
set -euo pipefail
cd "$(dirname "$0")/.."
mp1=lib/mario-party-recomp
changed=0
# One of ours since deleted here, still among MP1's.
for dest in $mp1/patches/combined_*.c; do
    [ -e "$dest" ] || continue
    f=mp1-patches/${dest##*/combined_}
    [ "$1" = in ] && [ -e "$f" ] && continue
    rm -f "$dest" "${dest%.c}.o" "${dest%.c}.d"
    changed=1
done
if [ "$1" = in ]; then
    # Each native's address its own, as tools/build.sh checks for MP3's: two at one address end the program at its start.
    dup=$( { grep -ohE '[A-Za-z_][A-Za-z_0-9]* *= *0x8F[0-9A-Fa-f]+' mp1-patches/*.c $mp1/patches/syms.ld || true; } |
        tr -d ' ' | sort -u | awk -F= '{ a = toupper($2); n[a] = n[a] " " $1; c[a]++ } END { for (a in c) if (c[a] > 1) print a ":" n[a] }')
    [ -z "$dup" ] || { echo "MP1 natives at one address (give one of each another):"; echo "$dup"; exit 1; }
    for f in mp1-patches/*.c; do
        dest=$mp1/patches/combined_$(basename "$f")
        cmp -s "$f" "$dest" || { cp "$f" "$dest"; changed=1; }
    done
fi
if [ $changed = 1 ]; then rm -f $mp1/patches/patches.elf; fi
