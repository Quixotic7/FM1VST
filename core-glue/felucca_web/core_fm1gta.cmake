# SPDX-License-Identifier: GPL-3.0-only
# FM1_GTA 0.7.0 (https://github.com/mlwilki/FM1_GTA, tag v0.7.0 = 9995fb7): mlwilki's "Out on Parole - M-VAVE FM-1
# Edition", a top-down open-world crime game, on foma (konsumer/foma, Felucca's platform). Not Felucca's
# web/emu/felucca_web.c (FM1_GTA has none, so not fw_core.h either): foma's own browser emulator, platform/web.c (fm1.h's
# API over a simulated FM-1), unmodified, driven by core_fm1gta.c as web/worklet.js drives it (cmake/FM1Cores.cmake
# fm1_add_core), modelled on core_spellbox. The family's descriptor (fw_desc.h).
# Built as tools/build.py builds the firmware: every src/*.c its own unit (EXTRA_SOURCES), platform, platform/hal,
# platform/src and platform/gen on the path (compile_flags.txt), APP_NAME / APP_VER and the package identity FELUCCA_ID
# from firmware.json (name FM1_GTA, version 0.7, "identity" FM-1_18 + the minor version's last digit: FM-1_187), its
# options as firmware.json sets them (usb_audio, trs_midi, midi_clock all false: build.py's FOMA_* defines),
# FOMA_BLUETOOTH 0 and FOMA_MVAVE 0 (the "felucca" platform: firmware.json names none). platform/gen/felucca_font.h is
# committed (NO_GEN). The version: the release tag v0.7.0 (firmware.json says "0.7", the firmware's own APP_VER).
# GATED: the game is "a pure integer fixed-point port of mlwilki/outonparole" (src/oop.h:2), a fork of
# shaydex-codes/outonparole, which has no licence (no LICENSE file, GitHub's licence null); its missions, characters,
# places and vehicle / weapon sets are "exact from outonparole" (oop.h). Hosted on RemoteFM1FW only, the owner's call of
# 2026-12-07: a gated core builds only with -DFM1_PUBLIC_BUILD=OFF.
set(_gta ${CMAKE_SOURCE_DIR}/cores/FM1_GTA)
set(_gta_ver 0.7.0)
fm1_add_core(fm1gta ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gta} UNIT core_fm1gta.c
             DESC core_fm1gta_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "is a port of shaydex-codes/outonparole (src/oop.h), whose game, missions and characters carry no licence from their author"
             EXTRA_SOURCES ../../cores/FM1_GTA/src/main.c ../../cores/FM1_GTA/src/audio.c
                           ../../cores/FM1_GTA/src/car.c ../../cores/FM1_GTA/src/combat.c
                           ../../cores/FM1_GTA/src/cops.c ../../cores/FM1_GTA/src/jobs.c
                           ../../cores/FM1_GTA/src/missions.c ../../cores/FM1_GTA/src/ped.c
                           ../../cores/FM1_GTA/src/render.c ../../cores/FM1_GTA/src/world.c
             CREDITS "FM1_GTA (Out on Parole, M-VAVE FM-1 Edition) by mlwilki, GPL-3.0-only, ported from mlwilki/outonparole, on foma by konsumer (the platform, the emulator, the API), which carries Felucca by Leo Kuroshita (Hügelton Instruments) with the changes of SLOOP (isod89), Dinghy (zvenson) and X0X (Charles Vestal). Its city, characters, missions and radio music are its own, drawn and synthesised in code. The screen's type: Terminus (ter-u16n, SIL OFL 1.1). Grand Theft Auto is a trademark of Take-Two Interactive, and FM1_GTA is not made or endorsed by Take-Two, Rockstar Games or M-VAVE."
             NO_GEN
             VERSION ${_gta_ver}
             INCLUDES ${_gta}/src ${_gta}/platform ${_gta}/platform/hal ${_gta}/platform/src ${_gta}/platform/gen
             DEFINES APP_NAME="FM1_GTA" APP_VER="0.7" FELUCCA_ID="FM-1_187"
                     FOMA_USB_AUDIO=0 FOMA_TRS_MIDI=0 FOMA_MIDI_CLOCK=0 FOMA_BLUETOOTH=0 FOMA_MVAVE=0)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in, the GPL
# (FM1_GTA, foma, Felucca's platform parts), LICENSING.md (who wrote what), the Terminus font's OFL
# (platform/gen/felucca_font.h, the screen's type). Not platform/mvave (M-VAVE's SDK, the "mvave" platform), nor
# platform/ble (bluetooth is off), nor the JieLi boot resources' Apache-2.0 (LICENSES/: device packages only).
# RUN_ARGS: the keys do not play notes (they steer); PLAY fires, the engine and the radio sound from power-on.
fm1_add_rfm1(fm1gta
             AUTHORS "mlwilki"
             HOSTED_DESPITE_GATE "the Out on Parole game ported from shaydex-codes/outonparole, which has no licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=platform/gen/Terminus-LICENSE.txt")
