# SPDX-License-Identifier: GPL-3.0-only
# FINGERPAINT 1.3 (https://github.com/ewlusky/fingerpaint-fm1, tag v1.3 = 393507c; Evan (ewlusky)'s MPE pad synth and
# gesture loop pedal for a ROLI Lightpad: MIT, its wavetables computed by fm1/tools/wt_make.py (fm1/app/fpm_wt.h,
# committed), on fm1-base and felucca-bsp, MPL-2.0): the fm1-base glue (core-glue/fm1base/README.md) over the
# unmodified submodule, from GlyphBox's glue (core_glyphboxfm1pocket.c: the same fm1-base, a second submodule) with the
# second core simulated (core_fmy262.c), btdev.c (core_starfish.c) and the 1 kHz tick (core_amb.c). Its app is fm1/app
# (app.h, app.c, fm1.toml, the o2 units); the repository has no fm1-base of its own (fm1/build.sh prepare fetches it
# at PIN with felucca-bsp at BSP_PIN into fm1/work/fm1-base), so fm1-base is a second submodule,
# cores/fingerpaint-fm1-base = charlesvestal/fm1-base @ 0a31f39 (PIN), with its own bsp = felucca-bsp @ 7a9d4da
# (BSP_PIN, the one fm1-base pins). The manager checks out the core's own submodule only: the configure checks out this
# one too when it is empty.
# The sound engine, the player and the pad's setup (fm1.toml "o2": fpm_engine.c, fpm_play.c, fpm_pad.c) are their own
# units, compiled from the submodule with PLAT_HOST as build.py's host and browser builds compile them. The generate
# step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP, CONF from
# fm1/app/fm1.toml, GEN = fm1/app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and the screen reader's words
# (fm1/app/words.tsv); one Python expression, run in fm1/app (GEN_ROOT). Not gated.
set(_fp ${CMAKE_SOURCE_DIR}/cores/fingerpaint-fm1)
set(_fp_ver 1.3)
set(_fpb ${CMAKE_SOURCE_DIR}/cores/fingerpaint-fm1-base)
if(NOT EXISTS ${_fpb}/tools/build.py OR NOT EXISTS ${_fpb}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/fingerpaint-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_fpb}/tools/build.py OR NOT EXISTS ${_fpb}/bsp/chip/ota.c)
        message(FATAL_ERROR "fingerpaint core: ${_fpb} is empty: git submodule update --init --recursive "
                            "cores/fingerpaint-fm1-base (${_err})")
    endif()
endif()
# fm1/build.sh package (FINGERPAINT_FM1_VERSION 1.3): build.py --release 1.3, APP_VERSION "1.3", the package identity
# fm1.toml's id_prefix (FM-1_953) + the major, minor and patch as two digits each: FM-1_953010300 (the Hub's)
string(TOUPPER "${_fp_ver}" _fp_app_ver)
set(_fp_id FM-1_953010300)
set(_fp_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../../fingerpaint-fm1-base/tools') or __import__('build'))")
# fm1.toml o2
set(_fp_o2 fpm_engine.c fpm_play.c fpm_pad.c)
set(_fp_o2_rel "")
foreach(_f IN LISTS _fp_o2)
    list(APPEND _fp_o2_rel ../../cores/fingerpaint-fm1/fm1/app/${_f})
endforeach()
fm1_add_core(fingerpaint ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fp} UNIT core_fingerpaint.c
             DESC core_fingerpaint_desc.c
             EXTRA_SOURCES ${_fp_o2_rel}
             FAMILY fm1base LICENSE MIT
             CREDITS "FINGERPAINT by Evan (ewlusky), MIT. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0, with Henri David's Bluetooth stack (not built here). Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT fm1/app GEN_PYTHON "${_fp_gen}" PYTHON_NEEDS raqm
             VERSION ${_fp_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_fp_app_ver}" FELUCCA_ID="${_fp_id}"
             INCLUDES ${_fp}/fm1/app ${_fpb}/include ${_fpb}/device ${_fpb}/lib)
# the o2 unit's own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the app's directory and the generated headers
if(TARGET core_fingerpaint_obj)
    foreach(_f IN LISTS _fp_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fingerpaint-fm1/fm1/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_fp}/fm1/app;-I${_fp}/fm1/app/build/gen;-I${_fpb}/include;-I${_fpb}/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: FINGERPAINT's MIT, fm1-base's and
# felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(fingerpaint AUTHORS "Evan (ewlusky)"
             LICENSE_FILES "MIT ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, LICENSE)=${_fpb}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_fpb}/LICENSING.md"
                           "fm1-base credits (CREDITS.md)=${_fpb}/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_fpb}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_fpb}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_fpb}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_fpb}/assets/fonts/Barlow-OFL.txt")
