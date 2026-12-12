# SPDX-License-Identifier: GPL-3.0-only
# CHIPTRACK 1.0 (https://github.com/SerejaChip/CHIPTRACK, tag 1.0 = ed79edb, the GitHub release the Firmware Hub lists;
# Serëja's five-track chiptune tracker: GPL-3.0-only with the FM1 SDK linking exception (LICENSE.md), its 808 kit CC0
# (Michael Fischer / Technopolis via TidalCycles), its 909 kit CC BY 4.0 (Janne G:son Berg / altemark, as processed by
# Hiroshi Okamura / 5&UP) and CC0 (its own synthesized metals), its CHIP CLASSIC / SOLID pixel font CC0; on a vendored
# fm1-base @ 35a0348 and felucca-bsp @ 41a6e86 (third_party/fm1-base, ports/fm1-base/upstream.json), MPL-2.0): the
# fm1-base glue (core-glue/fm1base/README.md) over the unmodified submodule, from JAMTRACK's glue (core_jamtrack.c: the
# same fm1-base and felucca-bsp) without backup.c (CHIPTRACK's build has none), with the app's SysEx (APP_SYSEX).
# CHIPTRACK's own device build is tools/chip/build_felucca.py --public, not fm1-base's build.py: fm1-base's unity.c with
# the port (ports/fm1-base: app.h, app.c, adapter.c) on the include path, and each app/chip/*.c its own -O2 unit. Here
# the same files: the port through the glue's unit (core_chiptrack.c), app/chip/*.c as EXTRA_SOURCES with the defines
# of the author's browser build (tools/chip/web/build.py --public: FM1_HOST_TEST, CT_FELUCCA, CT_PUBLIC_ASSETS: its
# portable memory fence instead of the PI32 "csync") and the device's CT_USB_CONTROLLER.
# The generate step is build_felucca.py's: fm1-base's gen_font.py (X0X_FONTSET terminus: the platform's faces, unused
# by CHIPTRACK, which draws its own) and gen_words.py over fm1-base's template words (the screen reader), into
# build/gen (ignored by the repository). One Python expression, run in the submodule. Not gated.
set(_ct ${CMAKE_SOURCE_DIR}/cores/CHIPTRACK)
set(_ct_ver 1.0)
# build_felucca.py --public: FELUCCA_ID "FM-1_21000100", FELUCCA_USB_PRODUCT "CHIPTRACK"; APP_VERSION "1.0" is
# ports/fm1-base/app.h's
set(_ct_id FM-1_21000100)
set(_ct_gen "[__import__('os').makedirs('build/gen', exist_ok=True), __import__('subprocess').check_call([__import__('sys').executable, 'third_party/fm1-base/tools/gen_font.py', 'build/gen/felucca_font.h'], env=dict(__import__('os').environ, X0X_FONTSET='terminus')), __import__('subprocess').check_call([__import__('sys').executable, 'third_party/fm1-base/tools/gen_words.py', 'third_party/fm1-base/template/words.tsv', 'build/gen/words', 'build/gen/ann_words.h'])]")
set(_ct_units bundle codec commands core display format gb_noise library lsdj panel project_ops project_store record
              storage tracker transfer)
set(_ct_src "")
foreach(_u IN LISTS _ct_units)
    list(APPEND _ct_src ../../cores/CHIPTRACK/app/chip/${_u}.c)
