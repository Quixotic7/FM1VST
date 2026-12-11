# SPDX-License-Identifier: GPL-3.0-only
# Niagara Drift 0.4.1 (https://github.com/evanyerburgh/niagara-drift, tag v0.4.1 = e70126f; GPL-3.0-only), a FoMni fork that
# replaced the instrument with a two-drone engine: the plat glue (core-glue/plat/README.md) over the unmodified
# submodule; the drone engine (dsp/drone.c, with drone_fx.c and 0.4's drone_plaits.c and drone_strings.c) its own unit,
# as the firmware builds it (tools/build.py O2_UNITS; host/build_host.sh: -DOM_HOST -ffp-contract=off). Scaffolded by
# RFM1Manager from fomni's glue, ported by hand.
# 0.4's drones' engines (OM_PLAITS=1, build.py's default; drone_plaits.h's own default is 0): Mutable Instruments'
# Plaits and stmlib, C++ (firmware/third_party/mutable, MIT, with Niagara Drift's changes listed in LICENSING.md), and
# its C++ side, drone_plaits.cc: the twelve units build.py, host/build_host.sh and web/emu/build.sh compile, with their
# flags (C++11, no exceptions, no RTTI, no thread-safe statics, -DTEST -DPLAITS_NO_AUX -DPLAITS_TUNED, the host's
# -DOM_HOST, firmware/third_party/compat first: its freestanding <new>, <algorithm>, math.h on fastmath.h). On the
# device the engines and 0.4's strings (Rings' sympathetic strings, ported to C) run on the second core; here, as in its
# host and browser builds, inside dr_render (no job handed over: dr_pl_hand NULL, dr_st_avail 1).
set(_nd ${CMAKE_SOURCE_DIR}/cores/niagara-drift)
set(_nd_pl src/dsp/drone_plaits.cc third_party/mutable/plaits/dsp/engine/additive_engine.cc
    third_party/mutable/plaits/dsp/engine2/string_machine_engine.cc third_party/mutable/plaits/dsp/chords/chord_bank.cc
    third_party/mutable/plaits/dsp/engine/virtual_analog_engine.cc third_party/mutable/plaits/dsp/engine/swarm_engine.cc
    third_party/mutable/plaits/dsp/engine/wavetable_engine.cc third_party/mutable/plaits/dsp/engine/grain_engine.cc
    third_party/mutable/plaits/dsp/engine/noise_engine.cc third_party/mutable/plaits/resources.cc
    third_party/mutable/stmlib/dsp/units.cc third_party/mutable/stmlib/utils/random.cc)
set(_nd_pl_rel "")
foreach(_f IN LISTS _nd_pl)
    list(APPEND _nd_pl_rel ../../cores/niagara-drift/firmware/${_f})
endforeach()
fm1_add_core(niagaradrift ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_nd} UNIT core_niagaradrift.c DESC core_niagaradrift_desc.c
             EXTRA_SOURCES niagaradrift_drone.c ${_nd_pl_rel}
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h ann_words.h PYTHON_NEEDS raqm
             VERSION 0.4.1
             FLAGS -ffp-contract=off
             INCLUDES ${_nd}/firmware/src/dsp ${_nd}/firmware/src/app)
# the C++ units' own flags (native and, read by fm1_add_rfm1, the .rfm1's: after its C flags, so -std=c++11 wins)
if(TARGET core_niagaradrift_obj)
    foreach(_f IN LISTS _nd_pl)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/niagara-drift/firmware/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c++11;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-ffp-contract=off;-w;-DOM_HOST;-DOM_PLAITS=1;-DTEST;-DPLAITS_NO_AUX;-DPLAITS_TUNED;-I${_nd}/firmware/third_party/compat;-I${_nd}/firmware/third_party/mutable;-I${_nd}/firmware/src/dsp")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the firmware's own (its LICENSE,
# LICENSING.md), MPL-2.0 (LICENSES/: ota.c's update rule from felucca-bsp, 0.3's screen reader announce.c from
# fm1-base, both built in), Mutable Instruments' MIT (LICENSES/: 0.4's strings from Rings, the engines from Plaits; stmlib's
# own LICENSE), the fonts' (Barlow, the UI face; Inter Tight and IBM Plex Mono, its browser emulator's faces)
# rd1: its knob row as drawn, live labels and readouts (core_niagaradrift.c, common/rd_cols.h); 0.4's new FM-1 starts
# on P1 Niagara (drone I's Level 74, so 75 after the turn)
fm1_add_rfm1(niagaradrift WANTS rd1
             READOUT_TEST --keys none --min-rms 0 --turn K1@4450:1 --turn K4@4750:1 --settle 4900 --seconds 0.15
                          --expect-readout ctl_3_Level_=_75 --expect-readout ctl_6_Cutoff_=_61
             AUTHORS "Evan Yerburgh"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MPL-2.0 (ota.c and announce.c in {name})=LICENSES/MPL-2.0.txt"
                           "MIT (Mutable Instruments' Rings, Plaits and stmlib in {name})=LICENSES/MIT-Mutable-Instruments.txt"
                           "MIT (stmlib in {name}, firmware/third_party/mutable/stmlib/LICENSE)=firmware/third_party/mutable/stmlib/LICENSE"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the IBMPlexMono font in {name})=web/emu/fonts/IBMPlexMono-OFL.txt"
                           "OFL-1.1 (the InterTight font in {name})=web/emu/fonts/InterTight-OFL.txt"
             RUN_ARGS --tap 10)   # PLAY: the drones start stopped (ui.c: PLAY fades them in)
