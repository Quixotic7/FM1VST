# SPDX-License-Identifier: GPL-3.0-only
# JAMTRACK FM-1 0.2.3 (https://github.com/Philip-Bos/jamtrack-fm1, tag v0.2.3 = 53e98ae; Philip Bos' backing band:
# MIT, its factory drum samples CC0-1.0 (synthesized, tools/make_kits.py), on fm1-base and felucca-bsp, MPL-2.0, its
# own submodules base = fm1-base @ 35a0348, base/bsp = felucca-bsp @ 41a6e86): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from ECHOFIELD's glue (the same author: backup.c, the
# companion's commands on the service's coroutine, lib/touch.c), with app.c and the engine compiled as fm1-base's
# host simulator and browser emulator compile them (PLAT_HOST). The engine (fm1.toml "o2": app/dsp/engine.c) is its
# own unit (jamtrack_dsp_engine.c).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts (Barlow Semi Condensed: OFL) and the screen reader's words;
# one Python expression, run in app/ (GEN_ROOT). Not gated.
set(_jt ${CMAKE_SOURCE_DIR}/cores/jamtrack-fm1)
set(_jt_ver 0.2.3)
# tools/release.sh 0.2.3 = build.py --release 0.2.3: APP_VERSION "0.2.3", the package identity fm1.toml's id_prefix
# (FM-1_5268) + the major, minor and patch as two digits each: FM-1_5268000203 (CHANGELOG.md's first heading: 0.2.3)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)" _m "${_jt_ver}")
set(_jt_id "FM-1_5268")
foreach(_g 1 2 3)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d LESS 10)
        string(APPEND _jt_id "0")
    endif()
    string(APPEND _jt_id "${_d}")
endforeach()
set(_jt_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(jamtrack ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_jt} UNIT core_jamtrack.c DESC core_jamtrack_desc.c
             EXTRA_SOURCES jamtrack_dsp_engine.c
             FAMILY fm1base LICENSE MIT
             CREDITS "JAMTRACK FM-1 by Philip Bos (PhilipsKnobs), MIT, its factory drum samples synthesized by Philip Bos (CC0-1.0). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_jt_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_jt_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_jt_ver}" FELUCCA_ID="${_jt_id}"
             INCLUDES ${_jt}/app ${_jt}/app/dsp ${_jt}/base/include ${_jt}/base/device ${_jt}/base/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: JAMTRACK's MIT and its LICENSING.md
# (which file has which licence: the drum samples CC0-1.0), fm1-base's and felucca-bsp's MPL-2.0 with their notes,
# the Barlow OFL
fm1_add_rfm1(jamtrack
             AUTHORS "Philip Bos"
             LICENSE_FILES "MIT ({name}, LICENSE)=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
