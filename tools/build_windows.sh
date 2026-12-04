#!/usr/bin/env bash
# Builds the combined program for Windows, cross-built on Linux in the Windows image both games' own Windows builds
# are made in (clang-cl, lld-link and the Windows SDK; its xwin-build builds one game's checkout):
#   1. MP2, by its own CMakeLists.txt, with mp2-patches/*.c among its patches (tools/patches.sh) and stand-ins for
#      their natives in its own program, which is never run (cmake/inject_mp2.cmake), in
#      lib/mario-party-2-recomp/build/xwin-windows;
#   2. MP2's game, all of it but its main.cpp (RecompiledFuncs, PatchesLib and its game/ and engine sources), with
#      every name it defines renamed mp2_<name> (tools/coff_names.py), in its definition and in every MP2 object that
#      uses it, listed in MP2's link order in build/mp2-windows/objs.txt. This is the Linux build's partial link and local names
#      (tools/build.sh) in COFF, which has no partial link: MP2's 191-249 names that MP3 has too never meet MP3's, and
#      what MP2 calls outside itself (the runtime, RT64, RecompFrontend, the C runtime) is MP3's. The names kept are the
#      ones Linux keeps: C++ inline functions and templates and the static data they hold, one copy and one state with
#      MP3's. src/combined.cpp's five are named as on Linux (mp2_register_overlays and the rest);
#   3. MP3 by its own CMakeLists.txt with cmake/inject.cmake, adding those objects (each, in that order) and
#      src/combined.cpp, and with mp3-patches/*.c among its patches (tools/patches.sh), in
#      lib/mario-party-3-recomp/build/xwin-windows, then staged in build/windows with what it reads beside it.
# Run it in that image, from the copy's root:  tools/build_windows.sh [<jobs>]
# The ROMs: lib/mario-party-{2,3}-recomp/roms/marioparty{2,3}.us.z64, never in git; marioparty2.us.z64 beside the
# program (or COMBINED_MP2_ROM) to run it.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
jobs="${1:-$(nproc)}"
command -v xwin-build > /dev/null || { echo "build_windows.sh: run it in the Windows cross-build image (xwin-build)"; exit 1; }
objcopy=$(command -v llvm-objcopy || command -v llvm-objcopy-22) nm=$(command -v llvm-nm || command -v llvm-nm-22)
git config --global --add safe.directory '*'
mkdir -p build
bash tools/apply_runtime_patches.sh
step() { echo "== $* ($(date +%T))"; }

step "MP2: recompile and build"
mp2=lib/mario-party-2-recomp
bash tools/patches.sh mp2 in
(cd $mp2 && xwin-build "$jobs" MarioParty2Recompiled \
    -DCMAKE_PROJECT_MarioParty2Recompiled_INCLUDE="$root/cmake/inject_mp2.cmake")

step "MP2: its names renamed"
b=$mp2/build/xwin-windows/CMakeFiles
# The patches before the recompiled code: a patched function is weak in both, and the first one linked is the one
# kept, as in MP2's own link.
objs=()
for dir in PatchesLib RecompiledFuncs MarioParty2Recompiled; do
    [ -d $b/$dir.dir ] || { echo "no $b/$dir.dir"; exit 1; }
    mapfile -t -O ${#objs[@]} objs < <(find $b/$dir.dir -name '*.obj' ! -name 'main.cpp.obj' ! -name '*_bytes.c.obj' | sort)
done
out=build/mp2-windows
rm -rf $out && mkdir -p $out/objs
python3 tools/coff_names.py $out "${objs[@]}"
# Each object renamed in parallel, numbered in link order.
for i in "${!objs[@]}"; do
    map=$out/names.txt
    [[ "${objs[$i]}" == */survey.cpp.obj ]] && map=$out/survey.txt
    printf '%s\0%s\0%s\0' "$map" "${objs[$i]}" "$(printf '%s/objs/%05d.obj' $out "$i")"
done | xargs -0 -n 3 -P "$jobs" "$objcopy" --redefine-syms
"$nm" -u $out/objs/*.obj 2> /dev/null | grep ' mp2_goto_hook$' > /dev/null ||
    { echo "MP2's objects: no call of mp_survey_goto left to hook"; exit 1; }
ls "$root"/$out/objs/*.obj > $out/objs.txt
echo "  ${#objs[@]} objects, $(du -ch $out/objs/*.obj | tail -1 | cut -f1)"

step "MP3 with MP2"
mp3=lib/mario-party-3-recomp
bash tools/patches.sh mp3 in
(cd $mp3 && xwin-build "$jobs" MarioParty3Recompiled -DCMAKE_PROJECT_MarioParty3Recompiled_INCLUDE="$root/cmake/inject.cmake" \
    -DCOMBINED_MP2_OBJECTS="$root/$out/objs.txt")

step "stage (build/windows)"
rm -rf build/windows && mkdir -p build/windows
cp $mp3/build/xwin-windows/MarioParty3Recompiled.exe $mp3/build/xwin-windows/*.dll $mp3/recompcontrollerdb.txt \
    $mp3/recomplauncher.json build/windows/
cp -r $mp3/assets build/windows/
ls -l build/windows
step done
