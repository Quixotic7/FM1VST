# SPDX-License-Identifier: GPL-3.0-only
# MC-1 1.2.0 by dspaudio (https://github.com/dspaudio/mc-1, tag v1.2.0 = 10a2240; GPL-3.0-only): an original
# four-part groovebox (three melodic parts on an LA-PCM / acid engine, a 16-lane synthesized drum part, a sequencer
# with songs, an arpeggiator and recorded knob moves). Its engine, sequencer, store and UI are portable C (src/),
# built unchanged by its device app (firmware/app.c, on ORBIT's copy of the SLOOP / Felucca HAL) and its host preview
# (host/bridge.c). Its own glue folder (core-glue/mc1): core_mc1.c is the ABI and firmware/app.c's loop, interrupt and
# store on the NOR image, with src/ included as app.c includes it. The tables (src/tables.h, hybrid_pcm.h,
# recorded_pcm.h, presets.h) are committed: nothing is generated. The RemoteFM1 manager's family guess was plat (its
# scaffold from trax): MC-1 is not on plat.h.
set(_mc1 ${CMAKE_SOURCE_DIR}/cores/mc-1)
set(_mc1_ver 1.2.0)
fm1_add_core(mc1 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mc1} UNIT core_mc1.c DESC core_mc1_desc.c
             FAMILY mc1 LICENSE GPL-3.0-only
             CREDITS "MC-1 by dspaudio, GPL-3.0-only. The FM-1 platform from ORBIT (dspaudio), SLOOP (isod89) and Felucca (Leo Kuroshita, Hugelton Instruments). The LA-PCM bank's recorded attacks: VSCO 2 Community Edition (Sam Gossner, Simon Dalzell, Elan Hickler / Soundemote) and Meta Open Sound (Meta Platforms, Inc.), CC0-1.0. Roland, MC-303 and TB-303 name inspirations only: no Roland sounds, samples or patch data."
             NO_GEN
             VERSION ${_mc1_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_mc1}/src)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). No RUN_ARGS: the keys play the selected part (Acid
# Saw) from power-on. The licence texts: its GPL, NOTICE.md (provenance), the recordings' CC0 texts
fm1_add_rfm1(mc1
             AUTHORS "dspaudio"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "Licensing and provenance ({name})=NOTICE.md"
                           "CC0-1.0 (the VSCO 2 Community Edition recordings in {name})=LICENSES/CC0-VSCO.txt"
                           "CC0-1.0 (the Meta Open Sound recordings in {name})=LICENSES/CC0-Meta.txt")
