/* SPDX-License-Identifier: GPL-3.0-only */
/* The offworld core: OFFWORLD by swtdr34mz (https://github.com/swtdr34mz-afk/OFFWORLD, the pinned, unmodified
 * submodule cores/OFFWORLD, tag v0.5.0 = 5b18a17, MPL-2.0, with its submodules fm1-base and fm1-base/bsp =
 * felucca-bsp, MPL-2.0) built as one unit with the fm1-base glue (core-glue/fm1base/README.md): swtdr_a_hal.h says
 * how, and what is left out. cpu2 (the voices as a pipeline on the second core) and backup = true (the settings);
 * lib/touch.c (APP_TOUCH: velocity and pressure). The engine (dsp/engine.c) is fm1.toml's "o2" unit; film.c (the
 * eight scenes) and ui_gfx.h are app.c's. app_overload is never called: simulated time.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.5.0's: "0.5.0" and
 * FM-1_575000500 (fm1.toml id_prefix FM-1_575 + 00 05 00). core_offworld.cmake derives both from its VERSION. */
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true: the second core, simulated */
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#define FM1CORE_SWA_OTA_C "../../cores/OFFWORLD/fm1-base/bsp/chip/ota.c"
#include "swtdr_a_hal.h"

/* the lazy save now: app_frame's settings save (3 s after a change, with no note, cue or MEMORY sounding) without its
 * wait and its fade; while something sounds or the fade runs: deferred */
static int fm1core_pl_sync(void)
{
    if (!set_dirty)
        return 1;
    if (eng_voices() != 0 || ui.memory || ui.cue_cur || ui.ducking)
        return 0;
    settings_save();
    return !set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "preset %s scene %s voices %u dirty %u", PR.name, SCENE_NAME[film.scene], (unsigned)eng_voices(),
             (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
