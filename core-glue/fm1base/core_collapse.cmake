# SPDX-License-Identifier: GPL-3.0-only
# COLLAPSE 0.5.1 (https://github.com/swtdr34mz-afk/COLLAPSE, tag v0.5.1 = 63224dc; swtdr34mz's physics drum machine:
# six instruments as masses on springs, where every hit pushes the web: MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0,
# its own submodules fm1-base = fm1-base @ b0c384b, fm1-base/bsp = felucca-bsp @ 7b77bfb): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule. The app is the repository's root (app.c, app.h,
# fm1.toml). core_collapse.c is the author's family's unit (swtdr_a_hal.h, from core_a22.c). fm1.toml's o2
# (dsp/engine.c, which includes body.c, web.c and the tables, and dsp/patterns.c) are their own units. The generate
# step is fm1-base's build.py generate() with the globals its main() sets (APP, CONF from fm1.toml, GEN = build/gen)
# and fm1-base's own font set (barlow: the release workflow sets none): the fonts and the screen reader's words
# (words.tsv); one Python expression, run in the repository's root. No samples. Not gated.
set(_cl ${CMAKE_SOURCE_DIR}/cores/COLLAPSE)
set(_cl_ver 0.5.1)
# build.py --release 0.5.1 (the release workflow's, the tag): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_579) + the major, minor and patch as two digits each: FM-1_579000501
string(TOUPPER "${_cl_ver}" _cl_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_cl_ver}")
set(_cl_id "FM-1_579")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _cl_id "0")
    endif()
    string(APPEND _cl_id "${_d}")
endforeach()
set(_cl_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))((__import__('os').environ.update(X0X_FONTSET='barlow'), __import__('sys').path.insert(0, 'fm1-base/tools'), __import__('build'))[2])")
# fm1.toml o2
set(_cl_o2 dsp/engine.c dsp/patterns.c)
set(_cl_o2_rel "")
foreach(_f IN LISTS _cl_o2)
    list(APPEND _cl_o2_rel ../../cores/COLLAPSE/${_f})
endforeach()
fm1_add_core(collapse ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cl} UNIT core_collapse.c DESC core_collapse_desc.c
             EXTRA_SOURCES ${_cl_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "COLLAPSE by swtdr34mz, MPL-2.0. The idea of instruments as masses on springs comes from Anukari by Evan Mezeske (no code of it). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_cl_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_cl_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_cl_app_ver}" FELUCCA_ID="${_cl_id}"
             INCLUDES ${_cl} ${_cl}/dsp ${_cl}/fm1-base/include ${_cl}/fm1-base/device ${_cl}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the options fm1.toml turns on (opt_flags), each file's own directory
if(TARGET core_collapse_obj)
    foreach(_f IN LISTS _cl_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/COLLAPSE/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-DFM1B_CPU2=1;-DFM1B_BACKUP=1;-I${_cl}/dsp;-I${_cl}/fm1-base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: COLLAPSE's MPL-2.0 with its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the font's
# RUN_ARGS: the sequencer starts stopped (the intro plays the six instruments once): PLAY, after the intro
fm1_add_rfm1(collapse AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} credits (CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=fm1-base/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --press PLAY@2500)
