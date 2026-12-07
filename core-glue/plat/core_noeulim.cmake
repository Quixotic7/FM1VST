# SPDX-License-Identifier: GPL-3.0-only
# Noeulim 1.1 (https://github.com/Uendeligh/noeulim-fm1-source, tag v1.1 = 24bc871; GPL-3.0-only): six ink-wash
# landscapes whose events become ambient music, on ZEN-1 (aceyprime), FuMi-1 (cartesive) and FoMni. The plat glue
# (core-glue/plat/README.md) over the unmodified submodule, from ZEN-1's glue; the instrument (dsp/fumi.c) its own
# unit, as the firmware builds it. Generate: tools/build.py generate() writes felucca_font.h (gen_font.py: Open Sans,
# Apache-2.0); the recordings (CC0, Freesound), the patches, the tables and (1.1) the scenes' painted art
# (scene_art.h, scene_spr.h: the author's, made with an image model) are committed headers. Not gated.
set(_noeulim ${CMAKE_SOURCE_DIR}/cores/noeulim)
set(_noeulim_ver 1.1)
fm1_add_core(noeulim ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_noeulim} UNIT core_noeulim.c DESC core_noeulim_desc.c
             EXTRA_SOURCES noeulim_fumi.c
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "Noeulim by Uendeligh, built on ZEN-1 (aceyprime), FuMi-1 (cartesive), FoMni (Charles Vestal) and Felucca (Leo Kuroshita, Hügelton Instruments), with engine parts from Felucca and GR!MM. The FM core: msfa (Google, Pascal Gauthier), Apache-2.0. The modal resonator: DaisySP (Electrosmith, Emilie Gillet), MIT. Nature recordings from Freesound (BurghRecords, Anya_Media, Defelozedd94), CC0. Font: Open Sans (Steve Matteson, Google), Apache-2.0."
             GEN felucca_font.h PYTHON_NEEDS raqm
             VERSION ${_noeulim_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_noeulim}/firmware/src/dsp ${_noeulim}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md, msfa's and
# Open Sans's Apache-2.0, DaisySP's MIT, and the recordings' sources (CC0). It starts stopped (ui_init: PLAY or a MIDI
# Start): PLAY, then time for the scene's notes (a quiet instrument, as the firmware's own simulator has it)
fm1_add_rfm1(noeulim RUN_ARGS --press PLAY@2000 --settle 8000
             AUTHORS "Uendeligh"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "Apache-2.0 (the Open Sans font in {name})=LICENSES/Apache-2.0-OpenSans.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "CC0-1.0 (the recordings in {name}: their sources)=assets/sounds/README.md")
