# SPDX-License-Identifier: GPL-3.0-only
# REDOUTABLE 0.4.2 by GT RedLink (https://github.com/gtredlink/redoutable, tag v0.4.2 = 69674f1; GPL-3.0-only): a
# live-coding groovebox ("Strudel by blocks": 8 tracks, a 12-block chain, 64 voices, 72 genre packs, scenes and a song
# arranger) on Felucca's platform, the plat layout (app/plat.h from X0X's, MONK-1's key sensing). The plat glue
# (core-glue/plat/README.md) over the unmodified submodule, modelled on Niagara Drift's (the same HAL additions); the
# synth (dsp/synth.c) its own unit and the cycle engine C++11 (core/*.cc), as tools/build.py builds them (-O2; C++:
# -std=c++11, no exceptions, no RTTI, no thread-safe statics; host/build_host.sh and web/emu/build.sh add -DOM_HOST).
# Generate: tools/build.py generate() writes felucca_font.h (gen_font.py: Barlow Semi Condensed, OFL). The version and
# identity: build.py's VERSION 0.4.2 and PRODUCT FM-1_4700402 (core_redoutable.c).
set(_red ${CMAKE_SOURCE_DIR}/cores/redoutable)
set(_red_ver 0.4.2)
set(_red_cxx ../../cores/redoutable/core/blocks.cc ../../cores/redoutable/core/engine.cc
             ../../cores/redoutable/core/pattern_compress.cc ../../cores/redoutable/core/pattern_tree.cc)
fm1_add_core(redoutable ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_red} UNIT core_redoutable.c DESC core_redoutable_desc.c
             EXTRA_SOURCES redoutable_synth.c ${_red_cxx}
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h PYTHON_NEEDS raqm
             VERSION ${_red_ver}
             FLAGS -ffp-contract=off
             CREDITS "REDOUTABLE by GT RedLink (gtredlink), on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through fm1-base and fm1-build. DSP guardrails from Sillage (gtredlink). Inspired by Strudel, TidalCycles, Sonic Pi, FoxDot, Chrome Music Lab and Loopmaster (no code reused). Font: Barlow Semi Condensed (OFL-1.1)."
             INCLUDES ${_red}/firmware/src/dsp ${_red}/firmware/src/app ${_red}/core)
# the C++ units' own flags (native and, read by fm1_add_rfm1, the .rfm1's: after its C flags, so -std=c++11 wins)
if(TARGET core_redoutable_obj)
    foreach(_f IN LISTS _red_cxx)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c++11;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-ffp-contract=off;-w;-DOM_HOST;-I${_red}/core")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md and the
# Barlow font's OFL. RUN_ARGS: it boots silent on the blank INIT pack (as the device): ALGO on HOME loads the first
# pack (CLUB / CYBER, 124 BPM), PLAY starts it; no chord (the black keys pick scenes, the left white ones tracks)
fm1_add_rfm1(redoutable AUTHORS "GT RedLink"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --keys none --turn ALGO@1000:1 --press PLAY@1500)
