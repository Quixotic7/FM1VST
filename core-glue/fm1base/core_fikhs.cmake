# SPDX-License-Identifier: GPL-3.0-only
# FIKH-S 0.4.3 (https://github.com/swtdr34mz-afk/FIKH-S, tag v0.4.3 = fcafee5; swtdr34mz's experimental drone, bass
# and texture synth after the concept of the Forge TME VHIKK X, 22 algorithms, a delay with a frequency shifter in its
# feedback, an ambient reverb: MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules fm1-base =
# fm1-base @ 2bb8e74, fm1-base/bsp = felucca-bsp @ 2bd9dbe): the fm1-base glue (core-glue/fm1base/README.md) over the
# unmodified submodule. The app is the repository's root (app.c, app.h, fm1.toml). core_fikhs.c is the author's
# family's unit (swtdr_a_hal.h, from core_a22.c). fm1.toml's o2 unit (dsp/fikh_core.c, which includes the other
# dsp/*.c) is its own unit. The generate step is fm1-base's build.py generate() with the globals its main() sets
# (APP, CONF from fm1.toml, GEN = build/gen) and the release workflow's X0X_FONTSET=terminus: the platform's fonts and
# the screen reader's words (words.tsv); one Python expression, run in the repository's root. The panel's serif faces
# are committed (ui_serif.h, Liberation Serif Bold, OFL). No samples. Not gated.
set(_fk ${CMAKE_SOURCE_DIR}/cores/FIKH-S)
set(_fk_ver 0.4.3)
# build.py --release 0.4.3 (the release workflow's, the tag): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_593) + the major, minor and patch as two digits each: FM-1_593000403
string(TOUPPER "${_fk_ver}" _fk_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_fk_ver}")
set(_fk_id "FM-1_593")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _fk_id "0")
    endif()
    string(APPEND _fk_id "${_d}")
endforeach()
set(_fk_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))((__import__('os').environ.update(X0X_FONTSET='terminus'), __import__('sys').path.insert(0, 'fm1-base/tools'), __import__('build'))[2])")
# fm1.toml o2
set(_fk_o2 dsp/fikh_core.c)
set(_fk_o2_rel "")
foreach(_f IN LISTS _fk_o2)
    list(APPEND _fk_o2_rel ../../cores/FIKH-S/${_f})
endforeach()
fm1_add_core(fikhs ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fk} UNIT core_fikhs.c DESC core_fikhs_desc.c
             EXTRA_SOURCES ${_fk_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "FIKH-S by swtdr34mz, MPL-2.0. Unofficial: after the concept of the Forge TME VHIKK X, its reverb's modes after the Walrus Audio SLÖER (no code, sound or artwork of theirs). The filter after Vadim Zavalishin's published form, the Hilbert pair's coefficients published by Olli Niemitalo. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Fonts: Liberation Serif (Red Hat, Google), SIL OFL 1.1, and Terminus (Dimitar Zhekov), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_fk_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_fk_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_fk_app_ver}" FELUCCA_ID="${_fk_id}"
             INCLUDES ${_fk} ${_fk}/dsp ${_fk}/fm1-base/include ${_fk}/fm1-base/device ${_fk}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, each file's own directory
if(TARGET core_fikhs_obj)
    foreach(_f IN LISTS _fk_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/FIKH-S/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_fk}/dsp;-I${_fk}/fm1-base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: FIKH-S's MPL-2.0 with its credits,
# Liberation's OFL, fm1-base's and felucca-bsp's MPL-2.0 with their notes, Terminus's licence
fm1_add_rfm1(fikhs AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} credits (CREDITS.md)=CREDITS.md"
                           "SIL OFL 1.1 (Liberation Serif)=fonts/LiberationSerif-OFL.txt"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "Terminus font licence=fm1-base/assets/fonts/Terminus-LICENSE.txt")
