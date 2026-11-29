# SPDX-License-Identifier: GPL-3.0-only
# M-Vsynth2 1.6 by Kris (bk40-home) (https://github.com/bk40-home/M-Vsynth2, tag v1.6 = 4049f21): Synth2 (Francois
# Chabloz's open-source recreation of Synth1) on Dinghy. The Dinghy family glue (core-glue/dinghy/) over the unmodified
# submodule cores/M-Vsynth2, in its host mode (DINGHY_HOST), as CULTBOX's core (the model; the same Dinghy tests/host.c):
# platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay
# maps that path to mvsynth2_host.c. The engine is its own unit, firmware/src/vs_dsp.c (through mvsynth2_dsp.c,
# EXTRA_SOURCES), as tools/build.py builds it apart. The headers in firmware/gen are committed (NO_GEN); firmware/hal is on the path for
# store.h's fm1_flash_map.h. The version is the tag's (tools/build.py --release 1.6: APP_VER "1.6", the identity
# FM-1_9681006). The .pool section attribute is the device's linker's: not -Dsection (mvsynth2.c has a function
# section()), aligned(4) around gfx.c (mvsynth2_host.c) and vs_dsp.c (mvsynth2_dsp.c) only. The nested submodule
# third_party/fm1-kit (SUBMODULES_RECURSIVE) is compiled in since 1.6: fk_touch (the keys' velocity and pressure, GLO >
# KEYS) on its own host path, FK_TOUCH 1 as the FM-1's build (dinghy_fk_touch.h: the panel's key_vel / key_lean), its
# floats with no contraction (-ffp-contract=off) as tools/build.py does. The other one (third_party/oxo_synth2: Synth2's
# sources, with its VST3 SDK, ~0.5 GB, for the compare tools on the computer) is not needed, but the flag checks out all.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_mv ${CMAKE_SOURCE_DIR}/cores/M-Vsynth2)
set(_mv_ver 1.6)
set(_mv_vfs ${CMAKE_BINARY_DIR}/dinghy/mvsynth2_vfs.yaml)
file(WRITE ${_mv_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_mv}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/mvsynth2_host.c\" } ] }\n")
fm1_add_core(mvsynth2 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mv}
             UNIT core_mvsynth2.c DESC core_mvsynth2_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "M-Vsynth2 by Kris (bk40-home): Synth2's engine, its oscillators, envelopes, filters, voice handling and patch codec, ported from Synth2 by Francois Chabloz (MIT), the screens, the banks and the transfer. The Synth2 Factory bank by Francois Chabloz, MIT, shipped with his permission. On Dinghy by zvenson (the wiring platform.c, the host mode, the storage, from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89, the SMK-37 layer by M. Geisler (genkigenki) and the second core from Melodee by Kerem Kilic (Ellic Studio). The keys' velocity and pressure: Charles Vestal's touch.c from fm1-base, through fm1-kit's fk_touch by Kris (MPL-2.0). GPL-3.0-only. The fonts: Terminus (SIL OFL 1.1) and DejaVu Sans Condensed Bold (Bitstream Vera licence, DejaVu changes public domain). Synth1 is Daichi Laboratory's: M-Vsynth2 is not affiliated with it."
             SUBMODULES_RECURSIVE
             NO_GEN VERSION ${_mv_ver} DEFINES DINGHY_HOST APP_VER="${_mv_ver}"
             INCLUDES ${_mv}/firmware/hal ${_mv}/firmware/src ${_mv}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             EXTRA_SOURCES mvsynth2_dsp.c
             FLAGS "-ffp-contract=off" "-ivfsoverlay" "${_mv_vfs}")
if(TARGET core_mvsynth2_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_mvsynth2.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/mvsynth2_host.c ${_mv_vfs})
endif()
dinghy_core(mvsynth2 core_mvsynth2.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md (with Synth2's MIT notice, which covers the
# ported engine and the factory bank), the Terminus font's OFL and DejaVu's licence (vs_ui_gen.h's font tables),
# (1.5) the MPL-2.0 of fm1-base's announce.c (the screen reader, vs_speak.c) and (1.6) of fm1-kit's fk_touch (fm1-base's touch.c, sense.c, fastmath.h inside): built
# in; the text: licences/mvsynth2/MPL-2.0.txt, the same file as fk_touch/LICENSES/MPL-2.0.txt. Not the MPL-2.0 of
# uac_out.c (USB audio) and hal/fm1_input_an.h, fm1_adc.h (the analog rows): the device branch only; nor the JieLi SDK's Apache-2.0 (device packages only).
# rd1: the page's and HOME's knobs as drawn, live labels and readouts (core_mvsynth2.c, common/rd_cols.h)
fm1_add_rfm1(mvsynth2 WANTS rd1
             READOUT_TEST --keys none --min-rms 0 --press ENV@4100 --turn K1@4450:1 --turn K3@4650:1 --settle 4900 --seconds 0.15
                          --expect-readout ctl_3_ATTACK_=_1 --expect-readout ctl_5_AMOUNT_=_+1
             AUTHORS "Kris (bk40-home)" "zvenson"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}, with Synth2's MIT notice)=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "Bitstream Vera / DejaVu (DejaVu Sans Condensed Bold in {name})=assets/fonts/dejavu/LICENSE"
                           "MPL-2.0 (fm1-base's announce.c, and fm1-kit's fk_touch with fm1-base's touch.c, in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/mvsynth2/MPL-2.0.txt")
