/* SPDX-License-Identifier: GPL-3.0-only */
/* The rand core: RAND by swtdr34mz (https://github.com/swtdr34mz-afk/RAND, the pinned, unmodified submodule
 * cores/RAND, tag v1.1.0 = 54ed5d6, MPL-2.0, with its submodules fm1-base and fm1-base/bsp = felucca-bsp, MPL-2.0)
 * built as one unit with the fm1-base glue (core-glue/fm1base/README.md): swtdr_a_hal.h says how, and what is left
 * out. One core, no backup, no lib/touch.c. The sound (dsp/rand_core.c with the other dsp files) is fm1.toml's "o2"
 * unit. ECO (plat_cpu_pct over 88 %) never comes: simulated time.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 1.1.0's: "1.1.0" and
 * FM-1_588010100 (fm1.toml id_prefix FM-1_588 + 01 01 00). core_rand.cmake derives both from its VERSION. */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1CORE_SWA_OTA_C "../../cores/RAND/fm1-base/bsp/chip/ota.c"
#include "swtdr_a_hal.h"

/* the lazy save now: app_frame's settings and pattern banks (1.5 s after a change, the sequencer stopped: a write holds
 * the sound) without its wait; while it runs: deferred */
static int fm1core_pl_sync(void)
{
    if (!set_dirty && !bank_dirty[0] && !bank_dirty[1])
        return 1;
    if (ui.playing)
        return 0;
    if (set_dirty)
        settings_save();
    bank_save();
    return !set_dirty && !bank_dirty[0] && !bank_dirty[1];
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u pattern %s playing %u cables %u dirty %u", (unsigned)ui.page, pat_name(set.preset),
             (unsigned)ui.playing, (unsigned)set.ncab, (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
