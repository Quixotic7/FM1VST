# SPDX-License-Identifier: GPL-3.0-only
# GM-1 0.6.1 (https://github.com/Bat51/gm-1, tag v0.6.1 = 3826849; Laurent Massy's General MIDI sound module: GPL-3.0-only
# with MPL-2.0 parts from fm1-ctl, Sonivox EAS Apache-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules
# base = fm1-base @ c8e0599, base/bsp = felucca-bsp @ 18eadad): the fm1-base glue (core-glue/fm1base/README.md) over
# the unmodified submodule, from TOMBA's (core_tomba.c: the same c8e0599 + 18eadad) with backup.c and the resource
# region built in as the swtdr34mz unit (swtdr_unit.h), and the USB SysEx bytes handed to the app (APP_SYSEX_BYTE:
# GM System On, Master Volume) as felucca-bsp's usb.c does (core_gm1.c). The GM synth (fm1.toml "o2": app/dsp/gm.c,
# the replacement bank dsp/bankmix*.c, the panel's helpers gmctl.c gmlink.c scope.c lcdv.c anim.c keyled.c, and
# Sonivox EAS, app/dsp/eas/) is its own units, compiled from the submodule as build.py's host and browser builds compile
# them (-DPLAT_HOST, fm1.toml's include list dsp, dsp/eas, its o2_cflags -DEAS_POOL_BYTES=32768; each file's own
# directory, the generated headers' folder). The device-only include (device_include dsp/eas/fm1inc: a <string.h> for
# the freestanding toolchain) stays out, as on the host.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words, the app's own generator
# (fm1.toml gen: tools/bankmix/gen_app.py res/bankmix-app.bin -> bankmix_app_data.h, the bank's application section)
# and the resource region's headers (fm1.toml resources = res/bankmix.bin -> fm1_res.h, fm1_res_data.h); one Python
# expression, run in app/ (GEN_ROOT).
# Compiled in: Sonivox EAS's wavetable wt_200k_G (the 128 GM instruments and the drum kit, Apache-2.0, as CTL-1's) and
# 23 replacement instruments converted from GeneralUser GS v2.0.3 (S. Christian Collins, its own licence: free use,
# commercial included) and FluidR3_GM (Frank Wen, MIT) by the author's tools/sf2_to_eas.py (THIRD-PARTY-NOTICES.md).
# Not gated.
set(_gm1 ${CMAKE_SOURCE_DIR}/cores/gm-1)
set(_gm1_ver 0.6.1)
# build.py --release 0.6.1 (the release's gm1-0.6.fwsc): APP_VERSION the release in capitals; the package identity
# fm1.toml's id_prefix (FM-1_79) + the major, minor and patch as two digits each: FM-1_79000601
string(TOUPPER "${_gm1_ver}" _gm1_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_gm1_ver}")
set(_gm1_id "FM-1_79")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _gm1_id "0")
    endif()
    string(APPEND _gm1_id "${_d}")
endforeach()
set(_gm1_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2, in its order
set(_gm1_o2 dsp/gm.c dsp/bankmix.c dsp/bankmix_app.c gmctl.c gmlink.c scope.c lcdv.c anim.c keyled.c
    dsp/eas/eas_chorus.c dsp/eas/eas_chorusdata.c dsp/eas/eas_config.c dsp/eas/eas_data.c dsp/eas/eas_filter.c
    dsp/eas/eas_host_fm1.c dsp/eas/eas_math.c dsp/eas/eas_midi.c dsp/eas/eas_mididata.c dsp/eas/eas_mixbuf.c
    dsp/eas/eas_mixer.c dsp/eas/eas_pan.c dsp/eas/eas_pcm.c dsp/eas/eas_pcmdata.c dsp/eas/eas_public.c
    dsp/eas/eas_reverb.c dsp/eas/eas_reverbdata.c dsp/eas/eas_smf.c dsp/eas/eas_smfdata.c dsp/eas/eas_sndlibmgt.c
    dsp/eas/eas_voicemgt.c dsp/eas/eas_wtengine.c dsp/eas/eas_wtsynth.c dsp/eas/wt_200k_G.c)
set(_gm1_o2_rel "")
foreach(_f IN LISTS _gm1_o2)
    list(APPEND _gm1_o2_rel ../../cores/gm-1/app/${_f})
endforeach()
fm1_add_core(gm1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gm1} UNIT core_gm1.c DESC core_gm1_desc.c
             EXTRA_SOURCES ${_gm1_o2_rel}
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "GM-1 by Laurent Massy, GPL-3.0-only (parts from fm1-ctl by Charles Vestal, MPL-2.0). General MIDI sounds: Sonivox EAS and its wavetable wt_200k_G (Apache-2.0, Copyright (c) 2004-2006 Sonic Network Inc., 2008 The Android Open Source Project). Replacement instruments converted from GeneralUser GS v2.0.3 by S. Christian Collins (GeneralUser GS License v2.0) and FluidR3_GM by Frank Wen and Toby Smithe (MIT). Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Fonts: Barlow Semi Condensed (The Barlow Project Authors) and Terminus (Dimitar Toshkov Zhekov), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h bankmix_app_data.h fm1_res.h fm1_res_data.h GEN_ROOT app GEN_PYTHON "${_gm1_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_gm1_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_gm1_app_ver}" FELUCCA_ID="${_gm1_id}"
             INCLUDES ${_gm1}/app ${_gm1}/app/dsp ${_gm1}/app/dsp/eas ${_gm1}/base/include ${_gm1}/base/device ${_gm1}/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, fm1.toml's include list and o2_cflags, each file's own directory
if(TARGET core_gm1_obj)
    foreach(_f IN LISTS _gm1_o2)
        get_filename_component(_d ${_gm1}/app/${_f} DIRECTORY)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/gm-1/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-DEAS_POOL_BYTES=32768;-I${_d};-I${_gm1}/app;-I${_gm1}/app/dsp;-I${_gm1}/app/dsp/eas;-I${_gm1}/app/build/gen;-I${_gm1}/base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: GM-1's GPL-3.0 and its
# THIRD-PARTY-NOTICES.md, Sonivox EAS's Apache-2.0 and NOTICE, GeneralUser GS's and FluidR3_GM's licences (the
# replacement instruments), fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow and Terminus OFL. No
# RUN_ARGS: the panel's keys play the keyboard channel (1, the piano), so the default chord sounds
fm1_add_rfm1(gm1 AUTHORS "Laurent Massy"
             LICENSE_FILES "GPL-3.0-only ({name}, LICENSE)=LICENSE"
                           "Third-party notices ({name}, THIRD-PARTY-NOTICES.md)=THIRD-PARTY-NOTICES.md"
                           "Apache-2.0 (Sonivox EAS, app/dsp/eas/LICENSE-2.0.txt)=app/dsp/eas/LICENSE-2.0.txt"
                           "Sonivox EAS notice (app/dsp/eas/NOTICE)=app/dsp/eas/NOTICE"
                           "GeneralUser GS License v2.0 (replacement instruments)=LICENSES/GeneralUser-GS-LICENSE.txt"
                           "MIT (FluidR3_GM, replacement instruments)=LICENSES/FluidR3_GM-LICENSE.txt"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
                           "SIL OFL 1.1 (Terminus)=LICENSES/Terminus-OFL-1.1.txt")
