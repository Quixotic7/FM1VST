# SPDX-License-Identifier: GPL-3.0-only
# BOURDON 0.41 (https://github.com/kevinsint/bourdon, tag v0.41 = 41c7126): a drone instrument, one unit (app/main.c)
# on felucca-bsp (its submodule bsp, 18eadad), run by the Dinghy family's glue (it is not a Dinghy app: core_bourdon.c
# says what is shared). Built as scripts/compile.sh builds it, main.c whole, but felucca-bsp's hardware files are
# replaced: empty files with their names, first on the include path, with their calls in core_bourdon.c. bsp/chip
# comes after them, for the real ota.c and fm1_flash_policy.h. app/ is not on the path (its panel.h is not
# common/panel.h): main.c finds its headers beside it. Nothing is generated (NO_GEN); the version and the identity
# (FM-1_2090041) are app/app_id.h's. The .noinit section attribute is the device's linker's (-Dsection).
# Public: GPL-3.0-only, felucca-bsp's ota.c and fm1_flash_policy.h MPL-2.0. No samples or wavetables; the 5x7 font
# (app/font.h) is the firmware's own.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_brd ${CMAKE_SOURCE_DIR}/cores/bourdon)
set(_brd_ver 0.41)
set(_brd_inc ${CMAKE_BINARY_DIR}/dinghy/bourdon_inc)
foreach(_f fm1_time.h fm1_sys.h fm1_irq.h fm1_guard.h fm1_timer.h fm1_input.h fm1_adc.h fm1_audio.h fm1_lcd.h
           fm1_flash.h libc.c usb.c)
    file(WRITE ${_brd_inc}/${_f} "/* felucca-bsp's ${_f}: its calls are in core_bourdon.c */\n")
endforeach()
fm1_add_core(bourdon ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_brd}
             UNIT core_bourdon.c DESC core_bourdon_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "BOURDON by Kevin Sint, GPL-3.0-only, on felucca-bsp by Leo Kuroshita (Hügelton Instruments) and its contributors, MPL-2.0. The full notices: the release's licences/cores/bourdon/."
             NO_GEN SUBMODULES_RECURSIVE VERSION ${_brd_ver}
             INCLUDES ${_brd_inc} ${_brd}/bsp/chip ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)")
dinghy_core(bourdon core_bourdon.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL and felucca-bsp's MPL-2.0 (its LICENSE and LICENSING.md);
# Emscripten's and musl's are added by fm1_add_rfm1. RUN_ARGS: the three voices' keys (OP1 OP2 OP3: F#, G#, A#),
# each pressed and let go, turn the voices on; a chord held would only select them
fm1_add_rfm1(bourdon AUTHORS "Kevin Sint"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "MPL-2.0 (felucca-bsp's files in {name})=bsp/LICENSE"
                           "LICENSING.md (felucca-bsp, in {name})=bsp/LICENSING.md"
             RUN_ARGS --keys none --key 1@1000+100 --key 3@1300+100 --key 5@1600+100)
