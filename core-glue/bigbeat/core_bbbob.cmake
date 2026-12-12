# SPDX-License-Identifier: GPL-3.0-only
# BB-BOB R51 (https://github.com/TexasRADIO/bb-bob-firmware, tag r51 = a7ba892; Big Beat Studio's Western swing
# bandstand: 50 tunes and generated originals, band cues, Leon's steel breaks, Bob's recorded calls, an animated
# dance-hall show, and Then / Now bringing in acid bass and drum-machine beats; the firmware GPL-3.0-only). Its own
# glue (core_bbbob.c, bbbob_fw.c, bbbob_banks.c), after BB1's (core_bb1_glue.c), over the unmodified submodule. The
# release (release/R51-RELEASE.json) is tools/build_target.py --base-machine: the engine units below with its flags,
# under src/fm1_main.c + fm1_base_main.inc (Felucca's hardware layer and the base machine's USB / TRS / SAFE MODE),
# whose boot and main loop bbbob_fw.c replays without the hardware. The generated headers are the repository's
# (build/: classic_bank.h, music_bank.h, bob_art.h, leon_clip.h, leon_pcm.h, the hashes the last recorded target
# build, build/r50-scan-ram/REPORT.json, lists; build/r37-complete/showbill_calls.h, the same bytes
# tools/showbill_calls.py makes from build/call-index.json): NO_GEN.
# The banks: the R51 full package (BB-BOB-r51-full.fwsc) carries the application and three banks, which its installer
# writes beside it: release/timbres.bank at 0xA0000, release/voice.bank at 0xB4000 (the show and voice bank: Bob's
# 103 recorded calls), release/art.bank at 0xE8000. They are in the repository; the configure checks them against
# R51-RELEASE.json's SHA-256s, bbbob_banks.c compiles them in (#embed) and core_bbbob.c preloads them into the NOR
# image. Identity FM-1_92361051 (identity.json; the firmware shows it, src/bob_identity.h). The .rfm1's version is the
# revision, 51 (the Firmware Hub's).
# Content (LICENSING.md: "Character art, historical recordings, the Big Beat brand font and musical editions carry
# separate rights"): Bob Wills's recorded calls (historical recordings, the voice bank), his and his band's likeness
# (the show's art), arrangements of his songs (San Antonio Rose, Faded Love, .. : web/classics-index.json, compiled in
# from build/classic_bank.h), Leon McAuliffe's steel break (leon_pcm.h / leon_clip.h), Taylor Rushing's fonts
# (rushing_font.h), Acid-Tabs phrases (CC BY-SA 4.0). Not gated here: the owner decides.
set(_bbb ${CMAKE_SOURCE_DIR}/cores/bb-bob-firmware)
set(_bbb_ver 51)
foreach(_b timbres:37cef61ad3d458bfdcfddced93dea3bb41bc530dde6d49067fd35cea8320e4de
           voice:7faccb9dc07358cc1fbdf3e0add3616af4402b30cdd51e05be35749dce0729a7
           art:05a66dee28cdc3d4ba4e5696236ee069b4473695803dd0d775e0224bb7c09403)
    string(REPLACE ":" ";" _b "${_b}")
    list(GET _b 0 _n)
    list(GET _b 1 _h)
    file(SHA256 ${_bbb}/release/${_n}.bank _got)
    if(NOT _got STREQUAL _h)
        message(FATAL_ERROR "bbbob core: release/${_n}.bank is not R51's (SHA-256 ${_got}, R51-RELEASE.json: ${_h})")
    endif()
endforeach()
# build_target.py --base-machine's units and flags (-Os and the PI32 target aside)
set(_bbb_units swing display rodeo panel showbill bank art_bank art2 bob_identity bb_base timbre_bank voice_bank)
set(_bbb_srcs "")
foreach(_u IN LISTS _bbb_units)
    list(APPEND _bbb_srcs ../../cores/bb-bob-firmware/src/${_u}.c)
endforeach()
set(_bbb_defs SW_TARGET_SCORE_SMALL=1 SW_WITH_CUE=1 SW_HALF_FRAMES=128 SW_WITH_ART=1 SW_WITH_TIMBRE_BANK=1
              SW_WITH_VOICE_BANK=1 SW_WITH_BASE_MACHINE=1 SW_BOB_FULL_SHA=1 SW_TARGET_PERIOD_CACHE=1
              SW_TARGET_CALL_CACHE=1 SW_ACTIVE_VOICES=20)
set(_bbb_incs ${_bbb}/src ${_bbb}/build ${_bbb}/build/r37-complete)
fm1_add_core(bbbob ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bbb} UNIT core_bbbob.c DESC core_bbbob_desc.c
             GATED "compiles in 103 Bob Wills voice clips from historical recordings, art of him and the Texas Playboys and 50 arrangements of his songs with no stated licence, no build switch to leave them out"
             EXTRA_SOURCES bbbob_fw.c bbbob_banks.c ${_bbb_srcs}
             FAMILY bigbeat LICENSE GPL-3.0-only
             CREDITS "BB-BOB by Big Beat Studio, GPL-3.0-only. Acid phrase patterns after J. McConaghy / Acid-Tabs.com, CC BY-SA 4.0. Character art, historical recordings, the Big Beat brand font and musical editions carry separate rights and are not placed under the GPL (LICENSING.md): Big Beat Studio accepts responsibility for every audio asset in the package."
             NO_GEN
             VERSION ${_bbb_ver}
             FLAGS -ffp-contract=off
             DEFINES ${_bbb_defs}
             INCLUDES ${_bbb_incs})
set(_bbb_opt -std=gnu11 -w -ffp-contract=off)
foreach(_i IN LISTS _bbb_incs)
    list(APPEND _bbb_opt -I${_i})
endforeach()
foreach(_u IN LISTS _bbb_srcs)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_u} PROPERTIES
        COMPILE_OPTIONS "${_bbb_opt}" COMPILE_DEFINITIONS "${_bbb_defs}")
endforeach()
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/bbbob_banks.c PROPERTIES
    COMPILE_OPTIONS "-Wno-c23-extensions;--embed-dir=${_bbb}/release"
    COMPILE_DEFINITIONS "FM1CORE_BBBOB_TIMBRES=\"timbres.bank\";FM1CORE_BBBOB_VOICE=\"voice.bank\";FM1CORE_BBBOB_ART=\"art.bank\""
    OBJECT_DEPENDS "${_bbb}/release/timbres.bank;${_bbb}/release/voice.bank;${_bbb}/release/art.bank")

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the firmware's GPL and its
# LICENSING.md (the content notices). Felucca's board layer (vendor/fm1) is the hardware's and is not compiled here.
# BB-BOB powers on stopped, with a classic tune ready: RUN_ARGS presses PLAY.
fm1_add_rfm1(bbbob AUTHORS "Big Beat Studio"
             HOSTED_DESPITE_GATE "Bob Wills recordings, likeness and songs compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name}: the content notices)=LICENSING.md"
             RUN_ARGS --press PLAY@2000)
