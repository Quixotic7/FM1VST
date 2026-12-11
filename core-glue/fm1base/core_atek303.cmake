# SPDX-License-Identifier: GPL-3.0-only
# ATEK303 1.6.1 (https://github.com/animatek/FM1-Animatek, tag atek303-v1.6.1 = 3eaf19b; Animatek's acid synth with its
# own pattern generator: GPL-3.0-or-later, its voice on Open303 by Robin Schmidt (MIT), on fm1-base and felucca-bsp,
# MPL-2.0, its own submodules atek303/base = fm1-base @ e07ebca, atek303/base/bsp = felucca-bsp @ 78cf51b): the fm1-base
# glue (core-glue/fm1base/README.md) over the unmodified submodule, from LOAF BREAKER's glue with LOOM-8's backup and
# restore (core_atek303.c). The voice, the generator and the effects are fm1.toml's "o2" units, compiled apart with
# -DPLAT_HOST, as build.py's host and browser builds compile them. The 15 factory presets (app/factory_presets.h) are
# Animatek's, committed upstream from a backup of his own FM-1 (tools/factory_from_backup.py); nothing is regenerated.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from atek303/app/fm1.toml, GEN = atek303/app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and the
# screen reader's words; one Python expression, run in atek303/app (GEN_ROOT). Not gated.
set(_at ${CMAKE_SOURCE_DIR}/cores/FM1-Animatek)
set(_at_ver 1.6.1)
# build.py --release 1.6.1: APP_VERSION "1.6.1", the identity id_prefix FM-1_330 + 01 06 01 (the Hub's FM-1_330010601)
set(_at_id FM-1_330010601)
set(_at_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(atek303 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_at} UNIT core_atek303.c DESC core_atek303_desc.c
             EXTRA_SOURCES ../../cores/FM1-Animatek/atek303/app/dsp/atek_voice.c
                           ../../cores/FM1-Animatek/atek303/app/dsp/acid_pattern.c
                           ../../cores/FM1-Animatek/atek303/app/dsp/fx.c
             FAMILY fm1base LICENSE GPL-3.0-or-later
             CREDITS "ATEK303 by Animatek (Javier), GPL-3.0-or-later: the ATEK303 voice from Animatek's VCV Rack module, on Open303 by Robin Schmidt (MIT). Built on fm1-base by Charles Vestal and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h GEN_ROOT atek303/app GEN_PYTHON "${_at_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_at_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_at_ver}" FELUCCA_ID="${_at_id}"
             INCLUDES ${_at}/atek303/app ${_at}/atek303/app/dsp ${_at}/atek303/base/include ${_at}/atek303/base/device
                      ${_at}/atek303/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds (fm1.toml has no o2_cflags / o2_include)
if(TARGET core_atek303_obj)
    foreach(_u atek_voice.c acid_pattern.c fx.c)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/FM1-Animatek/atek303/app/dsp/${_u} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_at}/atek303/app;-I${_at}/atek303/app/dsp;-I${_at}/atek303/base/include;-I${_at}/atek303/base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the repository's LICENSE (GPL-3.0),
# Open303's MIT, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. No RUN_ARGS: the chord plays the
# voice (keys are notes; PLAY runs the generated line)
fm1_add_rfm1(atek303 AUTHORS "Animatek"
             LICENSE_FILES "GPL-3.0 ({name}, LICENSE)=LICENSE"
                           "MIT (Open303, atek303/app/dsp/LICENSE-open303.txt)=atek303/app/dsp/LICENSE-open303.txt"
                           "MPL-2.0 (fm1-base, atek303/base/LICENSE)=atek303/base/LICENSE"
                           "fm1-base licensing (atek303/base/LICENSING.md)=atek303/base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, atek303/base/bsp/LICENSE)=atek303/base/bsp/LICENSE"
                           "felucca-bsp licensing (atek303/base/bsp/LICENSING.md)=atek303/base/bsp/LICENSING.md"
                           "felucca-bsp notice (atek303/base/bsp/NOTICE)=atek303/base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=atek303/base/assets/fonts/Barlow-OFL.txt")
