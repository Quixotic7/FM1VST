# SPDX-License-Identifier: GPL-3.0-only
# MIN-1 0.2.2 by Reytian (https://github.com/Reytian/fm1-min1, tag v0.2.2 = 85c26d3): a self-playing minimalist
# ensemble after Philip Glass, built on AMB-1 at d4a211c (Charles Vestal; X0X, FoMni, Felucca), on the plat layout.
# The plat glue (core-glue/plat/README.md) over the unmodified submodule, from HYP-1's glue (the nearest AMB-1 fork:
# main.c, main_fm1.c, plat_fm1.c and storage.c differ only by MIN-1's song objects, its boot card and the overload
# guard); the instrument (dsp/min.c) its own unit, as the firmware builds it (tools/build.py O2_UNITS). Generate:
# tools/build.py generate() writes felucca_font.h (gen_font.py's "barlow" set: Barlow Semi Condensed, OFL). The
# version: the release's, which tools/build.py --release 0.2.2 passes as EN_VERSION (app.h: "DEV" otherwise).
set(_min1 ${CMAKE_SOURCE_DIR}/cores/fm1-min1)
set(_min1_ver 0.2.2)
fm1_add_core(min1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_min1} UNIT core_min1.c DESC core_min1_desc.c
             EXTRA_SOURCES min1_min.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h
             VERSION ${_min1_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_min1}/firmware/src/dsp ${_min1}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). It plays from power-on (ui_init: en_play(1)). The
# licence texts: its GPL, its LICENSING.md and the fonts' OFL (Barlow on the screen, Terminus in assets/fonts/)
fm1_add_rfm1(min1
             AUTHORS "Reytian"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
