# SPDX-License-Identifier: GPL-3.0-only
# JEKYLL/HYDE 1.0.1 by Skylark Sound Design (https://github.com/SkylarkSoundDesign/jekyll-hyde, tag v1.0.1 = aab7ee1;
# GPL-3.0-only with the FM1 SDK linking exception): a twin mono synth (two analog-style engines, Jekyll and Hyde,
# with their own sequencers and arpeggiators, tape echo and spring reverb, 20 factory scenes) on M-VAVE's open APP
# V14 (fm1_open: app/ over sdk/, whose device engine is the binary sdk/lib/libfm1_engine.a), whose panel is Jekyll/Hyde
# only. The fm1open glue (core-glue/fm1open/README.md) after core_fm1_open (the same Simulator.c, byte for byte) over
# the unmodified submodule, built as the APP's browser build is (tools/Build-Web.ps1's Build-Simulator): every .c
# under app/ but app/board/ (the hardware), web/ (web/engine: the engine's open C source in the place of
# libfm1_engine.a, and Simulator.c, the browser's platform layer) and third_party/synth/, with FM1_HOST_TEST and
# FM1_OPEN_WEB, the same include order and -fwrapv -ffp-contract=off. One difference, so that the panel is the
# device's: app/screen.c without FM1_OPEN_WEB (the device's shell over jh_ui; the browser preview swaps in the stock
# screen, stock-ui/screen.c, for its page's hooks). Simulator.c is included by the unit (core_jekyllhyde.c), the rest
# are their own units. The proprietary engine library is not linked. Nothing is generated. Not compiled: stock-ui/
# (the stock screen and M-VAVE's 128-voice factory DX7 bank: app/fm_factory.c holds one voice of it instead)
set(_jh ${CMAKE_SOURCE_DIR}/cores/jekyll-hyde)
set(_jh_ver 1.0.1)
set(_jh_glue ${CMAKE_CURRENT_LIST_DIR})
file(RELATIVE_PATH _jh_rel ${_jh_glue} ${_jh})
file(GLOB_RECURSE _jh_abs CONFIGURE_DEPENDS ${_jh}/app/*.c ${_jh}/web/*.c ${_jh}/third_party/synth/*.c)
list(FILTER _jh_abs EXCLUDE REGEX "/app/board/")
list(FILTER _jh_abs EXCLUDE REGEX "/web/engine/Simulator\\.c$")   # (in the unit)
list(SORT _jh_abs)
set(_jh_units "")
foreach(_f IN LISTS _jh_abs)
    file(RELATIVE_PATH _r ${_jh} ${_f})
    list(APPEND _jh_units ${_jh_rel}/${_r})
endforeach()
if(NOT EXISTS ${_jh}/web/engine/Simulator.c OR NOT EXISTS ${_jh}/app/screen.c OR NOT EXISTS ${_jh}/app/jekyllhyde/jh_ui.c)
    message(FATAL_ERROR "jekyllhyde: no web/engine/Simulator.c, app/screen.c or app/jekyllhyde/jh_ui.c in ${_jh} (a new pin: check the glue)")
endif()

fm1_add_core(jekyllhyde ${_jh_glue} SOURCE ${_jh} UNIT core_jekyllhyde.c DESC core_jekyllhyde_desc.c
             EXTRA_SOURCES ${_jh_units}
             FAMILY fm1open LICENSE GPL-3.0-only
             GATED "app/fm_factory.c compiles in one voice (PIANO 1) from M-VAVE's V15 DX7 bank, as fm1_open and DX747 do"
             NO_GEN
             VERSION ${_jh_ver}
             CREDITS "JEKYLL/HYDE by Skylark Sound Design, on M-VAVE's open FM1 APP (fm1_open V14, Copyright (c) 2026 M-VAVE, GPL-3.0-only with the FM1 SDK linking exception), with its open web engine (incorporating contributions by Vikram Rojo).\nThe FM model is a C adaptation of MSFA / Dexed (Google, Pascal Gauthier: Apache-2.0). The 303 after Open303 (Robin Schmidt), 808 and Pluck after DaisySP (Electrosmith, Emilie Gillet), the SVF after stmlib (Emilie Gillet), the PSG after emu2149 (Mitsutaka Okazaki), the SEA codec after Daninet/sea-codec (Dani Biro): MIT.\nThe one factory DX7 voice (app/fm_factory.c) is the first of M-VAVE's V15 bank (Apache-2.0, THIRD_PARTY.md). The full notices: LICENSE.md and THIRD_PARTY.md."
             FLAGS -fwrapv -ffp-contract=off
             DEFINES FM1_HOST_TEST FM1_OPEN_WEB
             INCLUDES ${_jh}/web/engine ${_jh}/web/synth ${_jh}/third_party/synth ${_jh}/sdk/include ${_jh}/app/synth
                      ${_jh}/app)
if(TARGET core_jekyllhyde_obj)
    # the firmware's own units: warnings off, its arithmetic flags (Build-Web.ps1)
    list(TRANSFORM _jh_units PREPEND ${_jh_glue}/ OUTPUT_VARIABLE _jh_paths)
    set_source_files_properties(${_jh_paths} PROPERTIES COMPILE_OPTIONS "-w;-fwrapv;-ffp-contract=off")
    # the device's panel: app/screen.c's shell over jh_ui, not the browser preview's stock screen
    set_source_files_properties(${_jh_glue}/${_jh_rel}/app/screen.c PROPERTIES
        COMPILE_OPTIONS "-w;-fwrapv;-ffp-contract=off;-UFM1_OPEN_WEB")
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: LICENSE.md (GPL-3.0 with the SDK
# linking exception) and THIRD_PARTY.md (the MIT and Apache-2.0 components compiled in, the factory voice's source).
# Power-on plays a 3.6 s intro (any button or key skips it); the keys play the perform channel (SPLIT C4 at power-on:
# Jekyll below, Hyde above): rfm1_run's chord sounds
fm1_add_rfm1(jekyllhyde AUTHORS "Skylark Sound Design"
             HOSTED_DESPITE_GATE "one V15 DX7 voice compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE.md"
                           "THIRD_PARTY.md ({name})=THIRD_PARTY.md")
