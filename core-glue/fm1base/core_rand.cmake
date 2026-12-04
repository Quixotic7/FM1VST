# SPDX-License-Identifier: GPL-3.0-only
# RAND 1.1.0 (https://github.com/swtdr34mz-afk/RAND, tag v1.1.0 = 54ed5d6; swtdr34mz's percussion synth after the
# concept of the Behringer EDGE and the Moog DFAM: one voice, eight steps, a clock up to x128, the keys a patchbay:
# MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ 2bb8e74, fm1-base/bsp =
# felucca-bsp @ 2bd9dbe): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule. The app is
# the repository's root (app.c, app.h, fm1.toml). core_rand.c is the author's family's unit (swtdr_a_hal.h, from
# core_a22.c). fm1.toml's o2 (dsp/rand_core.c, which includes the other dsp/*.c) are their own units. The generate
# step is fm1-base's build.py generate() with the globals its main() sets (APP, CONF from fm1.toml, GEN = build/gen)
# and the release workflow's X0X_FONTSET=barlow: the fonts and the screen reader's words (words.tsv); one Python
# expression, run in the repository's root. No samples. Not gated.
set(_rn ${CMAKE_SOURCE_DIR}/cores/RAND)
set(_rn_ver 1.1.0)
# build.py --release 1.1.0 (the release workflow's, the tag): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_588) + the major, minor and patch as two digits each: FM-1_588010100
string(TOUPPER "${_rn_ver}" _rn_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_rn_ver}")
set(_rn_id "FM-1_588")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _rn_id "0")
    endif()
    string(APPEND _rn_id "${_d}")
endforeach()
set(_rn_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))((__import__('os').environ.update(X0X_FONTSET='barlow'), __import__('sys').path.insert(0, 'fm1-base/tools'), __import__('build'))[2])")
# fm1.toml o2
set(_rn_o2 dsp/rand_core.c)
set(_rn_o2_rel "")
foreach(_f IN LISTS _rn_o2)
    list(APPEND _rn_o2_rel ../../cores/RAND/${_f})
endforeach()
fm1_add_core(rand ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_rn} UNIT core_rand.c DESC core_rand_desc.c
             EXTRA_SOURCES ${_rn_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "RAND by swtdr34mz, MPL-2.0. After the concept of the Behringer EDGE and the Moog DFAM (no code, sound or artwork of theirs). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_rn_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_rn_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_rn_app_ver}" FELUCCA_ID="${_rn_id}"
             INCLUDES ${_rn} ${_rn}/dsp ${_rn}/fm1-base/include ${_rn}/fm1-base/device ${_rn}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, each file's own directory
if(TARGET core_rand_obj)
    foreach(_f IN LISTS _rn_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/RAND/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_rn}/dsp;-I${_rn}/fm1-base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: RAND's MPL-2.0 with its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the font's
# RUN_ARGS: the keys are a patchbay (none pressed: no cable) and the sequencer starts stopped: PLAY
fm1_add_rfm1(rand AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} credits (CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=fm1-base/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --press PLAY@2000 --keys none)
