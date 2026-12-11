# SPDX-License-Identifier: GPL-3.0-only
# BB1 2.4 by Big Beat Studio (https://github.com/TexasRADIO/bb1-firmware, tag v2.4 = 7d74cc1; GPL-3.0-only, a fork of
# Felucca by Leo Kuroshita, Hügelton Instruments): two drum machines (a synthesised 808 and sampled kits), the Dillo
# bass and effects. Its own glue family (core-glue/bigbeat), after the author's own browser build (big-beat/emulator:
# compile.py, host_prep.py, emu-release.c; tests/emu/README.md), not web/emu (left from Felucca: it includes a
# tests/hostsim.c the tree does not have):
#   - bb1_prep.py preprocesses firmware/src/felucca.c with the emulator's flags (flags.txt), the composition-21
#     recipe's and the release's candidate defines (RELEASE-BUILD-PINS.json: the device build's BB_* and its identity
#     FM-1_922002400), rewrites it as host_prep.py does and appends emu-release.c: <build>/bb1/bb1_unity.c, which
#     core_bb1.c includes. The recipe's other BB units (bb1_units.txt, checked against the recipe at every build) are
#     their own objects with the same flags.
#   - The firmware addresses the FM-1's memory map: its register windows and RAM (0x10000 .. 0x01F00000) are plain
#     zeroed memory, as in the author's build, so the module links with its data above them (a global base of
#     0x60000, MEMORY_MIB 32: the data and stack end far below the RAM window at 0x01C00000); the XIP window (CPU
#     0x02000000, past 32 MiB) is the NOR image (bb1_prep.py). Built only as an .rfm1 (FM1_RFM1_ONLY): a native core
#     would need a 32-bit address space.
#   - The sound library (the sampled kits): the release's bb1-sounds-2.3.bin, downloaded from the v2.4 release at
#     configure time and checked against the SHA-256 in RELEASE-BUILD-PINS.json (the same in the release's SHA256SUMS
#     and RELEASE.json), compiled in (bb1_sounds.c) and written into the NOR image at 0xA0000 at power-on when the
#     image holds none: the FM-1 as the author's installer leaves it.
# GATED, and the .rfm1 HOSTED_DESPITE_GATE: hosted on RemoteFM1FW only, the owner's call of 2026-12-11.
set(_bb1 ${CMAKE_SOURCE_DIR}/cores/bb1-firmware)
set(_bb1_ver 2.4)
if(NOT FM1_RFM1_ONLY)
    message(STATUS "bb1 core: built only as an .rfm1 (-DFM1_RFM1_ONLY=ON): the firmware addresses the FM-1's memory map")
    return()
endif()
file(READ ${_bb1}/RELEASE-BUILD-PINS.json _bb1_pins)
string(JSON _bb1_pin_ver GET "${_bb1_pins}" version)
string(JSON _bb1_lib GET "${_bb1_pins}" sound_library name)
string(JSON _bb1_lib_sha GET "${_bb1_pins}" sound_library sha256)
if(NOT _bb1_pin_ver STREQUAL _bb1_ver)
    message(FATAL_ERROR "bb1: RELEASE-BUILD-PINS.json says ${_bb1_pin_ver}, the glue ${_bb1_ver} (a new pin: check the glue)")
endif()
set(_bb1_gen ${CMAKE_BINARY_DIR}/bb1)
if(NOT EXISTS ${_bb1_gen}/${_bb1_lib})
    file(DOWNLOAD https://github.com/TexasRADIO/bb1-firmware/releases/download/v${_bb1_ver}/${_bb1_lib}
         ${_bb1_gen}/${_bb1_lib} EXPECTED_HASH SHA256=${_bb1_lib_sha} TLS_VERIFY ON STATUS _st)
    list(GET _st 0 _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "bb1: the sound library ${_bb1_lib} from the v${_bb1_ver} release: ${_st}")
    endif()
endif()
file(SHA256 ${_bb1_gen}/${_bb1_lib} _h)
if(NOT _h STREQUAL _bb1_lib_sha)
    message(FATAL_ERROR "bb1: ${_bb1_gen}/${_bb1_lib} is not the release's (SHA-256 ${_h})")
endif()

# the firmware's flags (bb1_prep.py flags) and its separately compiled units (bb1_units.txt)
execute_process(COMMAND ${CR_PYTHON} -I ${CMAKE_CURRENT_LIST_DIR}/bb1_prep.py flags ${_bb1} -
                OUTPUT_VARIABLE _bb1_flags RESULT_VARIABLE _rc OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "bb1: bb1_prep.py flags failed")
endif()
string(REPLACE "\n" ";" _bb1_flags "${_bb1_flags}")
set(_bb1_defs "")
foreach(_f IN LISTS _bb1_flags)
    string(REGEX REPLACE "^-D" "" _f "${_f}")
    list(APPEND _bb1_defs "${_f}")
endforeach()
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/bb1_units.txt _bb1_lines REGEX "^[^#]")
set(_bb1_units "")
set(_bb1_unit_defs "")
foreach(_l IN LISTS _bb1_lines)
    string(REPLACE " " ";" _l "${_l}")
    list(POP_FRONT _l _u)
    list(APPEND _bb1_units ../../cores/bb1-firmware/${_u})
    string(REPLACE "-D" "" _l "${_l}")
    string(REPLACE ";" "," _l "${_l}")
    if(_l STREQUAL "")
        set(_l "-")                       # (a placeholder: an empty first element would vanish from the list)
    endif()
    list(APPEND _bb1_unit_defs "${_l}")
endforeach()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/bb1_units.txt
             ${_bb1}/RELEASE-BUILD-PINS.json)

