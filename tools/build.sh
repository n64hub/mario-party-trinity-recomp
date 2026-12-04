#!/usr/bin/env bash
# Builds the combined program on Linux, in MP3's tools/docker/Dockerfile.linux image (both games build in it):
#   1. MP2, by its own CMakeLists.txt, into lib/mario-party-2-recomp/build/combined;
#   2. MP2's game, all of it but its main.cpp (RecompiledFuncs, PatchesLib and its game/ and engine sources), linked
#      into one object, build/mp2_all.o, whose own names are made local, so MP2's 191-249 names that MP3 has too never
#      meet MP3's. Four are kept, renamed mp2_*, for src/combined.cpp: its overlays' and patches' registration, its
#      entrypoint (and its address) and its audio microcode. What it calls outside itself (the runtime, RT64,
#      RecompFrontend, libc) is MP3's;
#   3. plain MP3 (no MP2) into build/plain, for the size the guest adds (COMBINED_PLAIN=0 leaves it out), then MP3 by
#      its own CMakeLists.txt with cmake/inject.cmake, adding build/mp2_all.o and src/combined.cpp, and with
#      mp3-patches/*.c among its patches (copied into its patches/ as combined_*.c, which its Makefile takes, and
#      taken out again before a plain build), into build/combined.
# The ROMs: lib/mario-party-{2,3}-recomp/roms/marioparty{2,3}.us.z64, never in git.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD"
git config --global --add safe.directory '*'
mkdir -p build
# The runtimes patched here, in the image (cmake): the build host runs this script before it, where it may have none.
bash tools/apply_runtime_patches.sh
cc_args=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
    -DPATCHES_C_COMPILER=clang -DPATCHES_LD=ld.lld -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache)
step() { echo "== $* ($(date +%T))"; }

step "MP2: recompile and build"
mp2=lib/mario-party-2-recomp
(cd $mp2 && bash tools/recompile.sh -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++)
cmake -S $mp2 -B $mp2/build/combined "${cc_args[@]}" > build/mp2-cmake.log 2>&1 || { tail -20 build/mp2-cmake.log; exit 1; }
ninja -C $mp2/build/combined MarioParty2Recompiled > build/mp2-build.log 2>&1 ||
    { grep -E ' error|FAILED|undefined' build/mp2-build.log | head -20; exit 1; }

step "MP2: one object of its game"
b=$mp2/build/combined
objs=$(find $b/CMakeFiles/MarioParty2Recompiled.dir -name '*.o' ! -name 'main.cpp.o' ! -name '*_bytes.c.o' \
    ! -name 'window_icon_bmp.c.o' | sort)
echo "$objs" | sed "s|$b/CMakeFiles/MarioParty2Recompiled.dir/||" | tr '\n' ' '; echo
patches=$(find $b -name 'libPatchesLib.a' | head -1)
# The patches before the recompiled code: a patched function is weak in both, and the first one linked is the one kept,
# as in MP2's own link.
# MP2's hook at omOvlGotoEx's start (its src/game/survey.cpp, called by a hook in its us.toml) is where the combined
# program takes MP2 to a minigame and back (src/combined.cpp): its definition is renamed mp2_survey_goto before the
# link, and the recompiled code's call of it, left outside the object, mp2_goto_hook after, which combined.cpp defines.
survey=$(echo "$objs" | grep '/survey\.cpp\.o$' || true)
objcopy --redefine-sym mp_survey_goto=mp2_survey_goto "${survey:?no survey.cpp.o}" build/mp2_survey.o
objs=$(echo "$objs" | sed "s|^$survey\$|build/mp2_survey.o|")
ld.lld -r -o build/mp2_raw.o $objs --whole-archive ${patches:?no libPatchesLib.a} $b/libRecompiledFuncs.a --no-whole-archive
nm -u build/mp2_raw.o | grep ' mp_survey_goto$' > /dev/null || { echo "mp2_all.o: no call of mp_survey_goto left to hook"; exit 1; }
# The four names combined.cpp calls, found by their mangled forms (C++ or C linkage), each to be one defined function.
renames=(--redefine-sym mp_survey_goto=mp2_goto_hook)
for name in register_overlays register_patches recomp_entrypoint get_entrypoint_address aspMain_run; do
    sym=$(nm --defined-only build/mp2_raw.o | awk '$2 == "T" || $2 == "W" { print $3 }' |
        grep -E "(^|[0-9])${name}(E?v|Ev|P[A-Za-z0-9_]*)?$" || true)
    [ "$(echo "$sym" | grep -c .)" = 1 ] || { echo "mp2_all.o: '$name' is not one function: [$sym]"; exit 1; }
    renames+=(--redefine-sym "$sym=mp2_$name")
    echo "  $sym -> mp2_$name"
