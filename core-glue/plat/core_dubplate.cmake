# SPDX-License-Identifier: GPL-3.0-only
# DUBPLATE 0.9.3 by Kyle Werle (https://github.com/KyleWerle/DUBPLATE, tag v0.9.3 = 660f008): a dubstep groovebox, a
# fork of DARK-1 (Polystellarflow), itself of PERF-1 (deamonSLINKY), HYP-1 (RedtailWorks) and AMB-1 (Charles
# Vestal), on the plat layout. The plat glue (core-glue/plat/README.md) over the unmodified submodule, from PERF-1's
# glue; the instrument (dsp/amb.c with the FM6 engine and DUBPLATE's sections) its own unit, as the firmware builds
# it. Generate: tools/build.py generate() writes felucca_font.h (gen_font.py: DUBPLATE's own BDF faces,
# assets/fonts/dp-*.bdf); the styles (dsp/dk_styles.h), the voices (fm6_dark.h), the scenes and the boot card are
# committed headers. The version: the release's, which tools/build.py --release 0.9.3 passes as EN_VERSION (app.h's
# own default, for a build without --release, is still "0.9.1" at v0.9.3, so it is not read from there).
set(_dubplate ${CMAKE_SOURCE_DIR}/cores/DUBPLATE)
set(_dubplate_ver 0.9.3)
fm1_add_core(dubplate ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dubplate} UNIT core_dubplate.c DESC core_dubplate_desc.c
             EXTRA_SOURCES dubplate_amb.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h
             VERSION ${_dubplate_ver}
             FLAGS -ffp-contract=off
             CREDITS "DUBPLATE by Kyle Werle, a fork of DARK-1 by Polystellarflow, of PERF-1 by deamonSLINKY, of HYP-1 by RedtailWorks and of AMB-1 by Charles Vestal, on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X and FoMni. The FM6 engine from Melodee by Kerem Kilic (Ellic Studio), after Dexed (Pascal Gauthier) on MSFA (Raph Levien, Google, Apache-2.0). DARK-1's FM voices (original patch data). Dattorro's plate reverb from FoMni. DUBPLATE's styles, pieces, sections, screens, scenes and typeface are its own. GPL-3.0-only."
             INCLUDES ${_dubplate}/firmware/src/dsp ${_dubplate}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md and the
# Apache-2.0 of MSFA's parts (fm6_tables.h; not in its repository: PERF-1's copy, licences/perf1/). Its typeface is
# its own (GPL). RUN_ARGS: PLAY tapped before the chord: the boot card takes the first press (PLAY drops the piece;
# any other button or key goes to the Play screen stopped, the manual's section 2), then the keys play over the piece
fm1_add_rfm1(dubplate AUTHORS "Kyle Werle (KyleWerle)" RUN_ARGS --tap 10
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (MSFA's parts of the FM engine in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/perf1/Apache-2.0.txt")
