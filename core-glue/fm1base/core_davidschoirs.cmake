# SPDX-License-Identifier: GPL-3.0-only
# CHOIR-1 0.1.0 (https://github.com/crystalin/fm1choirs, tag v0.1.0 = 3a75afa; Alan Sapede's four-voice harmonizing
# choir, "inspired by Choir, the interactive musical toy by David Li": MIT, on fm1-base and felucca-bsp, MPL-2.0, its own
# submodules base = fm1-base @ 4860f8c, base/bsp = felucca-bsp @ 7a9d4da): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from LOOM-8 0.22.1's (core_loom.c: fm1-base 0a31f39, the
# same felucca-bsp; 4860f8c changes only device/lcd.c and device/sd.c after it, neither built here) without backup, the
# resource region or the second core, with lib/touch.c (APP_TOUCH) as core_sy1.c. The engine (fm1.toml "o2":
# app/harmonizer.c, choir_dsp.c, mouth_gfx.c) is its own units, compiled from the submodule with PLAT_HOST as build.py's
# host and browser builds compile them (fm1.toml has no o2_cflags / o2_include). The generate step is fm1-base's
# build.py generate() with the globals its main() sets from the app's directory (APP, CONF from app/fm1.toml, GEN =
# app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and the screen reader's words; one Python expression,
# run in app/ (GEN_ROOT). Clean-room and procedural (README): the voices are a glottal pulse through formant filters,
# the mouths are drawn in code; no samples, recordings or images from elsewhere. Not gated.
set(_dch ${CMAKE_SOURCE_DIR}/cores/fm1choirs)
set(_dch_ver 0.1.0)
# build.py --release 0.1.0 (the release's choir1-0.1.0.fwsc): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_31) + the major, minor and patch as two digits each: FM-1_31000100
string(TOUPPER "${_dch_ver}" _dch_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_dch_ver}")
set(_dch_id "FM-1_31")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _dch_id "0")
    endif()
    string(APPEND _dch_id "${_d}")
endforeach()
set(_dch_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_dch_o2 harmonizer.c choir_dsp.c mouth_gfx.c)
set(_dch_o2_rel "")
foreach(_f IN LISTS _dch_o2)
    list(APPEND _dch_o2_rel ../../cores/fm1choirs/app/${_f})
endforeach()
fm1_add_core(davidschoirs ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dch} UNIT core_davidschoirs.c DESC core_davidschoirs_desc.c
             EXTRA_SOURCES ${_dch_o2_rel}
             FAMILY fm1base LICENSE MIT
             CREDITS "CHOIR-1 by Alan Sapede (MIT), inspired by Choir, the interactive musical toy by David Li (audio by Christian Heinrichs): a clean-room, procedural work, not affiliated. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_dch_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_dch_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_dch_app_ver}" FELUCCA_ID="${_dch_id}"
             INCLUDES ${_dch}/app ${_dch}/base/include ${_dch}/base/device ${_dch}/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the files' own directory
if(TARGET core_davidschoirs_obj)
    foreach(_f IN LISTS _dch_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1choirs/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_dch}/app;-I${_dch}/base/include;-I${_dch}/base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: CHOIR-1's LICENSE (MIT), fm1-base's
# and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(davidschoirs AUTHORS "Alan Sapede"
             LICENSE_FILES "MIT ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
