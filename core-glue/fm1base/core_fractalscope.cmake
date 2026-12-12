# SPDX-License-Identifier: GPL-3.0-only
# FractalScope 3.1 (https://github.com/bitmat1/FractalScope, tag v3.1 = c739b81; bitmat1's fractal synthesizer: four
# instruments at once, slots 1-3 three oscillators a voice (fractal windows, shapes, ETCHSKETCH, STRING, CHAOS), slot 4
# DRUMS; MPL-2.0, the app in app/). The repository has no fm1-base of its own (build.sh and docs/DEVELOPING.md clone
# charlesvestal/fm1-base main into base/, unpinned): the glue pins one beside it, cores/fractalscope-fm1-base =
# fm1-base @ a2ee947 (fm1-base's main when v3.1 was tagged and its release asset built, 2026-12-11 23:11 UTC), with its
# submodule bsp = felucca-bsp @ cd8d138. Both unmodified. core_fractalscope.c follows core_starfish.c (the nearest
# fm1-base generation, a second fm1-base submodule, backup.c) with the app's SysEx (APP_SYSEX, as core_stack.c) and
# its 10 kHz tick (APP_TICK_FAST, as core_stack.c). The DSP (fm1.toml "o2": app/dsp/*.c) is its own units, compiled
# with PLAT_HOST as build.py's host and browser builds compile them. The generate step is fm1-base's build.py
# generate() with the globals its main() sets from the app's directory (APP = app, CONF from app/fm1.toml, GEN =
# app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and the screen reader's words (app/words.tsv); one
# Python expression, run in app/ (GEN_ROOT) with the pinned fm1-base's tools on the path. Not gated.
set(_fsc ${CMAKE_SOURCE_DIR}/cores/FractalScope)
set(_fsc_base ${CMAKE_SOURCE_DIR}/cores/fractalscope-fm1-base)
set(_fsc_ver 3.1)
# (the manager checks out the core's own submodule only: the configure checks out this one, with its bsp, when empty)
if(NOT EXISTS ${_fsc_base}/tools/build.py OR NOT EXISTS ${_fsc_base}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/fractalscope-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_fsc_base}/tools/build.py OR NOT EXISTS ${_fsc_base}/bsp/chip/ota.c)
        message(FATAL_ERROR "fractalscope core: cores/fractalscope-fm1-base (fm1-base @ a2ee947, with its bsp) is not "
                            "checked out: run git submodule update --init --recursive cores/fractalscope-fm1-base (${_err})")
    endif()
endif()
# build.py --release 3.1: APP_VERSION the release upper-cased; the package identity fm1.toml's id_prefix (FM-1_830) +
# the major, minor and patch as two digits each: FM-1_830030100 (the release notes' and the Firmware Hub's)
string(TOUPPER "${_fsc_ver}" _fsc_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_fsc_ver}")
set(_fsc_id "FM-1_830")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _fsc_id "0")
    endif()
    string(APPEND _fsc_id "${_d}")
endforeach()
set(_fsc_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../fractalscope-fm1-base/tools') or __import__('build'))")
# fm1.toml o2 (dsp/*.c), in name order
set(_fsc_o2 dsp/fractal.c dsp/music.c dsp/synth.c)
set(_fsc_o2_rel "")
foreach(_f IN LISTS _fsc_o2)
    list(APPEND _fsc_o2_rel ../../cores/FractalScope/app/${_f})
endforeach()
fm1_add_core(fractalscope ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fsc} UNIT core_fractalscope.c DESC core_fractalscope_desc.c
             EXTRA_SOURCES ${_fsc_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "FractalScope by bitmat1 (MPL-2.0). Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_fsc_gen}" PYTHON_NEEDS raqm
             VERSION ${_fsc_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_fsc_app_ver}" FELUCCA_ID="${_fsc_id}"
             INCLUDES ${_fsc}/app ${_fsc_base}/include ${_fsc_base}/device ${_fsc_base}/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the app's directory
if(TARGET core_fractalscope_obj)
    foreach(_f IN LISTS _fsc_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/FractalScope/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_fsc}/app;-I${_fsc}/app/dsp;-I${_fsc_base}/include;-I${_fsc_base}/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: FractalScope's MPL-2.0, fm1-base's
# and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(fractalscope AUTHORS "bitmat1"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, LICENSE)=${_fsc_base}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_fsc_base}/LICENSING.md"
                           "fm1-base credits (CREDITS.md)=${_fsc_base}/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_fsc_base}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_fsc_base}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_fsc_base}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_fsc_base}/assets/fonts/Barlow-OFL.txt")
