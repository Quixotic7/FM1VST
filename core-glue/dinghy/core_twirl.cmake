# SPDX-License-Identifier: GPL-3.0-only
# Twirl 0.1 by euskali (https://github.com/euskali/FM1-TWIRL, tag v0.1 = 5f40f16): a friendly four-track tracker, on
# Dinghy 0.6.1. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/fm1-twirl, in its host
# mode (DINGHY_HOST, as the author's host build). platform.c includes "../../tests/host.c" by a relative path (a
# program: script, WAV, main), so clang's -ivfsoverlay maps that path to twirl_host.c, as core_vavehero.cmake does
# (the same platform.c). The app is one unit, firmware/src/twirl.c with Dinghy's kit_*.h and twirl_art.h, as
# tools/build.py --release 0.1 builds it: APP_VER "0.1", identity FM-1_9281 (FM-1_928 + the minor; FM-1 board only).
# The headers (firmware/gen/felucca_font.h, src/twirl_art.h) are committed (NO_GEN). The .pool section attribute is
# the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Public: GPL-3.0-only with euskali's section 7 terms on the name and mark (LICENSING.md); the screen mirror MIT; the
# fonts Terminus, Unbounded, Atkinson Hyperlegible (baked into twirl_art.h) and Martian Mono (the tiny face after it)
# SIL OFL 1.1. The sounds are synthesised (no samples).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_twl ${CMAKE_SOURCE_DIR}/cores/fm1-twirl)
set(_twl_ver 0.1)
set(_twl_vfs ${CMAKE_BINARY_DIR}/dinghy/twirl_vfs.yaml)
file(WRITE ${_twl_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_twl}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/twirl_host.c\" } ] }\n")
fm1_add_core(twirl ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_twl}
             UNIT core_twirl.c DESC core_twirl_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Twirl by euskali (the tracker, its sounds, lessons and look, the Twirl name and mark), built on Dinghy 0.6.1 by zvenson (the wiring platform.c, the host mode, the kit from OberVave: clock, MIDI, mirror, backup, VIBE LINK), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer's shared parts by M. Geisler (genkigenki). GPL-3.0-only, with section 7 terms on the name and mark (LICENSING.md). The screen mirror by Patrick F. Kellogg, MIT. The fonts Terminus (8x16), Unbounded, Atkinson Hyperlegible and Martian Mono, SIL Open Font License 1.1. The full notices: the release's licences/cores/fm1-twirl/ (LICENSING.md)."
             NO_GEN VERSION ${_twl_ver} DEFINES APP_VER="${_twl_ver}"
             INCLUDES ${_twl}/firmware/src ${_twl}/firmware/gen ${_twl}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_twl_vfs}")
if(TARGET core_twirl_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_twirl.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/twirl_host.c ${_twl_vfs})
endif()
dinghy_core(twirl core_twirl.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the mirror's MIT and the four fonts';
# Emscripten's and musl's are added by fm1_add_rfm1. rfm1_run plays its chord
fm1_add_rfm1(twirl AUTHORS "euskali"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (Unbounded, the display face in {name})=design/licenses/OFL-Unbounded.txt"
                           "OFL-1.1 (Atkinson Hyperlegible, the small face in {name})=design/licenses/OFL-AtkinsonHyperlegible.txt"
                           "OFL-1.1 (Martian Mono, the tiny face in {name})=design/licenses/OFL-MartianMono.txt")
