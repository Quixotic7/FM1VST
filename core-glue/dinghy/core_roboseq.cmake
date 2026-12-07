# SPDX-License-Identifier: GPL-3.0-only
# RoboSeq 0.1.2 by Joakim (https://github.com/joakimskurk/fm1roboseq, tag v0.1.2 = 07b268e): a sequencer that is a
# board game, on Dinghy. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/fm1roboseq, in
# its host mode (DINGHY_HOST, as the author's host and browser builds). platform.c includes "../../tests/host.c" by a
# relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to roboseq_host.c, as
# core_conductor.cmake does. The app is one unit, firmware/src/roboseq.c with its rs_*.c, as tools/build.py --release
# 0.1.2 builds it: APP_VER "0.1.2", identity FM-1_7626737 (PRODUCT, every build and release; FM-1 board only). The
# headers (firmware/gen/felucca_font.h, the art and mix tables in firmware/src) are committed (NO_GEN). The .pool
# section attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Public: GPL-3.0-only; the font Terminus SIL OFL 1.1. The robots, splash and tiles are its own (tools/art/), the mix
# tables measured from its own browser version (Tone.js, tools/tone-ref/). No samples.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_rsq ${CMAKE_SOURCE_DIR}/cores/fm1roboseq)
set(_rsq_ver 0.1.2)
set(_rsq_vfs ${CMAKE_BINARY_DIR}/dinghy/roboseq_vfs.yaml)
file(WRITE ${_rsq_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_rsq}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/roboseq_host.c\" } ] }\n")
fm1_add_core(roboseq ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_rsq}
             UNIT core_roboseq.c DESC core_roboseq_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "RoboSeq by Joakim (joakimskurk) (the game, its two engines, the lead, the battle, the screens and the logo), built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer's shared parts by M. Geisler (genkigenki). GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's licences/cores/fm1roboseq/ (LICENSING.md)."
             NO_GEN VERSION ${_rsq_ver} DEFINES APP_VER="${_rsq_ver}"
             INCLUDES ${_rsq}/firmware/src ${_rsq}/firmware/gen ${_rsq}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_rsq_vfs}")
if(TARGET core_roboseq_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_roboseq.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/roboseq_host.c ${_rsq_vfs})
endif()
dinghy_core(roboseq core_roboseq.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and Terminus'; Emscripten's and musl's
# are added by fm1_add_rfm1. It boots to its board, stopped: rfm1_run presses PLAY (the default song)
fm1_add_rfm1(roboseq AUTHORS "Joakim (joakimskurk)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --press PLAY@3000)
