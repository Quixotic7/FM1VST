# SPDX-License-Identifier: GPL-3.0-only
# ASS-ID 1.0 (https://github.com/altessproduction/ASS-ID_FM1, tag v1.0 = fb2a0aa; altessproduction's acid groovebox:
# ATEK303 1.2 by Animatek plus a synthesised TR-808/909/707 drum track, GPL-3.0-or-later, the voice on Open303 by Robin
# Schmidt, MIT; the app in atek303/). The repository has no fm1-base of its own (build.sh clones fm1-base's main into
# terceros/fm1-base at build time): the glue pins the one its release was built with beside it, cores/assid-fm1-base =
# fm1-base @ 6be6994 (fm1-base's main when the v1.0 release workflow ran, 2026-11-11 01:08 UTC), with its submodule
# bsp = felucca-bsp @ f8cd643. Both unmodified. core_assid.c follows core_atek303.c without app_sysex. The voice, the
# generator, the effects and the drums are fm1.toml's "o2" units, compiled apart with -DPLAT_HOST, as build.py's host
# and browser builds compile them. No factory_presets.h at the tag: app.c's own table of 8 factory presets is used.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP =
# atek303/app, CONF from its fm1.toml, GEN = atek303/app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and
# the screen reader's words; one Python expression, run in atek303/app (GEN_ROOT) with the pinned fm1-base's tools on
# the path. Not gated.
set(_as ${CMAKE_SOURCE_DIR}/cores/ASS-ID_FM1)
set(_as_base ${CMAKE_SOURCE_DIR}/cores/assid-fm1-base)
set(_as_ver 1.0)
# (the manager checks out the core's own submodule only: the configure checks out this one, with its bsp, when empty)
if(NOT EXISTS ${_as_base}/device/plat_fm1.c OR NOT EXISTS ${_as_base}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/assid-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_as_base}/device/plat_fm1.c OR NOT EXISTS ${_as_base}/bsp/chip/ota.c)
        message(FATAL_ERROR "assid core: cores/assid-fm1-base (fm1-base @ 6be6994, with its bsp) is not checked out: run "
                            "git submodule update --init --recursive cores/assid-fm1-base (${_err})")
    endif()
endif()
# build.py --release 1.0: APP_VERSION "1.0", the identity id_prefix FM-1_234 + 01 00 00 (the Hub's FM-1_234010000)
set(_as_id FM-1_234010000)
set(_as_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../../assid-fm1-base/tools') or __import__('build'))")
fm1_add_core(assid ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_as} UNIT core_assid.c DESC core_assid_desc.c
             EXTRA_SOURCES ../../cores/ASS-ID_FM1/atek303/app/dsp/atek_voice.c
                           ../../cores/ASS-ID_FM1/atek303/app/dsp/acid_pattern.c
                           ../../cores/ASS-ID_FM1/atek303/app/dsp/fx.c
                           ../../cores/ASS-ID_FM1/atek303/app/dsp/drum_voice.c
                           ../../cores/ASS-ID_FM1/atek303/app/dsp/drum_pattern.c
             FAMILY fm1base LICENSE GPL-3.0-or-later
             CREDITS "ASS-ID by altessproduction (the drum track and the release), GPL-3.0-or-later, on ATEK303 by Animatek (Javier): the ATEK303 voice on Open303 by Robin Schmidt (MIT). Built on fm1-base by Charles Vestal and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h GEN_ROOT atek303/app GEN_PYTHON "${_as_gen}" PYTHON_NEEDS raqm
             VERSION ${_as_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_as_ver}" FELUCCA_ID="${_as_id}"
             INCLUDES ${_as}/atek303/app ${_as}/atek303/app/dsp ${_as_base}/include ${_as_base}/device ${_as_base}/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds (fm1.toml has no o2_cflags / o2_include)
if(TARGET core_assid_obj)
    foreach(_u atek_voice.c acid_pattern.c fx.c drum_voice.c drum_pattern.c)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/ASS-ID_FM1/atek303/app/dsp/${_u} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_as}/atek303/app;-I${_as}/atek303/app/dsp;-I${_as_base}/include;-I${_as_base}/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the repository's LICENSE (GPL-3.0),
# Open303's MIT, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. No RUN_ARGS: the chord plays the
# voice (keys are notes; PLAY runs the line and the beat)
fm1_add_rfm1(assid AUTHORS "altessproduction"
             LICENSE_FILES "GPL-3.0 ({name}, LICENSE)=LICENSE"
                           "MIT (Open303, atek303/app/dsp/LICENSE-open303.txt)=atek303/app/dsp/LICENSE-open303.txt"
                           "MPL-2.0 (fm1-base, LICENSE)=${_as_base}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_as_base}/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_as_base}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_as_base}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_as_base}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_as_base}/assets/fonts/Barlow-OFL.txt")
