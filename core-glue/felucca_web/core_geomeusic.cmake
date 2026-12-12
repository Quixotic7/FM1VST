# SPDX-License-Identifier: GPL-3.0-only
# GEOMEUSIC 1.0 (https://github.com/jdr377/geomeusic, tag geomeusic-1.0 = 8deb8ec): jdr377's Paint Blobs, a poster-paint
# music toy on the FM-1, grown out of Rainbow Mode (a Felucca fork). The felucca_web family's core (fw_core.h over
# the firmware's own web/emu/geomeusic_web.c, unmodified; cmake/FM1Cores.cmake fm1_add_core), as Rainbow's.
# GEN: build.py generate()'s six headers (ui_fonts.h: Inter Tight, ui_keycaps.h, ui_palettes.h, geomeusic_tables.h,
# symbols.h, geomeusic_fm6.h). Rainbow's friends and their look-alike pictures (kid.c, kid_art.h, Rainbow's gate)
# left the tree in 5.35: tools/gen_kid_art.py is still in tools/ but generate() does not run it and nothing includes
# its header. No samples are compiled in.
# The version: the release's (tools/build.py --release 1.0, the workflow's: RELEASES.md's newest) gives
# GEOMEUSIC_VERSION v1.0 and the identity FM-1_37710 (core_geomeusic.c). No fw_golden: its reference unit
# (fw_ref.c) is written for felucca_web.c's FELUCCA_* names, which this tree renamed GEOMEUSIC_*.
set(_geo_defs GEOMEUSIC_VERSION="v1.0")
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
fm1_add_core(geomeusic ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/geomeusic UNIT core_geomeusic.c
             DESC core_geomeusic_desc.c FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "GEOMEUSIC (Paint Blobs) by jdr377, grown out of Rainbow Mode, a fork of Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The browser unit's design after X0X by charlesvestal (GPL-3.0). msfa (Google Inc., Pascal Gauthier, from Dexed), Apache-2.0. The Inter Tight font (The Inter Project Authors), SIL OFL 1.1."
             GEN ui_fonts.h ui_keycaps.h ui_palettes.h geomeusic_tables.h symbols.h geomeusic_fm6.h
             VERSION 1.0
             DEFINES ${_geo_defs})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in (LICENSING.md's
# table): the GPL, LICENSING.md, msfa's Apache-2.0 and Inter Tight's OFL. Not DotGothic16 (the browser page's knob
# labels), Misaki (site tooling), Fukiai (the web editor) or the JieLi SDK's Apache-2.0 (device packages only).
# RUN_ARGS: none. The keys play the paint pots from power-on (PLUCK), so rfm1_run's chord pops three blobs.
fm1_add_rfm1(geomeusic AUTHORS "jdr377" "Leo Kuroshita (Hügelton Instruments) (Felucca)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (Inter Tight in {name})=LICENSES/OFL-InterTight.txt")
