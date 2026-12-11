# SPDX-License-Identifier: GPL-3.0-only
# Chimes 1.4.12 by Trust This Mechanism (https://github.com/adamcharleswilsonmusic-code/chimes, 0477e80 = tag
# v1.4.12-rc.1): six tuned wind chimes, the wind striking them, on the plat layout (FoMni / X0X's plat.h over
# Felucca's HAL). The pin: GitHub has no stable release with the source (the tag v1.4.12, 8719005, holds only
# QUICKSTART.md; the release "Chimes 1.4.12" is the prerelease v1.4.12-rc.1, whose package chimes-1.4.12.fwsc the
# Firmware Hub lists as its latest), so the Hub's release commit. Its version: tools/build.py's VERSION "1.4.12",
# identity FM-1_8810412. The plat glue (core-glue/plat/README.md) over the unmodified submodule, as
# core_fartmachine.cmake; see core_chimes.c.
# The instrument: dsp/cherry_audio.c, dsp/cherry_fx.c, app/cherry_scene.c its own units (build.py O2_UNITS), the
# sample bank (firmware/assets/pearled-aluminum.ima, .incbin in dsp/pearled_bank.S) a C array written at configure
# time by chimes_bank.py into the build tree. The generate step: build.py generate() copies the released glyphs
# (assets/fonts/felucca_font.h, Barlow Semi Condensed) into build/gen. -ffp-contract=off: build.py's FPU flags.
# Compiled in: the twelve Pearled Aluminum strikes (IMA ADPCM, 439,296 B), which THIRD_PARTY_NOTICES.md says are
# original strikes the author rendered from their own patch in Ableton Live's Collision synthesizer (the masters and
# the encoder are in the repository: firmware/assets/pearled-aluminum.md); the Barlow font (OFL-1.1). No other
# samples, banks or songs.
set(_chm ${CMAKE_SOURCE_DIR}/cores/chimes)
set(_chm_ver 1.4.12)
set(_chm_gen ${CMAKE_BINARY_DIR}/core_chimes)
execute_process(COMMAND ${CR_PYTHON} -I ${CMAKE_CURRENT_LIST_DIR}/chimes_bank.py
                        ${_chm}/firmware/assets/pearled-aluminum.ima ${_chm_gen}/pearled_bank_data.h
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "chimes core: chimes_bank.py failed (${CR_PYTHON})")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/chimes_bank.py
             ${_chm}/firmware/assets/pearled-aluminum.ima)
fm1_add_core(chimes ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_chm} UNIT core_chimes.c
             DESC core_chimes_desc.c EXTRA_SOURCES chimes_audio.c chimes_fx.c chimes_scene.c chimes_bank.c
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "Chimes by Trust This Mechanism: the six synthesized chime voices, the wind, the effects, the tree and its canopy, the animation, and the Pearled Aluminum strikes (original renders of the author's own patch in Ableton Live's Collision). On Felucca's platform by Leo Kuroshita (Hügelton Instruments), as Charles Vestal adapted it for X0X and FoMni, with the TRS MIDI input by ChanceTheMaker. GPL-3.0-only. The display font Barlow Semi Condensed (The Barlow Project Authors), SIL Open Font License 1.1. The full notices: THIRD_PARTY_NOTICES.md."
             GEN felucca_font.h
             VERSION ${_chm_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_chm}/firmware/src ${_chm}/firmware/src/dsp ${_chm}/firmware/src/app ${_chm_gen})
if(TARGET core_chimes_obj)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/chimes_audio.c ${CMAKE_CURRENT_LIST_DIR}/chimes_fx.c
                                ${CMAKE_CURRENT_LIST_DIR}/chimes_scene.c PROPERTIES COMPILE_OPTIONS "-w;-ffp-contract=off")
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/chimes_bank.c APPEND PROPERTY OBJECT_DEPENDS
                 ${_chm_gen}/pearled_bank_data.h)
endif()
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: its GPL, its notices, the Barlow
# font's OFL. No RUN_ARGS: the keys strike the chimes at power-on (and the wind blows: PLAY pauses it).
fm1_add_rfm1(chimes AUTHORS "Trust This Mechanism"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "THIRD_PARTY_NOTICES.md ({name})=THIRD_PARTY_NOTICES.md"
                           "OFL-1.1 (the Barlow font in {name})=assets/fonts/Barlow-OFL.txt")
