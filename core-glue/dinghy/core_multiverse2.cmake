# SPDX-License-Identifier: GPL-3.0-only
# FM-1 Multiverse Vol. 2 1.0.0 by Matias Gay (https://github.com/matiasg-rgb/fm1-multiverse-combined, tag v1.0.0 =
# e4c6734): the second volume, Blot and Pr0 Blem, two audiovisual instruments picked at power-on, each compiled
# unchanged from its own tree in instruments/ (Maradonna / K-Tea forks of Dinghy, zvenson) over one shared Dinghy /
# Felucca platform (shared/), with mv/launcher.c drawing the picker. The release's fm1-multiverse-vol2.fwsc, as
# tools/build_combo.py vol2 builds it (identity FM-1_934200, APP_VER "0.1"); the same submodule as Vol. 1
# (core_multiverse1.cmake says how the glue is put together: multiverse.cmake, multiverse_glue.h, multiverse_host.c).
# Compiled in: Blot's blot_assets.h (twelve ink-blot distance fields, three particle clouds and a grain tile "generated
# from the user's own ink blots and TABULA particle fields") and Pr0 Blem's video_assets.h (eight 4-bit frames with
# palettes and 8 x 16000 bytes of 8-bit audio, "media derived from user-supplied originals"); the rest synthesised or
# drawn in code. The Terminus font SIL OFL 1.1. Dinghy's designburg logo file in pr0-blem/assets/ is not compiled in.
include(${CMAKE_CURRENT_LIST_DIR}/multiverse.cmake)
set(_mv2 ${CMAKE_SOURCE_DIR}/cores/fm1-multiverse-combined)
set(_mv2_ver 1.0.0)
multiverse_prepare(multiverse2 "VOL. 2" "blot|blot|BLOT|0xffdc" "pr0blem|pr0-blem|PR0 BLEM|0xfc90")
fm1_add_core(multiverse2 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mv2}
             GATED "Pr0 Blem compiles in video frames of people and audio derived from unsourced originals (video_assets.h)"
             UNIT core_multiverse2.c DESC core_multiverse2_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             EXTRA_SOURCES multiverse_i_blot.c multiverse_i_pr0blem.c
             CREDITS "FM-1 Multiverse Vol. 2 by Matias Gay: Blot and Pr0 Blem (their engines, worlds, screens, the ink blots, the video frames and the picker). Built on Dinghy by zvenson (the wiring, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_mv2_ver}
             INCLUDES ${_mv2}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${CMAKE_BINARY_DIR}/multiverse/multiverse2/host_vfs.yaml"
                   "-iquote" "${CMAKE_BINARY_DIR}/multiverse/multiverse2/gen" "-iquote" "${_mv2}/shared" "-iquote" "${_mv2}/mv")
multiverse_units(multiverse2 core_multiverse2.c)
# the .rfm1: the main loop on the coroutine, so Asyncify. The licence texts: its GPL, its LICENSING.md and the
# Terminus font's OFL. RUN_ARGS: PLAY starts the picker's first instrument (Blot) at once, before the 4 s timeout.
fm1_add_rfm1(multiverse2 AUTHORS "Matias Gay"
             HOSTED_DESPITE_GATE "unsourced video frames and audio compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=instruments/blot/assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --press PLAY@500)
