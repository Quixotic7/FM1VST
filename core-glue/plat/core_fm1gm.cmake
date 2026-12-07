# SPDX-License-Identifier: GPL-3.0-only
# FM1-GM (https://github.com/jartificer/fm1-gm, tag v1.2.0 = 7a40a75; GPL-3.0-only), a General MIDI sound module and
# 16-track sequencer (Felucca's platform, by way of X0X and FoMni): the plat glue (core-glue/plat/README.md) over the
# unmodified submodule, FM1-TRAX's glue (the same author's later fork of this platform) without the tracker. The
# device's unity build (main.c: the UI, the settings and song slots, the store, the editor's link) is core_fm1gm.c;
# the GM engine and the sequencer are their own units, as tools/build.py builds them (O2_UNITS: fm1gm_*.c, -O2,
# -ffp-contract=off). Generated, by tools/build.py generate(): the screen font (tools/gen_font.py, Barlow and Terminus,
# Pillow with libraqm) and the sample tables (tools/gen_wavetable.py, from assets/soundfont/fm1gm.sf2: a reduced Fluid
# R3 GM, MIT). Scaffolded by RFM1Manager from trax's glue, ported by hand.
set(_fm1gm ${CMAKE_SOURCE_DIR}/cores/fm1-gm)
set(_fm1gm_ver 1.2.0)
fm1_add_core(fm1gm ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fm1gm} UNIT core_fm1gm.c DESC core_fm1gm_desc.c
             EXTRA_SOURCES fm1gm_gm.c fm1gm_seq.c
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "FM1-GM by jartificer, on Felucca's platform (Felucca by Leo Kuroshita of Hügelton Instruments, X0X and FoMni by Charles Vestal).\nThe instruments and drums: a reduced Fluid R3 GM SoundFont by Frank Wen and Toby Smithe, MIT License.\nThe Barlow Semi Condensed and Terminus fonts, SIL OFL 1.1."
             GEN felucca_font.h gm_wavetable.h PYTHON_NEEDS raqm
             VERSION ${_fm1gm_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_fm1gm}/firmware/src/dsp ${_fm1gm}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). No RUN_ARGS: the keys play the selected track's
# instrument (track 1, the piano) from power-on
fm1_add_rfm1(fm1gm AUTHORS "jartificer"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "Licensing notes ({name})=LICENSING.md"
                           "MIT (the Fluid R3 GM SoundFont, reduced, in {name})=assets/soundfont/LICENSE"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
