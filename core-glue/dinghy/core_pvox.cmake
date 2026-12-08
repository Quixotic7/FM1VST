# SPDX-License-Identifier: GPL-3.0-only
# P-Vox 1.3p-7869-fm1 by Hanz Volt (https://github.com/HanzVolt/P-Vox, tag v1.3p-7869-fm1 = 0175d18, the FM-1 build of
# v1.3p; the same commit as v1.3p-smk37-900; v1.3q is SMK-37 only): a Polivoks-style synth with the Core2-FxSeq extras
# (arpeggiator, 64-step sequencer, drums, PAD REC, delay, reverb). Not a Felucca web build (the manager's guess): a
# Dinghy-family firmware (Dinghy's platform.c over Felucca's measurement platform, the second core), so the Dinghy
# family glue (core-glue/dinghy/) over the unmodified submodule cores/P-Vox, in its host mode (DINGHY_HOST, as the
# author's own host build: tests/host.c, host/Makefile), after core_hv303 (the same author, the same platform.c).
# platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay
# maps that path to pvox_host.c. The app is one unit, firmware/src/volt.c (platform.c, then the synth, the navigation,
# the extras, the presets and the UI), as tools/build.py builds it: FELUCCA_ID FM-1_7869 (FM1_IDENTITY, every FM-1
# build), the FM-1 board (no BOARD_SMK37). The release's version is in its name only: build.py's --release takes X.Y
# with one digit each, so APP_VER stays platform.c's "0.0" (unused by the app). The generated headers and includes
# (fonts, presets, envelopes, the drum bank, the title) are committed (NO_GEN). SMK_SPEC_HOST_FEED: the spectrum footer
# reads the glue's copy of the playing half (core_pvox.c), as the author's host builds feed it (host/Makefile).
# GATED (the owner's call of 2026-12-07: hosted only): it compiles in the drum-sample bank
# (firmware/src/poli_drum_smp_data.inc, 22 one-shots whose source names are commercial packs: Zenhiser, KSHMR, V_RIOT,
# ULTRA_808), which NOTICE.txt / ATTRIBUTION.txt say is not offered under GPL-3.0 and needs Hans's confirmation of the
# licence terms for redistribution. Not in this build (DINGHY_HOST leaves poli_boot.c out): the HV logo, the P-VOX
# panel photograph and the boot voice (all rights reserved). The window header's P-Vox title is hand-drawn after the
# Formanta Polivoks panel logo (tools/gen_poli_pvox_logo.py). NOTICE.txt and ATTRIBUTION.txt travel with the .rfm1.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_pv ${CMAKE_SOURCE_DIR}/cores/P-Vox)
set(_pv_ver 1.3p-7869-fm1)
set(_pv_fw ${_pv}/firmware)
set(_pv_vfs ${CMAKE_BINARY_DIR}/dinghy/pvox_vfs.yaml)
file(WRITE ${_pv_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_pv}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/pvox_host.c\" } ] }\n")
fm1_add_core(pvox ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_pv}
             UNIT core_pvox.c DESC core_pvox_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             GATED "compiles in a drum-sample bank of one-shots named for commercial sample packs, which the repository does not license (NOTICE.txt)"
             CREDITS "P-Vox by Hans Volt (the Polivoks-style synth, its envelopes, scope and spectrum, SUB, PITCH ENV, the factory and DARK presets, the Core2-FxSeq arpeggiator, sequencer, drums, PAD REC, delay and reverb), on the measurement platform by Leo Kuroshita (Hügelton Instruments) after SLOOP and Felucca, by way of Dinghy by zvenson. GPL-3.0-only, except the drum-sample bank (Hans-supplied one-shots, not offered under GPL-3.0: NOTICE.txt). The title is drawn after the Formanta Polivoks panel logo. Fonts: Terminus (SIL Open Font License 1.1) and Roboto Condensed (Google, Apache-2.0). The full notices: NOTICE.txt and ATTRIBUTION.txt."
             NO_GEN VERSION ${_pv_ver} DEFINES SMK_SPEC_HOST_FEED
             INCLUDES ${_pv_fw}/src ${_pv_fw}/gen ${_pv_fw}/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-ivfsoverlay" "${_pv_vfs}")
if(TARGET core_pvox_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_pvox.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/pvox_host.c ${_pv_vfs})
endif()
dinghy_core(pvox core_pvox.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, NOTICE.txt and ATTRIBUTION.txt (the drum bank's terms), the
# Terminus font's OFL, Roboto Condensed's note and the Apache-2.0 text it names (FM1 Quest's copy, core-glue/sloop);
# Emscripten's and musl's are added by fm1_add_rfm1
fm1_add_rfm1(pvox AUTHORS "Hans Volt"
             HOSTED_DESPITE_GATE "the drum-sample bank named for commercial packs, without a licence: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "NOTICE.txt ({name}: the drum sounds' terms)=NOTICE.txt"
                           "ATTRIBUTION.txt ({name})=ATTRIBUTION.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "Roboto Condensed in {name} (Apache-2.0: the note)=assets/fonts/RobotoCondensed-LICENSE.txt"
                           "Apache-2.0 (Roboto Condensed in {name})=${CMAKE_SOURCE_DIR}/core-glue/sloop/licences/fm1quest/Apache-2.0.txt")
