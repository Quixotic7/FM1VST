# SPDX-License-Identifier: GPL-3.0-only
# Bark EP 20261206.0 (https://github.com/areichow/bark-ep, tag v20261206.0 = 89acc7d; GPL-3.0-only): Aaron Reichow's
# fork of Leonardo Mirabal's Frodhes (core_frodhes, 0.9.4): physically modelled Rhodes-style pianos with Wurlitzer
# 140B / 200A reed models, vibraphone and marimba, the studio stereo effects and a 6-point velocity curve. The Dinghy
# family glue (core-glue/dinghy/) over the unmodified submodule cores/bark-ep, on its web route web/web_hal.c
# (DINGHY_HOST + DINGHY_WEB, as web/build.sh builds the author's emulator: FR_C1=1 FR_C1_LAT=1, the FM-1 package's
# two-core sound, release.yml `./build.sh --c1`) with a stub <emscripten.h> (barkep_inc/). barkep_hook/ (-iquote:
# searched before the -I paths) gives MIDI out back to the glue (core_barkep.c). The headers in firmware/gen are
# committed (NO_GEN). Identity and version as tools/build.py --c1 --release 20261206.0: FELUCCA_ID "FM-1_1968" (the
# permanent PRODUCT), APP_VER "20261206.0" (the root VERSION file).
# Gating: clean. No samples: every sound is computed from the models' parameters (docs/model/data/*.json ->
# tools/gen_*.py -> firmware/gen; the README's "calibrated against recordings" fits model parameters, no recorded audio
# is in the tree). Compiled in: GPL-3.0-only code (Felucca, SLOOP, Dinghy / OberVave by zvenson, the SMK-37 layer by
# M. Geisler, Frodhes by Leonardo Mirabal, fm1-velocity by Charles Vestal, Bark EP), Terminus (OFL-1.1,
# firmware/gen/felucca_font.h) and Inter Tight (OFL-1.1, firmware/gen/aa_font*.h). LICENSES/ holds the plugin's and the
# SDK's texts only (not in the firmware); Michroma is the desktop plugin's.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_bk ${CMAKE_SOURCE_DIR}/cores/bark-ep)
set(_bk_ver 20261206.0)
fm1_add_core(barkep ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bk}
             UNIT core_barkep.c DESC core_barkep_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Bark EP by Aaron Reichow (areichow), a fork of Frodhes by Leonardo Mirabal, GPL-3.0-only. Built on Dinghy and OberVave (zvenson) and Felucca (Leo Kuroshita, Hügelton Instruments) with SLOOP's changes, the SMK-37 layer by M. Geisler and key velocity after fm1-velocity by Charles Vestal. The screen's text is Terminus and Inter Tight (The Inter Project Authors), SIL Open Font License 1.1."
             NO_GEN VERSION ${_bk_ver}
             INCLUDES ${_bk}/firmware/src ${_bk}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
                      ${CMAKE_CURRENT_LIST_DIR}/barkep_inc
             DEFINES FELUCCA_ID="FM-1_1968" APP_VER="${_bk_ver}"
             FLAGS "-iquote${CMAKE_CURRENT_LIST_DIR}/barkep_hook")
dinghy_core(barkep core_barkep.c)
# the .rfm1: the GPL, LICENSING.md (who made what) and the two fonts' OFL texts
fm1_add_rfm1(barkep AUTHORS "Aaron Reichow (areichow)" "Leonardo Mirabal"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (Inter Tight, the screen's text in {name})=assets/fonts/OFL-InterTight.txt")
