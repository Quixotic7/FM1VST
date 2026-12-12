# SPDX-License-Identifier: GPL-3.0-only
# QC-33 0.1.4 (https://github.com/quadracollision/qc33, tag fm1-v0.1.4 = 9989d83. QuadraCollision's eight-track
# groovebox: MPL-2.0, its factory drum kits from Oramics Sampled and Octal Music's House Core, CC BY 3.0 (Studio),
# CC0 1.0 (Club) and public domain as their distributors declare (CR-78, Linn, Rhythm King, 505:
# app/assets/DRUM_SAMPLES.md). on fm1-base and felucca-bsp, MPL-2.0): the fm1-base glue (core-glue/fm1base/README.md)
# over the unmodified submodule, from BIG SCREEN SFX's glue (core_bigscreensfx.c: the same fm1-base 0a31f39). The
# repository has no fm1-base of its own (tools/fetch-base.sh clones it at base.lock's commit and applies
# patches/indexed-display.patch), so fm1-base is a second submodule, cores/qc33-fm1-base = charlesvestal/fm1-base @
# 0a31f39 (base.lock), with its own bsp = felucca-bsp @ 7a9d4da. the configure checks it out when it is empty (the
# manager checks out only the core's), and copies its device/gfx.c into the build folder with QC-33's patch applied
# (git apply, as fetch-base.sh: exactly, or the configure stops). The submodules are never touched.
# The voices and the mixer (fm1.toml "o2": app/voice.c, app/mixer.c) are their own units, compiled from the submodule
# with PLAT_HOST as build.py's host and browser builds compile them. The generate step is fm1-base's build.py
# generate() with the globals its main() sets from the app's directory (APP, CONF from app/fm1.toml, GEN =
# app/build/gen): the fonts (fm1-base's Barlow Semi Condensed), the screen reader's words (app/words.tsv) and fm1.toml's
# gen lines (tools/drum_sample_header.py: the factory kits from app/assets/drum-samples.mulaw. tools/wavetable_header.py:
# the wavetables, computed). one Python expression, run in app/ (GEN_ROOT). Not gated.
set(_qc ${CMAKE_SOURCE_DIR}/cores/qc33)
set(_qc_ver 0.1.4)
set(_qcb ${CMAKE_SOURCE_DIR}/cores/qc33-fm1-base)
if(NOT EXISTS ${_qcb}/tools/build.py OR NOT EXISTS ${_qcb}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/qc33-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_qcb}/tools/build.py OR NOT EXISTS ${_qcb}/bsp/chip/ota.c)
        message(FATAL_ERROR "qc33 core: ${_qcb} is empty: git submodule update --init --recursive cores/qc33-fm1-base "
                            "(${_err})")
    endif()
endif()
# ---- device/gfx.c with patches/indexed-display.patch (tools/fetch-base.sh), made again when either changes
set(_qc_bin ${CMAKE_BINARY_DIR}/qc33)
set(_qc_patch ${_qc}/patches/indexed-display.patch)
file(MD5 ${_qc_patch} _h1)
file(MD5 ${_qcb}/device/gfx.c _h2)
set(_stamp "${_h1} ${_h2}\n")
set(_old "")
if(EXISTS ${_qc_bin}/gfx.stamp)
    file(READ ${_qc_bin}/gfx.stamp _old)
