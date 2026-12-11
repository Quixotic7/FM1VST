# SPDX-License-Identifier: GPL-3.0-only
# M-WORM 1.5.11 (https://github.com/RAWJUNGLE/M-WORM, tag 1.5.11 = 42b413c; RAWJUNGLE's six-track groovebox: VA, wavetable,
# FM and two drum engines, filters, four LFOs, a 128-step sequencer with 8 banks of 16 patterns, live mode and effects;
# GPL-3.0-only, on fm1-base and felucca-bsp, MPL-2.0, vendored in the repository under src/fm1-base/ and
# src/fm1-base/vendor/bsp, no submodules): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified
# submodule, from HADAL-1's glue (core_hadal1.cmake / .c: the nearest fm1-base, device/ the same but for the radio,
# mirror, main loop and USB files; the second core simulated, fm1.toml cpu2 = true). The app (src/fm1-base/mworm) is
# app.c in the core unit (since 1.5.11 it includes worm_store.c, worm_midi.c and worm_lfx.c itself, the device's -Oz
# unity part); the WORM core is fm1.toml's "o2" units (div64.c, worm/worm_*.c, in fm1.toml's order), compiled
# apart with -DPLAT_HOST as build.py's host and browser builds compile them (fm1.toml's o2_cflags -Imworm -Imworm/worm;
# its device-only -isystem and -cl-single-precision-constant left out).
# Built as the release is built (BUILD_EN.md: tools/build.py mworm, no --release): APP_VERSION fm1-base's default "DEV",
# the identity fm1.toml id_prefix FM-1_2393 + "00". Its compiled wavetables (worm/worm_wt_data.c, worm_wt_main.c) are
# committed upstream, generated from vendor/wavetables/*.WAV (tools/gen_wt_data.py, gen_wt_main.py): not regenerated.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from mworm/fm1.toml, GEN = mworm/build/gen): the fonts (fontset pressstart2p) and the screen reader's words; one
# Python expression, run in src/fm1-base/mworm (GEN_ROOT).
set(_mw ${CMAKE_SOURCE_DIR}/cores/M-WORM)
set(_mw_ver 1.5.11)
set(_mw_b ${_mw}/src/fm1-base)
# build.py mworm (the release's m-worm.fwsc): a dev build, APP_VERSION "DEV", the identity FM-1_2393 + 00
set(_mw_id FM-1_239300)
set(_mw_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_mw_o2 div64.c worm/worm_params.c worm/worm_synth.c worm/worm_drum.c worm/worm_seq.c worm/worm_live.c
           worm/worm_ui.c worm/worm_wt.c worm/worm_wt_data.c worm/worm_wt_main.c)
set(_mw_o2_rel "")
foreach(_f IN LISTS _mw_o2)
    list(APPEND _mw_o2_rel ../../cores/M-WORM/src/fm1-base/mworm/${_f})
endforeach()
if(NOT EXISTS ${_mw_b}/mworm/app.c OR NOT EXISTS ${_mw_b}/device/unity.c)
    message(FATAL_ERROR "mworm: no src/fm1-base/mworm/app.c or device/unity.c in ${_mw} (a new pin: check the glue)")
endif()
fm1_add_core(mworm ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mw} UNIT core_mworm.c DESC core_mworm_desc.c
             EXTRA_SOURCES ${_mw_o2_rel}
             FAMILY fm1base LICENSE GPL-3.0-only
             GATED "compiles in wavetables from undocumented source WAVs named after commercial instruments (PPG, PROPHET, VIRUS, ROLAND, SQ8, vendor/wavetables, worm_wt_data.c / worm_wt_main.c), no licence or source named (THIRD_PARTY.md: check the rights)"
             CREDITS "M-WORM by RAWJUNGLE (GPL-3.0-only). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Fonts: Press Start 2P (CodeMan38) and JetBrains Mono (JetBrains), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h GEN_ROOT src/fm1-base/mworm GEN_PYTHON "${_mw_gen}" PYTHON_NEEDS raqm
             VERSION ${_mw_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="DEV" FELUCCA_ID="${_mw_id}"
             INCLUDES ${_mw_b}/mworm ${_mw_b}/mworm/worm ${_mw_b}/include ${_mw_b}/device ${_mw_b}/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, fm1.toml's o2_cflags
# (-Imworm -Imworm/worm: mworm/math.h is the real <math.h> under PLAT_HOST), each file's own directory, PLAT_HOST.
# -Wno-incompatible-pointer-types: 1.5.11's worm_ui.c:488 reads worm_wave_cycle's int16_t table through a const float *
# and hands it back to tab_at (const int16_t *): the author's gcc only warns (the pointer is the table's own, the code
# is right), clang makes it an error
if(TARGET core_mworm_obj)
    foreach(_f IN LISTS _mw_o2)
        get_filename_component(_d ${_mw_b}/mworm/${_f} DIRECTORY)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/M-WORM/src/fm1-base/mworm/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-Wno-incompatible-pointer-types;-ffp-contract=off;-DPLAT_HOST;-I${_mw_b}/mworm;-I${_mw_b}/mworm/worm;-I${_d}")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: M-WORM's LICENSE (GPL-3.0-only) and
# THIRD_PARTY.md, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the OFL (the repository ships Barlow's copy;
# Press Start 2P and JetBrains Mono are OFL 1.1 by THIRD_PARTY.md, their own texts not in the repository)
fm1_add_rfm1(mworm AUTHORS "RAWJUNGLE"
             HOSTED_DESPITE_GATE "wavetables of unknown origin compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-05"
             LICENSE_FILES "GPL-3.0-only (M-WORM, LICENSE)=LICENSE"
                           "M-WORM third-party notes (THIRD_PARTY.md)=THIRD_PARTY.md"
                           "MPL-2.0 (fm1-base, src/fm1-base/LICENSE)=src/fm1-base/LICENSE"
                           "fm1-base licensing (src/fm1-base/LICENSING.md)=src/fm1-base/LICENSING.md"
                           "fm1-base credits (src/fm1-base/CREDITS.md)=src/fm1-base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, vendor/bsp/LICENSE)=src/fm1-base/vendor/bsp/LICENSE"
                           "felucca-bsp licensing (vendor/bsp/LICENSING.md)=src/fm1-base/vendor/bsp/LICENSING.md"
                           "felucca-bsp notice (vendor/bsp/NOTICE)=src/fm1-base/vendor/bsp/NOTICE"
                           "SIL OFL 1.1 (vendor/fonts/Barlow-OFL.txt)=src/fm1-base/vendor/fonts/Barlow-OFL.txt")
