# SPDX-License-Identifier: GPL-3.0-only
# DRⓄNE 1.1 by PHRAGMENTS (https://github.com/MatejGyarfas/drone-fm1, tag v1.1 = abd62c0): a dark ambient drone
# synthesizer, on Dinghy 0.6.1 (zvenson) renamed DRONE. The Dinghy family glue (core-glue/dinghy/) over the unmodified
# submodule cores/drone-fm1, in its host mode (DRONE_HOST: Dinghy's DINGHY_HOST, as the author's host build).
# platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay
# maps that path to drne_host.c, as core_dinghyfw.cmake does (DRONE's platform.c, ota.c, usb.c, gfx.c, lcd.c, store.h
# and kit are Dinghy 0.6.1's but for the names, store.h's magic "DRNE", the identity, the LIGHTS backlight and the
# plugin's include). The app is one unit, firmware/src/drone.c (APP_NAME "DRONE"), as tools/build.py --release 1.1
# builds it: APP_VER "1.1", identity FM-1_9460 (PRODUCT, the same for every release). The headers
# firmware/gen/felucca_font.h (tools/gen_font.py: Barlow Condensed and the circled O) and firmware/src/drone_fx.h
# (tools/gen_drone_fx.py) are committed (NO_GEN). The .pool section attribute is the device's linker's (-Dsection).
# store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: no samples (every engine synthesised; the choir's vowels are textbook formant values); the font Barlow
# Condensed SIL OFL 1.1 (Terminus is not in DRONE's image, LICENSING.md says); the screen mirror MIT.
# The id is the Firmware Hub's ("drne"); the name is DRⓄNE, as the Hub and the release spell it.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_drn ${CMAKE_SOURCE_DIR}/cores/drone-fm1)
set(_drn_ver 1.1)
set(_drn_vfs ${CMAKE_BINARY_DIR}/dinghy/drne_vfs.yaml)
file(WRITE ${_drn_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_drn}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/drne_host.c\" } ] }\n")
fm1_add_core(drne ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_drn}
             UNIT core_drne.c DESC core_drne_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "DRⓄNE by PHRAGMENTS (the instrument: its engines, effects and screens, and the circled O). Built from Dinghy by zvenson (the app's frame, the wiring platform.c, the host mode, the kit from OberVave: clock, MIDI, mirror, backup, VIBE LINK), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The screen mirror by Patrick F. Kellogg, MIT. The font Barlow Condensed (The Barlow Project Authors), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_drn_ver} DEFINES APP_VER="${_drn_ver}"
             INCLUDES ${_drn}/firmware/src ${_drn}/firmware/gen ${_drn}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_drn_vfs}")
if(TARGET core_drne_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_drne.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/drne_host.c ${_drn_vfs})
endif()
dinghy_core(drne core_drne.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the mirror's MIT and the fonts' OFL;
# Emscripten's and musl's are added by fm1_add_rfm1.
fm1_add_rfm1(drne AUTHORS "PHRAGMENTS"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
                           "OFL-1.1 (the Barlow Condensed font in {name})=assets/fonts/BarlowCondensed-LICENSE.txt")
