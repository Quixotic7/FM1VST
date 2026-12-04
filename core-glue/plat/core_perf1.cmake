# SPDX-License-Identifier: GPL-3.0-only
# PERF-1 1.1.0 by deamonSLINKY (https://github.com/deamonSLINKY/PERF-1, tag v1.1.0 = 81c2c4e): a fork of HYP-1 (RedtailWorks), itself a fork of AMB-1 (Charles Vestal), on the plat
# layout. The plat glue (core-glue/plat/README.md) over the unmodified submodule, from HYP-1's glue; the instrument
# (dsp/amb.c with the FM6 engine) its own unit, as the firmware builds it. Generate: tools/build.py generate() writes
# felucca_font.h (gen_font.py: Chakra Petch, OFL); dsp/pats.h, sint_tab.h, the DX voices (fm6_dy.h),
# the sampled kits and DJ snips (smpkits.h, djsmp.h), the boot picture and the guest pieces are committed headers
set(_perf1 ${CMAKE_SOURCE_DIR}/cores/PERF-1)
fm1_add_core(perf1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_perf1} UNIT core_perf1.c DESC core_perf1_desc.c
             EXTRA_SOURCES perf1_amb.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h PYTHON_NEEDS raqm
             VERSION 1.1.0
             FLAGS -ffp-contract=off
             CREDITS "PERF-1 by deamonSLINKY, a fork of HYP-1 by RedtailWorks and of AMB-1 by Charles Vestal, on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X and FoMni. The FM6 engine, the USB MIDI host and the TRS MIDI fix from Melodee by Kerem Kilic (Ellic Studio), after Dexed (Pascal Gauthier) on MSFA (Raph Levien, Google, Apache-2.0). The DX voices: DX7 banks published as public domain (Bobby Blues' and Dave Benson's DX7 pages). The DJ snips: CC0 recordings from freesound.org by jacksonacademyashmore, CAT-FOX_ALEX and Reitanna. Guest pieces by Golfhole and Roj. Dattorro's plate reverb from FoMni. Ideas from Tuna by delirioux (and Marbles by Emilie Gillet). Fonts: Chakra Petch (Cadson Demak), Barlow, Terminus (OFL-1.1)."
             INCLUDES ${_perf1}/firmware/src/dsp ${_perf1}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md and the
# fonts' OFL (Chakra Petch on the screen; Barlow and Terminus in assets/fonts/), and the Apache-2.0 of MSFA's parts
# (fm6_tables.h; not in its repository: licences/perf1/)
# rd1: its knob row as drawn, live labels and readouts (core_perf1.c, common/rd_cols.h). READOUT_TEST's LEVEL: 24 to
# 0.17, 84 since the factory piece's new tuning (0.17.85: amb.c {0, 8, P_PAD, 75})
fm1_add_rfm1(perf1 WANTS rd1
             READOUT_TEST --keys none --min-rms 0 --press ENV@4100 --turn K1@4450:1 --turn K4@4750:1 --settle 4900 --seconds 0.15
                          --expect-readout ctl_3_LEVEL_=_84 --expect-readout ctl_6_DETUNE_=_31
             AUTHORS "deamonSLINKY"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Chakra Petch font in {name})=assets/fonts/ChakraPetch-OFL.txt"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "Apache-2.0 (MSFA's parts of the FM engine in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/perf1/Apache-2.0.txt")
