# SPDX-License-Identifier: GPL-3.0-only
# POLY5 1.4 by B. Danos (questron5000) (https://github.com/questron5000/poly5, tag v1.4 = b9485b1): five lofi synths in
# one, on Dinghy 0.5 (zvenson). The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/poly5,
# whose Dinghy tree is the repository's dinghy/ folder, in its host mode (DINGHY_HOST, as the author's
# tests/run_host.sh). platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so
# clang's -ivfsoverlay maps that path to poly5_host.c, as core_dinghyfw.cmake does (POLY5's platform.c is Dinghy
# 0.6.1's but for the web build's include, its tests/host.c 0.6.1's but for MIDI_RT_HOOK; no OberVave kit). The app is
# one unit, dinghy/firmware/src/poly5.c (APP_NAME "POLY5", STORE_MAGIC "PLY5"), as APP=poly5 tools/build.py --release
# 1.4 builds it: APP_VER "1.4", identity FM-1_9455012 (POLY5_ID: every FM-1 build since 1.4; 1.3 and older said
# FM-1_945). The headers firmware/gen/felucca_font.h, poly5_tables.h, poly5_patches.h and poly5_seqs.h are committed
# (tools/gen_poly5_*.py; NO_GEN). The .pool section attribute is the device's linker's (-Dsection). store.h reads
# hal/fm1_flash_map.h (INCLUDES).
# Compiled in: no samples (every sound is synthesised); the 24 factory patches and their sequences are the author's
# (tools/gen_poly5_patches.py); the Terminus font SIL OFL 1.1. The designburg logo (dinghy/assets/logo.*, all rights
# reserved) is Dinghy's and is not compiled in. The repository at the tag also tracks ~230 MB of manual videos in its
# root (moved out after 1.4): the submodule checkout is that big.
# The id is the Firmware Hub's ("poly5").
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_p5 ${CMAKE_SOURCE_DIR}/cores/poly5)
set(_p5_ver 1.4)
set(_p5_vfs ${CMAKE_BINARY_DIR}/dinghy/poly5_vfs.yaml)
file(WRITE ${_p5_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_p5}/dinghy/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/poly5_host.c\" } ] }\n")
fm1_add_core(poly5 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_p5}
             UNIT core_poly5.c DESC core_poly5_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "POLY5 by B. Danos (questron5000): the five synths, their voices, effects, arpeggiator, sequencer, patches and screens, after the author's own Web Audio POLY5. On Dinghy 0.5 by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's dinghy/LICENSING.md."
             NO_GEN VERSION ${_p5_ver} DEFINES APP_VER="${_p5_ver}"
             INCLUDES ${_p5}/dinghy/firmware/src ${_p5}/dinghy/firmware/gen ${_p5}/dinghy/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_p5_vfs}")
if(TARGET core_poly5_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_poly5.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/poly5_host.c ${_p5_vfs})
endif()
dinghy_core(poly5 core_poly5.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, Dinghy's LICENSING.md and the Terminus font's OFL;
# Emscripten's and musl's are added by fm1_add_rfm1. No RUN_ARGS: the keys play the patch at power-on
fm1_add_rfm1(poly5 AUTHORS "B. Danos (questron5000)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=dinghy/LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=dinghy/assets/fonts/Terminus-LICENSE.txt")
