# SPDX-License-Identifier: GPL-3.0-only
# TastyWaves 1.0.1 (https://github.com/marksweiss/tastywaves, tag v1.0.1 = 15fd698, annotated tag c129a39) by Mark
# Weiss: a wavetable synth on Dinghy (zvenson) over Felucca / SLOOP. The Dinghy family glue (core-glue/dinghy/) over the
# unmodified submodule cores/tastywaves, in its host mode (DINGHY_HOST). platform.c includes "../../tests/host.c" by a
# relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to tastywaves_host.c, as
# core_obscuraline.cmake does. The headers in firmware/gen are committed, and the device's build.py builds those
# (NO_GEN); the version and identity are the release's (tools/build.py --release 1.0.1: APP_VER "1.0.1", PRODUCT
# FM-1_937 for every release). The .pool section attribute is the device's linker's (-Dsection). The glue's common/ comes
# first for quoted includes (-iquote, before firmware/src): the firmware has a panel.h of its own, which its files find
# beside them, and dinghy_pre.h wants common/panel.h.
# Public: GPL-3.0-only; its 12 factory wavetables are synthesised by tools/gen_wavetables.py (no third-party table
# data); the fonts are Spleen (BSD-2-Clause).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_tw ${CMAKE_SOURCE_DIR}/cores/tastywaves)
set(_tw_ver 1.0.1)
set(_tw_vfs ${CMAKE_BINARY_DIR}/dinghy/tastywaves_vfs.yaml)
file(WRITE ${_tw_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_tw}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/tastywaves_host.c\" } ] }\n")
fm1_add_core(tastywaves ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_tw}
             UNIT core_tastywaves.c DESC core_tastywaves_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "TastyWaves by Mark Weiss (the synth, its wavetables and tools), built on Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. The fonts: Spleen by Frederic Cambus, BSD 2-Clause. The full notices: the release's licences/cores/tastywaves/."
             NO_GEN VERSION ${_tw_ver} DEFINES APP_VER="${_tw_ver}"
             INCLUDES ${_tw}/firmware/src ${_tw}/firmware/gen ${_tw}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_tw_vfs}" "-iquote" "${FM1_COMMON_DIR}")
if(TARGET core_tastywaves_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_tastywaves.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/tastywaves_host.c ${_tw_vfs})
endif()
dinghy_core(tastywaves core_tastywaves.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the Spleen font's (rendered into
# firmware/gen/felucca_font.h); not Terminus (no longer in the build) nor the JieLi SDK's Apache-2.0 (device packages
# only). RUN_ARGS: none (the keys play patch 1 after the ~3 s splash).
fm1_add_rfm1(tastywaves AUTHORS "Mark Weiss"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "BSD-2-Clause (the Spleen font in {name})=assets/fonts/Spleen-LICENSE.txt")
