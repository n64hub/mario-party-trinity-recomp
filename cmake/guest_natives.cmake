# Included by a guest's project() in the combined build (CMAKE_PROJECT_<its name>_INCLUDE, tools/build.sh and
# tools/build_windows.sh): its program has mp1-patches/*.c or mp2-patches/*.c among its patches there
# (tools/guest_patches.sh), and what they call of src/combined.cpp is not in it, so cmake/guest_natives.c stands in. A
# library of its own, apart from the program's objects (its target has the project's name), PatchesLib and
# RecompiledFuncs, which are all the build scripts take from this build.
set(COMBINED_NATIVES_DIR "${CMAKE_CURRENT_LIST_DIR}")
function(combined_add_guest_natives)
    add_library(CombinedGuestNatives STATIC "${COMBINED_NATIVES_DIR}/guest_natives.c")
    target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE CombinedGuestNatives)
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest_natives)
