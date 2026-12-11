# SPDX-License-Identifier: GPL-3.0-only
# PlayLoop FM 2.1.1 (https://github.com/PerplexOn/playloop-fm, tag v2.1.1 = c497134; GPL-3.0-only), Perplex On's port of
# their Playdate drum machine PlayLoop: its own glue family (core-glue/playloop/) over the unmodified submodule. Not a
# Felucca fork (no felucca.c, no plat.h, no web/emu/felucca_web.c): a portable application (app/*.c, pl_platform.h)
# and a device adapter on felucca-bsp (firmware/playloop/fm1_main.c); its browser build (web/emu.c) is the app with
# stubs. The unit (core_playloopfm.c) redoes the device adapter's work on the ABI; the app's thirteen files are their
# own units, as tools/build.py (and web/build.sh) build them. Nothing generated: the Roobert table
# (app/pl_font_roobert.h) is committed (NO_GEN). The version and identity are tools/build.py --release 2.1.1's
# (the release workflow): PL_VERSION "2.1.1", FM-1_97020101.
# Compiled in: no samples (the 48 factory sounds are synth settings transcribed from PlayLoop's main.lua, by the same
# author); Roobert 10 Bold (Panic Inc., from the Playdate SDK, CC BY 4.0, unmodified, rasterised); the bsp's ota.c
# (Leo Kuroshita, MPL-2.0) for the M-UPGRADE identity.
set(_pl ${CMAKE_SOURCE_DIR}/cores/playloop-fm)
set(_pl_ver 2.1.1)
set(_pl_app_rel ../../cores/playloop-fm/app)
set(_pl_app pl_engine.c pl_gfx.c pl_data.c pl_rand.c pl_seq.c pl_lab.c pl_undo.c pl_store.c pl_ui.c pl_draw.c
            pl_splash.c pl_grid.c pl_main.c)
list(TRANSFORM _pl_app PREPEND ${_pl_app_rel}/)
fm1_add_core(playloopfm ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_pl} UNIT core_playloopfm.c DESC core_playloopfm_desc.c
             EXTRA_SOURCES ${_pl_app}
             FAMILY playloop LICENSE GPL-3.0-only
             CREDITS "PlayLoop FM by Perplex On (PlayLoop for Playdate: the original sounds, sequencer concept and design), GPL-3.0-only. Built on felucca-bsp by Leo Kuroshita (@kurogedelic), Hügelton Instruments (boot, drivers, the update entry ota.c), MPL-2.0.\nThe font: Roobert 10 Bold by Panic Inc. (Playdate version, from the Playdate SDK), CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/), not modified, rasterised into app/pl_font_roobert.h.\nM-VAVE and FM-1 belong to their respective owners."
             NO_GEN
             VERSION ${_pl_ver}
             DEFINES PL_VERSION="${_pl_ver}"
             INCLUDES ${_pl}/app
             FLAGS -ffp-contract=off)
foreach(_f IN LISTS _pl_app)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES COMPILE_OPTIONS "-w;-ffp-contract=off")
endforeach()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL (the app and the adapter
# this unit follows), the bsp's MPL-2.0 (ota.c), README.md (its "License and credits": the Roobert font's CC BY 4.0
# attribution). RUN_ARGS: PLAY starts the pattern (the first start's four-on-the-floor demo; the chord's white keys
# set steps). After the 3 s splash: a press that ends the splash is swallowed (pl_main.c)
fm1_add_rfm1(playloopfm AUTHORS "Perplex On"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "MPL-2.0 (felucca-bsp in {name})=LICENSES/MPL-2.0-felucca-bsp.txt"
                           "README.md ({name}: licence and credits, the Roobert font's CC BY 4.0)=README.md"
             RUN_ARGS --press PLAY@3500)
