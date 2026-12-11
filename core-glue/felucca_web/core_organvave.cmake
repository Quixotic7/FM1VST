# SPDX-License-Identifier: GPL-3.0-only
# OrganVave 1.1.0 (https://github.com/ruppert/organvave, tag v.1.1.0 = c480abc; GPL-3.0-only) by Guilherme Ruppert: a
# Hammond-style tonewheel organ and rotary speaker ported from setBfree (GPL-2.0-or-later), on FMini-1 / Felucca 1.6.1
# cut down to the one instrument (organ_app.c's screen). The felucca_web family's core over the firmware's own
# web/emu/felucca_web.c (unmodified) with its Felucca-Engines submodule (firmware/engines, MIT: only dsp.c is built;
# SUBMODULES_RECURSIVE). Its web unit is Felucca's, but its UI is not: core_organvave.c gives fw_core.h the few
# Felucca UI names it reads. Version and identity of the release's organvave-fm1-v1.1.0.fwsc (a plain ./build.sh, no
# --release: the Hub's ident FM-1_800, felucca.c's default): FELUCCA_VERSION felucca.c's "v1.6.1" (the editor INFO),
# the screen's version core.h's ORGANVAVE_VERSION "v1.1.0".
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_ov ${CMAKE_SOURCE_DIR}/cores/organvave)
set(_ov_ver 1.1.0)
fm1_add_core(organvave ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ov} UNIT core_organvave.c
             DESC core_organvave_desc.c FAMILY felucca_web LICENSE GPL-3.0-only SUBMODULES_RECURSIVE
             CREDITS "OrganVave by Guilherme Ruppert, on FMini-1 (ruppert) and Felucca 1.6.1 by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Its organ, rotary speaker and EXTREME drive are ported from setBfree by Fredrik Kilander, Robin Gareus, Ken Restivo and Will Panther (GPL-2.0-or-later). Felucca-Engines' shared DSP and the Fukiai icon font (Hügelton Instruments), MIT. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. Hammond and Leslie are trademarks of their owners: not affiliated. The full notices: CREDITS.md, LICENSING.md and LICENSES/ in the repository."
             GEN felucca_tables.h ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h
             VERSION ${_ov_ver}
             DEFINES FELUCCA_VERSION="v1.6.1")
fw_golden(organvave ${_ov} web/emu/felucca_web.c FELUCCA_VERSION="v1.6.1")

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in (LICENSING.md):
# the GPL (setBfree's GPL-2.0-or-later parts are taken under it), Felucca-Engines (dsp.c), the Fukiai icons and Inter
# Tight (rasterised into ui_icons.h / ui_fonts.h). Not DotGothic16 (the browser page's labels) nor the JieLi SDK's
# Apache-2.0 (device packages only).
# RUN_ARGS: none (the keys play the organ after the 3 s splash).
fm1_add_rfm1(organvave AUTHORS "Guilherme Ruppert"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "CREDITS.md ({name})=CREDITS.md"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (InterTight in {name})=LICENSES/OFL-InterTight.txt")
