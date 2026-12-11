# SPDX-License-Identifier: GPL-3.0-only
# Skiff Atlatl 1.2.5 (https://github.com/LIkst4/skiff-atlatl, tag V1.2.5 = 2d4e390): LIkst4's fork of Skiff 2.7
# (illuminus5/skiff), the felucca_web family's core (fw_core.h over the firmware's own web/emu/felucca_web.c,
# unmodified; cmake/FM1Cores.cmake fm1_add_core), after core_skiff.cmake. The FM-1 board (the SMK-37 Pro build,
# BOARD_SMK37, is left out). VERSION: the release's (build.yml: ./build.sh --release 1.2.5, FELUCCA_VERSION v1.2.5,
# identity FM-1_74212; felucca.c's default still says Skiff's v2.7). Generated headers: tools/build.py generate()'s.
# SLICE's BREAK and FUNK loops are Skiff's (YuE2-generated, published under YuE2's permission, as core_skiff.cmake).
# The golden check: fw_common.cmake.
set(_at_defs FELUCCA_VERSION="v1.2.5")
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(atlatl ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/skiff-atlatl UNIT core_atlatl.c
             DESC core_atlatl_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Skiff Atlatl by LIkst4, a fork of Skiff by illuminus5, itself a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. DRUM-X from JIANT FM (juanjiant-bit), the MD drum models from Hortator (DEADACTIVE), the FMINI voice and patches from FMini-1 (Guilherme Ruppert), OberVave's factory programs (zvenson), the 303 oscillator and ACID filter after X0X (charlesvestal) and Open303 (Robin Schmidt), the 8-channel USB audio after Kitten Synths (Black Kitten Devices), all GPL-3.0 (Open303 MIT). The screen mirror by Patrick F. Kellogg, MIT. Plaits drums (Emilie Gillet), MIT. DaisySP and Rings (Electrosmith, Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Fonts: Barlow Condensed, Inter Tight (SIL OFL 1.1), the Fukiai icon font (MIT). Samples VSCO-2 CE and VCSL (CC0 1.0). SLICE's BREAK and FUNK loops are AI-generated: cut from drum takes made with the YuE2 music model by Multimodal Art Projection (m-a-p), published under YuE2's permission for creators to distribute its output (assets/breaks/ATTRIBUTION.txt)."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h ui_pixfont.h ui_sprites.h felucca_tables.h
                 felucca_fm6.h felucca_samples.h
             VERSION 1.2.5
             DEFINES ${_at_defs})
fw_golden(atlatl ${CMAKE_SOURCE_DIR}/cores/skiff-atlatl web/emu/felucca_web.c ${_at_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL, LICENSING.md, the
# ported / bundled parts' texts in LICENSES/ (not the JieLi SDK's Apache-2.0: device packages only; not DotGothic16:
# the browser page's labels), the samples' and the breaks' provenance.
fm1_add_rfm1(atlatl AUTHORS "LIkst4" "illuminus5 (Skiff)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (fm1-clk320-probe in {name})=LICENSES/MIT-fm1-clk320.txt"
                           "OFL-1.1 (Barlow Condensed in {name})=LICENSES/OFL-BarlowCondensed.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "The BREAK and FUNK loops in {name}=assets/breaks/ATTRIBUTION.txt")