endforeach()
fm1_add_core(chiptrack ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_ct} UNIT core_chiptrack.c DESC core_chiptrack_desc.c
             EXTRA_SOURCES ${_ct_src}
             FAMILY fm1base LICENSE GPL-3.0-only
             CREDITS "CHIPTRACK by Serëja, GPL-3.0-only with the FM1 SDK linking exception. 808 kit: recordings by Michael Fischer / Technopolis, via TidalCycles (CC0 1.0). 909 analog hits: Janne G:son Berg / altemark, processed by Hiroshi Okamura / 5&UP (CC BY 4.0), converted for CHIPTRACK. 909 metals, presets and the CHIP CLASSIC / SOLID pixel font: Serëja (CC0 1.0). Built on fm1-base by Charles Vestal and felucca-bsp by Leo Kuroshita (Hügelton Instruments), MPL-2.0."
             GEN felucca_font.h ann_words.h GEN_PYTHON "${_ct_gen}"
             VERSION ${_ct_ver}
             FLAGS -ffp-contract=off
             DEFINES FELUCCA_ID="${_ct_id}" FELUCCA_USB_PRODUCT="CHIPTRACK" FM1_HOST_TEST=1 CT_FELUCCA=1
                     CT_PUBLIC_ASSETS=1 CT_USB_CONTROLLER=1
             INCLUDES ${_ct}/ports/fm1-base ${_ct}/ports/fm1-base/compat ${_ct}/third_party/fm1-base/include
                      ${_ct}/third_party/fm1-base/device ${_ct}/third_party/fm1-base/lib ${_ct}/app/chip)
# (app/chip last: its panel.c and storage.c are not fm1-base's device/panel.c and storage.c, which the unit includes;
# its own units find their headers beside them)
# the app's units' own flags (native and, read by fm1_add_rfm1, the .rfm1's): build_felucca.py's core_inc (compat,
# app/chip, fm1-base's include) and the browser build's defines
if(TARGET core_chiptrack_obj)
    foreach(_f IN LISTS _ct_src)
        set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES
            COMPILE_OPTIONS "-std=gnu11;-w;-ffp-contract=off;-DFM1_HOST_TEST=1;-DCT_FELUCCA=1;-DCT_PUBLIC_ASSETS=1;-DCT_USB_CONTROLLER=1;-I${_ct}/ports/fm1-base/compat;-I${_ct}/app/chip;-I${_ct}/third_party/fm1-base/include")
    endforeach()
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: CHIPTRACK's LICENSE.md (GPL-3.0 with
# the linking exception) and its notices, the kits' (CC0, the 808 collection's own, the 909's CC BY 4.0 with MMLisp's
# README), the font's CC0, fm1-base's and felucca-bsp's MPL-2.0 with their notes, Terminus' OFL (gen_font.py's set)
fm1_add_rfm1(chiptrack
             AUTHORS "Serëja"
             LICENSE_FILES "GPL-3.0-only with the FM1 SDK linking exception ({name}, LICENSE.md)=LICENSE.md"
                           "Source notices ({name}, SOURCE-NOTICES.txt)=SOURCE-NOTICES.txt"
                           "Kits: provenance ({name}, assets/kits/public/README.txt)=assets/kits/public/README.txt"
                           "CC0 1.0 (kits)=assets/kits/public/LICENSE-CC0-1.0.txt"
                           "808 collection licence (Michael Fischer, TidalCycles)=assets/kits/public/808-fischer/LICENSE"
                           "CC BY 4.0 (909 hits)=assets/kits/public/909-jgb/presets/tr909/LICENSE-CC-BY-4.0.txt"
                           "909 hits: MMLisp tr909 README=assets/kits/public/909-jgb/presets/tr909/README.md"
                           "CC0 1.0 (CHIP CLASSIC / SOLID font)=assets/fonts/chip-solid/LICENSE.txt"
                           "MPL-2.0 (fm1-base, third_party/fm1-base/LICENSE)=third_party/fm1-base/LICENSE"
                           "fm1-base licensing (third_party/fm1-base/LICENSING.md)=third_party/fm1-base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, third_party/fm1-base/bsp/LICENSE)=third_party/fm1-base/bsp/LICENSE"
                           "felucca-bsp licensing (third_party/fm1-base/bsp/LICENSING.md)=third_party/fm1-base/bsp/LICENSING.md"
                           "felucca-bsp notice (third_party/fm1-base/bsp/NOTICE)=third_party/fm1-base/bsp/NOTICE"
                           "SIL OFL 1.1 (Terminus)=third_party/fm1-base/assets/fonts/Terminus-LICENSE.txt")
