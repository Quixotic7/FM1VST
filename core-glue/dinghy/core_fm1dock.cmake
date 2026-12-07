# SPDX-License-Identifier: GPL-3.0-only
# fm1-dock 1.1.0 (https://github.com/joakimeriksson/fm1-dock, tag v1.1.0 = 6cc3f05): Joakim Eriksson's module host,
# the Standard package (fm1-dock-1.1.0.fwsc: tools/build.py PACKAGE cs1, scintilla, obervave, and the built-in sine).
# The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/fm1-dock (shared with the sid core,
# which takes reSID from it: modules/sid/resid is the same at v0.7.1, v1.0.1 and v1.1.0). See core_fm1dock.c for what is the
# device's and what is not (the deploys of add-ons: machine code for the FM-1's CPU, refused).
#
# The host unit: firmware/src/dock.c on Dinghy's platform.c in its host branch (DINGHY_HOST), whose fake FM-1 is
# fm1dock_host.c: clang's -ivfsoverlay maps the path platform.c includes ("../../tests/host.c", fm1-dock's copy of
# Dinghy's small host, which knows nothing of dock.c) to it, and firmware/hal/fm1_uart.h (the DIN jack's UART, which
# dock.c includes itself) to fm1dock_uart.h.
# The modules: their own units, compiled as tools/hbmod.py builds them (module.cfg's cflags, per file), each
# descriptor renamed as tools/build.py names the built-in sine's. OberVave's module platform (modules/obervave/
# obervave/platform.c) masks the CPU's interrupts with two instructions of the FM-1's CPU (cli; csync, sti) around
# its few moments with the audio ISR's state: one thread here, so a copy in the build tree without them, overlaid
# the same way (configure fails if the lines are not found). The fixed-point Scintilla engine's units -O2, its app
# -Os, as module.cfg says.
# No generate step: firmware/gen and the modules' tables are committed (NO_GEN). Version: the release tag's (build.py
# --release 1.1.0: APP_VER), APP_BUILD and the identity FM-1_921 in core_fm1dock.c.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_dock ${CMAKE_SOURCE_DIR}/cores/fm1-dock)
set(_dock_ver 1.1.0)
if(NOT EXISTS ${_dock}/firmware/src/dock.c)
    message(FATAL_ERROR "fm1dock core: ${_dock} is empty: run git submodule update --init cores/fm1-dock")
endif()
# OberVave's module platform without the CPU's interrupt instructions
set(_dock_gen ${CMAKE_BINARY_DIR}/dinghy/fm1dock)
file(READ ${_dock}/modules/obervave/obervave/platform.c _p)
set(_cli "static void fm1_irq_off(void) { __asm__ volatile(\"cli\" ::: \"memory\"); }")
set(_sti "static void fm1_irq_on(void) { __asm__ volatile(\"csync\\n\\tsti\" ::: \"memory\"); }")
string(FIND "${_p}" "${_cli}" _f1)
string(FIND "${_p}" "${_sti}" _f2)
if(_f1 EQUAL -1 OR _f2 EQUAL -1)
    message(FATAL_ERROR "fm1dock core: modules/obervave/obervave/platform.c no longer has fm1_irq_off / fm1_irq_on as the glue expects")
