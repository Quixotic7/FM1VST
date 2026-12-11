# SPDX-License-Identifier: GPL-3.0-only
# Araminta 5.0 (https://github.com/Wulgaren/Araminta, tag v5.0 = f97b00a): Wulgaren's Felucca 1.5.1 fork, the
# felucca_web family's core (fw_core.h over the firmware's own web/emu/felucca_web.c, unmodified; cmake/FM1Cores.cmake
# fm1_add_core), after core_pigeon.cmake / core_maku.cmake. Built as web/emu/build.sh builds Try Araminta; the
# generated headers are tools/build.py generate()'s (the Terminus UI font, the wavetables, the CC0 samples and the
# CR78 kit from assets/samples-cc0). VERSION: the release's (build.py --release 5.0: FELUCCA_VERSION v5.0, identity
# FM-1_4250). The golden check: fw_common.cmake. GATED (the CR78 kit), and the .rfm1 HOSTED_DESPITE_GATE: hosted on
# RemoteFM1FW only, the owner's call of 2026-12-11.
set(_ara_defs FELUCCA_VERSION="v5.0")
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(araminta ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/Araminta
             UNIT core_araminta.c DESC core_araminta_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in a CR78 kit of unclear origin (sample set 8, assets/samples-cc0/CR78: called Boxed Ear's public-domain set and byte-identical to Ableton's C78 kit in ATTRIBUTION.txt, user-provided and not CC0 in LICENSING.md)"
             CREDITS "Araminta by Wulgaren, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. SEQ GENERATION after Mutable Instruments Grids (Emilie Gillet), GPL-3.0-or-later. The GLITCH effect from JIANT (juanjiant-bit) and the supply setup from Melodee (Kerem Kilic), GPL-3.0-only. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. msfa (Google Inc., Pascal Gauthier), Apache-2.0. The Fukiai icon font (Hügelton Instruments), MIT. Fonts: Terminus (Dimitar Toshkov Zhekov), Inter Tight (The Inter Project Authors), SIL OFL 1.1. Samples: Versilian Studios VSCO-2 CE and VCSL (CC0 1.0). The CR78 kit: Boxed Ear's sampled CR-78 set via Oramics Sampled, stated public domain (assets/samples-cc0/ATTRIBUTION.txt)."
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h felucca_tables.h felucca_fm6.h felucca_samples.h
                 felucca_wt.h
             VERSION 5.0
             DEFINES ${_ara_defs})
fw_golden(araminta ${CMAKE_SOURCE_DIR}/cores/Araminta web/emu/felucca_web.c ${_ara_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled into the core
# (LICENSING.md): the GPL and LICENSING.md; the ported msfa, DaisySP and Rings; the Fukiai icon font, Terminus and
# Inter Tight (rasterised into ui_fonts.h / ui_icons.h / ui_keycaps.h); the samples' provenance (felucca_samples.h).
# Not the JieLi SDK's Apache-2.0 (device packages only), fm1-emu's MIT (a test tool) nor DotGothic16 (the browser
# page's labels).
fm1_add_rfm1(araminta AUTHORS "Wulgaren" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Fukiai in {name})=LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (Terminus in {name})=LICENSES/OFL-Terminus.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt"
                           "The samples in {name} (CC0 1.0, the CR78 kit public domain)=assets/samples-cc0/ATTRIBUTION.txt"
             HOSTED_DESPITE_GATE "the CR78 kit of unclear origin: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-11")
