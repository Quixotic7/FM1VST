# SPDX-License-Identifier: GPL-3.0-only
# B3 ORGAN 0.7.4 by R-Jeb (https://github.com/R-Jeb/setBfree-fm1, tag v0.7.4 = ec1dc71): a B3 tonewheel organ from
# setBfree's data, on Dinghy. The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule
# cores/setBfree-fm1, in its host mode (DINGHY_HOST, as the author's host build and tests). Its platform.c is its own
# (an earlier Dinghy, plus the second core and the SMK-37 layer, no store.h): under DINGHY_HOST it includes
# "../../tests/host.c" by a relative path and nothing else (a program: script, WAV, main), so clang's -ivfsoverlay maps
# that path to b3organ_host.c (its own host's shape, the flash in the device's records at 0xFC000 / 0xFD000). The app
# is one unit, firmware/src/dinghy.c (APP_NAME "B3 ORGAN", organ_*.h), as tools/build.py --release 0.7.4 builds it
# (release.yml on the tag, the Firmware Hub's shared workflow): APP_VER "0.7.4", identity FM-1_953 (IDENT, every
# version). The headers firmware/gen/felucca_font.h and src/organ_*.h are committed (NO_GEN). The .pool section
# attribute (the reverb's and the Leslie's delay lines) is the device's linker's (-Dsection).
# Compiled in, all GPL: setBfree's model (Fredrik Kilander, Will Panther, Robin Gareus, Ken Restivo and others,
# GPL-2.0-or-later, combined here under GPL-3.0-only, as LICENSING.md says): its 110 programs (pgm/default.pgm), its
# key / drawbar / wheel gain matrix and its Leslie table, as dumps (data/, tools/gen_*.py); the logo drawn by
# tools/gen_logo.py with Poppins lettering (a picture of the font, no font data); the Terminus font SIL OFL 1.1.
# The designburg logo (assets/logo.*, all rights reserved) is Dinghy's and is not compiled in. No samples.
# The id is the Firmware Hub's ("b3organ").
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_b3o ${CMAKE_SOURCE_DIR}/cores/setBfree-fm1)
set(_b3o_ver 0.7.4)
set(_b3o_vfs ${CMAKE_BINARY_DIR}/dinghy/b3organ_vfs.yaml)
file(WRITE ${_b3o_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_b3o}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/b3organ_host.c\" } ] }\n")
fm1_add_core(b3organ ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_b3o}
             UNIT core_b3organ.c DESC core_b3organ_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "B3 ORGAN by R-Jeb (the organ: a fixed-point rewrite for the FM-1, the web editor), derived from setBfree by Fredrik Kilander, Will Panther, Robin Gareus, Ken Restivo and others (the tonewheel model, its programs, the gain matrix, the Leslie table, the reverb), GPL-2.0-or-later, combined under GPL-3.0-only. On Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_b3o_ver} DEFINES APP_VER="${_b3o_ver}"
             INCLUDES ${_b3o}/firmware/src ${_b3o}/firmware/gen ${_b3o}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_b3o_vfs}")
if(TARGET core_b3organ_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_b3organ.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/b3organ_host.c ${_b3o_vfs})
endif()
dinghy_core(b3organ core_b3organ.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md (setBfree's notice) and the Terminus
# font's OFL; Emscripten's and musl's are added by fm1_add_rfm1. The keys play the organ at power-on: no RUN_ARGS
fm1_add_rfm1(b3organ AUTHORS "R-Jeb"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
