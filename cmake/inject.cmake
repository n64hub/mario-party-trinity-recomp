# Included by MP3's project() (CMAKE_PROJECT_MarioParty3Recompiled_INCLUDE, tools/build.sh and tools/build_windows.sh):
# adds MP2's game, its names kept apart from MP3's (on Linux one object linked privately, mp2_all.o; on Windows one
# library of its objects with every name renamed mp2_*, mp2_all.lib, linked whole), and src/combined.cpp, which
# switches between the two, to MP3's program once MP3's CMakeLists.txt has made it.
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
function(combined_add_guest)
    target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_SOURCE_DIR}/src/combined.cpp")
    # MP3's hook at omOvlGotoEx's start (its src/game/survey.cpp) reaches combined.cpp's __wrap_mp_survey_goto first,
    # which calls MP3's own as __real_mp_survey_goto: where a board's minigame goes to MP2 instead.
    if (MSVC)
        target_link_options(MarioParty3Recompiled PRIVATE "/WHOLEARCHIVE:${COMBINED_MP2_OBJECT}" "-wrap:mp_survey_goto")
        set_property(TARGET MarioParty3Recompiled APPEND PROPERTY LINK_DEPENDS "${COMBINED_MP2_OBJECT}")
    else()
        set_source_files_properties("${COMBINED_MP2_OBJECT}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_MP2_OBJECT}")
        target_link_options(MarioParty3Recompiled PRIVATE "-Wl,--wrap=mp_survey_goto")
    endif()
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest)
