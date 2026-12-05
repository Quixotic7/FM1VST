# SPDX-License-Identifier: GPL-3.0-only
# glitch (https://github.com/saulofilho/glitch, tag v2.0.2; GPL-3.0-only): scaffolded by RFM1Manager from grimm's glue (core-glue/dinghy); review it
# GR!MM 2.0.2 (https://github.com/saulofilho/glitch, tag v2.0.2): the Dinghy family glue (core-glue/dinghy/) over the
# unmodified submodule cores/glitch, on its browser shim web/fm1_web.c (GRIMM_WEB). grimm_hook/ (-iquote: searched
# before the -I paths) gives MIDI out and the keys' glow back to the glue (core_glitch.c). The headers in firmware/gen
# are committed (NO_GEN); the version is tools/build.py's APP_VER (--release 2.0.2). The .pool section attribute Mach-O
# rejects becomes an alignment (FLAGS). Public (the owner's call, 2026-10-22).
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
fm1_add_core(glitch ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/glitch
             UNIT core_glitch.c DESC core_glitch_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "GL!TCH by Saulo Filho, based on GR!MM by GRiMMBIENT, on Dinghy by zvenson (Felucca by Leo Kuroshita, Hügelton Instruments, with SLOOP's changes by isod89), GPL-3.0-only. msfa (Google Inc., Pascal Gauthier), Apache-2.0. DaisySP and Rings (Electrosmith, Emilie Gillet), MIT. The factory samples are its own recordings, CC0 1.0. VOICE's choir wavetables (GR!MM 2) are made from VocalSet: A Singing Voice Dataset (Julia Wilkins, Prem Seetharaman, Alison Wahl, Bryan Pardo, Northwestern University, 2018, https://doi.org/10.5281/zenodo.1442513), CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/), changed by GR!MM (measured into harmonics, drawn as single cycles). The screen's fonts: Terminus Font (Dimitar Toshkov Zhekov) and Press Start 2P (the Press Start 2P Project Authors), SIL OFL 1.1. The full notices: the release's licences/cores/glitch/ (LICENSING.md, LICENSES/)."
             NO_GEN VERSION 2.0.2
             INCLUDES ${CMAKE_SOURCE_DIR}/cores/glitch/firmware/gen ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-iquote${CMAKE_CURRENT_LIST_DIR}/grimm_hook")
dinghy_core(glitch core_glitch.c)
# the golden check: the same script on its own host sim (tests/host.c), the screens compared at 3500 ms (one of its
# fixed SHOT times)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md), enabled by RFM1Manager. The licence texts: the
# firmware's own (its LICENSE, LICENSES/, LICENSING.md, the fonts')
# rd1 (docs/RFM1.md "Readouts (rd1)"): grimm_rd.h's live labels and readouts (the knob turned: its name and value)
fm1_add_rfm1(glitch WANTS rd1
             READOUT_TEST --press ENV@4100 --turn K1@4400:4 --turn ALGO@4600:1 --turn PRESETS@4800:1 --seconds 1
                          --expect-readout ctl_3_ATTACK_=_7_ms --expect-readout ctl_1_TRACK_=_T2
                          --expect-readout ctl_-1_SOUND_=_SUB_DRONE
             AUTHORS "Saulo Filho"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Apache-2.0 (msfa in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "CC-BY-4.0 ({name})=LICENSES/CC-BY-4.0.txt"
                           "CC0-1.0 ({name})=LICENSES/CC0-1.0.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Emscripten in {name})=LICENSES/MIT-Emscripten.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "MIT (musl in {name})=LICENSES/MIT-musl.txt"
                           "OFL-1.1 (PressStart2P in {name})=LICENSES/OFL-PressStart2P.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (the PressStart2P in {name})=hub/emu/LICENSES/OFL-PressStart2P.txt"
                           "OFL-1.1 (the Terminus in {name})=hub/emu/Terminus-LICENSE.txt")
