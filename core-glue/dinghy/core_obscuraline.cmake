# SPDX-License-Identifier: GPL-3.0-only
# Obscura Line 1.0 (https://github.com/MammothCheese/obscuraline, tag v1.0 = aee9436): the Dinghy family glue
# (core-glue/dinghy/) over the unmodified submodule cores/obscuraline, in its host mode (DINGHY_HOST). platform.c
# includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that
# path to obscuraline_host.c, as core_bytemania.cmake does. The headers in firmware/gen are committed, and the
# device's build.py builds those (NO_GEN); the version is the tag's (tools/build.py --release 1.0: APP_VER "1.0",
# identity FM-1_1980). The .pool section attribute is the device's linker's (-Dsection). store.h reads
# hal/fm1_flash_map.h (INCLUDES).
# Public: GPL-3.0-only, the Terminus font SIL OFL 1.1. The art is drawn by its own scripts (tools/style/), the music
# and the sounds are synthesized.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_obl ${CMAKE_SOURCE_DIR}/cores/obscuraline)
set(_obl_ver 1.0)
set(_obl_vfs ${CMAKE_BINARY_DIR}/dinghy/obscuraline_vfs.yaml)
file(WRITE ${_obl_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_obl}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/obscuraline_host.c\" } ] }\n")
fm1_add_core(obscuraline ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_obl}
             UNIT core_obscuraline.c DESC core_obscuraline_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "OBSCURA LINE by MammothCheese, an Eastlake Games production (the train, the rhythm games, the story, music and art), on the Mechanica Obscura game by the Mechanica Obscura authors (the mechanisms and puzzles), built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. The font: Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's licences/cores/obscuraline/."
             NO_GEN VERSION ${_obl_ver} DEFINES APP_VER="${_obl_ver}"
             INCLUDES ${_obl}/firmware/src ${_obl}/firmware/gen ${_obl}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_obl_vfs}")
if(TARGET core_obscuraline_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_obscuraline.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/obscuraline_host.c ${_obl_vfs})
endif()
dinghy_core(obscuraline core_obscuraline.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the font's; Emscripten's and musl's
# are added by fm1_add_rfm1. RUN_ARGS: the title is silent, so FX + GLO held for 3 s (the game's own developer mode: its
# menu), ENDLESS, its help card, then the drive, where the keys play the lead
fm1_add_rfm1(obscuraline AUTHORS "MammothCheese"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --settle 10000 --press FX@2500+3300 --press GLO@2500+3300 --turn SELECT@6500:1 --press PLAY@7500
                      --press PLAY@8600)
