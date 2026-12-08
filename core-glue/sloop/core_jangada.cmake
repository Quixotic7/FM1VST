# SPDX-License-Identifier: GPL-3.0-only
# Jangada 1.0.1 (https://github.com/zednaked/jangada, tag v1.0.1 = 46e6c2c), by zednaked: a dark, industrial,
# Brazilian multi-engine synth, four tracks, a mod matrix and latched drones. A Felucca 1.0.x fork that carries much
# of SLOOP 2.2..2.5 (layers, punch-in effects, the master bus, the autosave, the second core after X0X), with no
# emulator of its own (its web Studio runs only the DSP): the SLOOP family's glue, the device's own unity unit
# firmware/src/felucca.c's include list in jangada_firmware.h (its HAL headers read as sloop_hal.h, unchanged, and
# jangada_hal.h), main.c's power-on and loop in jangada_fw.c, sloop_core.c's panel glue in core_jangada.c.
# Built as tools/build.py builds the release (./build.sh --release 1.0.1): FELUCCA_ID FM-1_910, FELUCCA_VERSION
# "1.0.1", FELUCCA_DATE the tag commit's (core_jangada.c); the generated headers are build.py generate()'s.
# Not gated: the compiled-in drum sounds of gen_waves.py (the Hugelton Sample Pack) are the Felucca Assets that
# LICENSING.md's GPL section 7 permission covers, as in Felucca itself; the parameter icons are the Fukiai font's
# (MIT), not SLOOP's icon atlas; the PERC kit is Versilian Studios' VCSL (CC0).
set(_jng ${CMAKE_SOURCE_DIR}/cores/jangada)
set(_jng_ver 1.0.1)
fm1_add_core(jangada ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_jng} UNIT core_jangada.c
             DESC core_jangada_desc.c FAMILY sloop LICENSE GPL-3.0-only
             CREDITS "Jangada by zednaked, GPL-3.0-only, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), with code from SLOOP (isod89), Felucca [Salt] (Chance Roth), X0X (Charles Vestal) and Melodee (Kerem Kilic). The FM6 core after msfa (Google) and Dexed (Apache-2.0). PHYS after DaisySP (Electrosmith) and Rings (Emilie Gillet, MIT). The drum sounds: the Hügelton Sample Pack (Felucca's assets, under LICENSING.md's GPL section 7 permission). The PERC kit: Versilian Studios VCSL (CC0). Type: Inter Tight (SIL OFL 1.1), the Fukiai icon font (Hügelton Instruments, MIT)."
             GEN ui_fonts.h ui_icons.h ui_palettes.h felucca_tables.h felucca_samples.h felucca_drumkits.h
                 felucca_fm6.h
             PYTHON_NEEDS numpy
             VERSION ${_jng_ver})
# the .rfm1 (cmake/FM1Rfm1.cmake; docs/RFM1.md): its GPL and LICENSING.md (the Felucca Assets' permission and the
# third-party table), msfa's Apache-2.0, DaisySP's and Rings' MIT, Inter Tight's OFL and the Fukiai font's MIT (both
# rasterised into the screen), the VCSL samples' CC0 attribution. Not the Terminus font (only the README banner) nor
# the JieLi SDK's files (device packages only).
fm1_add_rfm1(jangada
             AUTHORS "zednaked" MEMORY_MIB 16
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "OFL-1.1 (the Inter Tight font in {name})=LICENSES/OFL-InterTight.txt"
                           "MIT (the Fukiai icon font in {name})=LICENSES/MIT-Fukiai.txt"
                           "CC0-1.0 (the VCSL samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
