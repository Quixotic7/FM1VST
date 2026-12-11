# SPDX-License-Identifier: GPL-3.0-only
# 386DX 2.0 by seajaysec (https://github.com/seajaysec/386-DX-FM1-KaraokeBot, tag v2.0 = e0f06f2; the release "386DX
# 2.0 (51dcd6c)"): a singing karaoke robot with a band (Voice, Keys, Bass, Drums) and a robot poet (SLAMJAM), on X0X's
# platform (Felucca by way of X0X), on the plat layout. The plat glue (core-glue/plat/README.md) over the unmodified
# submodule, from X0X's and FM1-GM's glues; the device's unity build (main.c: the UI, the store, the companion page's
# protocol) is core_386dx.c, and each of tools/build.py's O2_UNITS is its own unit (dx386_*.c), DX_HOST as the
# firmware's browser build (no .pool section, the speech jobs run in place). eSpeak NG 1.52.0 (GPL-3.0-or-later): the
# submodule cores/espeak-ng at 4870adf, the revision tools/prepare_espeak.py checks (the firmware's own build clones it
# into vendor/espeak-ng); its units as prepare_espeak.py patches them into build/espeak/src (dx386_es_*.c).
# Generate: tools/build.py generate() through dx386_gen.py (eSpeak from the submodule, its native data compiler built
# with Unix Makefiles instead of Ninja): felucca_font.h (gen_font.py: Barlow, Terminus, OFL), cards.h (the help
# cards), poem_data.h (the poet's words), song_demos.h (Greensleeves, from tools/demo_song.mjs: needs node),
# wavetables.h, and build/espeak (the patched sources, the compiled English data, the Unicode subset)
set(_386dx ${CMAKE_SOURCE_DIR}/cores/386-DX-FM1-KaraokeBot)
set(_386dx_es ${CMAKE_SOURCE_DIR}/cores/espeak-ng)
set(_386dx_ver 2.0)
set(_386dx_es_units common mnemonics error dictionary encoding intonation langopts numbers phoneme phonemelist
    readclause setlengths soundicon ssml synthdata synthesize tr_languages translate translateword voices wavegen speech
    espeak_api klatt)
set(_386dx_es_src "")
set(_386dx_es_glue "")
foreach(_u IN LISTS _386dx_es_units)
    list(APPEND _386dx_es_src build/espeak/src/${_u}.c)
    list(APPEND _386dx_es_glue dx386_es_${_u}.c)
endforeach()
fm1_add_core(386dx ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_386dx} UNIT core_386dx.c DESC core_386dx_desc.c
             EXTRA_SOURCES dx386_engine.c dx386_punch.c dx386_vocal.c dx386_song.c dx386_factory.c dx386_speech.c
                           dx386_speech_runtime.c dx386_singing.c dx386_music.c
                           ${_386dx_es_glue} dx386_es_data.c dx386_es_unicode.c dx386_es_ctype.c
             FAMILY plat LICENSE GPL-3.0-only
             CREDITS "386DX by seajaysec. On Felucca by Leo Kuroshita (Hugelton Instruments) and X0X by Charles Vestal. The synth voices, drum models and reverb from Charles Vestal's FM-1 synthesizer firmware. The voice: eSpeak NG 1.52.0 (GPL-3.0-or-later), its English data and its Klatt synthesizer, patched for singing. Greensleeves: traditional, the lyric underlay after Mjchael and JuLiBu on Wikibooks (CC BY-SA). Fonts: Barlow (The Barlow Project Authors) and Terminus (Dimitar Toshkov Zhekov), SIL OFL 1.1."
             GEN felucca_font.h cards.h poem_data.h song_demos.h wavetables.h
             GEN_PYTHON "__import__('runpy').run_path('${CMAKE_CURRENT_LIST_DIR}/dx386_gen.py')"
             GEN_OUTPUTS ${_386dx_es_src} build/espeak/data.c build/espeak/unicode.c
             VERSION ${_386dx_ver}
             FLAGS -ffp-contract=off
             INCLUDES ${_386dx}/firmware/src/app ${_386dx}/firmware/src/dsp ${_386dx}/build/espeak/src
                      ${_386dx_es}/src/include ${_386dx_es}/src/ucd-tools/src/include)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). No RUN_ARGS: the Voice keys sing from power-on. The
# licence texts: its GPL (eSpeak NG's COPYING is the same text), LICENSING.md, the Unicode data licence (the eSpeak
# character table subset), the fonts' OFL
fm1_add_rfm1(386dx
             AUTHORS "seajaysec"
             LICENSE_FILES "GPL-3.0-only ({name}), GPL-3.0-or-later (eSpeak NG in {name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "Unicode Data Files licence (eSpeak NG's character data in {name})=LICENSES/Unicode-COPYING.UCD.txt"
                           "OFL-1.1 (the Barlow font in {name})=LICENSES/OFL-Barlow.txt"
                           "OFL-1.1 (the Terminus font in {name})=LICENSES/OFL-Terminus.txt")
