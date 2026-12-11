# SPDX-License-Identifier: GPL-3.0-only
# GATOR 0.6 by ivanvoid (https://github.com/npi3pak/fm1-gator, tag v0.6 = 92f923e): a monophonic macro-oscillator on
# Plaits' DSP, on Felucca's platform cut down from ORBIT 0.6.0. Not a Dinghy firmware: its own small app API
# (firmware/sys/fw.h) under fw.c's unity build. The glue is the Dinghy family's runtime (dinghy_pre.h / dinghy_glue.h:
# a coroutine main loop, the panel, the fifo, the managers' SysEx) over the firmware's own host simulator's pieces
# (host/host_hal.h, firmware/sys, the app), as host/sim.c (FW_HOST) builds them; see core_gator.c.
#
# The units: core_gator.c (the C side, -w) and the C++ engine as tools/build.py's cxx_sources(False) lists it: the
# app's macro.cc and every .cc of third_party/eurorack/plaits and stmlib (third_party.txt), with the device's C++
# flags (tools/build.py CXXFLAGS: -std=gnu++11 -DTEST -fno-exceptions -fno-rtti -fno-threadsafe-statics -nostdinc++
# and the firmware's own C++ headers, firmware/cxx: <algorithm>'s insertion sort, <cmath>, placement <new>; the .rfm1
# links no C++ library) less the CPU's (-mcpu=r3 -mfprev1), FW_HOST as tools/sim.py's (no .pool section). Not
# firmware/cxx/runtime.cc (the target's new / delete and C++ ABI stubs: nothing here calls them).
# The rate: FW_FS48=0, the firmware's 44.1 kHz build (core_gator.c "the rate"), for every unit (Plaits' dsp.h).
# The generate step: tools/build.py generate() after set_fs('44'): felucca_font.h (Terminus, gen_font.py),
# fw_tables.h (gen_tables.py 44), fw_logo.h (the app's logo.png, gen_logo.py), Pillow.
# Compiled in: Plaits and stmlib (Emilie Gillet, MIT; the 6-op FM models' three DX7 banks and the speech model's
# LPC words are Plaits' own resources.cc), the Terminus font (OFL-1.1), GATOR's logo (its own, GPL). No samples.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_gt ${CMAKE_SOURCE_DIR}/cores/fm1-gator)
set(_gt_ver 0.6)
if(NOT EXISTS ${_gt}/firmware/apps/gator/app.c)
    message(FATAL_ERROR "gator core: ${_gt} is empty: run git submodule update --init cores/fm1-gator")
endif()
# the C++ units (glue dir relative), in cxx_sources' order
file(GLOB _gt_cc_app RELATIVE ${_gt} ${_gt}/firmware/apps/gator/*.cc)
file(GLOB_RECURSE _gt_cc_plaits RELATIVE ${_gt} ${_gt}/third_party/eurorack/plaits/*.cc)
file(GLOB_RECURSE _gt_cc_stmlib RELATIVE ${_gt} ${_gt}/third_party/eurorack/stmlib/*.cc)
list(SORT _gt_cc_plaits)
list(SORT _gt_cc_stmlib)
set(_gt_cc ${_gt_cc_app} ${_gt_cc_plaits} ${_gt_cc_stmlib})
list(TRANSFORM _gt_cc PREPEND ../../cores/fm1-gator/)
fm1_add_core(gator ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gt}
             UNIT core_gator.c DESC core_gator_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             EXTRA_SOURCES ${_gt_cc}
             CREDITS "GATOR by ivanvoid (npi3pak): the app (the 24 models' pages, the mod matrix, the LFOs, the envelope, the low-pass gate, DRONE, the presets, the screen) and its logo, GPL-3.0-only. On Felucca's platform by Leo Kuroshita (Hügelton Instruments), through SLOOP by isod89 and ORBIT by dspaudio, GPL-3.0-only. The synthesis: Plaits and stmlib by Emilie Gillet (MIT), inspired by Mutable Instruments Plaits, not affiliated with or endorsed by Mutable Instruments. The interrupt's acknowledge order after ChoralRoot by Quixotic7. The font Terminus by Dimitar Toshkov Zhekov, SIL Open Font License 1.1. The full notices: the release's LICENSING.md and LICENSES/."
             GEN felucca_font.h fw_tables.h fw_logo.h
             GEN_PYTHON "[__import__('build').set_fs('44'), __import__('build').generate()]"
             VERSION ${_gt_ver}
             DEFINES FW_HOST=1 FW_FS48=0
             INCLUDES ${_gt}/host ${_gt}/firmware/sys ${_gt}/firmware/apps/gator ${CMAKE_CURRENT_LIST_DIR})
if(TARGET core_gator_obj)
    # the C++ units as tools/build.py compiles them (their warnings off; native and, read by fm1_add_rfm1, the .rfm1's:
    # after its C flags, so -std=gnu++11 wins)
    set(_gt_cxx_opts "-std=gnu++11;-DTEST;-fno-math-errno;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-fno-use-cxa-atexit;-nostdinc++;-w;-I${_gt}/firmware/cxx;-I${_gt}/third_party/eurorack;-I${_gt}/firmware/apps/gator;-I${_gt}/firmware/sys")
    foreach(_f IN LISTS _gt_cc)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES COMPILE_OPTIONS "${_gt_cxx_opts}")
    endforeach()
endif()
dinghy_core(gator core_gator.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify. The
# licence texts: its GPL, its LICENSING.md, Plaits' and stmlib's MIT, the Terminus font's OFL. No RUN_ARGS: the keys
# play the voice at power-on (TRIG mode).
fm1_add_rfm1(gator AUTHORS "ivanvoid"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (Plaits and stmlib in {name})=LICENSES/MIT-Plaits-stmlib.txt"
                           "OFL-1.1 (the Terminus font in {name})=LICENSES/OFL-Terminus.txt")
