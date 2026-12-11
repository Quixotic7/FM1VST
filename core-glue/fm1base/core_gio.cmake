# SPDX-License-Identifier: GPL-3.0-only
# GIO-1 0.3.1-beta (https://github.com/GuinanNo1/fm1-gio, tag v0.3.1-beta = 12c50b4; Guinan's generative electronic
# disco machine, a fork of AMB-1: MPL-2.0, on fm1-base and felucca-bsp, MPL-2.0, its own submodules base = fm1-base
# @ d8ff8f4, base/bsp = felucca-bsp @ 305c372). GitHub has no stable release of GIO-1 (every tag is -alpha or -beta):
# the pin is the Firmware Hub's latest release, v0.3.1-beta. The fm1-base glue (core-glue/fm1base/README.md) over the
# unmodified submodule, from VESPER's glue (core_vesper.c, the same fm1-base) with AMB-1's hooks (core_amb.c). The
# engine (app/dsp/gio.c) is fm1.toml's "o2" unit, compiled apart with -DPLAT_HOST, as build.py's host and browser
# builds compile it.
# The generate step is fm1-base's build.py generate() with the globals its main() sets from the app's directory (APP,
# CONF from app/fm1.toml, GEN = app/build/gen): the fonts and the screen reader's words; one Python expression, run in
# app/ (GEN_ROOT). Not gated.
set(_gio ${CMAKE_SOURCE_DIR}/cores/fm1-gio)
set(_gio_ver 0.3.1-beta)
# build.py --release 0.3.1-beta: APP_VERSION "0.3.1-BETA" (upper case), the identity id_prefix FM-1_58 + 00 03 01
# (the Hub's FM-1_58000301)
set(_gio_app_ver 0.3.1-BETA)
set(_gio_id FM-1_58000301)
set(_gio_gen "(lambda b: (setattr(b, 'APP', b.Path('.').resolve()), setattr(b, 'CONF', b.read_conf(b.APP / 'fm1.toml')), setattr(b, 'GEN', b.APP / 'build' / 'gen'), b.generate()))(__import__('sys').path.insert(0, '../base/tools') or __import__('build'))")
fm1_add_core(gio ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_gio} UNIT core_gio.c DESC core_gio_desc.c
             EXTRA_SOURCES ../../cores/fm1-gio/app/dsp/gio.c
             FAMILY fm1base LICENSE MPL-2.0
             CREDITS "GIO-1 by Guinan (MPL-2.0), a fork of AMB-1 by Charles Vestal (MPL-2.0). Built on fm1-base by Charles Vestal and felucca-bsp, from Felucca by Leo Kuroshita (Hügelton Instruments), MPL-2.0. Font: Barlow Semi Condensed (The Barlow Project Authors), SIL OFL 1.1."
             GEN felucca_font.h ann_words.h GEN_ROOT app GEN_PYTHON "${_gio_gen}" PYTHON_NEEDS raqm
             SUBMODULES_RECURSIVE
             VERSION ${_gio_ver}
             FLAGS -ffp-contract=off
             DEFINES APP_VERSION="${_gio_app_ver}" FELUCCA_ID="${_gio_id}"
             INCLUDES ${_gio}/app ${_gio}/app/dsp ${_gio}/base/include ${_gio}/base/device ${_gio}/base/lib)
# the o2 unit's own flags (native and, read by fm1_add_rfm1, the .rfm1's): build.py o2_objects, PLAT_HOST as its host
# and browser builds (fm1.toml has no o2_cflags / o2_include)
if(TARGET core_gio_obj)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/../../cores/fm1-gio/app/dsp/gio.c PROPERTIES
        COMPILE_OPTIONS "-std=gnu99;-w;-ffp-contract=off;-DPLAT_HOST;-I${_gio}/app;-I${_gio}/app/dsp;-I${_gio}/base/include")
endif()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: GIO-1's LICENSE (MPL-2.0) and
# LICENSING.md, fm1-base's and felucca-bsp's MPL-2.0 with their notes, the Barlow OFL (gen_font.py's font set barlow: Terminus, which LICENSING.md lists, is not compiled in)
fm1_add_rfm1(gio AUTHORS "Guinan"
             LICENSE_FILES "MPL-2.0 ({name}, LICENSE)=LICENSE"
                           "GIO-1 licensing ({name}, LICENSING.md)=LICENSING.md"
                           "MPL-2.0 (fm1-base, base/LICENSE)=base/LICENSE"
                           "fm1-base licensing (base/LICENSING.md)=base/LICENSING.md"
                           "MPL-2.0 (felucca-bsp, base/bsp/LICENSE)=base/bsp/LICENSE"
                           "felucca-bsp licensing (base/bsp/LICENSING.md)=base/bsp/LICENSING.md"
                           "felucca-bsp notice (base/bsp/NOTICE)=base/bsp/NOTICE"
                           "SIL OFL 1.1 (Barlow)=base/assets/fonts/Barlow-OFL.txt")
