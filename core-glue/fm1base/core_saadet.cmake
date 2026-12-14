# SPDX-License-Identifier: GPL-3.0-only
# Saadet 1.1.0 (https://github.com/keremimo/saadet, tag v1.1.0 = 68f3436; Kerem Kilic, Ellic Studio: MPL-2.0 file by
# file in its fm1-base build, the FM6 files MPL-2.0 AND Apache-2.0): a two-part synthesizer, the fm1-base glue
# (core-glue/fm1base/README.md) over the unmodified submodule. The repository has no fm1-base of its own
# (tools/build_base.py clones it at REV 3c4a57e, felucca-bsp 41a6e86), so fm1-base is a second submodule,
# cores/saadet-fm1-base, at that pin: a Saadet release that moves REV moves it too. The configure checks it out when it
# is empty. platform/instrument.c (fm1.toml "o2") is its own unit, saadet_instrument.c.
# The generate step is the host build's: tools/generate_assets.py (build/gen: fonts, palettes, tables, the FM6, CZ-1,
# JUNO-106, HYDRA and Prophet banks) and fm1-base's build.py generate() for platform/ (platform/build/gen).
# PPG (SAADET_PPG 1) needs the PPG Wave 2.2's data, which the author keeps out of the source: saadet_ppg.py writes its two
# headers from the builder's own V3 EPROM dump and factory bank in FM1_PPG_ROM_DIR (default $ENV{PPG_ROM_DIR}), never
# committed, as RemoteFM1's DX7 cartridges are. Without the folder the configure fails: no build without PPG by accident.
# Hosted only (the owner, 2026-12-14): the factory banks of Roland, Sequential and Casio and the PPG Wave 2.2's ROM data are
# compiled in, with no licence granted for them (LICENSING.md). RemoteFM1IOS's App Store build has a native Saadet 0.1.1 without those banks.
set(_sd ${CMAKE_SOURCE_DIR}/cores/saadet)
set(_sd_ver 1.1.0)
set(_sdb ${CMAKE_SOURCE_DIR}/cores/saadet-fm1-base)
if(NOT EXISTS ${_sdb}/tools/build.py OR NOT EXISTS ${_sdb}/bsp/chip/ota.c)
    execute_process(COMMAND git -C ${CMAKE_SOURCE_DIR} -c protocol.file.allow=always submodule update --init --recursive
                            cores/saadet-fm1-base RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    if(NOT EXISTS ${_sdb}/tools/build.py OR NOT EXISTS ${_sdb}/bsp/chip/ota.c)
        message(FATAL_ERROR "saadet core: ${_sdb} is empty: git submodule update --init --recursive "
                            "cores/saadet-fm1-base (${_err})")
    endif()
endif()
# build.py --release 1.1.0: the package identity fm1.toml's id_prefix (FM-1_9) + the major, minor and patch as two
# digits each: FM-1_9010100
string(REGEX MATCH "^([0-9]+)\\.([0-9]+)(\\.([0-9]+))?" _m "${_sd_ver}")
set(_sd_id "FM-1_9")
foreach(_g 1 2 4)
    set(_d "${CMAKE_MATCH_${_g}}")
    if(_d STREQUAL "")
        set(_d 0)
    endif()
    if(_d LESS 10)
        string(APPEND _sd_id "0")
    endif()
    string(APPEND _sd_id "${_d}")
endforeach()
set(FM1_PPG_ROM_DIR "$ENV{PPG_ROM_DIR}" CACHE PATH
    "Saadet: the folder of the PPG Wave 2.2 V3 EPROMs w22_341 .. w22_3E1.bin and a factory bank (default: the PPG_ROM_DIR environment variable)")
if(NOT FM1_PPG_ROM_DIR AND NOT "$ENV{PPG_ROM_DIR}" STREQUAL "")
    set(FM1_PPG_ROM_DIR "$ENV{PPG_ROM_DIR}" CACHE PATH "" FORCE)   # (a first configure without it, then with it)
endif()
if(NOT EXISTS "${FM1_PPG_ROM_DIR}/w22_341.bin")
    set(_why "Saadet core: its PPG engine is built from the PPG Wave 2.2's EPROMs, not in FM1_PPG_ROM_DIR (\"${FM1_PPG_ROM_DIR}\"). Set the PPG_ROM_DIR environment variable, or leave the core out (-DFM1_ONLY_CORES=...).")
    if(FM1_ONLY_CORES OR FM1_RFM1)
        message(FATAL_ERROR "${_why}")
    endif()
    message(WARNING "${_why} Left out of this build.")
    return()
endif()
set(_sd_gen "(__import__('generate_assets').generate(), (lambda b: (setattr(b, 'APP', b.Path('platform').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../saadet-fm1-base/tools') or __import__('build')), __import__('runpy').run_path('${CMAKE_CURRENT_LIST_DIR}/saadet_ppg.py')['main']('.', '${FM1_PPG_ROM_DIR}'))")
set(_sd_inc ${_sdb}/device ${_sdb}/include ${_sdb}/lib ${_sd}/platform ${_sd}/platform/build/gen ${_sd}/build/gen
            ${_sd}/firmware/src)
fm1_add_core(saadet ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_sd} UNIT core_saadet.c DESC core_saadet_desc.c
             GATED "compiles in Roland's Juno-106, Sequential's Prophet-5 and Casio's CZ-1 factory banks and the PPG Wave 2.2's ROM data, with no licence granted for them (LICENSING.md)"
             EXTRA_SOURCES saadet_instrument.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "Saadet by Kerem Kilic (Ellic Studio), MPL-2.0 (the FM6 files MPL-2.0 AND Apache-2.0): https://github.com/keremimo/saadet. Keeps Felucca code by Leo Kuroshita (@kurogedelic), Hügelton Instruments, under MPL-2.0 by his permission. HYDRA grew from john's (@johnskiller) WT engine, MPL-2.0. Built on fm1-base by Charles Vestal and felucca-bsp, MPL-2.0. FM6: MSFA (Google Inc., Pascal Gauthier, Jean Pierre Cimalando), Apache-2.0. DaisySP (Electrosmith, Emilie Gillet) and Rings (Emilie Gillet), MIT. CZ-1: MAME's uPD933 model (Devin Acker), BSD-3-Clause. Fonts: Archivo, Barlow, Terminus, SIL OFL 1.1. Factory sound data: Roland's Juno-106 patches, Sequential's Prophet-5/10 programs v1.03 Casio's CZ-1 tones and the PPG Wave 2.2's wavetables, natural sounds and programs (PPG, Wolfgang Palm) remain their owners' property, no licence is granted for them."
             GEN ui_fonts.h ui_palettes.h melodee_tables.h melodee_fm6.h melodee_cz1.h melodee_j106.h melodee_hy.h
                 melodee_prophet_factory.h ppg_rom.h ppg_factory.h
             GEN_OUTPUTS platform/build/gen/felucca_font.h platform/build/gen/ann_words.h
             GEN_PYTHON "${_sd_gen}" PYTHON_NEEDS raqm fontTools
             VERSION ${_sd_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_sd_ver}" FELUCCA_ID="${_sd_id}" SAADET_PPG=1
             INCLUDES ${_sd_inc})
