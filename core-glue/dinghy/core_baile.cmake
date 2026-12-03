# SPDX-License-Identifier: GPL-3.0-only
# BAILE 0.3 by saulofilho (https://github.com/saulofilho/baile-fm1, tag v0.4 = c902de8): a Brazilian funk tracker, a
# fork of KAWA 0.10 (Omnipotard). The Dinghy family glue (core-glue/dinghy/) over the unmodified submodule
# cores/baile-fm1, in its host mode (DINGHY_HOST). platform.c includes "../../tests/host.c" by a relative path, so
# clang's -ivfsoverlay maps that path to baile_host.c. The app is one unit, source/firmware/src/kawa.c, as
# tools/build.py builds it. The headers in firmware/gen are committed (NO_GEN): kawa_breaks.h, the six breaks, comes
# out of tools/gen_breaks.py byte for byte (synthesised: numpy, no input file). The version and the package identity
# are tools/build.py --release 0.4's: APP_VER "0.4", FM-1_808130 (kawa.c).
# The .pool section attribute (gfx.c) is the device linker's: an alignment here (FLAGS).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_baile ${CMAKE_SOURCE_DIR}/cores/baile-fm1)
set(_baile_ver 0.4)
set(_baile_src ${_baile}/source)
set(_baile_vfs ${CMAKE_BINARY_DIR}/dinghy/baile_vfs.yaml)
file(WRITE ${_baile_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_baile_src}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/baile_host.c\" } ] }\n")
fm1_add_core(baile ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_baile}
             UNIT core_baile.c DESC core_baile_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "BAILE by saulofilho: the eight baile kits, the six breaks, the funk sounds, demos, magic tools, grooves and live effects, the Portuguese interface, the themes and the boot mosaic. A fork of KAWA by Omnipotard (the tracker, its engines and pages), with the live effects of K-GLITCH (Omnipotard), on Dinghy by zvenson (the wiring platform.c, the host mode), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. Every kit and break is synthesised, no recording is used. The FM track: msfa by Google Inc. and Pascal Gauthier (Apache-2.0), in Felucca's integer C port, with eight of Felucca's FM sounds. The screen fonts: Terminus Font, and fonts derived from IBM Plex Mono (IBM Corp.), Atkinson Hyperlegible Mono and Press Start 2P, SIL Open Font License 1.1. The full notices: the release's licences/cores/baile/ (LICENSING.md)."
             NO_GEN VERSION ${_baile_ver} DEFINES APP_VER="${_baile_ver}"
             INCLUDES ${_baile_src}/firmware/src ${_baile_src}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_baile_vfs}")
if(TARGET core_baile_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_baile.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/baile_host.c ${_baile_vfs})
endif()
dinghy_core(baile core_baile.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, msfa's Apache-2.0 and the fonts' OFL.
# RUN_ARGS: a press leaves the boot screen ("APERTE UMA TECLA"), as on the device, before the chord
set(_baile_f source/assets/fonts)
fm1_add_rfm1(baile AUTHORS "saulofilho"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name}: who made what)=LICENSING.md"
                           "Apache-2.0 (msfa, the FM track in {name})=source/LICENSES/Apache-2.0-msfa.txt"
                           "OFL-1.1 (the Terminus font in {name})=${_baile_f}/Terminus-LICENSE.txt"
                           "OFL-1.1 (IBM Plex Mono in {name})=${_baile_f}/IBMPlexMono-LICENSE.txt"
                           "OFL-1.1 (Atkinson Hyperlegible Mono in {name})=${_baile_f}/AtkinsonHyperlegibleMono-LICENSE.txt"
                           "OFL-1.1 (Press Start 2P in {name})=${_baile_f}/PressStart2P-LICENSE.txt"
             RUN_ARGS --press HOME@2000)
