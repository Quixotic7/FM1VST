# SPDX-License-Identifier: GPL-3.0-only
# FM-1 ZX 1.3.0 (https://github.com/okulik/fm1-zx, tag v1.3.0 = 8dbac6d; GPL-3.0-or-later): Orest Kulik's ZX Spectrum
# 48K emulator for the FM-1 (FM-1 ZX contributors). Not a Felucca firmware: its own machine (core/: the ULA, the tape,
# the beeper, on redcode/Z80 and Z80InsnClock), its FM synth for the beeper's music (core/sound), its hardware-free
# firmware (app/: the menus, the picture modes, the key maps, the game pack, the save format) and its device platform
# (platform/fm1: main.c, the LCD, audio, input, save and USB drivers) on a vendored felucca-bsp (2a5af3d, MPL-2.0). It
# has no host build of the firmware (its tests run the release image in fm1-emu), so this core is its DEVICE build:
# core_fm1zx.c compiles platform/fm1's units with felucca-bsp's hardware headers read as fm1zx_hal.h (clang's
# -ivfsoverlay, written below into the build folder), and runs main.c's loop on a coroutine; the rest are the device
# build's own libraries (core/CMakeLists.txt, app/CMakeLists.txt), here EXTRA_SOURCES with their definitions.
# The generate step: the built-in game pack is made by the firmware's own Rust host tool, fmzx-pack (host/: a cargo
# workspace with host/Cargo.lock), `fmzx-pack games games/games.toml -o <pack>` as tools/make-packages runs it for the
# release; the device's package puts that pack after the image. cmake/FM1Cores.cmake's CARGO step builds it with
# --locked (the first build fetches its crates and the fm1-emu git dependency of its tests: cargo resolves the whole
# lock) and runs it; fm1zx_embed.py then makes the pack and the 48K ROM (the device's fmzx_embed -> rom_data.c) C
# headers. No cargo on PATH: configure warns and leaves this core out.
# Identity: FMZX_PRODUCT FM-1_048 (the release's, the Firmware Hub's), USB "FM-1 ZX" by "FM-1 ZX contributors".
# Content (LICENSING.md): our code GPL-3.0-or-later, redcode/Z80 LGPL-3.0-or-later, Z80InsnClock 0BSD, felucca-bsp
# MPL-2.0. Compiled in as data: the Sinclair ZX Spectrum 48K ROM (third_party/zx-rom/48.rom, unmodified, Amstrad plc's
# permission to distribute the unmodified ROM with emulators, LicenseRef-Amstrad-ZX-ROM) and, in the pack, five games
# (Castaway, Escape from Colony 8, Black Star (its loading screen left out by the author), Micro INC by Juan J.
# Martinez: MIT; Magic Tokens by Shiru: public domain), their learned music (games/sound.toml), and FM-1 ZX's own test
# programs (games/test). The FM synth: no samples.
set(_zx ${CMAKE_SOURCE_DIR}/cores/fm1-zx)
set(_zx_ver 1.3.0)
set(_zx_bsp ${_zx}/platform/fm1/bsp)
set(_zx_vfs ${CMAKE_BINARY_DIR}/core_vfs/fm1zx.yaml)
set(_zx_roots "")
foreach(_h chip/fm1_time chip/fm1_sys chip/fm1_irq chip/fm1_cpu1_stop chip/fm1_gpio chip/fm1_timer chip/fm1_usb
           chip/fm1_flash chip/fm1_xip boards/fm1/fm1_input boards/fm1/fm1_adc boards/fm1/fm1_audio
           boards/fm1/fm1_lcd_hw boards/fm1/fm1_led_anim)
    if(_zx_roots)
        string(APPEND _zx_roots ", ")
    endif()
    string(APPEND _zx_roots "{ \"type\": \"file\", \"name\": \"${_zx_bsp}/${_h}.h\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/fm1zx_hal.h\" }")
