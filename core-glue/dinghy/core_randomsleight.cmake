# SPDX-License-Identifier: GPL-3.0-only
# RANDOM-SLEIGHT 0.2 (https://github.com/salamattder/random-sleight, tag v0.2 = bcda4b8): Chewie's self-playing random
# instrument, an fm1-dock module (module/rsleight.c) built as a solo app on fm1-dock (build.sh: tools/build.py
# --modules module --name random-sleight --app-name RANDOM-SLEIGHT --identity FM-1_96411 --release 0.2). fm1-dock is
# the copy in its tree, fm1-dock/ (joakimeriksson/fm1-dock b3e87ec: v1.1.1 and three commits, unchanged but for
# build.py's identity check, fm1-dock/VENDORED.md), so this core builds from the one submodule cores/random-sleight.
# The Dinghy family glue (core-glue/dinghy/), core_fm1dock's shape: see core_randomsleight.c for what is the device's.
#
# The host unit: fm1-dock/firmware/src/dock.c on Dinghy's platform.c in its host branch (DINGHY_HOST), whose fake FM-1
# is the fm1dock core's fm1dock_host.c (used unchanged): clang's -ivfsoverlay maps the path platform.c includes
# ("../../tests/host.c") to it, and firmware/hal/fm1_uart.h (the DIN jack's UART, which dock.c includes) to
# fm1dock_uart.h. The module: its own unit, compiled as tools/hbmod.py builds it (modules/lib and the module's
# directory on the path, -O2, module.cfg's -ffp-contract=off; its -mcpu=r3 -mfprev1 are the FM-1 CPU's), the
# descriptor renamed as tools/build.py names the built-in sine's; the sine built in. hbmod.py links modules/lib's
# hb_lib.c into a module for the compiler's memset / memcpy: the C library's here.
# No generate step: firmware/gen is committed (NO_GEN). Version: the release tag's (build.sh --release 0.2: APP_VER),
# APP_BUILD and the identity FM-1_96411 in core_randomsleight.c.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_rsl ${CMAKE_SOURCE_DIR}/cores/random-sleight)
set(_rsl_ver 0.2)
set(_rsl_dock ${_rsl}/fm1-dock)
if(NOT EXISTS ${_rsl_dock}/firmware/src/dock.c)
    message(FATAL_ERROR "randomsleight core: ${_rsl} is empty: run git submodule update --init cores/random-sleight")
endif()
set(_rsl_vfs ${CMAKE_BINARY_DIR}/dinghy/randomsleight_vfs.yaml)
file(WRITE ${_rsl_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [
  { \"type\": \"file\", \"name\": \"${_rsl_dock}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/fm1dock_host.c\" },
  { \"type\": \"file\", \"name\": \"${_rsl_dock}/firmware/hal/fm1_uart.h\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/fm1dock_uart.h\" } ] }\n")
# the module's unit and the built-in sine (glue dir relative)
set(_rsl_mod ../../cores/random-sleight/module/rsleight.c)
set(_rsl_sine ../../cores/random-sleight/fm1-dock/modules/sine/sine.c)
fm1_add_core(randomsleight ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_rsl}
             UNIT core_randomsleight.c DESC core_randomsleight_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             EXTRA_SOURCES ${_rsl_sine} ${_rsl_mod}
             CREDITS "RANDOM-SLEIGHT by Chewie (salamattder): the eight random channels, the synth (drone, bass, FM lead, noise hats, kick), the crusher, delay and reverb, the screens and the factory sounds, GPL-3.0-only. Inspired by eight-channel looping random voltage generators (Befaco x Mylar Melodies RANDOM8), not affiliated with them. A solo app on fm1-dock by Joakim Eriksson and contributors (the module host, its options, settings and deploy protocol), on Dinghy by zvenson, over Felucca's platform by Leo Kuroshita (Hügelton Instruments) with SLOOP's changes by isod89, GPL-3.0-only. The screen font: Terminus (SIL OFL 1.1). The full notices: fm1-dock/LICENSING.md."
             NO_GEN VERSION ${_rsl_ver} DEFINES APP_VER="${_rsl_ver}"
             INCLUDES ${_rsl_dock}/firmware/src ${_rsl_dock}/firmware/gen ${_rsl_dock}/firmware/dock
                      ${_rsl_dock}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_rsl_vfs}")
if(TARGET core_randomsleight_obj)
    # (the overlaid files are not in the compiler's dependency list under their real names)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_randomsleight.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/fm1dock_host.c ${CMAKE_CURRENT_LIST_DIR}/fm1dock_uart.h ${_rsl_vfs})
    # the module and the sine as tools/hbmod.py / build.py build them (their warnings off: the firmware's own code;
    # native and, read by fm1_add_rfm1, the .rfm1's)
    set(_m "-w;-O2;-Dsection(x)=aligned(4);-I${_rsl_dock}/firmware/dock;-I${_rsl_dock}/modules/lib")
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_rsl_sine} PROPERTIES
        COMPILE_OPTIONS "${_m};-DHB_DESC=const hb_module_t hb_builtin_sine")
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_rsl_mod} PROPERTIES
        COMPILE_OPTIONS "${_m};-I${_rsl}/module;-ffp-contract=off;-DHB_DESC=const hb_module_t hb_builtin_rsleight")
endif()
dinghy_core(randomsleight core_randomsleight.c)
# (no golden check: its tests/host.c runs the module alone, not the dock)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify. The
# licence texts: GPL-3.0 (the repository's), fm1-dock's LICENSING.md, the Terminus font's OFL (licences/salamattder/:
# the vendored fm1-dock/ leaves out fm1-dock's assets/fonts/Terminus-LICENSE.txt, which its LICENSING.md names; the
# same text, byte for byte, as fm1-dock's at b3e87ec).
# RUN_ARGS: PLAY at 2 s. A new install starts the module (HB_SOLO); the keys sound at once, PLAY (or MIDI Start)
# starts the eight channels, the firmware's point.
fm1_add_rfm1(randomsleight AUTHORS "Chewie"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md (fm1-dock in {name})=fm1-dock/LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/salamattder/Terminus-LICENSE.txt"
             RUN_ARGS --press PLAY@2000)
