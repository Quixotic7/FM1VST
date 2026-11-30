# SPDX-License-Identifier: GPL-3.0-only
# Elixir 1.5.4 (https://github.com/dmajka/elixir, tag v1.5.4 = 243d14a): Dan Majka's drum synth and sequencer, grown
# from a port of the Erica Synths LXR-02 firmware, on Felucca's hardware layer. The author's browser unit,
# web/emu/elixir_web.c, unmodified, with the glue of core_elixir.c (not fw_core.h: it is not Felucca 1.6's unit); what
# the glue adds to it (the library's and the updater's SysEx, the USB audio's stems, the splash's mute, UBOOT) and what
# it leaves out is at the top of core_elixir.c.
# Generated as tools/build.py generate() makes them (tools/gen.sh: the same list): the tables, packed (tblpack_data.h),
# the UI's font, palettes and keycaps, and the 85 factory kits of assets/kits/factory. Needs Pillow with libraqm
# (aa_raster.py); no generator imports fontTools. Hrtl's DLC and UNTZ kit packs (tools/gen_kit_packs.py, for the web
# pages) are in no device build and not here.
# ELIXIR_VERSION "v1.5.4": build.py --release 1.5.4 (.github/workflows/release.yml, from the tag); the identity
# FM-1_359010504 (build.py product_for) is core_elixir.c's FELUCCA_ID. A new version: both, and VERSION.
#
# GATED (CORES-PLAN.md 6): the firmware compiles in the LXR-02's 85 factory kits (assets/kits/factory, through
# tools/gen_factory_kits.py), the work of Erica Synths. assets/kits/README.md says they are distributed with Elixir
# with Erica Synths' permission (2026) and are not part of its GPL-3.0 code. The repository does not say whether that
# permission covers builds made by others, and it has no build switch that leaves the kits out (kit.c includes
# factory_kits.h always, build.py always generates it). The gate is for these kits only. The owner's call
# (2026-11-29): built as the author ships it, with the kits, hosted on RemoteFM1FW only.
set(_x ${CMAKE_SOURCE_DIR}/cores/elixir)
set(_x_ver 1.5.4)
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(elixir ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_x}
             UNIT core_elixir.c DESC core_elixir_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             GATED "compiles in the LXR-02's 85 factory kits (Erica Synths), which assets/kits/README.md says are distributed with Elixir with Erica Synths' permission and are not under its GPL-3.0, the repository does not say whether that covers builds made by others, no build switch to leave them out"
             CREDITS "Elixir by Dan Majka, GPL-3.0-only: an unofficial port, modified from the LXR firmware, Copyright (C) 2012-2026 Erica Synths (GPL-3.0-only with section 7 terms: no trademark rights, modified versions marked as such), which builds on Julian Schmidt's Sonic Potions LXR. Not affiliated with, endorsed by or supported by Erica Synths or M-VAVE. Erica Synths and LXR-02 are trademarks of Erica Synths, M-VAVE and FM-1 of their owner. The LXR-02's 85 factory kits are the work of Erica Synths and Hrtl, distributed with Elixir with Erica Synths' permission, not under its GPL (assets/kits/README.md). Built on Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0. The second core's start: X0X (Charles Vestal), Melodee (keremimo) and Jangada (zednaked), GPL-3.0. Grids (Emilie Gillet), GPL-3.0-or-later. Rings, Plaits, Clouds, stmlib and the design of Marbles (Emilie Gillet), MIT. Ensemble Oscillator (4ms: Matthias Puech and Dan Green), BSD-2-Clause. MICRO after GLITCH (ttreu), RUSH after Elixir Desktop (johnnyhawk02), GPL-3.0. Inter Tight font (The Inter Project Authors), SIL OFL 1.1."
             CREDITS_FILES NOTICE.md assets/kits/README.md LICENSES/MIT-Rings.txt LICENSES/MIT-Plaits.txt
                           LICENSES/MIT-Marbles.txt LICENSES/MIT-Clouds.txt LICENSES/BSD-2-Clause-enosc.txt
             GEN elixir_tables.h factory_kits.h tblpack_data.h ui_fonts.h ui_keycaps.h ui_palettes.h
             PYTHON_NEEDS raqm
             VERSION ${_x_ver} DEFINES ELIXIR_VERSION="v${_x_ver}")
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). Its USB audio's six voices as more output channels
# (AUDIO_OUT 8). The licence texts: what is compiled in (NOTICE.md): the GPL and the LXR firmware's, NOTICE.md, the
# kits' README, Rings', Plaits', Marbles', Clouds' and enosc's notices, Inter Tight's OFL (ui_fonts.h, ui_keycaps.h).
# Not DotGothic16's (the browser page's labels) nor the JieLi SDK's Apache-2.0 (device packages only).
# RUN_ARGS: a fresh unit's pattern is empty and the keys are its steps: D1's steps 1, 5, 9 and 13 set (keys 0, 7, 14,
# 21), PLAY, no chord; D1's stem is on channel 3.
fm1_add_rfm1(elixir AUDIO_OUT 8 AUTHORS "Dan Majka"
             HOSTED_DESPITE_GATE "the LXR-02's 85 factory kits are compiled in, distributed with Elixir with Erica Synths' permission and not under its GPL-3.0: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-11-29"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "NOTICE.md ({name})=NOTICE.md"
                           "GPL-3.0-only (the LXR firmware in {name})=LICENSES/GPL-3.0-LXR.txt"
                           "The LXR-02 factory kits in {name} (assets/kits/README.md)=assets/kits/README.md"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (Plaits in {name})=LICENSES/MIT-Plaits.txt"
                           "MIT (Marbles in {name})=LICENSES/MIT-Marbles.txt"
                           "MIT (Clouds in {name})=LICENSES/MIT-Clouds.txt"
                           "BSD-2-Clause (Ensemble Oscillator in {name})=LICENSES/BSD-2-Clause-enosc.txt"
                           "OFL-1.1 (Inter Tight, the UI's text in {name})=LICENSES/OFL-InterTight.txt"
             RUN_ARGS --keys none --key 0@1500 --key 7@1600 --key 14@1700 --key 21@1800 --press PLAY@2000 --expect-aout 8)
