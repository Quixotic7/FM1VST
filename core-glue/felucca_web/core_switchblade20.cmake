# SPDX-License-Identifier: GPL-3.0-only
# Switch Blade 2.0 (https://github.com/OllieNicklinUK/switchblade, tag v2.0 = efcb562): Ollie Nicklin's groovebox on
# Felucca, the felucca_web family's core (fw_core.h over the firmware's own web/emu/felucca_web.c, unmodified;
# cmake/FM1Cores.cmake fm1_add_core), after core_maku.cmake. Built as web/emu/build.sh builds the Play page (EMU_VERSION
# v2.0, as the release's site); the generated headers are tools/build.py generate()'s (the Exo 2 UI font, the logo,
# the machines' tables and four_presets.h, every machine's factory presets). VERSION: the release's (build.py
# --release 2.0: FELUCCA_VERSION v2.0, identity FM-1_9420; felucca.c's default says v0.1). The Hub's id. The golden
# check: fw_common.cmake.
# GATED (the Axel F demo song and the Roland, Casio and Sequential factory presets), and the .rfm1
# HOSTED_DESPITE_GATE: hosted on RemoteFM1FW only, the owner's call of 2026-12-11.
set(_swb_defs FELUCCA_VERSION="v2.0")
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(switchblade20 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/switchblade
             UNIT core_switchblade20.c DESC core_switchblade20_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in the Play page's demo song, Axel F (web/emu/demo_song.h), and factory presets of Roland's Juno-60/106 and JP-8000, Casio's CZ-230S and Sequential's Prophet-5 (four_presets.h, CREDITS.md)"
             CREDITS "Switch Blade by Ollie Nicklin, built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. NANO's 303 after Open303 (Robin Schmidt, MIT) by way of X0X (charlesvestal, GPL-3.0), its RAT drive from dm-Rat (Dave Mollen, GPL-3.0). DRIFT's Juno voice a port of the Ultramaster KR-106 (Karl LaRocca, GPL-3.0), with 18 of its factory presets. CZ-Z: the uPD933 from MAME (Devin Acker, BSD-3-Clause), 50 presets from the Casio CZ-230S's tones (CZ-Presets by alphacharlie). JP-Z: 29 presets by Alan Marcero (with his permission) and 21 of Roland's JP-8000 factory patches. PRO-5: Melodee's Prophet engine (Kerem Kilic, GPL-3.0-only) with Sequential's Prophet-5 factory programs. BEAT-Z's toms and rim after 9W9 (athousanddetails), ER-99 (Matthew Cieplak) and X0X, GPL-3.0. Parts from Quantum GammaWave (Guillel51, GPL-3.0-only). DaisySP and Rings (Electrosmith, Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. The Fukiai icon font, MIT. Fonts: Exo 2 (Natanael Gama), Inter Tight, Oswald (SIL OFL 1.1). CREDITS.md has the full list."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h ui_logo.h felucca_tables.h void_tables.h
                 cz_tables.h mw_tables.h pro5_tables.h ui_knobs.h four_presets.h
             VERSION 2.0
             DEFINES ${_swb_defs})
fw_golden(switchblade20 ${CMAKE_SOURCE_DIR}/cores/switchblade web/emu/felucca_web.c ${_swb_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the firmware's LICENSE, every file
# in its LICENSES/ and LICENSING.md (the default), and CREDITS.md (the presets' origins).
fm1_add_rfm1(switchblade20 AUTHORS "Ollie Nicklin" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "CREDITS.md ({name})=CREDITS.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "BSD-3-Clause (MAME's uPD933 in {name})=LICENSES/BSD-3-MAME-upd933.txt"
                           "GPL-3.0 (the KR-106 notice in {name})=LICENSES/GPL-3-KR106.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (Open303 in {name})=LICENSES/MIT-Open303.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "OFL-1.1 (Exo 2 in {name})=LICENSES/OFL-Exo2.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "OFL-1.1 (Oswald in {name})=LICENSES/OFL-Oswald.txt"
             HOSTED_DESPITE_GATE "the Axel F demo song and the Roland, Casio and Sequential factory presets: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-11")
