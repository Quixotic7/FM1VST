# SPDX-License-Identifier: GPL-3.0-only
# STRANGER SYNTH 0.10.1 (https://github.com/swtdr34mz-afk/STRANGER_SYNTH, tag v0.10.1 = e82a660; swtdr34mz's performance
# synth after the 80s film scores, with an arpeggiator, a heartbeat, tape effects and a drawn night town: MPL-2.0, all
# its sounds synthesized, on fm1-base and felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ b0c384b,
# fm1-base/bsp = felucca-bsp @ 7b77bfb): the fm1-base glue (core-glue/fm1base/README.md, swtdr_unit.h) over the
# unmodified submodule. The app is the repository's root. The generate step is fm1-base's build.py generate() with the
# globals its main() sets (APP, CONF from fm1.toml, GEN = build/gen), run in the root with X0X_FONTSET=terminus, as
# the release workflow (.github/workflows/build.yml) sets it: the Terminus pixel fonts, not fm1-base's default Barlow.
# The sound engine is fm1.toml's o2 units. Not gated.
set(_sts ${CMAKE_SOURCE_DIR}/cores/stranger-synth)
set(_sts_ver 0.10.1)
# build.py --release 0.10.1 (the workflow: the tag without its v): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_576) + the major, minor and patch as two digits each: FM-1_576001001
string(TOUPPER "${_sts_ver}" _sts_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_sts_ver}")
set(_sts_id "FM-1_576")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _sts_id "0")
    endif()
    string(APPEND _sts_id "${_d}")
endforeach()
set(_sts_gen "(lambda b: (__import__('os').environ.__setitem__('X0X_FONTSET', 'terminus'), setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, 'fm1-base/tools') or __import__('build'))")
fm1_add_core(stranger_synth ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sts} UNIT core_stranger_synth.c DESC core_stranger_synth_desc.c
             EXTRA_SOURCES ../../cores/stranger-synth/dsp/engine.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "STRANGER SYNTH by swtdr34mz, MPL-2.0, based on his OFFWORLD. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. Fonts: Terminus (Dimitar Zhekov), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_sts_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_sts_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_sts_app_ver}" FELUCCA_ID="${_sts_id}"
             INCLUDES ${_sts} ${_sts}/dsp ${_sts}/fm1-base/include ${_sts}/fm1-base/device ${_sts}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds
if(TARGET core_stranger_synth_obj)
    foreach(_f engine)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/stranger-synth/dsp/${_f}.c PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_sts}/dsp;-I${_sts};-I${_sts}/fm1-base/include;-I${_sts}/fm1-base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: STRANGER SYNTH's licence and its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the fonts'
fm1_add_rfm1(stranger_synth AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "Credits ({name}, CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "Terminus font licence=fm1-base/assets/fonts/Terminus-LICENSE.txt")
