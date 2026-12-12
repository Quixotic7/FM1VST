# SPDX-License-Identifier: GPL-3.0-only
# KALK 0.8.1 by ShadyBaklawa (https://github.com/ShadyBaklawa/kalk-fm1, tag v0.8.1 = 69f5272, a GitHub pre-release: the
# repository has no stable release, the Firmware Hub lists it as beta): a beat composer after the workflow of Native
# Instruments' Reaktor ensemble Limelite (no code, samples or artwork of it: LICENSING.md), five voices, kits,
# patterns and chains, remixes, a gate lane, an XY effect. The Dinghy family glue (core-glue/dinghy/) over the
# unmodified submodule cores/kalk-fm1, in its host mode (DINGHY_HOST, as the author's host build). platform.c includes
# "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to
# kalk_host.c, as core_arcturus.cmake does (KALK's platform.c is Arcturus S6's but for its identity, its tests/host.c
# the same file). The app is one unit, firmware/src/kalk.c (APP_NAME "KALK", STORE_MAGIC "KALK"), as tools/build.py
# --release 0.8.1 builds it: APP_VER "0.8.1", identity FM-1_846 (FM1_ID: every FM-1 build, the Firmware Hub's). The
# headers firmware/gen/felucca_font.h and src/kalk_tables.h, kalk_samples.h are committed (NO_GEN). The .pool section
# attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: the sample banks in kalk_samples.h, synthesised by tools/gen_vogel.py (CC0 1.0, no recordings:
# assets/samples-cc0/ATTRIBUTION.txt); Terminus 8x16, SIL OFL 1.1. The id is the Firmware Hub's ("kalk").
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_kalk ${CMAKE_SOURCE_DIR}/cores/kalk-fm1)
set(_kalk_ver 0.8.1)
set(_kalk_vfs ${CMAKE_BINARY_DIR}/dinghy/kalk_vfs.yaml)
file(WRITE ${_kalk_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_kalk}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/kalk_host.c\" } ] }\n")
fm1_add_core(kalk ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_kalk}
             UNIT core_kalk.c DESC core_kalk_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "KALK by ShadyBaklawa (the app: the five voices, the kits, the sequencer, the effects and the lime-slice screen, its sample banks synthesised for it, CC0 1.0), built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The font: Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_kalk_ver} DEFINES APP_VER="${_kalk_ver}" FELUCCA_ID="FM-1_846"
             INCLUDES ${_kalk}/firmware/src ${_kalk}/firmware/gen ${_kalk}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_kalk_vfs}")
if(TARGET core_kalk_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_kalk.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/kalk_host.c ${_kalk_vfs})
endif()
dinghy_core(kalk core_kalk.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the samples' CC0 attribution and the
# Terminus font's OFL; Emscripten's and musl's are added by fm1_add_rfm1. KALK powers on stopped: RUN_ARGS presses PLAY.
fm1_add_rfm1(kalk AUTHORS "ShadyBaklawa"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "CC0-1.0 (the samples in {name}, ATTRIBUTION.txt)=assets/samples-cc0/ATTRIBUTION.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --press PLAY@2000)
