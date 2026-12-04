# SPDX-License-Identifier: GPL-3.0-only
# GRAIN PIANO 1.5 (https://github.com/swtdr34mz-afk/GRAIN_PIANO, tag v1.5 = 4da3866; swtdr34mz's sampled grand piano
# broken into grains: GPL-3.0-only, on fm1-base and felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @
# 7932dff, fm1-base/bsp = felucca-bsp @ f869dfa): the fm1-base glue (core-glue/fm1base/README.md, swtdr_unit.h) over
# the unmodified submodule. The app is the repository's root. The generate step is fm1-base's build.py generate() with
# the globals its main() sets (APP, CONF from fm1.toml, GEN = build/gen), run in the root without X0X_FONTSET, as the
# release workflow does (fm1-base's Barlow Semi Condensed). The sound engine is fm1.toml's o2 units. Not gated. The
# piano (res/piano.bin, fm1.toml gen: tools/gen_piano_h.py writes it into piano_data.h) is nine notes of Alexander
# Holm's Salamander Grand Piano V3, CC-BY 3.0, changed by tools/make_piano.py (CREDITS.md). The splash's title
# (tools/gen_title.py, title_data.h) is drawn in Press Start 2P, SIL OFL 1.1 (assets/fonts/).
set(_grp ${CMAKE_SOURCE_DIR}/cores/grain-piano)
set(_grp_ver 1.5)
# build.py --release 1.5 (the workflow: the tag without its v): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_572) + the major, minor and patch as two digits each: FM-1_572010500
string(TOUPPER "${_grp_ver}" _grp_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_grp_ver}")
set(_grp_id "FM-1_572")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _grp_id "0")
    endif()
    string(APPEND _grp_id "${_d}")
endforeach()
set(_grp_gen "(lambda b: (__import__('os').environ.pop('X0X_FONTSET', None), setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, 'fm1-base/tools') or __import__('build'))")
fm1_add_core(grain_piano ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_grp} UNIT core_grain_piano.c DESC core_grain_piano_desc.c
             EXTRA_SOURCES ../../cores/grain-piano/dsp/grain.c
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "GRAIN PIANO by swtdr34mz, GPL-3.0-only. Piano: Salamander Grand Piano V3 by Alexander Holm, CC-BY 3.0 (https://creativecommons.org/licenses/by/3.0/), https://archive.org/details/SalamanderGrandPianoV3, as remapped in https://github.com/sfzinstruments/SalamanderGrandPiano, changed: nine notes, mono, 22,050 Hz, levelled, shortened with a crossfaded loop, 4-bit ADPCM. The idea and the page layout after Tonitor by Nuno Zimas (no code copied), the sampler's ADPCM reader from CHORD RUN by swtdr34mz (after Blop / OSR-1 by Obsimo, GPL-3.0-only). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. Fonts: Press Start 2P (The Press Start 2P Project Authors, CodeMan38) and Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h piano_data.h title_data.h GEN_PYTHON "${_grp_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_grp_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_grp_app_ver}" FELUCCA_ID="${_grp_id}"
             INCLUDES ${_grp} ${_grp}/dsp ${_grp}/fm1-base/include ${_grp}/fm1-base/device ${_grp}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds
if(TARGET core_grain_piano_obj)
    foreach(_f grain)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/grain-piano/dsp/${_f}.c PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_grp}/dsp;-I${_grp};-I${_grp}/fm1-base/include;-I${_grp}/fm1-base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: GRAIN PIANO's licence and its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the fonts'
fm1_add_rfm1(grain_piano AUTHORS "swtdr34mz"
             LICENSE_FILES "GPL-3.0 ({name}, LICENSE)=LICENSE"
                           "Credits ({name}, CREDITS.md)=CREDITS.md"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=fm1-base/assets/fonts/Barlow-OFL.txt"
                           "SIL OFL 1.1 (Press Start 2P)=assets/fonts/PressStart2P-OFL.txt")
