# SPDX-License-Identifier: GPL-3.0-only
# Tono 0.99.5-opt (https://github.com/pietrobolcato/tono, tag v0.99.5-opt = fd53624, annotated tag b6ff6d0; no stable
# release: the newest tag; the Hub lists v0.98-opt): Pietro Bolcato's four-layer generative ambient instrument
# (formerly AMB+), a fork of JIANT FM on Felucca. The felucca_web family's core (fw_core.h over the tree's
# web/emu/felucca_web.c, unmodified, built with AMBPLUS 1 plus amb_native.c: core_tono.c, tono_web.c), modelled on
# core_jiant. Built as the device (ambplus/build.sh: AMBPLUS=1 ./build.sh): GEN = tools/build.py generate() with
# AMBPLUS=1, which adds Tono's fonts (tono_fonts.h, Inter Tight) and its USB-input FIR (tono_fir.h).
# Compiled in: Tono's AMBO voices, pieces and songbook (GPL-3.0-only); five acoustic recordings and six percussion
# takes from Versilian Studios' VSCO 2 CE / VCSL (CC0); field recordings from freesound (CC0, tools/field/); three
# NASA Historical Sounds clips (Apollo 11, Shuttle radio check, JFK's Rice University address; NASA media, public
# domain); A22 (MIT), fm1-amb's MPL-2.0 harmony / Garden parts, Marbles' and Downspout's phrase ideas (MIT), msfa
# (Apache-2.0), CMUdict (BSD-2-Clause), fonts under OFL 1.1, the Fukiai icons (MIT).
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_tono ${CMAKE_SOURCE_DIR}/cores/tono)
set(_tono_ver 0.99.5-opt)
# The web unit, as a build-tree copy of the pinned web/emu/felucca_web.c (JIANT's, never built with AMBPLUS by its
# author) with what felucca.c and main.c do under AMBPLUS: its includes made absolute, then tono_web_audio.h before
# audio.c, amb_native.c before main.c and tono_web_boot.h after it, the boot / splash / loop calls (tono_web_boot.h).
# Configure stops if an anchor line is gone.
set(_tono_gen ${CMAKE_BINARY_DIR}/felucca_web/tono)
file(READ ${_tono}/web/emu/felucca_web.c _w)
function(_tono_edit from to)
    string(FIND "${_w}" "${from}" _at)
    if(_at EQUAL -1)
        message(FATAL_ERROR "tono core: web/emu/felucca_web.c no longer has the line the glue edits: ${from}")
    endif()
    string(REPLACE "${from}" "${to}" _w "${_w}")
    set(_w "${_w}" PARENT_SCOPE)
endfunction()
_tono_edit("#include \"../../firmware/src/audio.c\""
           "#include \"tono_web_audio.h\"\n#include \"../../firmware/src/audio.c\"")
_tono_edit("#include \"../../firmware/src/main.c\""
           "#include \"../../firmware/src/amb_native.c\"\n#include \"../../firmware/src/main.c\"\n#include \"tono_web_boot.h\"")
_tono_edit("    autosave_boot(boot_clean);            /* main.c: the last session's music (1.2, project.c) */"
           "    tono_web_boot_music();                /* (Tono: main.c's AMBPLUS boot, no autosave) */")
_tono_edit("    settings_poll();\n    autosave_poll();\n" "    settings_poll();\n")
_tono_edit("    if (web_booted && (int32_t)(fm1_ms - web_boot_ms) < 0 && !(fm1_ms % 20u))"
           "    if (web_booted && (int32_t)(fm1_ms - web_boot_ms) < 0)\n        tono_web_splash_ms(web_boot_ms - fm1_ms);\n    if (web_booted && (int32_t)(fm1_ms - web_boot_ms) < 0 && !(fm1_ms % 20u))")
_tono_edit("        web_boot_ms = 0;\n" "        web_boot_ms = 0;\n        tono_web_splash_end();\n")
string(REPLACE "#include \"../../" "#include \"${_tono}/" _w "${_w}")
file(WRITE ${_tono_gen}/tono_felucca_web.c.tmp "${_w}")
configure_file(${_tono_gen}/tono_felucca_web.c.tmp ${_tono_gen}/tono_felucca_web.c COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_tono}/web/emu/felucca_web.c)
fm1_add_core(tono ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_tono} UNIT core_tono.c
             DESC core_tono_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Tono by Pietro Bolcato, a fork of JIANT FM by Juan Ignacio Antonucci (Juan Jiant), a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. A22 by Jake Handy (MIT). Parts of fm1-amb by Charles Vestal (MPL-2.0). Phrase ideas after Marbles (Emilie Gillet) and Downspout (Danny Ayers), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Recordings: Versilian Studios VSCO 2 CE and VCSL, freesound field recordings (CC0), NASA Historical Sounds. Fonts under SIL OFL 1.1, the Fukiai icon font (MIT). VOICE's English words: a subset of The CMU Pronouncing Dictionary (cmudict 0.7b, Carnegie Mellon University), BSD-2-Clause. Its own licensing notes:"
             CREDITS_FILES LICENSING.md
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h ui_shapes.h felucca_tables.h felucca_lyrics.h
                 felucca_fm6.h ui_font_x.h gen_drum_maps.h dice_bars.h gen_bass.h tono_fir.h tono_fonts.h
             GEN_PYTHON "__import__('os').environ.__setitem__('AMBPLUS', '1') or __import__('build').generate()"
             VERSION ${_tono_ver}
             INCLUDES ${_tono_gen} ${CMAKE_CURRENT_LIST_DIR})
if(TARGET core_tono_obj)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_tono.c APPEND PROPERTY OBJECT_DEPENDS
                 ${_tono_gen}/tono_felucca_web.c ${CMAKE_CURRENT_LIST_DIR}/tono_web_audio.h
                 ${CMAKE_CURRENT_LIST_DIR}/tono_web_boot.h)
endif()
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). RUN_ARGS: PLAY starts the four-layer piece (the keys alone
# play the PAD layer softly, rms ~0.002, after the boot's Acid Bloom has faded)
fm1_add_rfm1(tono AUTHORS "Pietro Bolcato" "Juan Ignacio Antonucci (JIANT FM)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (A22 in {name})=firmware/src/a22/LICENSE"
                           "MPL-2.0 (fm1-amb parts in {name})=LICENSES/MPL-2.0-AMB.txt"
                           "MIT (Marbles in {name})=LICENSES/Marbles.txt"
                           "MIT (Downspout in {name})=LICENSES/Downspout.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "BSD-2-Clause (CMUdict in {name})=LICENSES/BSD-2-Clause-CMUdict.txt"
                           "CC0-1.0 (Versilian recordings in {name})=LICENSES/CC0-Versilian.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "OFL-1.1 (Chakra Petch in {name})=LICENSES/OFL-ChakraPetch.txt"
                           "OFL-1.1 (IBM Plex Mono in {name})=LICENSES/OFL-IBMPlexMono.txt"
                           "OFL-1.1 (Michroma in {name})=LICENSES/OFL-Michroma.txt"
             RUN_ARGS --press PLAY@3000)
