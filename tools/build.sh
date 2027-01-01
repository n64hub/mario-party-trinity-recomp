#!/usr/bin/env bash
# Builds the combined program on Linux, in MP3's tools/docker/Dockerfile.linux image (all three games build in it):
#   1. MP2, by its own CMakeLists.txt, into lib/mario-party-2-recomp/build/combined, with mp2-patches/*.c among its
#      patches (tools/guest_patches.sh), what they call of src/combined.cpp stood in for by cmake/guest_natives.cmake;
#   2. MP2's game, all of it but its main.cpp (RecompiledFuncs, PatchesLib and its game/ and engine sources), linked
#      into one object, build/mp2_all.o, whose own names are made local, so MP2's 191-249 names that MP3 has too never
#      meet MP3's. Five are kept, renamed mp2_*, for src/combined.cpp: its overlays' and patches' registration, its
#      entrypoint (and its address) and its audio microcode; two for src/online.cpp: its init_netplay and its engine's
#      set_play_aspect_source; and MP2's three of its picture decoder, for src/logos.cpp, and three that stop its
#      sounds, for src/combined.cpp. What it calls outside itself (the runtime, RT64, RecompFrontend, libc) is MP3's,
#      and so are the settings tools/guest_settings.txt names (2D Backgrounds), its own switch for each left unused, and
#      its engine's netplay, its own copy left out of the object
#      (tools/netplay_layout.sh checks the hooks it fills are laid out as MP3's);
#   3. MP1 the same way (lib/mario-party-recomp, build/mp1_all.o, mp1_*), with mp1-patches/*.c;
#   4. MP3 by its own CMakeLists.txt with cmake/inject.cmake, adding build/mp2_all.o, build/mp1_all.o and
#      src/combined.cpp, and with mp3-patches/*.c among its patches (copied into its patches/ as combined_*.c, which its
#      Makefile takes), into build/combined. COMBINED_PLAIN=1 first builds plain MP3 (no guests, those patches taken out
#      again) into build/plain and prints both programs' sizes: what the guests add, for a fourth build's time.
# With $CCACHE_DIR set, what is compiled is kept there, the games' recompilers included, and the shaders beside it, in
# $CCACHE_DIR-dxc (cmake/shader_cache.cmake), so a build in a new checkout compiles only what none has compiled.
# The ROMs: lib/mario-party-{2,3}-recomp/roms/marioparty{2,3}.us.z64 and lib/mario-party-recomp/roms/marioparty.us.z64,
# or the same names in roms/, never in git.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
# MP3's Linux image is the one with the SDL2 the stage carries (built from source into /usr/local/lib): in another
# image the whole build ran only to fail at the stage, and its CMake folders were left pointing at that image's tools.
[ -e /usr/local/lib/libSDL2-2.0.so.0 ] || { echo "build.sh: not MP3's Linux image (no /usr/local/lib/libSDL2-2.0.so.0):" \
    "run it in lib/mario-party-3-recomp/tools/docker/Dockerfile.linux (remote_build.sh -d)"; exit 1; }
git config --global --add safe.directory '*'
mkdir -p build
# The runtimes patched here, in the image (cmake): the build host runs this script before it, where it may have none.
bash tools/apply_runtime_patches.sh
# The guests' netplay code fills MP3's netplay hooks (src/online.cpp): one layout in all three engines, or no build.
bash tools/netplay_layout.sh
# A ROM in roms/ (release.sh's other place for them) is linked into its recomp's roms/, where its recompile reads it.
for g in mario-party-recomp:marioparty mario-party-2-recomp:marioparty2 mario-party-3-recomp:marioparty3; do
    rom=${g#*:}.us.z64 dir=lib/${g%%:*}/roms
    [ -f $dir/$rom ] || [ ! -f roms/$rom ] || { mkdir -p $dir && ln -sf ../../../roms/$rom $dir/$rom; }
done
# No precompiled headers (RmlUi's): ccache can't cache a file that includes one.
cc_args=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON
    -DPATCHES_C_COMPILER=clang -DPATCHES_LD=ld.lld -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
    -DCMAKE_PROJECT_TOP_LEVEL_INCLUDES="$root/cmake/shader_cache.cmake")
