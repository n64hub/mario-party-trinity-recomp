# The page's shader list (docs/web.md, The shader list), put together from the games' own. cmake/inject.cmake includes
# this, and so can a script (cmake -P) that wants to see the list.
#
# Every game's page starts with Texture Filtering at Nearest, which draws each of a game's shaders with its text filter
# cleared (bits 12 and 13 of other mode H, a line's second word) and RT64's linear filtering off (bit 4 of its flags,
# the fifth), so the games' lists hold them so. This program starts at Original, which leaves the filter the game set:
# nearly always bilinear (2), and where not, src/web_filters.txt says which. The few drawn with linear filtering on are
# in src/web_shaders.txt. So the list has each game's sections twice: first with the filters back, what a player who
# changes nothing draws with, then as the game's list has them, in sections named nearest_, for one who picks Nearest.

# A line of a list with its text filter set: 0 point, 2 bilinear, 3 average.
function(web_shader_with_filter line filter out)
    string(SUBSTRING "${line}" 0 13 before)
    string(SUBSTRING "${line}" 13 1 digit)
    string(SUBSTRING "${line}" 14 -1 after)
    math(EXPR digit "(0x${digit} & 12) | ${filter}" OUTPUT_FORMAT HEXADECIMAL)
    string(SUBSTRING "${digit}" 2 1 digit)
    set(${out} "${before}${digit}${after}" PARENT_SCOPE)
endfunction()

# A line as Nearest draws it: no text filter, and linear filtering off.
function(web_shader_nearest line out)
    web_shader_with_filter("${line}" 0 line)
    string(LENGTH "${line}" digits)
    math(EXPR at "${digits} - 2")
    string(SUBSTRING "${line}" 0 ${at} before)
    string(SUBSTRING "${line}" ${at} 1 digit)
    math(EXPR last "${digits} - 1")
    string(SUBSTRING "${line}" ${last} 1 after)
    math(EXPR digit "0x${digit} & 14" OUTPUT_FORMAT HEXADECIMAL)
    string(SUBSTRING "${digit}" 2 1 digit)
    set(${out} "${before}${digit}${after}" PARENT_SCOPE)
endfunction()

# Writes the list to <out>: <own>, this program's own shaders, as Original draws them, and each list given after
# <filters> behind it. A list is given as <prefix>=<file>, and its sections are named after the prefix (two games have a
# RulesBoard). One with a prefix gets its first part, what its own page builds before the first frame, as a section
# <prefix>start. One with none goes on in the part before the first section, which is built before the program's first
# frame.
function(web_shader_list out own filters)
    set(shader "[0-9a-f]+ [0-9a-f]+ [0-9a-f]+ [0-9a-f]+ [0-9a-f]+")
    file(STRINGS "${filters}" lines REGEX "^${shader} ")
    foreach(line ${lines})
        string(REGEX MATCH "^${shader}" key "${line}")
        string(REGEX REPLACE "^${shader} " "" names "${line}")
        string(REPLACE " " ";" names "${names}")
        set(found "")
        foreach(name ${names})
            if(name STREQUAL "point")
                list(APPEND found 0)
            elseif(name STREQUAL "bilinear")
                list(APPEND found 2)
            elseif(name STREQUAL "average")
                list(APPEND found 3)
            else()
                message(FATAL_ERROR "${filters}: \"${name}\" is no text filter (point, bilinear or average): ${line}")
            endif()
        endforeach()
        set("filter_${key}" "${found}")
    endforeach()

    set(original "")
    set(nearest "section nearest_start\n")
    foreach(list "=${own}" ${ARGN})
        string(FIND "${list}" "=" at)
        string(SUBSTRING "${list}" 0 ${at} prefix)
        math(EXPR at "${at} + 1")
        string(SUBSTRING "${list}" ${at} -1 file)
        if(NOT prefix STREQUAL "")
            string(APPEND original "section ${prefix}start\n")
            string(APPEND nearest "section nearest_${prefix}start\n")
        endif()
        file(STRINGS "${file}" lines REGEX "^(section |${shader})")
        foreach(line ${lines})
            if(line MATCHES "^section +(.+)$")
                string(APPEND original "section ${prefix}${CMAKE_MATCH_1}\n")
                string(APPEND nearest "section nearest_${prefix}${CMAKE_MATCH_1}\n")
                continue()
            endif()
            web_shader_nearest("${line}" cleared)
            string(APPEND nearest "${cleared}\n")
            if(list STREQUAL "=${own}")
                # As a play at Original named it, its filter in it.
                string(APPEND original "${line}\n")
                continue()
            endif()
            set(found 2)
            if(DEFINED "filter_${line}")
                set(found "${filter_${line}}")
            endif()
            foreach(filter ${found})
                web_shader_with_filter("${line}" ${filter} with)
                string(APPEND original "${with}\n")
            endforeach()
        endforeach()
    endforeach()
    file(CONFIGURE OUTPUT "${out}" CONTENT "${original}${nearest}" @ONLY)
endfunction()
