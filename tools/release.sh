#!/usr/bin/env bash
# Builds the combined program's release, for Windows and for Linux, and publishes both as one GitHub release. A
# release is built where the three games' ROMs are (README, Building) and holds nothing from them: the player's
# launcher asks for theirs.
#
#     tools/release.sh windows   # in the Windows cross-build image: tools/build_windows.sh, out/<name>-windows-x64.zip
#     tools/release.sh linux     # in MP3's Linux build image: tools/build.sh, out/<name>-linux-x64.tar.gz
#     tools/release.sh boot windows [program args...]   # Git Bash on Windows: the zip booted from a new folder by
#                                                       # $BOOT_RELEASE, out/boot-windows
#     tools/release.sh publish [--prerelease]   # both archives, built from this commit: the release v<version> (gh
#                                               # signed in), marked a prerelease with --prerelease
#
# The version is COMBINED_VERSION in cmake/inject.cmake, the name <program id>-v<version>. One release carries every
# change merged since the last: each change adds what the player gets to releases/next.md, and a release is a commit
# of main that bumps COMBINED_VERSION and moves releases/next.md to releases/v<version>.md, its notes. Both builds and
# the publish run on that commit, with a clean tree and the submodules on their pins: each build records the commit
# it was built from (out/<archive>.commit), and publish refuses archives from another one, a commit not on
# origin/main or still holding releases/next.md, a version with no notes, a tag that exists, or a zip that hasn't
# booted as it is (its .booted, the zip's SHA-256). The builds refuse a release commit that left releases/next.md
# beside releases/v<version>.md (next.md last changed no later than the commit that added the version's notes), so a
# leftover is caught before the builds and the boot, not after them; a change's own test build, where next.md came
# after the last release's notes, builds as before.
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

notes_moved() {
    # A release commit adds releases/<tag>.md; a releases/next.md it left behind last changed no later than that.
    [ -e releases/next.md ] && [ -f "releases/$tag.md" ] || return 0
    local notes next
    notes=$(git log -1 --format=%H --diff-filter=A -- "releases/$tag.md")
    next=$(git log -1 --format=%H -- releases/next.md)
    [ -n "$notes" ] && [ -n "$next" ] || return 0
    ! git merge-base --is-ancestor "$next" "$notes" ||
        { echo "releases/next.md is still here beside releases/$tag.md: move its lines there and delete it" >&2; exit 1; }
}

case "${1:-}" in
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
    COMBINED_PLAIN=0 bash tools/build.sh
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
    [ ! -e releases/next.md ] || { echo "releases/next.md is still here: move it to releases/$tag.md" >&2; exit 1; }
    [ -f "releases/$tag.md" ] || { echo "no releases/$tag.md" >&2; exit 1; }
    git fetch -q origin main
    git merge-base --is-ancestor "$commit" origin/main || { echo "$commit is not on origin/main" >&2; exit 1; }
    ! gh release view "$tag" > /dev/null 2>&1 || { echo "release $tag exists: bump COMBINED_VERSION first" >&2; exit 1; }
    gh release create "$tag" "${kind[@]}" --target "$commit" --title "$program $tag" \
        --notes-file "releases/$tag.md" "${files[@]}"
    ;;
*)
    sed -n '2,29p' "$0" | sed 's/^# \{0,1\}//'
    exit 1
    ;;
esac
