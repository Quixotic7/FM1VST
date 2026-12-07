# SPDX-License-Identifier: GPL-3.0-only
# Double Rainbow 1.1 (https://github.com/joshbartlettband-web/Double-Rainbow, tag v1.1 = e9ae961, Josh Bartlett): a
# game-like firmware for ages ten and up (thirty characters, each on one of Melodee's engines, with a codex, a beat,
# an arp, an ear trainer and the TRACE songs), on Melodee 0.13.1 (keremimo/melodee: its tag v0.13.1 is an ancestor
# of the pin), the full Melodee one button combo away. Its sources keep Melodee's shape (firmware/src/melodee.c, the
# same HAL, storage, editor.c and ota.c), so it is the melodee family's third core: doublerainbow_fw.c /
# doublerainbow_firmware.h over the family's melodee_hal.h, melodee_glue.h and melodee_desc.h (README.md), after
# Melodee 0.13.1's include list (no dual core) and the firmware's own browser build (web/emu/melodee_web.c).
# Version and identity are the release's (the workflow's ./build.sh --release 1.1-dr: "v1.1-dr", FM-1_69611).
# Generate: build.py generate() (the UI fonts, icons, keycaps, palettes, the tables, the FM6 patches, the CZ-1 and
# PROPHET factory sets, which are Double Rainbow's own since 1.1 (tools/own_sounds.py), the sprites, the TRACE songs,
# the codex). No Casio or Sequential bank is in this tree or in the firmware (LICENSING.md).
set(_dr_ver 1.1)
fm1_add_core(doublerainbow ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/Double-Rainbow
             UNIT core_doublerainbow.c DESC core_doublerainbow_desc.c FAMILY melodee LICENSE GPL-3.0-only
             CREDITS "Double Rainbow by Josh Bartlett, on Melodee by Kerem Kilic (Ellic Studio), itself built on Felucca by Leo Kuroshita (Hügelton Instruments). GPL-3.0-only. The FM6 engine restates MSFA (Apache-2.0, Google) and Dexed (Pascal Gauthier, GPL-3.0-or-later). PHYS ports DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. The CZ engine after MAME's uPD933 model by Devin Acker (BSD-3-Clause). The UI font is Inter Tight (SIL OFL 1.1), the icons Fukiai (MIT). The CZ-1 tones and PROPHET programs are Double Rainbow's own. The full notices: LICENSING.md."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h melodee_tables.h melodee_fm6.h melodee_cz1.h
                 melodee_prophet_factory.h dr_art.h dr_songs.h dr_codex.h
             PYTHON_NEEDS raqm
             VERSION ${_dr_ver})
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/core_doublerainbow.c PROPERTIES COMPILE_OPTIONS
    "-Wall;-Wextra;-Werror=array-bounds;-Wno-unused-function;-Wno-unused-parameter;-Wno-missing-field-initializers;-Wno-sign-compare;-Wno-int-to-pointer-cast;-Wno-macro-redefined;-Wno-unused-but-set-variable;-Wno-unused-but-set-parameter;-Wno-unused-variable")

# the .rfm1 (cmake/FM1Rfm1.cmake): Double Rainbow 1.1 as its release builds it, the hardware's parts left out (USB
# audio, the serial console, the update). Its licence texts are the default set: LICENSE (GPL-3.0-only), each file
# of LICENSES/ (Apache-2.0 msfa and JieLi, BSD-3 uPD933, MIT DaisySP / Rings / Fukiai, OFL Inter Tight) and
# LICENSING.md
fm1_add_rfm1(doublerainbow AUTHORS "Josh Bartlett" MEMORY_MIB 16)
