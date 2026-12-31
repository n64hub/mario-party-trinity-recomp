#!/usr/bin/env bash
# Builds the combined program as a page: build/web/MarioPartyTrinityRecompiled.html, with its .js, .wasm, .data and
# coi_serviceworker.js, as each game's own tools/build_web.sh builds that game's (docs/web.md):
#   1. MP2, by its own CMakeLists.txt with Emscripten, in lib/mario-party-2-recomp/build/web, with mp2-patches/*.c among
#      its patches: only its objects, since its page, RT64 and RecompFrontend would be MP3's again;
#   2. every name they define renamed mp2_<name>, as in the Windows build (tools/coff_names.py makes the map and
#      tools/wasm_names.py writes the objects: llvm-objcopy renames nothing in a WebAssembly object);
#   3. MP1 the same way, mp1_*;
#   4. MP3 with cmake/inject.cmake, adding both guests' objects and src/, in lib/mario-party-3-recomp/build/web, then
#      staged in build/web.
# On Linux with Docker, or in MP3's web image already (lib/mario-party-3-recomp/tools/docker/Dockerfile.web), which it
# otherwise builds and starts itself, ccache in build/ccache-web:
#   tools/build_web.sh [<jobs>] [<cmake arguments>, e.g. -DN64RECOMP_BROWSER_FAST_LINK=ON for a quick try]
# The ROMs are where tools/build_windows.sh reads them. The page holds none: a player picks theirs in the launcher.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
jobs="${1:-$(nproc)}"
shift || true
if ! command -v emcmake > /dev/null; then
    [ -z "${BUILD_WEB_IN_IMAGE:-}" ] || { echo "build_web.sh: no emcmake in the web image"; exit 1; }
    git submodule update --init lib/mario-party-recomp lib/mario-party-2-recomp lib/mario-party-3-recomp
    for g in mario-party-recomp:marioparty mario-party-2-recomp:marioparty2 mario-party-3-recomp:marioparty3; do
        # The decomps only for their headers, which the patches include.
        git -C lib/${g%%:*} submodule update --init --recursive lib/N64ModernRuntime lib/rt64 lib/RecompFrontend \
            lib/N64Recomp-browser lib/mario-party-engine
        git -C lib/${g%%:*} submodule update --init lib/${g#*:}
    done
    docker_dir=lib/mario-party-3-recomp/tools/docker
    image=mp3-web:$(sha256sum $docker_dir/Dockerfile.web | cut -c1-12)
    docker image inspect "$image" > /dev/null 2>&1 || docker build -t "$image" -f $docker_dir/Dockerfile.web $docker_dir
    mkdir -p build/home build/ccache-web
    exec docker run --rm -u "$(id -u):$(id -g)" -v "$root:/src" -w /src -e CCACHE_DIR=/src/build/ccache-web \
        -e HOME=/src/build/home -e BUILD_WEB_IN_IMAGE=1 "$image" bash tools/build_web.sh "$jobs" "$@"
fi
git config --global --add safe.directory '*'
mkdir -p build
bash tools/apply_runtime_patches.sh
bash tools/netplay_layout.sh
for g in mario-party-recomp:marioparty mario-party-2-recomp:marioparty2 mario-party-3-recomp:marioparty3; do
    rom=${g#*:}.us.z64 dir=lib/${g%%:*}/roms
    [ -f $dir/$rom ] || [ ! -f roms/$rom ] || { mkdir -p $dir && ln -sf ../../../roms/$rom $dir/$rom; }
done
# The ports CMake finds and ninja depends on, in the image's own cache, which goes with the container (seconds).
embuilder build sdl2-mt freetype-legacysjlj > /dev/null 2>&1
step() { echo "== $* ($(date +%T))"; }

# One game's recompiled code, and its build configured: <dir> <target> <include> [<cmake arguments>].
configure() {
    local dir=$1 target=$2 include=$3
    shift 3
    mkdir -p $dir/build
    (cd $dir && bash tools/recompile.sh -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ &&
        emcmake cmake -S . -B build/web -G Ninja -DCMAKE_BUILD_TYPE=Release \
            "-DCMAKE_PROJECT_${target}_INCLUDE=$include" "$@" > build/web-configure.log 2>&1) ||
        { tail -20 $dir/build/web-configure.log; exit 1; }
}
# ninja, its log kept and only what went wrong shown: <dir> <what to build>...
build() {
    local dir=$1
    shift
    printf '%s\0' "$@" | xargs -0 -n 100000 ninja -C $dir/build/web -k 0 -j"$jobs" > $dir/build/web-build.log 2>&1 ||
        { grep -E -A3 'error|FAILED|undefined|warning: function sig' $dir/build/web-build.log | head -${BUILD_WEB_ERRORS:-60}; exit 1; }
}

guest() {
    local dir=lib/$1 target=$2 p=$3 name=$4
    step "$name: recompile and build its objects"
    configure $dir $target "$root/cmake/guest_natives.cmake"
    local out=build/$p-web objs=() maps=() found sub i
    # In its link order, the patches before the recompiled code (tools/build_windows.sh says why).
    for sub in PatchesLib RecompiledFuncs $target; do
        mapfile -t found < <(ninja -C $dir/build/web -t targets all | sed -n "s|^\(CMakeFiles/$sub\.dir/.*\.o\): .*|\1|p" |
            grep -vE '/main\.cpp\.o$|_bytes\.c\.o$|/window_icon[^/]*\.o$|/mario-party-engine/src/netplay/|/audio_output\.cpp\.o$' | sort)
        [ ${#found[@]} -gt 0 ] || { echo "$name: no objects of $sub"; exit 1; }
        objs+=("${found[@]}")
    done
    build $dir "${objs[@]}"
    # And its code for online play's game check (cmake/inject.cmake), made here: a guest's own web build has no online play,
    # so no target for it.
    local code=$dir/build/web/mario-party-engine/src/netplay
    mkdir -p $code
    cmake "-DGAME=$root/$dir" "-DOUT=$root/$code" "-DBUILT=$root/$dir/patches/patches.bin" \
        -P $dir/lib/mario-party-engine/src/netplay/game_code.cmake
    objs=("${objs[@]/#/$dir/build/web/}")

    step "$name: its names renamed"
    rm -rf $out && mkdir -p $out/objs
    python3 tools/coff_names.py $p $out "${objs[@]}"
    mapfile -t maps < $out/maps.txt
    for i in "${!objs[@]}"; do
        printf '%s\0%s\0%s\0' "${maps[$i]}" "${objs[$i]}" "$(printf '%s/objs/%05d.o' "$out" "$i")"
    done | xargs -0 -n 90 -P "$jobs" python3 tools/wasm_names.py
    grep -lq "${p}_goto_hook" $out/objs/*.o || { echo "$name's objects: no call of mp_survey_goto left to hook"; exit 1; }
    ls "$root"/$out/objs/*.o > $out/objs.txt
    echo "  ${#objs[@]} objects, $(du -ch $out/objs/*.o | tail -1 | cut -f1)"
}

bash tools/guest_patches.sh mp2 in
guest mario-party-2-recomp MarioParty2Recompiled mp2 MP2
bash tools/guest_patches.sh mp1 in
guest mario-party-recomp MarioPartyRecompiled mp1 MP1

step "MP3 with MP2 and MP1"
mp3=lib/mario-party-3-recomp
bash tools/mp3_patches.sh in
configure $mp3 MarioParty3Recompiled "$root/cmake/inject.cmake" \
    -DCOMBINED_MP2_OBJECTS="$root/build/mp2-web/objs.txt" -DCOMBINED_MP1_OBJECTS="$root/build/mp1-web/objs.txt" \
    -DCOMBINED_HOOKS="$(sort -u build/combined_hooks.txt | paste -sd';')" \
    -DCOMBINED_GUEST_CODES="$root/lib/mario-party-2-recomp/build/web/mario-party-engine/src/netplay/game_code.txt;$root/lib/mario-party-recomp/build/web/mario-party-engine/src/netplay/game_code.txt" "$@"
build $mp3 MarioParty3Recompiled

step "stage (build/web)"
b=$mp3/build/web
id=$(cat $b/program_id.txt)
rm -rf build/web && mkdir -p build/web
cp $b/$id.html $b/$id.js $b/$id.wasm $b/$id.data $b/coi_serviceworker.js build/web/
ls -l build/web
step done
