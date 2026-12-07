# SPDX-License-Identifier: GPL-3.0-only
# fm1-chord 0.3 (https://github.com/math0ne/fm1-chord, tag v0.3 = 377235d): math0ne's chord machine on Felucca 1.0.1,
# the felucca_web family's core (fw_core.h; cmake/FM1Cores.cmake fm1_add_core) over the glue's own unit for this tree,
# felucca_web_chord.c (Felucca 1.0.1 had no web/emu: 1.8.1's unit cut back to the 1.0.1 HAL, with fm1-chord's main.c),
# after core_burgerstudio.cmake. The generated headers are tools/build.py generate()'s (the CC0 samples from
# assets/samples-cc0, in the tree). VERSION: the release's (.github/workflows/build.yml: ./build.sh --release 0.3,
# FELUCCA_VERSION v0.3, identity FM-1_903). The core id is the Firmware Hub's. No fw_golden: the glue's unit has none
# of the browser exports fw_ref.c drives (as HAWK CHUA, the firmware has no browser build to compare with).
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_ch_ver 0.3)
set(_ch_src ${CMAKE_SOURCE_DIR}/cores/fm1-chord)
fm1_add_core(chord ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ch_src} UNIT core_chord.c
             DESC core_chord_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "fm1-chord by math0ne, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The Fukiai icon font (Hügelton Instruments), MIT. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. Samples: Versilian Studios VSCO-2 CE and VCSL (CC0 1.0)."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
             VERSION ${_ch_ver}
             DEFINES FELUCCA_VERSION="v${_ch_ver}")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md): the GPL and LICENSING.md; the ported msfa, DaisySP and Rings; the Fukiai icon font and Inter Tight
# (rasterised); the CC0 samples' provenance (felucca_samples.h). Not the JieLi SDK's Apache-2.0 (device packages
# only, vendor/ac79 is the device build's).
fm1_add_rfm1(chord AUTHORS "math0ne" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
