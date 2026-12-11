# SPDX-License-Identifier: GPL-3.0-only
# FLAT-20 0.4.0 by Brandon Matthews (https://github.com/thenewwazoo/FLAT-20, tag v0.5.1 = 59a21d4): a circuit-level MS-20
# model, on Dinghy. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/FLAT-20, in its host
# mode (DINGHY_HOST). platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so
# clang's -ivfsoverlay maps that path to flat20_host.c, as core_conductor.cmake does. The app is one unit,
# firmware/src/flat20.c, as tools/build.py --release 0.5.1 builds it: APP_VER "0.5.1", identity FM-1_1978 for every
# build (FM-1 board only). The headers in firmware/gen (the Terminus font, the panel art and splash from
# tools/gen_panel_art.py) are committed (NO_GEN). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Public: GPL-3.0-only; the fonts Terminus and Roboto Condensed SIL OFL 1.1. No samples: the engine is computed from
# the circuit's part values (docs/MS20-CIRCUIT.md); the 26 factory presets are the author's (flat20.c FACTORY).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_ft20 ${CMAKE_SOURCE_DIR}/cores/FLAT-20)
set(_ft20_ver 0.5.1)
set(_ft20_vfs ${CMAKE_BINARY_DIR}/dinghy/flat20_vfs.yaml)
file(WRITE ${_ft20_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_ft20}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/flat20_host.c\" } ] }\n")
fm1_add_core(flat20 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ft20}
             UNIT core_flat20.c DESC core_flat20_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "FLAT-20 by Brandon Matthews (the MS-20 circuit model ms20.h, the instrument flat20.c, the panel link, the screen's art, the logo and splash, the factory presets), built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer's shared parts by M. Geisler (genkigenki). GPL-3.0-only. Not made or endorsed by Korg, no Korg code. The fonts: Terminus (8x16) and Roboto Condensed (The Roboto Project Authors), SIL Open Font License 1.1. The full notices: the release's licences/cores/FLAT-20/ (LICENSING.md)."
             NO_GEN VERSION ${_ft20_ver} DEFINES APP_VER="${_ft20_ver}"
             INCLUDES ${_ft20}/firmware/src ${_ft20}/firmware/gen ${_ft20}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_ft20_vfs}")
if(TARGET core_flat20_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_flat20.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/flat20_host.c ${_ft20_vfs})
endif()
dinghy_core(flat20 core_flat20.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the two fonts'; Emscripten's and
# musl's are added by fm1_add_rfm1. rfm1_run plays its chord on the power-on preset (2, as the settings' default): no
# RUN_ARGS
fm1_add_rfm1(flat20 AUTHORS "Brandon Matthews"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (Roboto Condensed, the panel's lettering in {name})=assets/fonts/RobotoCondensed-OFL.txt")
