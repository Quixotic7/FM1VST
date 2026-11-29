# SPDX-License-Identifier: GPL-3.0-only
# BA-55 0.3.0 (https://github.com/swtdr34mz-afk/BA-55, tag v0.3.0 = 4bdc06e; swtdr34mz's monophonic bassline after the
# concept of the Erica Synths Bassline DB-01, its 64-step sequencer, a groove, 12 filterbank effects and a reverb:
# MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ 2bb8e74, fm1-base/bsp =
# felucca-bsp @ 2bd9dbe): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule. The app is
# the repository's root (app.c, app.h, fm1.toml). core_ba55.c is the author's family's unit (swtdr_a_hal.h, from
# core_a22.c). fm1.toml's o2 (dsp/ba55_core.c, which includes the other dsp/*.c) are their own units. The generate
# step is fm1-base's build.py generate() with the globals its main() sets (APP, CONF from fm1.toml, GEN = build/gen)
# and the release workflow's X0X_FONTSET=terminus: the fonts and the screen reader's words (words.tsv); one Python
# expression, run in the repository's root. No samples. Not gated.
set(_ba ${CMAKE_SOURCE_DIR}/cores/BA-55)
set(_ba_ver 0.3.0)
# build.py --release 0.3.0 (the release workflow's, the tag): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_592) + the major, minor and patch as two digits each: FM-1_592000300
string(TOUPPER "${_ba_ver}" _ba_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_ba_ver}")
set(_ba_id "FM-1_592")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _ba_id "0")
    endif()
    string(APPEND _ba_id "${_d}")
endforeach()
set(_ba_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))((__import__('os').environ.update(X0X_FONTSET='terminus'), __import__('sys').path.insert(0, 'fm1-base/tools'), __import__('build'))[2])")
# fm1.toml o2
set(_ba_o2 dsp/ba55_core.c)
set(_ba_o2_rel "")
foreach(_f IN LISTS _ba_o2)
    list(APPEND _ba_o2_rel ../../cores/BA-55/${_f})
endforeach()
fm1_add_core(ba55 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ba} UNIT core_ba55.c DESC core_ba55_desc.c
             EXTRA_SOURCES ${_ba_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "BA-55 by swtdr34mz, MPL-2.0. Unofficial: after the concept of the Erica Synths Bassline DB-01 (no code, sound or artwork of theirs). The filter after Vadim Zavalishin's published form, with saturating integrators. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Terminus (Dimitar Zhekov), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_ba_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_ba_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_ba_app_ver}" FELUCCA_ID="${_ba_id}"
             INCLUDES ${_ba} ${_ba}/dsp ${_ba}/fm1-base/include ${_ba}/fm1-base/device ${_ba}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, each file's own directory
if(TARGET core_ba55_obj)
    foreach(_f IN LISTS _ba_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/BA-55/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_ba}/dsp;-I${_ba}/fm1-base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: BA-55's MPL-2.0 with its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the font's
fm1_add_rfm1(ba55 AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} credits (CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "Terminus font licence=fm1-base/assets/fonts/Terminus-LICENSE.txt")
