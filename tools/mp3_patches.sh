#!/usr/bin/env bash
# The combined program's own MP3 patches (mp3-patches/*.c and their headers), in MP3's patches/ for its build only, as
# combined_*, which its Makefile takes:
#   tools/mp3_patches.sh in    copy them in, before the combined build (tools/build.sh, tools/build_windows.sh)
#   tools/mp3_patches.sh out   take them out again, before a plain MP3 build
# The program's own hooks in MP3's code (mp3-patches/hooks.toml) go at the end of MP3's us.toml the same way, after the
# line in `mark`. The game's run (MP3's tools/recompile.sh) reads that file too, so it comes after `in` here, or `out`.
# A plain build's patches.elf is linked again without them: its Makefile relinks for a newer object, not for one gone.
#
# MP3's hooks ([[patches.hook]] in its us.toml) of a function a combined patch replaces: the patch does their work
# itself (mp3-patches/roulette.c calls recomp_hud_cursor_at, as MP3's hook of its roulette does), and the hook would
# never be reached, which MP3's patches.toml refuses by its hook_configs check. So for the combined build the patches'
# run reads us.combined.toml, us.toml without those hooks, and patches.toml names it there; out puts both back. The
# link's check of the same (N64Recomp's recomp_hooked_function_replaced_by_a_patch_<name>, defined by both the game's
# run and the patches') is left to plain MP3's build too: the functions are listed in build/combined_hooks.txt, which
# the builds pass to cmake/inject.cmake as COMBINED_HOOKS, to rename the patches' symbol of each.
set -euo pipefail
cd "$(dirname "$0")/.."
mp3=lib/mario-party-3-recomp
changed=0
mark="# The hooks of the program this is part of, until tools/mp3_patches.sh out:"
mkdir -p build
awk -v mark="$mark" '{ line = $0; sub(/\r$/, "", line) } line == mark { exit } { print }' $mp3/us.toml > build/us.toml
if [ "$1" = in ]; then { echo "$mark"; cat mp3-patches/hooks.toml; } >> build/us.toml; fi
cmp -s build/us.toml $mp3/us.toml || cp build/us.toml $mp3/us.toml
# On the way in, only one of ours since renamed or deleted here, still among MP3's: beside its new name it patches the
# same functions twice, which the link refuses. On the way out, all of them.
for dest in $mp3/patches/combined_*.c $mp3/patches/combined_*.h; do
    [ -e "$dest" ] || continue
    [ "$1" = in ] && [ -e "mp3-patches/${dest##*/combined_}" ] && continue
    rm -f "$dest" "${dest%.c}.o" "${dest%.c}.d"
    changed=1
done
if [ "$1" = in ]; then
    for f in mp3-patches/*.c mp3-patches/*.h; do
        dest=$mp3/patches/combined_$(basename "$f")
        cmp -s "$f" "$dest" || { cp "$f" "$dest"; changed=1; }
    done
fi

patched=" $(grep -ho 'RECOMP_PATCH [^(]*(' mp3-patches/*.c | sed 's/($//' | awk '{print $NF}' | sort -u | paste -sd' ') "
# MP3's own patches of a function a combined patch replaces (MP3's patches/backdrops.c and mp3-patches/boards.c both
# patch func_8000B108_main, which the link refuses as a duplicate): for the combined build MP3's is renamed mp3_<name>,
# a plain function, which the combined patch calls for what it leaves to MP3. The combined patch's is declared before it,
# for the rest of MP3's file to use (its patches/dice_number.c gives func_800DAF1C_shared_board_000EEB3C to an object).
# out puts MP3's files back.
names=$(echo $patched | tr ' ' '|')
if [ "$1" = in ]; then theirs="^RECOMP_PATCH [^(]* ($names)\("; else theirs="^([^(]*|.*; [^(]*) mp3_($names)\("; fi
for f in $(grep -lE "$theirs" $mp3/patches/*.c || true); do
    case $(basename "$f") in combined_*) continue ;; esac
    if [ "$1" = in ]; then
        sed -i -E "s/^RECOMP_PATCH ([^(]*) ($names)(\(.*\)) \{/\1 \2\3; \1 mp3_\2\3 {/; s/^RECOMP_PATCH ([^(]*) ($names)\(/\1 mp3_\2(/" "$f"
    else
        git -C $mp3 checkout -q -- "patches/$(basename "$f")"
    fi
    changed=1
done
if [ $changed = 1 ]; then rm -f $mp3/patches/patches.elf; fi

# An object an earlier build made from a header since gone (MP3's pin moved past it): its .d still names the header, which
# make then has no rule to make. Made again without it.
(
    cd $mp3/patches
    for d in *.d; do
        [ -e "$d" ] || continue
        while read -r h; do
            [ -e "$h" ] || { rm -f "$d" "${d%.d}.o"; break; }
        done < <(grep -oE '[^ ]+\.h' "$d" | sort -u)
    done
)

if [ "$1" != in ]; then
    rm -f $mp3/us.combined.toml build/combined_hooks.txt
    git -C $mp3 checkout -q -- patches.toml
    exit 0
fi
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
