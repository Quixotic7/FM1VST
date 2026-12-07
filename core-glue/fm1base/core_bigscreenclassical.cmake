# SPDX-License-Identifier: GPL-3.0-only
# BIG SCREEN CLASSICAL 1.2.0 (https://github.com/pfkellogg/fm1-classical, tag v1.2.0 = 7132de1; Patrick Kellogg's
# classical sound module: sampled piano, harpsichord, organ, strings, violin, cello, harp, flute, horn, choir and bells,
# historical tunings, rooms, Double..Quadruple tracking and eight pieces to hear or learn; MIT, on fm1-base 0a31f39 and
# felucca-bsp 7a9d4da, MPL-2.0, its own submodules base and base/bsp): the fm1-base glue (core-glue/fm1base/README.md)
# over the unmodified submodule, from LOOM-8's glue (core_loom.c: the same fm1-base, device/ byte for byte) with CTL-1's
# keys (core_ctl1.c: APP_TOUCH, velocity from the keys). The engine and the samples (fm1.toml "o2": engine.c,
# samples.c) are their own units, straight from the submodule, with build.py's host flags (-O2 -ffp-contract=off
# -std=c99 -w -DPLAT_HOST).
# The build is the release's "rich" edition (tools/make_editions.sh rich: app/fm1.toml as committed, resources =
# res.bin; app/samples.c and app/res.bin are the committed tools/build_samples.py output, not regenerated: its sources
# are sample libraries outside the repository). build.py --release 1.2.0: APP_VERSION "1.2.0", the identity fm1.toml
# id_prefix FM-1_434 + 01 02 00. fm1.toml's mirror (FM-1 Big Screen over USB) and companion (the computer app's file
# services) are not built (FM1B_MIRROR 0, FM1B_COMPANION 0: core_bigscreenclassical.c); backup and the resource region
# are.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts, the screen reader's words and the resource region (fm1_res.h,
# fm1_res_data.h from app/res.bin); one Python expression, run in app/ (GEN_ROOT). Not gated.
set(_bsc ${CMAKE_SOURCE_DIR}/cores/fm1-classical)
set(_bsc_ver 1.2.0)
# build.py --release: APP_VERSION the release in capitals; the identity fm1.toml's id_prefix (FM-1_434) + the major,
# minor and patch as two digits each
string(TOUPPER "${_bsc_ver}" _bsc_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_bsc_ver}")
set(_bsc_id "FM-1_434")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _bsc_id "0")
    endif()
    string(APPEND _bsc_id "${_d}")
endforeach()
set(_bsc_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_bsc_o2 engine.c samples.c)
set(_bsc_o2_rel "")
foreach(_f IN LISTS _bsc_o2)
    list(APPEND _bsc_o2_rel ../../cores/fm1-classical/app/${_f})
endforeach()
fm1_add_core(bigscreenclassical ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bsc} UNIT core_bigscreenclassical.c
             DESC core_bigscreenclassical_desc.c
             EXTRA_SOURCES ${_bsc_o2_rel}
             FAMILY fm1base LICENSE MIT
             CREDITS "BIG SCREEN CLASSICAL by Patrick Kellogg (aikellogg.com), MIT. Piano: the Salamander Grand Piano by Alexander Holm (CC-BY 3.0). Strings, violin, cello, pizzicato, harp, flute and horn: VSCO 2 Community Edition (Versilian Studios, CC0). Harpsichord, pipe organ (Simon Dalzell, Ivy Audio) and tubular bells: VCSL (Versilian Studios, CC0). Choir rendered from GeneralUser GS by S. Christian Collins (GeneralUser GS License v2.0). Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h fm1_res.h fm1_res_data.h GEN_ROOT app GEN_PYTHON "${_bsc_gen}"
             PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_bsc_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_bsc_app_ver}" FELUCCA_ID="${_bsc_id}"
             INCLUDES ${_bsc}/app ${_bsc}/base/include ${_bsc}/base/device ${_bsc}/base/lib)
if(TARGET core_bigscreenclassical_obj)
    # the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects' host flags
    foreach(_f IN LISTS _bsc_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1-classical/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c99;-w;-ffp-contract=off;-DPLAT_HOST")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: BIG SCREEN CLASSICAL's LICENSE
# (MIT), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. The default sound (GRAND PIANO) plays
# the chord.
fm1_add_rfm1(bigscreenclassical AUTHORS "Patrick Kellogg"
             LICENSE_FILES "MIT ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
