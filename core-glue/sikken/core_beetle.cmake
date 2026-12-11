# SPDX-License-Identifier: GPL-3.0-only
# BEETLE 1.90.0 (https://github.com/SikkenWorks/BEETLE, tag V1.90.0 = 63e2cfd): Joppe Sikken's (SikkenWorks)
# six-channel tracker, a native FM-1 application on Felucca's HAL (firmware/fm1-native, grown from SikkenWorks' ETCH:
# bringup.c with TRACK_FIRMWARE and the track_* units). The SikkenWorks family's glue (core-glue/sikken: sikken_hal.h,
# hal/fm1_flash.h, ota_trusted_loader.h, sikken_glue.h, shared with ETCH and RUPTURE; core_beetle.c) over the
# unmodified submodule cores/BEETLE.
# THE VERSION: the tag V1.90.0 (GitHub "Latest", its asset BEETLE-V1.9.fwsc); the firmware calls itself V1.9
# (beetle_help.h, the splash). The package identity (FELUCCA_ID, bringup.c / build.py "product") is FM-1_2123 for
# every release.
# THE BUILD: build.py's units and settings as the release's app is built (README: build.py --beetle-storage-lab
# --updater --usb-audio --beetle-v2: TRACK_FIRMWARE, BEETLE_NATIVE_V2 and BEETLE_NATIVE_STORAGE 1, the updater on,
# ETCH's legacy storage off), but ETCH_NATIVE_UAC 0 (USB audio out: a core's audio is its output). Nothing is
# generated (the tables and the drum ROM are committed). -Dsection(x)=aligned(4): the section attributes, which
# Mach-O rejects. bringup.c is the submodule's as it is (no pi32v2 instruction in it).
set(_bt ${CMAKE_SOURCE_DIR}/cores/BEETLE)
set(_bt_fw ${_bt}/firmware/fm1-native)
set(_bt_g ${CMAKE_CURRENT_LIST_DIR})

# ---- the overlays (sikken.cmake's sikken_vfs: the device's HAL as sikken_hal.h, hal/fm1_flash.h,
# ota_trusted_loader.h all zero, so the JieLi loader stays out of the core)
include(${CMAKE_CURRENT_LIST_DIR}/sikken.cmake)
sikken_vfs(_bt_vfs beetle ${_bt_fw})

# ---- the core: bringup.c (with the glue) the unit, build.py's other units its extra sources (its list, in order,
# then --beetle-v2's)
set(_bt_units track_core track_name track_mixer track_song track_chip track_drum beetle_drum_rom track_project_store
              track_journal beetle_flash_layout audio_core native_performance native_seq_ui native_pattern_bank
              native_project_codec native_wave_fx native_fx native_factory wave_editor wave_store native_digest
              native_panel_midi native_performance_midi
              beetle_storage_v2_reader beetle_storage_v2_writer beetle_project_pack_v2 beetle_dpcm4
              beetle_bd4_prefetch beetle_bd4_live)
file(RELATIVE_PATH _bt_rel ${_bt_g} ${_bt_fw})
set(_bt_extra "")
foreach(_u IN LISTS _bt_units)
    list(APPEND _bt_extra ${_bt_rel}/${_u}.c)
endforeach()
fm1_add_core(beetle ${_bt_g} SOURCE ${_bt} UNIT core_beetle.c DESC core_beetle_desc.c
             EXTRA_SOURCES ${_bt_extra}
             FAMILY sikken LICENSE GPL-3.0-only NO_GEN
             CREDITS "BEETLE by SikkenWorks (Joppe Sikken): the tracker, its drum, chip, SID-style and NES-style instruments, the factory drum kit (synthesised by tools/create_v044_kit.py) and the interface (github.com/SikkenWorks/BEETLE). Built on Felucca by Leo Kuroshita (@kurogedelic, Hügelton Instruments): its hardware layer, startup, LCD, input, audio, battery and boot / update code, by way of SikkenWorks' ETCH (GPL-3.0-only). The SID-style voices are inspired by reSID (Dag Lem) and the NES voices take Nes_Snd_Emu (Shay Green, LGPL-2.1) as a technical reference: no code of either is in it. The FM1 is M-VAVE's: BEETLE is unofficial third-party firmware."
             CREDITS_FILES LICENSES/FELUCCA-LICENSING.txt
             VERSION 1.90.0
             FLAGS -ffp-contract=off "-Dsection(x)=aligned(4)" "-ivfsoverlay${_bt_vfs}"
             DEFINES TRACK_FIRMWARE=1 BEETLE_NATIVE_V2=1 BEETLE_NATIVE_STORAGE=1 BEETLE_PILOT=0
                     ETCH_FLASH_READ_ONLY=0 ETCH_NATIVE_STORAGE=0 ETCH_NATIVE_OTA=1 ETCH_TEST_RESTORE_ONLY=0
                     ETCH_NATIVE_UAC=0 ETCH_NATIVE_UAC_48K=0 ETCH_P04_EXPANDED=0 ETCH_P05_MULTI=0
                     ETCH_STORE_SPARE_ENABLED=0 ETCH_STORE_OWNED_ENABLED=0
             INCLUDES ${_bt_fw} ${_bt_g})
sikken_units(beetle ${_bt_fw} ${_bt_vfs} ${_bt_units})

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: what is compiled in, all
# GPL-3.0-only (BEETLE's own code, its synthesised drum kit and art, Felucca's HAL and drivers), the GPL and Felucca's
# licensing notes; the Nes_Snd_Emu text the author ships beside its credit. Not the JieLi loader's Apache-2.0 (left
# out: ota_trusted_loader.h). RUN_ARGS: SEL opens NEW PROJECT on the start screen's NEW / LOAD PROJECT selector
# (silent until then: no project is playing).
fm1_add_rfm1(beetle AUTHORS "SikkenWorks (Joppe Sikken)" "Leo Kuroshita (Hügelton Instruments)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "Felucca licensing (in {name})=LICENSES/FELUCCA-LICENSING.txt"
                           "LGPL-2.1 (Nes_Snd_Emu, credited as a reference in {name})=LICENSES/NES-SND-EMU-LGPL-2.1.txt"
             RUN_ARGS --press SEL@2000)
