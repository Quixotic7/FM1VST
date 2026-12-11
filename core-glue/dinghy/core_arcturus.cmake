# SPDX-License-Identifier: GPL-3.0-only
# Arcturus S6 1.7 by Zeptosecond DSP (https://github.com/zeptosecond-dsp/Arcturus-S6, tag v1.7 = 7b591b6): a
# self-playing wavetable instrument on Dinghy. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule
# cores/Arcturus-S6, in its host mode (DINGHY_HOST, as the author's host build). platform.c includes
# "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to
# arcturus_host.c, as core_conductor.cmake does (the same pre-0.6 Dinghy platform: no kit). The app is one unit,
# firmware/src/dinghy.c (APP_NAME "ARCTURUS S6", STORE_MAGIC "FMWT"), as tools/build.py --release 1.7 builds it
# (release.yml on the tag): APP_VER "1.7", identity FM-1_67686970 (FM1_ID: every FM-1 build). The headers
# firmware/gen/felucca_font.h and src/wt_tables.h, luts.h, tunings.h, font_chunky.h are committed (NO_GEN). The .pool
# section attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: no samples; the 12 wavetables are made by additive synthesis in tools/gen_tables.py (PPG-style in shape,
# not PPG data); font8x8_basic (Daniel Hepper, after the IBM VGA fonts) public domain, Terminus SIL OFL 1.1.
# The id is the Firmware Hub's ("arcturus").
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_arc ${CMAKE_SOURCE_DIR}/cores/Arcturus-S6)
set(_arc_ver 1.7)
set(_arc_vfs ${CMAKE_BINARY_DIR}/dinghy/arcturus_vfs.yaml)
file(WRITE ${_arc_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_arc}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/arcturus_host.c\" } ] }\n")
fm1_add_core(arcturus ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_arc}
             UNIT core_arcturus.c DESC core_arcturus_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Arcturus S6 by Zeptosecond DSP (the app: the wavetables, function generators, sample-and-holds, logic, matrices, effects and the CRT pages), built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The fonts: font8x8_basic by Daniel Hepper (after the IBM VGA fonts), public domain, and Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_arc_ver} DEFINES APP_VER="${_arc_ver}"
             INCLUDES ${_arc}/firmware/src ${_arc}/firmware/gen ${_arc}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_arc_vfs}")
if(TARGET core_arcturus_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_arcturus.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/arcturus_host.c ${_arc_vfs})
endif()
dinghy_core(arcturus core_arcturus.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the Terminus font's OFL (font8x8 is
# public domain: its notice is in LICENSING.md); Emscripten's and musl's are added by fm1_add_rfm1.
fm1_add_rfm1(arcturus AUTHORS "Zeptosecond DSP"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
