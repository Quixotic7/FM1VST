# SPDX-License-Identifier: GPL-3.0-only
# FM1-800 0.12.5 (https://github.com/morbious22/FM1-800, tag v0.12.5 = bfddaf5; GPL-3.0-only) by morbious22: a fan-made
# Korg Poly-800 on Felucca 1.8.2 (Felucca after ca1db43: its browser unit back). GitHub marks v0.12.5 a pre-release
# (the only tag); the Firmware Hub's latest is the same (fm1800 0.12.5). The felucca_web family's core over
# felucca_web_fm1800.c (the glue's copy of FM1-800's web/emu/felucca_web.c, which builds plain Felucca, with felucca.c's
# and main.c's FM1_800 parts), with felucca-bsp (firmware/bsp, MPL-2.0) and Felucca-Engines (firmware/engines, MIT) as
# submodules (SUBMODULES_RECURSIVE). Built with tools/build.py's flags: FM1_800=1 (the FM-1 is the Poly-800 alone),
# FM1_HP=1 (the high-pass page, "in the public build" since v0.12.5); the version and identity of the released
# felucca.fwsc (a plain build.py, no --release: FELUCCA_VERSION "v0.12.5" of felucca.c, PRODUCT "FM-1_80086").
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_p8 ${CMAKE_SOURCE_DIR}/cores/FM1-800)
set(_p8_ver 0.12.5)
fm1_add_core(fm1800 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_p8} UNIT core_fm1800.c DESC core_fm1800_desc.c
             FAMILY felucca_web LICENSE GPL-3.0-only SUBMODULES_RECURSIVE
             GATED "firmware/src/p800_data.h compiles in the Korg Poly-800's 64 factory programs (names and settings)"
             CREDITS "FM1-800 by morbious22, a fan-made tribute to the Korg Poly-800 (Korg and Poly-800 are Korg Inc.'s trademarks: not affiliated with or endorsed by Korg), built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Felucca-Engines and the Fukiai icon font (Hügelton Instruments), MIT. felucca-bsp, MPL-2.0. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. Samples in Felucca's sets: Versilian Studios VSCO-2 CE and VCSL (CC0 1.0). The full notices: CREDITS.md, LICENSING.md and LICENSES/ in the repository."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 felucca_adpcm.h
             VERSION ${_p8_ver}
             DEFINES FELUCCA_VERSION="v${_p8_ver}" FM1_800=1 FM1_HP=1
             INCLUDES ${_p8}/firmware/hal ${_p8}/firmware/bsp/chip ${_p8}/firmware/bsp/boards/fm1)
fw_golden(fm1800 ${_p8} ../../core-glue/felucca_web/felucca_web_fm1800.c FELUCCA_VERSION="v${_p8_ver}" FM1_800=1
          FM1_HP=1)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in (LICENSING.md):
# the GPL, the ported msfa, DaisySP and Rings, Felucca-Engines, felucca-bsp, the Fukiai icons and Inter Tight (rasterised
# into ui_icons.h / ui_fonts.h), the samples' provenance (felucca_samples.h). Not snes_spc's LGPL (the ADPCM engine,
# FELUCCA_ADPCM 0), DotGothic16 (the browser page's labels) nor the JieLi SDK's Apache-2.0 (device packages only).
# RUN_ARGS: none, the chord plays on the home screen (program A11).
fm1_add_rfm1(fm1800 AUTHORS "morbious22"
             HOSTED_DESPITE_GATE "the Korg Poly-800 factory programs compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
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
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
