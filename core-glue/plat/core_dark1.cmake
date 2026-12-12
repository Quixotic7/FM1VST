# SPDX-License-Identifier: GPL-3.0-only
# DARK-1 1.0.7 by Polystellarflow (https://github.com/sparky480v/Dark-1, tag v1.0.7 = 518372a): dark-music firmware,
# twenty-one dark genres with ten pieces each and Wander, a modification of PERF-1 (deamonSLINKY, from its 0.14.6),
# itself of HYP-1 (RedtailWorks) and AMB-1 (Charles Vestal), on the plat layout. The plat glue
# (core-glue/plat/README.md) over the unmodified submodule, from PERF-1's and SATIE-1's glue; the instrument
# (dsp/amb.c with the FM6 engine, the genres and DARK-1's own FM voices) its own unit, as the firmware builds it.
# Generate: tools/build.py generate() writes felucca_font.h (gen_font.py: Chakra Petch, OFL); the pieces
# (dark_presets.h), the FM voices (fm6_dark.h, tools/gen_dark_fm.py) and sint_tab.h are committed headers.
# The version: the tag's; the identity and the screen's string are build.py --release 1.0.7's (core_dark1.c)
set(_dark1 ${CMAKE_SOURCE_DIR}/cores/Dark-1)
set(_dark1_ver 1.0.7)
fm1_add_core(dark1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dark1} UNIT core_dark1.c DESC core_dark1_desc.c
             EXTRA_SOURCES dark1_amb.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h
             VERSION ${_dark1_ver}
             FLAGS -ffp-contract=off
             CREDITS "DARK-1 by Polystellarflow, a modification of PERF-1 by deamonSLINKY, of HYP-1 by RedtailWorks and of AMB-1 by Charles Vestal, on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X and FoMni. The FM6 engine from Melodee by Kerem Kilic (Ellic Studio), after Dexed (Pascal Gauthier) on MSFA (Raph Levien, Google, Apache-2.0). The dark FM voices: original patch data written for DARK-1. Dattorro's plate reverb from FoMni. Ideas from Tuna by delirioux (and Marbles by Emilie Gillet). Fonts: Chakra Petch (Cadson Demak), Barlow, Terminus (OFL-1.1)."
             INCLUDES ${_dark1}/firmware/src/dsp ${_dark1}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md, the
# fonts' OFL (Chakra Petch on the screen; Barlow and Terminus in assets/fonts/) and the Apache-2.0 of MSFA's parts
# (fm6_tables.h; not in its repository: PERF-1's copy, licences/perf1/)
fm1_add_rfm1(dark1
             AUTHORS "Polystellarflow"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Chakra Petch font in {name})=assets/fonts/ChakraPetch-OFL.txt"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "Apache-2.0 (MSFA's parts of the FM engine in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/perf1/Apache-2.0.txt")
