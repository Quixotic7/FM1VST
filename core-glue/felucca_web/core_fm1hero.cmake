# SPDX-License-Identifier: GPL-3.0-only
# FM1-Hero 0.1.4 (https://github.com/mlwilki/FM1-Hero, tag v0.1.4 = 523e653): mlwilki's falling-note MIDI piano trainer
# and rhythm game on a 6-voice 2-op FM synth, on foma (konsumer/foma, Felucca's platform). Not Felucca's
# web/emu/felucca_web.c (FM1-Hero has none, so not fw_core.h either): foma's own browser emulator, platform/web.c (fm1.h's
# API over a simulated FM-1), unmodified, driven by core_fm1hero.c as web/worklet.js drives it (cmake/FM1Cores.cmake
# fm1_add_core), modelled on core_fm1gta (the same author and foma tree: platform/ and tools/build.py are the same byte
# for byte) and core_spellbox. The family's descriptor (fw_desc.h).
# Built as tools/build.py builds the firmware (the release: ./fm1 build): src/main.c its own unit (EXTRA_SOURCES; it
# includes src/songs.h), platform, platform/hal, platform/src and platform/gen on the path (compile_flags.txt), APP_NAME /
# APP_VER and the package identity FELUCCA_ID from firmware.json (name FM1-HERO, version 0.1.4, "identity" FM-1_28 + the
# minor version's last digit: FM-1_281, the Hub's), its options as firmware.json sets them (usb_audio, trs_midi,
# midi_clock all true: build.py's FOMA_* defines), FOMA_BLUETOOTH 0 and FOMA_MVAVE 0 (the "felucca" platform:
# firmware.json names none, and bluetooth is off by default there). platform/gen/felucca_font.h is committed (NO_GEN).
# The tag v0.2 points at v0.1's commit (e690122): v0.1.4 is the newest release (GitHub's Latest).
# GATED: src/songs.h compiles in three of its 16 built-in songs from game music under copyright: MEGALOVANIA (Toby Fox,
# Undertale) and two Five Nights at Freddy's songs (songs.h BUILTIN_SONGS). Hosted on RemoteFM1FW only, the owner's call
# of 2026-12-07: a gated core builds only with -DFM1_PUBLIC_BUILD=OFF.
set(_hero ${CMAKE_SOURCE_DIR}/cores/FM1-Hero)
set(_hero_ver 0.1.4)
fm1_add_core(fm1hero ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_hero} UNIT core_fm1hero.c
             DESC core_fm1hero_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in transcriptions of Toby Fox's Megalovania (Undertale) and two Five Nights at Freddy's songs among its built-in songs (src/songs.h)"
             EXTRA_SOURCES ../../cores/FM1-Hero/src/main.c
             CREDITS "FM1-Hero by mlwilki, GPL-3.0-only, on foma by konsumer (the platform, the emulator, the API), which carries Felucca by Leo Kuroshita (Hügelton Instruments) with the changes of SLOOP (isod89), Dinghy (zvenson) and X0X (Charles Vestal). The built-in songs include Megalovania (Toby Fox, Undertale) and two Five Nights at Freddy's songs. The screen's type: Terminus (ter-u16n, SIL OFL 1.1)."
             NO_GEN
             VERSION ${_hero_ver}
             INCLUDES ${_hero}/src ${_hero}/platform ${_hero}/platform/hal ${_hero}/platform/src ${_hero}/platform/gen
             DEFINES APP_NAME="FM1-HERO" APP_VER="0.1.4" FELUCCA_ID="FM-1_281"
                     FOMA_USB_AUDIO=1 FOMA_TRS_MIDI=1 FOMA_MIDI_CLOCK=1 FOMA_BLUETOOTH=0 FOMA_MVAVE=0)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in, the GPL
# (FM1-Hero, foma, Felucca's platform parts), LICENSING.md (who wrote what), the Terminus font's OFL
# (platform/gen/felucca_font.h, the screen's type). Not platform/mvave (M-VAVE's SDK, the "mvave" platform), nor
# platform/ble (bluetooth is off), nor the JieLi boot resources' Apache-2.0 (LICENSES/: device packages only).
fm1_add_rfm1(fm1hero
             AUTHORS "mlwilki"
             HOSTED_DESPITE_GATE "the Megalovania and Five Nights at Freddy's song transcriptions: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=platform/gen/Terminus-LICENSE.txt")
