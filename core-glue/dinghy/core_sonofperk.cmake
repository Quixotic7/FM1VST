# SPDX-License-Identifier: GPL-3.0-only
# Son of Perk 0.9 by ShadyBaklawa (https://github.com/ShadyBaklawa/son-of-perk, tag v0.9 = c1a541b): an original
# 4-voice drum synth with an additive bass, on Dinghy before 0.6 (zvenson). The Dinghy family glue (core-glue/dinghy/)
# over the unmodified submodule cores/son-of-perk, in its host mode (DINGHY_HOST, as the author's tests/run_host.sh).
# platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay
# maps that path to sonofperk_host.c, as core_dinghyfw.cmake does (Son of Perk's platform.c is Dinghy 0.6.1's plus
# out_boost, its tests/host.c 0.6.1's but for MIDI_RT_HOOK and its test files; no OberVave kit). The app is one unit,
# firmware/src/perk.c (APP_NAME "SON OF PERK", STORE_MAGIC "PERK"), as tools/build.py --release 0.9 builds it
# (release.yml on the tag, the Firmware Hub's attested workflow): APP_VER "0.9", identity FM-1_847 (FM1_ID, every FM-1
# build). The headers firmware/gen/felucca_font.h, perk_font5.h (tools/gen_font5.py) and firmware/src/perk_tables.h
# (tools/gen_tables.py) are committed (NO_GEN). The .pool section attribute is the device's linker's (-Dsection).
# store.h reads hal/fm1_flash_map.h (INCLUDES).
# Compiled in: no samples (every sound synthesised); the kits and the default project are the author's; the 5 x 7
# font drawn by the author (tools/gen_font5.py), the Terminus font SIL OFL 1.1. Erica Synths' Pērkons HD-01 is named
# as the inspiration only (LICENSING.md: no code, samples, presets or artwork of it).
# The id is the Firmware Hub's ("sonofperk"). The Hub lists 0.9 as beta (a 0.x version); GitHub's v0.9 is a full
# release, the only tag.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_sop ${CMAKE_SOURCE_DIR}/cores/son-of-perk)
set(_sop_ver 0.9)
set(_sop_vfs ${CMAKE_BINARY_DIR}/dinghy/sonofperk_vfs.yaml)
file(WRITE ${_sop_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_sop}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/sonofperk_host.c\" } ] }\n")
fm1_add_core(sonofperk ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sop}
             UNIT core_sonofperk.c DESC core_sonofperk_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Son of Perk by ShadyBaklawa (the four drum voices, the bass, the sequencer, the effects, the kits and the screens, perk_dsp.h and the tables from the author's KALK), an independent work inspired by four-voice hybrid drum machines. On Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_sop_ver} DEFINES APP_VER="${_sop_ver}"
             INCLUDES ${_sop}/firmware/src ${_sop}/firmware/gen ${_sop}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_sop_vfs}")
if(TARGET core_sonofperk_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_sonofperk.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/sonofperk_host.c ${_sop_vfs})
endif()
dinghy_core(sonofperk core_sonofperk.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the Terminus font's OFL; Emscripten's
# and musl's are added by fm1_add_rfm1. RUN_ARGS: the keys pick steps and voices, the sound is the sequencer's, so
# PLAY starts the default project (as on the device: silent until PLAY).
fm1_add_rfm1(sonofperk AUTHORS "ShadyBaklawa"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --press PLAY@2000)
