# SPDX-License-Identifier: GPL-3.0-only
# PERILCROSSER 1.0.0 (https://github.com/PerilCrosser/perilcrosser-fm1, tag v1.0.0 = 8a0913e; PerilCrosser's piano
# fingering practice: scales, arpeggios and left-hand progressions on a scrolling staff, Scale Flow, Chord ID, a judge
# and a metronome: MPL-2.0, its staff glyphs drawn from Bravura (SIL OFL 1.1), on fm1-base and felucca-bsp, MPL-2.0,
# its own submodules base = fm1-base @ b7043f9, base/bsp = felucca-bsp @ 773b0b9): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from CTL-1's glue (core_ctl1.c: the managers' SysEx
# through common/sysex_ota.h, lib/btdev.c over no radio) without lib/touch.c (no APP_TOUCH) and the 1 kHz tick (no
# APP_TICK). Its fm1-base b7043f9 sits between ECHOFIELD's 4039a8b (14 commits before: USB audio's mix order, disk
# mode, unity_opt, the UC25HQ80 flash part) and CTL-1's 698e2cb; nothing the glue includes differs in a way it uses.
# The voice (fm1.toml "o2": app/voice.c, the notes' sound and the metronome's click) is its own unit, compiled from the
# submodule with PLAT_HOST as build.py's host and browser builds compile it. The generate step is fm1-base's build.py
# generate() with the globals its main() sets from the app's directory (APP, CONF from app/fm1.toml, GEN =
# app/build/gen): the fonts (fm1-base's Barlow Semi Condensed) and the screen reader's words; one Python expression,
# run in app/ (GEN_ROOT). The staff glyphs, the splash and the mark (app/gen/*.h) are committed upstream.
# The release is the full build (release.yml: ./build.sh --release 1.0.0, Bluetooth MIDI on, ble_central); here
# without the radio (radio_none.c), as every fm1base core: the Bluetooth keyboard page finds no devices. Not gated.
set(_pc ${CMAKE_SOURCE_DIR}/cores/perilcrosser-fm1)
set(_pc_ver 1.0.0)
# build.py --release 1.0.0: APP_VERSION "1.0.0" (app.h says the same), the identity fm1.toml's id_prefix FM-1_70 + the
# major, minor and patch as two digits each: FM-1_70010000
string(TOUPPER "${_pc_ver}" _pc_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_pc_ver}")
set(_pc_id "FM-1_70")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _pc_id "0")
    endif()
    string(APPEND _pc_id "${_d}")
endforeach()
set(_pc_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_pc_o2 voice.c)
set(_pc_o2_rel "")
foreach(_f IN LISTS _pc_o2)
    list(APPEND _pc_o2_rel ../../cores/perilcrosser-fm1/app/${_f})
endforeach()
fm1_add_core(perilcrosser ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_pc} UNIT core_perilcrosser.c DESC core_perilcrosser_desc.c
             EXTRA_SOURCES ${_pc_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "PERILCROSSER by PerilCrosser (MPL-2.0). Staff glyphs drawn from Bravura by Steinberg Media Technologies GmbH, SIL OFL 1.1. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h GEN_ROOT app GEN_PYTHON "${_pc_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_pc_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_pc_app_ver}" FELUCCA_ID="${_pc_id}"
             INCLUDES ${_pc}/app ${_pc}/base/include ${_pc}/base/device ${_pc}/base/lib)
if(TARGET core_perilcrosser_obj)
    # the o2 unit's own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects' host flags
    foreach(_f IN LISTS _pc_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/perilcrosser-fm1/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_pc}/app")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: PERILCROSSER's LICENSE (MPL-2.0),
# NOTICE and credits, Bravura's OFL (the staff glyphs), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the
# Barlow OFL
fm1_add_rfm1(perilcrosser AUTHORS "PerilCrosser"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} notice (NOTICE)=NOTICE"
                           "{name} credits (docs/CREDITS.md)=docs/CREDITS.md"
                           "SIL OFL 1.1 (Bravura: the staff glyphs)=docs/licenses/OFL-1.1-Bravura.txt"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
