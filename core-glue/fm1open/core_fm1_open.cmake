# SPDX-License-Identifier: GPL-3.0-only
# FM1 Open V14 by M-VAVE (https://github.com/m-vave/fm1_open, tag V14 = 4d26685; GPL-3.0-only with the FM1 SDK
# linking exception), M-VAVE's own open firmware for the FM-1: an eight-track groovebox (DX7-style FM, 303, 808,
# Pluck, PSG and sampler tracks, 16 FX demos, a 128-voice DX7 library). M-VAVE's open APP layout (app/ over sdk/,
# whose device engine is the binary sdk/lib/libfm1_engine.a). Its own glue family (core-glue/fm1open/README.md, after
# core_dx747: DX747 is a fork of this APP) over the unmodified submodule, built as the APP's own browser workbench is
# (tools/Build-Web.ps1's Build-Simulator): every .c under app/ but app/board/ (the hardware), web/ (web/engine: the
# engine's open C source in the place of libfm1_engine.a, and Simulator.c, the browser's platform layer) and
# third_party/synth/, with FM1_HOST_TEST and FM1_OPEN_WEB, the same include order and -fwrapv -ffp-contract=off.
# Simulator.c is included by the unit (core_fm1_open.c), the rest are their own units. The proprietary engine library
# is not linked. Nothing is generated (no Python step: the scaffold's "build" module is fm1-base's, not this APP's):
# the factory DX7 bank (tools/Generate-Factory-DX7.mjs) is committed as app/fm_factory.inc, and the sample bank
# is synthesized at start-up (web/synth/demo_bank.h).
set(_fo ${CMAKE_SOURCE_DIR}/cores/fm1_open)
set(_fo_ver 14)
set(_fo_glue ${CMAKE_CURRENT_LIST_DIR})
file(RELATIVE_PATH _fo_rel ${_fo_glue} ${_fo})
file(GLOB_RECURSE _fo_abs CONFIGURE_DEPENDS ${_fo}/app/*.c ${_fo}/web/*.c ${_fo}/third_party/synth/*.c)
list(FILTER _fo_abs EXCLUDE REGEX "/app/board/")
list(FILTER _fo_abs EXCLUDE REGEX "/web/engine/Simulator\\.c$")   # (in the unit)
list(SORT _fo_abs)
set(_fo_units "")
foreach(_f IN LISTS _fo_abs)
    file(RELATIVE_PATH _r ${_fo} ${_f})
    list(APPEND _fo_units ${_fo_rel}/${_r})
endforeach()
if(NOT EXISTS ${_fo}/web/engine/Simulator.c OR NOT EXISTS ${_fo}/app/screen.c)
    message(FATAL_ERROR "fm1_open: no web/engine/Simulator.c or app/screen.c in ${_fo} (a new pin: check the glue)")
endif()
file(STRINGS ${_fo}/app/version.h _fo_file_ver REGEX "^#define FM1_RELEASE_VERSION ")
if(NOT _fo_file_ver MATCHES "\"V${_fo_ver}\"")
    message(FATAL_ERROR "fm1_open: app/version.h says ${_fo_file_ver}, the glue V${_fo_ver} (a new pin: check the glue)")
endif()

fm1_add_core(fm1_open ${_fo_glue} SOURCE ${_fo} UNIT core_fm1_open.c DESC core_fm1_open_desc.c
             EXTRA_SOURCES ${_fo_units}
             FAMILY fm1open LICENSE GPL-3.0-only
             GATED "compiles in M-VAVE's 128-voice V15 factory DX7 bank (app/fm_factory.inc, the same bank as DX747's, M-VAVE grants it under Apache-2.0 in THIRD_PARTY.md), whose last 32 voices carry classic DX7 factory names"
             NO_GEN
             VERSION ${_fo_ver}
             CREDITS "FM1 Open by M-VAVE (Copyright (c) 2026 M-VAVE, GPL-3.0-only with the FM1 SDK linking exception), with its open web engine (incorporating contributions by Vikram Rojo).\nThe FM model is a C adaptation of MSFA / Dexed (Google, Pascal Gauthier: Apache-2.0). The 303 after Open303 (Robin Schmidt), 808 and Pluck after DaisySP (Electrosmith, Emilie Gillet), the SVF after stmlib (Emilie Gillet), the PSG after emu2149 (Mitsutaka Okazaki), the SEA codec after Daninet/sea-codec (Dani Biro): MIT.\nThe 128-voice factory DX7 bank is M-VAVE's V15 bank (Apache-2.0, THIRD_PARTY.md). The full notices: LICENSE.md and THIRD_PARTY.md."
             FLAGS -fwrapv -ffp-contract=off
             DEFINES FM1_HOST_TEST FM1_OPEN_WEB
             INCLUDES ${_fo}/web/engine ${_fo}/web/synth ${_fo}/third_party/synth ${_fo}/sdk/include ${_fo}/app/synth
                      ${_fo}/app)
if(TARGET core_fm1_open_obj)
    # the firmware's own units: warnings off, its arithmetic flags (Build-Web.ps1)
    list(TRANSFORM _fo_units PREPEND ${_fo_glue}/ OUTPUT_VARIABLE _fo_paths)
    set_source_files_properties(${_fo_paths} PROPERTIES COMPILE_OPTIONS "-w;-fwrapv;-ffp-contract=off")
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the APP's LICENSE.md (GPL-3.0 with
# the SDK linking exception) and THIRD_PARTY.md (the MIT and Apache-2.0 components compiled in, the factory bank's
# source). The built-in keys play the selected track (track 1, a DX7 voice, at power-on): rfm1_run's chord sounds.
fm1_add_rfm1(fm1_open AUTHORS "M-VAVE"
             HOSTED_DESPITE_GATE "M-VAVE's V15 factory DX7 bank compiled in (as DX747): built as M-VAVE ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-05"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE.md"
                           "THIRD_PARTY.md ({name})=THIRD_PARTY.md")
