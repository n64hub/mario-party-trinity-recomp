# Included by MP3's project() (CMAKE_PROJECT_MarioParty3Recompiled_INCLUDE, tools/build.sh): adds MP2's game, linked
# privately into one object (mp2_all.o, tools/build.sh), and src/combined.cpp, which switches between the two, to MP3's
# program once MP3's CMakeLists.txt has made it.
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
function(combined_add_guest)
    set_source_files_properties("${COMBINED_MP2_OBJECT}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_MP2_OBJECT}" "${COMBINED_SOURCE_DIR}/src/combined.cpp")
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest)
