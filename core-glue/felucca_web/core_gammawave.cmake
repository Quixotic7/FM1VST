# SPDX-License-Identifier: GPL-3.0-only
# Pocket GammaWave 1.2.1-GW (https://github.com/fvalente/GammaWave-FM1, tag v1.2.1-GW = 8bf1a12): Frederic Valente's
# fork of JIANT FM (on Felucca), the felucca_web family's core (fw_core.h over the firmware's own web/emu/felucca_web.c,
# unmodified; cmake/FM1Cores.cmake fm1_add_core), after core_quantumgammawave.cmake (a fork of this one). The generated
# headers are tools/build.py generate()'s; the version: firmware/src/felucca.c's FELUCCA_VERSION (v1.2.1-GW, as the
# release); the identity FM-1_981 (core_gammawave.c). The golden check: fw_common.cmake.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_gw ${CMAKE_SOURCE_DIR}/cores/GammaWave-FM1)
set(_gw_ver 1.2.1-GW)
fm1_add_core(gammawave ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gw} UNIT core_gammawave.c
             DESC core_gammawave_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Pocket GammaWave by Frederic Valente (ShadowTune, GammaWave Audio), on JIANT FM by Juan Jiant, on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. FM6: msfa (Google Inc., Pascal Gauthier), Apache-2.0. The icons: the Fukiai font (MIT). The UI's text: IBM Plex Mono, Michroma, Chakra Petch, Inter Tight (SIL OFL 1.1)."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h ui_shapes.h felucca_tables.h felucca_fm6.h
             VERSION ${_gw_ver} DEFINES FELUCCA_VERSION="v${_gw_ver}")
fw_golden(gammawave ${_gw} web/emu/felucca_web.c FELUCCA_VERSION="v${_gw_ver}")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md): the GPL and LICENSING.md, msfa's Apache-2.0, the Fukiai font's MIT, the rasterised fonts' OFL. Not
# the JieLi SDK's Apache-2.0 (device packages only) nor DotGothic16 (the page's). RUN_ARGS: the power-on splash holds
# the keys silent past rfm1_run's default 4 s settle (as Quantum GammaWave).
fm1_add_rfm1(gammawave AUTHORS "Frederic Valente (ShadowTune, GammaWave Audio)" "juanjiant-bit (JIANT)"
             "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (IBM Plex Mono in {name})=LICENSES/OFL-IBMPlexMono.txt"
                           "OFL-1.1 (Michroma in {name})=LICENSES/OFL-Michroma.txt"
                           "OFL-1.1 (Chakra Petch in {name})=LICENSES/OFL-ChakraPetch.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
             RUN_ARGS --settle 6000)
