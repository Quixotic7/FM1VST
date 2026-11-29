/* SPDX-License-Identifier: GPL-3.0-only */
/* The six_machines core: SIX MACHINES (https://github.com/swtdr34mz-afk/SIX_MACHINES, the pinned, unmodified submodule
 * cores/six-machines, tag v0.1.7 = b612c84, MPL-2.0, with its submodules fm1-base = fm1-base @ b0c384b and
 * fm1-base/bsp = felucca-bsp @ 7b77bfb, MPL-2.0), one unit over the author's shared one (swtdr_unit.h: what it
 * includes, what differs from the device, the managers' SysEx). fm1.toml: backup, the second core (TOMS, FM, HATS,
 * CLAP: simulated), blocks of 128 frames. Its MIDI clock and START / STOP out run on the 10 kHz tick (app_tick_fast,
 * plat_midi_rt), as fm1-base's host simulator runs it: ten a device ms, so the clocks of one ms share its time. The
 * engine is one o2 unit (dsp/engine.c, which includes the six machines, the master and the sequencer).
 * APP_VERSION and FELUCCA_ID are build.py --release 0.1.7's: "0.1.7" and FM-1_574000107 (core_six_machines.cmake). */
#define SWTDR_OTA_C "../../cores/six-machines/fm1-base/bsp/chip/ota.c"
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true */
#include "swtdr_unit.h"

/* the lazy save now: app_frame's (the settings and the user presets, only while the sequencer is stopped) without its
 * 1.5 s wait; playing: deferred */
static int fm1core_pl_sync(void)
{
    if (!set_dirty && !users_dirty)
        return 1;
    if (ui.playing)
        return 0;
    app_backup_flush();
    return !set_dirty && !users_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "machine %s page '%s' playing %u step %d dirty %u %u", MC.name, PAGE_NAME[ui.page],
             (unsigned)ui.playing, (int)eng_step(), (unsigned)set_dirty, (unsigned)users_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
