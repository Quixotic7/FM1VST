# SPDX-License-Identifier: GPL-3.0-only
# JIANT BYTE 1.8.1 (b8a99dc, https://github.com/juanjiant-bit/JIANT-BYTE; no tags: "BYTE v1.8.1" = b8a99dc, the first
# entry of the public installer's firmware/versions.json): the felucca_web family's core (fw_core.h over the firmware's
# own web/emu/felucca_web.c, unmodified; cmake/FM1Cores.cmake fm1_add_core). The golden check: fw_common.cmake.
# GATED (the community bytebeat formulas and the REF reference songs), and the .rfm1 HOSTED_DESPITE_GATE: hosted on
# RemoteFM1FW only, the owner's call of 2026-12-11.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_jb ${CMAKE_SOURCE_DIR}/cores/JIANT-BYTE)
set(_jb_ver 1.8.1)
fm1_add_core(jiantbyte ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_jb} UNIT core_jiantbyte.c
             DESC core_jiantbyte_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in community bytebeat formulas credited by name only (firmware/src/eng_lofi.c) and the REF reference songs of unstated authorship (firmware/src/alien_smp.c, tools/alien_songs.py), no licence stated for either"
             GEN ui_fonts.h about_notices.h ui_keycaps.h ui_palettes.h felucca_tables.h gen_drum_maps.h dice_bars.h
                 gen_bass.h clay_how.h text_z.h
             VERSION ${_jb_ver} DEFINES FELUCCA_VERSION="BYTE v${_jb_ver}")
fw_golden(jiantbyte ${_jb} web/emu/felucca_web.c FELUCCA_VERSION="BYTE v${_jb_ver}")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md)
fm1_add_rfm1(jiantbyte AUTHORS "juanjiant-bit (Juan Jiant)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "SIL OFL 1.1 (Chakra Petch, in {name}'s UI)=LICENSES/OFL-ChakraPetch.txt"
                           "SIL OFL 1.1 (Inter Tight, in {name}'s UI)=LICENSES/OFL-InterTight.txt"
                           "SIL OFL 1.1 (Michroma, in {name}'s UI)=LICENSES/OFL-Michroma.txt"
                           "SIL OFL 1.1 (IBM Plex Mono, in {name}'s UI)=LICENSES/OFL-IBMPlexMono.txt"
             HOSTED_DESPITE_GATE "community bytebeat formulas and the REF reference songs with no stated licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-11")
