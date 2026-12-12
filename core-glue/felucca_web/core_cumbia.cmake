# SPDX-License-Identifier: GPL-3.0-only
# CUMBIA 1.0.5 (https://github.com/alandaf-lab/cumbia-fm1, tag v1.0.5 = 625270c; GPL-3.0-only) by Alan Daf: a cumbia
# generator in the Monterrey Colombian tradition, a fork of Felucca 1.8.2 with its own UI (cumbia_ui.c), song
# generator (cumbia.c), graphics and sounds. The felucca_web family's core over felucca_web_cumbia.c (the glue's copy
# of Felucca 1.8.1's browser unit with CUMBIA's main.c changes: 1.8.2 and CUMBIA have no web/emu), with felucca-bsp
# (firmware/bsp, MPL-2.0) and Felucca-Engines (firmware/engines, MIT) as submodules (SUBMODULES_RECURSIVE).
# GEN: tools/build.py generate()'s eight headers (gen_samples.py builds the accordion set ACORD from
# assets/samples-cumbia; the graphics, cumbia_gfx.h, and the groove, cumbia_groove.h, are committed in firmware/src).
# The version and identity: the v1.0.5 release (tools/build.py --release 1.0.5: FELUCCA_VERSION "v1.0.5"; the
# identity FM-1_925 in every build, felucca.c and build.py PRODUCT; the release's body says the same).
# The shouts: the author's own recordings (assets/voz, GPL-3.0-only with the tree), which the web installer writes to
# USR2 / USR3 after the firmware: cumbia_gritos.py takes them from web/gritos.js (the installer's own copy) and
# core_cumbia.c writes them into the flash image at power-on. The percussion kit (USR1, web/kit_perc.js from
# assets/perc) is not preloaded: its source banks are not named or licensed in the tree (core_cumbia.c).
# No fw_golden: the core preloads the shouts, the reference unit (fw_ref.c) would not.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_cb ${CMAKE_SOURCE_DIR}/cores/cumbia-fm1)
set(_cb_ver 1.0.5)
set(_cb_gen ${CMAKE_BINARY_DIR}/cumbia)
fm1_add_core(cumbia ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cb} UNIT core_cumbia.c DESC core_cumbia_desc.c
             GATED "compiles in an accordion sample set from a royalty-free pack the repository neither names nor licenses (tools/gen_samples.py)"
             FAMILY felucca_web LICENSE GPL-3.0-only SUBMODULES_RECURSIVE
             CREDITS "CUMBIA by Alan Daf (the cumbia generator, interface, graphics and shouts), a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Felucca-Engines and the Fukiai icon font (Hügelton Instruments), MIT. felucca-bsp, MPL-2.0. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. The full notices: CREDITS.md, LICENSING.md and LICENSES/ in the repository."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 felucca_adpcm.h
             VERSION ${_cb_ver}
             DEFINES FELUCCA_VERSION="v${_cb_ver}"
             INCLUDES ${_cb}/firmware/hal ${_cb}/firmware/bsp/chip ${_cb}/firmware/bsp/boards/fm1 ${_cb_gen})
# the shouts' slots (cumbia_gritos.py over the pinned tree's web/gritos.js)
add_custom_command(OUTPUT ${_cb_gen}/cumbia_gritos.h
    COMMAND ${CR_PYTHON} -I ${CMAKE_CURRENT_LIST_DIR}/cumbia_gritos.py ${_cb} ${_cb_gen}/cumbia_gritos.h
    DEPENDS ${CMAKE_CURRENT_LIST_DIR}/cumbia_gritos.py ${_cb}/web/gritos.js
    COMMENT "cumbia: the shouts' sample slots (cumbia_gritos.py)"
    VERBATIM)
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/core_cumbia.c PROPERTIES OBJECT_DEPENDS ${_cb_gen}/cumbia_gritos.h)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in (LICENSING.md):
# the GPL, the ported msfa, DaisySP and Rings, Felucca-Engines, felucca-bsp, the Fukiai icons and Inter Tight (rasterised
# into ui_icons.h / ui_fonts.h). Not snes_spc's LGPL (the ADPCM engine, FELUCCA_ADPCM 0) nor the JieLi SDK's Apache-2.0
# (device packages only). RUN_ARGS: PLAY rolls the first song and plays it (cumbia_ui.c: the fresh song waits for PLAY).
fm1_add_rfm1(cumbia AUTHORS "Alan Daf" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             HOSTED_DESPITE_GATE "unlicensed accordion samples compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "CREDITS.md ({name})=CREDITS.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MPL-2.0 (felucca-bsp in {name})=LICENSES/MPL-2.0-felucca-bsp.txt"
                           "OFL-1.1 (InterTight in {name})=LICENSES/OFL-InterTight.txt"
             RUN_ARGS --press PLAY@2500)
