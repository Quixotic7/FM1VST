# SPDX-License-Identifier: GPL-3.0-only
# RAVE FM 2 2.0 (https://github.com/MorrisKraken/ravefm2, tag v2.0 = 0c7cc88; Maxime's early hardcore groovebox:
# GPL-3.0-only, on the Felucca / JIANT FM platform). Its own glue family (core-glue/ravefm/) over the unmodified
# submodule: not a browser-unit Felucca fork (no web/emu/felucca_web.c), but RAVE FM's code (firmware/rfm/engine, the
# sound, the music and the screens) on a small board API (firmware/rfm/include/fm1.h), which the device serves from
# its platform unit (firmware/src/ravefm.c: rfm_board.c, rfm_main.c) and this core's unit (core_ravefm2.c) serves on
# the ABI. The engine's units are their own units, compiled as tools/build_ravefm.py compiles them for the device: every
# firmware/rfm/engine/*.c but rfm_libc.c (the device's freestanding libc and 64-bit helpers: the host's libc here, as
# the author's PC simulator, tools/host/build.sh), with its ENGINE_FLAGS (-DTB_LITE=0 -DTB_DANCE=0 -DTB_MEL_STEPS=128
# -DTB_HAS_USER_BRK=1 -DTB_HAS_DLY_HIFI=0 -DTB_BRK3 -DRFM2 -fno-common), firmware/rfm/include as a quote path (fm1.h;
# the C library is the host's), firmware/rfm/engine and firmware/rfm/gen on the path. The full sample data (no
# TB_SMP_LITE): build_ravefm.py's first try, the one the device gets unless it overflows its slot (whether the v2.0
# release fell back to the lighter set is not recorded in the repository). Nothing generated here: firmware/rfm/gen is
# committed (NO_GEN). VERSION 2.0 (the tag); the firmware says "RAVE FM 2" (ravefm.c FELUCCA_VERSION) and answers the
# updater as FM-1_RAVEFM2 (build_ravefm.py PRODUCT).
# GATED (the breaks and the 909 kit, see fm1_add_core); hosted on RemoteFM1FW only, the owner's call of 2026-12-07: a
# gated core builds only with -DFM1_PUBLIC_BUILD=OFF.
set(_rf ${CMAKE_SOURCE_DIR}/cores/ravefm2)
set(_rf_ver 2.0)
set(_rf_eng_rel ../../cores/ravefm2/firmware/rfm/engine)
set(_rf_eng tb_909.c tb_acid.c tb_akick.c tb_app.c tb_break.c tb_drumx.c tb_dsp.c tb_engine.c tb_fx.c tb_hall.c
            tb_ins.c tb_kick.c tb_rave.c tb_store.c tb_synth.c rfm_ui.c)
list(TRANSFORM _rf_eng PREPEND ${_rf_eng_rel}/)
fm1_add_core(ravefm2 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_rf} UNIT core_ravefm2.c DESC core_ravefm2_desc.c
             EXTRA_SOURCES ${_rf_eng}
             FAMILY ravefm LICENSE GPL-3.0-only
             CREDITS "RAVE FM 2 by Maxime (MorrisKraken), GPL-3.0-only: the engine, its interface, art and tools. Built on the open FM-1 platform of Felucca by Leo Kuroshita (Hügelton Instruments) and JIANT FM by Juan Ignacio Antonucci (Juan Jiant), GPL-3.0-only. Inter Tight font (The Inter Project Authors), SIL OFL 1.1. The kicks, the 909 kit and the breaks are packed into the firmware with the author's permission (LICENSING.md: SOUNDS-LICENCE to be filled in by the author)."
             GATED "compiles in the AMEN, THINK and HOT PANTS breaks and a 909 kit marked personal use, with sampled kicks (firmware/rfm/gen/tb_break_data.h, tb_909_data.h, tb_kick_smp.h), whose SOUNDS-LICENCE LICENSING.md leaves unfilled"
             NO_GEN
             VERSION ${_rf_ver}
             FLAGS -ffp-contract=off)
foreach(_f IN LISTS _rf_eng)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES COMPILE_OPTIONS
        "-std=gnu99;-w;-ffp-contract=off;-fno-common;-DTB_LITE=0;-DTB_DANCE=0;-DTB_MEL_STEPS=128;-DTB_HAS_USER_BRK=1;-DTB_HAS_DLY_HIFI=0;-DTB_BRK3;-DRFM2;-iquote;${_rf}/firmware/rfm/include;-I${_rf}/firmware/rfm/engine;-I${_rf}/firmware/rfm/gen")
endforeach()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL, LICENSING.md (its notice
# on the sounds), Inter Tight's OFL (ui_fonts.h). Not the platform parts this core does not build (msfa, Fukiai,
# CMUdict, fm1-clk320, the Bluetooth stack's MPL, the other fonts: the device's platform unit and the web pages).
# No RUN_ARGS: the power-on project is empty (PLAY plays nothing), but the keys play the selected track, the kick.
fm1_add_rfm1(ravefm2 AUTHORS "Maxime (MorrisKraken)"
             HOSTED_DESPITE_GATE "the AMEN, THINK and HOT PANTS breaks, the personal-use 909 kit and the sampled kicks without a sounds licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt")
