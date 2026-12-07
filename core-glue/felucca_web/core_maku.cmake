# SPDX-License-Identifier: GPL-3.0-only
# MAKU 1.0 (https://github.com/okumurari2/maku, tag maku-v1.0 = 5671198): okumurari's Felucca fork, the felucca_web
# family's core (fw_core.h over the firmware's own web/emu/felucca_web.c, unmodified; cmake/FM1Cores.cmake
# fm1_add_core), after core_dungeontracker.cmake. Built as web/emu/build.sh builds its browser emulator but without
# MK_STYLES (the page's preview looks; the device has none); the generated headers are tools/build.py generate()'s
# (the CC0 samples from assets/samples-cc0). VERSION: the release's (build.py --release 1.0: FELUCCA_VERSION v1.0;
# felucca.c's default says v0.1.0). The golden check: fw_common.cmake.
set(_mk_defs FELUCCA_VERSION="v1.0")
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(maku ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/maku
             UNIT core_maku.c DESC core_maku_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "MAKU by okumurari, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The Fukiai icon font (Hügelton Instruments), MIT. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. Samples: Versilian Studios VSCO-2 CE and VCSL (CC0 1.0)."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
             VERSION 1.0
             DEFINES ${_mk_defs})
fw_golden(maku ${CMAKE_SOURCE_DIR}/cores/maku web/emu/felucca_web.c ${_mk_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md): the GPL and LICENSING.md; the ported msfa, DaisySP and Rings; the Fukiai icon font and Inter Tight
# (rasterised into ui_icons.h / ui_fonts.h / ui_keycaps.h); the CC0 samples' provenance (felucca_samples.h). Not the
# JieLi SDK's Apache-2.0 (device packages only), DotGothic16 (the browser page's labels) nor the preview styles'
# Fredoka / IBM Plex Mono (MK_STYLES, the web page only).
fm1_add_rfm1(maku AUTHORS "okumurari" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
