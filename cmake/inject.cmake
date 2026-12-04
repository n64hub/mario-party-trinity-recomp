# Included by MP3's project() (CMAKE_PROJECT_MarioParty3Recompiled_INCLUDE, tools/build.sh and tools/build_windows.sh):
# adds the guest games, their names kept apart from MP3's (on Linux each one object linked privately, mp2_all.o and
# mp1_all.o; on Windows MP2's objects with every name renamed mp2_*, listed in order in COMBINED_MP2_OBJECTS, and no MP1
# yet), and src/combined.cpp, which switches between them, to MP3's program once MP3's CMakeLists.txt has made it.
# It also gives the program its own name (COMBINED_PROGRAM_NAME, below).
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")

# The program's name, said only here: its window title and the launcher's. Its id, the name's letters and digits, names
# the executable and the folder of its config and saves (%LOCALAPPDATA%\<id>, ~/.config/<id>), which are its own, apart
# from MP3's. Both reach MP3's main.cpp through its include/marioparty3.h (MP_PROGRAM_NAME, MP_PROGRAM_ID).
set(COMBINED_PROGRAM_NAME "Mario Party Trinity: Recompiled")
set(COMBINED_REPO "n64hub/mario-party-trinity-recomp")
string(REGEX REPLACE "[^A-Za-z0-9]" "" COMBINED_PROGRAM_ID "${COMBINED_PROGRAM_NAME}")
# For the build scripts' staging, beside the program in the build folder: its id, and MP3's recomplauncher.json (the
# launcher's entry: name, repo, program, config and saves folders) made the program's.
file(WRITE "${CMAKE_BINARY_DIR}/program_id.txt" "${COMBINED_PROGRAM_ID}\n")
file(READ "${CMAKE_SOURCE_DIR}/recomplauncher.json" launcher)
string(REPLACE "\"Mario Party 3: Recompiled\"" "\"${COMBINED_PROGRAM_NAME}\"" launcher "${launcher}")
string(REPLACE "\"n64hub/mario-party-3-recomp\"" "\"${COMBINED_REPO}\"" launcher "${launcher}")
string(REPLACE "MarioParty3Recompiled" "${COMBINED_PROGRAM_ID}" launcher "${launcher}")
file(WRITE "${CMAKE_BINARY_DIR}/recomplauncher.json" "${launcher}")
set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/recomplauncher.json")

function(combined_add_guest)
    set_target_properties(MarioParty3Recompiled PROPERTIES OUTPUT_NAME "${COMBINED_PROGRAM_ID}")
    target_compile_definitions(MarioParty3Recompiled PRIVATE
        "MP_PROGRAM_NAME=\"${COMBINED_PROGRAM_NAME}\"" "MP_PROGRAM_ID=\"${COMBINED_PROGRAM_ID}\"")
    target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_SOURCE_DIR}/src/combined.cpp")
    # MP3's hook at omOvlGotoEx's start (its src/game/survey.cpp) reaches combined.cpp's __wrap_mp_survey_goto first,
<<<<<<< HEAD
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
=======
    # which calls MP3's own as __real_mp_survey_goto: where a board's minigame goes to MP2 instead.
    target_link_options(MarioParty3Recompiled PRIVATE "-Wl,--wrap=mp_survey_goto")
    # MP3's hooks of functions mp3-patches replaces (COMBINED_HOOKS, tools/mp3_patches.sh's combined_hooks), whose patch
    # does the hook's work itself: the game's run and the patches' each define
    # recomp_hooked_function_replaced_by_a_patch_<name> beside such a function, to fail the link, so the patches' one is
    # renamed (the name is a macro once pasted).
    foreach(func IN LISTS COMBINED_HOOKS)
        target_compile_definitions(PatchesLib PRIVATE
            "recomp_hooked_function_replaced_by_a_patch_${func}=combined_patch_does_the_hook_of_${func}")
    endforeach()
>>>>>>> origin/main
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest)
