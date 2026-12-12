/* SPDX-License-Identifier: GPL-3.0-only */
/* The Viber core (https://github.com/ant25fr/viber, the pinned, unmodified submodule cores/viber): Anto's six-track
 * groovebox (WAVE wavetable engine, two-page clips, an arrangement), based on Skiff (illuminus5) and Felucca, whose
 * browser unit, web/emu/felucca_web.c, is driven by the family's glue (fw_core.h), after core_atlatl.c. The FM-1
 * build (no BOARD_SMK37, no FELUCCA_CAST: the browser emulator's own build, web/emu/build.sh's first emcc). As
 * Skiff's:
 *   - the patterns' bank (bank.c: bank_boot), the unit's CLOCK MIDI IN TUNE;
 *   - no idle LED animation, so ANIM_IDLE stays 0;
 *   - MENU > CPU CLOCK 320 MHZ is refused (no PLL), the second core built off, as in the browser.
 * Version and identity as a release build makes them (tools/build.py --release 1.2: version "v1.2", identity
 * VIBER_RELEASE_PRODUCT "FM-1_2507010000", the release package's). */
#define FM1CORE_FW_P vb
#define FM1CORE_FW_WEB_C "../../cores/viber/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 0
#define FM1CORE_FW_EDITOR_C "../../cores/viber/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/viber/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_2507010000"                                    /* (build.py --release 1.2) */
#include "fw_core.h"
