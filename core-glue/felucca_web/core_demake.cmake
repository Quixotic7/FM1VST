# SPDX-License-Identifier: GPL-3.0-only
# Demake 0.4.25 (https://github.com/InigoHernandez/demake-synth, tag v0.4.25 = 805269b, annotated tag 39591d9):
# Sequencist's ambient lofi machine on 64 of the author's own pedal recordings. Not Felucca's web/emu/felucca_web.c
# (Demake has none, so not fw_core.h either): its core (firmware/src/dmk_core.c, the unity build behind dmk.h) driven by
# core_demake.c as the FM-1 build's firmware/fm1/dmk_fm1.c drives it, with that build's own store
# (firmware/fm1/dmk_flash_store.c) and update entry (firmware/fm1/src/ota.c), all unmodified (cmake/FM1Cores.cmake
# fm1_add_core). Modelled on core_mono2k (MONO2K: the same author, the same platform). The family's descriptor
# (fw_desc.h).
# Built as tools/fm1/build.py builds the FM-1's core (CORE): DMK_FW (the device's build: the 64 sounds, POOL here empty,
# plain statics), DMK_VER / APP_VER the release's (the release workflow's build.py --release 0.4.25; the site's
# web/firmware/demake.json still names 0.4.24 at this tag), FELUCCA_ID FM-1_969 (build.py PRODUCT). Not DMK_MUL_OUT
# (the 64-bit products out of line for the FM-1's CPU fault: the same results inline). The headers in firmware/gen are
# committed (NO_GEN).
set(_dmk ${CMAKE_SOURCE_DIR}/cores/demake-synth)
set(_dmk_ver 0.4.25)
fm1_add_core(demake ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dmk} UNIT core_demake.c
             DESC core_demake_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Demake by Iñigo Hernandez (Sequencist), GPL-3.0-only. Its 64 sounds are the author's own pedal recordings. The MOTION phaser and flanger follow Felucca's by Leo Kuroshita (Hügelton Instruments, GPL-3.0). Its FM-1 platform parts compiled in here (the update entry ota.c, the store's writer) as CS-1 (twochannels) gathered them on Dinghy (zvenson), SLOOP (isod89) and Felucca. The screen's type: Geist (The Geist Project Authors, SIL OFL 1.1)."
             NO_GEN
             VERSION ${_dmk_ver}
             INCLUDES ${_dmk}/firmware/src ${_dmk}/firmware/gen
             DEFINES DMK_FW=1 POOL= DMK_VER="0.4.25" APP_VER="0.4.25")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in, Demake's GPL,
# the Felucca notice (the phaser and flanger), the platform's licensing notes (CS-1's, kept in firmware/fm1/LICENSES:
# ota.c's), Geist's OFL (firmware/gen/dmk_font.h). Not the Terminus font (firmware/fm1/gen/felucca_font.h: the
# platform's crash and update text, not in the core), the JieLi SDK's Apache-2.0 (device packages only).
# RUN_ARGS: none (the keys play the synth from power-on, after the boot screen).
fm1_add_rfm1(demake
             AUTHORS "Iñigo Hernandez (Sequencist)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "Felucca's notice (the phaser and flanger in {name})=LICENSES/Felucca-NOTICE.md"
                           "The FM-1 platform's licensing notes ({name})=firmware/fm1/LICENSES/CS-1-LICENSING.md"
                           "OFL-1.1 (the Geist font in {name})=LICENSES/OFL-1.1-Geist.txt")
