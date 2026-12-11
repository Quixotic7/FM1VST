/* SPDX-License-Identifier: GPL-3.0-only */
/* The OrganVave core (https://github.com/ruppert/organvave, the pinned, unmodified submodule cores/organvave with its
 * Felucca-Engines submodule, firmware/engines): Guilherme Ruppert's tonewheel organ with drawbars, percussion,
 * scanner vibrato / chorus, a rotary speaker, drive, reverb, delay and EQ (setBfree's algorithms in integer C), on
 * FMini-1 / Felucca 1.6.1 cut down to the one instrument. Its browser unit, web/emu/felucca_web.c (main.c's boot and
 * loop: organ_app.c's oa_input / oa_leds / oa_draw), is driven by the family's glue (fw_core.h). What differs from
 * Felucca 1.6.1's unit:
 *   - the UI is organ_app.c's, and ui.c keeps little of Felucca's UI state: the names fw_core.h reads of it (the PLAY
 *     key's LED id, the page title, the MENU, the message) are given after the editor (core_organvave_ui.h);
 *   - HOME is organ_app.c's page 0 (and 9, the lower / pedal drawbars), not ui.home (set once at power-on);
 *   - the autosave is always written (no RESTORE LAST: power-on plays the first factory preset), its quiet test is
 *     settings.c's persist_quiet;
 *   - its 3 s splash: the keys sound from 3030 ms after power-on (web_boot_ms).
 * Version and identity as its release builds them (a plain ./build.sh): FELUCCA_VERSION felucca.c's "v1.6.1"
 * (core_organvave.cmake), FELUCCA_ID felucca.c's / build.py's PRODUCT FM-1_800 (the Hub's ident); its screen shows
 * core.h's ORGANVAVE_VERSION. */
#define FM1CORE_FW_P ov
#define FM1CORE_FW_WEB_C "../../cores/organvave/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/organvave/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/organvave/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FM1CORE_FW_EDITOR_AFTER "core_organvave_ui.h"
#define FELUCCA_ID "FM-1_800"                                               /* (felucca.c, build.py PRODUCT) */
#define FM1CORE_FW_UI_HOME() (oa_page == 0u || oa_page == 9u)
#define FM1CORE_FW_RESTORE_ON() 1
#include "fw_core.h"
