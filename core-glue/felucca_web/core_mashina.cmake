# SPDX-License-Identifier: GPL-3.0-only
# MASHINA 1.0 (https://github.com/MishaMashinaMM/mashina-fm1-fw, tag v1.0 = 627d42e): Misha Mashina's six-track
# live-performance firmware, a fork of JIANT FM (Juan Ignacio Antonucci) on Felucca. The felucca_web family's core
# (fw_core.h over the firmware's own web/emu/felucca_web.c, unmodified), modelled on core_jiant. Built as the author's
# published emulator (.github/workflows/emulator.yml, web/emu/build.sh): FELUCCA_NO_SEQUENCER 1, MASHINA_EMU_REFS 1
# (the release's reference-project layout: LIB32, PROJECT_REFS), MASHINA_EMU_LIB96 1 (96 LIBRARY slots, as the v1.0
# release), FELUCCA_VERSION "v1.0"; FELUCCA_LIB32_WRITE 1 (the release's value, which only the editor reads: the
# emulator leaves editor.c out, this core compiles it for the editor's SysEx); MASHINA_EMU_BLE 0 (its decoder is the
# Melodee source tools/fetch_ble_experiment.sh downloads; no radio in an .rfm1 anyway). GEN = tools/build.py generate(), which first runs tools/fetch_oxanium.py:
# the UI font, Oxanium (SIL OFL 1.1), is not in the repository but downloaded from google/fonts and checked against
# pinned git blob hashes (Oxanium[wght].ttf ead485c, OFL.txt 38913c0); its OFL text, that pinned file, is carried
# here as mashina_OFL-Oxanium.txt (the fetched copy does not exist yet when CMake configures).
# Compiled in: Oxanium (UI text), Inter Tight (the keycaps, OFL), the Fukiai icons (MIT), msfa (FM6, Apache-2.0),
# VOICE's words from CMUdict (BSD-2-Clause). No samples. Not the fonts the build does not use (Chakra Petch, IBM Plex
# Mono, Michroma: the jiant-lab preset; DotGothic16: the web page's).
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_mashina ${CMAKE_SOURCE_DIR}/cores/mashina-fm1-fw)
set(_mashina_ver 1.0)
fm1_add_core(mashina ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mashina} UNIT core_mashina.c
             DESC core_mashina_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "MASHINA by Misha Mashina, based on JIANT FM by Juan Ignacio Antonucci (Juan Jiant) and Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Fonts: Oxanium and Inter Tight (SIL OFL 1.1), the Fukiai icon font (MIT). VOICE's English words: a subset of The CMU Pronouncing Dictionary (cmudict 0.7b, Carnegie Mellon University), BSD-2-Clause:"
             CREDITS_FILES LICENSES/BSD-2-Clause-CMUdict.txt
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h ui_shapes.h felucca_tables.h felucca_lyrics.h
                 felucca_fm6.h ui_font_x.h gen_drum_maps.h dice_bars.h gen_bass.h
             VERSION ${_mashina_ver}
             DEFINES FELUCCA_VERSION="v1.0" FELUCCA_NO_SEQUENCER=1 MASHINA_EMU_REFS=1 MASHINA_EMU_LIB96=1
                     MASHINA_EMU_BLE=0 FELUCCA_LIB32_WRITE=1)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). RUN_ARGS: none (the keys play track 1's sound)
fm1_add_rfm1(mashina AUTHORS "Misha Mashina" "Juan Ignacio Antonucci (JIANT FM)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "BSD-2-Clause (CMUdict in {name})=LICENSES/BSD-2-Clause-CMUdict.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "OFL-1.1 (Oxanium in {name})=${CMAKE_CURRENT_LIST_DIR}/mashina_OFL-Oxanium.txt")
