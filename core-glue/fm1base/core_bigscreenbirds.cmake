# SPDX-License-Identifier: GPL-3.0-only
# BIG SCREEN BIRDS OF THE WORLD 1.0.0 (https://github.com/pfkellogg/fm1-birds, tag v1.0.0 = 43d43ad; Patrick Kellogg's
# 27 bird songs, one on each key, traced from recordings and sung back as whistles, with a picture and a birdwatcher's
# notes for each, a dawn chorus and a quiz; MIT, its pictures (app/photos.c) and traced songs (app/songs.c) CC BY-SA 4.0,
# on fm1-base 0a31f39 and felucca-bsp 7a9d4da, MPL-2.0, its own submodules base and base/bsp): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from BIG SCREEN CLASSICAL's (core_bigscreenclassical.*:
# the same author and fm1-base) less the backup and the resource region (this fm1.toml has neither). The singer, the
# songs, the pictures and the notes (fm1.toml "o2": birds.c, songs.c, photos.c, birdinfo.c) are their own units,
# straight from the submodule, with build.py's host flags (-O2 -ffp-contract=off -std=c99 -w -DPLAT_HOST). The songs and
# pictures are the committed output of the author's tools (tools/trace.py, make_songs.py, build_photos.py, from
# recordings and photographs fetched from Wikimedia Commons): not regenerated.
# build.py --release 1.0.0: APP_VERSION "1.0.0", the identity fm1.toml id_prefix FM-1_435 + 01 00 00. fm1.toml's
# mirror (FM-1 Big Screen over USB) and companion (the computer app's file services) are not built
# (core_bigscreenbirds.c).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words; one Python expression, run in
# app/ (GEN_ROOT). Not gated.
set(_bsb ${CMAKE_SOURCE_DIR}/cores/fm1-birds)
set(_bsb_ver 1.0.0)
# build.py --release: APP_VERSION the release in capitals; the identity fm1.toml's id_prefix (FM-1_435) + the major,
# minor and patch as two digits each
string(TOUPPER "${_bsb_ver}" _bsb_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_bsb_ver}")
set(_bsb_id "FM-1_435")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _bsb_id "0")
    endif()
    string(APPEND _bsb_id "${_d}")
endforeach()
set(_bsb_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_bsb_o2 birds.c songs.c photos.c birdinfo.c)
set(_bsb_o2_rel "")
foreach(_f IN LISTS _bsb_o2)
    list(APPEND _bsb_o2_rel ../../cores/fm1-birds/app/${_f})
endforeach()
fm1_add_core(bigscreenbirds ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bsb} UNIT core_bigscreenbirds.c
             DESC core_bigscreenbirds_desc.c
             EXTRA_SOURCES ${_bsb_o2_rel}
             FAMILY fm1base LICENSE MIT
             GATED "compiles in bird songs and pictures made from Wikimedia Commons recordings and photos under CC BY-SA 4.0 (share-alike) in an MIT firmware, with no CC BY-SA licence text in the repo"
             CREDITS "BIG SCREEN BIRDS OF THE WORLD by Patrick Kellogg (aikellogg.com), MIT. Songs traced from, and pictures made from, recordings and photographs on Wikimedia Commons (xeno-canto recordists and photographers, credited one by one in the README), CC BY, CC BY-SA, CC0 and public domain: the pictures (app/photos.c) and the traced songs (app/songs.c) are CC BY-SA 4.0. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             CREDITS_FILES README.md
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_bsb_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_bsb_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_bsb_app_ver}" FELUCCA_ID="${_bsb_id}"
             INCLUDES ${_bsb}/app ${_bsb}/base/include ${_bsb}/base/device ${_bsb}/base/lib)
if(TARGET core_bigscreenbirds_obj)
    # the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects' host flags
    foreach(_f IN LISTS _bsb_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1-birds/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c99;-w;-ffp-contract=off;-DPLAT_HOST")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: BIRDS OF THE WORLD's LICENSE (MIT),
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL; the credits file is the README (every
# recording and photograph, its author and licence). The power-on chord sings birds 1, 5 and 8 (keys C, E, G).
fm1_add_rfm1(bigscreenbirds AUTHORS "Patrick Kellogg"
             HOSTED_DESPITE_GATE "the CC BY-SA 4.0 bird songs and pictures compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "MIT ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
