# SPDX-License-Identifier: GPL-3.0-only
# COME AND PLAY 2.6 (https://github.com/FranPeeeee/come-and-play-fm1, tag v2.6 = 31ab042): FranP's generative drum
# machine, the Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/come-and-play-fm1, in its
# host mode (DINGHY_HOST). platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main),
# so clang's -ivfsoverlay maps that path to comeandplay_host.c, as core_conductor.cmake does. The headers in
# firmware/gen are committed (felucca_drumkits.h, sample_kits.h, felucca_tables.h, felucca_font.h: NO_GEN); the
# version and identity are the release's (.github/workflows/release.yml: build.sh --release 2.6: APP_VER "2.6",
# FM-1_950206). The .pool section attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h.
# Compiled in: the nine "Fran P" sample kits (samples/, firmware/gen/sample_kits.h: FranP's own recordings,
# GPL-3.0-only by LICENSING.md), SLOOP's drum engine and kits (isod89, GPL-3.0), the FM-1 Mirror's screen_mirror
# (Patrick F. Kellogg, MIT; idle here), the Terminus font (OFL).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_cap ${CMAKE_SOURCE_DIR}/cores/come-and-play-fm1)
set(_cap_ver 2.6)
set(_cap_vfs ${CMAKE_BINARY_DIR}/dinghy/comeandplay_vfs.yaml)
file(WRITE ${_cap_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_cap}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/comeandplay_host.c\" } ] }\n")
fm1_add_core(comeandplay ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cap}
             UNIT core_comeandplay.c DESC core_comeandplay_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "COME AND PLAY by FranP (the generator, the app, the sample kits: FranP's own recordings), with SLOOP's drum engine, kits and effects by isod89, built on Dinghy by zvenson (the wiring platform.c, the host mode, OberVave's storage, clock, MIDI and mirror parts), over Felucca's platform by Leo Kuroshita (Hügelton Instruments). GPL-3.0-only. The FM-1 Mirror's screen_mirror by Patrick F. Kellogg (MIT). The font: Terminus (8x16), SIL Open Font License 1.1. Who made what: the release's LICENSING.md."
             NO_GEN VERSION ${_cap_ver} DEFINES APP_VER="${_cap_ver}"
             INCLUDES ${_cap}/firmware/src ${_cap}/firmware/gen ${_cap}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_cap_vfs}")
if(TARGET core_comeandplay_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_comeandplay.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/comeandplay_host.c ${_cap_vfs})
endif()
dinghy_core(comeandplay core_comeandplay.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the Terminus font's OFL and the screen
# mirror's MIT; Emscripten's and musl's are added by fm1_add_rfm1. RUN_ARGS: PLAY starts the beat (a held key alone
# plays one line, rms ~0.001; while the beat runs, a key picks a line and stays silent)
fm1_add_rfm1(comeandplay AUTHORS "FranP"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
             RUN_ARGS --press PLAY@2000)
