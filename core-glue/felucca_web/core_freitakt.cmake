# SPDX-License-Identifier: GPL-3.0-only
# FREITAKT 1.0.3 (https://github.com/StripedBear/freitakt, tag v1.0.3 = 34f2c79): StripedBear's six-track groovebox, a
# fork of DEADACTIVE's Hortator (its 1.0.1), on Felucca.
# Not Felucca's web/emu/felucca_web.c (FREITAKT has none, so not fw_core.h either): the simulator its tests use,
# tests/sim_core.c over tests/sim_host.h, unmodified, driven by core_freitakt.c, which adds main.c's and felucca.c's
# own parts the simulator leaves out (the boot with the splash, TIMER5's MIDI out, the web editor). Built as
# tools/build_sim.sh builds it: build.py generate()'s headers, and sim_keymap.h: hal/fm1_input.h's FM1_KEYMAP, which
# build_sim.sh cuts out with awk, here the same lines in the same GEN_PYTHON expression (chr(59) is the ';' of '};',
# a CMake list separator), firmware/src and tests on the include path, and FELUCCA_VERSION "DRUM-<VERSION.txt>"
# (tools/version.py firmware_string: build.py's own default, FREITAKT kept the prefix). The simulator's other defines
# (SIM_HOST, FELUCCA_FLASH 1, FELUCCA_OTA 0, FELUCCA_CDC 0) are in sim_host.h. build.py's default build:
# no Bluetooth (FELUCCA_BLE 0, felucca.c; the repository does not say if the release's package was built with it).
#
# GATED (CORES-PLAN.md 6): the MACHINEDRUM preset bank (firmware/src/preset_bank.h PRE_FACTORY, its first 55 entries:
# "the Machinedrum voices' factory-kit sounds"; from tools/presets.json) holds settings read from the factory kits of
# Elektron's Machinedrum (CHANGELOG.md: "55 presets read from the Machinedrum's factory kits"), taken over from
# Hortator, with no permission given and no build switch to leave them out. They are knob values under new names: no
# Elektron samples or code. The owner's call (2026-11-29): built as the author ships it, hosted only.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_frt ${CMAKE_SOURCE_DIR}/cores/freitakt)
set(_frt_ver 1.0.3)
fm1_add_core(freitakt ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_frt} UNIT core_freitakt.c
             DESC core_freitakt_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in 55 presets read from the factory kits of Elektron's Machinedrum (preset_bank.h, the MACHINEDRUM bank, taken over from Hortator) of unverified rights, no build switch to leave them out"
             CREDITS "FREITAKT by StripedBear, a fork of Hortator by DEADACTIVE, built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Ported in: Streams, Plaits and stmlib by Emilie Gillet (Mutable Instruments), MIT. DaisySP (Electrosmith, Emilie Gillet), MIT. The SAMPL machine's kit: Felucca's own drum sounds (tools/gen_waves.py, the Hügelton Sample Pack: Copyright (C) 2026 Hügelton Instruments, all rights reserved, combined under the section 7 permission of LICENSING.md) and hand percussion from Versilian Studios' VCSL (CC0 1.0). The screen's pixel fonts are drawn by hand for Hortator (GPL-3.0-only). The MACHINEDRUM preset bank: settings read from the Machinedrum's factory kits. Machinedrum and Model:Cycles are names of Elektron, and FREITAKT is not affiliated with Elektron."
             CREDITS_FILES LICENSES/MIT-Mutable-Instruments.txt LICENSES/MIT-DaisySP.txt
             GEN felucca_font.h felucca_tables.h felucca_samples.h felucca_seek.h sim_keymap.h
             GEN_PYTHON "(__import__('build').generate(), __import__('pathlib').Path('build/gen/sim_keymap.h').write_text(__import__('re').search(r'(?m)^.*static const int8_t FM1_KEYMAP(?s:.*?)^}' + chr(59), open('firmware/hal/fm1_input.h').read()).group(0) + chr(10)))"
             VERSION ${_frt_ver}
             INCLUDES ${_frt}/tests
             DEFINES FELUCCA_VERSION="DRUM-${_frt_ver}")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md's table): the GPL (FREITAKT, Hortator, Felucca), LICENSING.md (with its section 7 permission for the
# Hügelton Sample Pack in felucca_samples.h), the MIT ports (Streams / Plaits / stmlib, DaisySP) and the CC0 samples'
# provenance. Not the JieLi SDK's Apache-2.0 (device packages only), jl-uboot-tool (the recovery tool), Terminus (the
# web page's typeface), the Unifraktur faces (a boot-screen study in tools/) or Fukiai (the web editor): none is in
# the firmware. RUN_ARGS: a first power-on has empty patterns, so PLAY alone is silent: rfm1_run's chord plays the
# selected track, KEYS being on at power-on
fm1_add_rfm1(freitakt AUTHORS "StripedBear" "DEADACTIVE (Hortator)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             HOSTED_DESPITE_GATE "55 presets read from the Machinedrum's factory kits are compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-11-29"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (Mutable Instruments' Streams, Plaits and stmlib in {name})=LICENSES/MIT-Mutable-Instruments.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt")