fm1_add_core(bb1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bb1} UNIT core_bb1.c DESC core_bb1_desc.c
             EXTRA_SOURCES core_bb1_glue.c bb1_sounds.c ${_bb1_units}
             FAMILY bigbeat LICENSE GPL-3.0-only
             GATED "compiles in the release's sound library (bb1-sounds-2.3.bin: LinnDrum, DrumTraks, DMX, LM-1, Simmons, Rhythm King and Drumulator samples, redistribution only declared by the maker), drum patterns named for and transcribed from records with their bass parts, the ACID bank adapted from Acid Voice charts under a separately held licence and the Picnic Filled and Ghost Town Fill fonts under the project-owner licence (BIG-BEAT-LICENSING.md)"
             CREDITS "BB1 by Big Beat Studio, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The 909 voice port after 9W9 / ER-99 (GPL-3.0), the Euclid generator after fm1-t1 (tensor-programming, GPL-3.0-only). DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. The Fukiai icon font (Hügelton Instruments), MIT. Inter Tight (The Inter Project Authors), SIL OFL 1.1. Picnic Filled and Ghost Town Fill by Taylor Rushing, under the project-owner licence. Acid-Tabs phrases by J. McConaghy / Acid-Tabs.com, CC BY-SA 4.0. The sound library (LinnDrum, DrumTraks, DMX and others) and the Big Beat pattern library: redistribution authorised by the maker, not relicensed by the firmware's licence (BIG-BEAT-LICENSING.md)."
             NO_GEN
             VERSION ${_bb1_ver}
             FLAGS -ffp-contract=off -Wno-error=implicit-function-declaration -Wno-error=int-conversion
                   -Wno-error=incompatible-pointer-types -Wno-error=incompatible-function-pointer-types
             INCLUDES ${_bb1_gen})
# the unity file: bb1_prep.py over the pinned tree (rebuilt when the tree, the script or the units list change)
file(GLOB_RECURSE _bb1_deps CONFIGURE_DEPENDS ${_bb1}/firmware/*.c ${_bb1}/firmware/*.h ${_bb1}/firmware/*.inc
                                              ${_bb1}/build/gen/*.h)
add_custom_command(OUTPUT ${_bb1_gen}/bb1_unity.c
    COMMAND ${CR_PYTHON} -I ${CMAKE_CURRENT_LIST_DIR}/bb1_prep.py unity ${_bb1} ${FM1_EMCC} ${_bb1_gen}/bb1_unity.c
            ${CMAKE_CURRENT_LIST_DIR}/bb1_units.txt
    DEPENDS ${CMAKE_CURRENT_LIST_DIR}/bb1_prep.py ${CMAKE_CURRENT_LIST_DIR}/bb1_units.txt
            ${_bb1}/big-beat/emulator/emu-release.c ${_bb1}/big-beat/emulator/flags.txt ${_bb1}/RELEASE-BUILD-PINS.json
            ${_bb1_deps}
    COMMENT "bb1: the firmware's unity build (bb1_prep.py)"
    VERBATIM)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/core_bb1.c PROPERTIES OBJECT_DEPENDS ${_bb1_gen}/bb1_unity.c)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/bb1_sounds.c PROPERTIES
    COMPILE_OPTIONS "-Wno-c23-extensions;--embed-dir=${_bb1_gen}"
    COMPILE_DEFINITIONS "FM1CORE_BB1_SOUNDS_FILE=\"${_bb1_lib}\""
    OBJECT_DEPENDS ${_bb1_gen}/${_bb1_lib})
set(_bb1_common_opt -w -ffp-contract=off -Wno-error=implicit-function-declaration -Wno-error=int-conversion
                    -Wno-error=incompatible-pointer-types -Wno-error=incompatible-function-pointer-types
                    -I${_bb1}/firmware/hal -I${_bb1}/firmware/src -I${_bb1}/build/gen -I${_bb1}/firmware/src/bb
                    -I${_bb1}/firmware/src/bb/x0x)
foreach(_u _d IN ZIP_LISTS _bb1_units _bb1_unit_defs)
    string(REPLACE "," ";" _d "${_d}")
    list(REMOVE_ITEM _d "-")
    set(_dd ${_bb1_defs} ${_d})
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_u} PROPERTIES
        COMPILE_OPTIONS "${_bb1_common_opt}" COMPILE_DEFINITIONS "${_dd}")
endforeach()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The data above the register windows (the global base,
# for this call only), 32 MiB. The licence texts: the firmware's LICENSE, LICENSING.md, BIG-BEAT-LICENSING.md (the
# sound library's and the musical data's terms) and every file in LICENSES/. RUN_ARGS: the drum machine plays from
# PLAY (its step row is BB1's power-on page).
set(FM1_RFM1_EXTRA_CFLAGS ${FM1_RFM1_EXTRA_CFLAGS} -sGLOBAL_BASE=393216)
fm1_add_rfm1(bb1 AUTHORS "Big Beat Studio" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             MEMORY_MIB 32
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "BIG-BEAT-LICENSING.md ({name}: the sound library and the musical data)=BIG-BEAT-LICENSING.md"
                           "GPL-3.0 (the 909 voice reference in {name})=LICENSES/909-reference-LICENSE"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "Apache-2.0 (the JieLi SDK notice in {name})=LICENSES/Apache-2.0.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
             HOSTED_DESPITE_GATE "the release's sound library (LinnDrum, DrumTraks, DMX and other machines' samples), patterns transcribed from records, the ACID bank and the project-owner fonts: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-11"
             RUN_ARGS --press PLAY@2000)
unset(FM1_RFM1_EXTRA_CFLAGS)
