# SPDX-License-Identifier: GPL-3.0-only
# KAWA 0.9 by Omnipotard (https://github.com/Guizmoh/Kawa-Tracker-Fm1, tag v0.9 = 757b4bd): a pocket tracker for
# chiptune and IDM. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/Kawa-Tracker-Fm1,
# in its host mode (DINGHY_HOST), the same shape as core_baile.cmake (BAILE is a fork of KAWA 0.10: the same tests/host.c,
# platform.c differs by the identity, the settings magic and a macOS-only bootguard line). platform.c includes
# "../../tests/host.c" by a relative path, so clang's -ivfsoverlay maps that path to kawa_host.c. The app is one unit,
# source/firmware/src/kawa.c, as tools/build.py builds it. The headers in firmware/gen are committed (NO_GEN):
# kawa_breaks.h, the breaks, synthesised by tools/gen_breaks.py (sines, noise, filters, no recording). The version is
# release.yml's tools/build.py --release 0.9: APP_VER "0.9"; the identity is FM-1_957 (platform.c, every version).
# The .pool section attribute (gfx.c) is the device linker's: an alignment here (FLAGS).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_kawa ${CMAKE_SOURCE_DIR}/cores/Kawa-Tracker-Fm1)
set(_kawa_ver 0.9)
set(_kawa_src ${_kawa}/source)
set(_kawa_vfs ${CMAKE_BINARY_DIR}/dinghy/kawa_vfs.yaml)
file(WRITE ${_kawa_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_kawa_src}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/kawa_host.c\" } ] }\n")
fm1_add_core(kawa ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_kawa}
             UNIT core_kawa.c DESC core_kawa_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "KAWA by Omnipotard: the tracker, its engines (pulse, 4-bit wave, noise, 6-operator FM, drum kits, samples), the pages, the breaks, the 64 live effects with K-GLITCH's DESTROY and BEAT, the dog. On Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. Every kit and break is synthesised, no recording is used. The FM track: msfa by Google Inc. and Pascal Gauthier (Apache-2.0), in Felucca's integer C port, with eight of Felucca's FM sounds. The screen fonts: Terminus Font, and fonts derived from IBM Plex Mono (IBM Corp.), Atkinson Hyperlegible Mono and Press Start 2P, SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_kawa_ver} DEFINES APP_VER="${_kawa_ver}"
             INCLUDES ${_kawa_src}/firmware/src ${_kawa_src}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_kawa_vfs}")
if(TARGET core_kawa_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_kawa.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/kawa_host.c ${_kawa_vfs})
endif()
dinghy_core(kawa core_kawa.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, msfa's Apache-2.0 and the fonts' OFL.
# RUN_ARGS: a press leaves the boot screen, as on the device, before the chord
set(_kawa_f source/assets/fonts)
fm1_add_rfm1(kawa AUTHORS "Omnipotard"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "Apache-2.0 (msfa, the FM track in {name})=source/LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (the Terminus font in {name})=${_kawa_f}/Terminus-LICENSE.txt"
                           "OFL-1.1 (IBM Plex Mono in {name})=${_kawa_f}/IBMPlexMono-LICENSE.txt"
                           "OFL-1.1 (Atkinson Hyperlegible Mono in {name})=${_kawa_f}/AtkinsonHyperlegibleMono-LICENSE.txt"
                           "OFL-1.1 (Press Start 2P in {name})=${_kawa_f}/PressStart2P-LICENSE.txt"
             RUN_ARGS --press HOME@2000)
