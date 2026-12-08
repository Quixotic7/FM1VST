# SPDX-License-Identifier: GPL-3.0-only
# Plissken 0.35 (https://github.com/dustekin/plissken, tag v0.35 = bc82707; OscarDad's (dustekin's) seven-part
# soundtrack sketch instrument: Juno-style chords, piano, Pro One-style synth, guitar, bass, LM-1 drum samples and a
# CS-50 / reduced CS-80-inspired synth, chord modes, phrase recording, a groovebox and built-in sequences: MPL-2.0, on
# fm1-base and felucca-bsp, MPL-2.0, vendored in the repository under base/ (no submodules): fm1-base 9bca715, AMB-1's,
# with the author's own small changes: plat_audio_status (the device's checked audio start; plat_fm1.c's, 0 here) and
# build.py's --emulator-only package, not the release's): the fm1-base glue (core-glue/fm1base/README.md) over the
# unmodified submodule, from AMB-1's (core_amb.c, the same fm1-base) with lib/touch.c (APP_TOUCH) and APP_BOOT. No o2
# unit (fm1.toml o2 = []). The app is the repository's root (app.c, app.h, fm1.toml).
# The generate step is fm1-base's build.py generate() with the globals its main() sets (APP, CONF from fm1.toml, GEN =
# build/gen), as the release workflow (.github/workflows/release.yml: base/tools/build.py . --release <tag without v>,
# no X0X_FONTSET: Barlow) runs it: the fonts, the screen reader's words and the app's own generators (fm1.toml gen:
# tools/pack_*.py, the LM-1, bass, guitar and piano samples, the splash, the portraits and the knob pictures, from
# assets/ and references/); one Python expression, run in the repository's root.
# GATED (the film-star portraits and the film-theme transcriptions, see fm1_add_core); hosted on RemoteFM1FW only,
# the owner's call of 2026-12-07: a gated core builds only with -DFM1_PUBLIC_BUILD=OFF.
set(_pk ${CMAKE_SOURCE_DIR}/cores/plissken)
set(_pk_ver 0.35)
# build.py --release 0.35 (the workflow's, the tag without its v): APP_VERSION the release in capitals; the package
# identity fm1.toml's id_prefix (FM-1_1981) + the major, minor and patch as two digits each: FM-1_1981003500
string(TOUPPER "${_pk_ver}" _pk_app_ver)
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_pk_ver}")
set(_pk_id "FM-1_1981")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _pk_id "0")
    endif()
    string(APPEND _pk_id "${_d}")
endforeach()
set(_pk_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, 'base/tools') or __import__('build'))")
fm1_add_core(plissken ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_pk} UNIT core_plissken.c DESC core_plissken_desc.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "Plissken by OscarDad (dustekin) and contributors, MPL-2.0. LM-1 drum samples by rossf (Freesound pack 4919), Creative Commons Sampling+ 1.0. Kawai piano samples by Simon Dalzell (VCSL), CC0 1.0. Bass and guitar samples by TheEndOfACycle, elzozo, tribaldarkness, SpeedY and johnnypanic (Freesound), CC0 1.0. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GATED "draws photo portraits named for John Carpenter, Lee Van Cleef and Snake Plissken (assets/jc-face.png, vancleef2.png, snake-sma*.png) and plays transcriptions of John Carpenter's Escape from New York, Halloween and The Fog themes (dsp/*_sequence.h)"
             GEN felucca_font.h ann_words.h lm1_samples.h bass_samples.h guitar_samples.h piano_samples.h
                 startup_splash.h jc_face.h warning_portrait.h knob_images.h
             GEN_PYTHON "${_pk_gen}" PYTHON_NEEDS raqm
             VERSION ${_pk_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_pk_app_ver}" FELUCCA_ID="${_pk_id}"
             INCLUDES ${_pk} ${_pk}/base/include ${_pk}/base/device ${_pk}/base/lib)

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: Plissken's MPL-2.0 with its
# credits, the LM-1 pack's Sampling+ notice, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(plissken AUTHORS "OscarDad (dustekin)"
             HOSTED_DESPITE_GATE "the John Carpenter, Lee Van Cleef and Snake Plissken portraits and the Carpenter film-theme transcriptions: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} credits (CREDITS.md)=CREDITS.md"
                           "LM-1 drum samples, Creative Commons Sampling+ 1.0 (references/rossf-lm1-drum-set/_readme_and_license.txt)=references/rossf-lm1-drum-set/_readme_and_license.txt"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "fm1-base credits (base/CREDITS.md)=base/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
