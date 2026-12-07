# SPDX-License-Identifier: GPL-3.0-only
# Rooster BB-1 1.0 by Basar Under (https://github.com/basarunder/rooster-bb1-fm1, tag v1.0 = 6203b92): a 1970s Turkish
# rhythm box after the Booster BRX-12, on Dinghy 0.6.1. The Dinghy family glue (core-glue/dinghy/) over the unmodified
# submodule cores/rooster-bb1-fm1, in its host mode (DINGHY_HOST, as the author's host build). platform.c includes
# "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to
# roosterbb1_host.c, as core_twirl.cmake does (the same platform.c). The app is one unit, firmware/src/dinghy.c (APP_NAME
# "ROOSTER BB-1") with Dinghy's kit_*.h and rooster_*.h, as tools/build.py --release 1.0 builds it: APP_VER "1.0",
# identity FM-1_9480 (FM-1_948 + the minor, FM-1 board only). The headers (firmware/gen/felucca_font.h,
# src/rooster_samples.h) are committed (NO_GEN). The .pool section attribute is the device's linker's (-Dsection).
# store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: rooster_samples.h, eight PCM drum samples ("original BBX-12" samples, extracted by tools/gen_samples.py
# from an HTML file outside the repository, no licence given), and a drum synth "ported from booster_bg_synth.html"
# (docs/design.md, origin not stated): GATED, hosted only (the owner's call of 2026-12-07). The screen mirror MIT, the
# Terminus font SIL OFL 1.1.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_rbb ${CMAKE_SOURCE_DIR}/cores/rooster-bb1-fm1)
set(_rbb_ver 1.0)
set(_rbb_vfs ${CMAKE_BINARY_DIR}/dinghy/roosterbb1_vfs.yaml)
file(WRITE ${_rbb_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_rbb}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/roosterbb1_host.c\" } ] }\n")
fm1_add_core(roosterbb1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_rbb}
             UNIT core_roosterbb1.c DESC core_roosterbb1_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             GATED "compiles in eight BBX-12 drum samples (rooster_samples.h) and a drum synth ported from an HTML file, neither with a licence or a stated origin"
             CREDITS "Rooster BB-1 by Basar Under (the rhythm box, its drum synth and samples, the 27 rhythms, the motion recording and the look), built on Dinghy 0.6.1 by zvenson (the app frame, the wiring platform.c, the host mode, the kit from OberVave: clock, MIDI, mirror, backup), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer's shared parts by M. Geisler (genkigenki). GPL-3.0-only. The screen mirror by Patrick F. Kellogg, MIT. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_rbb_ver} DEFINES APP_VER="${_rbb_ver}"
             INCLUDES ${_rbb}/firmware/src ${_rbb}/firmware/gen ${_rbb}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_rbb_vfs}")
if(TARGET core_roosterbb1_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_roosterbb1.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/roosterbb1_host.c ${_rbb_vfs})
endif()
dinghy_core(roosterbb1 core_roosterbb1.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the mirror's MIT and the Terminus font's
# OFL; Emscripten's and musl's are added by fm1_add_rfm1. RUN_ARGS: PLAY. In the RHYTHM face the keys pick rhythms
# (the chord's keys latch them) and the sequencer is stopped at power-on, as on the device: PLAY starts it
fm1_add_rfm1(roosterbb1 AUTHORS "Basar Under"
             HOSTED_DESPITE_GATE "the BBX-12 drum samples and the HTML-ported drum synth without a licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --press PLAY@2000)
