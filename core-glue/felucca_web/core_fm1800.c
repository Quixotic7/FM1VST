/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM1-800 core (https://github.com/morbious22/FM1-800, the pinned, unmodified submodule cores/FM1-800 with its
 * felucca-bsp and Felucca-Engines submodules): morbious22's fan-made Korg Poly-800 on Felucca 1.8.2 (after it: the
 * browser unit Felucca brought back, ca1db43). Its own web/emu/felucca_web.c builds Felucca, not FM1-800 (FM1_800 0),
 * so the family's glue (fw_core.h) drives the glue's copy with FM1-800's felucca.c and main.c changes,
 * felucca_web_fm1800.c, built with tools/build.py's flags (core_fm1800.cmake: FM1_800=1, FM1_HP=1).
 *   - no editor.c (FM1-800 has no web editor: felucca.c leaves it out, main.c lets its frames go): the managers' SysEx
 *     is the M-UPGRADE identity only, felucca-bsp's ota.c with FELUCCA_ID "FM-1_80086" (tools/build.py PRODUCT: the
 *     released felucca.fwsc is a plain build, no --release, version "v0.12.5" as felucca.c has it);
 *   - flash_sync: FM1-800 has no autosave (main.c: off); its programs are written at SAVE, its global settings
 *     (prog800.c p8g_poll) 3 s after the last change and in silence: written now if they changed and nothing sounds
 *     (FM1CORE_FW_SYNC_MUSIC, below). */
#define FM1CORE_FW_P p8
#define FM1CORE_FW_WEB_C "felucca_web_fm1800.c"   /* FM1-800's web/emu/felucca_web.c with its FM1_800 changes */
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_OTA_C "../../cores/FM1-800/firmware/bsp/chip/ota.c"   /* the M-UPGRADE identity (felucca-bsp's) */
#define FELUCCA_ID "FM-1_80086"                                          /* (tools/build.py PRODUCT) */
static int fm1core_p8_sync_music(void);
#define FM1CORE_FW_SYNC_MUSIC() fm1core_p8_sync_music()
#include "fw_core.h"

/* flash_sync's music: the global settings now if they changed (prog800.c p8g_poll: its 3 s waived), only in silence
 * (p8g_quiet, as on the device); the sequence and the programs are written when entered / saved. 1 current, 0 deferred */
static int fm1core_p8_sync_music(void)
{
    p8g_t g;
    p8g_now(&g);
    if (!memcmp(&g, &p8g_saved, sizeof g))
        return 1;
    if (!p8g_quiet())
        return 0;
    p8g_due = fm1_ms - 1u;
    p8g_poll();
    p8g_now(&g);
    return !memcmp(&g, &p8g_saved, sizeof g);
}