endif()
if(NOT _old STREQUAL _stamp OR NOT EXISTS ${_qc_bin}/fm1-base/device/gfx.c)
    file(REMOVE_RECURSE ${_qc_bin}/fm1-base)
    file(REMOVE ${_qc_bin}/gfx.stamp)
    file(COPY ${_qcb}/device/gfx.c DESTINATION ${_qc_bin}/fm1-base/device)
    # (GIT_CEILING_DIRECTORIES: git apply outside any repository: the build folder may be inside one)
    execute_process(COMMAND ${CMAKE_COMMAND} -E env GIT_CEILING_DIRECTORIES=${_qc_bin} git apply ${_qc_patch}
                    WORKING_DIRECTORY ${_qc_bin}/fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "qc33 core: ${_qc_patch} does not apply to fm1-base's device/gfx.c: ${_err}")
    endif()
    file(WRITE ${_qc_bin}/gfx.stamp "${_stamp}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_qc_patch} ${_qcb}/device/gfx.c)
# build.py --release 0.1.4 (the tag fm1-v0.1.4): APP_VERSION "0.1.4", the package identity fm1.toml's id_prefix
# (FM-1_8461) + the major, minor and patch as two digits each: FM-1_8461000104 (the Hub's)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)\\.([0-9]+)" _m "${_qc_ver}")
set(_qc_id "FM-1_8461")
foreach(_g 1 2 3)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d LESS 10)
        string(APPEND _qc_id "0")
    endif()
    string(APPEND _qc_id "${_d}")
endforeach()
set(_qc_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../qc33-fm1-base/tools') or __import__('build'))")
# fm1.toml o2
set(_qc_o2 voice.c mixer.c)
set(_qc_o2_rel "")
foreach(_f IN LISTS _qc_o2)
    list(APPEND _qc_o2_rel ../../cores/qc33/app/${_f})
endforeach()
fm1_add_core(qc33 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_qc} UNIT core_qc33.c DESC core_qc33_desc.c
             GATED "compiles in CR-78, LinnDrum LM-2, Maestro Rhythm King and TR-505 samples labelled public domain only by their distributor (app/assets/DRUM_SAMPLES.md)"
             EXTRA_SOURCES ${_qc_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "QC-33 by QuadraCollision, MPL-2.0. Factory drum kits (app/assets/DRUM_SAMPLES.md): Studio, Pearl Master Studio Pack 1 by enoe via Oramics Sampled (CC BY 3.0). CR-78, Boxed Ear's Roland CompuRhythm CR-78 pack. Linn, the LinnDrum LM-2 archive at Hyperreal. Rhythm King, Slowburn's Maestro Rhythm King MRK-2 pack. 505, Progsounds' Roland TR-505 pack (all via Oramics Sampled, public domain as distributed). Club, Octal Music's House Core (CC0 1.0). Trimmed, gain-matched, resampled and mu-law coded by QC-33. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h blacklang_drums.h blacklang_wavetable.h GEN_ROOT app
             GEN_PYTHON "${_qc_gen}" PYTHON_NEEDS raqm
             VERSION ${_qc_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_qc_ver}" FELUCCA_ID="${_qc_id}"
             INCLUDES ${_qc_bin}/fm1-base/device ${_qc}/app ${_qcb}/include ${_qcb}/device ${_qcb}/lib)
# (the patched gfx.c's folder first: "gfx.c" is that copy)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the app's directory and the generated headers
if(TARGET core_qc33_obj)
    foreach(_f IN LISTS _qc_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/qc33/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_qc}/app;-I${_qc}/app/build/gen;-I${_qcb}/include;-I${_qcb}/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON. docs/RFM1.md). The licence texts: QC-33's MPL-2.0, its drum kits'
# record (DRUM_SAMPLES.md: CC BY 3.0, CC0 1.0, public domain), fm1-base's and felucca-bsp's MPL-2.0 with their notes,
# the Barlow OFL
# RUN_ARGS: HOME's keys pick pattern cards, not notes: ENV opens Sound & Notes, where the keys play the track's sound
fm1_add_rfm1(qc33 AUTHORS "QuadraCollision"
             HOSTED_DESPITE_GATE "vintage drum machine samples of unclear licence compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "Factory drum sample credits ({name}, app/assets/DRUM_SAMPLES.md)=app/assets/DRUM_SAMPLES.md"
                           "MPL-2.0 (fm1-base, LICENSE)=${_qcb}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_qcb}/LICENSING.md"
                           "fm1-base credits (CREDITS.md)=${_qcb}/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_qcb}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_qcb}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_qcb}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_qcb}/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --press ENV@1000)
