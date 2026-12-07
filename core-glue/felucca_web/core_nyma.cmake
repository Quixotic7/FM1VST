# SPDX-License-Identifier: GPL-3.0-only
# NYMA 2.0.1 (https://github.com/Tentacletunes/nyma, tag v2.0.1 = 275b80f): Tentacle's four-voice drone synthesizer on
# felucca-bsp. Not a Felucca and no web/emu/felucca_web.c (its web player is the chip emulator): core_nyma.c compiles the
# device's own unit, firmware/src/nyma.c, unmodified, with its hardware headers read as tentacle_hal.h
# (tentacle.cmake's -ivfsoverlay) and its main on a coroutine (tentacle_glue.h).
# Generated as tools/build.py generate() makes them: build/gen/nyma_tables.h and nyma_fonts.h (Inter Tight rasterised,
# PIL). The identity FM-1_1350 is nyma.c's own (build.py PRODUCT).
# Licences: GPL-3.0-only; felucca-bsp's files (usb.c, ota.c, libc.c, fm1_led_anim.h) MPL-2.0 (firmware/bsp/LICENSE,
# LICENSING.md, NOTICE), combined under the GPL; the TRS MIDI parser is Felucca's (GPL-3.0-only); Inter Tight OFL 1.1.
# The DSP, presets and scenes are the author's own code, no samples (fmhub.json "sounds": "none").
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/tentacle.cmake)
set(_nyma ${CMAKE_SOURCE_DIR}/cores/nyma)
set(_nyma_ver 2.0.1)
tentacle_vfs(nyma ${_nyma})
fm1_add_core(nyma ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_nyma} UNIT core_nyma.c
             DESC core_nyma_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "NYMA by Tentacle (Tentacletunes), GPL-3.0-only, inspired by the Crows Electromusic OVUM and built on the author's ABYSS. Hardware layer, USB and updates: felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. The TRS MIDI parser, build tools and update loader: Felucca by Leo Kuroshita, GPL-3.0-only. The screen's text: Inter Tight by The Inter Project Authors, SIL OFL 1.1. OVUM, M-VAVE and FM-1 are names of their owners: NYMA is not affiliated with them."
             CREDITS_FILES firmware/bsp/NOTICE assets/fonts/OFL.txt
             GEN nyma_tables.h nyma_fonts.h
             VERSION ${_nyma_ver} DEFINES NYMA_BUILD="v${_nyma_ver}"
             INCLUDES ${_nyma}/firmware/dsp ${_nyma}/firmware/bsp/chip ${_nyma}/firmware/bsp/boards/fm1
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay${nyma_vfs}")
tentacle_deps(nyma)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md), the main loop's coroutine on Asyncify. RUN_ARGS: PLAY
# after the intro (it ends at about 4 s) starts the drone, stopped at power-on as on the device. Not bsp's Apache-2.0
# text (the JieLi SDK's files, device packages only)
fm1_add_rfm1(nyma RUN_ARGS --press PLAY@5000 --settle 6500
             AUTHORS "Tentacle (Tentacletunes)" "Leo Kuroshita (Hügelton Instruments)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "MPL-2.0 (felucca-bsp in {name})=firmware/bsp/LICENSE"
                           "felucca-bsp LICENSING.md ({name})=firmware/bsp/LICENSING.md"
                           "felucca-bsp NOTICE ({name})=firmware/bsp/NOTICE"
                           "OFL-1.1 (Inter Tight, the screen's text in {name})=assets/fonts/OFL.txt")
