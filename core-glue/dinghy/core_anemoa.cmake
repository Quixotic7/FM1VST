# SPDX-License-Identifier: GPL-3.0-only
# Anemoia 2.3.1 by HijolGit (https://github.com/HijolGit/Anemoia, tag v2.3.1 = 2b77fac): a generative groovebox on
# Dinghy 0.6.1. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/Anemoia, in its host
# mode (DINGHY_HOST, as the author's host build). platform.c includes "../../tests/host.c" by a relative path (a
# program: script, WAV, main), so clang's -ivfsoverlay maps that path to anemoa_host.c, as core_dinghyfw.cmake does
# (Anemoia's platform.c, ota.c, usb.c, gfx.c, lcd.c and kit are Dinghy 0.6.1's but for the web simulator's include,
# clock_pos() in kit_clock.h and store.h's magic "ANMA"). The app is one unit, firmware/src/dinghy.c (APP_NAME
# "ANEMOIA", the anm_*.h it includes), as tools/build.py --release 2.3.1 builds it (release.yml on the tag): APP_VER
# "2.3.1", identity FM-1_2636642 (FIXED_ID: one identity for every FM-1 build). The headers firmware/gen/felucca_font.h
# and src/anm_drum_data.h, anm_font5.h, anm_tables.h, anm_default.h are committed (NO_GEN). The .pool section
# attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: the ACOUSTIC kit's 13 drum samples (VCSL, Versilian Studios, CC0-1.0, as SLOOP ships them:
# assets/drums-cc0/ATTRIBUTION.txt), SLOOP's synthesised kits and DRUM engine, Felucca's DIGITAL FM and its presets
# (GPL), Anemoia's own presets, default project and 5 x 7 font; the screen mirror MIT, the Terminus font SIL OFL 1.1.
# The designburg logo (assets/logo.*, all rights reserved) is Dinghy's and is not compiled in.
# The id is the Firmware Hub's ("anemoa").
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_anm ${CMAKE_SOURCE_DIR}/cores/Anemoia)
set(_anm_ver 2.3.1)
set(_anm_vfs ${CMAKE_BINARY_DIR}/dinghy/anemoa_vfs.yaml)
file(WRITE ${_anm_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_anm}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/anemoa_host.c\" } ] }\n")
fm1_add_core(anemoa ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_anm}
             UNIT core_anemoa.c DESC core_anemoa_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Anemoia by HijolGit (the app, its generators, voices, effects and scenes), its generators after Tessera by Rastapopolix (ATLAS after Tessera's, itself after Mutable Instruments' Grids by Emilie Gillet), the FM engine Felucca's DIGITAL, the DRUM engine and its synthesised kits SLOOP's (isod89). On Dinghy by zvenson (the wiring platform.c, the host mode, the kit from OberVave: clock, MIDI, mirror, backup, VIBE LINK), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The ACOUSTIC kit's samples from VCSL (Versilian Studios, Sam Gossner), CC0-1.0. The screen mirror by Patrick F. Kellogg, MIT. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md and assets/drums-cc0/ATTRIBUTION.txt."
             NO_GEN VERSION ${_anm_ver} DEFINES APP_VER="${_anm_ver}"
             INCLUDES ${_anm}/firmware/src ${_anm}/firmware/gen ${_anm}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_anm_vfs}")
if(TARGET core_anemoa_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_anemoa.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/anemoa_host.c ${_anm_vfs})
endif()
dinghy_core(anemoa core_anemoa.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the drum samples' CC0 attribution, the
# mirror's MIT and the Terminus font's OFL; Emscripten's and musl's are added by fm1_add_rfm1.
fm1_add_rfm1(anemoa AUTHORS "HijolGit"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "CC0-1.0 (the ACOUSTIC kit's samples in {name}, VCSL)=assets/drums-cc0/ATTRIBUTION.txt"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
