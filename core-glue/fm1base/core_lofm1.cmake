# SPDX-License-Identifier: GPL-3.0-only
# LoFM-1 (Lo-FM) 0.4.0 (https://github.com/stephencummins/fm1-lofm, tag v0.4.0 = 549cb65; Stephen Cummins's lofi record
# player: a small band plays a tune onto a worn record, with drums and a bass; GPL-3.0-only, app/app.c and app.h
# MPL-2.0, on fm1-base 0a31f39 and felucca-bsp 7a9d4da, MPL-2.0, its own submodules base and base/bsp): the fm1-base
# glue (core-glue/fm1base/README.md) over the unmodified submodule, from BIG SCREEN BIRDS OF THE WORLD's (the same
# fm1-base) with the 10 kHz and 1 kHz ticks (core_lofm1.c). The music (fm1.toml "o2": core/*.c, app/core being a link
# to ../core) is its own units, straight from the submodule, with build.py's host flags; core/lf_tracks.c (the records
# the firmware carries: tracks/builtin.list, FIRST PRESSING alone) is made by tools/track.py, as ./build.sh runs it
# before build.py, and compiled through lofm1_tracks.c. The samples (core/lf_samples.c) are the committed output of
# the author's tools/samples/pack.py: not regenerated.
# build.py --release 0.4.0: APP_VERSION "0.4.0", the identity fm1.toml id_prefix FM-1_357 + 00 04 00.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words; one Python expression, run in
# app/ (GEN_ROOT); then tools/track.py (its outputs core/lf_tracks.c and build/ are git-ignored upstream).
set(_lofm1 ${CMAKE_SOURCE_DIR}/cores/fm1-lofm)
set(_lofm1_ver 0.4.0)
set(_lofm1_id "FM-1_357000400")
set(_lofm1_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2 (core/*.c), in build.py's sorted order; lf_tracks.c (generated) through its wrapper
set(_lofm1_o2 lf_rec.c lf_samples.c lf_scene.c lf_smp.c lofm.c)
set(_lofm1_o2_rel "")
foreach(_f IN LISTS _lofm1_o2)
    list(APPEND _lofm1_o2_rel ../../cores/fm1-lofm/core/${_f})
endforeach()
fm1_add_core(lofm1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_lofm1} UNIT core_lofm1.c DESC core_lofm1_desc.c
             EXTRA_SOURCES ${_lofm1_o2_rel} lofm1_tracks.c
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "LoFM-1 (Lo-FM) by Stephen Cummins, GPL-3.0-only, built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Drums: Virtuosity Drums by Versilian Studios and Karoryfer Samples, brushes from Big Rusty Drums by Karoryfer Samples. Piano (the Knight upright, sampled by Simon Dalzell of Ivy Audio), glockenspiel, sleigh bells, shaker, vibraphone, cowbell and saxophone from VCSL by Versilian Studios. Upright bass: D. Smolken's double bass. Trumpet and strings: VSCO 2 Community Edition by Versilian Studios. All samples CC0 1.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             CREDITS_FILES CREDITS.md
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_lofm1_gen}" PYTHON_NEEDS raqm
             EXTRA_GEN "../tools/track.py"
             GEN_OUTPUTS core/lf_tracks.c
             SUBMODULES_RECURSIVE
             VERSION ${_lofm1_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_lofm1_ver}" FELUCCA_ID="${_lofm1_id}"
             INCLUDES ${_lofm1}/app ${_lofm1}/core ${_lofm1}/base/include ${_lofm1}/base/device ${_lofm1}/base/lib)
if(TARGET core_lofm1_obj)
    # the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects' host flags
    foreach(_f IN LISTS _lofm1_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1-lofm/core/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_lofm1}/core;-I${_lofm1}/base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: LoFM-1's LICENSE (GPL-3.0-only),
# fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL; the credits file is CREDITS.md (every sample
# library, CC0 1.0). RUN_ARGS: the welcome page is up at power-on and the needle is up; PLAY puts it down
fm1_add_rfm1(lofm1 AUTHORS "Stephen Cummins"
             LICENSE_FILES "GPL-3.0-only ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --press PLAY@3000)
