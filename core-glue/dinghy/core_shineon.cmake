# SPDX-License-Identifier: GPL-3.0-only
# Shine On 3.5.2 by zvenson (https://github.com/zvenson/shineon, tag v3.5.2 = 9d72c82): a string ensemble with the
# panel, sequencer and effects chain of OberVave. The Dinghy family glue (core-glue/dinghy/) over the unmodified
# submodule cores/shineon, on its own host shim tests/host.c (OBV_HOST + OBV_WASM), as its browser simulator
# web/sim/sim.c builds it. The app is one unit, firmware/src/shineon.c, as tools/build.py builds it.
# The headers in firmware/gen are committed (NO_GEN). The version and the package identity are tools/build.py
# --release 3.5.2's: APP_VER "3.5.2", FM-1_9635 (core_shineon.c).
# The .pool section attribute (gfx.c, shn_*.h, shineon.c) Mach-O rejects becomes an alignment (FLAGS).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_shineon ${CMAKE_SOURCE_DIR}/cores/shineon)
set(_shineon_ver 3.5.2)
fm1_add_core(shineon ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_shineon}
             UNIT core_shineon.c DESC core_shineon_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Shine On by zvenson: the string engine, the ensemble, the programs and the screen, with the panel, sequencer and effects chain of OberVave (zvenson), on Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. The FM-1 Mirror's screen_mirror module by Patrick F. Kellogg (MIT). GPL-3.0-only. The font: Terminus Font, SIL Open Font License 1.1. Who made what: the release's LICENSING.md."
             NO_GEN VERSION ${_shineon_ver} DEFINES APP_VER="${_shineon_ver}"
             INCLUDES ${_shineon}/firmware/src ${_shineon}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)")
dinghy_core(shineon core_shineon.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the Terminus font's OFL and the screen
# mirror's MIT (Patrick F. Kellogg, compiled in though idle here). rfm1_run plays its chord: no RUN_ARGS
fm1_add_rfm1(shineon AUTHORS "zvenson"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE")
