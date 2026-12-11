/* SPDX-License-Identifier: GPL-3.0-only */
/* The collapse core: COLLAPSE by swtdr34mz (https://github.com/swtdr34mz-afk/COLLAPSE, the pinned, unmodified
 * submodule cores/COLLAPSE, tag v0.5.0 = 1e97b73, MPL-2.0, with its submodules fm1-base and fm1-base/bsp =
 * felucca-bsp, MPL-2.0) built as one unit with the fm1-base glue (core-glue/fm1base/README.md): swtdr_a_hal.h says
 * how, and what is left out. cpu2 (GLITCH, PERC and BASS on the second core) and backup = true (the settings);
 * app_tick (APP_TICK: MIDI in, 1 kHz); no lib/touch.c. The engine (dsp/engine.c with body.c, web.c and the tables)
 * and the factory patterns (dsp/patterns.c) are fm1.toml's "o2" units. app_overload is never called: simulated time.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.5.1's: "0.5.1" and
 * FM-1_579000501 (fm1.toml id_prefix FM-1_579 + 00 05 00). core_collapse.cmake derives both from its VERSION. */
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true: the second core, simulated */
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#define FM1CORE_SWA_OTA_C "../../cores/COLLAPSE/fm1-base/bsp/chip/ota.c"
#include "swtdr_a_hal.h"

/* the lazy save now: app_frame's settings save (4 s after a change) without its wait. Nothing else waits */
static int fm1core_pl_sync(void)
{
    if (set_dirty)
        settings_save();
    return !set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u pattern %u %s instrument %s playing %d dirty %u", (unsigned)ui.page,
             (unsigned)set.cur + 1u, FACTORY[set.cur].name, IN.name, eng_playing(), (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
