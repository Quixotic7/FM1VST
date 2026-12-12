# SPDX-License-Identifier: GPL-3.0-only
# FM-1 Multiverse Vol. 1 1.0.0 by Matias Gay (https://github.com/matiasg-rgb/fm1-multiverse-combined, tag v1.0.0 =
# e4c6734): ten audiovisual instruments in one firmware, picked at power-on (K-Tea, Maradonna, Manhattan, Maestr0,
# Wa-Tur, G0 Han, Melt with Miami, C0D3 4H, Mo Art Feud, BoleTE), each compiled unchanged from its own tree in
# instruments/ (Maradonna / K-Tea forks of Dinghy, zvenson) over one shared Dinghy / Felucca platform (shared/), with
# mv/launcher.c drawing the picker. The release's fm1-multiverse-vol1.fwsc, as tools/build_combo.py vol1 builds it
# (identity FM-1_934100, APP_VER "0.1"); the same submodule gives Vol. 2 (core_multiverse2.cmake). The Dinghy family
# glue over the unmodified submodule in its host mode (DINGHY_HOST): multiverse.cmake does build_combo.py's steps (the
# picker list, each instrument's firmware/src without the platform files) and maps platform.c's "../../tests/host.c"
# to multiverse_host.c (-ivfsoverlay); the launcher is this unit (multiverse_glue.h), each instrument its own unit
# (multiverse_i_<key>.c, EXTRA_SOURCES). The font header shared/felucca_font.h and every table are committed (NO_GEN).
# The .pool section attribute is the device's linker's (-Dsection). store.h reads firmware/hal/fm1_flash_map.h.
# Compiled in: everything synthesised or drawn in code, except Melt with Miami's melt_source_bank.h / melt_groove_data.h
# (8 x 2048 + 8 x 4096 8-bit micro-slices and groove masks "from user-provided original WAV recordings", eight named
# tracks) and the public-domain themes Maestr0 plays (Bach, Vivaldi, Mozart, Beethoven, Debussy, as note tables). The
# Terminus font SIL OFL 1.1. Dinghy's designburg logo files in three instruments' assets/ are not compiled in.
include(${CMAKE_CURRENT_LIST_DIR}/multiverse.cmake)
set(_mv1 ${CMAKE_SOURCE_DIR}/cores/fm1-multiverse-combined)
set(_mv1_ver 1.0.0)
multiverse_prepare(multiverse1 "VOL. 1"
    "ktea|k-tea|K-TEA|0xfc92" "maradonna|maradonna|MARADONNA|0xfea0" "manhattan|manhattan|MANHATTAN|0x5d7f"
    "maestr0|maestr0|MAESTR0|0xfc90" "watur|wa-tur|WA-TUR|0x2e7a" "g0han|g0-han|G0 HAN|0xc618"
    "melt|melt-with-miami|MELT WITH MIAMI|0xf81f" "codah|c0d3-ah|C0D3 4H|0x07ff" "moartfeud|mo-art-feud|MO ART FEUD|0xfd20"
    "bolete|bolete|BOLETE|0xfea0")
fm1_add_core(multiverse1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mv1}
             GATED "Melt with Miami compiles in audio slices of eight named tracks from recordings of unstated origin (melt_source_bank.h)"
             UNIT core_multiverse1.c DESC core_multiverse1_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             EXTRA_SOURCES multiverse_i_ktea.c multiverse_i_maradonna.c multiverse_i_manhattan.c multiverse_i_maestr0.c
                           multiverse_i_watur.c multiverse_i_g0han.c multiverse_i_melt.c multiverse_i_codah.c
                           multiverse_i_moartfeud.c multiverse_i_bolete.c
             CREDITS "FM-1 Multiverse Vol. 1 by Matias Gay: K-Tea, Maradonna, Manhattan, Maestr0, Wa-Tur, G0 Han, Melt with Miami, C0D3 4H, Mo Art Feud and BoleTE (their engines, worlds, screens and the picker). Built on Dinghy by zvenson (the wiring, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_mv1_ver}
             INCLUDES ${_mv1}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${CMAKE_BINARY_DIR}/multiverse/multiverse1/host_vfs.yaml"
                   "-iquote" "${CMAKE_BINARY_DIR}/multiverse/multiverse1/gen" "-iquote" "${_mv1}/shared" "-iquote" "${_mv1}/mv")
multiverse_units(multiverse1 core_multiverse1.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify. The
# licence texts: its GPL, its LICENSING.md and the Terminus font's OFL. RUN_ARGS: PLAY starts the picker's first
# instrument (K-Tea) at once, before the 4 s timeout, so the keys seed its planet.
fm1_add_rfm1(multiverse1 AUTHORS "Matias Gay"
             HOSTED_DESPITE_GATE "track slices of unstated origin compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=instruments/k-tea/assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --press PLAY@500)
