# Included by MP2's project() (CMAKE_PROJECT_MarioParty2Recompiled_INCLUDE, tools/build.sh and tools/build_windows.sh):
# MP2's own program is built for its objects alone and never run, and its patches (mp2-patches/*.c) call natives of
# src/combined.cpp's, so it links with src/mp2_stubs.c's stand-ins for them, in a library of its own, which neither
# build takes into the combined program.
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
function(combined_add_mp2_stubs)
    add_library(CombinedMp2Stubs STATIC "${COMBINED_SOURCE_DIR}/src/mp2_stubs.c")
    target_link_libraries(MarioParty2Recompiled PRIVATE CombinedMp2Stubs)
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_mp2_stubs)
