# SPDX-License-Identifier: GPL-3.0-only
# VIBEMACHINE WAVE EDITION 1.4.4 by Naik (https://github.com/nykshox-dot/vibemachine-wave-edition, tag v1.4.4 = 53c4379;
# GPL-3.0-only with the FM1 SDK linking exception): a synth groovebox (BASS, LEAD and KEYS tracks over 40 own
# sounds, a note sequencer, 6 x 16 patterns, song mode, 11 FX on the black keys) on M-VAVE's open APP V14
# (fm1_open: app/ over sdk/, whose device engine is the binary sdk/lib/libfm1_engine.a); its own code is app/screen.c and app/vd/. The fm1open glue
# (core-glue/fm1open/README.md) after core_fm1_open (the same Simulator.c and web engine, byte for byte) over the
# unmodified submodule, built as the APP's browser build is (tools/Build-Web.ps1's Build-Simulator): every .c under
# app/ but app/board/ (the hardware), web/ (web/engine: the engine's open C source in the place of libfm1_engine.a,
# and Simulator.c, the browser's platform layer) and third_party/synth/, with FM1_HOST_TEST and FM1_OPEN_WEB, the
# same include order and -fwrapv -ffp-contract=off. Simulator.c is included by the unit, the rest are their own
# units. The proprietary engine library is not linked. Nothing is generated: the sound library (tools/gen_sounds.py)
# is committed as app/vd/vd_sounds.inc. No DX7 bank: app/fm_factory.c holds an
# INIT VOICE only (the stock factory bank is removed).
set(_vw ${CMAKE_SOURCE_DIR}/cores/vibemachine-wave-edition)
set(_vw_ver 1.4.4)
set(_vw_glue ${CMAKE_CURRENT_LIST_DIR})
file(RELATIVE_PATH _vw_rel ${_vw_glue} ${_vw})
file(GLOB_RECURSE _vw_abs CONFIGURE_DEPENDS ${_vw}/app/*.c ${_vw}/web/*.c ${_vw}/third_party/synth/*.c)
list(FILTER _vw_abs EXCLUDE REGEX "/app/board/")
list(FILTER _vw_abs EXCLUDE REGEX "/web/engine/Simulator\\.c$")   # (in the unit)
list(SORT _vw_abs)
set(_vw_units "")
foreach(_f IN LISTS _vw_abs)
    file(RELATIVE_PATH _r ${_vw} ${_f})
    list(APPEND _vw_units ${_vw_rel}/${_r})
endforeach()
if(NOT EXISTS ${_vw}/web/engine/Simulator.c OR NOT EXISTS ${_vw}/app/screen.c OR NOT EXISTS ${_vw}/app/vd/vd_audio.c
   OR NOT EXISTS ${_vw}/firmware/VIBEMACHINE-WAVE-${_vw_ver}.fwsc)
    message(FATAL_ERROR "vibemachinewaveedition: no web/engine/Simulator.c, app/screen.c, app/vd/vd_audio.c or firmware/VIBEMACHINE-WAVE-${_vw_ver}.fwsc in ${_vw} (a new pin: check the glue)")
endif()

fm1_add_core(vibemachinewaveedition ${_vw_glue} SOURCE ${_vw} UNIT core_vibemachinewaveedition.c
             DESC core_vibemachinewaveedition_desc.c
             EXTRA_SOURCES ${_vw_units}
             FAMILY fm1open LICENSE GPL-3.0-only
             NO_GEN
             VERSION ${_vw_ver}
             CREDITS "VIBEMACHINE WAVE EDITION by Naik, from the VIBEMACHINE Android groovebox, on M-VAVE's open FM1 APP (fm1_open V14, Copyright (c) 2026 M-VAVE, GPL-3.0-only with the FM1 SDK linking exception), with its open web engine (incorporating contributions by Vikram Rojo).\nThe FM model is a C adaptation of MSFA / Dexed (Google, Pascal Gauthier: Apache-2.0). The 303 after Open303 (Robin Schmidt), 808 and Pluck after DaisySP (Electrosmith, Emilie Gillet), the SVF after stmlib (Emilie Gillet), the PSG after emu2149 (Mitsutaka Okazaki), the SEA codec after Daninet/sea-codec (Dani Biro): MIT.\nThe full notices: LICENSE.md and THIRD_PARTY.md."
             FLAGS -fwrapv -ffp-contract=off
             DEFINES FM1_HOST_TEST FM1_OPEN_WEB
             INCLUDES ${_vw}/web/engine ${_vw}/web/synth ${_vw}/third_party/synth ${_vw}/sdk/include ${_vw}/app/synth
                      ${_vw}/app)
if(TARGET core_vibemachinewaveedition_obj)
    # the firmware's own units: warnings off, its arithmetic flags (Build-Web.ps1)
    list(TRANSFORM _vw_units PREPEND ${_vw_glue}/ OUTPUT_VARIABLE _vw_paths)
    set_source_files_properties(${_vw_paths} PROPERTIES COMPILE_OPTIONS "-w;-fwrapv;-ffp-contract=off")
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: LICENSE.md (GPL-3.0 with the SDK
# linking exception) and THIRD_PARTY.md (the MIT and Apache-2.0 components compiled in).
fm1_add_rfm1(vibemachinewaveedition AUTHORS "Naik"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE.md"
                           "THIRD_PARTY.md ({name})=THIRD_PARTY.md")
