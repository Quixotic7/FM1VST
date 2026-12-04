/* SPDX-License-Identifier: GPL-3.0-only */
/* The fikhs core: FIKH-S by swtdr34mz (https://github.com/swtdr34mz-afk/FIKH-S, the pinned, unmodified submodule
 * cores/FIKH-S, tag v0.4.3 = fcafee5, MPL-2.0, with its submodules fm1-base and fm1-base/bsp = felucca-bsp, MPL-2.0)
 * built as one unit with the fm1-base glue (core-glue/fm1base/README.md): swtdr_a_hal.h says how, and what is left
 * out. One core, no backup; lib/touch.c (APP_TOUCH: the keys' velocity). The sound (dsp/fikh_core.c with the other
 * dsp files) is fm1.toml's "o2" unit. The 22 algorithms' ECO (plat_cpu_pct over 88 %) never comes: simulated time.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.4.4's: "0.4.4" and
 * FM-1_593000404 (fm1.toml id_prefix FM-1_593 + 00 04 03); core_fikhs.cmake derives both from its VERSION. */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1CORE_SWA_OTA_C "../../cores/FIKH-S/fm1-base/bsp/chip/ota.c"
#include "swtdr_a_hal.h"

/* the lazy save now: app_frame's settings save (2 s after a change, in silence) without its wait; while it sounds or
 * SAVE's own fade runs: deferred */
static int fm1core_pl_sync(void)
{
    if (!set_dirty && !ui.saving)
        return 1;
    if (ui.saving || fk_level() >= 0.0015f || fk_env() >= 0.001f)
        return 0;
    set.magic = SET_MAGIC;
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0)
        set_dirty = 0;
    return !set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u algorithm %u %s hold %u dirty %u", (unsigned)ui.page, (unsigned)set.algo + 1u,
             FK_ALGOS[set.algo].name, (unsigned)set.hold, (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
