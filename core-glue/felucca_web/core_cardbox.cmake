# SPDX-License-Identifier: GPL-3.0-only
# Cardbox 0.5 (https://github.com/alex32125/cardbox, tag v0.5 = c887b0f): Alex Wang's clip groovebox, an app
# (firmware/app/) on the M-Vave-OP1 kit's platform (firmware/src/, Felucca's). Not Felucca's
# web/emu/felucca_web.c: core_cardbox.c is its host build, the firmware's sources in firmware/src/firmware.c's order
# as its own tests/host_platform.h builds them, unmodified, with the glue's HAL and main.c's boot and loop
# (cmake/FM1Cores.cmake fm1_add_core). The family's descriptor (fw_desc.h).
# Generated as tools/build.py generate() makes them (PIL only): build/gen/ui_fonts.h (Inter Tight and Bebas Neue
# rasterised), ui_keycaps.h, ui_palettes.h, dbx_presets.h (the built-in sounds), heist_art.h (the suits and the
# opening's pictures). APP_VERSION "v0.5" is the release's (build.py --release 0.5, and app.c's own); the identity
# FM-1_900 (build.py PRODUCT, every build) is core_cardbox.c's FELUCCA_ID.
set(_cardbox ${CMAKE_SOURCE_DIR}/cores/cardbox)
set(_cardbox_ver 0.5)
fm1_add_core(cardbox ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cardbox} UNIT core_cardbox.c
             DESC core_cardbox_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Cardbox by Alex Wang, GPL-3.0-only. Its platform code comes from Felucca by Leo Kuroshita (@kurogedelic, Hügelton Instruments) through M-Vave-OP1 by Jan Schulten and contributors, GPL-3.0-only. The UI's text: Inter Tight by The Inter Project Authors and Bebas Neue by Dharma Type, SIL OFL 1.1. Felucca and Hügelton Instruments are names of Hügelton Instruments, M-VAVE and FM-1 are trademarks of their owners: Cardbox is not affiliated with them."
             CREDITS_FILES LICENSES/OFL-InterTight.txt LICENSES/OFL-BebasNeue.txt
             GEN ui_fonts.h ui_keycaps.h ui_palettes.h dbx_presets.h heist_art.h
             VERSION ${_cardbox_ver} DEFINES APP_VERSION="v${_cardbox_ver}"
             INCLUDES ${_cardbox}/firmware/app)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in (LICENSING.md's
# table): the GPL, LICENSING.md, the two fonts' OFL. Not the JieLi SDK's Apache-2.0 (device packages only), nor
# M-VAVE's V15 package in vendor/ (the web installer's, not compiled in), nor 0.5's Bluetooth stack (firmware/ble/,
# hal/ble_*, the radio tables' Apache-2.0) and USB host (usb_host.c, MPL-2.0): device only, not in the core. RUN_ARGS: after the
# opening (3.4 s) ALGO picks the first synth lane: the drum lane of the power-on only has short hits
fm1_add_rfm1(cardbox RUN_ARGS --turn ALGO@4500:1 --settle 5500
             AUTHORS "Alex Wang (alex32125)" "Jan Schulten and the M-Vave-OP1 contributors" "Leo Kuroshita (Hügelton Instruments)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (Inter Tight, the UI's text in {name})=LICENSES/OFL-InterTight.txt"
                           "OFL-1.1 (Bebas Neue, the UI's titles in {name})=LICENSES/OFL-BebasNeue.txt")
