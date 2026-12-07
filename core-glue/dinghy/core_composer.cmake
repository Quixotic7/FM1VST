# SPDX-License-Identifier: GPL-3.0-only
# COMPOSER 1.0.0-rc3 (https://github.com/cindulasai/fm1-composer, tag v1.0.0-rc3 = 567ba2f; no stable release: the
# Hub's latest), by cindulasai: a song-writing synth (it composes, plays and evolves songs) on Dinghy's platform
# (zvenson) over Felucca's. The firmware is in app/ (SOURCE): app/firmware/src/composer.c is the unit (it includes
# platform.c first), the engines in app/engines. The Dinghy family glue (core-glue/dinghy/) over the unmodified
# submodule, in its host mode (DINGHY_HOST): platform.c includes "../../tests/host.c" by a relative path (a program:
# script, WAV, main), so clang's -ivfsoverlay maps that path to composer_host.c, as core_conductor.cmake does. The
# headers in firmware/gen and engines/ are committed (NO_GEN); the version and identity are tools/build.py
# --release 1.0.0-rc3's (APP_VER "1.0.0", FM-1_92667 + "10"). The .pool section attribute is the device's linker's.
# Not gated: GPL-3.0-only; Felucca-Engines MIT, msfa Apache-2.0, the samples CC0 (SLOOP's VCSL / VSCO-2 CE sets),
# the fonts Terminus and Inter SIL OFL 1.1, the singing voices' 27 CMUdict words BSD-2-Clause; the SWEET presets are
# values from Skiff, JIANT and SLOOP (GPL-3.0); the composer's knowledge base (firmware/gen/t2m_kb.h) is the author's
# own text2midi_v2's.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_cmp ${CMAKE_SOURCE_DIR}/cores/fm1-composer)
set(_cmp_ver 1.0.0-rc3)
set(_cmp_vfs ${CMAKE_BINARY_DIR}/dinghy/composer_vfs.yaml)
file(WRITE ${_cmp_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_cmp}/app/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/composer_host.c\" } ] }\n")
fm1_add_core(composer ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_cmp}/app
             UNIT core_composer.c DESC core_composer_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "COMPOSER by cindulasai (github.com/cindulasai/fm1-composer): the composer, its player, EVOLVE, the library and the screens, built on Dinghy by zvenson (the wiring platform.c, the host mode, the storage from OberVave), over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89. GPL-3.0-only. The engines: Felucca-Engines (MIT), FM6 with msfa (Google Inc., Pascal Gauthier, Apache-2.0), PHYS with DaisySP and Rings (MIT), SLOOP's SAMPLE and GRAIN, the singing voices from JIANT by Juan Ignacio Antonucci (GPL-3.0-only) with 27 words of the CMU Pronouncing Dictionary (BSD-2-Clause). The SWEET presets' values from Skiff by illuminus5, JIANT and SLOOP. Samples: Versilian Studios VSCO-2 CE and VCSL, CC0. The fonts: Terminus and Inter, SIL Open Font License 1.1. The full notices: LICENSING.md."
             NO_GEN VERSION ${_cmp_ver} DEFINES APP_VER="1.0.0" FELUCCA_ID="FM-1_9266710"
             INCLUDES ${_cmp}/app/firmware/src ${_cmp}/app/firmware/gen ${_cmp}/app/firmware/hal ${_cmp}/app/engines
                      ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_cmp_vfs}")
if(TARGET core_composer_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_composer.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/composer_host.c ${_cmp_vfs})
endif()
dinghy_core(composer core_composer.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify. The
# licence texts: its GPL, its LICENSING.md, the engines' MIT and Apache-2.0, the fonts' OFL, the CMUdict words' and
# the CC0 samples' attribution; Emscripten's and musl's are added by fm1_add_rfm1. RUN_ARGS: a first power-on opens
# on an empty LIBRARY, where the keys play nothing; SAVE (NEW SONG), then PLAY writes a song and plays it
fm1_add_rfm1(composer AUTHORS "cindulasai"
             RUN_ARGS --press SAVE@1500 --press PLAY@2000 --settle 5000
             LICENSE_FILES "GPL-3.0-only ({name})=${_cmp}/LICENSE" "LICENSING.md ({name})=${_cmp}/LICENSING.md"
                           "MIT (Felucca-Engines in {name})=${_cmp}/app/engines/LICENSE"
                           "Apache-2.0 (msfa in {name})=${_cmp}/app/engines/LICENSE-Apache-2.0-msfa.txt"
                           "OFL-1.1 (the Terminus font in {name})=${_cmp}/app/assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (the Inter font in {name})=${_cmp}/app/tools/fonts/OFL.txt"
                           "BSD-2-Clause (CMUdict words in {name})=${_cmp}/app/assets/sing/CMUdict-LICENSE.txt"
                           "CC0-1.0 (the samples in {name})=${_cmp}/app/assets/samples-cc0/ATTRIBUTION.txt")
