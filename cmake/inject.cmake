# Included by MP3's project() (CMAKE_PROJECT_MarioParty3Recompiled_INCLUDE, tools/build.sh): adds MP2's and MP1's
# games, each linked privately into one object (mp2_all.o, mp1_all.o, tools/build.sh), and src/combined.cpp, which
# switches between the three, to MP3's program once MP3's CMakeLists.txt has made it.
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
function(combined_add_guest)
    set_source_files_properties("${COMBINED_MP2_OBJECT}" "${COMBINED_MP1_OBJECT}"
        PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_MP2_OBJECT}" "${COMBINED_MP1_OBJECT}"
        "${COMBINED_SOURCE_DIR}/src/combined.cpp")
    # MP3's hook at omOvlGotoEx's start (its src/game/survey.cpp) reaches combined.cpp's __wrap_mp_survey_goto first,
    # which calls MP3's own as __real_mp_survey_goto: where a board's minigame goes to MP2 or MP1 instead.
    target_link_options(MarioParty3Recompiled PRIVATE "-Wl,--wrap=mp_survey_goto")
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest)
