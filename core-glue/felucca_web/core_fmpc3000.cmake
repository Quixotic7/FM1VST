# SPDX-License-Identifier: GPL-3.0-only
# FMPC3000 0.1.1 (https://github.com/jazzyrhythmer/fmpc3000, tag drum-v0.1.1 = 8acdf4f): Jazzy Rhythmer's four-sample
# chop sampler with MPC3000-style swing, a fork of DEADACTIVE's Hortator (its 1.0.1), on Felucca.
# Not Felucca's web/emu/felucca_web.c (FMPC3000 has none, so not fw_core.h either): the simulator its tests use,
# tests/sim_core.c over tests/sim_host.h, unmodified, driven by core_fmpc3000.c (after core_freitakt.c, another
# Hortator fork), which adds main.c's and felucca.c's own parts the simulator leaves out (the boot with the start
# screen, TIMER5's MIDI out, the web editor). Built as tools/build_sim.sh builds it: build.py generate()'s headers
# (felucca_font.h, felucca_tables.h: FMPC3000 has no built-in samples, so no felucca_samples.h), and sim_keymap.h:
# hal/fm1_input.h's FM1_KEYMAP, which build_sim.sh cuts out with awk, here the same lines in the same GEN_PYTHON
# expression (chr(59) is the ';' of '};', a CMake list separator), firmware/src and tests on the include path, and
# FELUCCA_VERSION "DRUM-<VERSION.txt>" (tools/version.py firmware_string: what build.py gives the release's package;
# its workflow builds without --release). The simulator's other defines (SIM_HOST, FELUCCA_FLASH 1, FELUCCA_OTA 0,
# FELUCCA_CDC 0) are in sim_host.h. The plain package, not the Bluetooth one (FELUCCA_BLE 0).
# Hortator's gate (the MACHINEDRUM preset bank) is not here: FMPC3000 removed preset_bank.h, presets.c and the
# Hügelton / CC0 sample kits (no samples are compiled in; the user loads four from the web editor).
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_fpc ${CMAKE_SOURCE_DIR}/cores/fmpc3000)
set(_fpc_ver 0.1.1)
fm1_add_core(fmpc3000 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fpc} UNIT core_fmpc3000.c
             DESC core_fmpc3000_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "FMPC3000 by Jazzy Rhythmer, a fork of Hortator by DEADACTIVE, built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Ported in: Grids by Emilie Gillet (Mutable Instruments), GPL-3.0-or-later. Streams, Plaits and stmlib by Emilie Gillet (Mutable Instruments), MIT. DaisySP (Electrosmith, Emilie Gillet), MIT. The screen's pixel fonts are drawn by hand for Hortator (GPL-3.0-only). No built-in samples: the four sample slots are filled from the web editor. MPC3000 is a name of its maker and Machinedrum of Elektron, and FMPC3000 is affiliated with neither."
             CREDITS_FILES LICENSES/MIT-Mutable-Instruments.txt LICENSES/MIT-DaisySP.txt
             GEN felucca_font.h felucca_tables.h sim_keymap.h
             GEN_PYTHON "(__import__('build').generate(), __import__('pathlib').Path('build/gen/sim_keymap.h').write_text(__import__('re').search(r'(?m)^.*static const int8_t FM1_KEYMAP(?s:.*?)^}' + chr(59), open('firmware/hal/fm1_input.h').read()).group(0) + chr(10)))"
             VERSION ${_fpc_ver}
             INCLUDES ${_fpc}/tests
             DEFINES FELUCCA_VERSION="DRUM-${_fpc_ver}")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md's table): the GPL (FMPC3000, Hortator, Felucca, the Grids port), LICENSING.md, the MIT ports
# (Streams / Plaits / stmlib, DaisySP). Not the JieLi SDK's Apache-2.0 (device packages only), jl-uboot-tool (the
# recovery tool), Terminus (the web page's typeface), the Unifraktur faces (a boot-screen study in tools/) or Fukiai
# (the web editor): none is in the firmware. RUN_ARGS: a fresh FMPC3000 has no sounds (empty sample slots), so the
# run first uploads test samples through the web editor's own protocol, as a user does (tests/fixtures/fmpc3000:
# synthesised hits, made by make_samples.mjs with the editor's codec), then HOME: the HOME screen's white keys are
# the selected track's pads (TRACKS, where the power-on lands, has the steps on the keys).
fm1_add_rfm1(fmpc3000 AUTHORS "Jazzy Rhythmer" "DEADACTIVE (Hortator)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (Mutable Instruments' Streams, Plaits and stmlib in {name})=LICENSES/MIT-Mutable-Instruments.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
             RUN_ARGS --sysex ${CMAKE_SOURCE_DIR}/tests/fixtures/fmpc3000/samples.syx --tap 6)   # HOME
