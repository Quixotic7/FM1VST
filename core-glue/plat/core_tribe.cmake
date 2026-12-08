# SPDX-License-Identifier: GPL-3.0-only
# TRIBE (https://github.com/apiel/fm1-tribe, tag v0.3-beta = 32c51f1; GPL-3.0-only), a ten-track groovebox where any
# engine plays on any track (909, 808, kicks, the 303, FM, noise ..), a fork of X0X with its own app: the plat glue
# (core-glue/plat/README.md) over the unmodified submodule; the engines, the mix and the store their own units, as
# tools/build.py builds them (O2_UNITS: tribe_*.c, -O2, -ffp-contract=off). Generated, by tools/build.py generate():
# the screen font (tools/gen_font.py, Pillow with libraqm) and the 909's cymbal samples and tables
# (tools/gen_drum_samples.py: assets/909). Scaffolded by RFM1Manager from x0x's glue, ported by hand.
# Pin: TRIBE has no stable release (GitHub: v0.2-beta and v0.3-beta, both pre-releases); the Firmware Hub's latest is
# 0.3-beta (its package FM-1_9000300, source "main"): the tag v0.3-beta. main has 3 commits more (2026-10-23).
# NOT GATED HERE, the owner's call: assets/909/{hh,ride,crash}.wav, compiled in (x0x_drum_samples.h), are byte for byte
# X0X's, whose core is GATED for them ("ER-99 via 9W9, said to be GPL-3.0": maybe TR-909 ROM recordings) and hosted.
set(_tribe ${CMAKE_SOURCE_DIR}/cores/fm1-tribe)
set(_tribe_ver 0.3-beta)
fm1_add_core(tribe ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_tribe} UNIT core_tribe.c DESC core_tribe_desc.c
             EXTRA_SOURCES tribe_dsp_drum909.c tribe_dsp_drum808.c tribe_dsp_acid.c tribe_dsp_lead.c tribe_dsp_fm4.c
                           tribe_dsp_noise.c tribe_dsp_tribe_syn.c tribe_dsp_cycle.c tribe_dsp_svf.c tribe_dsp_master.c
                           tribe_dsp_kicks.c tribe_tribe_engine.c tribe_tribe_mfx.c tribe_tribe_scatter.c
                           tribe_tribe_engines.c tribe_tribe_project.c tribe_tribe_store.c
             FAMILY plat LICENSE GPL-3.0-only
             GATED "the 909 hi-hat, ride and crash samples are X0X's (ER-99 via 9W9), of unverified provenance: they may be TR-909 ROM recordings"
             CREDITS "TRIBE by apiel, a fork of X0X by Charles Vestal (Felucca by Leo Kuroshita of Hügelton Instruments).\nThe 909 from 9W9 (athousanddetails) after ER-99 (Matthew Cieplak), its cymbal samples from ER-99 via 9W9 (GPL-3.0). The 808 from 8W8 (athousanddetails). The ACID voice, the kicks and the scatter effects from zicBox (apiel).\nThe Barlow Semi Condensed and Terminus fonts, SIL OFL 1.1."
             GEN felucca_font.h x0x_drum_samples.h x0x_drum_tables.h PYTHON_NEEDS raqm
             VERSION ${_tribe_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_tribe}/firmware/src/dsp ${_tribe}/firmware/src/app)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its LICENSING.md and the
# two fonts' OFL (Barlow, Terminus)
fm1_add_rfm1(tribe AUTHORS "apiel"
             HOSTED_DESPITE_GATE "X0X's 909 cymbal samples compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
