# SPDX-License-Identifier: GPL-3.0-only
# BAP-1 1.0.15 by s1nka (https://github.com/Sinka48/BAP-1, tag v1.0.15 = 1964da7; GPL-3.0-only): a boom bap beat
# machine, a fork of HYP-1 (RedtailWorks), itself a fork of AMB-1, on fm1-base @ 3ae2a65 (AMB-1's) and felucca-bsp.
# The fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule and its own submodules, from AMB-1's
# glue; the engine (app/dsp/amb.c with its drums', instruments' and patterns' tables) its own unit, as fm1-base's
# build.py builds the fm1.toml "o2" unit. The release build (its workflow: ./build.sh --release 1.0.15) sets
# APP_VERSION and the identity fm1.toml id_prefix FM-1_26 + 01 00 15 (core_bap1.c).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): one Python expression, run in app/ (GEN_ROOT).
set(_bap1 ${CMAKE_SOURCE_DIR}/cores/BAP-1)
set(_bap1_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(bap1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_bap1} UNIT core_bap1.c DESC core_bap1_desc.c
             EXTRA_SOURCES bap1_amb.c
             FAMILY fm1base LICENSE GPL-3.0-only
             GEN felucca_font.h ann_words.h GEN_ROOT app GEN_PYTHON "${_bap1_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION 1.0.15
             FLAGS -ffp-contract=off
             CREDITS "BAP-1 by s1nka (s1nka.com), a fork of HYP-1 by RedtailWorks (RustyPawz), itself a fork of AMB-1 by Charles Vestal, built on fm1-base (Charles Vestal and contributors) and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Dattorro's plate reverb from FoMni. Drums: Big Rusty Drums by Karoryfer Samples (CC0). Instruments: Upright piano (Simon Dalzell, Ivy Audio), trumpet, flute, cello section, marimba, trombone and pizzicato from VSCO 2 Community Edition by Versilian Studios (CC0), Black And Green Guitars and Meatbass by Karoryfer Samples (CC0), the Wurlitzer EP200 from E-Pianos by Greg Sullivan (CC BY 3.0). Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             INCLUDES ${_bap1}/app ${_bap1}/app/dsp ${_bap1}/base/include ${_bap1}/base/device ${_bap1}/base/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: BAP-1's GPL and its LICENSING.md,
# the samples' notes (the drums' CC0, the instruments' table with the Wurlitzer's CC BY 3.0 credit), fm1-base's and
# felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. It plays from power-on: no RUN_ARGS
fm1_add_rfm1(bap1 AUTHORS "s1nka"
             LICENSE_FILES "GPL-3.0-only ({name}, LICENSE)=LICENSE"
                           "{name} licensing (LICENSING.md)=LICENSING.md"
                           "CC0 1.0 (the drums' samples, assets/drums/CC0-LICENSE.txt)=assets/drums/CC0-LICENSE.txt"
                           "the drums' samples (assets/drums/README.md)=assets/drums/README.md"
                           "the instruments' samples, CC0 and CC BY 3.0 (assets/insts/README.md)=assets/insts/README.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
