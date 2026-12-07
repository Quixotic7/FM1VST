# SPDX-License-Identifier: GPL-3.0-only
# BIG SCREEN SFX 1.0.0 (https://github.com/pfkellogg/fm1-sfx, tag v1.0.0 = 3737ccf; Patrick Kellogg's sound effects for
# film: 14 banks of 16 sounds, every one synthesised as it plays, spaces, slow-mo, flyby, a slate, a cue pass and an
# 8-track step sequencer, with a picture of every sound; MIT, the pictures from Noto Color Emoji (SIL OFL 1.1), on
# fm1-base 0a31f39 and felucca-bsp 7a9d4da, MPL-2.0, its own submodules base and base/bsp): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from BIG SCREEN BIRDS OF THE WORLD's
# (core_bigscreenbirds.*: the same author and fm1-base, no backup or resource region) less the app's SysEx (this app
# has none). The synthesis, the recipes, the pictures and the level trims (fm1.toml "o2": sfx.c, recipes.c, icons.c,
# trims.c) are their own units, straight from the submodule, with build.py's host flags (-O2 -ffp-contract=off -std=c99
# -w -DPLAT_HOST). The pictures (icons.c) and trims (trims.c) are the committed output of the author's tools
# (tools/build_icons.py from Noto Color Emoji, tools/trims.py): not regenerated.
# build.py --release 1.0.0: APP_VERSION "1.0.0", the identity fm1.toml id_prefix FM-1_433 + 01 00 00. fm1.toml's
# mirror (FM-1 Big Screen over USB) and companion (the computer app's file services) are not built
# (core_bigscreensfx.c).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words; one Python expression, run in
# app/ (GEN_ROOT). Not gated.
set(_bsx ${CMAKE_SOURCE_DIR}/cores/fm1-sfx)
set(_bsx_ver 1.0.0)
# build.py --release: APP_VERSION the release in capitals; the identity fm1.toml's id_prefix (FM-1_433) + the major,
# minor and patch as two digits each
string(TOUPPER "${_bsx_ver}" _bsx_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_bsx_ver}")
set(_bsx_id "FM-1_433")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _bsx_id "0")
    endif()
    string(APPEND _bsx_id "${_d}")
endforeach()
set(_bsx_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_bsx_o2 sfx.c recipes.c icons.c trims.c)
set(_bsx_o2_rel "")
foreach(_f IN LISTS _bsx_o2)
    list(APPEND _bsx_o2_rel ../../cores/fm1-sfx/app/${_f})
endforeach()
fm1_add_core(bigscreensfx ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bsx} UNIT core_bigscreensfx.c
             DESC core_bigscreensfx_desc.c
             EXTRA_SOURCES ${_bsx_o2_rel}
             FAMILY fm1base LICENSE MIT
             CREDITS "BIG SCREEN SFX by Patrick Kellogg (aikellogg.com), MIT. Every sound synthesised by the firmware as it plays. Pictures: Noto Color Emoji (Google), SIL Open Font License 1.1. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_bsx_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_bsx_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_bsx_app_ver}" FELUCCA_ID="${_bsx_id}"
             INCLUDES ${_bsx}/app ${_bsx}/base/include ${_bsx}/base/device ${_bsx}/base/lib)
if(TARGET core_bigscreensfx_obj)
    # the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects' host flags
    foreach(_f IN LISTS _bsx_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1-sfx/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c99;-w;-ffp-contract=off;-DPLAT_HOST")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: BIG SCREEN SFX's LICENSE (MIT),
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL (the OFL 1.1 the Noto Color Emoji pictures are
# under too: the repository ships no copy of Noto's own). The power-on chord plays the first bank's sounds.
fm1_add_rfm1(bigscreensfx AUTHORS "Patrick Kellogg"
             LICENSE_FILES "MIT ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
