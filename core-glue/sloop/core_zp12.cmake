# SPDX-License-Identifier: GPL-3.0-only
# zp12 3.0 (https://github.com/zvenson/zp12, tag v3.0 = 70972d2, 2026-11-27; the Hub's zp12, package zp12-3.0.fwsc), by
# zvenson: a 12-bit sampling drum machine after the 80s samplers. Its own firmware (firmware/src/zp12.c and sp_*.c) on
# SLOOP / sloopDX's platform (usb.c, ota.c, the boot guard), not a SLOOP fork (no felucca.c): core_zp12.c runs it as
# its browser simulator does (sim/sim.c: the unchanged sources on sim/hal's fake FM-1, the main loop as a coroutine),
# with the flash on common/nor.c (zp12_hal/, first on the include path). The release build (tools/build.py --release
# 3.0): the identity FM-1_970, the version string "3.0". Its generate step writes zp12_kit.h, the factory kit; the
# firmware is built without KIT_NO_DATA (as the simulator): the waves are compiled in so a blank NOR gets the kit at
# ZK_LO, where the package's loader writes it. The ST7789 font is committed (firmware/gen/felucca_font.h, Terminus).
# The .noinit section attribute (bootguard) Mach-O rejects becomes an alignment; -fno-stack-protector as its own host
# build (sp_ui.c ui_splash writes past its char b[24], tests/sim_test.mjs).
set(_zp12 ${CMAKE_SOURCE_DIR}/cores/zp12)
set(_zp12_ver 3.0)
fm1_add_core(zp12 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_zp12} UNIT core_zp12.c
             DESC core_zp12_desc.c FAMILY sloop LICENSE GPL-3.0-only
             CREDITS "zp12 by zvenson (github.com/zvenson/zp12), on the platform of SLOOP (isod89) and sloopDX, based on Felucca by Leo Kuroshita (Hugelton Instruments). Inspired by the 12-bit samplers of the 80s: their names are trademarks of their owners, no affiliation. Samples: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi (CC0). E-piano: Wurlitzer EP200 samples by Greg Sullivan (CC BY 3.0). Screen font: Terminus, SIL OFL 1.1."
             GEN zp12_kit.h
             PYTHON_NEEDS numpy
             INCLUDES ${CMAKE_CURRENT_LIST_DIR}/zp12_hal ${_zp12}/sim/hal ${_zp12}/firmware/gen
             DEFINES FELUCCA_ID="FM-1_970" ZP12_VER="3.0"
             FLAGS "-Dsection(x)=aligned(4)" "-fno-stack-protector"
             VERSION ${_zp12_ver})
# the .rfm1 (cmake/FM1Rfm1.cmake; docs/RFM1.md): the main loop on the coroutine (Asyncify). The licence texts: its GPL,
# its LICENSING.md, the CC0 samples' provenance, the hip-hop pack's credits (the E-piano chords of bank D: Greg
# Sullivan's Wurlitzer, CC BY 3.0) and the Terminus font's OFL.
fm1_add_rfm1(zp12 AUTHORS "zvenson" MEMORY_MIB 16
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "CC0-1.0 / CC BY 3.0 (the hip-hop pack in {name}: the E-piano by Greg Sullivan)=assets/samples-cc0/HIPHOP/CREDITS.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
