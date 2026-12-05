# SPDX-License-Identifier: GPL-3.0-only
# FIENDBOX 0.5 (https://github.com/emilystgeist/fiendbox, tag fiendbox-v0.5 = 0fdd617): bemily's demon synth, a fork of
# GHOULBOX (Felucca 1.4.1) with ideas and code from JIANT FM. The felucca_web family's core (fw_core.h over the
# firmware's own web/emu/felucca_web.c, unmodified), modelled on core_ghoulbox. As the device build (build_device.sh):
# FELUCCA_SLICE 0; FELUCCA_VERSION its felucca.c's "v1.4.1" (no --release; HOME held > ABOUT shows 0.5).
# Generated as tools/build.py generate() makes them (VT323 UI font, icons, keycaps, palettes, tables, FM6, the CC0
# samples, ghoulbox_art.h: the boot and ABOUT art with the UnifrakturMaguntia wordmark).
# Licences: GPL-3.0-only (Felucca, GHOULBOX, FIENDBOX; JIANT's drawing code and CrispyZebra GPL-3.0); Fukiai, DaisySP,
# Rings MIT; msfa Apache-2.0; VT323 and UnifrakturMaguntia OFL 1.1; VSCO-2 CE / VCSL samples CC0 1.0. Not the web
# page's DotGothic16, FLAC / MP3 encoders, nor the fonts in the tree the build does not use (Inter Tight, Pirata One).
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_fiendbox ${CMAKE_SOURCE_DIR}/cores/fiendbox)
set(_fiendbox_ver 0.5)
fm1_add_core(fiendbox ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fiendbox}
             UNIT core_fiendbox.c DESC core_fiendbox_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "FIENDBOX by bemily (emilystgeist), a fork of GHOULBOX by Jason Persinger, a fork of Felucca 1.4.1 by Leo Kuroshita (Hügelton Instruments), with the familiars' drawing adapted from JIANT FM by Juan Ignacio Antonucci, all GPL-3.0. Its own licensing notes:"
             CREDITS_FILES LICENSING.md
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 ghoulbox_art.h
             VERSION ${_fiendbox_ver} DEFINES FELUCCA_VERSION="v1.4.1" FELUCCA_SLICE=0)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). RUN_ARGS: none (the keys play LABYRINTH's sound)
fm1_add_rfm1(fiendbox AUTHORS "bemily (emilystgeist)" "Jason Persinger" "Leo Kuroshita (Hügelton Instruments)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (VT323 in {name})=LICENSES/OFL-VT323.txt"
                           "OFL-1.1 (UnifrakturMaguntia in {name})=LICENSES/OFL-UnifrakturMaguntia.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
