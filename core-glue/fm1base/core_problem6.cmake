# SPDX-License-Identifier: GPL-3.0-only
# PROBLEM 6 1.7.0 (https://github.com/swtdr34mz-afk/PROBLEM-6, tag v1.7.0 = cee470b; swtdr34mz's seven-voice polysynth
# with poly mod, effects, a polyphonic step sequencer and an arpeggiator: MPL-2.0, all its sounds synthesized, on
# fm1-base and felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ b0c384b, fm1-base/bsp = felucca-bsp @
# 7b77bfb): the fm1-base glue (core-glue/fm1base/README.md, swtdr_unit.h) over the unmodified submodule. The app is
# the repository's root. The generate step is fm1-base's build.py generate() with the globals its main() sets (APP,
# CONF from fm1.toml, GEN = build/gen), run in the root with X0X_FONTSET=terminus, as the release workflow
# (.github/workflows/build.yml) sets it: the Terminus pixel fonts, not fm1-base's default Barlow. The sound engine is
# fm1.toml's o2 units. Not gated.
set(_p6 ${CMAKE_SOURCE_DIR}/cores/problem-6)
set(_p6_ver 1.7.0)
# build.py --release 1.7.0 (the workflow: the tag without its v): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_580) + the major, minor and patch as two digits each: FM-1_580010700
string(TOUPPER "${_p6_ver}" _p6_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_p6_ver}")
set(_p6_id "FM-1_580")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _p6_id "0")
    endif()
    string(APPEND _p6_id "${_d}")
endforeach()
set(_p6_gen "(lambda b: (__import__('os').environ.__setitem__('X0X_FONTSET', 'terminus'), setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, 'fm1-base/tools') or __import__('build'))")
fm1_add_core(problem6 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_p6} UNIT core_problem6.c DESC core_problem6_desc.c
             EXTRA_SOURCES ../../cores/problem-6/dsp/engine.c
                           ../../cores/problem-6/dsp/fx.c
                           ../../cores/problem-6/dsp/clock.c
                           ../../cores/problem-6/dsp/params.c
                           ../../cores/problem-6/dsp/presets.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "PROBLEM 6 by swtdr34mz, MPL-2.0. The instrument it is modelled on is the Sequential Prophet-6, its SPACE reverb's idea the Meris Mercury7's, its delay's the Walrus Audio Meraki's (no code, samples or artwork of any). Not affiliated with them. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. Fonts: Terminus (Dimitar Zhekov), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_p6_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_p6_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_p6_app_ver}" FELUCCA_ID="${_p6_id}"
             INCLUDES ${_p6} ${_p6}/dsp ${_p6}/fm1-base/include ${_p6}/fm1-base/device ${_p6}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds
if(TARGET core_problem6_obj)
    foreach(_f engine fx clock params presets)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/problem-6/dsp/${_f}.c PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_p6}/dsp;-I${_p6};-I${_p6}/fm1-base/include;-I${_p6}/fm1-base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: PROBLEM 6's licence and its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the fonts'
fm1_add_rfm1(problem6 AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "Credits ({name}, CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "Terminus font licence=fm1-base/assets/fonts/Terminus-LICENSE.txt")
