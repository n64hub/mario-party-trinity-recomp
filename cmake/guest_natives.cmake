# Included by a guest's project() in the combined build (CMAKE_PROJECT_<its name>_INCLUDE, tools/build.sh and
# tools/build_windows.sh): its program has mp1-patches/*.c or mp2-patches/*.c among its patches there
# (tools/guest_patches.sh), and what they call of src/combined.cpp is not in it, so cmake/guest_natives.c stands in. A
# library of its own, apart from the program's objects (its target has the project's name), PatchesLib and
# RecompiledFuncs, which are all the build scripts take from this build.
set(COMBINED_NATIVES_DIR "${CMAKE_CURRENT_LIST_DIR}")
function(combined_add_guest_natives)
    add_library(CombinedGuestNatives STATIC "${COMBINED_NATIVES_DIR}/guest_natives.c")
    target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE CombinedGuestNatives)
    # The engine's two notes of where a process sleeps (its process_place.h), switched on by online play, are inline
    # variables, of which a link keeps one for all three games. Each guest has its own, never on: only MP3's processes
    # are in the list MP3's netplay reads, and a guest's noted there would be read after it ended. On Linux the names,
    # with no C++ mangling, were made local with the guest's others, and MP3's own was dropped for them (no link).
    if(CMAKE_PROJECT_NAME STREQUAL "MarioPartyRecompiled")
        set(guest mp1)
    else()
        set(guest mp2)
    endif()
    target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
        mp_prc_place_start=${guest}_prc_place_start mp_prc_place_sleep=${guest}_prc_place_sleep)
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest_natives)
