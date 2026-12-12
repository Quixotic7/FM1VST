# SPDX-License-Identifier: GPL-3.0-only
# Sillon 2.0.1 (https://github.com/gtredlink/sillon, tag v2.0.1 = d018b4b; GPL-3.0-only), gtredlink's generative
# ambient / lo-fi / cinematic firmware built on Niagara Drift (a FoMni fork): the plat glue (core-glue/plat/README.md)
# over the unmodified submodule, after core_niagaradrift.cmake. The drone engine (dsp/drone.c, with drone_fx.c,
# drone_plaits.c, drone_strings.c and Sillon's own sillon.c) its own unit, as the firmware builds it (tools/build.py
# O2_UNITS, -DOM_NO_STRINGS=1: Sillon's Live FX replace the strings). The drones' engines (OM_PLAITS=1, build.py's
# default): Mutable Instruments' Plaits and stmlib, C++ (firmware/third_party/mutable, MIT), and drone_plaits.cc: the
# twelve units build.py compiles, with their flags (C++11, no exceptions, no RTTI, no thread-safe statics, -DTEST
# -DPLAITS_NO_AUX -DPLAITS_TUNED, firmware/third_party/compat first) plus the host's -DOM_HOST. On the device the
# engines run on the second core; here, as in the host builds, inside dr_render.
set(_sl ${CMAKE_SOURCE_DIR}/cores/sillon)
set(_sl_pl src/dsp/drone_plaits.cc third_party/mutable/plaits/dsp/engine/additive_engine.cc
    third_party/mutable/plaits/dsp/engine2/string_machine_engine.cc third_party/mutable/plaits/dsp/chords/chord_bank.cc
    third_party/mutable/plaits/dsp/engine/virtual_analog_engine.cc third_party/mutable/plaits/dsp/engine/swarm_engine.cc
    third_party/mutable/plaits/dsp/engine/wavetable_engine.cc third_party/mutable/plaits/dsp/engine/grain_engine.cc
    third_party/mutable/plaits/dsp/engine/noise_engine.cc third_party/mutable/plaits/resources.cc
    third_party/mutable/stmlib/dsp/units.cc third_party/mutable/stmlib/utils/random.cc)
set(_sl_pl_rel "")
foreach(_f IN LISTS _sl_pl)
    list(APPEND _sl_pl_rel ../../cores/sillon/firmware/${_f})
endforeach()
fm1_add_core(sillon ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sl} UNIT core_sillon.c DESC core_sillon_desc.c
             EXTRA_SOURCES sillon_drone.c ${_sl_pl_rel}
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "Sillon by gtredlink, built on Niagara Drift by Evan Yerburgh, itself from FoMni and X0X by Charles Vestal and Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. Key pressure from MONK-1 and Velo (Charles Vestal). The delay and reverb designed after ChoralRoot (Quixotic7). Plaits, Rings and stmlib by Emilie Gillet (Mutable Instruments), MIT. Speed-ups after JamesOS (aarongrando). The safe restore, the screen reader and the update rule from fm1-base and felucca-bsp (Charles Vestal), MPL-2.0. Font Barlow Semi Condensed (SIL OFL 1.1)."
             GEN felucca_font.h ann_words.h PYTHON_NEEDS raqm
             VERSION 2.0.1
             FLAGS -ffp-contract=off
             INCLUDES ${_sl}/firmware/src/dsp ${_sl}/firmware/src/app)
# the C++ units' own flags (native and, read by fm1_add_rfm1, the .rfm1's: after its C flags, so -std=c++11 wins)
if(TARGET core_sillon_obj)
    foreach(_f IN LISTS _sl_pl)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/sillon/firmware/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c++11;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-ffp-contract=off;-w;-DOM_HOST;-DOM_PLAITS=1;-DOM_NO_STRINGS=1;-DTEST;-DPLAITS_NO_AUX;-DPLAITS_TUNED;-I${_sl}/firmware/third_party/compat;-I${_sl}/firmware/third_party/mutable;-I${_sl}/firmware/src/dsp")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the firmware's own (its LICENSE,
# LICENSING.md), MPL-2.0 (LICENSES/: ota.c's update rule, restore_core.c, announce.c, the second core's files, built
# in), Mutable Instruments' MIT (LICENSES/: Rings, Plaits; stmlib's own LICENSE), the UI font's OFL
fm1_add_rfm1(sillon AUTHORS "gtredlink" "Evan Yerburgh (Niagara Drift)" "Charles Vestal (FoMni)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MPL-2.0 (the fm1-base and felucca-bsp files in {name})=LICENSES/MPL-2.0.txt"
                           "MIT (Mutable Instruments' Rings, Plaits and stmlib in {name})=LICENSES/MIT-Mutable-Instruments.txt"
                           "MIT (stmlib in {name}, firmware/third_party/mutable/stmlib/LICENSE)=firmware/third_party/mutable/stmlib/LICENSE"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --tap 10)   # PLAY: the drones start stopped (ui.c: PLAY fades them in)
