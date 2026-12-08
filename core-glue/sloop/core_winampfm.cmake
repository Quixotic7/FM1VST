# SPDX-License-Identifier: GPL-3.0-only
# winampFM Synth 0.12 (https://github.com/hericdk/winampFM, tag v0.12 = 8b34321, a lightweight tag: GitHub has no
# release objects; release/winampfm-0.12.fwsc in the tree, the Hub's winampfm 0.12, which it marks beta), by Hericdk:
# Winamp 2.x-style screens (the main window, the sounds as a playlist, effects on equalizer sliders, 28 full-screen
# visualizers) over SLOOP 2.6, one core. The firmware is in firmware/ (SOURCE): its own tools/build.py, firmware/src.
# Its felucca.c is SLOOP's without cpu1.c (no second core) and ui_vis.c, with ui_winamp.c after ui_menu.c; its main.c
# plays a power-on light show and jingle (boot_keys, after FM1 Quest's): the SLOOP-family glue (core-glue/sloop) as
# FM1CORE_SL_SLOOP, with winampfm_hook/ (-iquote, searched before the -I paths: a ui_menu.c that brings ui_winamp.c in
# after the firmware's own, an empty ui_vis.c, a cpu1.h / cpu1.c with nothing in them, a main.c that runs boot_keys'
# steps on the glue's clock), after core_fm1quest (the same author's hook pattern). The release build is a plain
# ./build.sh (no --release: its X.Y rule has no room for 0.12): identity FM-1_900 (the Hub's), the version string
# ui.c's "winampFM 0.12". The generate step is tools/build.py generate() (icons, tables, samples, drum kits, the SLOOP
# logo, the Pixelify Sans / Jacquarda Bastarda fonts from FM1 Quest, the FM6 patches, the player's two hand-drawn pixel
# fonts, the video clips), then pack_gfx (LZ4 of the fonts).
# GATED (the owner's call of 2026-12-07: hosted only), for what it compiles in:
#   - two pixel-art clips captured from existing videos (assets/vidpix/STUDY: the Lofi Girl animation; RACCOON: the
#     dancing-raccoon meme), through tools/gen_vidpix.py -> wfm_vidpix.h (ui_winamp.c GV_STUDY / GV_RACCOON), with no
#     source or licence given;
#   - assets/icons.png (tools/gen_icons.py -> felucca_icons.h), the Hügelton icon atlas, all rights reserved (as SLOOP);
#   - Winamp's look and its slogan "IT REALLY WHIPS THE LLAMA'S ASS" in the marquee (ui_winamp.c; its own drawing
#     code, no Winamp bitmaps; the README: not affiliated with Winamp).
set(_wfm ${CMAKE_SOURCE_DIR}/cores/winampFM)
set(_wfm_ver 0.12)
fm1_add_core(winampfm ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_wfm}/firmware UNIT core_winampfm.c
             DESC core_winampfm_desc.c FAMILY sloop LICENSE GPL-3.0-only
             GATED "compiles in pixel-art clips of the Lofi Girl animation and the dancing-raccoon video (assets/vidpix) with no source or licence, and the Hügelton icon atlas (as SLOOP)"
             CREDITS "winampFM Synth by Hericdk (github.com/hericdk/winampFM): Features from winampFM Synth by Hericdk, its author asks for this credit.\nFM1 Quest by Hericdk, where its screens started. Built on SLOOP by isod89, itself built on Felucca by Leo Kuroshita (Hugelton Instruments).\nFonts: Pixelify Sans, Jacquarda Bastarda 9 and Terminus (SIL OFL 1.1). FM6: msfa (Google Inc., Pascal Gauthier), Apache-2.0. Samples: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi, CC0.\nNot affiliated with Winamp. Winamp is a trademark of its owner."
             GEN felucca_icons.h felucca_tables.h felucca_samples.h felucca_drumkits.h sloop_logo.h felucca_qfont.h
                 felucca_fm6.h wfm_font.h wfm_vidpix.h
             PYTHON_NEEDS numpy
             FLAGS "-iquote${CMAKE_CURRENT_LIST_DIR}/winampfm_hook"
             VERSION ${_wfm_ver})
# the .rfm1 (cmake/FM1Rfm1.cmake; docs/RFM1.md): its GPL, its LICENSING.md (the Felucca assets' terms), msfa's
# Apache-2.0 (fm6_core.c's header names it; the tree has no copy: FM1 Quest's, licences/fm1quest/), the CC0 samples'
# provenance, the fonts' OFL (Terminus; Pixelify Sans and Jacquarda Bastarda 9, baked by gen_quest_font.py:
# QUEST-FONTS.txt and the licence text, licences/fm1quest/).
fm1_add_rfm1(winampfm AUTHORS "Hericdk" MEMORY_MIB 16
             HOSTED_DESPITE_GATE "the Lofi Girl and dancing-raccoon clips and the Hügelton icon atlas compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/fm1quest/Apache-2.0.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (the Quest fonts in {name}: notice)=assets/fonts/QUEST-FONTS.txt"
                           "OFL-1.1 (Pixelify Sans, Jacquarda Bastarda 9 in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/fm1quest/OFL-1.1-quest-fonts.txt")
