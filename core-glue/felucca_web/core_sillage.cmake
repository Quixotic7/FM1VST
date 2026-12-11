# SPDX-License-Identifier: GPL-3.0-only
# Sillage 3.9.1 (https://github.com/lelacnoir-lab/Sillage, tag v3.9.1 = 2cbbc24): T-TAURI's eight-track groovebox, a fork
# of Skiff (illuminus5) on Felucca. The felucca_web family's core (fw_core.h over the firmware's own
# web/emu/felucca_web.c, unmodified, plus chain_simple.c: core_sillage.c), modelled on core_skiff, the FM-1 board.
# Built as the release (recompiler-fm1.sh, BUILDING.md): from the "verified generated headers" the author commits
# (generated/*.h, which the script copies to build/gen; at the pin build/gen/ holds the same files, byte for byte),
# never regenerated, so NO_GEN: build.py generate() does not reproduce them (gen_samples.py's compact step asserts
# the offsets of a SILLAGE_SAMPLE_RATE=13230 run and stops on any other). FELUCCA_CDC 0 (the web unit's default as the
# release's), SILLAGE_UI_COMPACT is a device size option only (tools/size_fns.py). FELUCCA_VERSION "Sillage 3.8"
# (felucca.c's default: the release is built without --release).
# Content: SLICE's BREAK and FUNK loops are Skiff's, AI-generated with the YuE2 music model (assets/breaks/ATTRIBUTION.txt)
# as in Skiff (public, the owner's call of 2026-10-22). The Studio Dry kit is Virtuosity Drums (Versilian Studios and
# Karoryfer Samples, CC0 1.0, assets/studio-dry/ATTRIBUTION.md); the SAMPLE sets VSCO-2 CE / VCSL (CC0 1.0). The
# five WAVETABLE banks are generated from formulas (tools/gen_sillage_wave.py).
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_sillage ${CMAKE_SOURCE_DIR}/cores/Sillage)
set(_sillage_ver 3.9.1)
fm1_add_core(sillage ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sillage} UNIT core_sillage.c
             DESC core_sillage_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Sillage by T-TAURI (lelacnoir-lab), a fork of Skiff by illuminus5, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. DRUM-X from JIANT FM (juanjiant-bit, GPL-3.0). DaisySP and Rings (Electrosmith, Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. Fonts: Barlow Condensed (SIL OFL 1.1), the Fukiai icon font (MIT). Samples: VSCO-2 CE and VCSL, and the Studio Dry kit from Virtuosity Drums (Versilian Studios and Karoryfer Samples), CC0 1.0. SLICE's BREAK and FUNK loops are AI-generated: cut from drum takes made with the YuE2 music model by Multimodal Art Projection (m-a-p), published under YuE2's permission for creators to distribute its output (assets/breaks/ATTRIBUTION.txt). Its own licensing notes:"
             CREDITS_FILES LICENSING.md
             NO_GEN
             VERSION ${_sillage_ver} DEFINES FELUCCA_VERSION="Sillage 3.8")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). RUN_ARGS: none (the keys play the first track's sound)
fm1_add_rfm1(sillage AUTHORS "T-TAURI (lelacnoir-lab)" "illuminus5 (Skiff)" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (Barlow Condensed in {name})=LICENSES/OFL-BarlowCondensed.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
                           "CC0-1.0 (the Studio Dry kit in {name})=assets/studio-dry/ATTRIBUTION.md"
                           "SLICE's loops in {name} (YuE2)=assets/breaks/ATTRIBUTION.txt")
