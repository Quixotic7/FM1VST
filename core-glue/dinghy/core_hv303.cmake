# SPDX-License-Identifier: GPL-3.0-only
# HV-303 90s Acid Dreambox 2.2.8-3030 by Hanz Volt (https://github.com/HanzVolt/HV-303, tag v2.2.8-3030 = 46355f5): a
# TB-303 circuit model with sequencer, drums, the GHOST pad, FX, LIVE and RADIO. Not a Felucca web build (the manager's
# guess): the FM-1 tree fm1/ is a Dinghy-family firmware (Dinghy's platform.c by way of P-Vox, with the screen mirror
# and the second core), so the Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/HV-303, in its
# host mode (DINGHY_HOST, as the author's own host build fm1/tests/host.c). platform.c includes "../../tests/host.c" by
# a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to hv303_host.c, as
# core_twirl.cmake does. The app is one unit, fm1/firmware/src/volt.c (platform.c, then tb303_app.c and the engine's
# units), as fm1/tools/build.py builds it for release.sh: APP_VER "2.2.8-3030" (TB303_VER), identity FM-1_3030.
# The shared sources in common/ are copied into fm1/firmware/src by common/sync.sh: at the pin the copies are the same
# byte for byte, and the generated headers (tables, skin and LARGE assets, drum patterns, the drum kit) are committed
# (NO_GEN). The .pool section attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h.
# Compiled in: tb303_drum_samples_fm1.h (and tb303_drum_samples.h), the drum kit from Hanz Volt's own TR-808 / TR-909
# recordings, "not offered under GPL-3.0 by this repository" (NOTICE.txt): GATED, hosted only (the owner's call of
# 2026-12-07). NOTICE.txt and ATTRIBUTION.txt travel with the .rfm1. The Terminus font SIL OFL 1.1, the LARGE skin's
# glyphs rasterised from Liberation, Barlow Condensed, Aldrich, Questrial, Comfortaa and URW Gothic (gen_large_assets.py;
# their licence texts are not in the repository).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_hv ${CMAKE_SOURCE_DIR}/cores/HV-303)
set(_hv_ver 2.2.8-3030)
set(_hv_fw ${_hv}/fm1/firmware)
set(_hv_vfs ${CMAKE_BINARY_DIR}/dinghy/hv303_vfs.yaml)
file(WRITE ${_hv_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_hv}/fm1/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/hv303_host.c\" } ] }\n")
fm1_add_core(hv303 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_hv}
             UNIT core_hv303.c DESC core_hv303_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             GATED "compiles in the drum kit from Hanz Volt's own TR-808 and TR-909 recordings, which the repository does not license (NOTICE.txt)"
             CREDITS "HV-303 90s Acid Dreambox by Hanz Volt (the TB-303 circuit model in ORIGINAL and DEVILFISH modes, the sequencer, ACID GEN and EVOLVE, the drums and their recordings, the GHOST pad, the delay, reverb and EQ, LIVE, RADIO and the robot DJ, the LARGE skin, the screen mirror), on the measurement platform by Leo Kuroshita (Hügelton Instruments) after SLOOP and Felucca, by way of Dinghy by zvenson. GPL-3.0-only, except the drum sounds (Hanz Volt's own recordings, not offered under GPL-3.0: NOTICE.txt). The 303 EQ follows the FORM EQ10 design. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: NOTICE.txt and ATTRIBUTION.txt."
             NO_GEN VERSION ${_hv_ver} DEFINES APP_VER="${_hv_ver}"
             INCLUDES ${_hv_fw}/src ${_hv_fw}/gen ${_hv_fw}/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_hv_vfs}")
if(TARGET core_hv303_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_hv303.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/hv303_host.c ${_hv_vfs})
endif()
dinghy_core(hv303 core_hv303.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, NOTICE.txt and ATTRIBUTION.txt (the drum sounds' terms) and
# the Terminus font's OFL; Emscripten's and musl's are added by fm1_add_rfm1. rfm1_run plays its chord
fm1_add_rfm1(hv303 AUTHORS "Hanz Volt"
             HOSTED_DESPITE_GATE "the drum kit from Hanz Volt's TR-808 and TR-909 recordings without a licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "NOTICE.txt ({name}: the drum sounds' terms)=NOTICE.txt"
                           "ATTRIBUTION.txt ({name})=ATTRIBUTION.txt"
                           "OFL-1.1 (the Terminus font in {name})=fm1/assets/fonts/Terminus-LICENSE.txt")
