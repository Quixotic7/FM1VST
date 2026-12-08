# SPDX-License-Identifier: GPL-3.0-only
# Modular One 0.4.3-beta (https://github.com/bunglesociety/modular-one, tag v0.4.3-beta = 799bacc; GPL-3.0-only) by
# Bungle Society (Alexis Arakis): film music on the FM-1, the Modular Town plugin's FM engine and effects on Felucca
# 0.9-beta (hugelton/Felucca e5a908d: its header-only HAL, firmware/hal, no submodules). GitHub has no stable release
# (every tag a beta): the pin is the Firmware Hub's latest (modularone 0.4.3-beta). Not a browser unit (Felucca 0.9 had
# none, nor has Modular One): the device's own unit, firmware/src/felucca.c, unmodified, with every firmware/hal header
# read as core-glue/felucca_web/modularone_hal.h (clang's -ivfsoverlay, written below into the build folder), and the
# main loop (main.c fm1_main) on a coroutine (core_modularone.c). Modelled on core_modular1 (Modular-1: the same HAL
# API). The generated headers are tools/build.py generate's (fonts: Terminus and Silkscreen, the icons: none, no
# icons.png in the tree; the tables; the CC0 samples), its generators with Pillow's BASIC text layout
# (modularone_gen/sitecustomize.py: libraqm fails on Latin-1's U+0085, which gen_font.py renders).
# The release package (modular-one-0.4.3.fwsc, ./build.sh --release 0.4.3, the build flags at felucca.c's defaults):
# FELUCCA_ID "FM-1_891" (build.py RELEASE_ID, fixed since 0.4.1), FELUCCA_VERSION "M1 0.4.3 BETA" (build.py: "M1 " +
# the release, " BETA" added).
set(_mo ${CMAKE_SOURCE_DIR}/cores/modular-one)
set(_mo_ver 0.4.3-beta)
set(_mo_vfs ${CMAKE_BINARY_DIR}/core_vfs/modularone.yaml)
set(_mo_roots "")
foreach(_h fm1_adc fm1_audio fm1_cc fm1_flash fm1_gpio fm1_guard fm1_input fm1_irq fm1_lcd_hw fm1_sys fm1_time
           fm1_timer fm1_uart fm1_usb fm1_xip)
    if(_mo_roots)
        string(APPEND _mo_roots ", ")
    endif()
    string(APPEND _mo_roots "{ \"type\": \"file\", \"name\": \"${_mo}/firmware/hal/${_h}.h\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/modularone_hal.h\" }")
endforeach()
file(WRITE ${_mo_vfs}.in "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ ${_mo_roots} ] }\n")
configure_file(${_mo_vfs}.in ${_mo_vfs} COPYONLY)
fm1_add_core(modularone ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_mo} UNIT core_modularone.c DESC core_modularone_desc.c
             FAMILY felucca_web LICENSE GPL-3.0-only
             CREDITS "Modular One by Bungle Society (Alexis Arakis), GPL-3.0-only: the sounds of the Modular Town plugin (Amorph / Cmajor), its town and tape. Built on Felucca 0.9 by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only (the PHASE engine a port of CrispyZebra's oscillator, GPL-3.0). Fonts: Terminus (Dimitar Zhekov) and Silkscreen (Jason Kottke), SIL OFL 1.1. Samples: Versilian Studios VSCO-2 CE and VCSL (CC0 1.0). The demo: Erik Satie's first Gymnopedie (public domain, after the Mutopia Project's edition). The full notices: LICENSING.md and MODULAR_TOWN.md in the repository."
             GEN felucca_font.h felucca_icons.h felucca_tables.h felucca_samples.h
             GEN_PYTHON "[__import__('os').environ.__setitem__('PYTHONPATH', '${CMAKE_CURRENT_LIST_DIR}/modularone_gen:' + __import__('os').environ.get('PYTHONPATH', '')), __import__('build').generate()]"
             VERSION ${_mo_ver}
             INCLUDES ${_mo}/firmware/hal ${_mo}/firmware/src
             DEFINES FELUCCA_ID="FM-1_891" FELUCCA_VERSION="M1 0.4.3 BETA"
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay${_mo_vfs}" -O2)
if(TARGET core_modularone_obj)
    # (the overlaid headers are not in the compiler's dependency list under their real names)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_modularone.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/modularone_hal.h ${_mo_vfs})
endif()
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL and LICENSING.md (Modular
# One's and Felucca 0.9's own GPL code), the two fonts rasterised into felucca_font.h (Terminus, Silkscreen: OFL), the
# samples' provenance (felucca_samples.h). Not Fukiai (the web editor only) nor the JieLi SDK's Apache-2.0 (device
# packages only). RUN_ARGS: the chord after the 5 s opening (ui_draw.c).
fm1_add_rfm1(modularone
             AUTHORS "Bungle Society (Alexis Arakis)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "LICENSING.md ({name})=LICENSING.md"
                           "OFL-1.1 (Terminus in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "OFL-1.1 (Silkscreen in {name})=assets/fonts/ui/silkscreen-LICENSE.txt"
                           "CC0-1.0 (the samples in {name})=assets/samples-cc0/ATTRIBUTION.txt"
             RUN_ARGS --settle 5500)
