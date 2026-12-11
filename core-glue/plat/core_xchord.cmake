# SPDX-License-Identifier: GPL-3.0-only
# FM1-xchord 0.4.4 by XRCST (github.com/xrcstrecords/fm1-xchord, tag v0.4.4 = fe7c0a1, the release "FM1-xchord
# 0.4.4", which its author still calls a beta): a chord and scale MIDI controller with a 16-step sequencer and a small
# preview sound, on AMBx's platform (AMB-1's Felucca layout). The plat glue (core-glue/plat/README.md) over the
# unmodified submodule: the device unity build's app (core/: xc_app.c, xchord.c, xc_synth.c) with xc_main.c's
# platform and loop redone in core_xchord.c on the HAL half. Generate: tools/build.py generate() writes
# felucca_font.h (gen_font.py: its default set, Barlow, OFL)
set(_xchord ${CMAKE_SOURCE_DIR}/cores/fm1-xchord)
set(_xchord_ver 0.4.4)
fm1_add_core(xchord ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_xchord} UNIT core_xchord.c
             DESC core_xchord_desc.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h PYTHON_NEEDS raqm
             VERSION ${_xchord_ver}
             FLAGS -ffp-contract=off
             CREDITS "FM1-xchord by XRCST. Platform from AMBx (a fork of Charles Vestal's AMB-1) on Felucca by Leo Kuroshita (Hugelton Instruments). Key sensing from Velo, Bluetooth MIDI from Optimist (w0ts), installer from fm1-dock (Joakim Eriksson). Font: Barlow (OFL-1.1)."
             INCLUDES ${_xchord}/core ${_xchord}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL and the font's OFL. A MIDI
# controller whose preview sound is OFF until chosen (FX: SOUND): the run test turns it on (FX to the SOUND page,
# K1 one step: EPIANO, HOME back to PERFORMANCE) before the chord
fm1_add_rfm1(xchord
             AUTHORS "XRCST"
             RUN_ARGS --settle 2000 --press FX@500 --press FX@800 --press FX@1100 --turn K1@1400:1 --press HOME@1700
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt")
