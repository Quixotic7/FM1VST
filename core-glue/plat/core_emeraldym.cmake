# SPDX-License-Identifier: GPL-3.0-only
# Emerald YM 1.0.12 by Caspius Labs (github.com/caspiuslabs/emerald-ym, tag v1.0.12 = 2e4bf3b, the release "Emerald YM
# 1.0.12"): generative 16-bit music, a YM2612 (ymfm, Aaron Giles) with DAC drums and a Sega-style PSG, on DUB-1's
# platform (sbegueria, itself AMB-1's on Felucca's layer: the plat layout). The device build (tools/build.py: -DEN_YM2612=1)
# replaces DUB-1's app with its own (firmware/src/ym/: the boot, the main loop, the UI, the settings); the repository's
# host simulator and browser emulator (host/amb_host.c, web/emu) still build DUB-1's leftover app and are NOT Emerald
# YM. So the unit (core_emeraldym.c) is the plat glue over the device's EN_YM2612 path: gfx.c, libc.c's string helpers,
# plat.h, storage.c, ym_prelude.c (panel.c, the settings, the MIDI mode, the UI, the LEDs), ym/main.c's render and MIDI
# out, ym_loop.c's ym_midi.c (USB MIDI in, the status SysEx), with ym_loop.c's fm1_main redone as plat_glue.h's passes.
# The engine is C++ (build.py O2_UNITS: ym/ym_engine.cpp and ymfm's opn, adpcm, ssg), compiled as the device compiles
# it: C++14, no exceptions, no RTTI, no thread-safe statics, YMFM_FREESTANDING (its ym_compat.h adapters).
# Generate: tools/build.py generate() writes felucca_font.h (gen_font.py: Barlow Semi Condensed, OFL) and ann_words.h
# (gen_words.py; the EN_YM2612 build has no screen reader, the header is unused)
set(_emeraldym ${CMAKE_SOURCE_DIR}/cores/Emerald-YM)
set(_emeraldym_ver 1.0.12)
set(_emeraldym_cxx ../../cores/Emerald-YM/firmware/src/ym/ymfm/ymfm_opn.cpp
                   ../../cores/Emerald-YM/firmware/src/ym/ymfm/ymfm_adpcm.cpp
                   ../../cores/Emerald-YM/firmware/src/ym/ymfm/ymfm_ssg.cpp)
fm1_add_core(emeraldym ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_emeraldym} UNIT core_emeraldym.c
             DESC core_emeraldym_desc.c
             EXTRA_SOURCES emeraldym_engine.cpp ${_emeraldym_cxx}
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h ann_words.h PYTHON_NEEDS raqm
             VERSION ${_emeraldym_ver}
             FLAGS -ffp-contract=off
             DEFINES EN_YM2612=1
             CREDITS "Emerald YM by Caspius Labs (Emerald Circuit contributors), on DUB-1 by Santiago Beguería, AMB-1 by Charles Vestal and Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X and FoMni. The YM2612 and SSG emulation: ymfm by Aaron Giles (BSD-3-Clause). The sequencer, the engine, the PSG and the effects: MIT. Fonts: Barlow, Terminus (OFL-1.1)."
             INCLUDES ${_emeraldym}/firmware/src/ym ${_emeraldym}/firmware/src/app)
# the C++ units' own flags (native and, read by fm1_add_rfm1, the .rfm1's), as build.py's O2_UNITS
if(TARGET core_emeraldym_obj)
    foreach(_f emeraldym_engine.cpp ${_emeraldym_cxx})
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c++14;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-fno-use-cxa-atexit;-ffp-contract=off;-w;-DYMFM_FREESTANDING=1;-DEN_YM2612=1;-DNDEBUG;-I${_emeraldym}/firmware/src/ym")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, LICENSING.md, the MIT
# grant of the Emerald parts, ymfm's BSD-3-Clause and the fonts' OFL. Power-on is paused (the device's too: yplaying
# 0): the run test presses PLAY after the boot animation (1.1 s)
fm1_add_rfm1(emeraldym AUTHORS "Caspius Labs"
             RUN_ARGS --press PLAY@1500
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the Emerald YM engine, sequencer, PSG and effects)=LICENSE-emerald.txt"
                           "BSD-3-Clause (ymfm, Aaron Giles)=firmware/src/ym/ymfm/LICENSE"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