# A game's recompilers, built by its tools/recompile.sh, which hands these to their configure.
recompiler_args=(-DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
    -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
if [ -n "${CCACHE_DIR:-}" ]; then
    export DXC_CACHE="${CCACHE_DIR%/}-dxc"
    mkdir -p "$DXC_CACHE"
    find "$DXC_CACHE" -ignore_readdir_race -type f -mtime +30 -delete
fi
step() { echo "== $* ($(date +%T))"; }

# A guest game: its recomp in lib/<dir>, built by its own CMakeLists.txt (target <target>), then all of it but its
# main.cpp linked into one object, build/<p>_all.o, its own names made local and the five combined.cpp calls renamed
# <p>_* (the comments in it say how). MP2 is p=mp2, MP1 p=mp1. <include>, where given, is read by its project().
guest() {
    local dir=lib/$1 target=$2 p=$3 name=$4 exports=${5:-} include=${6:-}
    step "$name: recompile and build"
    (cd $dir && bash tools/recompile.sh "${recompiler_args[@]}")
    cmake -S $dir -B $dir/build/combined "${cc_args[@]}" ${include:+"-DCMAKE_PROJECT_${target}_INCLUDE=$include"} \
        > build/$p-cmake.log 2>&1 || { tail -20 build/$p-cmake.log; exit 1; }
    ninja -C $dir/build/combined $target > build/$p-build.log 2>&1 ||
        { grep -E ' error|FAILED|undefined' build/$p-build.log | head -20; exit 1; }
    # The objects below are found by name in the build folder, so what an earlier build made from a source since
    # deleted (MP2's faded_models.cpp, gone in its v0.2.70, calling a function gone with it) would be linked in: ninja
    # deletes what it once built and its build no longer makes.
    ninja -C $dir/build/combined -t cleandead > /dev/null

    step "$name: one object of its game"
    local b=$dir/build/combined objs patches survey sym renames name_
    # Not its engine's netplay (src/online.cpp): its calls of it are left undefined, to link to MP3's, the program's one.
    objs=$(find $b/CMakeFiles/$target.dir -name '*.o' ! -name 'main.cpp.o' ! -name '*_bytes.c.o' \
        ! -name 'window_icon_bmp.c.o' ! -path '*/mario-party-engine/src/netplay/*' | sort)
    echo "$objs" | sed "s|$b/CMakeFiles/$target.dir/||" | tr '\n' ' '; echo
    patches=$(find $b -name 'libPatchesLib.a' | head -1)
    # The patches before the recompiled code: a patched function is weak in both, and the first one linked is the one
    # kept, as in the game's own link.
    # The game's hook at omOvlGotoEx's start (its src/game/survey.cpp, called by a hook in its us.toml) is where the
    # combined program takes it to a minigame and back (src/combined.cpp): its definition is renamed <p>_survey_goto
    # before the link, and the recompiled code's call of it, left outside the object, <p>_goto_hook after, which
    # combined.cpp defines.
    survey=$(echo "$objs" | grep '/survey\.cpp\.o$' || true)
    objcopy --redefine-sym mp_survey_goto=${p}_survey_goto "${survey:?no survey.cpp.o}" build/${p}_survey.o
    objs=$(echo "$objs" | sed "s|^$survey\$|build/${p}_survey.o|")
    # Each of its settings MP3's answer (tools/guest_settings.txt): its own switch renamed unused_<p>_<name> where it is
    # defined (made local below), so its calls are left undefined, then renamed to MP3's switch, which they link to.
    local own mp3_name def i settings=()
    while read -r own mp3_name; do
        def=$(nm -A --defined-only $objs | awk -v n="$own" '$NF == n { sub(/:.*/, "", $1); print $1 }')
        [ "$(echo "$def" | grep -c .)" = 1 ] || { echo "$name: '$own' is not defined once: [$def]"; exit 1; }
        objcopy --redefine-sym "$own=unused_${p}_$own" "$def" build/${p}_setting_$own.o
        objs=$(echo "$objs" | sed "s|^$def\$|build/${p}_setting_$own.o|")
        settings+=("$own" "$mp3_name")
    done < <(awk -v p="$p" '$1 == p { print $2, $3 }' tools/guest_settings.txt)
    ld.lld -r -o build/${p}_raw.o $objs --whole-archive ${patches:?no libPatchesLib.a} $b/libRecompiledFuncs.a --no-whole-archive
    nm -u build/${p}_raw.o | grep ' mp_survey_goto$' > /dev/null || { echo "${p}_all.o: no call of mp_survey_goto left to hook"; exit 1; }
    # The names combined.cpp calls, found by their mangled forms (C++ or C linkage), each to be one defined function.
    renames=(--redefine-sym mp_survey_goto=${p}_goto_hook)
    for ((i = 0; i < ${#settings[@]}; i += 2)); do
        own=${settings[i]} mp3_name=${settings[i + 1]}
        nm -u build/${p}_raw.o | grep " $own\$" > /dev/null || { echo "${p}_all.o: no call of $own left to MP3's"; exit 1; }
        [ "$own" = "$mp3_name" ] || renames+=(--redefine-sym "$own=$mp3_name")
        echo "  $own -> MP3's $mp3_name"
    done
    # init_netplay and its engine's set_play_aspect_source are src/online.cpp's: the game's netplay hooks, and the
    # window shape its engine plays by, taken from MP3's match.
    for name_ in register_overlays register_patches recomp_entrypoint get_entrypoint_address aspMain_run init_netplay \
        set_play_aspect_source; do
        sym=$(nm --defined-only build/${p}_raw.o | awk '$2 == "T" || $2 == "W" { print $3 }' |
            grep -E "(^|[0-9])${name_}(E?v|Ev|E?P[A-Za-z0-9_]*)?$" || true)
        [ "$(echo "$sym" | grep -c .)" = 1 ] || { echo "${p}_all.o: '$name_' is not one function: [$sym]"; exit 1; }
        renames+=(--redefine-sym "$sym=${p}_$name_")
        echo "  $sym -> ${p}_$name_"
    done
    # The game's own functions src/ calls by name (recompiled code, C names), each <p>_<name> as on Windows.
    for name_ in $exports; do
        nm --defined-only build/${p}_raw.o | awk '$2 == "T" || $2 == "W" { print $3 }' | grep -x "$name_" > /dev/null ||
            { echo "${p}_all.o: no function '$name_'"; exit 1; }
        renames+=(--redefine-sym "$name_=${p}_$name_")
        echo "  $name_ -> ${p}_$name_"
    done
    objcopy "${renames[@]}" build/${p}_raw.o build/${p}_renamed.o
    # Every other strong name of the game's own made local, and its weak C names (the recompiled code's,
    # recomp_entrypoint's kind) but the compiler's own (DW.ref.__gxx_personality_v0, __*), which libstdc++ shares. Weak
    # C++ ones (inline functions and templates of the headers the games share, and the static data some hold) stay
    # global, so they merge with MP3's, one copy and one state.
    nm --defined-only build/${p}_renamed.o | awk -v p="${p}_" '($2 ~ /^[TDBRGS]$/ || ($2 ~ /^[WV]$/ && $3 !~ /^(_Z|DW.|__)/)) && index($3, p) != 1 { print $3 }' > build/${p}_local.txt
    objcopy --localize-symbols=build/${p}_local.txt build/${p}_renamed.o build/${p}_all.o
    rm build/${p}_raw.o build/${p}_renamed.o build/${p}_survey.o build/${p}_setting_*.o
    echo "  $(wc -l < build/${p}_local.txt) names made local; $(nm -u build/${p}_all.o | wc -l) taken from MP3's program"
    size build/${p}_all.o
}

# MP2's picture decoder (HVQ: its colour tables, its start and a tile's), which src/logos.cpp runs to draw MP2's title
# picture, and its stops of its song, of a song player and of its sound effects, which src/combined.cpp calls as it parks,
# and its engine's end of every process, for a start over.
bash tools/guest_patches.sh mp2 in
guest mario-party-2-recomp MarioParty2Recompiled mp2 MP2 \
    "func_80096C10_97810 func_80096708_97308 func_80096188_96D88 func_80079464_7A064 func_80011128_11D28 func_80079868_7A468 recomp_prc_reset" \
    "$root/cmake/guest_natives.cmake"
# MP1's background decoder (HVQ 2.0), which src/boards.cpp runs to draw an MP1 board's background in MP3, and its
# stops of its music and of its sound effects, which src/combined.cpp calls as it parks, and its
# engine's end of every process.
bash tools/guest_patches.sh mp1 in
guest mario-party-recomp MarioPartyRecompiled mp1 MP1 "func_8007FAC0 func_8007F54C func_80060198 func_8006073C recomp_prc_reset" \
    "$root/cmake/guest_natives.cmake"

mp3=lib/mario-party-3-recomp
if [ "${COMBINED_PLAIN:-0}" = 1 ]; then
    step "MP3 alone (build/plain), for the size"
    bash tools/mp3_patches.sh out
    (cd $mp3 && bash tools/recompile.sh "${recompiler_args[@]}")
    cmake -S $mp3 -B build/plain "${cc_args[@]}" > build/plain-cmake.log 2>&1 || { tail -20 build/plain-cmake.log; exit 1; }
    ninja -C build/plain MarioParty3Recompiled > build/plain-build.log 2>&1 ||
        { grep -E ' error|FAILED|undefined' build/plain-build.log | head -30; exit 1; }
fi

step "MP3 with MP2 and MP1 (build/combined)"
# Each native's address its own: mp3-patches/*.c name theirs (name = 0x8F...), MP3's patches/syms.ld its own. Two at one
# address build, but the program exits at its start with no name of either ("Duplicate manual patch symbol address").
dup=$( { grep -ohE '[A-Za-z_][A-Za-z_0-9]* *= *0x8F[0-9A-Fa-f]+' mp3-patches/*.c $mp3/patches/syms.ld || true; } |
    tr -d ' ' | sort -u | awk -F= '{ a = toupper($2); n[a] = n[a] " " $1; c[a]++ } END { for (a in c) if (c[a] > 1) print a ":" n[a] }')
[ -z "$dup" ] || { echo "natives at one address (give one of each another):"; echo "$dup"; exit 1; }
bash tools/mp3_patches.sh in
step "MP3: recompile"
(cd $mp3 && bash tools/recompile.sh "${recompiler_args[@]}")
cmake -S $mp3 -B build/combined "${cc_args[@]}" -DCMAKE_PROJECT_MarioParty3Recompiled_INCLUDE="$root/cmake/inject.cmake" \
    -DCOMBINED_MP2_OBJECT="$root/build/mp2_all.o" -DCOMBINED_MP1_OBJECT="$root/build/mp1_all.o" \
    -DCOMBINED_HOOKS="$(sort -u build/combined_hooks.txt | paste -sd';')" \
    -DCOMBINED_GUEST_CODES="$root/lib/mario-party-2-recomp/build/combined/mario-party-engine/src/netplay/game_code.txt;$root/lib/mario-party-recomp/build/combined/mario-party-engine/src/netplay/game_code.txt" \
    > build/combined-cmake.log 2>&1 || { tail -20 build/combined-cmake.log; exit 1; }
ninja -k 0 -C build/combined MarioParty3Recompiled > build/combined-build.log 2>&1 ||
    { grep -E ' error|FAILED|undefined|multiple definition' build/combined-build.log | head -60; exit 1; }
# The program's own name, which cmake/inject.cmake gives it.
id=$(cat build/combined/program_id.txt)
if [ "${COMBINED_PLAIN:-0}" = 1 ]; then
    ls -l build/plain/MarioParty3Recompiled build/combined/$id
    size build/plain/MarioParty3Recompiled build/combined/$id
fi

step "stage (build/stage)"
rm -rf build/stage && mkdir -p build/stage
cp build/combined/$id build/combined/recomplauncher.json $mp3/recompcontrollerdb.txt build/stage/
cp -L /usr/local/lib/libSDL2-2.0.so.0 /usr/lib/x86_64-linux-gnu/libatomic.so.1 build/stage/
patchelf --set-rpath '$ORIGIN' build/stage/$id
cp -r $mp3/assets build/stage/
step done
