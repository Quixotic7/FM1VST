# SPDX-License-Identifier: GPL-3.0-only
# SATIE-1 0.1.3-beta by OCKM Studio (https://github.com/OCKM-STUDIO/SATIE-1, tag v0.1.3-beta = 757c8b2): ten Erik Satie
# pieces as an evolving soundtrack, a fork of PERF-1 (deamonSLINKY, from before its 0.17.38 sample kits), itself of
# HYP-1 (RedtailWorks) and AMB-1 (Charles Vestal), on the plat layout. No stable release on GitHub (every tag is a
# pre-release): pinned the Firmware Hub's latest, 0.1.3-beta (its source tree/v0.1.3-beta). The plat glue
# (core-glue/plat/README.md) over the unmodified submodule, from PERF-1's glue; the instrument (dsp/amb.c with the FM6
# engine and SATIE's scores and parts) its own unit, as the firmware builds it. Both units with EN_SATIE1, as the
# release workflow builds it (EN_SATIE1=1 build.sh --release). Generate: tools/build.py generate() writes
# felucca_font.h (gen_font.py: Chakra Petch, OFL); the scores (satie_data.*, satie_music.inc), dsp/pats.h,
# sint_tab.h, the DX voices (fm6_dy.h, fm6_rom.h, fm6_patches.h) and the boot picture (satie_art.h) are committed
# headers. The version: the tag's; the screen's string is the release's, "SATIE-1 0.1.3-BETA" (core_satie1.c)
set(_satie1 ${CMAKE_SOURCE_DIR}/cores/SATIE-1)
set(_satie1_ver 0.1.3-beta)
fm1_add_core(satie1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_satie1} UNIT core_satie1.c DESC core_satie1_desc.c
             EXTRA_SOURCES satie1_amb.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h
             VERSION ${_satie1_ver}
             FLAGS -ffp-contract=off
             CREDITS "SATIE-1 by OCKM Studio, a fork of PERF-1 by deamonSLINKY, of HYP-1 by RedtailWorks and of AMB-1 by Charles Vestal, on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X and FoMni. The FM6 engine, the USB MIDI host and the TRS MIDI fix from Melodee by Kerem Kilic (Ellic Studio), after Dexed (Pascal Gauthier) on MSFA (Raph Levien, Google, Apache-2.0). The DY voices: DX7 banks published as public domain (Bobby Blues' and Dave Benson's DX7 pages). The music: Erik Satie, from the Mutopia Project's editions (Gymnopedies 1-3 by Evin Robertson, public domain, Gnossiennes 1-3 by Knute Snortum and Frederic Duperray, CC BY-SA 4.0) and David Cooke's public-domain MIDI of the Ogives. Dattorro's plate reverb from FoMni. Ideas from Tuna by delirioux (and Marbles by Emilie Gillet). Fonts: Chakra Petch (Cadson Demak), Barlow (OFL-1.1)."
             INCLUDES ${_satie1}/firmware/src/dsp ${_satie1}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). It plays from power-on. The licence texts: its GPL,
# its LICENSING.md, the score notes (satie/SOURCES.txt: the Gnossiennes' CC BY-SA 4.0 editions), the fonts' OFL
# (Chakra Petch on the screen, Barlow in assets/fonts/) and the Apache-2.0 of MSFA's parts (fm6_tables.h; not in its
# repository: PERF-1's copy, licences/perf1/)
fm1_add_rfm1(satie1
             AUTHORS "OCKM Studio"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "Score sources and their licences ({name})=satie/SOURCES.txt"
                           "OFL-1.1 (the Chakra Petch font in {name})=assets/fonts/ChakraPetch-OFL.txt"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "Apache-2.0 (MSFA's parts of the FM engine in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/perf1/Apache-2.0.txt")
