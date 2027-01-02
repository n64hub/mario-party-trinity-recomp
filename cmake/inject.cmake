# Included by MP3's project() (CMAKE_PROJECT_MarioParty3Recompiled_INCLUDE, tools/build.sh, tools/build_windows.sh and
# tools/build_web.sh): adds the guest games, their names kept apart from MP3's (on Linux each one object linked privately, mp2_all.o and
# mp1_all.o; on Windows and for the page each guest's objects with every name renamed mp2_* or mp1_*, listed in its game's order in
# COMBINED_MP2_OBJECTS and COMBINED_MP1_OBJECTS), src/combined.cpp, which switches between them, and src/boards.cpp, other games' boards in MP3, to MP3's program once MP3's CMakeLists.txt has made it.
# It also gives the program its own name and version (COMBINED_PROGRAM_NAME and COMBINED_VERSION, below).
set(COMBINED_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/..")

# What the program is made from beside MP3's checkout, for online play's game check (the engine's src/netplay/
# game_code.cmake), which lets two copies play only if they are made from the same: this repo's own sources, and each
# guest's code, which its own build made and the build scripts name (COMBINED_GUEST_CODES).
if(NOT COMBINED_GUEST_CODES)
    message(FATAL_ERROR "inject.cmake: no COMBINED_GUEST_CODES, the guests' game_code.txt files")
endif()
set(MP_GAME_CODE_MORE "${COMBINED_SOURCE_DIR}/src;${COMBINED_SOURCE_DIR}/cmake;${COMBINED_GUEST_CODES}")

# The program's name, said only here: its window title and the launcher's. Its id, the name's letters and digits, names
# the executable and the folder of its config and saves (%LOCALAPPDATA%\<id>, ~/.config/<id>), which are its own, apart
# from MP3's. Both reach MP3's main.cpp through its include/marioparty3.h (MP_PROGRAM_NAME, MP_PROGRAM_ID).
set(COMBINED_PROGRAM_NAME "Mario Party Trinity: Recompiled")
# The program's version, its own and not MP3's: the launcher shows it (runtime-patches/launcher.patch), and a release
# is tagged v<it> (tools/release.sh). A release bumps it.
set(COMBINED_VERSION "0.2.50")
set(COMBINED_REPO "n64hub/mario-party-trinity-recomp")
string(REGEX REPLACE "[^A-Za-z0-9]" "" COMBINED_PROGRAM_ID "${COMBINED_PROGRAM_NAME}")
# For the build scripts' staging, beside the program in the build folder: its id, and its recomplauncher.json, which
# RecompLauncher and Quiver Launcher read to set the program up, show its settings and start it. It is MP3's with the
# program's name, repo and folders, and what the guests add, each from its own game's file: its ROM, asked for beside
# MP3's and passed in the variable src/launcher.cpp reads it from (MP3's goes as --rom=, as in MP3's), and
# See-Through Models, MP2's option in the program's Game Options, with the program's own default (src/settings.cpp).
# Its files are in the folder the launcher keeps for the program, {data}, as MP3's are.
file(WRITE "${CMAKE_BINARY_DIR}/program_id.txt" "${COMBINED_PROGRAM_ID}\n")
set(launcher_mp3 "${CMAKE_SOURCE_DIR}/recomplauncher.json")
set(launcher_mp2 "${COMBINED_SOURCE_DIR}/lib/mario-party-2-recomp/recomplauncher.json")
set(launcher_mp1 "${COMBINED_SOURCE_DIR}/lib/mario-party-recomp/recomplauncher.json")
file(READ "${launcher_mp3}" launcher)
string(REPLACE "\"Mario Party 3: Recompiled\"" "\"${COMBINED_PROGRAM_NAME}\"" launcher "${launcher}")
string(REPLACE "\"n64hub/mario-party-3-recomp\"" "\"${COMBINED_REPO}\"" launcher "${launcher}")
string(REPLACE "MarioParty3Recompiled" "${COMBINED_PROGRAM_ID}" launcher "${launcher}")
string(JSON launcher SET "${launcher}" start env "{}")
foreach(guest mp2 mp1)
    file(READ "${launcher_${guest}}" guest_launcher)
    string(JSON input GET "${guest_launcher}" inputs 0)
    string(JSON input SET "${input}" id "\"${guest}\"")
    string(JSON at LENGTH "${launcher}" inputs)
    string(JSON launcher SET "${launcher}" inputs ${at} "${input}")
    string(TOUPPER "COMBINED_${guest}_ROM" variable)
    string(JSON launcher SET "${launcher}" start env ${variable} "\"{input:${guest}}\"")
endforeach()
# What Play opens: the program's own launcher, with Start Game, Mods and the rest.
string(JSON launcher SET "${launcher}" start opens "\"launcher\"")
# The saves, with the records the program keeps beside them (minigame_records.txt, board_records.txt,
# minigame_choices.txt, party_options.txt, played_minigames.txt, coin_bank.txt: each named with a _, which a crash report's text is not).
# A launcher matches the copies it keeps by their place in this list, and only while it has as many entries.
string(JSON launcher SET "${launcher}" saves [=[["{data}/saves", "{data}/*_*.txt"]]=])
# What a PC needs, as the README has it (Vulkan 1.2 is RT64's).
string(JSON launcher SET "${launcher}" system linux graphics [=[{ "vulkan": "1.2" }]=])
string(JSON launcher SET "${launcher}" system linux minimum [=[{
    "os": "glibc 2.35 or newer (Ubuntu 22.04, Debian 12 or later)",
    "gpu": "A Vulkan driver"
}]=])
# The settings, with See-Through Models and the program's own Mini-Game Room Pictures, Costumes on Boards
# and Costumes in Minigames (src/settings.cpp, the same words) after Input Lag, as on the tab (launchers show them in this order).
function(launcher_setting from id out)
    string(JSON last LENGTH "${from}" settings)
    math(EXPR last "${last} - 1")
    foreach(i RANGE ${last})
        string(JSON at GET "${from}" settings ${i} id)
        if(at STREQUAL id)
            string(JSON setting GET "${from}" settings ${i})
            set(${out} "${setting}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    message(FATAL_ERROR "recomplauncher.json has no setting ${id}")
endfunction()
file(READ "${launcher_mp2}" guest_launcher)
launcher_setting("${guest_launcher}" see_through_models see_through)
string(JSON see_through SET "${see_through}" defaults see_through_models [["\"Original\""]])
set(room_pictures [=[{
    "id": "room_pictures",
    "label": "Mini-Game Room Pictures",
    "help": "The pictures in the Mini-Game Room's Mario Party 1 and Mario Party 2 books, which the game takes on this PC as you play each minigame. On: pictures are taken, kept on this PC and shown, each play's in place of the last one's. Show Only: the pictures you already have are shown and stay as they are, and no new one is taken. Off: none is taken, saved or shown, and those books have only words. Pictures you already have are kept.",
    "in": "graphics",
    "group": "Graphics",
    "choices": [
        { "label": "Off", "set": { "room_pictures": "\"Off\"" } },
        { "label": "Show Only", "set": { "room_pictures": "\"ShowOnly\"" } },
        { "label": "On", "set": { "room_pictures": "\"On\"" } }
    ],
    "defaults": { "room_pictures": "\"On\"" }
}]=])
set(board_costumes [=[{
    "id": "board_costumes",
    "label": "Costumes on Boards",
    "help": "What the players wear in a party on boards. All: costumes on Mario Party 2 boards and matching MP1/MP3 boards (such as pirates on Yoshi's Tropical Island and Deep Bloober Sea). Original: costumes on Mario Party 2's own boards only; usual clothes on MP1 and MP3 boards. Off: usual clothes on all boards, including Mario Party 2. Takes effect the next time a board loads, such as after a minigame.",
    "in": "graphics",
    "group": "Graphics",
    "choices": [
        { "label": "Off", "set": { "board_costumes": "\"Off\"" } },
        { "label": "Original", "set": { "board_costumes": "\"Original\"" } },
        { "label": "All", "set": { "board_costumes": "\"All\"" } }
    ],
    "defaults": { "board_costumes": "\"All\"" }
}]=])
set(minigame_costumes [=[{
    "id": "minigame_costumes",
    "label": "Costumes in Minigames",
    "help": "What the players wear in the minigames of a party and of the Mini-Game Room, where they wear an outfit from the coin bank or the board's costume, on the boards that Costumes on Boards dresses. Off: their usual clothes, as in Mario Party 2. On: the board's costume, in every game's minigames. A minigame that dresses the players itself still does. It changes from the next minigame on.",
    "in": "graphics",
    "group": "Graphics",
    "choices": [
        { "label": "Off", "set": { "minigame_costumes": "\"Off\"" } },
        { "label": "On", "set": { "minigame_costumes": "\"On\"" } }
    ],
    "defaults": { "minigame_costumes": "\"On\"" }
}]=])
set(party_extras [=[{
    "id": "party_extras",
    "label": "Party Extras",
    "help": "What this program adds to the party, in one switch. On: more characters to pick for a party, from the game's next start, each marked Experimental there until it is well tested. An online match has the game's own characters. Off: the party as on the console.",
    "in": "general",
    "group": "General",
    "choices": [
        { "label": "Off", "set": { "party_extras": "\"Off\"" } },
        { "label": "On", "set": { "party_extras": "\"On\"" } }
    ],
    "defaults": { "party_extras": "\"Off\"" }
}]=])
set(launcher_screen [=[{
    "id": "launcher_screen",
    "label": "Launcher",
    "help": "What comes up when the program starts. Original: its own launcher, where you start the game. Skip: the game itself, once the ROMs of all three games are in. Mods, updates and ROMs are still in its launcher: to get there, quit the game and choose Exit to Launcher.",
    "in": "general",
    "group": "General",
    "choices": [
        { "label": "Original", "set": { "launcher_screen": "\"Original\"" } },
        { "label": "Skip", "set": { "launcher_screen": "\"Skip\"" } }
    ],
    "defaults": { "launcher_screen": "\"Original\"" }
}]=])
set(title_screen [=[{
    "id": "title_screen",
    "label": "Title Screen",
    "help": "Whether the game opens with its title screen. Original: the title screen, until you press Start. Skip: the choice of a save file comes up in its place.",
    "in": "general",
    "group": "General",
    "choices": [
        { "label": "Original", "set": { "title_screen": "\"Original\"" } },
        { "label": "Skip", "set": { "title_screen": "\"Skip\"" } }
    ],
    "defaults": { "title_screen": "\"Original\"" }
}]=])
launcher_setting("${launcher}" input_lag input_lag)
launcher_setting("${launcher}" startup_logos startup_logos)
# MP3's settings that start otherwise here (src/settings.cpp). Looked up first, so that one MP3 renames stops the build.
set(own_default_window_text HideDuringAnimation)
set(own_default_wm_option Fullscreen)
set(own_default_texture_filter Original)
foreach(id window_text wm_option texture_filter)
    launcher_setting("${launcher}" ${id} own_default)
endforeach()
set(settings "[]")
string(JSON last LENGTH "${launcher}" settings)
math(EXPR last "${last} - 1")
foreach(i RANGE ${last})
    string(JSON setting GET "${launcher}" settings ${i})
    string(JSON id GET "${setting}" id)
    if(DEFINED own_default_${id})
        string(JSON setting SET "${setting}" defaults ${id} "\"\\\"${own_default_${id}}\\\"\"")
    endif()
    if(id STREQUAL res_option)
        string(JSON at LENGTH "${settings}")
        string(JSON settings SET "${settings}" ${at} "${party_extras}")
    endif()
    string(JSON at LENGTH "${settings}")
    string(JSON settings SET "${settings}" ${at} "${setting}")
    if(setting STREQUAL input_lag)
        math(EXPR at "${at} + 1")
        string(JSON settings SET "${settings}" ${at} "${see_through}")
        math(EXPR at "${at} + 1")
        string(JSON settings SET "${settings}" ${at} "${room_pictures}")
        math(EXPR at "${at} + 1")
        string(JSON settings SET "${settings}" ${at} "${board_costumes}")
        math(EXPR at "${at} + 1")
        string(JSON settings SET "${settings}" ${at} "${minigame_costumes}")
    endif()
    if(setting STREQUAL startup_logos)
        math(EXPR at "${at} + 1")
        string(JSON settings SET "${settings}" ${at} "${title_screen}")
        math(EXPR at "${at} + 1")
        string(JSON settings SET "${settings}" ${at} "${launcher_screen}")
    endif()
endforeach()
string(JSON launcher SET "${launcher}" settings "${settings}")
file(WRITE "${CMAKE_BINARY_DIR}/recomplauncher.json" "${launcher}\n")
set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${launcher_mp3}" "${launcher_mp2}" "${launcher_mp1}")

# RT64's options are MP3's CMakeLists.txt's, which adds RT64 after this file is read, and a guest needs one MP3 leaves
# off. An MP2 board's opening parade (overlay 0x55: Toad and the players running across under the board's name) draws
# its runners in an RSP task of their own, apart from their shadows, and RT64 dropped a pass whose triangles all lay
# past 4:3's sides: in a wide window each runner vanished short of the window's edge with its shadow running on, and
# came in only once inside 4:3 (#217). RT64_DRAW_PAST_SIDES still draws such a pass, as MP2's own build has it on for.
# MP2's patch (widescreen.c's widescreen_parade) already moves the places they run between past the window's edges.
set(RT64_DRAW_PAST_SIDES ON)
# MP1's Coin Block Blitz (0x14) puts its ? blocks' square shadows a little above the grass, up to four times its depth's
# slope, and RT64 passes a decal only within one: one or two of the eight shadows showed, one cut in half, the rest
# none (#224). RT64_RDP_DECAL_TOLERANCE passes a decal within the RDP's own tolerance, 2 to 4 times its slope, as MP1's
# own build has it on for. The huge shadow a hit ? block throws, which would then darken the whole floor, MP1's own
# src/game/huge_forms.cpp hides, linked with the rest of MP1's game code.
set(RT64_RDP_DECAL_TOLERANCE ON)
# MP1 draws a 320x240 framebuffer in its heap as it starts and later decodes pictures into that memory. RT64 kept the
# framebuffer and drew a picture loaded from there from what it last drew instead: once an MP1 minigame's rules screen
# put its preview there, it was solid black, and so was nearly every one after it (#263). MP1's own build has
# RT64_DROP_CPU_WRITTEN_FRAMEBUFFERS on for the same: a framebuffer is dropped once the CPU has changed a quarter of its
# bytes.
set(RT64_DROP_CPU_WRITTEN_FRAMEBUFFERS ON)
# The picture of a line of MP3's text is drawn in strips of 21 rows with a join of two rows between them (the engine's
# src/hud.cpp), each loaded from the text's own memory. A guest's framebuffer RT64 still keeps there (Face Lift's, once
# back on the board) is taken for such a join where one of its rows lines up with the text's, and as the join is taller
# than the one row found, RT64 drops the find and drew the join from an empty texture: a gap across the letters, as in
# "View Map" by the star (#666). RT64_TILE_COPY_TMEM_FALLBACK draws it from what the game loaded.
set(RT64_TILE_COPY_TMEM_FALLBACK ON)
# RT64 puts what RDRAM holds of a framebuffer over its picture where that differs from the hash it last took of it, as a
# write by the CPU, and takes that hash only as the framebuffer is shown. RDRAM never holds the picture (render to RAM is
# off), so anything that changed there since showed for a frame in the 4:3 middle, with the wide sides as drawn: black on
# MP3's results screen, back from MP1's Tug o' War. MP3 and MP1 clear a framebuffer by a fill before they draw it,
# and RT64_HASH_FILLED_FRAMEBUFFERS takes the hash again as such a list ends.
set(RT64_HASH_FILLED_FRAMEBUFFERS ON)
# Bowl Over (MP1) opens as one view that splits in two while the line between them slides down from the top of the screen:
# the game moves only the two views' scissors, 2 rows of 240 a tick, and RT64 drew no place between two of the game's
# frames for a scissor, so on a 120 Hz display the line held for four frames and then jumped, while the world in both
# views moved on each (#998). RT64_INTERPOLATE_SCISSORS draws the scissors between their two places as well.
set(RT64_INTERPOLATE_SCISSORS ON)
# RT64 times a game frame by the VIs the last three took, and where they differed drew no frame in between until three in
# a row took as many again: each time one of the game's frames ran long or a VI came uneven, the picture fell to the
# game's own 30 frames a second for a few of them, as in the camera's flight that opens Bowl Over (#998).
# RT64_UNEVEN_FRAME_RATES draws them at the rate of the fastest of the three.
set(RT64_UNEVEN_FRAME_RATES ON)

# The shaders the page is built with (each game's src/rt64_shaders.txt says how it was recorded): this program's own
# (src/web_shaders.txt) and MP3's first part, built before the first frame, then each game's sections, for Texture
# Filtering at Original and again at Nearest (cmake/web_shaders.cmake).
if (EMSCRIPTEN)
    include("${CMAKE_CURRENT_LIST_DIR}/web_shaders.cmake")
    set(COMBINED_SHADER_LIST "${CMAKE_BINARY_DIR}/combined_shaders.txt")
    set(own_shaders "${COMBINED_SOURCE_DIR}/src/web_shaders.txt")
    set(shader_filters "${COMBINED_SOURCE_DIR}/src/web_filters.txt")
    set(mp3_shaders "${CMAKE_SOURCE_DIR}/src/rt64_shaders.txt")
    set(mp2_shaders "${COMBINED_SOURCE_DIR}/lib/mario-party-2-recomp/src/rt64_shaders.txt")
    set(mp1_shaders "${COMBINED_SOURCE_DIR}/lib/mario-party-recomp/src/rt64_shaders.txt")
    web_shader_list("${COMBINED_SHADER_LIST}" "${own_shaders}" "${shader_filters}"
        "=${mp3_shaders}" "mp2_=${mp2_shaders}" "mp1_=${mp1_shaders}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${own_shaders}" "${shader_filters}" "${mp3_shaders}" "${mp2_shaders}" "${mp1_shaders}")
    set(CMAKE_PROJECT_rt64_INCLUDE "${CMAKE_CURRENT_LIST_DIR}/web_shader_list.cmake")
endif()

function(combined_add_guest)
    set_target_properties(MarioParty3Recompiled PROPERTIES OUTPUT_NAME "${COMBINED_PROGRAM_ID}")
    if (WIN32)
        # No console beside the game: MP3's CMakeLists.txt opens one for a RelWithDebInfo build, its test build, which is
        # what tools/build_windows.sh makes for players too. What it printed there names the other players' addresses in
        # an online match. A run with its stderr sent to a file (2> log.txt) still writes it.
        set_target_properties(MarioParty3Recompiled PROPERTIES
            LINK_FLAGS_RELWITHDEBINFO "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
    endif()
    target_compile_definitions(MarioParty3Recompiled PRIVATE
        "MP_PROGRAM_NAME=\"${COMBINED_PROGRAM_NAME}\"" "MP_PROGRAM_ID=\"${COMBINED_PROGRAM_ID}\"")
    # src/logos.cpp: the games' logos, read from their ROMs as the program runs (the roulette's marks), and MP1's title
    # pictures, whose sides src/title_pictures.cpp paints on. src/settings.cpp:
    # the program's own options among MP3's, which MP3's config.cpp calls (runtime-patches/config.patch).
    # src/online.cpp: online play, every game on MP3's one netplay. src/start_watch.cpp: a report of a start that got
    # stuck. src/room_books.cpp: the Mini-Game Room's guest books' pictures and rules. src/costumes.cpp: Waluigi's and
    # Daisy's costumes on MP2's costume boards. src/board_records.cpp: the guest boards' finished games and winners.
    # src/music_room.cpp: the castle's Sound Room's pages of the guests' songs and sounds. src/bank.cpp: the coin bank.
    # src/minigame_toggles.cpp: the minigames a party draws from, as party setup has them set, and
    # src/party_options.cpp: its Party Options. src/yoshi.cpp: Yoshi's
    # colours from the coin bank, and src/character_colours.cpp: the other characters', put on them in every file of theirs
    # the three games unpack. src/updater.cpp: newer releases, and an update to one. src/update_page.cpp: the launcher's
    # page for them. src/village.cpp: the launcher's picture and menu, a village (icons/village*). src/extra_guests.cpp:
    # Party Extras' characters' bodies, and the guests' movements made over for them. src/controls_page.cpp: the Controls
    # tab, a Controller Settings screen (icons/controller_settings*). src/game_options.cpp: every other option on one
    # screen, in place of the General, Graphics and Sound tabs (icons/game_options*). src/install_page.cpp: the games' ROMs
    # and the mods on one, in place of the Mods tab (icons/install_mods*). src/flat_icons.cpp: the guests' and Party Extras'
    # characters' icons on Chance Time's blocks, and src/drawn_icons.cpp: Waluigi's and Daisy's on MP1's.
    # src/bank_models.cpp: the special banks' models and pictures. src/extra_characters.cpp: Party Extras' characters, made
    # from MP3's own models by src/models.cpp and src/retarget.cpp, which src/select_extras.cpp gives MP3's character
    # select, and src/party_extras.cpp: whether it shows them.
    target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_SOURCE_DIR}/src/combined.cpp"
        "${COMBINED_SOURCE_DIR}/src/boards.cpp" "${COMBINED_SOURCE_DIR}/src/launcher.cpp"
        "${COMBINED_SOURCE_DIR}/src/logos.cpp" "${COMBINED_SOURCE_DIR}/src/title_pictures.cpp"
        "${COMBINED_SOURCE_DIR}/src/settings.cpp"
        "${COMBINED_SOURCE_DIR}/src/online.cpp" "${COMBINED_SOURCE_DIR}/src/start_watch.cpp"
        "${COMBINED_SOURCE_DIR}/src/room_books.cpp" "${COMBINED_SOURCE_DIR}/src/costumes.cpp"
        "${COMBINED_SOURCE_DIR}/src/board_records.cpp" "${COMBINED_SOURCE_DIR}/src/bank.cpp"
        "${COMBINED_SOURCE_DIR}/src/minigame_toggles.cpp" "${COMBINED_SOURCE_DIR}/src/party_options.cpp"
        "${COMBINED_SOURCE_DIR}/src/music_room.cpp" "${COMBINED_SOURCE_DIR}/src/yoshi.cpp"
        "${COMBINED_SOURCE_DIR}/src/character_colours.cpp"
        "${COMBINED_SOURCE_DIR}/src/updater.cpp" "${COMBINED_SOURCE_DIR}/src/update_page.cpp"
        "${COMBINED_SOURCE_DIR}/src/extra_guests.cpp" "${COMBINED_SOURCE_DIR}/src/village.cpp"
        "${COMBINED_SOURCE_DIR}/src/controls_page.cpp" "${COMBINED_SOURCE_DIR}/src/game_options.cpp"
        "${COMBINED_SOURCE_DIR}/src/install_page.cpp" "${COMBINED_SOURCE_DIR}/src/flat_icons.cpp"
        "${COMBINED_SOURCE_DIR}/src/drawn_icons.cpp" "${COMBINED_SOURCE_DIR}/src/bank_models.cpp"
        "${COMBINED_SOURCE_DIR}/src/extra_characters.cpp" "${COMBINED_SOURCE_DIR}/src/models.cpp"
        "${COMBINED_SOURCE_DIR}/src/retarget.cpp" "${COMBINED_SOURCE_DIR}/src/select_extras.cpp"
        "${COMBINED_SOURCE_DIR}/src/party_extras.cpp")
    foreach(picture village.jpg village_sky.jpg village_signs.png village_new.png village_motion.png
            controller_settings.png game_options.png install_mods.png)
        string(REGEX REPLACE "\\..*" "_bytes" name "${picture}")
        add_custom_command(
            OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${name}.c" "${CMAKE_CURRENT_BINARY_DIR}/${name}.h"
            COMMAND file_to_c "${COMBINED_SOURCE_DIR}/icons/${picture}" ${name}
                "${CMAKE_CURRENT_BINARY_DIR}/${name}.c" "${CMAKE_CURRENT_BINARY_DIR}/${name}.h"
            DEPENDS "${COMBINED_SOURCE_DIR}/icons/${picture}" file_to_c)
        target_sources(MarioParty3Recompiled PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/${name}.c"
            "${CMAKE_CURRENT_BINARY_DIR}/${name}.h")
    endforeach()
    # MP3's main.cpp calls src/launcher.cpp's options in place of its own (runtime-patches/launcher.patch).
    set_property(SOURCE "${CMAKE_SOURCE_DIR}/src/main/main.cpp" APPEND PROPERTY COMPILE_DEFINITIONS COMBINED_LAUNCHER=1
        "COMBINED_VERSION=\"${COMBINED_VERSION}\"")
    set_property(SOURCE "${COMBINED_SOURCE_DIR}/src/updater.cpp" APPEND PROPERTY COMPILE_DEFINITIONS
        "COMBINED_VERSION=\"${COMBINED_VERSION}\"" "COMBINED_REPO=\"${COMBINED_REPO}\"")
    set_property(SOURCE "${CMAKE_SOURCE_DIR}/src/game/config.cpp" APPEND PROPERTY COMPILE_DEFINITIONS COMBINED_SETTINGS=1)
    set_source_files_properties("${COMBINED_SOURCE_DIR}/src/combined.cpp" PROPERTIES COMPILE_DEFINITIONS COMBINED_WITH_MP1=1)
    # MP3's hook at omOvlGotoEx's start (its src/game/survey.cpp) reaches combined.cpp's __wrap_mp_survey_goto first,
    # which calls MP3's own as __real_mp_survey_goto: where a board's minigame goes to MP2 or MP1 instead. And every
    # game's pad flush's call of the engine's mp_netplay_flush reaches src/online.cpp's __wrap_mp_netplay_flush first:
    # the facts a game would take from frames another game played, across a switch.
    if (MSVC OR EMSCRIPTEN)
        # Objects, each on the link line in its game's own link order, and not one library linked whole: of two copies
        # of a function in a COMDAT of copies (a patched function, in PatchesLib and in RecompiledFuncs; clang-cl's
        # RECOMP_FUNC is one), lld-link keeps the first object's, and a /WHOLEARCHIVE library's last member's. wasm-ld keeps the first too.
        file(STRINGS "${COMBINED_MP2_OBJECTS}" mp2_objects)
        file(STRINGS "${COMBINED_MP1_OBJECTS}" mp1_objects)
        set_source_files_properties(${mp2_objects} ${mp1_objects} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_sources(MarioParty3Recompiled PRIVATE ${mp2_objects} ${mp1_objects})
        if (MSVC)
            target_link_options(MarioParty3Recompiled PRIVATE "-wrap:mp_survey_goto" "-wrap:mp_netplay_flush")
        else()
            target_link_options(MarioParty3Recompiled PRIVATE "-Wl,--wrap=mp_survey_goto" "-Wl,--wrap=mp_netplay_flush")
        endif()
    else()
        set_source_files_properties("${COMBINED_MP2_OBJECT}" "${COMBINED_MP1_OBJECT}"
            PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
        target_sources(MarioParty3Recompiled PRIVATE "${COMBINED_MP2_OBJECT}" "${COMBINED_MP1_OBJECT}")
        target_link_options(MarioParty3Recompiled PRIVATE "-Wl,--wrap=mp_survey_goto" "-Wl,--wrap=mp_netplay_flush")
    endif()
    # MP3's hooks of functions mp3-patches replaces (COMBINED_HOOKS, tools/mp3_patches.sh), whose patch does
    # the hook's work itself: the game's run and the patches' each define recomp_hooked_function_replaced_by_a_patch_<name>
    # beside such a function, to fail the link, so the patches' one is renamed (the name is a macro once pasted).
    foreach(func IN LISTS COMBINED_HOOKS)
        target_compile_definitions(PatchesLib PRIVATE
            "recomp_hooked_function_replaced_by_a_patch_${func}=combined_patch_does_the_hook_of_${func}")
    endforeach()
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL combined_add_guest)
