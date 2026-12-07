# SPDX-License-Identifier: GPL-3.0-only
# FuMi-1 1.1.1 (https://github.com/cartesive/fumi-1, tag fumi-1.1.1 = fc1aa4d; GPL-3.0-only), a shigin conductor after
# the Suiko ST-50 (two rows of keys, the key set in honsū, equal or its own just tuning, a koto and twelve more sounds on
# a 6-op FM engine, a looper), on FoMni: the plat glue (core-glue/plat/README.md) over the unmodified submodule, ZEN-1's
# glue (ZEN-1 is a fork of FuMi-1); the instrument (dsp/fumi.c) its own unit, as tools/build.py builds it (O2_UNITS).
# Generate: tools/build.py generate() writes felucca_font.h (Barlow, OFL); the kanji (fumi_kanji.h: Noto Sans CJK JP,
# OFL), the FM tables and the patches (its own, written as operator settings: no DX7 factory data) are committed.
# Scaffolded by RFM1Manager from zen1's glue, ported by hand.
set(_fumi ${CMAKE_SOURCE_DIR}/cores/fumi-1)
set(_fumi_ver 1.1.1)
fm1_add_core(fumi ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fumi} UNIT core_fumi.c DESC core_fumi_desc.c
             EXTRA_SOURCES fumi_fumi.c
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "FuMi-1 by cartesive, on FoMni by Charles Vestal (Felucca by Leo Kuroshita of Hügelton Instruments, by way of X0X).\nThe 6-operator FM: msfa (Google Inc., Pascal Gauthier), Apache-2.0.\nThe Barlow Semi Condensed font and the kanji from Noto Sans CJK JP, SIL OFL 1.1."
             GEN felucca_font.h PYTHON_NEEDS raqm
             VERSION ${_fumi_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_fumi}/firmware/src/dsp ${_fumi}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). No RUN_ARGS: the keys play the koto from power-on.
# The licence texts: its GPL, its LICENSING.md, msfa's Apache-2.0, the fonts' OFL
fm1_add_rfm1(fumi AUTHORS "cartesive"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
