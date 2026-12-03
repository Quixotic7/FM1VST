# SPDX-License-Identifier: GPL-3.0-only
# InfeKt-FM1 1.19.8 (https://github.com/j0kerpack/InfeKt-FM1, tag 1.19.8 = 40a46a7; J0KERPACK's virtual analog synth:
# three oscillators a voice, two filters, three LFOs, a matrix, up to 16 voices, two parts, the effects, an arpeggiator,
# a sequencer and a drum machine; GPL-3.0-only with a GPLv3 section 7 permission for JieLi's libraries, nothing of
# which is built here): the fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule.
# The repository is the release's site; the firmware's source is firmware/cleaner/ (engine/, fm1/: the app, its
# fm1.toml). Its fm1-base is NOT a submodule: the author's modified fm1-base (branch led-fade, b4bac9b, on upstream
# 4587fda) with felucca-bsp (f703b09, on upstream 2cd696a) as bsp/ ships as a tarball in the repository,
# downloads/infekt-fm1-1.19.8-fm1-base-src.tar.gz (MPL-2.0, CHANGES-*.diff inside). The configure step unpacks it
# into the build folder (_ifk_base below); nothing of the submodule is written.
# The release build is build_multi_ble.sh --release 1.19.8: fm1-base's build.py through build_variant.py with the
# Bluetooth two-part flags (-DHYB_MULTI -DHYB_BANK_PACK -DHYB_RV_LEND -DHYB_RV_PACK -DHYB_ARP_PACK -DHYB_LFOW_PACK
# -DHYB_RT_SPARE, --ns-group: -DSY_NS_GROUP) on every unit, fm1.toml's o2_cflags on the engine's, FM1B_BLE and
# FM1B_BLE_CENTRAL (ble, ble_central) and FM1B_CPU2 (cpu2). The engine units are make_engine.py's output
# (build/cleaner_ble/engine: the engine with the LFO waves and the arpeggiator's patterns stored packed, the same
# values): the configure step copies make_engine.py and engine/ into the build folder in the same layout and runs it
# there, so the units are the device's, byte for byte, without writing into the submodule.
# The app unit (core_infekt.c) is fm1-base's device unity build with the hardware left out, from VESPER's glue (the
# nearest fm1-base: d8ff8f4 is 4587fda + 20) with the second core simulated as Chimera Vocal's; app.c with PLAT_HOST, as
# the author's own host simulator builds it (tools/perf/host/mk.sh: the lent reverb memory and the RAM-code spare as
# statics, no LCD register writes, no flash-line warming).
# The generate step is fm1-base's build.py generate() (the fonts with fm1.toml's font_full, the screen reader's words)
# with APP a folder in the build tree holding a copy of fm1/words.tsv (its web/words output stays out of the submodule).
# No factory banks (the firmware has none: the store starts empty and the INIT patch plays). Gated by the owner's
# call (hosted only, 2026-12-03).
set(_ifk ${CMAKE_SOURCE_DIR}/cores/InfeKt-FM1)
set(_ifk_ver 1.19.8)
set(_ifk_app ${_ifk}/firmware/cleaner/fm1)
set(_ifk_id FM-1_49011908)   # build.py --release 1.19.8: fm1.toml id_prefix FM-1_49 + 01 19 08 (app.html's)
# the fm1-base tarball, unpacked once per pin into the build folder
set(_ifk_tar ${_ifk}/downloads/infekt-fm1-1.19.8-fm1-base-src.tar.gz)
set(_ifk_work ${CMAKE_BINARY_DIR}/infekt)
set(_ifk_base ${_ifk_work}/infekt-fm1-1.19.8-fm1-base-src)
if(EXISTS ${_ifk_tar})
    file(SHA256 ${_ifk_tar} _ifk_tar_sum)
    if(NOT EXISTS ${_ifk_work}/base.sha256 OR NOT EXISTS ${_ifk_base}/device/unity.c)
        set(_ifk_old "")
    else()
        file(READ ${_ifk_work}/base.sha256 _ifk_old)
    endif()
    if(NOT _ifk_old STREQUAL _ifk_tar_sum)
        file(REMOVE_RECURSE ${_ifk_base})
        file(ARCHIVE_EXTRACT INPUT ${_ifk_tar} DESTINATION ${_ifk_work})
        file(WRITE ${_ifk_work}/base.sha256 "${_ifk_tar_sum}")
    endif()
    # make_engine.py on a copy (its ROOT is its folder's grandparent: <work>/src/cleaner/fm1 -> <work>/src)
    set(_ifk_src ${_ifk_work}/src)
    file(GLOB _ifk_eng_files ${_ifk}/firmware/cleaner/engine/*)
    file(MAKE_DIRECTORY ${_ifk_src}/cleaner/fm1 ${_ifk_src}/cleaner/engine)
    file(COPY ${_ifk_app}/make_engine.py DESTINATION ${_ifk_src}/cleaner/fm1)
    file(COPY ${_ifk_eng_files} DESTINATION ${_ifk_src}/cleaner/engine)
    execute_process(COMMAND ${CR_PYTHON} -I ${_ifk_src}/cleaner/fm1/make_engine.py RESULT_VARIABLE _ifk_rc
                    OUTPUT_QUIET ERROR_VARIABLE _ifk_err)
    if(NOT _ifk_rc EQUAL 0)
        message(FATAL_ERROR "infekt core: make_engine.py failed: ${_ifk_err}")
    endif()
    # the generate step's app folder (words.tsv only)
    file(COPY ${_ifk_app}/words.tsv DESTINATION ${_ifk_work}/app)
endif()
set(_ifk_eng ${_ifk_work}/src/build/cleaner_ble/engine)
file(RELATIVE_PATH _ifk_gen_root ${_ifk} ${_ifk_work}/app)
set(_ifk_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.Path('${_ifk_app}/fm1.toml'))), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '${_ifk_base}/tools') or __import__('build'))")
# the flags every unit gets (build_multi_ble.sh's --cflag list, --ns-group; fm1.toml ble, ble_central, cpu2), PLAT_HOST
# as the host simulator; SY_MX_ATTR (part B's block buffers in the device's .pool section) empty
set(_ifk_defs FM1B_BLE=1 FM1B_BLE_CENTRAL=1 FM1B_CPU2=1 HYB_MULTI HYB_BANK_PACK SY_MX_ATTR= HYB_RV_LEND HYB_RV_PACK
    HYB_ARP_PACK HYB_LFOW_PACK HYB_RT_SPARE SY_NS_GROUP)
# fm1.toml o2, in its order (bench.c from the app, the engine's from make_engine.py's folder)
set(_ifk_o2 ${_ifk_app}/bench.c ${_ifk_eng}/synth.c ${_ifk_eng}/sy_voice.c ${_ifk_eng}/sy_tables.c ${_ifk_eng}/sy_fx.c
    ${_ifk_eng}/sy_waves.c ${_ifk_eng}/sy_dist_tab.c ${_ifk_eng}/sy_arp_tab.c ${_ifk_eng}/sy_hyb_lfow.c
    ${_ifk_eng}/sy_rv.c)
set(_ifk_o2_rel "")
foreach(_f IN LISTS _ifk_o2)
    file(RELATIVE_PATH _r ${CMAKE_CURRENT_LIST_DIR} ${_f})
    list(APPEND _ifk_o2_rel ${_r})
endforeach()
fm1_add_core(infekt ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ifk} UNIT core_infekt.c DESC core_infekt_desc.c
             EXTRA_SOURCES ${_ifk_o2_rel}
             FAMILY fm1base LICENSE GPL-3.0-only
             GATED "the owner's call of 2026-12-03: hosted only"
             CREDITS "InfeKt-FM1 by J0KERPACK (GPL-3.0-only, with a GPLv3 section 7 permission for the JieLi AC79 SDK libraries, none of which is in this build). The sampled hi-hat is the author's own recording. Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0, as the author changed them (downloads/infekt-fm1-1.19.8-fm1-base-src.tar.gz). Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN ann_words.h felucca_font.h GEN_ROOT ${_ifk_gen_root} GEN_PYTHON "${_ifk_gen}" PYTHON_NEEDS raqm
             VERSION ${_ifk_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_ifk_ver}" FELUCCA_ID="${_ifk_id}" FELUCCA_USB_PRODUCT="InfeKt-FM1" ${_ifk_defs}
             INCLUDES ${_ifk_app} ${_ifk_eng} ${_ifk_app}/hat ${_ifk_base}/include ${_ifk_base}/device ${_ifk_base}/lib
                      ${_ifk_base}/bsp/chip)
# the o2 units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py's (the --cflag list, FM1B_BLE,
# FM1B_BLE_CENTRAL, FM1B_CPU2), fm1.toml's o2_cflags, PLAT_HOST as its host and browser builds, each file's own folder
if(TARGET core_infekt_obj)
    set(_ifk_o2_opt "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-Dsection(x)=aligned(4)")
    foreach(_d IN LISTS _ifk_defs)
        list(APPEND _ifk_o2_opt "-D${_d}")
    endforeach()
    list(APPEND _ifk_o2_opt -DSY_I24_ONLY -DSY_NO_SOFTCLIP -DSY_MAX_VOICES=16 -DSY_CORES=2 -DSY_HOT_RAM -DSY_PROF
         -DSY_CTL_RAM -DSY_FX_RAM -DSY_DELAY_FRAMES=32768 -DHYB_POOL -DHYB_ARP_PACK -DSY_FX_PIPE -DSY_WORK_POOL
         -DSY_UNI_CAP -Wno-missing-braces -Wno-macro-redefined
         -I${_ifk_app} -I${_ifk_eng} -I${_ifk_app}/hat -I${_ifk_base}/include -I${_ifk_base}/device -I${_ifk_base}/lib)
    foreach(_f IN LISTS _ifk_o2_rel)
        get_filename_component(_d ${CMAKE_CURRENT_LIST_DIR}/${_f} DIRECTORY)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES COMPILE_OPTIONS "${_ifk_o2_opt};-I${_d}")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL-3.0 and its section 7
# permission, the release's credits and its notes on the platform's source, the MPL-2.0 (fm1-base, felucca-bsp) with
# felucca-bsp's NOTICE, the Barlow OFL (the release's own copies under downloads/LICENSES)
fm1_add_rfm1(infekt AUTHORS "J0KERPACK"
             HOSTED_DESPITE_GATE "the owner's call of 2026-12-03: InfeKt-FM1 is hosted on RemoteFM1FW only"
             LICENSE_FILES "GPL-3.0-only ({name}, LICENSE)=LICENSE"
                           "GPLv3 section 7 permission ({name}, LICENSE-ADDITIONAL-PERMISSION.md)=LICENSE-ADDITIONAL-PERMISSION.md"
                           "{name} credits (downloads/CREDITS.txt)=downloads/CREDITS.txt"
                           "fm1-base and felucca-bsp as built (downloads/SOURCE.txt)=downloads/SOURCE.txt"
                           "MPL-2.0 (fm1-base, felucca-bsp, downloads/LICENSES/MPL-2.0.txt)=downloads/LICENSES/MPL-2.0.txt"
                           "felucca-bsp notice (downloads/LICENSES/felucca-bsp-NOTICE.txt)=downloads/LICENSES/felucca-bsp-NOTICE.txt"
                           "SIL OFL 1.1 (Barlow, downloads/LICENSES/OFL-1.1-Barlow.txt)=downloads/LICENSES/OFL-1.1-Barlow.txt")
