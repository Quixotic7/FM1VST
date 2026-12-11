# SPDX-License-Identifier: GPL-3.0-only
# GARGOYLE 0.1.10 (https://github.com/swtdr34mz-afk/GARGOYLE, tag v0.1.10 = 40daa17; swtdr34mz's 8-bit drone synth in a
# dungeon, 16 algorithms after the old sound chips, an 8-bit echo, a GROOVE of chiptune noises: MPL-2.0, on fm1-base
# and felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ 2bb8e74, fm1-base/bsp = felucca-bsp @ 2bd9dbe,
# the same as FIKH-S 0.4.4's): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule. The app
# is the repository's root (app.c, app.h, fm1.toml). core_gargoyle.c is the author's family's unit (swtdr_a_hal.h),
# as core_fikhs.c. fm1.toml's o2 unit (dsp/chip_core.c, which includes the other dsp/*.c) is its own unit. The
# generate step is fm1-base's build.py generate() with the globals its main() sets (APP, CONF from fm1.toml, GEN =
# build/gen) and the release workflow's X0X_FONTSET=terminus: the platform's fonts and the screen reader's words
# (words.tsv); one Python expression, run in the repository's root. The serif faces (ui_serif.h, Liberation Serif
# Bold, OFL) and the room pictures (art.h, from tools/art/*.png by tools/gen_art.py) are committed. No samples.
# GATED (the room pictures, see fm1_add_core); hosted on RemoteFM1FW only, the owner's call of 2026-12-07: a gated core
# builds only with -DFM1_PUBLIC_BUILD=OFF.
set(_gy ${CMAKE_SOURCE_DIR}/cores/GARGOYLE)
set(_gy_ver 0.1.10)
# build.py --release 0.1.10 (the release workflow's, the tag): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_594) + the major, minor and patch as two digits each: FM-1_594000110
string(TOUPPER "${_gy_ver}" _gy_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_gy_ver}")
set(_gy_id "FM-1_594")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _gy_id "0")
    endif()
    string(APPEND _gy_id "${_d}")
endforeach()
set(_gy_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))((__import__('os').environ.update(X0X_FONTSET='terminus'), __import__('sys').path.insert(0, 'fm1-base/tools'), __import__('build'))[2])")
# fm1.toml o2
set(_gy_o2 dsp/chip_core.c)
set(_gy_o2_rel "")
foreach(_f IN LISTS _gy_o2)
    list(APPEND _gy_o2_rel ../../cores/GARGOYLE/${_f})
endforeach()
fm1_add_core(gargoyle ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gy} UNIT core_gargoyle.c DESC core_gargoyle_desc.c
             EXTRA_SOURCES ${_gy_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "GARGOYLE by swtdr34mz, MPL-2.0. All sounds synthesized after the principles of the old sound chips (no code or sound of any chip or game). The room and start-screen pictures made by swtdr34mz with ChatGPT. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Fonts: Liberation Serif (Red Hat, Google), SIL OFL 1.1, and Terminus (Dimitar Zhekov), SIL OFL 1.1."
             GATED "draws a D&D-style Beholder in one of its eight dungeon rooms (art.h, from tools/art/scenes.png) and names an algorithm BEHOLDER, a monster of Wizards of the Coast's Dungeons and Dragons"
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_gy_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_gy_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_gy_app_ver}" FELUCCA_ID="${_gy_id}"
             INCLUDES ${_gy} ${_gy}/dsp ${_gy}/fm1-base/include ${_gy}/fm1-base/device ${_gy}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, each file's own directory
if(TARGET core_gargoyle_obj)
    foreach(_f IN LISTS _gy_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/GARGOYLE/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_gy}/dsp;-I${_gy}/fm1-base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: GARGOYLE's MPL-2.0 with its credits,
# Liberation's OFL, fm1-base's and felucca-bsp's MPL-2.0 with their notes, Terminus's licence
fm1_add_rfm1(gargoyle AUTHORS "swtdr34mz"
             HOSTED_DESPITE_GATE "the D&D-style Beholder picture and the BEHOLDER name: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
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
