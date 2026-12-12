# SPDX-License-Identifier: GPL-3.0-only
# Wirfahrn 1.0.2 by LordAskaron (alb:bis) (github.com/alb-bis/Wirfahrn, tag v1.0.2 = de8af85, the release
# "Wirfahrn 1.0.2"): a generative electronic music machine, a fork of NACHTFAHRT (Cranky Man), itself a fork of DUB-1
# and AMB-1, on the plat layout. The plat glue (core-glue/plat/README.md) over the unmodified submodule, from
# NACHTFAHRT's glue; the instrument (dsp/amb.c with seq.c, fm.c, the SEA table and the piano) its own unit, as the
# firmware builds it. Generate: tools/build.py generate() writes felucca_font.h (gen_font.py: Barlow, OFL) and
# ann_words.h (gen_words.py: the screen reader's words link)
set(_wirfahrn ${CMAKE_SOURCE_DIR}/cores/Wirfahrn)
fm1_add_core(wirfahrn ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_wirfahrn} UNIT core_wirfahrn.c
             DESC core_wirfahrn_desc.c
             EXTRA_SOURCES wirfahrn_amb.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h ann_words.h PYTHON_NEEDS raqm
             VERSION 1.0.2
             FLAGS -ffp-contract=off
             CREDITS "Wirfahrn by LordAskaron (alb:bis), a fork of NACHTFAHRT by Cranky Man, of DUB-1 by sbegueria and of AMB-1 by Charles Vestal, on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X and FoMni. Dattorro's plate reverb from FoMni. Shimmer, Choir and the Atmospheres' noise after Felucca and Skiff. Pluck after fm1_open's pluck.c (Electrosmith, Emilie Gillet, M-VAVE: DaisySP, MIT). The SEA codec after Daninet/sea-codec (Dani Biro, MIT) as in fm1_open. The FM voices after fm1_open's demo recipes (M-VAVE) with MSFA's envelope (Google, Pascal Gauthier: Apache-2.0). The Piano and the Rain: three notes of the VCSL Kawai grand (Versilian Studios, CC0). Fonts: Barlow, Terminus (OFL-1.1)."
             INCLUDES ${_wirfahrn}/firmware/src/dsp ${_wirfahrn}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md (with
# the MIT notice of Pluck and the origins of the SEA code and the piano) and the fonts' OFL. It plays from power-on
# (ui_init: en_play(1)): no RUN_ARGS
# rd1: the knob row as drawn, live labels and readouts (core_wirfahrn.c, common/rd_cols.h)
fm1_add_rfm1(wirfahrn WANTS rd1
             AUTHORS "LordAskaron (alb:bis)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
