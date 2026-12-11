# SPDX-License-Identifier: GPL-3.0-only
# Aurora 1.4 by Andrew D'Amelio (https://github.com/andrewdamelio/aurora-fm1, tag v1.4 = 2d7823a): AURORA, a generative
# ambient machine, one file (firmware/src/aurora.c) on GR!MM's tree. The repository has no platform of its own:
# tools/build_fwsc.sh fetches GR!MM at GRIMM_REF b519acb (GR!MM v2.0.2) and builds aurora.c in its place, so the glue
# pins that commit beside it, unmodified: cores/aurora-fm1-grimm (GRiMMBIENT/grimm @ b519acb, no submodules of its
# own). Built as AURORA's browser build is (build_web.sh: GRIMM_WEB, GR!MM's firmware/src/fm1_web.c as the FM-1), as
# core_grimm.cmake builds GR!MM 3.0; aurorafm1_hook/ (-iquote: searched before the -I paths) gives MIDI out back to the
# glue. APP_VER "1.4" (release.yml: build_fwsc.sh 1.4 -> GR!MM's build.py --release 1.4), identity FM-1_9441126
# (build_fwsc.sh AURORA_ID). The headers in GR!MM's firmware/gen are committed (NO_GEN). The .pool section attribute
# Mach-O rejects becomes an alignment (FLAGS).
# Compiled in: AURORA's own code; GR!MM's platform, canvas, Felucca's DSP and the SPACE reverb (GPL-3.0); the choir's
# single cycles from GR!MM's grimm_choir.h, made from VocalSet (Wilkins, Seetharaman, Wahl, Pardo, Northwestern
# University, 2018), CC BY 4.0; the Terminus font, SIL OFL 1.1. No samples beyond the choir's cycles.
# The id is aurorafm1, not the Firmware Hub's "aurora": that id is the catalog's AURORA by twochannels (core_aurora). The
# Hub entry is found by the repository (hubEntryFor).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_aur ${CMAKE_SOURCE_DIR}/cores/aurora-fm1)
set(_aur_grimm ${CMAKE_SOURCE_DIR}/cores/aurora-fm1-grimm)
set(_aur_ver 1.4)
# (the manager checks out the core's own submodule only: the configure checks out this one when empty)
if(NOT EXISTS ${_aur_grimm}/firmware/src/platform.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init
                            cores/aurora-fm1-grimm RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_aur_grimm}/firmware/src/platform.c)
        message(FATAL_ERROR "aurorafm1 core: cores/aurora-fm1-grimm (GR!MM @ b519acb) is not checked out: run "
                            "git submodule update --init cores/aurora-fm1-grimm (${_err})")
    endif()
endif()
fm1_add_core(aurorafm1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_aur}
             UNIT core_aurorafm1.c DESC core_aurorafm1_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "AURORA by Andrew D'Amelio (the ambient machine, its sky and its scenes), on GR!MM by GRiMMBIENT (its platform, Felucca's DSP and the SPACE reverb, used unchanged), itself on Dinghy by zvenson, Felucca by Leo Kuroshita (Hügelton Instruments), SLOOP by isod89 and X0X by charlesvestal. GPL-3.0-only. The choir's single cycles are made from VocalSet: A Singing Voice Dataset (Julia Wilkins, Prem Seetharaman, Alison Wahl, Bryan Pardo, Northwestern University, 2018, https://doi.org/10.5281/zenodo.1442513), CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/), changed by GR!MM (single cycles measured from the singers' long tones). The screen's font Terminus (Dimitar Toshkov Zhekov), SIL OFL 1.1. The full notices: AURORA's LICENSING.md and GR!MM's LICENSING.md."
             NO_GEN VERSION ${_aur_ver} DEFINES APP_VER="${_aur_ver}"
             INCLUDES ${_aur}/firmware/src ${_aur_grimm}/firmware/src ${_aur_grimm}/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-iquote${CMAKE_CURRENT_LIST_DIR}/aurorafm1_hook")
dinghy_core(aurorafm1 core_aurorafm1.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: AURORA's GPL and LICENSING.md, GR!MM's LICENSING.md (its parts'
# copyright lines), the choir's CC BY 4.0 and the Terminus font's OFL; Emscripten's and musl's are added by
# fm1_add_rfm1. It plays by itself at power-on and the keys play pads: no RUN_ARGS
fm1_add_rfm1(aurorafm1 AUTHORS "Andrew D'Amelio"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "GR!MM's LICENSING.md (the platform, DSP and reverb in {name})=${_aur_grimm}/LICENSING.md"
                           "CC-BY-4.0 (the choir's VocalSet cycles in {name})=${_aur_grimm}/LICENSES/CC-BY-4.0.txt"
                           "OFL-1.1 (the Terminus font in {name})=${_aur_grimm}/assets/fonts/Terminus-LICENSE.txt")
