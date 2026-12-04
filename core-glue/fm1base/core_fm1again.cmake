# SPDX-License-Identifier: GPL-3.0-only
# FM-1 Again 1.0.7 (https://github.com/PolarPatch/FM-1-Again, tag v1.0.7 = c131a7c; PolarPatch's garage groovebox:
# electric piano, sung syllables, chopped samples, drums, BUILD and DROP: GPL-3.0-only as a whole, on fm1-base and
# felucca-bsp, MPL-2.0, its own submodules base = fm1-base @ 3039770, base/bsp = felucca-bsp @ fdd709f): the fm1-base
# glue (core-glue/fm1base/README.md) over the unmodified submodule (core_fm1again.c). The app is one unit (fm1.toml has
# no "o2"). The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's
# directory (APP, CONF from app/fm1.toml, GEN = app/build/gen), one Python expression run in app/ (GEN_ROOT), WITHOUT
# fm1.toml's "resources": the screensaver's film (app/media/again_saver.bin, concert footage that is not under the GPL)
# is left out of the core (core_fm1again.c). The app's own tables, its two faces and CHOP's factory phrase (app/gen)
# are committed upstream. Not gated.
set(_ag ${CMAKE_SOURCE_DIR}/cores/FM-1-Again)
set(_ag_ver 1.0.7)
# build.py --release 1.0.7 (the release workflow's version, the tag's): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_242) + the major, minor and patch as two digits each: FM-1_242010007
string(TOUPPER "${_ag_ver}" _ag_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_ag_ver}")
set(_ag_id "FM-1_242")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _ag_id "0")
    endif()
    string(APPEND _ag_id "${_d}")
endforeach()
set(_ag_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), b.CONF.pop('resources', None), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(fm1again ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ag} UNIT core_fm1again.c DESC core_fm1again_desc.c
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "FM-1 Again by PolarPatch, GPL-3.0-only. SPACE, ECHO and TAPE come from Arctic Scream: Felucca by Leo Kuroshita (Hügelton Instruments), GR!MM, and PolarPatch. The layout's ideas follow loaf-breaker by FLEXOR. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita, MPL-2.0. Fonts: TeX Gyre Heros (GUST e-foundry, GUST Font License), a pixel font made from Press Start 2P (The Press Start 2P Project Authors, SIL OFL 1.1), Barlow Semi Condensed (The Barlow Project Authors, SIL OFL 1.1). The screensaver's film is not included. FM-1 Again is not made, endorsed or approved by any artist."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_ag_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_ag_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_ag_app_ver}" FELUCCA_ID="${_ag_id}"
             INCLUDES ${_ag}/app ${_ag}/base/include ${_ag}/base/device ${_ag}/base/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). PLAY starts the groove (a power-on is silent). The
# licence texts: the GPL-3.0 and what covers which part, the two faces' licences, fm1-base's and felucca-bsp's MPL-2.0
# with their notes, the Barlow OFL
fm1_add_rfm1(fm1again
             RUN_ARGS --press PLAY@2000
             AUTHORS "PolarPatch"
             LICENSE_FILES "GPL-3.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing (LICENSING.md)=LICENSING.md"
                           "GUST Font License (TeX Gyre Heros)=app/assets/fonts/GUST-FONT-LICENSE.txt"
                           "SIL OFL 1.1 (Press Start 2P)=LICENSES/OFL-PressStart2P.txt"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