endif()
string(REPLACE "${_cli}" "static void fm1_irq_off(void) {}   /* (fm1dock core: one thread) */" _p "${_p}")
string(REPLACE "${_sti}" "static void fm1_irq_on(void) {}" _p "${_p}")
file(WRITE ${_dock_gen}/obv_platform.c.tmp "${_p}")
configure_file(${_dock_gen}/obv_platform.c.tmp ${_dock_gen}/obv_platform.c COPYONLY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_dock}/modules/obervave/obervave/platform.c)
set(_dock_vfs ${_dock_gen}/vfs.yaml)
file(WRITE ${_dock_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [
  { \"type\": \"file\", \"name\": \"${_dock}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/fm1dock_host.c\" },
  { \"type\": \"file\", \"name\": \"${_dock}/firmware/hal/fm1_uart.h\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/fm1dock_uart.h\" },
  { \"type\": \"file\", \"name\": \"${_dock}/modules/obervave/obervave/platform.c\", \"external-contents\": \"${_dock_gen}/obv_platform.c\" } ] }\n")
# the modules' units (glue dir relative), and their flags
set(_dock_rel ../../cores/fm1-dock)
set(_dock_mod_sine ${_dock_rel}/modules/sine/sine.c)
set(_dock_mod_cs1 ${_dock_rel}/modules/cs1/cs1_module.c)
set(_dock_mod_obv ${_dock_rel}/modules/obervave/obervave_module.c)
set(_dock_mod_sc_app ${_dock_rel}/modules/scintilla/sc_module.c)
set(_dock_mod_sc_eng ${_dock_rel}/modules/scintilla/engine/sc_synth.c ${_dock_rel}/modules/scintilla/engine/sc_voice.c)
fm1_add_core(fm1dock ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_dock}
             UNIT core_fm1dock.c DESC core_fm1dock_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             GATED "compiles in CS-1 presets converted from Arturia's commercial CS-80 V (cs1.c, tools/arturia_convert.py) and Scintilla's 80 Elka Synthex factory ROM programs"
             EXTRA_SOURCES ${_dock_mod_sine} ${_dock_mod_cs1} ${_dock_mod_obv} ${_dock_mod_sc_app} ${_dock_mod_sc_eng}
             CREDITS "fm1-dock by Joakim Eriksson: the module host, its picker, options, master EQ, banks and deploy protocol, on Dinghy by zvenson, over Felucca's platform by Leo Kuroshita (Hügelton Instruments) with SLOOP's changes by isod89, GPL-3.0-only. The key sensing after Velo by Charles Vestal, by way of CS-1. The modules in the Standard package: CS-1 by twochannels (its CS-80 voice), Scintilla by Joakim Eriksson (the Elka Synthex engine), OberVave by zvenson, wrapped by Joakim Eriksson, and Dinghy's sine. The screen font: Terminus (SIL OFL 1.1). The full notices: LICENSING.md and the modules' own."
             NO_GEN VERSION ${_dock_ver}
             INCLUDES ${_dock}/firmware/gen ${_dock}/firmware/dock ${_dock}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_dock_vfs}")
if(TARGET core_fm1dock_obj)
    # (the overlaid files are not in the compiler's dependency list under their real names)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_fm1dock.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/fm1dock_host.c ${CMAKE_CURRENT_LIST_DIR}/fm1dock_uart.h ${_dock_vfs})
    # the modules as tools/hbmod.py builds them: modules/lib on the path, module.cfg's cflags, the descriptor renamed
    # (their warnings off: the firmware's own code; native and, read by fm1_add_rfm1, the .rfm1's)
    set(_m "-w;-O2;-Dsection(x)=aligned(4);-I${_dock}/modules/lib")
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_dock_mod_sine} PROPERTIES
        COMPILE_OPTIONS "${_m};-DHB_DESC=const hb_module_t hb_builtin_sine")
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_dock_mod_cs1} PROPERTIES
        COMPILE_OPTIONS "${_m};-I${_dock}/modules/cs1;-DHB_DESC=const hb_module_t hb_builtin_cs1")
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_dock_mod_obv} PROPERTIES
        COMPILE_OPTIONS "${_m};-ivfsoverlay;${_dock_vfs};-DREV_DIV=2u;-DDLY_MAX=20480u;-DHB_DESC=const hb_module_t hb_builtin_obervave"
        OBJECT_DEPENDS "${_dock_gen}/obv_platform.c;${_dock_vfs}")
    set(_sc "${_m};-I${_dock}/modules/scintilla/engine;-I${_dock}/modules/scintilla;-DHB_MODULE;-DSC_LANES=2;-DHB_DESC=const hb_module_t hb_builtin_scintilla")
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_dock_mod_sc_app} PROPERTIES COMPILE_OPTIONS "${_sc};-Os")
    foreach(_f IN LISTS _dock_mod_sc_eng)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES COMPILE_OPTIONS "${_sc}")
    endforeach()
endif()
dinghy_core(fm1dock core_fm1dock.c)
# (no golden check: fm1-dock has no host sim of its own; its computer builds run the device package in fm1-emu)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify. The
# licence texts: fm1-dock's GPL-3.0 and LICENSING.md (the host, the platform, the modules), the Terminus font's OFL
# (the host's font and OberVave's), CS-1's, Scintilla's and OberVave's own LICENSING.md, OberVave's licence.
# RUN_ARGS: none. A fresh dock powers on with the built-in sine (nothing picked yet: dock.c's key 0 finds the sine),
# as the device does; the picker (HOME) lists CS-1, SCINTILLA and OBERVAVE.
fm1_add_rfm1(fm1dock AUTHORS "Joakim Eriksson"
             HOSTED_DESPITE_GATE "CS-1 presets from Arturia's CS-80 V and the Elka Synthex factory programs compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-06"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "LICENSING.md (CS-1 by twochannels in {name})=modules/cs1/cs1/LICENSING.md"
                           "LICENSING.md (Scintilla in {name})=modules/scintilla/LICENSING.md"
                           "GPL-3.0-only (OberVave by zvenson in {name})=modules/obervave/obervave/LICENSE"
                           "LICENSING.md (OberVave in {name})=modules/obervave/obervave/LICENSING.md")
