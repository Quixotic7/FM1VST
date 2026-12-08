/* SPDX-License-Identifier: GPL-3.0-only */
/* The BBL JAM BOX core (https://github.com/UnkleBlairy/BBL-JAM-BOX, the pinned, unmodified submodule
 * cores/BBL-JAM-BOX, tag jambox-1.0.1 = 2db00e8): Blair's (blairysbeatlab) groovebox, a modified version of Felucca
 * 1.6.1. It ships Felucca's browser unit, web/emu/felucca_web.c (the firmware's felucca.c list with the HAL replaced,
 * its own device clock web_ms), so it is driven by the family's glue (fw_core.h) as its fork TRAPSTATION OS's
 * (core_trapstationos.c) is:
 *   - the boot guard: main.c fm1_cstart's (a second failed boot in a row enters UBOOT), emulated by fw_core.h;
 *   - the idle LED animation: 1.2's (web_anim_idle), FM1CORE_FW_ANIM_IDLE;
 *   - no editor.c (the fork took Felucca's web editor out; the sample uploader's SysEx, smp_usb.c, is device-only and
 *     the web unit builds it out): the managers' SysEx is the M-UPGRADE identity only, ota.c with FELUCCA_ID
 *     "FM-1_2212101" (tools/build.py --release 1.0.1: BOARD_PREFIX fm1 "FM-1_2212" + 1 0 1, the identity of the
 *     published package and of the Firmware Hub's entry);
 *   - flash_sync: BBL JAM BOX's own LAST JAM and sound / kit slots (gb_store.c) instead of project.c's autosave
 *     (FM1CORE_FW_SYNC_MUSIC, below);
 *   - the second core (1.0's delay and reverb on CPU1, one block behind, "same sound": its commit 3a2c763): every web
 *     unit builds it off (C1_CORE undefined), so both run on the one core, as the author's browser emulator runs them.
 * One stand-in: fx.c's render timing (part_mark, 0.9's per-track load meter) calls fm1_ticks, which the web unit
 * defines static only after including fx.c (its last change, 2026-11-14, predates part_mark's use there): declared
 * here first, the same function. */
#include <stdint.h>
static uint32_t fm1_ticks(void);          /* (felucca_web.c's, defined after fx.c: web_ticks, 24 per us) */
#define FM1CORE_FW_P bbl
#define FM1CORE_FW_WEB_C "../../cores/BBL-JAM-BOX/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_OTA_C "../../cores/BBL-JAM-BOX/firmware/src/ota.c"   /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_2212101"                                     /* (tools/build.py --release 1.0.1) */
static int fm1core_bbl_sync_music(void);
#define FM1CORE_FW_SYNC_MUSIC() fm1core_bbl_sync_music()
#include "fw_core.h"

/* flash_sync's music: BBL JAM BOX has no project.c autosave; ui_input.c's loop writes the sound and kit slots
 * (gb_store_poll, one object a pass) and the LAST JAM (gb_store.c jam_poll: once nothing plays and the sound has died
 * away, a second later, a part a pass). Here at once if quiet: the second waived, every pending part written.
 * 1: current; 0: something plays or still sounds (autosave_quiet, sound_gone), or a write failed */
static int fm1core_bbl_sync_music(void)
{
    uint32_t i;
    if (!autosave_quiet() || !sound_gone())
        return gb_dirty == 0;             /* (jam_poll waits for quiet too: deferred) */
    for (i = 0; i < 8u && gb_dirty; i++)
        gb_store_poll();
    for (i = 0; i < 4u; i++) {
        jam_q0 = (fm1_ms - 1000u) | 1u;
        if (!jam_pend)
            jam_t = 0;
        jam_poll();
        if (!jam_pend)
            break;
    }
    return !gb_dirty && !jam_pend;
}
