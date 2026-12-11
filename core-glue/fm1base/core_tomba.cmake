# SPDX-License-Identifier: GPL-3.0-only
# TOMBA-1 1.3.1 (https://github.com/pour-over/tomba-fm1, tag v1.3.1 = 2d79c59; pourover's evolving drone, a port of
# their browser piece Tomba: MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules base = fm1-base @
# 04fc883, base/bsp = felucca-bsp @ eb05b1c): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified
# submodule, from CHOPPAH's and SY1's glue (core_choppah.c, core_sy1.c: c8e0599 + 18eadad; 1.3.1 adds the MKE-P37 board, off here), with lib/touch.c
# (APP_TOUCH), btdev.c (APP_BTDEV) and Bluetooth audio's calls answered as a radio that is off (from 1.3.1 by fm1-base's own radio_none.c). The
# engine (fm1.toml "o2": app/tomba_dsp.c) is its own unit, compiled from the submodule with PLAT_HOST as build.py's
# host and browser builds compile it (fm1.toml has no o2_cflags / o2_include). The generate step is fm1-base's build.py
# generate() with the globals its main() sets from the app's directory (APP, CONF from app/fm1.toml, GEN =
# app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and the screen reader's words; one Python expression,
# run in app/ (GEN_ROOT). No samples or tables from elsewhere: the drone, the rain, the ticks and the room are
# synthesized (app/tomba_dsp.c). Not gated.
set(_tmb ${CMAKE_SOURCE_DIR}/cores/tomba-fm1)
set(_tmb_ver 1.3.1)
# build.py --release 1.3.1 (the release's tomba-1.3.1.fwsc): APP_VERSION the release in capitals; the package identity
# fm1.toml's id_prefix (FM-1_71) + the major, minor and patch as two digits each: FM-1_71010301
string(TOUPPER "${_tmb_ver}" _tmb_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_tmb_ver}")
set(_tmb_id "FM-1_71")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _tmb_id "0")
    endif()
    string(APPEND _tmb_id "${_d}")
endforeach()
set(_tmb_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2
set(_tmb_o2 tomba_dsp.c)
set(_tmb_o2_rel "")
foreach(_f IN LISTS _tmb_o2)
    list(APPEND _tmb_o2_rel ../../cores/tomba-fm1/app/${_f})
endforeach()
fm1_add_core(tomba ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_tmb} UNIT core_tomba.c DESC core_tomba_desc.c
             EXTRA_SOURCES ${_tmb_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "TOMBA-1 by pourover, MPL-2.0, on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_tmb_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_tmb_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_tmb_app_ver}" FELUCCA_ID="${_tmb_id}"
             INCLUDES ${_tmb}/app ${_tmb}/base/include ${_tmb}/base/device ${_tmb}/base/lib)
# the o2 unit's own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the file's own directory
if(TARGET core_tomba_obj)
    foreach(_f IN LISTS _tmb_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/tomba-fm1/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_tmb}/app;-I${_tmb}/base/include;-I${_tmb}/base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: TOMBA-1's LICENSE (MPL-2.0),
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. RUN_ARGS: one key (A4), as the firmware is
# played: every key is the key (silent at power-on; the three-key chord at once ends with no drone sounding, as each
# key in turn moves the drone)
fm1_add_rfm1(tomba AUTHORS "pourover"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --keys 16)
