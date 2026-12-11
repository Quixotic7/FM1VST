# SPDX-License-Identifier: GPL-3.0-only
# Crescent 1.1.0 (https://github.com/dr-saff/crescent, tag v1.1.0 = 80d1b44; Dr. Saff's OP-1-style poly synth: Plaits'
# 24 engines, Rings, a flash sampler, a multimode filter, two stereo FX slots (Clouds, Beads homages, tape delay, ring
# mod, distortion), a 64-step chord sequencer and the Turing / Marbly / Raintree / Drone arps: MPL-2.0. The repository
# is fm1-base itself (forked at fm1-base 7337375, 2026-11-18), MPL-2.0, with the app in crescent/, and its own
# submodules bsp = felucca-bsp @ 2a5af3d (MPL-2.0) and third_party/vendor/mutable-instruments = pichenettes/eurorack
# @ f4cfa76 (MIT, with its own submodules stmlib and stm_audio_bootloader)): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from h1's glue (core_h1.c: fm1-base 548a2b0, the nearest
# pinned one; 548a2b0..7337375 adds only the companion and the SD card, neither built by Crescent) with FM-KICK's layout
# (core_fmkick.cmake: fm1-base as the repository's root, GEN_ROOT the app's folder).
# Crescent's own changes to fm1-base (plat_trs_clock: the TRS jack as an analog clock; plat_ota_just_booted; the data
# area's writes in 256-byte pieces with the interrupts off; the USB audio's speaker mute) are in plat_fm1.c, main_fm1.c
# and unity.c: the first comes with plat_fm1.c, the second is the host simulator's answer (core_crescent.c).
# The synth engine, sequencer, arps and FX (fm1.toml "o2": voice.c seq.c arp.c fx.c) are their own units, compiled from
# the submodule with PLAT_HOST as build.py's host and browser builds compile them. The Mutable Instruments engines and
# the app's C++ wrappers (fm1.toml "cxx", relative to the repository's root) are compiled as build.py's browser build
# compiles them (cxx_objects with em++: C++11, no exceptions, no RTTI, no thread-safe statics, -DTEST for stmlib's
# portable paths, PLAT_HOST PLAT_WEB; the include roots only, never a file's own folder: plaits' string.h).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from crescent/fm1.toml, GEN = crescent/build/gen): the fonts (Barlow Semi Condensed: OFL) and the screen reader's
# words; one Python expression, run in crescent/ (GEN_ROOT). The logo (logo_data.h) and the factory sampler bank
# (sampler_bank.h: six instruments synthesized by tools/pack_samples.py --factory, no recordings) are committed upstream.
# Not gated.
set(_cr ${CMAKE_SOURCE_DIR}/cores/crescent)
set(_cr_ver 1.1.0)
# build.py --release 1.1.0 (the release notes: FM-1_37010100): APP_VERSION the release in capitals; the identity
# fm1.toml's id_prefix (FM-1_37) + the major, minor and patch as two digits each
string(TOUPPER "${_cr_ver}" _cr_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_cr_ver}")
set(_cr_id "FM-1_37")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _cr_id "0")
    endif()
    string(APPEND _cr_id "${_d}")
endforeach()
set(_cr_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../tools') or __import__('build'))")
# fm1.toml o2 (crescent/), in its order
set(_cr_o2 voice.c seq.c arp.c fx.c)
# fm1.toml cxx (relative to the repository's root), in its order
file(READ ${_cr}/crescent/fm1.toml _cr_toml)
string(REGEX MATCH "\ncxx = \\[[^]]*\\]" _cr_cxx_block "${_cr_toml}")
string(REGEX MATCHALL "\"[^\"]+\\.cc\"" _cr_cxx_q "${_cr_cxx_block}")
set(_cr_cxx "")
foreach(_f IN LISTS _cr_cxx_q)
    string(REPLACE "\"" "" _f "${_f}")
    list(APPEND _cr_cxx ${_f})
endforeach()
list(LENGTH _cr_cxx _cr_ncxx)
if(_cr_ncxx LESS 40)
    message(FATAL_ERROR "crescent: fm1.toml's cxx list not read (${_cr_ncxx} files)")
endif()
set(_cr_src "")
foreach(_f IN LISTS _cr_o2)
    list(APPEND _cr_src ../../cores/crescent/crescent/${_f})
endforeach()
foreach(_f IN LISTS _cr_cxx)
    list(APPEND _cr_src ../../cores/crescent/${_f})
endforeach()
list(APPEND _cr_src crescent_cxx_rt.cc)
fm1_add_core(crescent ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cr} UNIT core_crescent.c DESC core_crescent_desc.c
             EXTRA_SOURCES ${_cr_src}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "Crescent by Dr. Saff, MPL-2.0. Sound engines from Mutable Instruments' Plaits, Rings and Clouds and stmlib by Emilie Gillet (MIT). Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1. Inspired by Mutable Instruments, not affiliated with Mutable Instruments."
             GEN felucca_font.h ann_words.h GEN_ROOT crescent GEN_PYTHON "${_cr_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_cr_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_cr_app_ver}" FELUCCA_ID="${_cr_id}"
             INCLUDES ${_cr}/crescent ${_cr}/crescent/hw ${_cr}/include ${_cr}/device ${_cr}/lib)
# the units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects and cxx_objects for the
# host and the browser (PLAT_HOST; the C++ also PLAT_WEB and TEST, and C++11 after the C flags). crescent_cxx_rt.cc:
# std::sort's float instance, which libc++ keeps in its library and the .rfm1 does not link (Plaits' chord bank and
# chiptune engine)
if(TARGET core_crescent_obj)
    foreach(_f IN LISTS _cr_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/crescent/crescent/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-DFM1B_CPU2=1")
    endforeach()
    foreach(_f IN LISTS _cr_cxx)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/crescent/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=c++11;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-w;-DTEST;-DPLAT_HOST;-DPLAT_WEB;-I${_cr}/third_party/vendor/mutable-instruments")
    endforeach()
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/crescent_cxx_rt.cc PROPERTIES
        COMPILE_OPTIONS "-std=c++20;-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-w")   # (as libc++ is built)
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the repository's MPL-2.0 (LICENSE),
# LICENSING.md and CREDITS.md (fm1-base's, Crescent's rows added); not the Apache-2.0 and micro-ecc texts it ships
# (LICENSES/: the own Bluetooth stack's, not built here: left out), Mutable Instruments' MIT notice (the files' own
# header, as one text: crescent_mi_mit.txt; eurorack has no LICENSE file), felucca-bsp's MPL-2.0 with its notes, the Barlow OFL (gen_font.py's set; Terminus is not built in)
fm1_add_rfm1(crescent
             AUTHORS "Dr. Saff"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing (LICENSING.md)=LICENSING.md"
                           "{name} credits (CREDITS.md)=CREDITS.md"
                           "MIT (Mutable Instruments: Plaits, Rings, Clouds, stmlib)=${CMAKE_CURRENT_LIST_DIR}/crescent_mi_mit.txt"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=assets/fonts/Barlow-OFL.txt")
