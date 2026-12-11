/* SPDX-License-Identifier: GPL-3.0-only */
/* The Skiff Atlatl core (https://github.com/LIkst4/skiff-atlatl, the pinned, unmodified submodule cores/skiff-atlatl):
 * LIkst4's six-track groovebox, a fork of Skiff 2.7 (illuminus5), itself a Felucca fork, whose browser unit,
 * web/emu/felucca_web.c, is driven by the family's glue (fw_core.h), after core_skiff.c. The FM-1 build (no
 * BOARD_SMK37, no FELUCCA_CAST: the browser emulator's own build, web/emu/build.sh's first emcc). As Skiff's:
 *   - the patterns' bank (bank.c: bank_boot), the unit's CLOCK MIDI IN TUNE;
 *   - no idle LED animation, so ANIM_IDLE stays 0;
 *   - MENU > CPU CLOCK 320 MHZ is refused (no PLL), the second core built off, as in the browser.
 * Version and identity as the release workflow builds them (build.yml: ./build.sh --release 1.2.5 for the tag V1.2.5;
 * tools/build.py: identity BOARD_PREFIX "FM-1_742" + X + Y = FM-1_74212, version "v1.2.5"; felucca.c's own default
 * still says Skiff's v2.7). */
#define FM1CORE_FW_P at
#define FM1CORE_FW_WEB_C "../../cores/skiff-atlatl/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 0
#define FM1CORE_FW_EDITOR_C "../../cores/skiff-atlatl/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/skiff-atlatl/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_74212"                                                /* (build.py --release 1.2.5) */
#include "fw_core.h"
