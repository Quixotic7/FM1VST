# SPDX-License-Identifier: GPL-3.0-only
# BBL JAM BOX 1.0.1 (https://github.com/UnkleBlairy/BBL-JAM-BOX, tag jambox-1.0.1 = 2db00e8, annotated b22d7a4; Blair's
# (blairysbeatlab) six-track groovebox in the style of Digitone / Model:Cycles, a modified version of Felucca 1.6.1:
# GPL-3.0-only). The felucca_web family's core (fw_core.h over the firmware's own web/emu/felucca_web.c, unmodified;
# cmake/FM1Cores.cmake fm1_add_core), as its fork TRAPSTATION OS's (core_trapstationos.*). No submodules. The generate
# step is tools/build.py generate() unchanged (the family's default): ui_fonts.h (BLB Pixel 7 Chunky), ui_icons.h
# (Fukiai), ui_keycaps.h (Inter Tight), ui_palettes.h, felucca_tables.h. FELUCCA_VERSION "v1.0.1": build.py
# --release 1.0.1 (the tag's); its identity FM-1_2212101 (BOARD_PREFIX fm1 FM-1_2212 + 1 0 1) is core_bbljambox.c's
# FELUCCA_ID. The board is the FM-1 (build.py's default; the SMK-37 Elite build is another package).
# GATED (the power-on logo, see fm1_add_core); hosted on RemoteFM1FW only, the owner's call of 2026-12-07: a gated core
# builds only with -DFM1_PUBLIC_BUILD=OFF.
set(_bbl ${CMAKE_SOURCE_DIR}/cores/BBL-JAM-BOX)
set(_bbl_ver 1.0.1)
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(bbljambox ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bbl}
             UNIT core_bbljambox.c DESC core_bbljambox_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "BBL JAM BOX by Blair (blairysbeatlab), a modified version of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The engine interface and DSP helpers: Felucca-Engines (Hügelton Instruments), MIT. The second core after X0X (charlesvestal), Melodee (keremimo) and Jangada (zednaked), GPL-3.0. Fonts: BLB Pixel 7 Chunky (blairysbeatlab) and Inter Tight (The Inter Project Authors), SIL OFL 1.1, the Fukiai icons (Hügelton Instruments), MIT. The power-on logo is (C) 2026 Blair (blairysbeatlab), all rights reserved. Felucca contributions by keremimo, ChanceTheMaker, andreahaku, spinkham, ugai, zednaked, jasonpersinger, renebohne and gospodindilly-ops."
             GATED "shows Blair's power-on logo (assets/logo/MEE.jpg, firmware/src/splash_logo.h), which LICENSING.md keeps all rights reserved, not under the GPL"
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h
             VERSION ${_bbl_ver} DEFINES FELUCCA_VERSION="v${_bbl_ver}")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in (LICENSING.md's
# tables): the GPL, LICENSING.md (with its note on the logo), CREDITS.md, Felucca-Engines' MIT, Fukiai's MIT, the OFL of
# BLB Pixel 7 Chunky and Inter Tight. Not the JieLi SDK's Apache-2.0 (device packages only), nor the texts LICENSING.md
# keeps for parts not in this build (DaisySP, Rings, msfa, DotGothic16, segno, Tcl/Tk, PyInstaller, Python: removed
# parts, the web pages and the fader app).
fm1_add_rfm1(bbljambox AUTHORS "Blair (blairysbeatlab)" "Leo Kuroshita (Hügelton Instruments)"
             HOSTED_DESPITE_GATE "Blair's all-rights-reserved power-on logo: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "CREDITS.md ({name})=CREDITS.md"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (the Fukiai icons in {name})=LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (BLB Pixel 7 Chunky in {name})=LICENSES/OFL-BLBPixel7.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt")
