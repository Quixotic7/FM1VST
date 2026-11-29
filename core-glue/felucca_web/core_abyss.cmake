# SPDX-License-Identifier: GPL-3.0-only
# ABYSS 1.0.1 (https://github.com/Tentacletunes/abyss, tag v1.0.1 = 7e8440b): Szabolcs' (Tentacletunes) experimental
# noise synthesizer on felucca-bsp, the base NYMA was built on. Not a Felucca and no web/emu: core_abyss.c compiles
# the device's own unit, firmware/src/abyss.c, unmodified, with its hardware headers read as tentacle_hal.h
# (tentacle.cmake's -ivfsoverlay) and its main on a coroutine (tentacle_glue.h).
# Generated as tools/build.py generate() makes them: build/gen/abyss_tables.h and abyss_fonts.h (Inter Tight
# rasterised, PIL). The identity FM-1_1300 is abyss.c's own (build.py PRODUCT).
# Licences: GPL-3.0-only; felucca-bsp's files (usb.c, ota.c, libc.c, fm1_led_anim.h) MPL-2.0 (firmware/bsp/LICENSE,
# LICENSING.md, NOTICE), combined under the GPL; the TRS MIDI parser is Felucca's (GPL-3.0-only); Inter Tight OFL 1.1.
# The DSP and the 14 sounds are the author's own code, no samples (fmhub.json "sounds": "none").
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/tentacle.cmake)
set(_abyss ${CMAKE_SOURCE_DIR}/cores/abyss)
set(_abyss_ver 1.0.1)
tentacle_vfs(abyss ${_abyss})
fm1_add_core(abyss ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_abyss} UNIT core_abyss.c
             DESC core_abyss_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "ABYSS by Szabolcs (Tentacletunes), GPL-3.0-only, inspired by Death By Audio's APTBS Synthesizer. Hardware layer, USB and updates: felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors, MPL-2.0. The TRS MIDI parser, build tools and update loader: Felucca by Leo Kuroshita, GPL-3.0-only. The screen's text: Inter Tight by The Inter Project Authors, SIL OFL 1.1. Death By Audio, M-VAVE and FM-1 are names of their owners: ABYSS is not affiliated with them."
             CREDITS_FILES firmware/bsp/NOTICE assets/fonts/OFL.txt
             GEN abyss_tables.h abyss_fonts.h
             VERSION ${_abyss_ver} DEFINES ABYSS_BUILD="v${_abyss_ver}"
             INCLUDES ${_abyss}/firmware/dsp ${_abyss}/firmware/bsp/chip ${_abyss}/firmware/bsp/boards/fm1
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay${abyss_vfs}")
tentacle_deps(abyss)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md), the main loop's coroutine on Asyncify. RUN_ARGS: none
# (the keys play the first sound). Not bsp's Apache-2.0 text (the JieLi SDK's files, device packages only)
fm1_add_rfm1(abyss
             AUTHORS "Szabolcs (Tentacletunes)" "Leo Kuroshita (Hügelton Instruments)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "MPL-2.0 (felucca-bsp in {name})=firmware/bsp/LICENSE"
                           "felucca-bsp LICENSING.md ({name})=firmware/bsp/LICENSING.md"
                           "felucca-bsp NOTICE ({name})=firmware/bsp/NOTICE"
                           "OFL-1.1 (Inter Tight, the screen's text in {name})=assets/fonts/OFL.txt")
