# SPDX-License-Identifier: GPL-3.0-only
# CS-1 0.3.4 by twochannels (https://github.com/twochannels/CS-1, tag v0.3.4 = 5dce8fa): a Yamaha CS-80 in spirit.
# THE PIN: GitHub's newest stable tag. v0.3.4 has no GitHub release (the newest release is v0.3.2): the author
# publishes on the site (twochannels.github.io/CS-1), and the Firmware Hub's "2026.10.22" package (FM-1_950) is that
# site build, published two minutes after the v0.3.4 commit. The Dinghy family glue (core-glue/dinghy/) over the
# unmodified submodule cores/CS-1, on its own fake FM-1 tests/fake_fm1.h in host mode (DINGHY_HOST), as
# core_aurora.cmake (the same author's later app on the same platform: platform.c differs by the names, the identity,
# CV_MAX and AURORA's midi_sysex). platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV,
# main), so clang's -ivfsoverlay maps that path to cs1_host.c. The headers in firmware/gen are committed (NO_GEN); the
# version is the VERSION file (tools/build.py's APP_VER without --release), the identity FM-1_950 (tools/build.py
# PRODUCT, the Hub's). The .pool section attribute is the device branch's only (fake_fm1.h: FM1_POOL empty).
# Compiled in (the gate, the owner's call of 2026-12-07: hosted only): cs1_sounds_conv.h, 18 sounds converted from
# Arturia's commercial CS-80 V factory presets (tools/arturia_convert.py, tools/converted.json: "after CS-80 V
# presets, our names"), cs1_random.h, the RANDOM page's model reduced from a corpus of 910 sounds read from Arminator
# 2's banks and the CS-80 V's preset library (tools/arminator_read.py, arturia_convert.py --all, gen_random.py), and
# cs1_presets.h, the 22 tones after the Yamaha CS-80 owner's manual's preset charts. The font: Terminus, SIL OFL 1.1.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_cs1 ${CMAKE_SOURCE_DIR}/cores/CS-1)
set(_cs1_ver 0.3.4)
set(_cs1_vfs ${CMAKE_BINARY_DIR}/dinghy/cs1_vfs.yaml)
file(WRITE ${_cs1_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_cs1}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/cs1_host.c\" } ] }\n")
fm1_add_core(cs1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cs1}
             UNIT core_cs1.c DESC core_cs1_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             GATED "compiles in 18 sounds converted from Arturia's commercial CS-80 V factory presets (cs1_sounds_conv.h, tools/arturia_convert.py), a randomiser model reduced from 910 presets of the CS-80 V's and Arminator 2's libraries (cs1_random.h), and 22 tones after the Yamaha CS-80 owner's manual's preset charts (cs1_presets.h)"
             CREDITS "CS-1 by twochannels (the app, the CS-80 voice, the browser emulator), on Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. The second core as an audio worker by PatttF (FM-106), after the AC79 SDK (Apache-2.0). MIDI IN on the TRS jack from Felucca as adapted in FM-106. The keys' velocity and pressure sensing (Velo) by Charles Vestal. GPL-3.0-only. The screen's font is Terminus Font (8x16, Dimitar Toshkov Zhekov), SIL Open Font License 1.1. CS-80 is Yamaha's trademark. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_cs1_ver} DEFINES APP_VER="${_cs1_ver}"
             INCLUDES ${_cs1}/firmware/src ${_cs1}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-ivfsoverlay" "${_cs1_vfs}")
if(TARGET core_cs1_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_cs1.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/cs1_host.c ${_cs1_vfs})
endif()
dinghy_core(cs1 core_cs1.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the Terminus font's OFL; Emscripten's
# and musl's are added by fm1_add_rfm1. Built only without FM1_PUBLIC_BUILD (a gated core)
fm1_add_rfm1(cs1 AUTHORS "twochannels"
             HOSTED_DESPITE_GATE "the CS-80 V preset conversions, the randomiser model from the CS-80 V's and Arminator 2's preset libraries and the CS-80 manual's tones compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
