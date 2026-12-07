# SPDX-License-Identifier: GPL-3.0-only
# STARFISH (https://github.com/Grandsummoner/starfish, commit 5a19ebb = the tag `latest` on 2026-12-07; MPL-2.0): an
# 8-voice virtual analog synth with 12 drum kits, sequencers, arpeggiator and FX, on fm1-base and felucca-bsp, MPL-2.0.
# The pin is the commit, not the tag: `latest` is a moving tag that the release workflow (.github/workflows/release.yml)
# re-points at every push to main, and its GitHub release "STARFISH Latest Build" ships starfish.fwsc built from
# 5a19ebb (asset uploaded 2026-12-07 15:18 UTC). The tagged v1.0.0 (313c78d) is the web app only, no firmware.
# The fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule, from CHOIR-1's glue
# (core_davidschoirs.c: the same fm1-base generation) with backup.c as core_loom.c and the tick and keys as core_amb.c.
# Its repository has no fm1-base of its own (.gitmodules names one at base/, but the tree has no gitlink: the workflow
# clones charlesvestal/fm1-base main into base/ at build time), so fm1-base is a second submodule,
# cores/starfish-fm1-base = fm1-base @ 94bfb85 (2026-12-07 07:46 UTC, main when the release asset was built), with its
# own bsp = felucca-bsp @ 7a9d4da. The configure checks it out when it is empty (the manager checks out only the core's).
# The engine (fm1.toml "o2": dsp.c) is its own unit, compiled from the submodule with PLAT_HOST as build.py's host and
# browser builds compile it. The generate step is fm1-base's build.py generate() with the globals its main() sets from
# the app's directory (APP, CONF from app/fm1.toml, GEN = app/build/gen): the fonts (fm1-base's Barlow Semi Condensed,
# fm1.toml font_trim / font_pack) and the screen reader's words (app/words.tsv); one Python expression, run in app/.
# GATED, hosted only (the owner's call of 2026-12-07): app/presets_rom.h compiles in "Banks A-H (256 curated)" presets
# whose names (86 of 288) match the Access Virus factory ROM program names that the same repository's web app carries
# (src/data/virusRomPack.ts, "Auto-extracted Access Virus B & C ROM SysEx banks").
set(_sf ${CMAKE_SOURCE_DIR}/cores/starfish)
set(_sf_ver dev+5a19ebb)
set(_sfb ${CMAKE_SOURCE_DIR}/cores/starfish-fm1-base)
if(NOT EXISTS ${_sfb}/tools/build.py OR NOT EXISTS ${_sfb}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/starfish-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_sfb}/tools/build.py OR NOT EXISTS ${_sfb}/bsp/chip/ota.c)
        message(FATAL_ERROR "starfish core: ${_sfb} is empty: git submodule update --init --recursive "
                            "cores/starfish-fm1-base (${_err})")
    endif()
endif()
# the release's starfish.fwsc is built without --release (no v* tag): APP_VERSION fm1b_config.h's "DEV", the package
# identity fm1.toml's id_prefix (FM-1_52) + "00". The .rfm1's version: build.py build_rfm1's name for such a build,
# "dev+" and the app's commit
set(_sf_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../starfish-fm1-base/tools') or __import__('build'))")
# fm1.toml o2
set(_sf_o2 dsp.c)
set(_sf_o2_rel "")
foreach(_f IN LISTS _sf_o2)
    list(APPEND _sf_o2_rel ../../cores/starfish/app/${_f})
endforeach()
fm1_add_core(starfish ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sf} UNIT core_starfish.c DESC core_starfish_desc.c
             EXTRA_SOURCES ${_sf_o2_rel}
             FAMILY fm1base LICENSE MPL-2.0
             GATED "compiles in 256 presets in Banks A-H that look derived from the Access Virus factory ROM programs (app/presets_rom.h)"
             CREDITS "STARFISH by Grandsummoner (the Starfish Project), MPL-2.0. Built on fm1-base by Charles Vestal and felucca-bsp from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT app GEN_PYTHON "${_sf_gen}" PYTHON_NEEDS raqm
             VERSION ${_sf_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="DEV" FELUCCA_ID="FM-1_5200"
             INCLUDES ${_sf}/app ${_sfb}/include ${_sfb}/device ${_sfb}/lib)
# the o2 unit's own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, the file's own directory
if(TARGET core_starfish_obj)
    foreach(_f IN LISTS _sf_o2)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/starfish/app/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_sf}/app;-I${_sfb}/include;-I${_sfb}/lib")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: STARFISH's MPL-2.0, fm1-base's and
# felucca-bsp's MPL-2.0 with their notes, the Barlow OFL
fm1_add_rfm1(starfish AUTHORS "Grandsummoner"
             HOSTED_DESPITE_GATE "the Banks A-H presets that look derived from the Access Virus ROM: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "MPL-2.0 (fm1-base, LICENSE)=${_sfb}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_sfb}/LICENSING.md"
                           "fm1-base credits (CREDITS.md)=${_sfb}/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_sfb}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_sfb}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_sfb}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_sfb}/assets/fonts/Barlow-OFL.txt")
