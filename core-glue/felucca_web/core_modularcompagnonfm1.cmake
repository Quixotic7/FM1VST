# SPDX-License-Identifier: GPL-3.0-only
# Modular Compagnon FM-1 0.9.3-beta (https://github.com/bunglesociety/modular-compagnon-fm1, tag v0.9.3-beta = e67f1ca;
# GPL-3.0-only) by Bungle Society (Alexis Arakis): sixteen Modular Town sounds, an arpeggiator, an echo, a tape and a
# companion in the screen, on Felucca 1.6.1. GitHub has no stable release (every tag a beta): the pin is the Firmware
# Hub's latest (modularcompagnonfm1 0.9.3-beta). The felucca_web family's core (fw_core.h over the firmware's own
# web/emu/felucca_web.c, unmodified; cmake/FM1Cores.cmake fm1_add_core), with its Felucca-Engines submodule
# (firmware/engines: SUBMODULES_RECURSIVE). The fm1c board's flags, as tools/build.py BOARD_DEFS["fm1c"]
# (BOARD=fm1c ./build.sh): without MODULAR_ONE the tree builds plain Felucca (felucca.c includes m1_ui_fm1.c,
# m1_book.c, m1_draw.c, seq.c the tape, only with it). VERSION 0.9.3-beta: the release's package
# (BOARD=fm1c ./build.sh --release 0.9.3: modular-compagnon-fm1-0.9.3.fwsc, version string "MC 0.9.3 BETA", identity
# FM-1_893). The golden check: fw_common.cmake.
set(_mc ${CMAKE_SOURCE_DIR}/cores/modular-compagnon-fm1)
set(_mc_ver 0.9.3-beta)
set(_mc_defs "FELUCCA_VERSION=\"MC 0.9.3 BETA\"" MODULAR_ONE=1 FELUCCA_SLICE=0)
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(modularcompagnonfm1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mc}
             UNIT core_modularcompagnonfm1.c DESC core_modularcompagnonfm1_desc.c FAMILY felucca_web
             LICENSE GPL-3.0-only SUBMODULES_RECURSIVE
             CREDITS "Modular Compagnon FM-1 by Bungle Society (Alexis Arakis), built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Felucca-Engines and the Fukiai icon font (Hügelton Instruments), MIT. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. The second core after X0X (charlesvestal), Melodee (keremimo) and Jangada (zednaked), GPL-3.0. Inter Tight font (The Inter Project Authors) and Silkscreen (Jason Kottke), SIL OFL 1.1. Samples: Versilian Studios VSCO-2 CE and VCSL (CC0 1.0), the Hügelton Sample Pack (GPL-3.0-only). The full notices: CREDITS.md, LICENSING.md and LICENSES/ in the repository."
             GEN cat_sprites.h felucca_fm6.h felucca_samples.h felucca_tables.h m1_pixfont.h ui_fonts.h ui_icons.h
                 ui_keycaps.h ui_palettes.h
             VERSION ${_mc_ver}
             DEFINES ${_mc_defs})
fw_golden(modularcompagnonfm1 ${_mc} web/emu/felucca_web.c ${_mc_defs})

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md): the GPL and LICENSING.md; the ported msfa, DaisySP and Rings; the Felucca-Engines submodule; the
# Fukiai icon font, Inter Tight and Silkscreen (rasterised into ui_icons.h / ui_fonts.h / ui_keycaps.h / m1_pixfont.h);
# the samples' provenance (felucca_samples.h). Not the JieLi SDK's Apache-2.0 (device packages only) nor DotGothic16
# (the browser page's labels).
fm1_add_rfm1(modularcompagnonfm1 AUTHORS "Bungle Society (Alexis Arakis)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "CREDITS.md ({name})=CREDITS.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "OFL-1.1 (InterTight in {name})=LICENSES/OFL-InterTight.txt"
                           "OFL-1.1 (Silkscreen in {name})=assets/fonts/ui/silkscreen-LICENSE.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
