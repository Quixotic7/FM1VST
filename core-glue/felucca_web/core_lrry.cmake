# SPDX-License-Identifier: GPL-3.0-only
# L/RRY 0.3.1-beta (https://github.com/oscillr/LRRY, tag v0.3.1-beta = 7fd90a2; no stable release: the Hub's latest):
# OSCILL/R's stereo-field morphing synth, built on DUELL (same author, a Felucca fork). The felucca_web family's core
# (fw_core.h over the firmware's own lrry/web/emu/lrry_web.c, unmodified; core_lrry.c says what differs from DUELL).
# Generated as lrry/tools/build.py generate() makes them (the release's device build): the Barlow font set, icons,
# keycaps, palettes, splash, tables, the 128 sounds, the MIDI map and the screen reader's words link.
# NOTICE.md, as DUELL's: "The names L/RRY and OSCILL/R and the logo artwork are the property of OSCILL/R; builds that are
# not the official release must not present themselves as official L/RRY releases". Like DUELL (the owner's call,
# 2026-10-22), the descriptor names it "L/RRY (unofficial build)" with its commit in source_url; the splash is
# GPL-3.0-only as shipped. Keep the label and the link.
# Licences: GPL-3.0-only; the screen reader's announce.c MPL-2.0 (from fm1-base); the PLATE reverb after CHOMPI's (MIT,
# rewritten); the Fukiai icon font MIT; Barlow Semi Condensed OFL 1.1 (the screen's text). The device build's PHYS and
# FM6 engines (DaisySP, Rings, msfa) are not in lrry.c's unit list, so not compiled here.
include(${CMAKE_CURRENT_LIST_DIR}/fw_common.cmake)
set(_lrry ${CMAKE_SOURCE_DIR}/cores/LRRY)
set(_lrry_ver 0.3.1-beta)
fm1_add_core(lrry ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_lrry} UNIT core_lrry.c
             DESC core_lrry_desc.c FAMILY felucca_web LICENSE GPL-3.0-only GEN_ROOT lrry
             CREDITS "An unofficial build: FM1VST compiles the unmodified L/RRY v0.3.1-beta source as a plugin core. It is not an official L/RRY release. L/RRY's own notice and credits:"
             CREDITS_FILES NOTICE.md CREDITS.md
             GEN lrry_version.h ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h splash_logo.h lrry_tables.h
                 lrry_sounds.h midi_map_defaults.h ann_words.h
             INCLUDES ${_lrry}/lrry/firmware/src
             VERSION ${_lrry_ver})
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). RUN_ARGS: none (the keys play the first sound)
fm1_add_rfm1(lrry
             AUTHORS "OSCILL/R" "Leo Kuroshita (Hügelton Instruments)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "MPL-2.0 (the screen reader's announce.c in {name})=lrry/LICENSES/MPL-2.0.txt"
                           "MIT (CHOMPI, the PLATE reverb's model in {name})=lrry/LICENSES/MIT-CHOMPI.txt"
                           "MIT (Fukiai, the icons in {name})=lrry/LICENSES/MIT-Fukiai.txt"
                           "OFL-1.1 (Barlow Semi Condensed, the screen's text in {name})=lrry/LICENSES/OFL-BarlowSemiCondensed.txt"
                           "L/RRY LICENSING.md ({name})=lrry/LICENSING.md")
