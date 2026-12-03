# SPDX-License-Identifier: GPL-3.0-only
# Melodee (https://github.com/keremimo/melodee, Felucca's fork with Prophet, FM6, CZ-1, SID and the x0x 909):
# core-glue/melodee/ is its emulator over the unmodified sources (cmake/FM1Cores.cmake: fm1_add_core), the melodee
# family (README.md: melodee_hal.h, melodee_glue.h, melodee_desc.h shared with Tessera, core_tessera.cmake).
# x0x_drum_tables.h is not written by build.py generate() (build_app runs tools/gen_909_tables.py): EXTRA_GEN.
# UN-GATED (the owner's call, 2026-10-19): the firmware bundles two sets of third-party sound data whose owners grant
# no licence (LICENSING.md, "Third-party material"): Casio's 64 CZ-1 preset tones and Sequential's 200 Prophet-5/10
# factory programs. They ship compiled into the firmware (melodee_cz1.h, melodee_prophet_factory.h, made at build
# time), as Melodee's own packages carry them; no raw .syx (assets/cz1-factory, assets/prophet5-factory) is
# distributed: tools/package_release.sh checks the release for them. The credits name both sets' owners. The code is
# GPL-3.0-only (with MIT, BSD-3, Apache-2.0 and OFL parts, all compatible).
fm1_add_core(melodee ${CMAKE_CURRENT_LIST_DIR} SOURCE ${CMAKE_SOURCE_DIR}/cores/melodee UNIT core_melodee.c
             DESC core_melodee_desc.c PREFIX ME FAMILY melodee LICENSE GPL-3.0-only
             CREDITS "The CZ-1 engine's factory tones are Casio's CZ-1 preset tones A-1 .. H-8 (Casio Computer Co., Ltd., 1986), and the PROPHET engine's factory presets are Sequential's Prophet-5 / 10 factory programs v1.03 (Sequential, 2025). Both are included as sound data for compatibility, compiled into the firmware. The rights stay with Casio and Sequential (LICENSING.md).\n\nThe CZ engine's phase functions, envelope rate law and amplitude curve: adapted from the MAME uPD933 device model by Devin Acker, BSD-3-Clause:"
             CREDITS_FILES LICENSES/BSD-3-Clause-uPD933.txt
             GEN ui_fonts.h ui_icons.h ui_keycaps.h ui_palettes.h melodee_tables.h melodee_fm6.h melodee_cz1.h
                 melodee_prophet_factory.h x0x_drum_tables.h
             EXTRA_GEN "tools/gen_909_tables.py build/gen/x0x_drum_tables.h"
             VERSION_FILE firmware/src/melodee.c VERSION_REGEX "^#define MELODEE_VERSION \"v?([^\"]*)\"")
# The firmware unit with warnings ON (fm1_add_core gives it -w): the 0.11 glue's two LED planes against 1.4's
# three (ui_input.c writes fm1_led_dim[2][c]) built silently behind -w and overran. -Wall -Wextra, an out-of-bounds
# index an error; silenced by name only what the unmodified firmware itself shows on the host (its unused statics,
# parameters and fields, sign compares of non-negative values, hal/fm1_usb.h's register casts, hostsim.c's memset /
# memcpy over the SDK's fortify macros, one set-but-unused variable and parameter).
set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/core_melodee.c PROPERTIES COMPILE_OPTIONS
    "-Wall;-Wextra;-Werror=array-bounds;-Wno-unused-function;-Wno-unused-parameter;-Wno-missing-field-initializers;-Wno-sign-compare;-Wno-int-to-pointer-cast;-Wno-macro-redefined;-Wno-unused-but-set-variable;-Wno-unused-but-set-parameter")

# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): Melodee 1.5.1 as its release builds it (the tag's
# commit, the release's options: melodee_firmware.h), the hardware's parts left out (USB audio, the USB host, the
# serial console, the update). Its licence texts are the default set: LICENSE (GPL-3.0-only), each file of LICENSES/
# (Apache-2.0 msfa and JieLi, BSD-3 uPD933, MIT DaisySP / Rings / Fukiai / m-bootloader, MPL-2.0, OFL Rubik / Inter
# Tight) and LICENSING.md (with its notes on the CZ-1 and Prophet factory data compiled in; no raw .syx in the file)
# rd1 (docs/RFM1.md "Readouts (rd1)"): the Tier 2 map (core_melodee_params.c) through the shim's bridge: a knob turned
# reads out its target's name and value text, and the knobs' live labels follow knob_target; the firmware's units are
# the same bytes (no RFM1_* line in its tree: FM1_HOST_EXT changes nothing there)
# (the test: HOME on a Prophet, KNOB 1 three detents up: Stage's cutoff 35 %; ALGORITHM: part 2, an FM6, whose HOME
# KNOB 1 is its E3 MLVL)
fm1_add_rfm1(melodee AUTHORS "Kerem Kilic (Ellic Studio)" MEMORY_MIB 16 WANTS rd1   # (source_url: the descriptor's, melodee@6a608ba)
             READOUT_TEST --turn K1@4100:3 --turn ALGO@4300:1 --turn K1@4600:1 --seconds 1
                          --expect-readout ctl_3_HOME_CUTOFF_=_35_% --expect-readout ctl_1_Part_=_Part_2
                          --expect-readout ctl_3_E3_MLVL_=)

# The golden check (golden/me_golden.c): the core's screen against Melodee's own host renderer, tests/ui_render.c,
# built from the submodule as its tests/run_tests.sh builds it (-O1 -w -DMELODEE_USB_AUDIO=1)
if(TARGET melodee_core AND NOT FM1_RFM1_ONLY AND FM1_GOLDEN_CHECKS)   # (FM1_GOLDEN_CHECKS: off on Windows)
    set(_me_src ${CMAKE_SOURCE_DIR}/cores/melodee)
    add_executable(melodee_ui_render ${_me_src}/tests/ui_render.c)
    target_include_directories(melodee_ui_render PRIVATE ${_me_src}/build/gen ${_me_src}/firmware/src ${_me_src}/tests)
    target_compile_options(melodee_ui_render PRIVATE -O1 -w)
    target_compile_definitions(melodee_ui_render PRIVATE MELODEE_USB_AUDIO=1)
    if(MATH_LIB)
        target_link_libraries(melodee_ui_render PRIVATE ${MATH_LIB})
    endif()
    add_dependencies(melodee_ui_render gen_melodee)
    add_executable(melodee_golden ${CMAKE_CURRENT_LIST_DIR}/golden/me_golden.c)
    target_include_directories(melodee_golden PRIVATE ${FM1_CORE_API_DIR} ${FM1_COMMON_DIR})
    target_compile_options(melodee_golden PRIVATE -Wall -Wextra)
    target_link_libraries(melodee_golden PRIVATE ${CMAKE_DL_LIBS})
    add_dependencies(melodee_golden melodee_core melodee_ui_render)
    add_test(NAME melodee_golden COMMAND melodee_golden $<TARGET_FILE:melodee_core> $<TARGET_FILE:melodee_ui_render>
                                         ${CMAKE_BINARY_DIR}/melodee_golden_out)
    set_tests_properties(melodee_golden PROPERTIES TIMEOUT 300)
endif()
