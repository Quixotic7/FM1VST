# SPDX-License-Identifier: GPL-3.0-only
# OP dream 1.2.3 (https://github.com/bertrandhustle2/skiff, tag v1.2.3 = 9274150): James's OP-1-style workflow on Skiff
# 2.6 (a fork of illuminus5/skiff), the felucca_web family's core (fw_core.h over the firmware's own
# web/emu/felucca_web.c, unmodified; cmake/FM1Cores.cmake fm1_add_core), after core_atlatl.cmake. The FM-1 board (the
# SMK-37 Pro build, BOARD_SMK37, is left out; so is SLICE, as in the FM-1 package). VERSION: the release's
# (release.yml: ./build.sh --release 1.2.3; tools/build.py: identity OPD_PREFIX FM-1_673 + XYYZZ = FM-1_67310203,
# OPD_VERSION "1.2.3" on the start-up screen and ABOUT; FELUCCA_VERSION stays Skiff's "v2.6", as build.py leaves it).
# Generated headers: tools/build.py generate()'s. The golden check: fw_common.cmake.
set(_opd_defs FELUCCA_VERSION="v2.6" OPD_VERSION="1.2.3")
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(opdream ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/opdream UNIT core_opdream.c
             DESC core_opdream_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "OP dream by James (bertrandhustle2), a fork of Skiff 2.6 by illuminus5, itself a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. DRUM-X from JIANT FM (juanjiant-bit, GPL-3.0). DaisySP and Rings (Electrosmith, Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. fm1-clk320-probe, MIT. Fonts: Barlow Condensed, Inter Tight (SIL OFL 1.1), the Fukiai icon font (MIT). Samples VSCO-2 CE and VCSL (CC0 1.0)."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h ui_pixfont.h ui_sprites.h felucca_tables.h
                 felucca_fm6.h felucca_samples.h
             VERSION 1.2.3
             DEFINES ${_opd_defs})
fw_golden(opdream ${CMAKE_SOURCE_DIR}/cores/opdream web/emu/felucca_web.c ${_opd_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL, LICENSING.md, the
# ported / bundled parts' texts in LICENSES/ (not the JieLi SDK's Apache-2.0: device packages only; not DotGothic16:
# the browser page's labels), the samples' provenance.
fm1_add_rfm1(opdream AUTHORS "James (bertrandhustle2)" "illuminus5 (Skiff)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (fm1-clk320-probe in {name})=LICENSES/MIT-fm1-clk320.txt"
                           "OFL-1.1 (Barlow Condensed in {name})=LICENSES/OFL-BarlowCondensed.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
