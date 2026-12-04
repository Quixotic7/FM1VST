# SPDX-License-Identifier: GPL-3.0-only
# CHOPPAH 1.6 (https://github.com/profikid/fm1-break-choppah, tag v1.6 = 31d9840; Laurens Profittlich's Amen break
# chopper: MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules base = fm1-base @ c8e0599, base/bsp =
# felucca-bsp @ 18eadad): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule, from LOAF
# BREAKER's glue (core_loafbreaker.cmake / .c: a fork of CHOPPAH, the same app layout, APP_TICK, APP_LOOP and the app's
# own SysEx 7D 43 48) on SY1's fm1-base (core_sy1.c: the same c8e0599 + 18eadad, felucca-bsp's chip/ota.c on its own
# hooks). The engine (fm1.toml "o2": app/dsp/*.c, the glob expanded as build.py does: sorted) is its own units, with
# PLAT_HOST as build.py's host and browser builds compile them (no o2_cflags).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words; one Python expression, run in
# app/ (GEN_ROOT). Then the break bank as ./build.sh makes it (its bank()): tools/prep_breaks.py over breaks/breaks.txt's
# lines marked *, into build/gen/bank_data.h (app.c's "bank_data.h", git-ignored upstream) instead of app/, so the
# submodule stays clean.
#
# The bank built in (breaks/breaks.txt, lines marked *): eight breaks sampled from commercial records, two bars each
# (AMEN: bars 3+4): The Winstons "Amen, Brother", James Brown "Funky Drummer" and "Cold Sweat", Jimmy McGriff "The
# Worm", Lyn Collins "Think (About It)", Bobby Byrd "Hot Pants", Incredible Bongo Band "Apache", Lightnin' Rod "Sport"
# (breaks/README.md: "commercial recordings: their rights belong to the labels and artists"). Cyberworm's royalty-free
# Amens (cw/, huge/) are in the repository but none is marked at this tag. GATED, and the .rfm1 HOSTED_DESPITE_GATE (the owner's call,
# 2026-12-04: hosted only, as LOAF BREAKER).
set(_ch ${CMAKE_SOURCE_DIR}/cores/fm1-break-choppah)
set(_ch_ver 1.6)
# build.py --release 1.6 (the release workflow's version, the tag without its v): APP_VERSION "1.6"; the package
# identity fm1.toml's id_prefix (FM-1_86) + the major, minor and patch as two digits each: FM-1_86010600
string(TOUPPER "${_ch_ver}" _ch_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_ch_ver}")
set(_ch_id "FM-1_86")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _ch_id "0")
    endif()
    string(APPEND _ch_id "${_d}")
endforeach()
set(_ch_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2 (dsp/*.c), its glob expanded in build.py's order
set(_ch_o2 dsp/adpcm.c dsp/brk.c dsp/brk_fx.c dsp/brk_math.c)
set(_ch_o2_rel "")
foreach(_f IN LISTS _ch_o2)
    list(APPEND _ch_o2_rel ../../cores/fm1-break-choppah/app/${_f})
endforeach()
fm1_add_core(choppah ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ch} UNIT core_choppah.c DESC core_choppah_desc.c
             EXTRA_SOURCES ${_ch_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             GATED "compiles in eight breaks sampled from commercial records (breaks/breaks.txt, its README: rights with the labels and artists), no build switch to leave them out"
             CREDITS "CHOPPAH by Laurens Profittlich, MPL-2.0, on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Breaks: eight sampled from records whose rights stay with their labels and artists (breaks/README.md). Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h bank_data.h GEN_ROOT app GEN_PYTHON "${_ch_gen}" PYTHON_NEEDS raqm
             EXTRA_GEN "../tools/prep_breaks.py --list ../breaks/breaks.txt --break-slices 16 --transients --header build/gen/bank_data.h -o build/gen/bank.bin"
             SUBMODULES_RECURSIVE
             VERSION ${_ch_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_ch_app_ver}" FELUCCA_ID="${_ch_id}"
             INCLUDES ${_ch}/app ${_ch}/app/dsp ${_ch}/base/include ${_ch}/base/device ${_ch}/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, each file's own directory
if(TARGET core_choppah_obj)
    foreach(_f IN LISTS _ch_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1-break-choppah/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_ch}/app/dsp;-I${_ch}/app;-I${_ch}/base/include;-I${_ch}/base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: CHOPPAH's LICENSE (MPL-2.0),
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. RUN_ARGS: PLAY at 3 s, then the chord plays
# slices of the break
fm1_add_rfm1(choppah AUTHORS "Laurens Profittlich"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
             HOSTED_DESPITE_GATE "commercial record samples compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-04"
             RUN_ARGS --press PLAY@3000)
