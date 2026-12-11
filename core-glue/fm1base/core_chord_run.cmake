# SPDX-License-Identifier: GPL-3.0-only
# CHORD RUN 2.7.0 (https://github.com/swtdr34mz-afk/CHORD_RUN, tag v2.7.0 = e0d0a0d; swtdr34mz's one-finger chord player
# with a melody voice, drums, a looper and a runner, based on Blop / OSR-1 by Obsimo: GPL-3.0-only, on fm1-base and
# felucca-bsp, MPL-2.0, its own submodules fm1-base = fm1-base @ 7932dff, fm1-base/bsp = felucca-bsp @ f869dfa): the
# fm1-base glue (core-glue/fm1base/README.md, swtdr_unit.h) over the unmodified submodule. The app is the repository's
# root. The generate step is fm1-base's build.py generate() with the globals its main() sets (APP, CONF from fm1.toml,
# GEN = build/gen), run in the root without X0X_FONTSET, as the release workflow does (fm1-base's Barlow Semi
# Condensed). The sound engine is fm1.toml's o2 units. Not gated. The grand piano (fm1.toml resources = res/piano.bin,
# built in: fm1_res_data.h) is nine notes of Alexander Holm's Salamander Grand Piano V3, CC-BY 3.0, changed by
# tools/make_piano.py (CREDITS.md). 13 sounds are settings after DRIFT's factory presets (Fabian Freitag,
# GPL-3.0-only, on Felucca-Engines, Leo Kuroshita, MIT: chord_run_mit.txt).
set(_crn ${CMAKE_SOURCE_DIR}/cores/chord-run)
set(_crn_ver 2.7.0)
# build.py --release 2.7.0 (the workflow: the tag without its v): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_571) + the major, minor and patch as two digits each: FM-1_571020700
string(TOUPPER "${_crn_ver}" _crn_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_crn_ver}")
set(_crn_id "FM-1_571")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _crn_id "0")
    endif()
    string(APPEND _crn_id "${_d}")
endforeach()
set(_crn_gen "(lambda b: (__import__('os').environ.pop('X0X_FONTSET', None), setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, 'fm1-base/tools') or __import__('build'))")
fm1_add_core(chord_run ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_crn} UNIT core_chord_run.c DESC core_chord_run_desc.c
             EXTRA_SOURCES ../../cores/chord-run/dsp/engine.c
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "CHORD RUN by swtdr34mz, GPL-3.0-only, based on Blop / OSR-1 by Obsimo (OSR Records), GPL-3.0-only. Grand piano: Salamander Grand Piano V3 by Alexander Holm, CC-BY 3.0 (https://creativecommons.org/licenses/by/3.0/), https://archive.org/details/SalamanderGrandPianoV3, as remapped in https://github.com/sfzinstruments/SalamanderGrandPiano, changed: nine notes, mono, 22,050 Hz, levelled, shortened with a crossfaded loop, 4-bit ADPCM. 13 sounds after factory presets of DRIFT 0.9.6 (Fabian Freitag, GPL-3.0-only) and Felucca-Engines (Leo Kuroshita, Hügelton Instruments, MIT). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h fm1_res.h fm1_res_data.h GEN_PYTHON "${_crn_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_crn_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_crn_app_ver}" FELUCCA_ID="${_crn_id}"
             INCLUDES ${_crn} ${_crn}/dsp ${_crn}/fm1-base/include ${_crn}/fm1-base/device ${_crn}/fm1-base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds
if(TARGET core_chord_run_obj)
    foreach(_f engine)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/chord-run/dsp/${_f}.c PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_crn}/dsp;-I${_crn};-I${_crn}/fm1-base/include;-I${_crn}/fm1-base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: CHORD RUN's licence and its credits,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the fonts', Felucca-Engines' MIT
fm1_add_rfm1(chord_run AUTHORS "swtdr34mz (based on Blop by Obsimo)"
             LICENSE_FILES "GPL-3.0 ({name}, LICENSE)=LICENSE"
                           "Credits ({name}, CREDITS.md)=CREDITS.md"
                           "MIT (Felucca-Engines, its presets in {name})=${CMAKE_CURRENT_LIST_DIR}/chord_run_mit.txt"
                           "MPL-2.0 (fm1-base, fm1-base/LICENSE)=fm1-base/LICENSE"
                           "fm1-base licensing (fm1-base/LICENSING.md)=fm1-base/LICENSING.md"
                           "fm1-base credits (fm1-base/CREDITS.md)=fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, fm1-base/bsp/LICENSE)=fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (fm1-base/bsp/LICENSING.md)=fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (fm1-base/bsp/NOTICE)=fm1-base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=fm1-base/assets/fonts/Barlow-OFL.txt")
