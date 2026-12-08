# SPDX-License-Identifier: GPL-3.0-only
# FM1 Quest build 43 (https://github.com/hericdk/fm1-quest, tag quest-43 = 70bc927, 2026-11-02; the release
# fm1-quest-43.fwsc, the Hub's fm1quest), by Hericdk: a pixel-art RPG on SLOOP 2.8.4 (Felucca's line). Its felucca.c is
# SLOOP's without ui_vis.c and with ui_quest.c after ui_menu.c; its main.c plays a power-on light show and phrase
# (boot_keys): the SLOOP-family glue (core-glue/sloop) as FM1CORE_SL_SLOOP, with fm1quest_hook/ (-iquote, searched
# before the -I paths: an empty ui_vis.c, a ui_menu.c that brings ui_quest.c in after the firmware's own, a main.c that
# runs boot_keys' steps on the glue's clock). The release build is build.yml's plain ./build.sh: identity FM-1_900,
# the version string ui.c's "0.9" (the release is numbered by the workflow run: 43).
# NOT GATED here (the owner's call): it compiles assets/icons.png (tools/gen_icons.py -> felucca_icons.h), the Hugelton
# icon atlas (the same file as SLOOP's, which is GATED: all rights reserved, its GPL section 7 permission needs asset
# terms not yet published). Third-party art: the boss scene's goblins are cut from Zneeke's "goblin scout v5"
# silhouette pack (itch.io; the source PNGs not in the repo, the generated header committed: assets/quest/goblin).
set(_fm1quest ${CMAKE_SOURCE_DIR}/cores/fm1-quest)
set(_fm1quest_ver 43)
fm1_add_core(fm1quest ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fm1quest} UNIT core_fm1quest.c
             DESC core_fm1quest_desc.c FAMILY sloop LICENSE GPL-3.0-only
             GATED "compiles in the Hügelton icon atlas (as SLOOP) and goblin sprites cut from Zneeke's itch.io goblin scout pack, which the repository does not license"
             CREDITS "FM1 Quest by Hericdk (https://fm1.quest, github.com/hericdk/fm1-quest): its author asks for this credit.\nBuilt on SLOOP by isod89, itself built on Felucca by Leo Kuroshita (Hugelton Instruments). sloop-web-emu by sabliran.\nGoblin sprites: Zneeke. Fonts: Pixelify Sans, Jacquarda Bastarda 9 and Terminus (SIL OFL 1.1). FM6: msfa (Google Inc., Pascal Gauthier), Apache-2.0. Samples: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi, CC0."
             GEN felucca_drumkits.h felucca_fm6.h felucca_icons.h felucca_qfont.h felucca_qgames.h felucca_qgob.h
                 felucca_qmaga.h felucca_qrec.h felucca_qsprites.h felucca_qtitle.h felucca_qult.h felucca_samples.h
                 felucca_tables.h sloop_logo.h
             PYTHON_NEEDS numpy
             FLAGS "-iquote${CMAKE_CURRENT_LIST_DIR}/fm1quest_hook"
             VERSION ${_fm1quest_ver})
# the .rfm1 (cmake/FM1Rfm1.cmake; docs/RFM1.md): its GPL, its LICENSING.md (the Felucca assets' terms), msfa's
# Apache-2.0 (fm6_core.c's header names it; the tree has no copy: licences/fm1quest/), the CC0 samples' provenance, the
# fonts' OFL (Terminus; Pixelify Sans and Jacquarda Bastarda 9, baked by gen_quest_font.py: QUEST-FONTS.txt and the
# licence text, licences/fm1quest/).
fm1_add_rfm1(fm1quest AUTHORS "Hericdk" MEMORY_MIB 16
             HOSTED_DESPITE_GATE "the Hügelton icon atlas and the itch.io sprites compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/fm1quest/Apache-2.0.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (the Quest fonts in {name}: notice)=assets/fonts/QUEST-FONTS.txt"
                           "OFL-1.1 (Pixelify Sans, Jacquarda Bastarda 9 in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/fm1quest/OFL-1.1-quest-fonts.txt")
