# Included by MP3's project() (CMAKE_PROJECT_MarioParty3Recompiled_INCLUDE, tools/build.sh and tools/build_windows.sh):
# adds the guest games, their names kept apart from MP3's (on Linux each one object linked privately, mp2_all.o and
# mp1_all.o; on Windows MP2's objects with every name renamed mp2_*, listed in order in COMBINED_MP2_OBJECTS, and no MP1
# yet), and src/combined.cpp, which switches between them, to MP3's program once MP3's CMakeLists.txt has made it.
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
function(combined_add_guest)
    target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_SOURCE_DIR}/src/combined.cpp")
    # MP3's hook at omOvlGotoEx's start (its src/game/survey.cpp) reaches combined.cpp's __wrap_mp_survey_goto first,
    # which calls MP3's own as __real_mp_survey_goto: where a board's minigame goes to MP2 or MP1 instead.
    if (MSVC)
        # Objects, each on the link line in MP2's own link order, and not one library linked whole: of two copies of a
        # function in a COMDAT of copies (a patched function, in PatchesLib and in RecompiledFuncs; clang-cl's
        # RECOMP_FUNC is one), lld-link keeps the first object's, and a /WHOLEARCHIVE library's last member's.
        file(STRINGS "${COMBINED_MP2_OBJECTS}" mp2_objects)
        set_source_files_properties(${mp2_objects} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_sources(MarioParty3Recompiled PRIVATE ${mp2_objects})
        target_link_options(MarioParty3Recompiled PRIVATE "-wrap:mp_survey_goto")
    else()
        set_source_files_properties("${COMBINED_MP2_OBJECT}" "${COMBINED_MP1_OBJECT}"
            PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_MP2_OBJECT}" "${COMBINED_MP1_OBJECT}")
        set_source_files_properties("${COMBINED_SOURCE_DIR}/src/combined.cpp" PROPERTIES COMPILE_DEFINITIONS COMBINED_WITH_MP1=1)
        target_link_options(MarioParty3Recompiled PRIVATE "-Wl,--wrap=mp_survey_goto")
    endif()
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest)
