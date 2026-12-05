# SPDX-License-Identifier: GPL-3.0-only
# VaveHero 0.5 by Joakim (https://github.com/joakimskurk/fm1vavehero, tag v0.5 = b874b06): a rhythm game, on Dinghy.
# The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/fm1vavehero, in its host mode
# (DINGHY_HOST). platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so
# clang's -ivfsoverlay maps that path to vavehero_host.c, as core_conductor.cmake does. The app is one unit,
# firmware/src/vavehero.c with its kf_*.h, as tools/build.py --release 0.5 builds it: APP_VER "0.5", identity
# FM-1_955 (FM-1 board only). The headers in firmware/gen (the Terminus font, the songs from songs/*.mid, the
# engine's tables, the splash) are committed (NO_GEN). The .pool section attribute is the device's linker's
# (-Dsection). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Public: GPL-3.0-only; the font Terminus SIL OFL 1.1; the splash's letters are drawn from Inter Display (SIL OFL 1.1,
# the font is not in the tree, LICENSING.md names it). The eight songs are the author's own MIDI files (songs/).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_vh ${CMAKE_SOURCE_DIR}/cores/fm1vavehero)
set(_vh_ver 0.5)
set(_vh_vfs ${CMAKE_BINARY_DIR}/dinghy/vavehero_vfs.yaml)
file(WRITE ${_vh_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_vh}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/vavehero_host.c\" } ] }\n")
fm1_add_core(vavehero ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_vh}
             UNIT core_vavehero.c DESC core_vavehero_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "VaveHero by Joakim (joakimskurk) (the game, its audio engine, the eight songs, the screens and the logo), built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer's shared parts by M. Geisler (genkigenki). GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1, and the logo's letters from Inter Display by Rasmus Andersson, SIL Open Font License 1.1. The full notices: the release's licences/cores/fm1vavehero/ (LICENSING.md)."
             NO_GEN VERSION ${_vh_ver} DEFINES APP_VER="${_vh_ver}"
             INCLUDES ${_vh}/firmware/src ${_vh}/firmware/gen ${_vh}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_vh_vfs}")
if(TARGET core_vavehero_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_vavehero.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/vavehero_host.c ${_vh_vfs})
endif()
dinghy_core(vavehero core_vavehero.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and Terminus'; Emscripten's and musl's
# are added by fm1_add_rfm1. The splash: PLAY opens the songs; rfm1_run plays its chord there (free play on the keys)
fm1_add_rfm1(vavehero AUTHORS "Joakim (joakimskurk)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
