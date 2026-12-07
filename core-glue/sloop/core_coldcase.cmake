# SPDX-License-Identifier: GPL-3.0-only
# COLD CASE 1.0 (https://github.com/saulofilho/cold-case-fm1, tag v1.0 = e2b7fc2), by saulofilho: a lo-fi noir
# groovebox grown out of KARMA 3.1 (SLOOP's line), on Felucca. Its felucca.c is KARMA's plus cases.c, stakeout.c and
# lean.c: the SLOOP-family glue (core-glue/sloop) as FM1CORE_SL_KARMA, on one core (CC_DUAL_CORE 0, its single-core
# build), with coldcase_hook/ (-iquote, searched before the -I paths: its ui_menu.c brings the three units in where
# felucca.c has them, around the firmware's own ui_menu.c). The release build (tools/build.py --release 1.0: the
# version string "1.0", the identity FM-1_1955). Elements' Ominous Voice is C++ (firmware/mi, MIT; elx.cc its way
# in, stmlib): built as EXTRA_SOURCES with the flags of its own host build (tools/plx_host.sh); Plaits (PRISM) is not
# built since 0.7 (CC_PRISM 0, build.py skips plx.cc and plaits/).
# Not gated: COLD CASE builds without Felucca's assets (no assets/icons.png: gen_icons.py writes no icons, FELUCCA_ICONS
# 0); its samples are CC0 (assets/samples-cc0); its pictures are its own pixel art.
set(_coldcase ${CMAKE_SOURCE_DIR}/cores/cold-case-fm1)
set(_coldcase_ver 1.0)
set(_coldcase_cc
    ../../cores/cold-case-fm1/firmware/mi/elements/dsp/multistage_envelope.cc
    ../../cores/cold-case-fm1/firmware/mi/elements/dsp/ominous_voice.cc
    ../../cores/cold-case-fm1/firmware/mi/elements/resources.cc
    ../../cores/cold-case-fm1/firmware/mi/elx.cc
    ../../cores/cold-case-fm1/firmware/mi/stmlib/dsp/atan.cc
    ../../cores/cold-case-fm1/firmware/mi/stmlib/dsp/units.cc
    ../../cores/cold-case-fm1/firmware/mi/stmlib/utils/random.cc)
fm1_add_core(coldcase ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_coldcase} UNIT core_coldcase.c
             DESC core_coldcase_desc.c FAMILY sloop LICENSE GPL-3.0-only
             EXTRA_SOURCES ${_coldcase_cc}
             INCLUDES ${_coldcase}/firmware/mi
             CREDITS "COLD CASE by saulofilho (github.com/saulofilho/cold-case-fm1), after KARMA by Ariel Muchnik and SLOOP by isod89, based on Felucca by Leo Kuroshita (Hugelton Instruments). Elements, Clouds and Grids by Emilie Gillet. LXR-02 drum voices by Erica Synths (not affiliated). TB-303 engine and line generator from X0X by Charles Vestal (Open303 by Robin Schmidt). Juno DCO, filter and chorus from FM-106 by PatttF. FM6: msfa (Google Inc., Pascal Gauthier), Apache-2.0. Samples: Versilian Studios VSCO-2 CE and VCSL, Sonic Pi, CC0. Screen font: Terminus, SIL OFL 1.1. The full notices: LICENSING.md."
             GEN felucca_font.h felucca_icons.h felucca_tables.h felucca_samples.h felucca_drumkits.h cc_logo.h ann_words.h
             PYTHON_NEEDS numpy
             DEFINES FELUCCA_VERSION="1.0"
             FLAGS "-iquote${CMAKE_CURRENT_LIST_DIR}/coldcase_hook"
             VERSION ${_coldcase_ver})
list(TRANSFORM _coldcase_cc PREPEND ${CMAKE_CURRENT_LIST_DIR}/)
set_source_files_properties(${_coldcase_cc} PROPERTIES
    COMPILE_OPTIONS "-w;-std=c++11;-fno-exceptions;-fno-rtti;-ffp-contract=off" COMPILE_DEFINITIONS "TEST")
# the .rfm1 (cmake/FM1Rfm1.cmake; docs/RFM1.md): its GPL, its LICENSING.md, msfa's Apache-2.0, Plaits' MIT notice (the
# Mutable Instruments code: Elements, Clouds), the LXR-02 notice, the CC0 samples' provenance and the Terminus font's
# OFL (the screen font). The C++ units see firmware/cxx (no C++ library in the module), as KARMA's.
fm1_add_rfm1(coldcase AUTHORS "saulofilho" MEMORY_MIB 16
             INCLUDES ${_coldcase}/firmware/cxx
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (Elements, Clouds in {name})=LICENSES/MIT-plaits.txt"
                           "LXR-02 notice (Erica Synths, in {name})=LICENSES/LXR-NOTICE.md"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
