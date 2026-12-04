#!/usr/bin/env bash
# The combined program's own MP3 patches (mp3-patches/*.c), in MP3's patches/ for its build only, as combined_*.c,
# which its Makefile takes:
#   tools/mp3_patches.sh in    copy them in, before the combined build (tools/build.sh, tools/build_windows.sh)
#   tools/mp3_patches.sh out   take them out again, before a plain MP3 build
# A plain build's patches.elf is linked again without them: its Makefile relinks for a newer object, not for one gone.
set -euo pipefail
cd "$(dirname "$0")/.."
mp3=lib/mario-party-3-recomp
mkdir -p build

# MP3's hooks ([[patches.hook]] in its us.toml) of a function a combined patch replaces: the patch does their work
# itself (mp3-patches/roulette.c calls recomp_hud_cursor_at, as MP3's hook of its roulette does), and the hook would
# never be reached, which MP3's patches.toml refuses by its hook_configs check. So for the combined build the patches'
# run reads us.combined.toml, us.toml without those hooks, and patches.toml names it there; out puts both back. The
# link's check of the same (N64Recomp's recomp_hooked_function_replaced_by_a_patch_<name>, defined by both the game's
# run and the patches') is left to plain MP3's build too: the functions are listed in build/combined_hooks.txt, for
# cmake/inject.cmake to rename the patches' symbol of each.
combined_hooks() {
    if [ "$1" != in ]; then
        rm -f $mp3/us.combined.toml build/combined_hooks.txt
        git -C $mp3 checkout -q -- patches.toml
        return
    fi
    local patched
    patched=" $(grep -ho 'RECOMP_PATCH [^(]*(' mp3-patches/*.c | sed 's/($//' | awk '{print $NF}' | sort -u | paste -sd' ') "
    rm -f build/combined_hooks.txt
    # A table ([[...]] or [...]) and the lines up to the next one go together, dropped together where it is a hook of a
    # patched function (the comments heading the table after it with it: this copy is only read for the check).
    awk -v patched="$patched" '
        function flush() {
            if (hook && index(patched, " " fn " ")) print fn > "build/combined_hooks.txt"; else printf "%s", buf
            buf = ""; hook = 0; fn = ""
        }
        /^\[/ { flush(); hook = ($0 ~ /^\[\[patches\.hook\]\]/) }
        hook && /^func *=/ { fn = $0; sub(/^func *= *"/, "", fn); sub(/".*/, "", fn) }
        { buf = buf $0 "\n" }
        END { flush() }
    ' $mp3/us.toml > build/us.combined.toml
    touch build/combined_hooks.txt
    cmp -s build/us.combined.toml $mp3/us.combined.toml || { cp build/us.combined.toml $mp3/us.combined.toml; touch $mp3/patches.toml; }
    if ! grep -q '^hook_configs = \[ "us.combined.toml" \]' $mp3/patches.toml; then
        grep -q '^hook_configs = \[ "us.toml" \]' $mp3/patches.toml ||
            { echo "MP3's patches.toml has no hook_configs = [ \"us.toml\" ] to point at us.combined.toml" >&2; exit 1; }
        sed -i 's/^hook_configs = \[ "us.toml" \]/hook_configs = [ "us.combined.toml" ]/' $mp3/patches.toml
    fi
}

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
combined_hooks "$1"