done
objcopy "${renames[@]}" build/mp2_raw.o build/mp2_renamed.o
# Every other strong name of MP2's own made local, and its weak C names (the recompiled code's, recomp_entrypoint's
# kind) but the compiler's own (DW.ref.__gxx_personality_v0, __*), which libstdc++ shares. Weak C++ ones (inline
# functions and templates of the headers both games share, and the static data some hold) stay global, so they merge
# with MP3's, one copy and one state.
nm --defined-only build/mp2_renamed.o | awk '($2 ~ /^[TDBRGS]$/ || ($2 ~ /^[WV]$/ && $3 !~ /^(_Z|DW.|__)/)) && $3 !~ /^mp2_/ { print $3 }' > build/mp2_local.txt
objcopy --localize-symbols=build/mp2_local.txt build/mp2_renamed.o build/mp2_all.o
rm build/mp2_raw.o build/mp2_renamed.o build/mp2_survey.o
echo "  $(wc -l < build/mp2_local.txt) names made local; $(nm -u build/mp2_all.o | wc -l) taken from MP3's program"
size build/mp2_all.o

step "MP3: recompile"
mp3=lib/mario-party-3-recomp
(cd $mp3 && bash tools/recompile.sh -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++)

# The combined program's own MP3 patches, in MP3's patches/ for its build only. A plain build's patches.elf is linked
# again without them: its Makefile relinks for a newer object, not for one gone.
combined_patches() {
    local f dest changed=0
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
}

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

if [ "${COMBINED_PLAIN:-1}" = 1 ]; then
    step "MP3 alone (build/plain), for the size"
    combined_patches out
    cmake -S $mp3 -B build/plain "${cc_args[@]}" > build/plain-cmake.log 2>&1 || { tail -20 build/plain-cmake.log; exit 1; }
    ninja -C build/plain MarioParty3Recompiled > build/plain-build.log 2>&1 ||
        { grep -E ' error|FAILED|undefined' build/plain-build.log | head -30; exit 1; }
fi

step "MP3 with MP2 (build/combined)"
combined_patches in
cmake -S $mp3 -B build/combined "${cc_args[@]}" -DCMAKE_PROJECT_MarioParty3Recompiled_INCLUDE="$root/cmake/inject.cmake" \
    -DCOMBINED_MP2_OBJECT="$root/build/mp2_all.o" -DCOMBINED_HOOKS="$(sort -u build/combined_hooks.txt | paste -sd';')" \
    > build/combined-cmake.log 2>&1 || { tail -20 build/combined-cmake.log; exit 1; }
ninja -k 0 -C build/combined MarioParty3Recompiled > build/combined-build.log 2>&1 ||
    { grep -E ' error|FAILED|undefined|multiple definition' build/combined-build.log | head -60; exit 1; }
if [ "${COMBINED_PLAIN:-1}" = 1 ]; then
    ls -l build/plain/MarioParty3Recompiled build/combined/MarioParty3Recompiled
    size build/plain/MarioParty3Recompiled build/combined/MarioParty3Recompiled
fi

step "stage (build/stage)"
rm -rf build/stage && mkdir -p build/stage
cp build/combined/MarioParty3Recompiled $mp3/recompcontrollerdb.txt $mp3/recomplauncher.json build/stage/
cp -L /usr/local/lib/libSDL2-2.0.so.0 /usr/lib/x86_64-linux-gnu/libatomic.so.1 build/stage/
patchelf --set-rpath '$ORIGIN' build/stage/MarioParty3Recompiled
cp -r $mp3/assets build/stage/
step done
