# SPDX-License-Identifier: GPL-3.0-only
# GlyphBox: FM-1 Pocket 0.3 (https://github.com/NoxBright/GlyphBox-FM-1-Pocket, tag v0.3 = 0685c98; NoxBright's
# eight-track tracker: its code MIT, its Torrent font CC0, the firmware GPL-3.0-only as a whole (fm1/app/fm1.toml
# licence), on fm1-base and felucca-bsp, MPL-2.0): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified
# submodule, from CHOIR-1's glue (core_davidschoirs.c: the same fm1-base generation). Its app is fm1/app (app.h, app.c,
# audio.c, fm1.toml) with fm1/core and fm1/ui; the repository has no fm1-base of its own (fm1/setup.sh clones it at
# FM1_BASE_COMMIT into fm1/base), so fm1-base is a second submodule, cores/glyphbox-fm1-base = charlesvestal/fm1-base
# @ 0a31f39 (setup.sh's pin), with its own bsp = felucca-bsp @ 7a9d4da. The manager checks out the core's own
# submodule only: the configure checks out this one too when it is empty.
# The engine (fm1.toml "o2": app/audio.c) is its own unit, compiled from the submodule with PLAT_HOST as build.py's
# host and browser builds compile it. The generate step is fm1-base's build.py generate() with the globals its main()
# sets from the app's directory (APP, CONF from fm1/app/fm1.toml, GEN = fm1/app/build/gen) and fm1/build.sh's font
# set (X0X_FONTSET terminus): the platform's fonts, the screen reader's words (fm1/app/words.tsv) and fm1.toml's gen
# lines (the Torrent font, the banner, the WAVE shapes, CEPH's tables, the build kind); one Python expression, run in
# fm1/app (GEN_ROOT). Not gated.
set(_gb ${CMAKE_SOURCE_DIR}/cores/GlyphBox-FM-1-Pocket)
set(_gb_ver 0.3)
set(_gbb ${CMAKE_SOURCE_DIR}/cores/glyphbox-fm1-base)
if(NOT EXISTS ${_gbb}/tools/build.py OR NOT EXISTS ${_gbb}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/glyphbox-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_gbb}/tools/build.py OR NOT EXISTS ${_gbb}/bsp/chip/ota.c)
        message(FATAL_ERROR "glyphboxfm1pocket core: ${_gbb} is empty: git submodule update --init --recursive "
                            "cores/glyphbox-fm1-base (${_err})")
    endif()
endif()
# fm1/build.sh --release 0.3: build.py --release 0.3 (APP_VERSION "0.3") through app/tools/build_identity.py, which
# makes every GlyphBox package FM-1_639 (the Hub's identity)
string(TOUPPER "${_gb_ver}" _gb_app_ver)
set(_gb_id FM-1_639)
set(_gb_gen "(lambda b: (__import__('os').environ.__setitem__('X0X_FONTSET', 'terminus'), setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../../glyphbox-fm1-base/tools') or __import__('build'))")
# fm1.toml o2
set(_gb_o2 audio.c)
set(_gb_o2_rel "")
foreach(_f IN LISTS _gb_o2)
    list(APPEND _gb_o2_rel ../../cores/GlyphBox-FM-1-Pocket/fm1/app/${_f})
endforeach()
fm1_add_core(glyphboxfm1pocket ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gb} UNIT core_glyphboxfm1pocket.c
             DESC core_glyphboxfm1pocket_desc.c
             EXTRA_SOURCES ${_gb_o2_rel}
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "GlyphBox: FM-1 Pocket by NoxBright. GlyphBox's code MIT, the firmware GPL-3.0-only as a whole. Torrent font by NoxBright, CC0. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Platform font: Terminus by Dimitar Toshkov Zhekov, SIL OFL 1.1."
             GEN ann_words.h felucca_font.h torrent.inc banner.inc waves.inc ceph.inc gb_build.h GEN_ROOT fm1/app
             GEN_PYTHON "${_gb_gen}"
             VERSION ${_gb_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_gb_app_ver}" FELUCCA_ID="${_gb_id}"
             INCLUDES ${_gb}/fm1/app ${_gbb}/include ${_gbb}/device ${_gbb}/lib)
# the o2 unit's own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the app's directory and the generated headers
if(TARGET core_glyphboxfm1pocket_obj)
    foreach(_f IN LISTS _gb_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/GlyphBox-FM-1-Pocket/fm1/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_gb}/fm1/app;-I${_gb}/fm1/app/build/gen;-I${_gbb}/include;-I${_gbb}/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: GlyphBox's MIT and its
# THIRD_PARTY.md (the Torrent font CC0, the firmware GPL-3.0-only as a whole), the GPL-3.0 text from fm1-base,
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Terminus OFL (fm1/build.sh's font set)
fm1_add_rfm1(glyphboxfm1pocket AUTHORS "NoxBright"
             LICENSE_FILES "MIT ({name}, LICENSE)=LICENSE"
                           "Third-party notices ({name}, THIRD_PARTY.md)=THIRD_PARTY.md"
                           "GPL-3.0 (the firmware as a whole, fm1/app/fm1.toml)=${_gbb}/LICENSES/GPL-3.0.txt"
                           "MPL-2.0 (fm1-base, LICENSE)=${_gbb}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_gbb}/LICENSING.md"
                           "fm1-base credits (CREDITS.md)=${_gbb}/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_gbb}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_gbb}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_gbb}/bsp/NOTICE"
                           "SIL OFL 1.1 (Terminus)=${_gbb}/assets/fonts/Terminus-LICENSE.txt")
