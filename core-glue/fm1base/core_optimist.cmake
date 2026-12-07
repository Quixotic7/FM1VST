# SPDX-License-Identifier: GPL-3.0-only
# Optimist 0.5 (https://github.com/w0ts/optimist, tag v0.5 = 0aa4a21), by Henri David (w0ts) and contributors: a
# modular groovebox firmware from SLOOP and Felucca whose release is an fm1-base app (fm1base/optimist, on w0ts's
# fm1-base fork: the nested submodule fm1base = w0ts/fm1-base @ 03094bd, fm1base/bsp = felucca-bsp @ 7a9d4da), built
# in flavours by its builder. This core is the default flavour, mots-config (the release's
# optimist-0.5-mots-config.fwsc): ANALOG 2, DIGITAL, PHASE, PLAITS, STRINGS, PROPHET, CS80, PHYS, ACID, CZ, JUNO, NOISE,
# FM6's five voice packs, the drum synth with the X0X 909 and 808 kits.
# Its .gitmodules names fm1base by git@github.com:w0ts/fm1-base.git (ssh): a clone without an ssh key fails there; the
# https URL works (git -c url.https://github.com/.insteadOf=git@github.com: submodule update --init --recursive).
# Not the SLOOP family (the manager's guess): Optimist's own firmware (firmware/src, SLOOP-derived) is the "classic"
# build; the release runs that tree's audio core and UI as an fm1-base app. core_optimist.c embeds fm1-base's host
# simulator (host/plat_host.c, PLAT_WEB), as fm1-base's tools/build.py --rfm1 does, with the defines and include paths
# that build gives it for this release (FELUCCA_ID FM-1_709000500, APP_VERSION "0.5", fm1.toml's parts through
# opt_flags, the slot FM1B_APP_END 0xCE000 of the configuration's MEMORY step); the app's o2 units (optimist/core) are
# EXTRA_SOURCES, each with the configuration's switches (-include felucca_config.h) as build.py's o2_objects compiles
# them. The generate step (optimist_gen.py): Optimist's builder writes the configuration, then fm1-base's main()
# through generate() (build/gen; the app's gen_optimist.py: build/optgen, Optimist's own generated headers).
set(_opt ${CMAKE_SOURCE_DIR}/cores/optimist)
set(_opt_ver 0.5)
set(_opt_app ${_opt}/fm1base/optimist)
set(_opt_gen ${_opt_app}/build/optgen)
set(_opt_o2 core/opt_core.c core/opt_fpu_a2m.c core/opt_fpu_acid.c core/opt_fpu_p5.c core/opt_fpu_x0x.c core/opt_pff.c)
list(TRANSFORM _opt_o2 PREPEND ../../cores/optimist/fm1base/optimist/)
fm1_add_core(optimist ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_opt} UNIT core_optimist.c DESC core_optimist_desc.c
             EXTRA_SOURCES ${_opt_o2}
             FAMILY fm1base LICENSE GPL-3.0-only
             GATED "the mots-config flavour compiles in the X0X 909 kit with ER-99's 909 hi-hat samples, whose origin Optimist's LICENSING.md leaves open (possibly TR-909 recordings), as X0X"
             CREDITS "Optimist by Henri David (w0ts) and the Optimist contributors (github.com/w0ts/optimist), GPL-3.0-only: built on SLOOP by isod89 and Felucca by Leo Kuroshita (Hügelton Instruments), the release an app on fm1-base by Charles Vestal (MPL-2.0) over felucca-bsp (Hügelton Instruments). Parts from Melodee (Kerem Kilic, Ellic Studio), Clipper (3dSam), Mini-Tone (Stephane Schmitz, after reSID by Dag Lem), CS-1 (twochannels), X0X (Charles Vestal: ACID with Open303 by Robin Schmidt and TB-3PO, the X0X 909 and 808 kits after 9W9, 8W8 and ER-99), Flowstate (Zakaria Chowdhury), Jangada (zednaked), Caravel (bonszaimusic), fm-106 (PatttF, after Ultramaster KR-106), DaisySP, Rings and Plaits (Emilie Gillet), MAME's uPD933 (Devin Acker), Airwindows, MSFA and Dexed, sc808. Samples: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi, CC0. Fonts: Terminus and Barlow, SIL OFL 1.1. The full notices: LICENSING.md."
             GEN felucca_font.h ann_words.h GEN_ROOT fm1base/optimist
             GEN_PYTHON "__import__('runpy').run_path('${CMAKE_CURRENT_LIST_DIR}/optimist_gen.py')"
             GEN_OUTPUTS fm1base/optimist/build/optgen/felucca_config.h fm1base/optimist/build/optgen/felucca_tables.h
                         fm1base/optimist/build/optgen/felucca_samples.h fm1base/optimist/build/optgen/felucca_drumkits.h
                         fm1base/optimist/build/optgen/x0x_drum_samples.h fm1base/optimist/build/optgen/felucca_wavetables.h
                         fm1base/optimist/build/optgen/felucca_colors.h fm1base/optimist/build/optgen/felucca_param_help.h
                         fm1base/optimist/build/optgen/felucca_bank.h
             PYTHON_NEEDS raqm numpy
             SUBMODULES_RECURSIVE
             VERSION ${_opt_ver}
             DEFINES PLAT_HOST PLAT_WEB PLAT_RFM1 FM1B_USB_HOST=1 FM1B_SD=1 FM1B_LCD_PANEL=1 FM1B_XDATA2=1
                     FM1B_HEADPHONES=1 FM1B_COMPANION=1 FM1B_CPU2=1 FM1B_CACHE_RAM=4 FM1B_SD_AHEAD=16 FM1B_SD_FINE=1
                     FM1_SD_SCK_HD=1 FM1B_BLE=1 FELUCCA_ID="FM-1_709000500" APP_VERSION="0.5"
                     FM1B_APP_END=0xce000u FL_APP_END=0xce000u
             FLAGS -ffp-contract=off -std=gnu99
             INCLUDES ${_opt}/fm1base/host ${_opt}/fm1base/device ${_opt}/fm1base/include ${_opt}/fm1base/lib ${_opt_app}
                      ${_opt_app}/build/gen ${_opt_gen} ${_opt}/firmware/src)
