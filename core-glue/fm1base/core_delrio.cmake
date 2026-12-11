# SPDX-License-Identifier: GPL-3.0-only
# Del Rio 1.0.1 (https://github.com/jsopdebeeck/fm1-delrio, tag v1.0.1 = dcfeff1; Jess Del Rio's rhythm box of
# ceremony percussion: MPL-2.0, its sounds CC0 1.0 / CC BY 3.0 / CC BY 4.0 by app/kit/CREDITS.txt, on fm1-base and
# felucca-bsp, MPL-2.0, its own submodules base = fm1-base @ 67a2ced, base/bsp = felucca-bsp @ f6954b4): the fm1-base
# glue (core-glue/fm1base/README.md) over the unmodified submodule, from MODELAR's glue (core_modelar.c) with
# ECHOFIELD's key sensing (lib/touch.c: APP_TOUCH). The voices, the kit's sounds (app/dsp/kit_samples.c, committed
# upstream by tools/kit.py) and the drones are fm1.toml's "o2" units, compiled apart with -DPLAT_HOST, as build.py's
# host and browser builds compile them.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and the screen reader's
# words; one Python expression, run in app/ (GEN_ROOT). Not gated.
set(_dr ${CMAKE_SOURCE_DIR}/cores/fm1-delrio)
set(_dr_ver 1.0.1)
# build.py --release 1.0.1: APP_VERSION "1.0.1", the identity id_prefix FM-1_48 + 01 00 01 (the Hub's FM-1_48010001)
set(_dr_id FM-1_48010001)
set(_dr_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(delrio ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dr} UNIT core_delrio.c DESC core_delrio_desc.c
             EXTRA_SOURCES ../../cores/fm1-delrio/app/dsp/drums.c ../../cores/fm1-delrio/app/dsp/kit_samples.c
                           ../../cores/fm1-delrio/app/dsp/drone.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "Del Rio by Jess Del Rio (MPL-2.0). Sounds: VCSL by Versilian Studios (CC0 1.0), Sadiquecat, REVERBERA and Oldome on freesound.org (CC0 1.0), klemmy (CC BY 3.0), AncientOracle and Paulo Gonçalves (CC BY 4.0) on freesound.org, the Daime maracas recorded by Jess Del Rio, the rest synthesised (app/kit/CREDITS.txt). Built on fm1-base by Charles Vestal and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h GEN_ROOT app GEN_PYTHON "${_dr_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_dr_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_dr_ver}" FELUCCA_ID="${_dr_id}"
             INCLUDES ${_dr}/app ${_dr}/app/dsp ${_dr}/base/include ${_dr}/base/device ${_dr}/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds (fm1.toml has no o2_cflags / o2_include)
if(TARGET core_delrio_obj)
    foreach(_u drums.c kit_samples.c drone.c)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1-delrio/app/dsp/${_u} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_dr}/app;-I${_dr}/app/dsp;-I${_dr}/base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: Del Rio's LICENSE (MPL-2.0), its
# sounds' credits (app/kit/CREDITS.txt), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(delrio AUTHORS "Jess Del Rio"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "the sounds' sources and licences ({name}, app/kit/CREDITS.txt)=app/kit/CREDITS.txt"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