# the host build's include order (fm1_add_core puts build/gen and firmware/src first, whose gfx.c, panel.c and storage.c
# are the instrument's, not fm1-base's device/ files)
if(TARGET core_saadet_obj)
    target_include_directories(core_saadet_obj BEFORE PRIVATE ${_sd_inc})
endif()
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md)
fm1_add_rfm1(saadet AUTHORS "Kerem Kilic (Ellic Studio)"
             HOSTED_DESPITE_GATE "vendor factory banks compiled in: built as the author ships it with another of PPG's factory banks, hosted on RemoteFM1FW only, the owner's call of 2026-12-14"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "{name} licensing (LICENSING.md)=LICENSING.md"
                           "Apache-2.0 (MSFA in {name})=LICENSES/Apache-2.0-msfa.txt"
                           "BSD-3-Clause (uPD933 in {name})=LICENSES/BSD-3-Clause-uPD933.txt"
                           "MIT (DaisySP in {name})=LICENSES/MIT-DaisySP.txt"
                           "MIT (Rings in {name})=LICENSES/MIT-Rings.txt"
                           "SIL OFL 1.1 (Archivo)=LICENSES/OFL-Archivo.txt"
                           "MPL-2.0 (fm1-base, LICENSE)=${_sdb}/LICENSE"
                           "fm1-base licensing (LICENSING.md)=${_sdb}/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, bsp/LICENSE)=${_sdb}/bsp/LICENSE"
                           "felucca-bsp licensing (bsp/LICENSING.md)=${_sdb}/bsp/LICENSING.md"
                           "felucca-bsp notice (bsp/NOTICE)=${_sdb}/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=${_sdb}/assets/fonts/Barlow-OFL.txt"
                           "Terminus licence (fm1-base)=${_sdb}/assets/fonts/Terminus-LICENSE.txt")
