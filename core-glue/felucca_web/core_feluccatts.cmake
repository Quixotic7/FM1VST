# SPDX-License-Identifier: GPL-3.0-only
# Felucca-TTS 1.8.3-tts3 (https://github.com/substatica/Felucca-TTS, tag v1.8.3-tts3 = ca414df): substatica's unofficial
# fork of Felucca 1.8.3 that speaks the screen, for blind and low-vision musicians. The felucca_web family's core
# (fw_core.h over the firmware's own web/emu/felucca_web.c, unmodified: Felucca 1.8.1's unit with the speech), modelled
# on core_felucca (Felucca 1.8.4): felucca-bsp's chip/ and boards/fm1/ on the include path as web/emu/build.sh puts them.
# Generated as tools/build.py generate() makes them, the words for the screen reader and the FM-1's own voice too
# (gen_words.py, gen_tts_words.py). Version and identity: the release's (core_feluccatts.c).
# Licences: GPL-3.0-only; the speech engine firmware/tts MIT (NRL rules public domain); announce.c and felucca-bsp
# MPL-2.0; Felucca-Engines, Fukiai, DaisySP, Rings MIT; msfa Apache-2.0; Inter Tight OFL 1.1; CC0 samples. The ADPCM
# engine (snes_spc, LGPL-2.1) is off in the release (FELUCCA_ADPCM 0) and here: not compiled, its text left out.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_feluccatts ${CMAKE_SOURCE_DIR}/cores/Felucca-TTS)
set(_feluccatts_ver 1.8.3-tts3)
fm1_add_core(feluccatts ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_feluccatts} UNIT core_feluccatts.c
             DESC core_feluccatts_desc.c FAMILY felucca_web LICENSE GPL-3.0-only SUBMODULES_RECURSIVE
             CREDITS "Felucca-TTS by substatica, an unofficial fork of Felucca by Leo Kuroshita (Hügelton Instruments), not made, endorsed or supported by Felucca's author. Its own notice and credits:"
             CREDITS_FILES CREDITS.md
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 felucca_adpcm.h ann_words.h tts_words.h
             VERSION ${_feluccatts_ver}
             DEFINES FELUCCA_VERSION="v${_feluccatts_ver}"
             INCLUDES ${_feluccatts}/firmware/hal ${_feluccatts}/firmware/bsp/chip ${_feluccatts}/firmware/bsp/boards/fm1)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). RUN_ARGS: none (the keys play the first sound). Not the
# JieLi SDK's Apache-2.0 (device packages only) nor DotGothic16 (the browser page's labels)
fm1_add_rfm1(feluccatts AUTHORS "substatica" "Leo Kuroshita (Hügelton Instruments)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the speech engine in {name})=LICENSES/MIT-Felucca-TTS.txt"
                           "MPL-2.0 (felucca-bsp and announce.c in {name})=LICENSES/MPL-2.0-felucca-bsp.txt"
                           "felucca-bsp NOTICE ({name})=firmware/bsp/NOTICE"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
