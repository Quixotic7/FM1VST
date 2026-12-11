# SPDX-License-Identifier: GPL-3.0-only
# Adrift 0.4.0 (https://github.com/romainguy/adrift, tag v0.4.0 = 72d5ed0; MPL-2.0): Romain Guy's 16-voice, 6-part
# bucket-brigade resonator synthesizer on hugelton/felucca-bsp. Not a Felucca and no web/emu/felucca_web.c (its browser
# build is its own platform_web.c, so not fw_core.h either): its app (src/app.c and its synth, DSP, UI and screen-reader
# units, compiled as they are: EXTRA_SOURCES) driven by core_adrift.c as the FM-1 build's src/platform/platform_fm1.c
# drives it, with the bsp's update entry (external/felucca-bsp/chip/ota.c) for the updater's handshake. Modelled on
# core_demake (an app behind its own API, driven as its device unit does). The family's descriptor (fw_desc.h).
# Built as build.sh release builds the app: src on the path, the committed tables (src/dsp/dsp_tables.c and
# src/platform/uac_fir.h: NO_GEN). The identity FM-1_462000400 is platform_fm1.c's (and build.sh's --product); the
# version the release tag's (the release workflow: build.sh release "${GITHUB_REF_NAME#v}"). The submodules: felucca-bsp
# (ota.c) and fm1-emu (the author's chip emulator, not compiled here) are both checked out (SUBMODULES_RECURSIVE).
set(_adrift ${CMAKE_SOURCE_DIR}/cores/adrift)
set(_adrift_ver 0.4.0)
fm1_add_core(adrift ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_adrift} UNIT core_adrift.c
             DESC core_adrift_desc.c FAMILY felucca_web LICENSE MPL-2.0
             EXTRA_SOURCES ../../cores/adrift/src/app.c
                           ../../cores/adrift/src/dsp/dsp_tables.c ../../cores/adrift/src/dsp/exciter.c
                           ../../cores/adrift/src/dsp/envelope.c ../../cores/adrift/src/dsp/filters.c
                           ../../cores/adrift/src/dsp/bbd.c ../../cores/adrift/src/dsp/fx.c
                           ../../cores/adrift/src/synth/synth.c ../../cores/adrift/src/synth/presets.c
                           ../../cores/adrift/src/synth/preset_store.c ../../cores/adrift/src/synth/voice.c
                           ../../cores/adrift/src/synth/arp.c ../../cores/adrift/src/synth/midi.c
                           ../../cores/adrift/src/speech/klatt.c ../../cores/adrift/src/speech/tts.c
                           ../../cores/adrift/src/speech/screen_reader.c
                           ../../cores/adrift/src/ui/ui.c ../../cores/adrift/src/ui/ui_draw.c
                           ../../cores/adrift/src/ui/ui_params.c ../../cores/adrift/src/ui/ui_panes.c
                           ../../cores/adrift/src/ui/ui_boot.c
             CREDITS "Adrift by Romain Guy, MPL-2.0. Its update entry (ota.c): felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. The presets and the speech (a Klatt formant synthesizer and its tables) are the author's own code and data. M-VAVE and FM-1 are names of their owners."
             NO_GEN
             SUBMODULES_RECURSIVE
             VERSION ${_adrift_ver}
             INCLUDES ${_adrift}/src)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: Adrift's MPL-2.0, felucca-bsp's
# MPL-2.0 and its notes (ota.c). Not the bsp's Apache-2.0 (the JieLi SDK's files: device packages only).
# RUN_ARGS: none (the keys play the first preset from power-on, the boot screen giving way to the first key).
fm1_add_rfm1(adrift
             AUTHORS "Romain Guy"
             LICENSE_FILES "MPL-2.0 ({name})=LICENSE"
                           "MPL-2.0 (felucca-bsp in {name})=external/felucca-bsp/LICENSE"
                           "felucca-bsp LICENSING.md ({name})=external/felucca-bsp/LICENSING.md"
                           "felucca-bsp NOTICE ({name})=external/felucca-bsp/NOTICE")
