# SPDX-License-Identifier: GPL-3.0-only
# Helios 0.4 by Filipp D. (https://github.com/starmojo/Helios, tag v0.4 = df7efdf): a live synth on Dinghy, one fat
# paraphonic voice with a gold sun on the screen. The Dinghy family glue (core-glue/dinghy/) over the unmodified
# submodule cores/Helios, in its host mode (DINGHY_HOST, as its tests/host.c builds it). platform.c includes
# "../../tests/host.c" by a relative path (a program: script, WAV, main), so clang's -ivfsoverlay maps that path to
# helios_host.c, as core_dinghyfw.cmake does (Helios's platform.c and store.h are Dinghy 0.6.1's, the second core
# added in the device branch; its tests/host.c is Dinghy's with fm1_ticks and the backlight added). The app is one
# unit, firmware/src/helios.c (APP_NAME "HELIOS") with Dinghy's kit_*.h and its own helios_*.h, as tools/build.py
# --release 0.4 builds it: APP_VER "0.4", identity FM-1_9604 (FM-1_96 + major + minor, FM-1 board). Its own browser
# emulator (web/emu/fm1_web.c, DINGHY_WEB) is not used: the host mode is the same app on the same kind of shim.
# The headers in firmware/gen (the font, OberVave's tables, the rotary's tables from setBfree's whirl) are committed
# (NO_GEN). The .pool section attribute is the device's linker's (-Dsection). store.h reads hal/fm1_flash_map.h.
# Compiled in: no samples or patch data (its presets are its own settings of its own voice); the rotary's tables from
# setBfree (GPL-2.0-or-later, by R-Jeb's setBfree-fm1), the screen mirror MIT, the Terminus font SIL OFL 1.1. The logo
# (assets/logo.*) is Helios's own (tools/gen_logo.py) and is not compiled in.
include(${CMAKE_CURRENT_LIST_DIR}/dinghy.cmake)
set(_hel ${CMAKE_SOURCE_DIR}/cores/Helios)
set(_hel_ver 0.4)
set(_hel_vfs ${CMAKE_BINARY_DIR}/dinghy/helios_vfs.yaml)
file(WRITE ${_hel_vfs} "{ \"version\": 0, \"case-sensitive\": \"false\", \"roots\": [ { \"type\": \"file\", \"name\": \"${_hel}/tests/host.c\", \"external-contents\": \"${CMAKE_CURRENT_LIST_DIR}/helios_host.c\" } ] }\n")
fm1_add_core(helios ${CMAKE_CURRENT_LIST_DIR} SOURCE ${_hel}
             UNIT core_helios.c DESC core_helios_desc.c FAMILY dinghy LICENSE GPL-3.0-only
             CREDITS "Helios by Filipp D. (starmojo): the voice, its held notes, the echo, the hall's voicing, the chorus, phaser, tremolo and rotary around their cores, the master, the sun, the presets. On Dinghy by zvenson (the app's frame, the wiring platform.c, the host mode, the kit: clock, MIDI, mirror, backup) over Felucca's platform by Leo Kuroshita (Hügelton Instruments), with SLOOP's changes by isod89 and the SMK-37 layer by M. Geisler (genkigenki). The DSP blocks, the voice's arithmetic, the chorus, the master and the hall's tank from OberVave 3.8 by zvenson. The phaser and the paraphonic notes after Terracotta, the lights and the sun's palette after Meldream (starmojo). The rotary: setBfree's Leslie (Fredrik Kilander, Robin Gareus and others, GPL-2.0-or-later) as setBfree-fm1 by R-Jeb runs it. The second core's HAL by Charles Vestal (X0X), after Melodee by Kerem Kilic. GPL-3.0-only. The screen mirror by Patrick F. Kellogg, MIT. The font Terminus (8x16), SIL Open Font License 1.1. The full notices: the release's LICENSING.md."
             NO_GEN VERSION ${_hel_ver} DEFINES APP_VER="${_hel_ver}"
             INCLUDES ${_hel}/firmware/src ${_hel}/firmware/gen ${_hel}/firmware/hal ${CMAKE_CURRENT_LIST_DIR}
             FLAGS "-Dsection(x)=aligned(4)" "-ivfsoverlay" "${_hel_vfs}")
if(TARGET core_helios_obj)
    # (the overlaid host.c is not in the compiler's dependency list under its real name)
    set_property(SOURCE ${CMAKE_CURRENT_LIST_DIR}/core_helios.c APPEND PROPERTY OBJECT_DEPENDS
                 ${CMAKE_CURRENT_LIST_DIR}/helios_host.c ${_hel_vfs})
endif()
dinghy_core(helios core_helios.c)
# the .rfm1 (cmake/FM1Rfm1.cmake: -DFM1_RFM1=ON; docs/RFM1.md): the main loop on the coroutine, so Asyncify
# (tools/rfm1/rfm1_link.cmake). The licence texts: its GPL, its LICENSING.md, the mirror's MIT and the Terminus font's
# OFL; Emscripten's and musl's are added by fm1_add_rfm1. No RUN_ARGS: the keys play the voice at power-on
fm1_add_rfm1(helios AUTHORS "Filipp D."
             LICENSE_FILES "GPL-3.0-only ({name})=LICENSE" "LICENSING.md ({name})=LICENSING.md"
                           "MIT (the screen mirror in {name})=firmware/src/screen_mirror/LICENSE"
                           "OFL-1.1 (the Terminus font in {name})=assets/fonts/Terminus-LICENSE.txt")
