# SPDX-License-Identifier: GPL-3.0-only
# AISLING 1.9 by Stephen Cummins (github.com/stephencummins/fm1-aisling, tag v1.9 = c797cc9, the release
# "AISLING 1.9"): Irish ambient music that plays itself (harps, flute, drone), a fork of NACHTFAHRT (Cranky Man),
# itself of DUB-1 and AMB-1, on the plat layout. NACHTFAHRT's glue (core-glue/plat/README.md) over the unmodified
# submodule, with AISLING's USB link (app/link.c: the web editor, F0 7D 41 4C) and RUN4 CTL (app/run4.c, F0 7D 52 34)
# on plat_sx.h; the instrument (dsp/amb.c with seq.c) its own unit, and the RUN4 CTL SDK's two files (MIT) their own,
# as the firmware builds them (tools/build.py O2_UNITS, OS_UNITS). Generate: tools/build.py generate() writes
# felucca_font.h (gen_font.py: Barlow, Fraunces, Uncial Antiqua, OFL) and ann_words.h (gen_words.py: the screen reader's words link)
set(_aisling ${CMAKE_SOURCE_DIR}/cores/fm1-aisling)
set(_aisling_ver 1.9)
fm1_add_core(aisling ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_aisling} UNIT core_aisling.c
             DESC core_aisling_desc.c
             EXTRA_SOURCES aisling_amb.c aisling_run4ctl.c aisling_r4p.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h ann_words.h PYTHON_NEEDS raqm
             VERSION ${_aisling_ver}
             FLAGS -ffp-contract=off
             CREDITS "AISLING by Stephen Cummins, a fork of NACHTFAHRT by Cranky Man, of DUB-1 by sbegueria and of AMB-1 by Charles Vestal, on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X and FoMni. Dattorro's plate reverb from FoMni. Shimmer, Choir and the Atmospheres' noise after Felucca and Skiff. Pluck after fm1_open's pluck.c (Electrosmith, Emilie Gillet, M-VAVE: DaisySP, MIT). RUN4 CTL SDK 0.2.1 by Eugen Schott (MIT). Fonts: Barlow, Fraunces, Uncial Antiqua (OFL-1.1)."
             INCLUDES ${_aisling}/firmware/src/dsp ${_aisling}/firmware/src/app ${_aisling}/firmware/src/run4ctl)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md (with
# the MIT notice of Pluck), the RUN4 CTL SDK's MIT licence and the fonts' OFL. It plays from power-on (ui_init:
# en_play(1)): no RUN_ARGS
fm1_add_rfm1(aisling
             AUTHORS "Stephen Cummins"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the RUN4 CTL SDK in {name})=firmware/src/run4ctl/LICENSE-MIT"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Fraunces font in {name})=assets/fonts/Fraunces-OFL.txt"
                           "OFL-1.1 (the Uncial Antiqua font in {name})=assets/fonts/UncialAntiqua-OFL.txt")
