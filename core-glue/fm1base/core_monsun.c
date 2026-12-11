/* SPDX-License-Identifier: GPL-3.0-only */
/* The monsun core: MONSUN (https://github.com/swtdr34mz-afk/MONSUN, the pinned, unmodified submodule cores/monsun,
 * tag v0.2.3 = 9ee7541, MPL-2.0, with its submodules fm1-base = fm1-base @ 2bb8e74 and fm1-base/bsp = felucca-bsp @
 * 2bd9dbe, MPL-2.0), one unit over the author's shared one (swtdr_unit.h: what it includes, what differs from the
 * device, the managers' SysEx). fm1.toml has no backup, no second core and no tick; the keys have velocity (APP_TOUCH),
 * the block is 128 frames. The sound core is its own unit (dsp/monsun_core.c, fm1.toml o2). Its ECO mode (the voice
 * without oversampling after a second over 88 % load) never starts here: plat_cpu_pct is 0 in simulated time.
 * APP_VERSION and FELUCCA_ID are build.py --release 0.2.4's: "0.2.4" and FM-1_591000204 (core_monsun.cmake). */
#define SWTDR_OTA_C "../../cores/monsun/fm1-base/bsp/chip/ota.c"
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#include "swtdr_unit.h"

/* the lazy save now: app_frame's (only while the sequencer stands: writing the flash holds the audio) without its
 * 1.5 s wait; playing: deferred. The preset slots are written by SAVE */
static int fm1core_pl_sync(void)
{
    if (!set_dirty)
        return 1;
    if (ui.playing)
        return 0;
    settings_save();
    return !set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page '%s' slot %u playing %u rec %u dirty %u", ui.page < NPAGES ? PAGE_NAME[ui.page] : "?",
             (unsigned)set.slot + 1u, (unsigned)ui.playing, (unsigned)ui.rec, (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
