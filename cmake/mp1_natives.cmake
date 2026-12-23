# Included by MP1's project() in the combined build (CMAKE_PROJECT_MarioPartyRecompiled_INCLUDE, tools/build.sh and
# tools/build_windows.sh): MP1's program has mp1-patches/*.c among its patches there (tools/mp1_patches.sh), and what
# they call of src/combined.cpp is not in it, so cmake/mp1_natives.c stands in. A library of its own, apart from
# MarioPartyRecompiled's objects, PatchesLib and RecompiledFuncs, which are all the build scripts take from this build.
set(COMBINED_NATIVES_DIR "${CMAKE_CURRENT_LIST_DIR}")
function(combined_add_mp1_natives)
    add_library(CombinedMp1Natives STATIC "${COMBINED_NATIVES_DIR}/mp1_natives.c")
    target_link_libraries(MarioPartyRecompiled PRIVATE CombinedMp1Natives)
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_mp1_natives)
