# SPDX-License-Identifier: GPL-3.0-only
# Burger Studio 1.8.2-bs19 (https://github.com/perawoga2-coder/Fm1sampa, tag v1.8.2-bs19 = a907374; GPL-3.0-only) by
# Maker Hip, on Felucca 1.8.2: the felucca_web family's core over felucca_web_burger.c (Felucca 1.8.1's browser unit
# with Burger Studio's main.c change). felucca-bsp and Felucca-Engines are in its tree, not submodules. No build flags:
# its release.yml runs ./build.sh --release <tag>, so version "v1.8.2-bs19" and the identity of BURGER_ID.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_bu_ver 1.8.2-bs19)
set(_bu_src ${CMAKE_SOURCE_DIR}/cores/burger-studio)
fm1_add_core(burgerstudio ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bu_src} UNIT core_burgerstudio.c
             DESC core_burgerstudio_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Burger Studio by Maker Hip, built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The AMBIENT engine (Maker Hip), MIT. Felucca-Engines and the Fukiai icon font (Hügelton Instruments), MIT. felucca-bsp, MPL-2.0. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. Samples: Burger Studio's own Rock kit, Versilian Studios VSCO-2 CE and VCSL (CC0 1.0), the Hügelton Sample Pack (CC0 1.0). The full notices: CREDITS.md, LICENSING.md and LICENSES/ in the repository."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 felucca_adpcm.h
             VERSION ${_bu_ver}
             DEFINES FELUCCA_VERSION="v${_bu_ver}"
             INCLUDES ${_bu_src}/firmware/hal ${_bu_src}/firmware/bsp/chip ${_bu_src}/firmware/bsp/boards/fm1)
fw_golden(burgerstudio ${_bu_src} ../../core-glue/felucca_web/felucca_web_burger.c FELUCCA_VERSION="v${_bu_ver}")

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md)
fm1_add_rfm1(burgerstudio AUTHORS "Maker Hip")
