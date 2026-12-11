/* SPDX-License-Identifier: GPL-3.0-only */
/* The gargoyle core: GARGOYLE by swtdr34mz (https://github.com/swtdr34mz-afk/GARGOYLE, the pinned, unmodified
 * submodule cores/GARGOYLE, tag v0.1.9 = a9051c5, MPL-2.0, with its submodules fm1-base and fm1-base/bsp =
 * felucca-bsp, MPL-2.0) built as one unit with the fm1-base glue (core-glue/fm1base/README.md): swtdr_a_hal.h says
 * how, and what is left out, as core_fikhs.c (the same author, fm1-base and felucca-bsp). One core, no backup;
 * lib/touch.c (APP_TOUCH: the keys' velocity). The sound (dsp/chip_core.c with chip_params.c and garg_groove.c) is
 * fm1.toml's "o2" unit. The algorithms' ECO (plat_cpu_pct over 88 %) never comes: simulated time.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.1.10's: "0.1.10" and
 * FM-1_594000110 (fm1.toml id_prefix FM-1_594 + 00 01 09); core_gargoyle.cmake derives both from its VERSION. */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1CORE_SWA_OTA_C "../../cores/GARGOYLE/fm1-base/bsp/chip/ota.c"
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
