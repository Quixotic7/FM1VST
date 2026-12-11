# SPDX-License-Identifier: GPL-3.0-only
# JIANT EAR beta104 (EAR-beta104 = ee52203, no git tag, https://github.com/juanjiant-bit/JIANT, branch ccr-5fda8227-n1u1z3: the
# source of JIANT Studio's felucca-EAR-beta104.fwsc): the felucca_web family's core (fw_core.h over the firmware's own
# web/emu/felucca_web.c, unmodified; cmake/FM1Cores.cmake fm1_add_core). A second checkout of JIANT, cores/JIANT-EAR.
# The build calls itself "JIANT EAR V10.8.89": FELUCCA_VERSION of firmware/src/felucca.c, which the author's web/emu/build.sh
# passes in (the web unit's own default is "WEB"); the editor's INFO and the screens show it. GATED (the DURO and GOLPE
# sample banks), and the .rfm1 HOSTED_DESPITE_GATE: hosted on RemoteFM1FW only, the owner's call of 2026-12-11.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_jiantear ${CMAKE_SOURCE_DIR}/cores/JIANT-EAR)
set(_jiantear_ver beta104)
fm1_add_core(jiantear ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_jiantear} UNIT core_jiantear.c
             DESC core_jiantear_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in the DURO and GOLPE sample banks with no stated licence (assets/ear/banks.txt: DURO from referencias.zip and Mashin productora samples, GOLPE from Guido1291's free giveaway)"
             GEN ui_fonts.h about_notices.h ui_icons.h ui_keycaps.h ui_palettes.h ui_shapes.h felucca_tables.h
                 ear_samples.h ui_help_packed.h
             VERSION ${_jiantear_ver} DEFINES FELUCCA_VERSION="V10.8.89")
fw_golden(jiantear ${_jiantear} web/emu/felucca_web.c FELUCCA_VERSION="V10.8.89")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md)
fm1_add_rfm1(jiantear AUTHORS "juanjiant-bit (Juan Jiant)"
             HOSTED_DESPITE_GATE "the DURO and GOLPE sample banks with no stated licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-11")
