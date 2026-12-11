# SPDX-License-Identifier: GPL-3.0-only
# Guru-600 1.8.0 (https://github.com/MarcGoudy/guru-600, tag v1.8.0 = a846831): Marc Massé's Prophet-600 emulator
# firmware on Felucca 1.6.1 (the repository's firmware/ folder; Felucca-Engines vendored there, no submodule). The
# felucca_web family's core over the glue's felucca_web_guru.c (Felucca 1.6.1's browser unit with Guru-600's boot and
# loop: Guru-600 ships none). Built as the release: felucca.c's default switches, identity FM-1_600600, FELUCCA_VERSION
# "v1.6.1" (core_guru600.c). Generated as firmware/tools/build.py generate() makes them; Guru-600's own headers
# (p600_bank.h, p600_sci.h, p600_splash.h, p600_about.h, ldr_art.h) are committed and compiled as they are.
# CONTENT (the owner's call, 2026-12-05: hosted only; the gate is added by the main session): p600_bank.h holds the
# Prophet-600's 100 factory programs (Sequential Circuits, 1982; LICENSING.md: "no licence of its own is stated"), the
# p600fw v2022 collection (p600fw's GPL-3.0 only) and Surge XT factory sounds adapted (GPL-3.0). The splash and loader
# lettering are rendered from MonRong (VN-Fonts 1994: free to copy and distribute, no fee, no modification).
# Licences: GPL-3.0-only; Felucca-Engines, Fukiai, DaisySP, Rings MIT; msfa Apache-2.0; announce.c MPL-2.0; Inter Tight
# OFL 1.1; VSCO-2 CE / VCSL CC0 1.0. Not the JieLi SDK's Apache-2.0 (device packages only) nor DotGothic16, nor 1.7's
# radio (firmware/radio/: Bluetooth MIDI, Wi-Fi, LINK; device only) nor m-bootloader (MIT, a package extra).
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_guru600 ${CMAKE_SOURCE_DIR}/cores/guru-600)
set(_guru600_ver 1.8.0)
fm1_add_core(guru600 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_guru600}/firmware UNIT core_guru600.c
             DESC core_guru600_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in the Prophet-600's 100 factory programs (Sequential Circuits, 1982, p600_bank.h, LICENSING.md: no licence of their own is stated)"
             CREDITS "Guru-600 by Marc Massé, a Prophet-600 emulator on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Prophet-600 is a trademark of its owner: Guru-600 is not affiliated with Sequential. Its own licensing notes and credits:"
             CREDITS_FILES LICENSING.md CREDITS.md
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
             VERSION ${_guru600_ver} DEFINES FELUCCA_VERSION="v1.6.1"
             INCLUDES ${_guru600}/firmware/firmware/hal)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). RUN_ARGS: the 6.5 s animated splash comes first, so the
# chord waits for the loop (--settle). The licence texts are firmware/ paths (SOURCE)
fm1_add_rfm1(guru600 AUTHORS "Marc Massé" "Leo Kuroshita (Hügelton Instruments)"
             HOSTED_DESPITE_GATE "Sequential's Prophet-600 factory programs compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-05"
             RUN_ARGS --settle 8000
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MPL-2.0 (announce.c in {name})=LICENSES/MPL-2.0.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "MonRong font notice (the splash lettering in {name})=../docs/editor/fonts/MonRong-licence.txt")
