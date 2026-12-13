# SPDX-License-Identifier: GPL-3.0-only
# SoundPlant 2.2.0 (https://github.com/daemon-summoner/fm1-soundplant, tag v2.2.0 = 99f496e; daemon-summoner's fork of
# LOOM-8 by Charles Vestal: GPL-3.0-only as a whole, MPL-2.0 files, the acid engine and the 909 models GPL-3.0-only;
# on fm1-base 0a31f39 and felucca-bsp 7a9d4da, MPL-2.0): the fm1-base glue (core-glue/fm1base/README.md) over the
# unmodified submodule and its own submodules (base = fm1-base, base/bsp = felucca-bsp), on core_loom.cmake's pattern
# (LOOM-8 0.30 is on the same fm1-base). Our own build in place of the author's .rfm1 (fm1-base's --rfm1 host gives
# every SysEx to the screen reader): here the managers' SysEx (plat_sx.h) answer the site's Backup, Samples and
# Presets pages (F0 7D 46 4C, the backup's M-UPGRADE framing), the owner's call of 2026-12-12 (RemoteFM1FW issue 10).
# fm1.toml usb_audio_channels = 10: the tracks on channels 3..10, given to hosts as more output channels (aout1).
# The DSP and the sequencer (fm1.toml "o2") are their own units (soundplant_*.c). The generate step is fm1-base's
# build.py generate() with the globals its main() sets from the app's directory (APP, CONF from app/fm1.toml, GEN =
# app/build/gen): the fonts, the factory samples and kits, the build's hash, the presets, the resource region (built
# in: the 909 cymbals, the wavetables, the large type), the screen reader's words; one Python expression, run in app/
# (GEN_ROOT). app/app.c includes app/plat_soundplant.c, the hardware's extras: a clang VFS overlay (-ivfsoverlay,
# written below into the build folder) has the compiler read soundplant_plat.c in its place, the host's version of
# the same names; every file of the submodule is compiled unmodified. fm1.toml app_end = 0x9F000 (the app area, the
# project pool from 0x9F000, the resource region from 0xB3000). Bluetooth, Wi-Fi, Link and Bluetooth audio are the
# device's (radio_none.c). Not gated (the 909 cymbals are the same question as LOOM-8's: the owner's to decide).
set(_sp ${CMAKE_SOURCE_DIR}/cores/fm1-soundplant)
set(_sp_ver 2.2.0)
# build.py --release: APP_VERSION the release in capitals; the package identity fm1.toml's id_prefix (FM-1_57) + the
# major, minor and patch as two digits each (2.1.1: FM-1_57020200, as the release's firmware.json says)
string(TOUPPER "${_sp_ver}" _sp_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_sp_ver}")
set(_sp_id "FM-1_57")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _sp_id "0")
    endif()
    string(APPEND _sp_id "${_d}")
endforeach()
# fm1.toml usb_audio_channels (build.py opt_flags: FM1B_UAC_CH): the app's channels 3..N through plat_usb_ch, given
# to hosts as more output channels (aout1: plat_glue.h, fm1_add_rfm1 AUDIO_OUT)
file(STRINGS ${_sp}/app/fm1.toml _sp_uac REGEX "^usb_audio_channels *=")
string(REGEX MATCH "[0-9]+" _sp_uac_ch "${_sp_uac}")
if(NOT _sp_uac_ch)
    set(_sp_uac_ch 2)
endif()
set(_sp_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
set(_sp_vfs ${CMAKE_BINARY_DIR}/core_vfs/soundplant.yaml)
file(WRITE ${_sp_vfs}.in "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_sp}/app/plat_soundplant.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/soundplant_plat.c\" } ] }\n")
configure_file(${_sp_vfs}.in ${_sp_vfs} COPYONLY)
fm1_add_core(soundplant ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sp} UNIT core_soundplant.c DESC core_soundplant_desc.c
             GATED "builds in the ER-99 909 cymbals (its resource region), the same open question as LOOM-8's"
             EXTRA_SOURCES soundplant_synth.c soundplant_drumline.c soundplant_digisophie.c soundplant_sample.c
                           soundplant_fx.c soundplant_efx.c soundplant_d909.c soundplant_bench.c soundplant_pattern.c
                           soundplant_seq.c
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "SoundPlant by daemon-summoner, a fork of LOOM-8 by Charles Vestal. Built on fm1-base and felucca-bsp (MPL-2.0), from Felucca by Leo Kuroshita (Hügelton Instruments). Knit's unison (the supersaw): after NuSaw (MIT). Tartan: Chordism (MIT). Cane and voile: Mutable Instruments Braids by Emilie Gillet (MIT). Acid: X0X's 303, from Open303 by Robin Schmidt (MIT), with jc303's Devilfish ranges by midilab and dm-Rat's RAT drive by Dave Mollen (GPL-3.0). Reverb: the plate after 9W9 by athousanddetails (with permission), the PlayStation modes PSXVerb (MIT). The 909 kick, snare and clap: renders of 9W9 by athousanddetails (with permission). The 909 models: 9W9's circuits (GPL-3.0). The hat and the 909 cymbals: ER-99's samples by Matthew Cieplak, through 9W9 (GPL-3.0). The x drums: after MACHINEDRUM by Omodaka9375 (MIT). Sophie by Matt Estela (MIT). Clang: digisophie (MIT). Factory breaks: free loops by u/FCTRYBEATS, used with their permission. Recorded instruments: Versilian Studios Chamber Orchestra 2 Community Edition (CC0 1.0). The singing bowl: hollandm on Freesound (CC0 1.0). Fonts: Barlow, Terminus (SIL OFL 1.1)."
             CREDITS_FILES LICENSING.md base/assets/fonts/Barlow-OFL.txt base/assets/fonts/Terminus-LICENSE.txt
             GEN ann_words.h felucca_font.h fm1_res_data.h kits.h presets.h samples.h soundplant_build.h soundplant_font.h
             GEN_ROOT app GEN_PYTHON "${_sp_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_sp_ver}
             FLAGS -ffp-contract=off "-ivfsoverlay${_sp_vfs}"
             DEFINES APP_VERSION="${_sp_app_ver}" FELUCCA_ID="${_sp_id}" FM1B_UAC_CH=${_sp_uac_ch}
                     FM1B_APP_END=0x9F000u FL_APP_END=0x0009F000u   # fm1.toml app_end
             INCLUDES ${_sp}/app ${_sp}/app/dsp ${_sp}/app/seq ${_sp}/base/include ${_sp}/base/device
                      ${_sp}/base/lib)
if(TARGET core_soundplant_obj)
    # (the overlay's file: the unit's dependency, which the compiler's depfile also names)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_soundplant.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/soundplant_plat.c ${_sp_vfs})
endif()
# the .rfm1: its tracks as more output channels (aout1). The licence texts: SoundPlant's COPYING (GPL-3.0), LICENSE
# (MPL-2.0) and LICENSING.md, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the fonts' OFL. It boots on
# Steps with T1 (a kit) chosen, where the white keys write steps: ALGO picks T2 (analog), EDIT opens its Engine page,
# whose keys play the track
fm1_add_rfm1(soundplant AUTHORS "daemon-summoner" AUDIO_OUT ${_sp_uac_ch}
             HOSTED_DESPITE_GATE "909 cymbals compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "GPL-3.0 ({name}, COPYING)=COPYING"
                           "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing (LICENSING.md)=LICENSING.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
                           "Terminus licence (base/assets/fonts/Terminus-LICENSE.txt)=base/assets/fonts/Terminus-LICENSE.txt"
             RUN_ARGS --turn ALGO@2000:1 --press EDIT@2500)
