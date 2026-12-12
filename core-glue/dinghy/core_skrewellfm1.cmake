# SPDX-License-Identifier: GPL-3.0-only
# Skrewell-FM1 1.0.0 by GoM (T-Brothers) (https://github.com/GomSamurai/skrewell-fm1, tag v1.0.0 = b70233c): a 4-track
# 64-step chaotic groovebox after Reaktor's Skrewell, on Dinghy 0.6.1. The Dinghy family glue (core-glue/dinghy/) over
# the unmodified submodule cores/skrewell-fm1, in Dinghy's host mode (DINGHY_HOST). Its platform.c, ota.c, usb.c,
# gfx.c, lcd.c, store.h and kit_*.h are Dinghy 0.6.1's, unchanged; platform.c includes "../../tests/host.c" by a
# relative path, a file Skrewell-FM1 does not ship (its simulator is web/, JavaScript), so clang's -ivfsoverlay maps
# that path to skrewellfm1_host.c, as core_dinghyfw.cmake does. The app is one unit, firmware/src/skrewell_fm1.c (APP_NAME
# "SKREWELL", STORE_MAGIC "SKRW"; it includes platform.c and the DSP in src/), as tools/build_fw.py --release 1.0.0
# builds it: APP_VER "1.0.0", identity FM-1_757100 (FM-1_757 + X Y Z of the release). The headers
# firmware/gen/felucca_font.h and src/skrewell_tables.h (tools/gen_tables.py) are committed (NO_GEN). The .pool section
# attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: no samples (every voice is synthesised: comb levers, drums, bass, lead; tables computed by
# tools/gen_tables.py), the 24 presets are the author's; the screen mirror MIT, the Terminus font SIL OFL 1.1. The
# release ships no Terminus licence text (LICENSING.md names assets/fonts/Terminus-LICENSE.txt, not in the repository):
# skrewellfm1_Terminus-LICENSE.txt here is Dinghy 0.6.1's copy of it, the same font file's notice.
# The id is the Firmware Hub's ("skrewellfm1").
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_skr ${CMAKE_SOURCE_DIR}/cores/skrewell-fm1)
set(_skr_ver 1.0.0)
set(_skr_vfs ${CMAKE_BINARY_DIR}/dinghy/skrewellfm1_vfs.yaml)
file(WRITE ${_skr_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_skr}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/skrewellfm1_host.c\" } ] }\n")
fm1_add_core(skrewellfm1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_skr}
             UNIT core_skrewellfm1.c DESC core_skrewellfm1_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Skrewell-FM1 by GoM (T-Brothers) (the groovebox, its DSP, drums, synths, FX, visualizers and presets), an independent design inspired by Reaktor's Skrewell. On Dinghy by zvenson (the wiring platform.c, the host mode, the kit from OberVave: clock, MIDI, mirror, backup, VIBE LINK), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The screen mirror by Patrick F. Kellogg, MIT. The font Terminus (8x16, Dimitar Toshkov Zhekov), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_skr_ver} DEFINES APP_VER="${_skr_ver}"
             INCLUDES ${_skr}/firmware/src ${_skr}/firmware/gen ${_skr}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_skr_vfs}")
if(TARGET core_skrewellfm1_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_skrewellfm1.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/skrewellfm1_host.c ${_skr_vfs})
endif()
dinghy_core(skrewellfm1 core_skrewellfm1.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the mirror's MIT and the Terminus font's
# OFL (from this folder, above); Emscripten's and musl's are added by fm1_add_rfm1.
fm1_add_rfm1(skrewellfm1 AUTHORS "GoM (T-Brothers)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
                           "OFL-1.1 (the Terminus font in {name})=${CMAKE_CURRENT_LIST_DIR}/skrewellfm1_Terminus-LICENSE.txt")
