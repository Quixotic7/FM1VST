# SPDX-License-Identifier: GPL-3.0-only
# ChordCompanion 0.5.3 (https://github.com/Radio32/ChordCompanion, tag v0.5.3 = 1d8f22e; Radio 32's chord companion,
# formerly Conducting FM-1: a playlist of chords that drones, an arpeggio, a bass, a melody and drums follow; the app
# MIT, the audio engine from FRASIL by Styves Goupil MPL-2.0, the chord engine after Conducting-Performer MIT; its own
# submodules base = fm1-base @ c191340, base/bsp = felucca-bsp @ 34a15b9): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from STARFISH's glue (core_starfish.c: fm1-base 94bfb85,
# the nearest older generation; backup.c, APP_TOUCH). The engine (fm1.toml "o2": engine/dsp/frasil.c, glint.c, bass.c,
# nuage.c, drums.c, with o2_cflags -DFRS_LEAD=0) is its own units, compiled with PLAT_HOST as build.py's host and
# browser builds compile them. The generate step is fm1-base's build.py generate() with the globals its main() sets
# from the app's directory (APP, CONF from app/fm1.toml, GEN = app/build/gen): the fonts (Barlow), the screen reader's
# words and fm1.toml's gen lines (the logo and the screensaver's from app/assets/conducting-performer.png, the
# progression / bass / melody library from app/assets/LIBRARY.json, the drum patterns from app/assets/DRUMS.LIB); one
# Python expression, run in app/ (GEN_ROOT). patches/fm1-base-emu.patch is for fm1-base's browser emulator page only
# (web/emu/index.html): not used here.
# Version: the release's chordcompanion.fwsc is a build without --release (no version in its name; the Firmware Hub
# reads the package identity FM-1_5200): APP_VERSION fm1b_config.h's "DEV", FELUCCA_ID fm1.toml's id_prefix FM-1_52 +
# "00". The same identity as STARFISH's (fm1.toml calls its id_prefix "provisional"). The .rfm1's version is the tag's.
set(_cc ${CMAKE_SOURCE_DIR}/cores/ChordCompanion)
set(_cc_ver 0.5.3)
set(_cc_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_cc_o2 ../engine/dsp/frasil.c ../engine/dsp/glint.c ../engine/dsp/bass.c ../engine/dsp/nuage.c ../engine/dsp/drums.c)
set(_cc_o2_rel "")
foreach(_f IN LISTS _cc_o2)
    list(APPEND _cc_o2_rel ../../cores/ChordCompanion/app/${_f})
endforeach()
fm1_add_core(chordcompanion ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cc} UNIT core_chordcompanion.c DESC core_chordcompanion_desc.c
             EXTRA_SOURCES ${_cc_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "ChordCompanion by Radio 32 (Kolbjørn Lyslo), MIT. The audio engine and the factory sound presets from FRASIL by Styves Goupil, MPL-2.0. The chord engine after Conducting-Performer by Simon Kallweit, MIT. The logo (C) 2026 Radio32. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h cn_logo.h cn_saver.h progs_lib.h pattern_lib.h drum_lib.h
             GEN_ROOT app GEN_PYTHON "${_cc_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_cc_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="DEV" FELUCCA_ID="FM-1_5200"
             INCLUDES ${_cc}/app ${_cc}/engine/dsp ${_cc}/conductor ${_cc}/base/include ${_cc}/base/device ${_cc}/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects with fm1.toml o2_cflags,
# PLAT_HOST as its host and browser builds, the includes
if(TARGET core_chordcompanion_obj)
    foreach(_f IN LISTS _cc_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/ChordCompanion/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-DFRS_LEAD=0;-I${_cc}/app;-I${_cc}/engine/dsp;-I${_cc}/conductor;-I${_cc}/base/include;-I${_cc}/base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the engine's MPL-2.0 (LICENSE), the
# app's and the chord engine's MIT with the file map (LICENSING.md), fm1-base's and felucca-bsp's MPL-2.0 with their
# notes, the Barlow OFL
# It powers on stopped, on HOME's progression page: RUN_ARGS presses PLAY (the drones, arpeggio, bass and drums start)
fm1_add_rfm1(chordcompanion AUTHORS "Radio 32"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing, MIT (LICENSING.md)=LICENSING.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --press PLAY@2000)
