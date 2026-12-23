#!/usr/bin/env bash
# The combined program's own patches of a guest game (mp1-patches/*.c, mp2-patches/*.c), in that game's patches/ for its
# build only, as combined_*.c, which its Makefile takes:
#   tools/guest_patches.sh mp1|mp2 in    copy them in, before the game's part of the combined build (tools/build.sh,
#                                        tools/build_windows.sh)
#   tools/guest_patches.sh mp1|mp2 out   take them out again, before a plain build of the game in the same checkout
# patches.elf is linked again after a change: the Makefile relinks for a newer object, not for one gone.
#
# They patch only functions the game's own patches and hooks leave alone: the link refuses a function patched twice, and
# the game's patches.toml one its us.toml hooks (tools/mp3_patches.sh handles both for MP3's, which needs it).
set -euo pipefail
cd "$(dirname "$0")/.."
case "$1" in
    mp1) game=lib/mario-party-recomp ;;
    mp2) game=lib/mario-party-2-recomp ;;
    *) echo "guest_patches.sh: mp1 or mp2, not '$1'"; exit 1 ;;
esac
ours=$1-patches
changed=0
# One of ours since deleted here, still among the game's.
for dest in $game/patches/combined_*.c; do
    [ -e "$dest" ] || continue
    f=$ours/${dest##*/combined_}
    [ "$2" = in ] && [ -e "$f" ] && continue
    rm -f "$dest" "${dest%.c}.o" "${dest%.c}.d"
    changed=1
done
if [ "$2" = in ]; then
    # Each native's address its own, as tools/build.sh checks for MP3's: two at one address end the program at its start.
    dup=$( { grep -ohE '[A-Za-z_][A-Za-z_0-9]* *= *0x8F[0-9A-Fa-f]+' $ours/*.c $game/patches/syms.ld || true; } |
        tr -d ' ' | sort -u | awk -F= '{ a = toupper($2); n[a] = n[a] " " $1; c[a]++ } END { for (a in c) if (c[a] > 1) print a ":" n[a] }')
    [ -z "$dup" ] || { echo "$1 natives at one address (give one of each another):"; echo "$dup"; exit 1; }
    for f in $ours/*.c; do
        dest=$game/patches/combined_$(basename "$f")
        cmp -s "$f" "$dest" || { cp "$f" "$dest"; changed=1; }
    done
fi
if [ $changed = 1 ]; then rm -f $game/patches/patches.elf; fi
