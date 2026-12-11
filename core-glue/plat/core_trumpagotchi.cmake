# SPDX-License-Identifier: GPL-3.0-only
# Trumpagotchi 1.0.1 by Trust This Mechanism (github.com/adamcharleswilsonmusic-code/Trumpagotchi, tag v1.0.1 =
# 8d1dc5a, the release "Trumpagotchi 1.0.1"): an unofficial parody virtual pet with a pentatonic keyboard and bongos,
# on FoMni's platform through Fart Machine One (the same author's). Fart Machine One's glue (core-glue/plat/README.md)
# over the unmodified submodule: the device unity build (main.c: the UI, the pet, its save in OBJ_PROJ) on the HAL
# half; the voices (dsp/omni.c, with the twelve recorded reactions of dsp/voice_bank.h) its own unit.
# Compiled in: twelve edited voice clips of Donald Trump (samples/voice-16k -> dsp/voice_bank.h; docs/VOICE-SOURCES.md
# names US government recordings marked public domain on Wikimedia Commons, voice_bank.json says "specific source
# links pending"), his cartoon likeness (app/pet_art.h, app/cartoon.h), Chordian's CC0 drum data (dsp/om_drums.h).
# GATED (the parody's voice clips and likeness), and the .rfm1 HOSTED_DESPITE_GATE: hosted on RemoteFM1FW only, the
# owner's call of 2026-12-11. Generate: tools/build.py generate() writes felucca_font.h (gen_font.py: its default set, Terminus, OFL)
set(_trumpagotchi ${CMAKE_SOURCE_DIR}/cores/Trumpagotchi)
set(_trumpagotchi_ver 1.0.1)
fm1_add_core(trumpagotchi ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_trumpagotchi} UNIT core_trumpagotchi.c
             DESC core_trumpagotchi_desc.c EXTRA_SOURCES trumpagotchi_omni.c
             FAMILY plat LICENSE GPL-3.0-only
             GATED "an unofficial Donald Trump parody: his cartoon likeness (app/pet_art.h, app/cartoon.h) and twelve clips of his voice (dsp/voice_bank.h) whose sources are pending (dsp/voice_bank.json)"
             GEN felucca_font.h PYTHON_NEEDS raqm
             VERSION ${_trumpagotchi_ver}
             FLAGS -ffp-contract=off
             CREDITS "Trumpagotchi by Trust This Mechanism (adamcharleswilsonmusic-code), an unofficial parody, on FoMni by Charles Vestal through Fart Machine One, on Felucca's platform layer (Leo Kuroshita, Hugelton Instruments) through X0X. Drum sounds and patterns from Chordian by Jan125 (CC0). Voice clips edited from US government recordings (docs/VOICE-SOURCES.md). Font: Terminus (OFL-1.1)."
             INCLUDES ${_trumpagotchi}/firmware/src/dsp ${_trumpagotchi}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the firmware's own (its LICENSE,
# LICENSING.md, the SDK's Apache-2.0 notice in LICENSES/, the voice sources, the fonts'). The keyboard plays at power-on
fm1_add_rfm1(trumpagotchi
             AUTHORS "Trust This Mechanism"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Voice sources ({name})=docs/VOICE-SOURCES.md"
                           "Apache-2.0 ({name})=LICENSES/AC79-SDK-LICENSE.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt"
             HOSTED_DESPITE_GATE "a Donald Trump parody with his cartoon likeness and voice clips of unconfirmed source: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-11")
