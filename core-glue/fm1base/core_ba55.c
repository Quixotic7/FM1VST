/* SPDX-License-Identifier: GPL-3.0-only */
/* The ba55 core: BA-55 by swtdr34mz (https://github.com/swtdr34mz-afk/BA-55, the pinned, unmodified submodule
 * cores/BA-55, tag v0.3.0 = 4bdc06e, MPL-2.0, with its submodules fm1-base and fm1-base/bsp = felucca-bsp, MPL-2.0)
 * built as one unit with the fm1-base glue (core-glue/fm1base/README.md): swtdr_a_hal.h says how, and what is left
 * out. One core, no backup; lib/touch.c (APP_TOUCH). The sound (dsp/ba55_core.c with the other dsp files) is
 * fm1.toml's "o2" unit. ECO (plat_cpu_pct over 88 %) never comes: simulated time.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.3.1's: "0.3.1" and
 * FM-1_592000301 (fm1.toml id_prefix FM-1_592 + 00 03 00). core_ba55.cmake derives both from its VERSION. */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1CORE_SWA_OTA_C "../../cores/BA-55/fm1-base/bsp/chip/ota.c"
#include "swtdr_a_hal.h"

/* the lazy save now: app_frame's settings save (1.5 s after a change, the pattern stopped: a write holds the sound)
 * without its wait; while the pattern runs: deferred. The 16 presets are written when stored (SAVE) */
static int fm1core_pl_sync(void)
{
    if (!set_dirty)
        return 1;
    if (eng.running)
        return 0;
    settings_save();
    return !set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u slot %u %s playing %u dirty %u", (unsigned)ui.page, (unsigned)set.slot + 1u, edit.name,
             (unsigned)ui.playing, (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
