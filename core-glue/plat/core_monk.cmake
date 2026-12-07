# SPDX-License-Identifier: GPL-3.0-only
# MONK-1 (https://github.com/charlesvestal/fm1-monk, tag v0.10.1 = dfb4daa; GPL-3.0-only), MonkSynth's formant voice
# with twelve singers, on Velo's key sensing (velocity and aftertouch from the FM-1's own keys), from FoMni: the plat
# glue (core-glue/plat/README.md) over the unmodified submodule; the voice (dsp/monk.c) its own unit, as tools/build.py
# builds it (O2_UNITS: monk_monk.c, -O2, -ffp-contract=off). The keys' readings are made from the ABI's velocity and
# lean as the author's browser emulator makes them (core_monk.c). Generated, by tools/build.py generate(): the screen
# font (tools/gen_font.py, Pillow with libraqm), the characters (tools/gen_art.py: assets/characters, the iOS port's
# drawings, as 256-colour deflated bands) and the screen reader's words link (tools/gen_words.py). Scaffolded by
# RFM1Manager from fomni's glue, ported by hand.
set(_monk ${CMAKE_SOURCE_DIR}/cores/fm1-monk)
set(_monk_ver 0.10.1)
fm1_add_core(monk ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_monk} UNIT core_monk.c DESC core_monk_desc.c
             EXTRA_SOURCES monk_monk.c
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "MONK-1 by Charles Vestal: MonkSynth by Jonathan Taylor (MIT), with the twelve characters of MonkSynth for iOS, on Velo's key sensing and FoMni's platform (Felucca by Leo Kuroshita of Hügelton Instruments).\nThe screen reader (announce.c): fm1-base's, MPL-2.0.\nThe Barlow Semi Condensed and Terminus fonts, SIL OFL 1.1.\nMonkSynth is free. If you enjoy it, its author asks for a donation to savetibet.org."
             GEN felucca_font.h art.h ann_words.h PYTHON_NEEDS raqm
             VERSION ${_monk_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_monk}/firmware/src/dsp ${_monk}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). No RUN_ARGS: the keys sing from power-on (Jerry).
# The licence texts: the firmware's (LICENSE, the README's credits name the MPL-2.0 files), MonkSynth's MIT notice
# (from dsp/monk.c's header) and MPL-2.0 (announce.c; the repository has no copy: licences/monk/), the
# fonts'
fm1_add_rfm1(monk AUTHORS "Charles Vestal"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "MIT (MonkSynth's voice in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/monk/MIT-MonkSynth.txt"
                           "MPL-2.0 (announce.c in {name})=${CMAKE_CURRENT_LIST_DIR}/licences/monk/MPL-2.0.txt"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
