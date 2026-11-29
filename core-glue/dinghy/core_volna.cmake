# SPDX-License-Identifier: GPL-3.0-only
# Volna 1.1 by MaxMaximoff (https://github.com/MaxMaximoff/volna, tag v1.1 = b12e222): a wavetable synth with a step
# arpeggiator, on Dinghy. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule cores/volna, in its
# host mode (DINGHY_HOST). platform.c includes "../../tests/host.c" by a relative path (a program: script, WAV, main),
# so clang's -ivfsoverlay maps that path to volna_host.c. The app is one unit, firmware/src/volna.c, as tools/build.py
# --release 1.1 --board fm1 builds it: APP_VER "1.1", FELUCCA_ID "FM-1_3006" (FM-1 board, BOARD_SMK37 0).
# The headers in firmware/gen are committed (NO_GEN) except wt_local.h. That one holds wavetables its author keeps to
# himself (ROM waves of commercial synths, tools/gen_uwt.py): they are neither in the repository nor in a release,
# whose build writes the stub with no table (tools/build.py sets VOLNA_LOCAL_WT=0). The same stub is written here, in
# the build folder. wt_public.h, Volna's own six tables, is what tools/gen_tables.py --check accepts (formulas only).
# firmware/hal is on the path for store.h's fm1_flash_map.h.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_volna ${CMAKE_SOURCE_DIR}/cores/volna)
set(_volna_ver 1.1)
set(_volna_vfs ${CMAKE_BINARY_DIR}/dinghy/volna_vfs.yaml)
set(_volna_gen ${CMAKE_BINARY_DIR}/dinghy/volna_gen)
file(WRITE ${_volna_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_volna}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/volna_host.c\" } ] }\n")
file(WRITE ${_volna_gen}/wt_local.h "/* SPDX-License-Identifier: GPL-3.0-only */\n/* the stub of tools/gen_uwt.py: no local wavetables, Volna's own only */\n#ifndef WT_LOCAL_H\n#define WT_LOCAL_H\n#include <stdint.h>\n#define WT_LOCAL_N 0\n#endif\n")
fm1_add_core(volna ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_volna}
             UNIT core_volna.c DESC core_volna_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Volna by MaxMaximoff (the fm-firmwares project): the wavetable engine and its six generated tables, the filters, envelopes, modulation matrix, effects and EQ, the arpeggiator, the screen and the factory patches. On Dinghy by zvenson (the wiring platform.c, the host mode, the storage, from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). GPL-3.0-only. The fonts: Terminus Font and Barlow Semi Condensed (The Barlow Project Authors), SIL Open Font License 1.1. The full notices: the release's licences/cores/volna/ (LICENSING.md)."
             NO_GEN VERSION ${_volna_ver} DEFINES DINGHY_HOST APP_VER="${_volna_ver}" FELUCCA_ID="FM-1_3006"
             INCLUDES ${_volna_gen} ${_volna}/firmware/hal ${_volna}/firmware/src ${_volna}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-ivfsoverlay" "${_volna_vfs}")
if(TARGET core_volna_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_volna.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/volna_host.c ${_volna_vfs})
endif()
dinghy_core(volna core_volna.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md and the two fonts' OFL (tools/gen_font.py,
# MPL-2.0, only makes barlow_font.h: not compiled). rfm1_run plays its chord: no RUN_ARGS
fm1_add_rfm1(volna AUTHORS "MaxMaximoff"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt")
