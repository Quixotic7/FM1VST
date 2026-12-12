# SPDX-License-Identifier: GPL-3.0-only
# Viber 1.2 (https://github.com/ant25fr/viber, tag v1.2 = 3ecf9fb): Anto's six-track groovebox on Skiff (illuminus5)
# and Felucca, the felucca_web family's core (fw_core.h over the firmware's own web/emu/felucca_web.c, unmodified;
# cmake/FM1Cores.cmake fm1_add_core), after core_atlatl.cmake. The FM-1 board (the SMK-37 Pro build, BOARD_SMK37, is
# left out). VERSION: the release's (tools/build.py --release 1.2: FELUCCA_VERSION v1.2, identity
# VIBER_RELEASE_PRODUCT FM-1_2507010000, the README's and the Hub's). Generated headers: tools/build.py generate()'s
# (IBM Plex Mono UI font, WAVE's wavetables). SLICE is in (core.h's default), with Skiff's BREAK and FUNK loops
# (YuE2-generated, published under YuE2's permission, as core_skiff.cmake). The golden check: fw_common.cmake.
set(_vb_defs FELUCCA_VERSION="v1.2")
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(viber ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/viber UNIT core_viber.c
             DESC core_viber_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Viber by Anto (ant25fr), based on Skiff by illuminus5, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. DRUM-X from JIANT FM (juanjiant-bit, GPL-3.0). DaisySP and Rings (Electrosmith, Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. fm1-clk320-probe, MIT. Fonts: IBM Plex Mono (IBM Corp.), Inter Tight (SIL OFL 1.1), the Fukiai icon font (MIT). Samples VSCO-2 CE and VCSL (CC0 1.0). SLICE's BREAK and FUNK loops are AI-generated: cut from drum takes made with the YuE2 music model by Multimodal Art Projection (m-a-p), published under YuE2's permission for creators to distribute its output (assets/breaks/ATTRIBUTION.txt)."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 felucca_wave.h
             VERSION 1.2
             DEFINES ${_vb_defs})
fw_golden(viber ${CMAKE_SOURCE_DIR}/cores/viber web/emu/felucca_web.c ${_vb_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL, LICENSING.md, the
# ported / bundled parts' texts in LICENSES/ (not the JieLi SDK's Apache-2.0: device packages only; not DotGothic16:
# the browser page's labels; not Barlow Condensed: Viber's font preset does not use it), the samples' and the
# breaks' provenance.
fm1_add_rfm1(viber AUTHORS "Anto (ant25fr)" "illuminus5 (Skiff)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (fm1-clk320-probe in {name})=LICENSES/MIT-fm1-clk320.txt"
                           "OFL-1.1 (IBM Plex Mono in {name})=LICENSES/OFL-IBMPlexMono.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "The BREAK and FUNK loops in {name}=assets/breaks/ATTRIBUTION.txt")
