# SPDX-License-Identifier: GPL-3.0-only
# PT/FM 1.2 (https://github.com/hitosu/ptfm, tag v1.2 = b83a269; GPL-3.0-only), Vasily Kazantsev's tracker: its own
# glue family (core-glue/ptfm/) over the unmodified submodule, after core-glue/playloop/. Not a Felucca fork (no
# felucca.c, no web/emu/felucca_web.c): a portable app (fw/core: app.h over plat.h), built by the author for the FM-1
# (fw/device, fw/hal) and for the browser (emulator/plat_web.c). The unit (core_ptfm.c) is plat.h on the ABI, after
# plat_web.c and fw/device/main.c; every fw/core/**/*.c is its own unit, as emulator/build.py compiles them, with
# the generated builtin.c, fonts.c and texts.c (fw/tools/gen.py into build/gen: the built-in instruments, the fonts,
# the tables, the texts). The version: fw/VERSION (1.2, fw/tools/build.py --release's PTFM_VERSION).
# Compiled in (the built-in instruments, tools/pack.py --builtin from demo-disk/patches): the eight DX7 cartridges,
# JUNO-106, CHIPTUNE and TB-303, each voice from a free source named in demo-disk/CREDITS.md (the author's own, CC0,
# BSD-2-Clause, CC BY-SA 4.0, GPL-3.0, MIT); no samples, songs or FUSION (the demo disk is uploaded, never built in).
# MSFA (Apache-2.0), Open303 (MIT), IBXM (BSD-3-Clause), the Juno-106 after KR-106 (GPL-3.0), Terminus (OFL-1.1).
set(_pt ${CMAKE_SOURCE_DIR}/cores/ptfm)
set(_pt_ver 1.2)
file(GLOB_RECURSE _pt_app RELATIVE ${CMAKE_CURRENT_LIST_DIR} CONFIGURE_DEPENDS ${_pt}/fw/core/*.c)
list(SORT _pt_app)
set(_pt_gen_rel ../../cores/ptfm/build/gen)
set(_pt_gen_c ${_pt_gen_rel}/builtin.c ${_pt_gen_rel}/fonts.c ${_pt_gen_rel}/texts.c)
file(GLOB_RECURSE _pt_hdrs ${_pt}/fw/core/*.h)
set(_pt_inc ${_pt}/fw/core)
foreach(_h IN LISTS _pt_hdrs)
    get_filename_component(_d ${_h} DIRECTORY)
    list(APPEND _pt_inc ${_d})
endforeach()
list(REMOVE_DUPLICATES _pt_inc)
fm1_add_core(ptfm ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_pt} UNIT core_ptfm.c DESC core_ptfm_desc.c
             EXTRA_SOURCES ${_pt_app} ${_pt_gen_c}
             FAMILY ptfm LICENSE GPL-3.0-only
             CREDITS "PT/FM by Vasily Kazantsev, GPL-3.0-only, on SLOOP / Felucca by Leo Kuroshita (Hügelton Instruments), GPL-3.0-only. The DX7 engine: MSFA (Google Inc., Pascal Gauthier), Apache-2.0. The TB-303: Open303 (Robin Schmidt), MIT. The replay: IBXM (Martin Cameron), BSD-3-Clause. The Juno-106 after KR-106, GPL-3.0. The fonts: Terminus (Dimitar Zhekov), SIL OFL 1.1. The built-in instruments: each voice's source and licence in demo-disk/CREDITS.md (CC0, BSD-2-Clause, CC BY-SA 4.0, GPL-3.0, MIT).\nM-VAVE and FM-1 are trademarks of their owners: PT/FM is not affiliated with them."
             GEN builtin.c fonts.c fonts.h texts.c chip_tables.h dx7_tables.h juno_rel_tables.h sound_tables.h
             GEN_PYTHON "__import__('subprocess').run([__import__('sys').executable, '-I', 'fw/tools/gen.py', 'build/gen'], check=True)"
             VERSION ${_pt_ver}
             DEFINES PTFM_VERSION="${_pt_ver}"
             INCLUDES ${_pt_inc}
             FLAGS -std=gnu11)
foreach(_f IN LISTS _pt_app _pt_gen_c)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/${_f} PROPERTIES COMPILE_OPTIONS "-w")
endforeach()

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: the GPL, the ported engines' (MSFA's
# Apache-2.0, Open303's MIT, IBXM's BSD-3-Clause), Terminus' OFL (the fonts rasterised into fonts.c), and the built-in
# instruments' credits and licences (demo-disk/CREDITS.md: each voice's source, the BSD-2-Clause and MIT notices in
# full, the CC BY-SA 4.0 attribution). RUN_ARGS: none (the keys play the current instrument, F0:00, from power-on).
fm1_add_rfm1(ptfm AUTHORS "Vasily Kazantsev (hitosu)"
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE"
                           "Apache-2.0 (MSFA in {name})=fw/core/eng/dx7/LICENSE-msfa.txt"
                           "MIT (Open303 in {name})=fw/core/eng/tb303/LICENSE-open303.txt"
                           "BSD-3-Clause (IBXM in {name})=fw/core/play/ibxm/LICENSE-ibxm.txt"
                           "OFL-1.1 (Terminus in {name})=assets/fonts/Terminus-LICENSE.txt"
                           "CREDITS.md ({name}: the built-in instruments' sources and licences)=demo-disk/CREDITS.md")
