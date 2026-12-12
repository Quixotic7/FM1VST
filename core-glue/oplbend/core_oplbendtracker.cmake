# SPDX-License-Identifier: GPL-3.0-only
# OPLBend Tracker 0.4.1 (https://github.com/AudrenThibault/OPLBend-Tracker, tag 0.4.1 = 03cc8af): Audren's LSDJ-style
# tracker on an OPL3-style FM engine, with circuit-bending FX, a drum machine and a looper, on Felucca's hardware
# layer. Its own glue folder (core-glue/oplbend): the firmware has no browser unit; its host build is the VST
# plugin's library (plugin/CMakeLists.txt fm1_native: firmware/src/tracker.c, md_replayer.c, main.cpp, md_audio.cpp
# with FM1_HOST, the plugin's defines and include paths, the HAL plugin/native/hal), built here the same way with
# this folder's fm1_host.c in place of the plugin's (pthreads: a coroutine here), in units of their own
# (oplbend_*.c / .cpp, which force-include oplbend_rename.h: the firmware's own C library under other names).
# core_oplbendtracker.c is the ABI. With FM1_HOST the unit also builds the plugin's second OPL3, Nuked OPL3
# (firmware/nuked, LGPL-2.1-or-later), off unless chosen (opl3_nuked_on 0: the FM-1's own engine plays).
# GEN: build.py generate()'s headers with the release's version (build.py --release 0.4.1: VERSION v0.4.1, the splash
# says V0.4.1 and the build's date): tk_tables.h, fm1_rom.h (songs/ is empty: no songs built in), fm1_presets.h
# (Amber OPL3 Tracker's presets and the 486 instrument files of AdLib Tracker II, presets/at2), the CIRCUIT BENDING
# GIFs (tools/anims.py, drawn there), fm1_dpad.h and fm1_splash.h.
set(_obt ${CMAKE_SOURCE_DIR}/cores/OPLBend-Tracker)
set(_obt_ver 0.4.1)
set(_obt_fw ${_obt}/firmware)
fm1_add_core(oplbendtracker ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_obt} UNIT core_oplbendtracker.c
             GATED "six of the author's files say All rights reserved against the repository's GPL-3.0, and it compiles in AdLib Tracker II's instrument files of unstated origin"
             DESC core_oplbendtracker_desc.c
             EXTRA_SOURCES oplbend_fw.c oplbend_replayer.c oplbend_amber_main.cpp oplbend_amber_audio.cpp
             FAMILY oplbend LICENSE GPL-3.0-only
             CREDITS "OPLBend Tracker by Audren (Audren Thibault), GPL-3.0. Built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The looper's free take adapted from SLOOP by isod89 (GPL-3.0). The .A2M format and the instrument presets from AdLib Tracker II by subz3ro (GPL-3.0-or-later, as its source states). Nuked OPL3 by Nuke.YKT, LGPL-2.1-or-later. The splash and pad pictures' text: IBM Plex Mono (SIL OFL 1.1)."
             GEN tk_tables.h fm1_rom.h fm1_presets.h fm1_gifs.h fm1_dpad.h fm1_splash.h
             GEN_PYTHON "(setattr(__import__('build'), 'VERSION', 'v${_obt_ver}'), __import__('build').generate())"
             VERSION ${_obt_ver})
if(TARGET core_oplbendtracker_obj)
    # the plugin's fm1_native options (plugin/CMakeLists.txt); the release's identity and version: oplbend_fw.c
    set(_obt_opt -w -include ${CMAKE_CURRENT_LIST_DIR}/oplbend_rename.h
                 -DFM1_HOST -DFM1 -DARM9 -D__NDS__ -DMD_ZOOM=100 -DMD_PCM_BANK_BYTES=8192 -D_FORTIFY_SOURCE=0
                 -I${_obt}/plugin/native/hal -I${CMAKE_CURRENT_LIST_DIR}
                 -I${_obt_fw}/compat -I${_obt_fw}/amber -I${_obt_fw}/amber/import -I${_obt_fw}/amber/include
                 -I${_obt_fw}/amber/moteur -I${_obt_fw}/src -I${_obt}/build/gen
                 -iquote${_obt_fw}/amber/include -iquote${_obt_fw}/amber/moteur)
    set(_obt_c ${_obt_opt})
    set(_obt_cxx ${_obt_opt} -std=c++17 -fno-exceptions -fno-rtti -fno-threadsafe-statics)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/oplbend_fw.c ${CMAKE_CURRENT_LIST_DIR}/oplbend_replayer.c
                                PROPERTIES COMPILE_OPTIONS "${_obt_c}")
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/oplbend_amber_main.cpp
                                ${CMAKE_CURRENT_LIST_DIR}/oplbend_amber_audio.cpp
                                PROPERTIES COMPILE_OPTIONS "${_obt_cxx}")
endif()
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL, Felucca's licensing notes
# (web/LICENSING-felucca.md), Nuked OPL3's LGPL-2.1 and IBM Plex Mono's OFL (rasterised into the splash and the
# D-PAD picture). Not the JieLi SDK's Apache-2.0 (device packages only).
fm1_add_rfm1(oplbendtracker AUTHORS "Audren" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             HOSTED_DESPITE_GATE "unclear licence (All rights reserved files, AT2 banks): built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "GPL-3.0 ({name})=LICENSE"
                           "Felucca's licensing ({name})=web/LICENSING-felucca.md"
                           "LGPL-2.1-or-later (Nuked OPL3 in {name})=LICENSES/LGPL-2.1-or-later.txt"
                           "OFL-1.1 (IBM Plex Mono in {name})=LICENSES/OFL-IBMPlexMono.txt")
