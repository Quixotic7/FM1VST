# SPDX-License-Identifier: GPL-3.0-only
# Hungry Travis 797 (https://github.com/adamcharleswilsonmusic-code/Hungry-Travis, tag fm1-797 = d32278e, the release
# "Hungry Travis FM-1_797"; the hub's version 2026.11.10): Trust This Mechanism's spoon-feeding balance game, a fork of
# the same author's Fart Machine One (FoMni's layout), its firmware in fm1/. The plat glue (core-glue/plat/README.md)
# over the unmodified submodule, after core_fartmachine (the platform files are Fart Machine One 1.1.0's, unchanged);
# the sound (fm1/firmware/src/dsp/omni.c) its own unit. The version: the release's tag and package identity
# (FM-1_797, tools/build.py PRODUCT: no X.Y version in the source).
# Generated as fm1/tools/build.py generate() makes them: build/gen/ht_voice_bank.h (import_ht_audio.py: the thirteen
# voice clips' committed IMA ADPCM bank, assets/audio/ht_voice_bank.ima, checked against its manifest),
# felucca_tables.h (gen_tables.py) and felucca_font.h (gen_font.py: Terminus, Barlow Semi Condensed, Lilita One).
# Content: the thirteen character recordings and the reference drawing are the author's own (Adam Wilson: LICENSING.md,
# LICENSING-REVIEW.md "expressly authorized this public project upload"), with no separate media licence; no samples of
# others. The tables keep msfa's derivation notice (Apache-2.0).
set(_ht ${CMAKE_SOURCE_DIR}/cores/Hungry-Travis)
fm1_add_core(hungrytravis ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ht} UNIT core_hungrytravis.c
             DESC core_hungrytravis_desc.c EXTRA_SOURCES hungrytravis_omni.c
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "Hungry Travis by Adam Wilson (Trust This Mechanism), GPL-3.0-only, with his own character drawing and voice recordings. Its platform: Felucca by Leo Kuroshita (Hügelton Instruments) through X0X and FoMni by Charles Vestal. Lookup tables after msfa (Google Inc., Apache-2.0). The screen's type: Terminus (Dimitar Toshkov Zhekov), Barlow Semi Condensed (The Barlow Project Authors) and Lilita One (Juan Montoreano), SIL OFL 1.1. Independent firmware, not endorsed by M-VAVE."
             GEN ht_voice_bank.h felucca_tables.h felucca_font.h GEN_ROOT fm1 PYTHON_NEEDS raqm
             VERSION 797
             FLAGS -ffp-contract=off
             INCLUDES ${_ht}/fm1/firmware/src ${_ht}/fm1/firmware/src/dsp ${_ht}/fm1/firmware/src/app)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the firmware's own (its LICENSE,
# LICENSING.md, THIRD_PARTY_NOTICES.md, msfa's Apache-2.0 and notice for the tables, the fonts' OFL). Not the JieLi
# SDK's Apache-2.0 (vendor/ac79: device packages only).
# RUN_ARGS: GLO loads the first bean (the game starts with an empty spoon and the ambient melody plays from power-on).
fm1_add_rfm1(hungrytravis RUN_ARGS --press GLO@1500
             AUTHORS "Trust This Mechanism"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Third-party notices ({name})=THIRD_PARTY_NOTICES.md"
                           "Apache-2.0 (msfa, the tables in {name})=fm1/LICENSES/Apache-2.0-msfa.txt"
                           "msfa notice ({name})=fm1/LICENSES/msfa-NOTICE.txt"
                           "OFL-1.1 (the Terminus font in {name})=fm1/assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (the Barlow font in {name})=fm1/assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Lilita One font in {name})=fm1/assets/fonts/LilitaOne-OFL.txt")