list(TRANSFORM _opt_o2 PREPEND ${CMAKE_CURRENT_LIST_DIR}/)
set_source_files_properties(${_opt_o2} PROPERTIES
    COMPILE_OPTIONS "-w;-ffp-contract=off;-std=gnu99;-include;${_opt_gen}/felucca_config.h;-I${_opt_app}/core")
# the .rfm1 (cmake/FM1Rfm1.cmake; docs/RFM1.md): 8 MiB as fm1-base's own (fm1.toml rfm1_memory_mib's default). The
# licence texts: Optimist's GPL, its LICENSING.md and LICENSES/ (Apache-2.0, BSD, GPL-2.0 reSID, MIT, MPL-2.0), the
# samples' CC0 attribution, fm1-base's and felucca-bsp's MPL-2.0 and the fonts' OFL.
fm1_add_rfm1(optimist AUTHORS "Henri David" MEMORY_MIB 8
             HOSTED_DESPITE_GATE "ER-99's 909 hi-hat samples compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (in {name})=LICENSES/Apache-2.0.txt"
                           "BSD-1-Clause (FatFs in {name})=LICENSES/BSD-1-Clause-FatFs.txt"
                           "BSD-2-Clause (micro-ecc in {name})=LICENSES/BSD-2-Clause-micro-ecc.txt"
                           "BSD-3-Clause (the uPD933 model in {name})=LICENSES/BSD-3-Clause-uPD933.txt"
                           "GPL-2.0 (reSID in {name})=LICENSES/GPL-2.0-reSID.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Felucca-Engines in {name})=LICENSES/MIT-Felucca-Engines.txt"
                           "MIT (Open303 in {name})=LICENSES/MIT-Open303.txt"
                           "MIT (Plaits in {name})=LICENSES/MIT-Plaits.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (TB-3PO in {name})=LICENSES/MIT-TB3PO.txt"
                           "MIT (Airwindows in {name})=LICENSES/MIT-airwindows.txt"
                           "MIT (sc808 in {name})=LICENSES/MIT-sc808.txt"
                           "MPL-2.0 ({name})=LICENSES/MPL-2.0.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "MPL-2.0 (fm1-base in {name})=fm1base/LICENSE"
                           "LICENSING.md (fm1-base in {name})=fm1base/LICENSING.md"
                           "felucca-bsp LICENSE (in {name})=fm1base/bsp/LICENSE"
                           "OFL-1.1 (the Barlow font in {name})=fm1base/assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=fm1base/assets/fonts/Terminus-LICENSE.txt")
