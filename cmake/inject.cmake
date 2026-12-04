# Included by MP3's project() (CMAKE_PROJECT_MarioParty3Recompiled_INCLUDE, tools/build.sh): adds MP2's game, linked
# privately into one object (mp2_all.o, tools/build.sh), and src/combined.cpp, which switches between the two, to MP3's
# program once MP3's CMakeLists.txt has made it.
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
function(combined_add_guest)
    set_source_files_properties("${COMBINED_MP2_OBJECT}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_MP2_OBJECT}" "${COMBINED_SOURCE_DIR}/src/combined.cpp")
    # MP3's hook at omOvlGotoEx's start (its src/game/survey.cpp) reaches combined.cpp's __wrap_mp_survey_goto first,
    # which calls MP3's own as __real_mp_survey_goto: where a board's minigame goes to MP2 instead.
    target_link_options(MarioParty3Recompiled PRIVATE "-Wl,--wrap=mp_survey_goto")
    # MP3's hooks of functions mp3-patches replaces (COMBINED_HOOKS, tools/build.sh's combined_hooks), whose patch does
    # the hook's work itself: the game's run and the patches' each define recomp_hooked_function_replaced_by_a_patch_<name>
    # beside such a function, to fail the link, so the patches' one is renamed (the name is a macro once pasted).
    foreach(func IN LISTS COMBINED_HOOKS)
        target_compile_definitions(PatchesLib PRIVATE
            "recomp_hooked_function_replaced_by_a_patch_${func}=combined_patch_does_the_hook_of_${func}")
    endforeach()
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest)
