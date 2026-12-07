# SPDX-License-Identifier: GPL-3.0-only
# Rick Wright 0.15 by Arctecto (Rodrigo Albano) (https://github.com/rodrigoalbanovfx/rick-wright, tag v0.15 = 398787c):
# a tribute to Richard Wright's keyboards (48 programs on four engines, ten drum kits, a four-track phrase looper),
# forked from OberVave 3.6.1 (zvenson). The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule
# cores/rick-wright, on its own host shim tests/host.c (RW_HOST + RW_WASM, OberVave's OBV_HOST / OBV_WASM renamed).
# The app is one unit, firmware/src/rickwright.c, as tools/build.py builds it. The headers in firmware/gen are
# committed (rw_bank.h, rw_tables.h, rw_migrate.h, felucca_font.h: NO_GEN). The version and the package identity are
# tools/build.py --release 0.15's: APP_VER "0.15", FM-1_4315 (core_rickwright.c).
# Compiled in: no samples; every program and kit is synthesised (the program names are Pink Floyd song titles, a nod;
# LICENSING.md: no code, samples or data of the instruments named), the Terminus font (OFL), the FM-1 Mirror's
# screen_mirror is not in this tree.
# The .pool section attribute Mach-O rejects becomes an alignment (FLAGS).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_rickwright ${CMAKE_SOURCE_DIR}/cores/rick-wright)
set(_rickwright_ver 0.15)
fm1_add_core(rickwright ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_rickwright}
             UNIT core_rickwright.c DESC core_rickwright_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             GATED "draws the Dark Side of the Moon prism (Pink Floyd's album art) on every screen, with programs named after Pink Floyd songs"
             CREDITS "Rick Wright by Arctecto (Rodrigo Albano): the instrument, its engines, the bank, the loops and the screen, forked from OberVave 3.6.1 by zvenson, on Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. A non-commercial tribute, not made or endorsed by Pink Floyd or by any instrument maker named. The font: Terminus Font, SIL Open Font License 1.1. Who made what: the release's LICENSING.md."
             NO_GEN VERSION ${_rickwright_ver} DEFINES APP_VER="${_rickwright_ver}"
             INCLUDES ${_rickwright}/firmware/src ${_rickwright}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)")
dinghy_core(rickwright core_rickwright.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the Terminus font's OFL.
# rfm1_run plays its chord: no RUN_ARGS
fm1_add_rfm1(rickwright AUTHORS "Arctecto (Rodrigo Albano)" "zvenson (OberVave, Dinghy)"
             HOSTED_DESPITE_GATE "the Dark Side of the Moon prism art and Pink Floyd song names: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
