#!/usr/bin/env bash
# Builds the combined program's release, for Windows and for Linux, and publishes both as one GitHub release. A
# release is built where the three games' ROMs are (README, Building) and holds nothing from them: the player's
# launcher asks for theirs.
#
#     tools/release.sh notes     # moves the lines in releases/next/ to releases/v<version>.md (after the version bump)
#     tools/release.sh windows   # in the Windows cross-build image: tools/build_windows.sh, out/<name>-windows-x64.zip
#     tools/release.sh linux     # in MP3's Linux build image: tools/build.sh, out/<name>-linux-x64.tar.gz
#     tools/release.sh boot windows [program args...]   # Git Bash on Windows: the zip booted from a new folder by
#                                                       # $BOOT_RELEASE, out/boot-windows
#     tools/release.sh publish [--prerelease]   # both archives, built from this commit: the release v<version> (gh
#                                               # signed in), marked a prerelease with --prerelease
#
# The version is COMBINED_VERSION in cmake/inject.cmake, the name <program id>-v<version>. One release carries every
# change merged since the last: each change adds what the player gets as a file of its own, releases/next/<change>.md
# (while all wrote to one file, most merges of two changes conflicted in it), and a release is a commit of main that
# bumps COMBINED_VERSION and moves those files' lines to releases/v<version>.md, its notes. `notes` moves them, oldest
# change first, to the end of the version's notes, making that file if there is none; run it again for a change that
# landed meanwhile. A releases/next.md, the one file from before, is moved the same way. Both builds and the publish
# run on that commit, with a clean tree and the submodules on their pins: each build records the commit it was built
# from (out/<archive>.commit), and publish refuses archives from another one, a commit not on origin/main or still
# holding a change's file, a version with no notes, a tag that exists, or a zip that hasn't booted as it is (its
# .booted, the zip's SHA-256). The builds refuse a release commit that left a change's file beside
# releases/v<version>.md (last changed no later than the commit that added the version's notes), so a leftover is
# caught before the builds and the boot, not after them; a change's own test build, whose file came after the last
# release's notes, builds as before.
#
# boot windows runs BOOT_RELEASE (<archive> <rom> <game id> <dir> [program args...], as the games' own recomps' release
# steps run it) on the zip: MP3's ROM as the program's own (marioparty3.n64.us.1.0) and MP2's and MP1's beside it as
# the launcher stores them (BOOT_MORE_ROMS), each from roms/ or where README, Building puts it, started with --boot into
# MP3's game. Its play plan is the one named <name> (BOOT_PLAN_ID), not MP3's own: the program's game id is MP3's, but
# its plan reaches MP2's and MP1's minigames too, which a survey request can name (src/combined.cpp,
# __wrap_mp_survey_goto). A boot that passes writes the zip's .booted, which publish asks for.
set -euo pipefail
cd "$(dirname "$0")/.."

program=$(sed -n 's/^set(COMBINED_PROGRAM_NAME "\(.*\)")$/\1/p' cmake/inject.cmake)
name=$(printf '%s' "$program" | tr -cd 'A-Za-z0-9')
version=$(sed -n 's/^set(COMBINED_VERSION "\(.*\)")$/\1/p' cmake/inject.cmake)
[ -n "$name" ] && [ -n "$version" ] || { echo "no COMBINED_PROGRAM_NAME or COMBINED_VERSION in cmake/inject.cmake" >&2; exit 1; }
tag="v$version"
archive="out/$name-$tag"
commit=$(git rev-parse HEAD)

clean() {
    # The submodules are patched by the build (tools/apply_runtime_patches.sh), so only their commits count.
    [ -z "$(git status --porcelain --ignore-submodules=dirty)" ] || { echo "the tree has uncommitted changes" >&2; exit 1; }
    ! git submodule status | grep -q '^[^ ]' || { echo "a submodule is not on its pin (git submodule update)" >&2; exit 1; }
}

# The files of the changes no release carries yet.
pending() { git ls-files -- releases/next releases/next.md; }

notes_moved() {
    # A release commit adds releases/<tag>.md; a change's file it left behind last changed no later than that.
    [ -f "releases/$tag.md" ] || return 0
    local notes f
    notes=$(git log -1 --format=%H --diff-filter=A -- "releases/$tag.md")
    [ -n "$notes" ] || return 0
    while IFS= read -r f; do
        ! git merge-base --is-ancestor "$(git log -1 --format=%H -- "$f")" "$notes" ||
            { echo "$f is still here beside releases/$tag.md: run tools/release.sh notes" >&2; exit 1; }
    done < <(pending)
}

