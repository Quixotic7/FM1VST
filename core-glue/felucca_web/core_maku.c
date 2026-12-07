/* SPDX-License-Identifier: GPL-3.0-only */
/* The MAKU core (https://github.com/okumurari2/maku, tag maku-v1.0 = 5671198, the pinned, unmodified submodule
 * cores/maku): okumurari's Felucca fork, an "interlude machine" (a random ambient world in key at every power-on, four
 * parts, buttons that act while held, liked worlds breeding the next ones), whose browser unit, web/emu/felucca_web.c
 * (the one its emulator.yml builds for the author's page; its boot and frame are main.c's: maku_setup, maku_world,
 * the transport always on), is driven by the family's glue (fw_core.h). What differs from Felucca's unit:
 *   - no web editor in the tree (no editor.c): no FL SysEx service, the packets go to usb.c midi_in_event only;
 *   - the world's seed: the device mixes ADC noise and fm1_ms (main.c); the web unit takes the page's random number
 *     (web_set_seed). A core reads no host clock, so the seed is the web unit's default (0) unless
 *     FM1CORE_MAKU_SEED is set: the same first world at every power-on; HOME held rolls a new one as on the device;
 *   - built without MK_STYLES (the web page's preview looks, not on the device), as the device's build.py;
 *   - no idle LED animation export (web_anim_idle) in this unit: FM1CORE_FW_ANIM_IDLE 0.
 * Version and identity as tools/build.py --release 1.0 builds the maku-v1.0 release (maku-1.0.fwsc): FELUCCA_VERSION
 * "v1.0" (felucca.c's own default says v0.1.0), FELUCCA_ID "FM-1_910" (FM-1_9XY). */
#define FM1CORE_FW_P mk
#define FM1CORE_FW_WEB_C "../../cores/maku/web/emu/felucca_web.c"
#ifdef FM1CORE_MAKU_SEED
#define FM1CORE_FW_BEFORE_BOOT() web_set_seed(FM1CORE_MAKU_SEED)
#endif
#define FM1CORE_FW_OTA_C "../../cores/maku/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_910"                                         /* (build.py --release 1.0) */
#include "fw_core.h"
