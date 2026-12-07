# SPDX-License-Identifier: GPL-3.0-only
# FM Lab 1.4.0 by jsmith13 (https://github.com/jsmith13/fm_lab, tag v1.4.0 = bc1ec0e): a six-operator FM synthesizer
# built to learn FM on, on Dinghy. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule
# cores/fm_lab, in its host mode (DINGHY_HOST, as the author's host build). platform.c includes "../../tests/host.c"
# by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to fmlab_host.c, as
# core_bytemania.cmake does (FM Lab's platform.c is its own, after an older Dinghy: one settings record, eight voice
# banks, the app's SysEx before the updater's). The app is one unit, firmware/src/fmlab.c with the DX7 engine
# (dx7_core.c, dx7_tables.h) and the factory voices (dx7_voices.h), as tools/build.py --release 1.4.0 builds it:
# APP_VER "1.4.0", identity FM-1_974 (FM-1_97 + the minor). Without FM_CPU1 (the release's second-core worker): one
# core, the serial path (core_fmlab.c says why). The headers are committed (NO_GEN). The .pool section attribute is
# the device's linker's (-Dsection).
# Public: GPL-3.0-only; dx7_core.c Apache-2.0 AND GPL-3.0-only (msfa, Google Inc. and Pascal Gauthier, ported by Sven
# Trogus): the tree has no copy of the Apache text, so licences/fmlab/Apache-2.0.txt (the standard text); the font
# Terminus SIL OFL 1.1; the CPU1 worker's felucca-bsp parts MPL-2.0 (not compiled here, LICENSE-MPL-2.0 shipped as
# the release does). The 20 factory voices are Sven Trogus's own (sloopDX's tools/gen_dx7_bank.py), no Yamaha data.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_fml ${CMAKE_SOURCE_DIR}/cores/fm_lab)
set(_fml_ver 1.4.0)
set(_fml_vfs ${CMAKE_BINARY_DIR}/dinghy/fmlab_vfs.yaml)
file(WRITE ${_fml_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_fml}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/fmlab_host.c\" } ] }\n")
fm1_add_core(fmlab ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fml}
             UNIT core_fmlab.c DESC core_fmlab_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "FM Lab by jsmith13 (the instrument, its editor, drawings and checks), built on Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. The FM engine: the msfa engine of Dexed (Copyright 2012 Google Inc., 2016-2025 Pascal Gauthier, Apache-2.0), ported to integer C by Sven Trogus for sloopDX (GPL-3.0-only). The 20 factory voices by Sven Trogus, designed for sloopDX. GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1. DX7 is a trademark of Yamaha Corporation: FM Lab carries no Yamaha voice data. The full notices: the release's licences/cores/fm_lab/ (LICENSING.md)."
             NO_GEN VERSION ${_fml_ver} DEFINES APP_VER="${_fml_ver}"
             INCLUDES ${_fml}/firmware/src ${_fml}/firmware/gen ${_fml}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_fml_vfs}")
if(TARGET core_fmlab_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_fmlab.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/fmlab_host.c ${_fml_vfs})
endif()
dinghy_core(fmlab core_fmlab.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, Apache-2.0 (msfa), MPL-2.0 and
# Terminus'; Emscripten's and musl's are added by fm1_add_rfm1. rfm1_run plays its chord
fm1_add_rfm1(fmlab AUTHORS "jsmith13"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa, the DX7 engine in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/fmlab/Apache-2.0.txt"
                           "MPL-2.0 (felucca-bsp's CPU1 parts in {name})=LICENSE-MPL-2.0"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
