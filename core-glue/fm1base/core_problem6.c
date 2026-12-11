/* SPDX-License-Identifier: GPL-3.0-only */
/* The problem6 core: PROBLEM 6 (https://github.com/swtdr34mz-afk/PROBLEM-6, the pinned, unmodified submodule
 * cores/problem-6, tag v1.6 = ff400ed, MPL-2.0, with its submodules fm1-base = fm1-base @ b0c384b and fm1-base/bsp =
 * felucca-bsp @ 7b77bfb, MPL-2.0), one unit over the author's shared one (swtdr_unit.h: what it includes, what differs
 * from the device, the managers' SysEx). fm1.toml: backup, the second core (five of the seven voices: simulated), the
 * MIDI in on the 1 kHz tick (APP_TICK), velocity and pressure from the keys (APP_TOUCH), blocks of 128 frames. The
 * engine is fm1.toml's five o2 units (dsp/). Its load readout (plat_ticks24 round the render) is 0 here, its overload
 * hook (the quietest voice let go) never called: simulated time stands still inside a render.
 * APP_VERSION and FELUCCA_ID are build.py --release 1.7.0's: "1.7.0" and FM-1_580010700 (core_problem6.cmake). */
#define SWTDR_OTA_C "../../cores/problem-6/fm1-base/bsp/chip/ota.c"
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true */
#include "swtdr_unit.h"

/* the lazy save now: app_frame's (the settings and the song, only in silence: no voice, no tail, no key, stopped)
 * without its waits; else deferred. A SAVE under way (save_now) is the same settings */
static int fm1core_pl_sync(void)
{
    if (!set_dirty && !seq_dirty)
        return 1;
    if (eng_voices() > 0 || eng_tail() > 0.002f || eng_playing() || ui.keys || ui.rec_held)
        return 0;
    app_backup_flush();
    return !set_dirty && !seq_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page '%s' preset '%s' track %u playing %d voices %d dirty %u %u",
             ui.page < NPAGES ? PAGES[ui.page].title : "?", ed.name, (unsigned)sq.trk + 1u, (int)eng_playing(),
             (int)eng_voices(), (unsigned)set_dirty, (unsigned)seq_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
