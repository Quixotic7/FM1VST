/* SPDX-License-Identifier: GPL-3.0-only */
/* The chord_run core: CHORD RUN (https://github.com/swtdr34mz-afk/CHORD_RUN, the pinned, unmodified submodule
 * cores/chord-run, tag v2.6 = 5b6573b, GPL-3.0-only, based on Blop / OSR-1 by Obsimo, with its submodules fm1-base =
 * fm1-base @ 7932dff and fm1-base/bsp = felucca-bsp @ f869dfa, MPL-2.0), one unit over the author's shared one
 * (swtdr_unit.h: what it includes, what differs from the device, the managers' SysEx). fm1.toml: backup, the resource
 * region (res/piano.bin, the grand piano), the MIDI in on the 1 kHz tick (APP_TICK), blocks of 256 frames, one core, no
 * velocity. The engine is one o2 unit (dsp/engine.c). The grand piano is built in (plat_res over fm1_res_data.h): on
 * the device the installer writes it to 0x97000 after the firmware; here it is always there, and the region's
 * transfer (fm1-base's res.c) is not built.
 * APP_VERSION and FELUCCA_ID are build.py --release 2.7.0's: "2.7.0" and FM-1_571020700 (core_chord_run.cmake). */
#define SWTDR_OTA_C "../../cores/chord-run/fm1-base/bsp/chip/ota.c"
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#define FM1B_RES 1                        /* fm1.toml resources = "res/piano.bin" */
#include "swtdr_unit.h"

/* the lazy save now: input()'s (the settings and the player's progress, never while a chord, the melody or the loop
 * plays) without its 4 s waits; else deferred */
static int fm1core_pl_sync(void)
{
    if (!set_dirty && !prog_dirty)
        return 1;
    if (bk_hold || active || ld_held || lp.st == LP_PLAY || lp.st == LP_REC)
        return 0;
    app_backup_flush();
    return !set_dirty && !prog_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page '%s' song '%s' sound '%s' piano %u metres %u dirty %u %u", PAGE_NAME[set.page],
             GRID_DEF[set.grid].name, SOUND_NAME[set.sound], (unsigned)piano_ok, (unsigned)run.run_m,
             (unsigned)set_dirty, (unsigned)prog_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
