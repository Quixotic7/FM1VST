# SPDX-License-Identifier: GPL-3.0-only
# DØG-5 0.5.1 by ZIGGY (DØGS) (https://github.com/vincentzsk-prod/dog5, tag v0.5.1 = c7942bd): a live analog-style
# synth, a fork of OberVave 1.5.3. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/dog5,
# on its own host shim tests/host.c (OBV_HOST + OBV_WASM), as its browser player web/sim/sim.c builds it. The app is
# one unit, firmware/src/obervave.c, as tools/build.py builds it (no board or feature defines in a release).
# The headers in firmware/gen are committed (NO_GEN). The version and the package identity are tools/build.py
# --release 0.5.1's: APP_VER "0.5.1", FM-1_54460051 (core_dog5.c).
# The .pool section attribute (gfx.c, obv_*.h, dog5_*.h) Mach-O rejects becomes an alignment (FLAGS).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_dog5 ${CMAKE_SOURCE_DIR}/cores/dog5)
set(_dog5_ver 0.5.1)
fm1_add_core(dog5 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dog5}
             UNIT core_dog5.c DESC core_dog5_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "DØG-5 by ZIGGY (DØGS): the Psych Chain, the live tricks, the 32 programs, the four scenes, the dog and the boot animation. A fork of OberVave 1.5.3 by zvenson (the synth), on Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. The fonts: Terminus Font and Yatra One (the wordmark), SIL Open Font License 1.1. The full notices: the release's licences/cores/dog5/ (NOTICE, LICENSING.md)."
             NO_GEN VERSION ${_dog5_ver} DEFINES APP_VER="${_dog5_ver}"
             INCLUDES ${_dog5}/firmware/src ${_dog5}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)")
dinghy_core(dog5 core_dog5.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, NOTICE and LICENSING.md, the OFL of Terminus and of Yatra
# One (the wordmarks drawn as bitmaps in firmware/gen). rfm1_run plays its chord: no RUN_ARGS
fm1_add_rfm1(dog5 AUTHORS "ZIGGY (DØGS)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "NOTICE ({name})=NOTICE"
                           "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (the Yatra One font in {name})=docs/play/brand/OFL-YatraOne.txt")
