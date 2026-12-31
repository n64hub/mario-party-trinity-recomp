#!/usr/bin/env bash
# Builds the combined program for Windows, cross-built on Linux in the Windows image the games' own Windows builds
# are made in (clang-cl, lld-link and the Windows SDK; its xwin-build builds one game's checkout):
#   1. MP2, by its own CMakeLists.txt, in lib/mario-party-2-recomp/build/xwin-windows, with mp2-patches/*.c among its
#      patches (tools/guest_patches.sh), what they call of src/combined.cpp stood in for by cmake/guest_natives.cmake;
#   2. MP2's game, all of it but its main.cpp (RecompiledFuncs, PatchesLib and its game/ and engine sources), with
#      every name it defines renamed mp2_<name> (tools/coff_names.py), in its definition and in every MP2 object that
#      uses it, listed in MP2's link order in build/mp2-windows/objs.txt. This is the Linux build's partial link and
#      local names (tools/build.sh) in COFF, which has no partial link: MP2's 191-249 names that MP3 has too never meet
#      MP3's, and what MP2 calls outside itself (the runtime, RT64, RecompFrontend, the C runtime) is MP3's. The names
#      kept are the ones Linux keeps: C++ inline functions and templates and the static data they hold, one copy and
#      one state with MP3's. src/combined.cpp's five and src/online.cpp's two are named as on Linux
#      (mp2_register_overlays and the rest), and MP2's engine's netplay is left out for MP3's, as on Linux;
#   3. MP1 the same way (lib/mario-party-recomp, build/mp1-windows, mp1_*), with mp1-patches/*.c;
#   4. MP3 by its own CMakeLists.txt with cmake/inject.cmake, adding both guests' objects (each, in its game's order)
#      and src/combined.cpp, and with mp3-patches/*.c among its patches (tools/mp3_patches.sh), in
#      lib/mario-party-3-recomp/build/xwin-windows, then staged in build/windows with what it reads beside it.
# Run it in that image, from the copy's root:  tools/build_windows.sh [<jobs>]
# The ROMs: lib/mario-party-{2,3}-recomp/roms/marioparty{2,3}.us.z64 and lib/mario-party-recomp/roms/marioparty.us.z64,
# or the same names in roms/, never in git. The program's launcher asks for all three at its first start and keeps them
# in its config folder.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
jobs="${1:-$(nproc)}"
command -v xwin-build > /dev/null || { echo "build_windows.sh: run it in the Windows cross-build image (xwin-build)"; exit 1; }
objcopy=$(command -v llvm-objcopy || command -v llvm-objcopy-22) nm=$(command -v llvm-nm || command -v llvm-nm-22)
git config --global --add safe.directory '*'
mkdir -p build
bash tools/apply_runtime_patches.sh
# The guests' netplay code fills MP3's netplay hooks (src/online.cpp): one layout in all three engines, or no build.
bash tools/netplay_layout.sh
# A ROM in roms/ (release.sh's other place for them) is linked into its recomp's roms/, where its recompile reads it.
for g in mario-party-recomp:marioparty mario-party-2-recomp:marioparty2 mario-party-3-recomp:marioparty3; do
    rom=${g#*:}.us.z64 dir=lib/${g%%:*}/roms
    [ -f $dir/$rom ] || [ ! -f roms/$rom ] || { mkdir -p $dir && ln -sf ../../../roms/$rom $dir/$rom; }
done
step() { echo "== $* ($(date +%T))"; }

# A guest game: its recomp in lib/<dir>, built by its own CMakeLists.txt (target <target>), then its objects but its
# main.cpp's renamed <p>_* into build/<p>-windows/objs, listed in its link order in build/<p>-windows/objs.txt. MP2 is
# p=mp2, MP1 p=mp1. <include>, where given, is read by its project().
guest() {
    local dir=lib/$1 target=$2 p=$3 name=$4 include=${5:-}
    step "$name: recompile and build"
    (cd $dir && xwin-build "$jobs" $target ${include:+"-DCMAKE_PROJECT_${target}_INCLUDE=$include"})
    # Its objects are found by name in the build folder below, so what an earlier build made from a source since
    # deleted would be linked in: ninja deletes what it once built and its build no longer makes.
    ninja -C $dir/build/xwin-windows -t cleandead > /dev/null

    step "$name: its names renamed"
    local b=$dir/build/xwin-windows/CMakeFiles out=build/$p-windows objs=() maps=() i
    # The patches before the recompiled code: a patched function is weak in both, and the first one linked is the one
    # kept, as in the game's own link.
    # Not its engine's netplay (src/online.cpp): its calls of it, left unrenamed, link to MP3's, the program's one.
    for sub in PatchesLib RecompiledFuncs $target; do
        [ -d $b/$sub.dir ] || { echo "no $b/$sub.dir"; exit 1; }
        mapfile -t -O ${#objs[@]} objs < <(find $b/$sub.dir -name '*.obj' ! -name 'main.cpp.obj' ! -name '*_bytes.c.obj' \
            ! -path '*/mario-party-engine/src/netplay/*' | sort)
    done
    rm -rf $out && mkdir -p $out/objs
    python3 tools/coff_names.py $p $out "${objs[@]}"
    mapfile -t maps < $out/maps.txt
    # Each object renamed in parallel, numbered in link order.
    for i in "${!objs[@]}"; do
        printf '%s\0%s\0%s\0' "${maps[$i]}" "${objs[$i]}" "$(printf '%s/objs/%05d.obj' $out "$i")"
    done | xargs -0 -n 3 -P "$jobs" "$objcopy" --redefine-syms
    "$nm" -u $out/objs/*.obj 2> /dev/null | grep " ${p}_goto_hook\$" > /dev/null ||
        { echo "$name's objects: no call of mp_survey_goto left to hook"; exit 1; }
    ls "$root"/$out/objs/*.obj > $out/objs.txt
    echo "  ${#objs[@]} objects, $(du -ch $out/objs/*.obj | tail -1 | cut -f1)"
}

bash tools/guest_patches.sh mp2 in
guest mario-party-2-recomp MarioParty2Recompiled mp2 MP2 "$root/cmake/guest_natives.cmake"
bash tools/guest_patches.sh mp1 in
guest mario-party-recomp MarioPartyRecompiled mp1 MP1 "$root/cmake/guest_natives.cmake"

step "MP3 with MP2 and MP1"
mp3=lib/mario-party-3-recomp
bash tools/mp3_patches.sh in
(cd $mp3 && xwin-build "$jobs" MarioParty3Recompiled -DCMAKE_PROJECT_MarioParty3Recompiled_INCLUDE="$root/cmake/inject.cmake" \
    -DCOMBINED_MP2_OBJECTS="$root/build/mp2-windows/objs.txt" -DCOMBINED_MP1_OBJECTS="$root/build/mp1-windows/objs.txt" \
    -DCOMBINED_HOOKS="$(sort -u "$root"/build/combined_hooks.txt | paste -sd';')" \
    -DCOMBINED_GUEST_CODES="$root/lib/mario-party-2-recomp/build/xwin-windows/mario-party-engine/src/netplay/game_code.txt;$root/lib/mario-party-recomp/build/xwin-windows/mario-party-engine/src/netplay/game_code.txt")

step "stage (build/windows)"
rm -rf build/windows && mkdir -p build/windows
# The program under its own name, and its launcher entry, both from cmake/inject.cmake.
b=$mp3/build/xwin-windows
cp $b/$(cat $b/program_id.txt).exe $b/*.dll $b/recomplauncher.json $mp3/recompcontrollerdb.txt build/windows/
cp -r $mp3/assets build/windows/
ls -l build/windows
step done
