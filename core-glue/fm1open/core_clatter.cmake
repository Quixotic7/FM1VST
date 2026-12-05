# SPDX-License-Identifier: GPL-3.0-only
# CLATTER Pocket 1.0.0 by the CLATTER contributors (allmyfriendsaresynths, clickysteve) (https://github.com/clickysteve/clatter-pocket, tag
# v1.0.0 = 90cce20; GPL-3.0-only, its FM-1 adapter GPL-3.0-only WITH the FM1 SDK linking exception): the Erica Synths
# LXR-02's drum synthesis (by way of CLATTER) as a drum machine with a sequencer and a kit generator. On the FM-1 it
# replaces the instrument application of M-VAVE's open APP (fm1_open, its submodule third_party/fm1_open at 4c7496d):
# firmware/fm1/build.sh removes the stock app's units, adds firmware/fm1/replace/clatter_pocket_app.c and the engine
# files (pocket/), and patches two lines of app/audio_output.c and app/board/audio.c to render through it. The glue
# (core_clatter.c) is the binary SDK and the board for that app: clatter_pocket_app.c is included in the unit
# unmodified, the output mix's gain and clip are the glue's (audio_output.c as patched), and nothing else of fm1_open
# is compiled (its headers only). The engine, panel and sequencer files are their own units, the ones build.sh copies,
# with Build-ClatterPocket.ps1's flags for them (-ffast-math -freciprocal-math, -include pocket_fm1_config.h, the
# single-precision header but in libm.c, -cl-single-precision-constant): the packed tables (POCKET_PACKED_TABLES),
# no FX bus (fx_off.c). Nothing is generated (engine/lxr_tables_packed.c, pocket_param_table.c, pocket_styles.h are
# committed). Submodules: third_party/fm1_open (SUBMODULES_RECURSIVE).
# Not gated: the LXR firmware's files are Erica Synths' own release under GPL-3.0-only with section 7 terms (no
# trademark use beyond a truthful statement, modified versions marked: CLATTER Pocket shows its own name); the
# wavetables and transient tables are part of that firmware; the kits are generated (seq/pocket_kit.c).
set(_clt ${CMAKE_SOURCE_DIR}/cores/clatter-pocket)
set(_clt_ver 1.0.0)
set(_clt_glue ${CMAKE_CURRENT_LIST_DIR})
set(_clt_open ${_clt}/third_party/fm1_open)
file(RELATIVE_PATH _clt_rel ${_clt_glue} ${_clt})
if(NOT EXISTS ${_clt}/firmware/fm1/replace/clatter_pocket_app.c OR NOT EXISTS ${_clt_open}/sdk/include/fm1.h)
    message(FATAL_ERROR "clatter: no firmware/fm1/replace/clatter_pocket_app.c or third_party/fm1_open in ${_clt} "
                        "(a new pin, or the submodule's own submodule not checked out: check the glue)")
