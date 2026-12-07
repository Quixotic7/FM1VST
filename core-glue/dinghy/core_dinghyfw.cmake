# SPDX-License-Identifier: GPL-3.0-only
# Dinghy 0.6.1 by zvenson (https://github.com/zvenson/dinghy, tag v0.6.1 = db6625d): the Dinghy platform's own
# firmware, a 4-voice sine on the platform and OberVave's kit. The Dinghy family glue (core-glue/dinghy/) over the
# unmodified submodule cores/dinghy, in its host mode (DINGHY_HOST, as the author's host build). platform.c includes
# "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to
# dinghyfw_host.c, as core_twirl.cmake / core_roosterbb1.cmake do (the same platform.c and tests/host.c). The app is one
# unit, firmware/src/dinghy.c (APP_NAME "DINGHY", platform.c's default) with Dinghy's kit_*.h, as tools/build.py
# --release 0.6.1 builds it: APP_VER "0.6.1", identity FM-1_996 (FM-1_99 + the minor, FM-1 board only). The header
# firmware/gen/felucca_font.h is committed (NO_GEN). The .pool section attribute is the device's linker's (-Dsection).
# store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: no samples or patch data; the screen mirror MIT, the Terminus font SIL OFL 1.1. The designburg logo
# (assets/logo.*, all rights reserved) is not compiled into the firmware.
# The id is dinghyfw, not the Hub's "dinghy": FM1_ONLY_CORES=dinghy names the whole core-glue/dinghy folder (every
# Dinghy-family core), so a core with that id could not be built alone (the manager's add failed that way). The Hub
# entry is found by the repository (hubEntryFor: the only entry of zvenson/dinghy).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_dgy ${CMAKE_SOURCE_DIR}/cores/dinghy)
set(_dgy_ver 0.6.1)
set(_dgy_vfs ${CMAKE_BINARY_DIR}/dinghy/dinghyfw_vfs.yaml)
file(WRITE ${_dgy_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_dgy}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/dinghyfw_host.c\" } ] }\n")
fm1_add_core(dinghyfw ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dgy}
             UNIT core_dinghyfw.c DESC core_dinghyfw_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Dinghy by zvenson (the app, the wiring platform.c, the host mode, the kit from OberVave: clock, MIDI, mirror, backup, VIBE LINK), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The screen mirror by Patrick F. Kellogg, MIT. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_dgy_ver} DEFINES APP_VER="${_dgy_ver}"
             INCLUDES ${_dgy}/firmware/src ${_dgy}/firmware/gen ${_dgy}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_dgy_vfs}")
if(TARGET core_dinghyfw_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_dinghyfw.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/dinghyfw_host.c ${_dgy_vfs})
endif()
dinghy_core(dinghyfw core_dinghyfw.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the mirror's MIT and the Terminus font's
# OFL; Emscripten's and musl's are added by fm1_add_rfm1. No RUN_ARGS: the keys play the sine at power-on
fm1_add_rfm1(dinghyfw AUTHORS "zvenson"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
