# SPDX-License-Identifier: GPL-3.0-only
# FMY262 0.8.3 (https://github.com/jpark-spec/fmy262, tag v0.8.3 = 3ffc653; Mr. Tracy Evans' OPL3 (YMF262) tracker in
# the spirit of Adlib Tracker II: GPL-2.0-or-later, the chip emulated by DBOPL (the DOSBox Team, C version from
# Chocolate Doom, GPL-2.0-or-later), the app in firmware/tracker with firmware/engine, firmware/ui and DBOPL from
# firmware/opl3bench/emu). The repository has no fm1-base of its own (tools/fetch-vendor.sh checks fm1-base out into
# vendor/ at the commit the release was built with): the glue pins that one beside it, cores/fmy262-fm1-base =
# fm1-base @ 2bb8e74 (fetch-vendor.sh's FM1_BASE_COMMIT), with its submodule bsp = felucca-bsp @ 2bd9dbe. Both
# unmodified. core_fmy262.c is the fm1-base glue after swtdr_unit.h (the same fm1-base: the second core simulated)
# with the companion services built (fm1.toml companion = true: the four song slots as files over USB, as
# core_fm1again.c). fm1.toml's eight "o2" units are units of their own, built with PLAT_HOST and o2_cflags as
# build.py's host and browser builds build them. The generate step is fm1-base's build.py generate() with the globals
# its main() sets from the app's directory (APP = firmware/tracker, CONF from its fm1.toml, GEN = its build/gen): the
# fonts (fm1-base's Barlow Semi Condensed) and the screen reader's words; one Python expression, run in
# firmware/tracker (GEN_ROOT) with the pinned fm1-base's tools on the path. Not gated.
set(_fy ${CMAKE_SOURCE_DIR}/cores/fmy262)
set(_fy_base ${CMAKE_SOURCE_DIR}/cores/fmy262-fm1-base)
set(_fy_ver 0.8.3)
# (the manager checks out the core's own submodule only: the configure checks out this one, with its bsp, when empty)
if(NOT EXISTS ${_fy_base}/device/plat_fm1.c OR NOT EXISTS ${_fy_base}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/fmy262-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_fy_base}/device/plat_fm1.c OR NOT EXISTS ${_fy_base}/bsp/chip/ota.c)
        message(FATAL_ERROR "fmy262 core: cores/fmy262-fm1-base (fm1-base @ 2bb8e74, with its bsp) is not checked out: "
                            "run git submodule update --init --recursive cores/fmy262-fm1-base (${_err})")
    endif()
endif()
# tools/release.sh 0.8.3 builds the package with build.py WITHOUT --release: the package identity is the development
# one, fm1.toml's id_prefix FM-1_78 + "00" = FM-1_7800 (the Firmware Hub's attested 0.8.3 says the same), and
# APP_VERSION is unity.c's default "DEV"; the app shows its own "V0.8.3" (firmware/ui/ui.c)
set(_fy_id "FM-1_7800")
set(_fy_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../../../fmy262-fm1-base/tools') or __import__('build'))")
# fm1.toml o2 (relative to firmware/tracker), in its order
set(_fy_o2 ../engine/eng.c ../engine/songmem.c ../ui/ui.c ../ui/uisong.c ../ui/songfile.c ../ui/slots.c
           ../opl3bench/emu/db_spec.c ../opl3bench/emu/db_abort.c)
set(_fy_o2_rel "")
foreach(_f IN LISTS _fy_o2)
    list(APPEND _fy_o2_rel ../../cores/fmy262/firmware/tracker/${_f})
endforeach()
fm1_add_core(fmy262 ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_fy} UNIT core_fmy262.c DESC core_fmy262_desc.c
             EXTRA_SOURCES ${_fy_o2_rel}
             FAMILY fm1base LICENSE GPL-2.0-or-later
             CREDITS "FMY262 by Mr. Tracy Evans (fm1-opl3-tracker), GPL-2.0-or-later. The OPL3 emulator is DBOPL, (C) 2002-2010 The DOSBox Team, C version from Chocolate Doom 2.0.0, GPL-2.0-or-later. Follows Adlib Tracker II (subz3ro / Altair) and reads its A2M songs. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT firmware/tracker GEN_PYTHON "${_fy_gen}" PYTHON_NEEDS raqm
             VERSION ${_fy_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="DEV" FELUCCA_ID="${_fy_id}"
             INCLUDES ${_fy}/firmware/tracker ${_fy}/firmware/engine ${_fy}/firmware/ui ${_fy}/firmware/player
                      ${_fy}/firmware/opl3bench/emu ${_fy}/firmware/opl3bench/emu/dbopl
                      ${_fy_base}/include ${_fy_base}/device ${_fy_base}/lib)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds, fm1.toml o2_cflags, each file's own directory
if(TARGET core_fmy262_obj)
    foreach(_f IN LISTS _fy_o2)
        get_filename_component(_d ${_fy}/firmware/tracker/${_f} DIRECTORY)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fmy262/firmware/tracker/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-DDBOPL_PRE;-DDBOPL_SCOPE;-DUI_SWAP;-I${_d}")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: FMY262's GPL-2.0 and its notices
# (NOTICE.md: DBOPL, fm1-base, felucca-bsp, the fonts), fm1-base's MPL-2.0 with its notes and credits, felucca-bsp's
# MPL-2.0 with its notes, the Barlow OFL
fm1_add_rfm1(fmy262
             AUTHORS "Mr. Tracy Evans"
             LICENSE_FILES "GPL-2.0-or-later ({name}, LICENSE)=LICENSE"
                           "{name} notices (NOTICE.md)=NOTICE.md"
                           "MPL-2.0 (fm1-base, LICENSE)=${_fy_base}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_fy_base}/LICENSING.md"
                           "fm1-base credits (CREDITS.md)=${_fy_base}/CREDITS.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_fy_base}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_fy_base}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_fy_base}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_fy_base}/assets/fonts/Barlow-OFL.txt")
