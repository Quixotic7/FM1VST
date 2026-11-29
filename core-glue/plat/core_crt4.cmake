# SPDX-License-Identifier: GPL-3.0-only
# CRT-4 1.0.0 (https://github.com/devrvega/CRT-4, tag v1.0.0 = 661fc79; GPL-3.0-only): a four-track groovebox with the
# sound chips of nine game consoles, each with its own animated scene, on LCD-4, IND-1 and AMB-1's plat layout. The
# plat glue (core-glue/plat/README.md) over the unmodified submodule, after NACHTFAHRT's; the instrument (dsp/crt4.c
# with the consoles' engines) its own unit, as the firmware builds it. Generate: tools/build.py generate() writes
# felucca_font.h (gen_font.py: Barlow, OFL, and CRT-4's own pixel font) and crt4_bank.h (tools/bank/gen.sh: the sample
# bank, every sample synthesized by gen_bank.c, built with the host's cc)
set(_crt4 ${CMAKE_SOURCE_DIR}/cores/CRT-4)
set(_crt4_ver 1.0.0)
fm1_add_core(crt4 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_crt4} UNIT core_crt4.c DESC core_crt4_desc.c
             EXTRA_SOURCES crt4_crt4.c
             FAMILY plat LICENSE GPL-3.0-only
             GEN felucca_font.h crt4_bank.h PYTHON_NEEDS raqm
             VERSION ${_crt4_ver}
             FLAGS -ffp-contract=off
             CREDITS "CRT-4 by devrvega, built on LCD-4, IND-1 and AMB-1 (Charles Vestal), on Felucca's platform layer (Leo Kuroshita, Hügelton Instruments) through X0X and FoMni. Every sample is synthesized, none recorded. Fonts: CRT-4's own pixel font (GPL-3.0-only), Barlow Semi Condensed (The Barlow Project Authors, OFL-1.1), Terminus (Dimitar Zhekov, OFL-1.1). The consoles' names say only what a sound is modelled on. Not affiliated with their makers."
             INCLUDES ${_crt4}/firmware/src/dsp ${_crt4}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): its GPL, its LICENSING.md, the fonts' OFL
fm1_add_rfm1(crt4 RUN_ARGS --press PLAY@3000
             AUTHORS "devrvega"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
