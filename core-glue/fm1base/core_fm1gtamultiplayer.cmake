# SPDX-License-Identifier: GPL-3.0-only
# FM1_GTA Multiplayer 0.2.2 (https://github.com/mlwilki/FM1_GTA_multiplayer, tag v0.2.2 = 7a42822; mlwilki's "Out on
# Parole" top-down open-world crime game with Home Wi-Fi LAN, MODE JANK and browser cross-play: GPL-3.0-only by its
# README and SPDX headers (no LICENSE file at the tag), on fm1-base and felucca-bsp, MPL-2.0, its own submodules base =
# fm1-base @ f4bd9c5, base/bsp = felucca-bsp @ fdd709f): the fm1-base glue (core-glue/fm1base/README.md) over the
# unmodified submodule (core_fm1gtamultiplayer.c, after core_a22.c with FM-1 Again's Wi-Fi stand-ins). The app is one
# unit (app/app.c includes src/*.c, the game, and app/net_mp.h; fm1.toml include = ["../src"], no "o2"). NO RADIO: the
# Wi-Fi and Bluetooth are not built, so this core is the single-player game only (the multiplayer needs Wi-Fi).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the platform's fonts (Barlow Semi Condensed) and the screen reader's
# words (app/words.tsv); one Python expression, run in app/ (GEN_ROOT).
# GATED: the game is "a pure integer fixed-point port of shaydex-codes/outonparole" (src/oop.h:2, README Credits), whose
# repository has no licence (no LICENSE file, GitHub's licence null); its missions, characters and places are
# outonparole's. Hosted on RemoteFM1FW only, the owner's call of 2026-12-07: a gated core builds only with
# -DFM1_PUBLIC_BUILD=OFF.
set(_gtm ${CMAKE_SOURCE_DIR}/cores/FM1_GTA_multiplayer)
set(_gtm_ver 0.2.2)
# build.py --release 0.2.2 (build.sh --release): APP_VERSION the release in capitals; the package identity fm1.toml's
# id_prefix (FM-1_107) + the major, minor and patch as two digits each: FM-1_107000202
string(TOUPPER "${_gtm_ver}" _gtm_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_gtm_ver}")
set(_gtm_id "FM-1_107")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _gtm_id "0")
    endif()
    string(APPEND _gtm_id "${_d}")
endforeach()
set(_gtm_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(fm1gtamultiplayer ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gtm} UNIT core_fm1gtamultiplayer.c
             DESC core_fm1gtamultiplayer_desc.c
             FAMILY fm1base LICENSE GPL-3.0-only
             GATED "is a port of shaydex-codes/outonparole (src/oop.h), whose game, missions and characters carry no licence from their author"
             CREDITS "FM1_GTA Multiplayer (Out on Parole, M-VAVE FM-1 Edition) by mlwilki, GPL-3.0-only, ported from shaydex-codes/outonparole. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1. This edition's Wi-Fi multiplayer is not in this build: single player only. Grand Theft Auto is a trademark of Take-Two Interactive, and FM1_GTA is not made or endorsed by Take-Two, Rockstar Games or M-VAVE."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_gtm_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_gtm_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_gtm_app_ver}" FELUCCA_ID="${_gtm_id}"
             INCLUDES ${_gtm}/app ${_gtm}/src ${_gtm}/base/include ${_gtm}/base/device ${_gtm}/base/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL-3.0 (fm1-base's copy: the
# repository has no LICENSE file at the tag), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(fm1gtamultiplayer
             AUTHORS "mlwilki"
             HOSTED_DESPITE_GATE "the Out on Parole game ported from shaydex-codes/outonparole, which has no licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name}, by its README: the text from base/LICENSES/GPL-3.0.txt)=base/LICENSES/GPL-3.0.txt"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
