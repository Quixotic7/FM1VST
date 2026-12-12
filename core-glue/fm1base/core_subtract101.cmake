# SPDX-License-Identifier: GPL-3.0-only
# Subtract 101 0.1-beta7 (https://github.com/BestChickCorea/subtract-101, tag v0.1-beta7 = 5b322df; BestChickCorea's
# subtractive synth to learn on: a Learning Hub of 15 chapters, an Ear Trainer, 64 factory patches and 64 of your own,
# a rhythm generator, a screen reader, Zoom and high-contrast themes: MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0,
# its own submodules base = fm1-base @ cf3ad9c, base/bsp = felucca-bsp @ eb01a61). No stable release on GitHub (all its
# tags are pre-releases): pinned the newest, which is the Firmware Hub's 0.1-beta7: list it as beta. The fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule; the unit (core_subtract101.c) is the swtdr34mz cores'
# fm1-base unit copied (backup.c, APP_BATTERY_RAW's supply), on LOOM-8's fm1-base and 14 commits on. fm1.toml's o2
# units (the engine: app/dsp/sub_patch.c, sub_engine.c, sub_fx.c) are their own units. The generate step is fm1-base's
# build.py generate() with the globals its main() sets from the app's directory (APP, CONF from app/fm1.toml, GEN =
# app/build/gen): the platform's fonts (Barlow Semi Condensed, OFL) and the screen reader's words (app/words.tsv); one
# Python expression, run in app/ (GEN_ROOT). No samples: the engine is synthesis, the patches the author's own.
set(_s101 ${CMAKE_SOURCE_DIR}/cores/subtract-101)
set(_s101_ver 0.1-beta7)
# build.py --release 0.1-beta7 (the release workflow's, the tag): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_101) + the major, minor and patch as two digits each: FM-1_101000100
string(TOUPPER "${_s101_ver}" _s101_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_s101_ver}")
set(_s101_id "FM-1_101")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _s101_id "0")
    endif()
    string(APPEND _s101_id "${_d}")
endforeach()
set(_s101_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2
set(_s101_o2 dsp/sub_patch.c dsp/sub_engine.c dsp/sub_fx.c)
set(_s101_o2_rel "")
foreach(_f IN LISTS _s101_o2)
    list(APPEND _s101_o2_rel ../../cores/subtract-101/app/${_f})
endforeach()
fm1_add_core(subtract101 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_s101} UNIT core_subtract101.c DESC core_subtract101_desc.c
             EXTRA_SOURCES ${_s101_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "Subtract 101 by BestChickCorea, MPL-2.0. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Fonts: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_s101_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_s101_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_s101_app_ver}" FELUCCA_ID="${_s101_id}"
             INCLUDES ${_s101}/app ${_s101}/app/dsp ${_s101}/base/include ${_s101}/base/device ${_s101}/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, fm1.toml's include (dsp)
if(TARGET core_subtract101_obj)
    foreach(_f IN LISTS _s101_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/subtract-101/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_s101}/app;-I${_s101}/app/dsp;-I${_s101}/base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: Subtract 101's LICENSE (MPL-2.0),
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(subtract101 AUTHORS "BestChickCorea"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "fm1-base notice (base/NOTICE)=base/NOTICE"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
