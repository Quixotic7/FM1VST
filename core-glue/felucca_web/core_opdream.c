/* SPDX-License-Identifier: GPL-3.0-only */
/* The OP dream core (https://github.com/bertrandhustle2/skiff, the pinned, unmodified submodule cores/opdream):
 * James's OP-1-style workflow (real-time recording on six tracks, a two-wave sound designer), a fork of Skiff 2.6
 * (illuminus5), itself a Felucca fork, whose browser unit, web/emu/felucca_web.c, is driven by the family's glue
 * (fw_core.h), after core_atlatl.c. The FM-1 build (no BOARD_SMK37, no SLICE, no FELUCCA_CAST: the browser
 * emulator's own build, web/emu/build.sh's first emcc). As Skiff's:
 *   - the patterns' bank (bank.c: bank_boot), the unit's CLOCK MIDI IN TUNE;
 *   - no idle LED animation, so ANIM_IDLE stays 0;
 *   - MENU > CPU CLOCK 320 MHZ is refused (no PLL), the second core built off, as in the browser.
 * Version and identity as the release workflow builds them (release.yml: ./build.sh --release 1.2.3 for the tag
 * v1.2.3; tools/build.py: identity OPD_PREFIX "FM-1_673" + 1 02 03 = FM-1_67310203, OPD_VERSION "1.2.3"). */
#define FM1CORE_FW_P opd
#define FM1CORE_FW_WEB_C "../../cores/opdream/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 0
#define FM1CORE_FW_EDITOR_C "../../cores/opdream/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/opdream/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_67310203"                                        /* (build.py --release 1.2.3) */
#include "fw_core.h"
