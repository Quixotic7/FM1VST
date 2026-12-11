# SPDX-License-Identifier: GPL-3.0-only
# MONSUN 0.2.4 (https://github.com/swtdr34mz-afk/MONSUN, tag v0.2.4 = dc5eb71; swtdr34mz's monophonic synth with three
# modulators, three effect blocks, a step sequencer and a groove: MPL-2.0, all its sounds synthesized, on fm1-base and
# felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ 2bb8e74, fm1-base/bsp = felucca-bsp @ 2bd9dbe): the
# fm1-base glue (core-glue/fm1base/README.md, swtdr_unit.h) over the unmodified submodule; the app is the repository's
# root. The generate step is fm1-base's build.py generate() with the globals its main() sets (APP, CONF from fm1.toml,
# GEN = build/gen), run in the root with X0X_FONTSET=terminus, as the release workflow (.github/workflows/build.yml)
# sets it: the Terminus pixel fonts, not fm1-base's default Barlow. The sound core is fm1.toml's o2 unit. Not gated.
set(_mns ${CMAKE_SOURCE_DIR}/cores/monsun)
set(_mns_ver 0.2.4)
# build.py --release 0.2.4 (the workflow: the tag without its v): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_591) + the major, minor and patch as two digits each: FM-1_591000204
string(TOUPPER "${_mns_ver}" _mns_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_mns_ver}")
set(_mns_id "FM-1_591")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _mns_id "0")
    endif()
    string(APPEND _mns_id "${_d}")
endforeach()
set(_mns_gen "(lambda b: (__import__('os').environ.__setitem__('X0X_FONTSET', 'terminus'), setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, 'fm1-base/tools') or __import__('build'))")
fm1_add_core(monsun ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mns} UNIT core_monsun.c DESC core_monsun_desc.c
             EXTRA_SOURCES ../../cores/monsun/dsp/monsun_core.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "MONSUN by swtdr34mz, MPL-2.0. Its concept follows the Dreadbox Typhon (no code, sound or artwork of it), its ladder filter Antti Huovilainen's published model. Unofficial. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. Fonts: Terminus (Dimitar Zhekov), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_PYTHON "${_mns_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_mns_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_mns_app_ver}" FELUCCA_ID="${_mns_id}"
             INCLUDES ${_mns} ${_mns}/dsp ${_mns}/fm1-base/include ${_mns}/fm1-base/device ${_mns}/fm1-base/lib)
# the o2 unit's own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds
if(TARGET core_monsun_obj)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/monsun/dsp/monsun_core.c PROPERTIES
        COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_mns}/dsp;-I${_mns};-I${_mns}/fm1-base/include;-I${_mns}/fm1-base/lib")
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: MONSUN's MPL-2.0 and its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, Terminus's licence
fm1_add_rfm1(monsun AUTHORS "swtdr34mz"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "Credits ({name}, CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "Terminus font licence=fm1-base/assets/fonts/Terminus-LICENSE.txt")
