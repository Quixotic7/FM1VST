# SPDX-License-Identifier: GPL-3.0-only
# NCC - Novation Circuit Companion 0.7 (https://github.com/fenderberg/fm1-nc-companion, tag v0.7 = cfb735f):
# Fenderberg's fork of Felucca 1.6.1, the felucca_web family's core (fw_core.h over the firmware's own
# web/emu/felucca_web.c, unmodified; cmake/FM1Cores.cmake fm1_add_core), with its Felucca-Engines submodule
# (firmware/engines: SUBMODULES_RECURSIVE), after core_dungeontracker.cmake. Built as the release: FELUCCA_LIVEUI=1
# (NCC's live UI, tools/ncc_dev.sh release), without the page's NCC_DEMO; the generated headers are tools/build.py
# generate()'s (with gen_loops.py's ncc_loops.h). VERSION: the release's (--release 0.7: FELUCCA_VERSION v0.7). The
# golden check: fw_common.cmake. The core id: ncc (short; the Hub matches by repository).
set(_ncc_defs FELUCCA_VERSION="v0.7" FELUCCA_LIVEUI=1)
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(ncc ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/fm1-nc-companion
             UNIT core_ncc.c DESC core_ncc_desc.c FAMILY felucca_web
             LICENSE GPL-3.0-only SUBMODULES_RECURSIVE
             CREDITS "NCC (Novation Circuit Companion) by Fenderberg, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Felucca-Engines and the Fukiai icon font (Hügelton Instruments), MIT. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. Samples: Versilian Studios VSCO-2 CE and VCSL (CC0 1.0). Novation and Circuit Tracks are trademarks of Focusrite Audio Engineering Ltd: NCC is not affiliated with or endorsed by them."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 ncc_loops.h
             VERSION 0.7
             DEFINES ${_ncc_defs})
fw_golden(ncc ${CMAKE_SOURCE_DIR}/cores/fm1-nc-companion web/emu/felucca_web.c ${_ncc_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md, CREDITS.md): the GPL, LICENSING.md and CREDITS.md; the ported msfa, DaisySP and Rings; the
# Felucca-Engines submodule; the Fukiai icon font and Inter Tight (rasterised); the CC0 samples' provenance. Not the
# JieLi SDK's Apache-2.0 (device packages only) nor DotGothic16 (the browser page's labels).
fm1_add_rfm1(ncc AUTHORS "Fenderberg" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "CREDITS.md ({name})=CREDITS.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