endforeach()
file(WRITE ${_zx_vfs}.in "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ ${_zx_roots} ] }\n")
configure_file(${_zx_vfs}.in ${_zx_vfs} COPYONLY)
# the device build's libraries (core/CMakeLists.txt: zx_core without tapesig.c, the host's tape signal; zx_core_init;
# the two Z80 libraries; zx_sound without engines_test.c, the host's fixtures; zx_sound_init, zx_sound_fx and the
# firmware's learned.c and engines_builtin.c; app/CMakeLists.txt: fmzx_app, every app/*.c)
set(_zx_lib "")
foreach(_g core/zx/*.c core/sound/*.c app/*.c)
    file(GLOB _f RELATIVE ${CMAKE_CURRENT_LIST_DIR} CONFIGURE_DEPENDS ${_zx}/${_g})
    list(APPEND _zx_lib ${_f})
endforeach()
list(FILTER _zx_lib EXCLUDE REGEX "/(tapesig|engines_test)\\.c$")
list(SORT _zx_lib)
set(_zx_z80 ../../cores/fm1-zx/third_party/Z80/sources/Z80.c
            ../../cores/fm1-zx/third_party/Z80InsnClock/sources/Z80InsnClock.c)
fm1_add_core(fm1zx ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_zx} UNIT core_fm1zx.c DESC core_fm1zx_desc.c
             EXTRA_SOURCES ${_zx_lib} ${_zx_z80}
             FAMILY fm1zx LICENSE GPL-3.0-or-later
             GATED "compiles in the Sinclair ZX Spectrum 48K ROM (third_party/zx-rom/48.rom, copyright Amstrad plc), distributed unmodified under Amstrad's permission for emulators, which is not an open licence"
             CREDITS "FM-1 ZX by Orest Kulik (FM-1 ZX contributors), GPL-3.0-or-later. redcode/Z80 by Manuel Sainz de Baranda y Goñi (LGPL-3.0-or-later). Z80InsnClock by Sofía Ortega Sosa (0BSD). felucca-bsp by Leo Kuroshita (Hügelton Instruments) and contributors (MPL-2.0). The ZX Spectrum 48K ROM is copyright Amstrad plc, distributed unmodified with Amstrad's permission for emulators. Built-in games: Castaway, Escape from Colony 8, Black Star and Micro INC by Juan J. Martínez (MIT), Magic Tokens by Shiru (public domain)."
             GEN games.bin fm1zx_pack_data.h fm1zx_rom_data.h
             CARGO host/Cargo.toml CARGO_PACKAGE fmzx-pack CARGO_BIN fmzx-pack
             CARGO_RUN "games games/games.toml -o build/gen/games.bin"
             EXTRA_GEN "${CMAKE_CURRENT_LIST_DIR}/fm1zx_embed.py build/gen/games.bin build/gen/fm1zx_pack_data.h fm1core_zx_pack"
                       "${CMAKE_CURRENT_LIST_DIR}/fm1zx_embed.py third_party/zx-rom/48.rom build/gen/fm1zx_rom_data.h zx_rom_data 16384"
             VERSION ${_zx_ver}
             INCLUDES ${_zx}/core/z80 ${_zx}/core/zx ${_zx}/core/sound ${_zx}/app ${_zx}/platform/fm1
                      ${_zx}/third_party/Z80/API ${_zx}/third_party/Z80InsnClock/API ${_zx_bsp}/chip ${_zx_bsp}/boards/fm1
             DEFINES Z80_STATIC Z80_WITH_LOCAL_HEADER Z80_WITH_Q Z80_WITH_ZILOG_NMOS_LD_A_IR_BUG Z80_WITH_PRECOMPUTED_DAA
                     Z80_WITH_VOLATILE_CYCLES "Z80_EXTERNAL_HEADER=\"z_types.h\"" Z80_INSN_CLOCK_EXTERNAL_HEADER
                     Z80_INSN_CLOCK_STATIC Z80_INSN_CLOCK_WITH_LOCAL_HEADER Z80_INSN_CLOCK=2
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay${_zx_vfs}")
if(TARGET core_fm1zx_obj)
    # (the overlaid headers are not in the compiler's dependency list under their real names)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_fm1zx.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/fm1zx_hal.h ${_zx_vfs})
    # the libraries: as the device builds them (-Wall -Wextra -Werror there; their warnings are theirs: -w here), and
    # core/sound's engines.c and roles.c -Os as there (the same code either way)
    list(TRANSFORM _zx_lib PREPEND ${CMAKE_CURRENT_LIST_DIR}/)
    list(TRANSFORM _zx_z80 PREPEND ${CMAKE_CURRENT_LIST_DIR}/)
    set_source_files_properties(${_zx_lib} ${_zx_z80} PROPERTIES COMPILE_OPTIONS "-w;-ffp-contract=off")
endif()
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md). The licence texts: every one LICENSING.md lists for
# what the image and the pack carry. Silent at power-on (the game picker): rfm1_run starts Castaway (OCT+ twice, PLAY)
# and measures its intro and title tune on the FM engines (the Sound menu's default), no keys held (RUN_ARGS)
fm1_add_rfm1(fm1zx
             HOSTED_DESPITE_GATE "the ZX Spectrum 48K ROM compiled in: built as the author ships it, hosted on RemoteFM1FW only, the owner's call of 2026-12-07"
             AUTHORS "Orest Kulik (FM-1 ZX contributors)"
             LICENSE_FILES "GPL-3.0-or-later (FM-1 ZX)=LICENSE"
                           "LICENSING.md (FM-1 ZX)=LICENSING.md"
                           "LGPL-3.0 (redcode/Z80)=third_party/Z80/COPYING.LESSER"
                           "GPL-3.0 (redcode/Z80's COPYING)=third_party/Z80/COPYING"
                           "0BSD (Z80InsnClock)=third_party/Z80InsnClock/LICENSE-0BSD"
                           "MPL-2.0 (felucca-bsp)=platform/fm1/bsp/LICENSE"
                           "NOTICE (felucca-bsp)=platform/fm1/bsp/NOTICE"
                           "LICENSING.md (felucca-bsp)=platform/fm1/bsp/LICENSING.md"
                           "The ZX Spectrum 48K ROM (Amstrad's permission)=third_party/zx-rom/README.md"
                           "Castaway (MIT)=third_party/games/castaway/README.release.txt"
                           "Castaway (the game's notes)=third_party/games/castaway/README.md"
                           "Escape from Colony 8 (MIT)=third_party/games/colony8/README.release.txt"
                           "Black Star (MIT)=third_party/games/blackstar/README.release.txt"
                           "Black Star (the game's notes)=third_party/games/blackstar/README.md"
                           "Black Star's UCL decompressor=third_party/games/blackstar/COPYING.ucl"
                           "Micro INC (MIT)=third_party/games/microinc/README.release.txt"
                           "Magic Tokens (public domain)=third_party/games/magictokens/README.release.eng.txt"
             RUN_ARGS --keys none --press OCT+@1000 --press OCT+@1300 --press PLAY@1600 --settle 8000 --seconds 4)
