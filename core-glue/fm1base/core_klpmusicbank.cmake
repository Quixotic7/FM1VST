# SPDX-License-Identifier: GPL-3.0-only
# KLP Music Bank 1.2.1 (https://github.com/Kaikani/klp-music-bank, tag v1.2.1 = 40b915b; Kai Laigo Productions'
# generative music box: one button writes a melody, chords, a bassline and a beat in one of eight styles from a 16-bit
# seed and plays them on its own synth; MPL-2.0, on fm1-base 0a31f39 and felucca-bsp 7a9d4da, MPL-2.0, carried in the
# repository under base/ and base/bsp/ (LICENSING.md: a copy, unmodified; no submodules)): the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule, from BIG SCREEN SFX's (core_bigscreensfx.*: the same
# fm1-base). All of the app is app.c, in the core unit (fm1.toml o2 is empty). The build is the release's: build.sh
# --release 1.2.1 = base/tools/build.py app --release 1.2.1: APP_VERSION "1.2.1", the identity fm1.toml id_prefix
# FM-1_558 + 01 02 01; fm1.toml usb_audio_in_channels = 4 (build.py usb_audio_flags: FM1B_UAC_CH 4, FM1B_UAC_CAPTURE 1,
# FM1B_UAC_24 1): the four stems, given to hosts as aout1's channels 3..6 (core_klpmusicbank.c). fm1.toml's companion
# (the computer app's file services) is not built.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words; one Python expression, run in
# app/ (GEN_ROOT). Not gated.
set(_klp ${CMAKE_SOURCE_DIR}/cores/klp-music-bank)
set(_klp_ver 1.2.1)
# build.py --release: APP_VERSION the release in capitals; the identity fm1.toml's id_prefix (FM-1_558) + the major,
# minor and patch as two digits each
string(TOUPPER "${_klp_ver}" _klp_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_klp_ver}")
set(_klp_id "FM-1_558")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _klp_id "0")
    endif()
    string(APPEND _klp_id "${_d}")
endforeach()
set(_klp_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
if(NOT EXISTS ${_klp}/app/app.c OR NOT EXISTS ${_klp}/base/device/unity.c)
    message(FATAL_ERROR "klpmusicbank: no app/app.c or base/device/unity.c in ${_klp} (a new pin: check the glue)")
endif()
fm1_add_core(klpmusicbank ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_klp} UNIT core_klpmusicbank.c
             DESC core_klpmusicbank_desc.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "KLP Music Bank by Kai Laigo Productions, MPL-2.0. Every sound synthesised on the chip: no samples. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_klp_gen}" PYTHON_NEEDS raqm
             VERSION ${_klp_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_klp_app_ver}" FELUCCA_ID="${_klp_id}" FM1B_UAC_CH=4 FM1B_UAC_CAPTURE=1 FM1B_UAC_24=1
             INCLUDES ${_klp}/app ${_klp}/base/include ${_klp}/base/device ${_klp}/base/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: KLP Music Bank's LICENSE (MPL-2.0)
# and LICENSING.md, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. The power-on chord plays
# the lead (the keys are the lead's); the four stems as aout1 (channels 3..6), the lead's stem sounding.
fm1_add_rfm1(klpmusicbank AUTHORS "Kai Laigo Productions" AUDIO_OUT 6
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing (LICENSING.md)=LICENSING.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --expect-aout 6)
