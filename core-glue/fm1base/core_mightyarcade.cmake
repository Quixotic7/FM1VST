# SPDX-License-Identifier: GPL-3.0-only
# Mighty Arcade 1.0 (https://github.com/NickCulbertson/FM1-Mighty-Arcade, tag v1.0 = 87f3b2f; Nick Culbertson's 18
# music-making games: MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules base = fm1-base @ b0976f2,
# base/bsp = felucca-bsp @ 5b0879b): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule,
# from Mighty Arp's glue (the same author, fm1-base, felucca-bsp and engine). The engine (fm1.toml "o2":
# app/dsp/engine.c) is its own unit (mightyarcade_dsp_engine.c, PLAT_HOST).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words; one Python expression, run in
# app/ (GEN_ROOT). Not gated.
set(_mx ${CMAKE_SOURCE_DIR}/cores/FM1-Mighty-Arcade)
set(_mx_ver 1.0)
# build.sh --release 1.0 (tools/xxyy.py over build.py): APP_VERSION "1.0", the identity fm1.toml's id_prefix FM-1_6281
# + XX YY (major, minor; Mighty Arcade's releases are X.Y): FM-1_62810100
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)" _m "${_mx_ver}")
set(_mx_id "FM-1_6281")
foreach(_g 1 2)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d LESS 10)
        string(APPEND _mx_id "0")
    endif()
    string(APPEND _mx_id "${_d}")
endforeach()
set(_mx_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(mightyarcade ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mx} UNIT core_mightyarcade.c DESC core_mightyarcade_desc.c
             EXTRA_SOURCES mightyarcade_dsp_engine.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "Mighty Arcade for the FM-1 by Nick Culbertson (Moby Pixel), MPL-2.0, with Charles Vestal's template code. The sound engine is Mighty Arp's. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h GEN_ROOT app GEN_PYTHON "${_mx_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_mx_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_mx_ver}" FELUCCA_ID="${_mx_id}"
             INCLUDES ${_mx}/app ${_mx}/app/dsp ${_mx}/base/include ${_mx}/base/device ${_mx}/base/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: Mighty Arcade's LICENSE (MPL-2.0)
# and LICENSING.md, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL (gen_font.py's set; Terminus
# is not built in).
fm1_add_rfm1(mightyarcade
             AUTHORS "Nick Culbertson"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing (LICENSING.md)=LICENSING.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