case "${1:-}" in
notes)
    [ -n "$(pending)" ] || { echo "releases/next/ holds nothing" >&2; exit 1; }
    ! gh release view "$tag" > /dev/null 2>&1 || { echo "release $tag exists: bump COMBINED_VERSION first" >&2; exit 1; }
    while IFS=' ' read -r _ f; do
        sed -e '$a\' "$f" >> "releases/$tag.md"   # $a\ ends a last line that has no newline
        git rm -qf -- "$f"
        echo "$f -> releases/$tag.md"
    done < <(pending | while IFS= read -r f; do
        landed=$(git log -1 --format=%ct -- "$f")
        echo "${landed:-9999999999} $f"   # one not committed yet is the newest
    done | sort -n)
    git add "releases/$tag.md"
    ;;
windows)
    clean
    notes_moved
    bash tools/build_windows.sh
    mkdir -p out && rm -rf "$archive-windows-x64" "$archive-windows-x64.zip"
    cp -r build/windows "$archive-windows-x64"
    (cd out && cmake -E tar cf "$name-$tag-windows-x64.zip" --format=zip "$name-$tag-windows-x64")
    echo "$commit" > "$archive-windows-x64.zip.commit"
    ls -l "$archive-windows-x64.zip"
    ;;
linux)
    clean
    notes_moved
    bash tools/build.sh
    mkdir -p out && rm -rf "$archive-linux-x64" "$archive-linux-x64.tar.gz"
    cp -r build/stage "$archive-linux-x64"
    tar -C out -czf "$archive-linux-x64.tar.gz" "$name-$tag-linux-x64"
    echo "$commit" > "$archive-linux-x64.tar.gz.commit"
    ls -l "$archive-linux-x64.tar.gz"
    ;;
boot)
    [ "${2:-}" = windows ] || { echo "usage: tools/release.sh boot windows [program args...]" >&2; exit 1; }
    boot=${BOOT_RELEASE:-}
    [ -n "$boot" ] && [ -f "$boot" ] || {
        echo "set BOOT_RELEASE to the script that boots a release archive: <archive> <rom> <game id> <dir> [args...]" >&2
        exit 1
    }
    # rom <file> <recomp>: the ROM in roms/, or in its recomp's roms/ (README, Building).
    rom() {
        for f in "roms/$1" "lib/$2/roms/$1"; do [ -f "$f" ] && { echo "$f"; return; }; done
        echo "no $1 in roms/ or lib/$2/roms/" >&2
        exit 1
    }
    mp3=$(rom marioparty3.us.z64 mario-party-3-recomp)
    mp2=$(rom marioparty2.us.z64 mario-party-2-recomp)
    mp1=$(rom marioparty.us.z64 mario-party-recomp)
    BOOT_MORE_ROMS="marioparty2.n64.us.1.0=$mp2 marioparty.n64.us.1.0=$mp1" BOOT_PLAN_ID=$name \
        bash "$boot" "$archive-windows-x64.zip" "$mp3" marioparty3.n64.us.1.0 out/boot-windows "${@:3}"
    ;;
publish)
    kind=(--latest)
    case "${2:-}" in
    '') ;;
    --prerelease) kind=(--prerelease) ;;
    *) echo "publish takes --prerelease or nothing" >&2; exit 1 ;;
    esac
    clean
    files=("$archive-windows-x64.zip" "$archive-linux-x64.tar.gz")
    for f in "${files[@]}"; do
        [ "$(cat "$f.commit" 2> /dev/null)" = "$commit" ] || { echo "$f is not built from $commit" >&2; exit 1; }
    done
    [ "$(cat "${files[0]}.booted" 2> /dev/null)" = "$(sha256sum "${files[0]}" | cut -d' ' -f1)" ] ||
        { echo "${files[0]} hasn't booted as it is now: run tools/release.sh boot windows first" >&2; exit 1; }
    # Windows and Linux players of one version play together: made from the same sources and the same built patches.
    bash lib/mario-party-3-recomp/lib/mario-party-engine/tools/netplay/same_game_code.sh "${files[@]}" || exit 1
    [ -z "$(pending)" ] || { echo "not in the notes yet, run tools/release.sh notes:" $(pending) >&2; exit 1; }
    [ -f "releases/$tag.md" ] || { echo "no releases/$tag.md" >&2; exit 1; }
    git fetch -q origin main
    git merge-base --is-ancestor "$commit" origin/main || { echo "$commit is not on origin/main" >&2; exit 1; }
    ! gh release view "$tag" > /dev/null 2>&1 || { echo "release $tag exists: bump COMBINED_VERSION first" >&2; exit 1; }
    gh release create "$tag" "${kind[@]}" --target "$commit" --title "$program $tag" \
        --notes-file "releases/$tag.md" "${files[@]}"
    ;;
*)
    sed -n '2,/^set /s/^# \{0,1\}//p' "$0"
    exit 1
    ;;
esac
