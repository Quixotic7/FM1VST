# SPDX-License-Identifier: GPL-3.0-only
# SIX MACHINES 0.1.7 (https://github.com/swtdr34mz-afk/SIX_MACHINES, tag v0.1.7 = b612c84; swtdr34mz's performance
# drum machine, six synthesized machines with a step sequencer and sixteen performance pads: MPL-2.0, no samples, on
# fm1-base and felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ b0c384b, fm1-base/bsp = felucca-bsp @
# 7b77bfb): the fm1-base glue (core-glue/fm1base/README.md, swtdr_unit.h) over the unmodified submodule. The app is
# the repository's root. The generate step is fm1-base's build.py generate() with the globals its main() sets (APP,
# CONF from fm1.toml, GEN = build/gen), run in the root with X0X_FONTSET=barlow, as the release workflow
# (.github/workflows/build.yml) sets it. The sound engine is fm1.toml's o2 units. Not gated.
set(_sxm ${CMAKE_SOURCE_DIR}/cores/six-machines)
set(_sxm_ver 0.1.7)
# build.py --release 0.1.7 (the workflow: the tag without its v): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_574) + the major, minor and patch as two digits each: FM-1_574000107
string(TOUPPER "${_sxm_ver}" _sxm_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_sxm_ver}")
set(_sxm_id "FM-1_574")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _sxm_id "0")
    endif()
    string(APPEND _sxm_id "${_d}")
endforeach()
set(_sxm_gen "(lambda b: (__import__('os').environ.__setitem__('X0X_FONTSET', 'barlow'), setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, 'fm1-base/tools') or __import__('build'))")
fm1_add_core(six_machines ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sxm} UNIT core_six_machines.c DESC core_six_machines_desc.c
             EXTRA_SOURCES ../../cores/six-machines/dsp/engine.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "SIX MACHINES by swtdr34mz, MPL-2.0. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_sxm_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_sxm_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_sxm_app_ver}" FELUCCA_ID="${_sxm_id}"
             INCLUDES ${_sxm} ${_sxm}/dsp ${_sxm}/fm1-base/include ${_sxm}/fm1-base/device ${_sxm}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds
if(TARGET core_six_machines_obj)
    foreach(_f engine)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/six-machines/dsp/${_f}.c PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_sxm}/dsp;-I${_sxm};-I${_sxm}/fm1-base/include;-I${_sxm}/fm1-base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: SIX MACHINES's licence and its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the fonts'
fm1_add_rfm1(six_machines AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "Credits ({name}, CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=fm1-base/assets/fonts/Barlow-OFL.txt")
