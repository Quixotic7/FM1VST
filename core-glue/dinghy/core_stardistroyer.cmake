# SPDX-License-Identifier: GPL-3.0-only
# Star Distroyer 0.5.2-beta by Joakim (https://github.com/joakimskurk/fm1stardistroyer, tag v0.5.2-beta = 8e761e7; no
# stable release: the Firmware Hub's latest, the owner's rule): a starship FM synth, on Dinghy. The Dinghy family glue
# (core-glue/dinghy/) over the unmodified submodule cores/fm1stardistroyer, in its host mode (DINGHY_HOST, as the
# author's host and browser builds). platform.c includes "../../tests/host.c" by a relative path (a program: script,
# WAV, main), so clang's -ivfsoverlay maps that path to stardistroyer_host.c, as core_conductor.cmake does. The app is
# one unit, firmware/src/stardistroyer.c with its sd_*.h, as tools/build.py --release 0.5.2-beta builds it: APP_VER
# "0.5.2" (the release's version string: X.Y.Z, the suffix only in the file name), identity FM-1_984 (BOARD_FIXED,
# FM-1 board only). The headers (firmware/gen/felucca_font.h, src/sd_tables.h, src/sd_logo.h, the demos) are committed
# (NO_GEN). The .pool / .noinit section attributes are the device's linker's (-Dsection). store.h reads
# hal/fm1_flash_map.h (INCLUDES).
# Public: GPL-3.0-only; the fonts Terminus and Orbitron (the logo's letters, rendered into sd_logo.h) SIL OFL 1.1.
# The patches, beats and the two demos are the author's own (fmhub.json: sounds own). The second core's files
# (hal/fm1_cpu1*, MPL-2.0) are the device branch's only: not compiled here.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_sdy ${CMAKE_SOURCE_DIR}/cores/fm1stardistroyer)
set(_sdy_ver 0.5.2-beta)
set(_sdy_vfs ${CMAKE_BINARY_DIR}/dinghy/stardistroyer_vfs.yaml)
file(WRITE ${_sdy_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_sdy}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/stardistroyer_host.c\" } ] }\n")
fm1_add_core(stardistroyer ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sdy}
             UNIT core_stardistroyer.c DESC core_stardistroyer_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Star Distroyer by Joakim (joakimskurk) (the synth, its engine, patches, beats, demos, screens and logo), built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer's shared parts by M. Geisler (genkigenki). GPL-3.0-only. The fonts: Terminus (8x16) and Orbitron (The Orbitron Project Authors, the logo's letters), SIL Open Font License 1.1. The full notices: the release's licences/cores/fm1stardistroyer/ (LICENSING.md)."
             NO_GEN VERSION ${_sdy_ver} DEFINES APP_VER="0.5.2"
             INCLUDES ${_sdy}/firmware/src ${_sdy}/firmware/gen ${_sdy}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_sdy_vfs}")
if(TARGET core_stardistroyer_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_stardistroyer.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/stardistroyer_host.c ${_sdy_vfs})
endif()
dinghy_core(stardistroyer core_stardistroyer.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the two fonts'; Emscripten's and
# musl's are added by fm1_add_rfm1. rfm1_run plays its chord on the power-on patch: no RUN_ARGS
fm1_add_rfm1(stardistroyer AUTHORS "Joakim (joakimskurk)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (Orbitron, the logo's letters in {name})=assets/fonts/Orbitron-OFL.txt")
