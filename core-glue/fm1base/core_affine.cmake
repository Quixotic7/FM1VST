# SPDX-License-Identifier: GPL-3.0-only
# AFFINE 0.3 (https://github.com/InigoHernandez/affine, tag v0.3 = d9f74e9; Sequencist's PS1-era jungle break chopper,
# a fork of LOAF BREAKER by FLEXOR, itself CHOPPAH's fork by Laurens Profittlich: MPL-2.0, on fm1-base and
# felucca-bsp, MPL-2.0, its own submodules base = fm1-base @ 317cb86, base/bsp = felucca-bsp @ 5b0879b): the fm1-base
# glue (core-glue/fm1base/README.md) over the unmodified submodule, from LOAF BREAKER's glue (the same fm1-base) with
# APP_TICK, APP_LOOP and the app's own SysEx (7D 43 48).
# The engine (fm1.toml "o2": app/dsp/*.c, the glob expanded as build.py does: sorted) is its own units, with PLAT_HOST
# as build.py's host and browser builds compile them (no o2_cflags).
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts (font_trim) and the screen reader's words; one Python
# expression, run in app/ (GEN_ROOT). Then the break bank as ./build.sh makes it (its bank()): tools/prep_breaks.py over
# breaks/breaks.txt's lines marked * (ten of Dmitriy "Cyberworm" Vasilyev's Amen loops, rhythm-lab.com, royalty free:
# breaks/huge/info.txt), into build/gen/bank_data.h (app.c's "bank_data.h", git-ignored upstream) instead of app/, so
# the submodule stays clean. AFFINE's pixel font (app/aff_font.h, CC BY-SA 4.0: MONO2K's adaptation of the
# FontStruction "Elektron Pixel Font" by savingaurora, CC BY-SA 3.0) and the record label (app/face_data.h) are
# committed. The release (build.sh --release 0.3): APP_VERSION "0.3", the identity fm1.toml's id_prefix FM-1_2815 +
# 00 03 00.
set(_aff ${CMAKE_SOURCE_DIR}/cores/affine)
set(_aff_ver 0.3)
set(_aff_id "FM-1_2815000300")
set(_aff_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
# fm1.toml o2 (dsp/*.c), its glob expanded in build.py's order
set(_aff_o2 dsp/adpcm.c dsp/brk.c dsp/brk_fx.c dsp/brk_math.c dsp/brk_synth.c dsp/kick.c dsp/ovl.c dsp/perc.c dsp/psx.c)
set(_aff_o2_rel "")
foreach(_f IN LISTS _aff_o2)
    list(APPEND _aff_o2_rel ../../cores/affine/app/${_f})
endforeach()
fm1_add_core(affine ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_aff} UNIT core_affine.c DESC core_affine_desc.c
             GATED "compiles in ten Cyberworm Amen loops sold as royalty-free sample-pack content (breaks/huge/info.txt)"
             EXTRA_SOURCES ${_aff_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "AFFINE by Sequencist (Iñigo Hernandez), MPL-2.0, built on LOAF BREAKER by FLEXOR and CHOPPAH by Laurens Profittlich, on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. The PS1 sound chip's documented numbers (reverb presets, XA-ADPCM, gaussian interpolation) from psx-spx. Breaks: ten Amen loops by Dmitriy Cyberworm Vasilyev (rhythm-lab.com, royalty free). Pixel font: MONO2K's adaptation of Elektron Pixel Font by savingaurora (CC BY-SA 3.0, the adaptation CC BY-SA 4.0). Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h bank_data.h GEN_ROOT app GEN_PYTHON "${_aff_gen}" PYTHON_NEEDS raqm
             EXTRA_GEN "../tools/prep_breaks.py --list ../breaks/breaks.txt --break-slices 16 --transients --header build/gen/bank_data.h -o build/gen/bank.bin"
             SUBMODULES_RECURSIVE
             VERSION ${_aff_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_aff_ver}" FELUCCA_ID="${_aff_id}"
             INCLUDES ${_aff}/app ${_aff}/app/dsp ${_aff}/base/include ${_aff}/base/device ${_aff}/base/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, each file's own directory
if(TARGET core_affine_obj)
    foreach(_f IN LISTS _aff_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/affine/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_aff}/app/dsp;-I${_aff}/app;-I${_aff}/base/include;-I${_aff}/base/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: AFFINE's LICENSE (MPL-2.0),
# Cyberworm's terms for his Amen loops (breaks/huge/info.txt), the pixel font's CC BY-SA licence and its adaptation
# note, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL. RUN_ARGS: a first start asks TUTORIAL
# or PLAY (tutor.c), as on a fresh FM-1, and takes no answer during its start (before ~3.5 s); PLAY at 4 s answers it
# (PLAY), and the chord then plays slices of the break
fm1_add_rfm1(affine AUTHORS "Sequencist (Iñigo Hernandez), FLEXOR (LOAF BREAKER), Laurens Profittlich (CHOPPAH)"
             HOSTED_DESPITE_GATE "commercial sample-pack breaks compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-12"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "Cyberworm's Amen loops, royalty free (breaks/huge/info.txt)=breaks/huge/info.txt"
                           "CC BY-SA (the pixel font, web/fonts/license.txt)=web/fonts/license.txt"
                           "the pixel font's adaptation (web/fonts/ADAPTATION.md)=web/fonts/ADAPTATION.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt"
             RUN_ARGS --settle 6000 --press PLAY@4000)
