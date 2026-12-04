# SPDX-License-Identifier: GPL-3.0-only
# SPAMPY 1.2 r080 (the author's release v1.2-r080 of github.com/Spampy-Droid/SPAMPY-0.0-r949, its source published only
# as the release asset SPAMPY-1.2-r080-SOURCE.zip; built from the mirror https://github.com/Quixotic7/spampy-fm1-source,
# tag v1.2-r080 = a6456fe: the zip unchanged, plus the author's licence files), by Spampy-Droid: a five-track synthwave
# groovebox grown out of SLOOP 2.7.1, on Felucca (PROPHET, SID and CZ from Melodee 1.4.1, OBERVAVE from OberVave, five
# built-in games). Its felucca.c includes what SLOOP's does: the SLOOP-family glue (core-glue/sloop) as SLOOP, over the
# unmodified submodule cores/spampy. The generate step is build.py's: generate(), then main()'s copy of
# firmware/src/synthwave_miami.h (the boot picture) over build/gen/sloop_logo.h. The identity and version string are
# build.py's --release rule for 1.2-r080 (the author's spampy-1.2-r080.fwsc): FM-1_080, "SPAMPY 1.2".
# GATED (the owner's call, 2026-12-03: hosted only), for three things it compiles in:
#   - 17 voices copied byte for byte from M-VAVE's FM-1 factory bank (assets/fm1-original/
#     FM-1_factory_128voices_packed.bin, through tools/gen_fm6_patches.py FM6_EXTRA); no build switch leaves them out
#   - Hugelton Instruments' icon atlas assets/icons.png, all rights reserved (LICENSING.md); the author's build has
#     them on (icons.c: FELUCCA_ICONS=0 would leave them out)
#   - the KAVINSKY drum kit, the first kit (drums.c DRUM_KAVINSKY 0): 16 MMP_EP3_*_One_Shot_*.wav recordings
#     (assets/kavinsky, tools/gen_samples.py kavinsky_kit), apparently a third-party sample pack, no source or licence
#     stated; no build switch leaves them out
set(_spampy ${CMAKE_SOURCE_DIR}/cores/spampy)
set(_spampy_ver 1.2-r080)
fm1_add_core(spampy ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_spampy} UNIT core_spampy.c
             DESC core_spampy_desc.c FAMILY sloop LICENSE GPL-3.0-only
             GATED "compiles in 17 voices copied byte for byte from M-VAVE's FM-1 factory bank (FM6_EXTRA), Hugelton Instruments' icon atlas assets/icons.png (all rights reserved), and the KAVINSKY drum kit's 16 MMP_EP3 recordings (assets/kavinsky) with no source or licence stated"
             CREDITS "SPAMPY by Spampy-Droid (github.com/Spampy-Droid/SPAMPY-0.0-r949), based on SLOOP by isod89 and Felucca by Leo Kuroshita (Hugelton Instruments), GPL-3.0-only. PROPHET, SID and CZ engines from Melodee by Kerem Kilic (Ellic Studio), the CZ engine with Devin Acker's uPD933 model (MAME, BSD-3-Clause). OBERVAVE from OberVave by zvenson. FM6: msfa (Google Inc., Pascal Gauthier), Apache-2.0. PHYS: DaisySP and Rings (Electrosmith, Emilie Gillet), MIT. Samples: Versilian Studios VSCO-2 CE and VCSL, CC0. Prophet-5 factory programs: Sequential. Screen font: Terminus, SIL OFL 1.1. The KAVINSKY kit's recordings (MMP_EP3) have no stated source or licence."
             GEN felucca_font.h felucca_icons.h felucca_tables.h felucca_samples.h felucca_drumkits.h felucca_fm6.h
                 sloop_logo.h p5_tables.h
             GEN_PYTHON "(__import__('build').generate(), __import__('shutil').copyfile('firmware/src/synthwave_miami.h', 'build/gen/sloop_logo.h'))"
             PYTHON_NEEDS numpy
             DEFINES FELUCCA_ID="FM-1_080" FELUCCA_VERSION="SPAMPY 1.2"
             VERSION ${_spampy_ver})
# the .rfm1 (cmake/FM1Rfm1.cmake; docs/RFM1.md; gated, built as a hosted file: HOSTED_DESPITE_GATE): its GPL, its
# LICENSING.md, msfa's Apache-2.0 (FM6), the uPD933 model's BSD-3-Clause (CZ), OberVave's LICENSING.md, the Terminus
# font's OFL (the screen font, gen_font.py), the CC0 samples' attribution (PIANO, VIBES, FLUTE) and the Prophet-5
# programs' origin note (Sequential's factory data). The PHYS engine's MIT notices are in its sources.
fm1_add_rfm1(spampy
             AUTHORS "Spampy-Droid" MEMORY_MIB 16
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "BSD-3-Clause (the uPD933 model in {name})=LICENSES/BSD-3-Clause-uPD933.txt"
                           "OberVave LICENSING.md ({name})=LICENSES/OberVave-LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "Prophet-5 factory programs (Sequential, in {name})=assets/MELODEE-PROPHET-ORIGIN.md"
             HOSTED_DESPITE_GATE "built as the author releases it, including the KAVINSKY samples, hosted on RemoteFM1FW only, the owner's call of 2026-12-03")