endif()
# the units firmware/fm1/build.sh copies into pocket/ (but ParameterArray.c: compiled through pocket_param_table.c)
file(GLOB_RECURSE _clt_lxr_abs CONFIGURE_DEPENDS ${_clt}/lxr/upstream/Core/Src/*.c)
list(FILTER _clt_lxr_abs EXCLUDE REGEX "/(MidiParser|FxBus|wavetable|transientTables|ParameterArray)\\.c$")
list(FILTER _clt_lxr_abs EXCLUDE REGEX "/FX/")
list(SORT _clt_lxr_abs)
set(_clt_units "")
foreach(_f IN LISTS _clt_lxr_abs)
    file(RELATIVE_PATH _r ${_clt} ${_f})
    list(APPEND _clt_units ${_clt_rel}/${_r})
endforeach()
foreach(_f lxr/bridge/lxr_params.c lxr/bridge/libm.c engine/pocket_lxr.c engine/fx_off.c
           ui/pocket_panel.c ui/pocket_midi.c ui/pocket_store.c ui/pocket_history.c
           seq/pocket_seq.c seq/pocket_gen.c seq/pocket_kit.c firmware/fm1/pocket_fm1_libm.c
           engine/pocket_param_table.c engine/lxr_tables_packed.c engine/lxr_tables_unpack.c)
    list(APPEND _clt_units ${_clt_rel}/${_f})
endforeach()

fm1_add_core(clatter ${_clt_glue} SOURCE ${_clt} UNIT core_clatter.c DESC core_clatter_desc.c
             EXTRA_SOURCES ${_clt_units}
             FAMILY fm1open LICENSE GPL-3.0-only
             NO_GEN SUBMODULES_RECURSIVE
             VERSION ${_clt_ver}
             CREDITS "CLATTER Pocket by the CLATTER contributors (allmyfriendsaresynths, clickysteve): the drum machine, its panel, sequencer and kit generator, and CLATTER's port of the engine. A modified version of the Erica Synths LXR-02 firmware's sound engine (Copyright (C) 2012-2026 Erica Synths, GPL-3.0-only with additional terms under section 7). Not made, approved, endorsed or supported by Erica Synths. Rhythm generation after DOWNBEAT (MIT). The FM-1 adapter on M-VAVE's open FM1 APP (fm1_open, Copyright (c) 2026 M-VAVE, GPL-3.0-only with the FM1 SDK linking exception). The full notices: NOTICE.md, THIRD_PARTY_NOTICES.md, the LXR firmware's LICENSE and NOTICE.md."
             DEFINES FM1_HOST_TEST
             FLAGS "-Dsection(x)=aligned(4)"
             INCLUDES ${_clt}/engine ${_clt}/ui ${_clt}/seq)
# the core unit: fm1_open's headers and the app's folder, as the app is compiled (Build-ClatterPocket.ps1 $include);
# only here, since sdk/include has a libc/math.h of its own (newlib's) and the engine's "libc/math.h" is its shim's
set_source_files_properties(${_clt_glue}/core_clatter.c PROPERTIES COMPILE_OPTIONS
    "-I${_clt_open}/sdk/include;-I${_clt_open}/app/synth;-I${_clt_open}/app;-I${_clt_open}/app/board;-I${_clt}/firmware/fm1/replace")
# the engine's units: build.sh's pocket/ include order, then its flags (Build-ClatterPocket.ps1 $pocketFlags, with
# -SinglePrecision as build.sh asks for it)
list(TRANSFORM _clt_units PREPEND ${_clt_glue}/ OUTPUT_VARIABLE _clt_paths)
set(_clt_popt -w -ffast-math -freciprocal-math -ffp-contract=off -cl-single-precision-constant
              -I${_clt_glue}/clatter_inc -I${_clt}/firmware/fm1 -I${_clt}/lxr/shim -I${_clt}/lxr/shim/libc
              -I${_clt}/lxr/upstream/Core/Inc -I${_clt}/engine -I${_clt}/ui -I${_clt}/seq
              -include ${_clt_glue}/clatter_inc/clatter_pre.h -DPOCKET_FM1=1 -DPOCKET_PACKED_TABLES=1)
foreach(_p IN LISTS _clt_paths)
    if(_p MATCHES "/libm\\.c$")
        set_source_files_properties(${_p} PROPERTIES COMPILE_OPTIONS "${_clt_popt}")
    else()
        set_source_files_properties(${_p} PROPERTIES COMPILE_OPTIONS "${_clt_popt};-include;${_clt}/engine/single_precision.h")
    endif()
    set_property(SOURCE ${_p} APPEND PROPERTY OBJECT_DEPENDS ${_clt_glue}/clatter_inc/clatter_pre.h)
endforeach()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL and notices, the LXR
# firmware's licence and notice (section 7 terms), and fm1_open's (its headers, the linking exception). The engine
# starts 1.5 s after power-on (START_MS); then the keys play the kit's voices: rfm1_run's chord sounds
fm1_add_rfm1(clatter AUTHORS "The CLATTER contributors (allmyfriendsaresynths, clickysteve)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "NOTICE.md ({name})=NOTICE.md"
                           "THIRD_PARTY_NOTICES.md ({name})=THIRD_PARTY_NOTICES.md"
                           "GPL-3.0-only with section 7 terms (the Erica Synths LXR firmware in {name})=lxr/upstream/LICENSE"
                           "NOTICE.md (the Erica Synths LXR firmware in {name})=lxr/upstream/NOTICE.md"
                           "GPL-3.0-only with the FM1 SDK linking exception (M-VAVE's fm1_open in {name})=third_party/fm1_open/LICENSE.md")
