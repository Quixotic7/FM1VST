/* SPDX-License-Identifier: GPL-3.0-only */
/* The grain_piano core: GRAIN PIANO (https://github.com/swtdr34mz-afk/GRAIN_PIANO, the pinned, unmodified submodule
 * cores/grain-piano, tag v1.5 = 4da3866, GPL-3.0-only, with its submodules fm1-base = fm1-base @ 7932dff and
 * fm1-base/bsp = felucca-bsp @ f869dfa, MPL-2.0), one unit over the author's shared one (swtdr_unit.h: what it
 * includes, what differs from the device, the managers' SysEx). fm1.toml: backup, velocity and pressure from the keys
 * (APP_TOUCH), blocks of 256 frames, one core. The piano (piano_data.h: nine notes of the Salamander Grand Piano) and
 * the splash's title (title_data.h) are fm1.toml's "gen" headers, in the image itself as on the device; the engine is
 * one o2 unit (dsp/grain.c). Its overload hook (fewer grains) is never called.
 * APP_VERSION and FELUCCA_ID are build.py --release 1.5's: "1.5" and FM-1_572010500 (core_grain_piano.cmake). */
#define SWTDR_OTA_C "../../cores/grain-piano/fm1-base/bsp/chip/ota.c"
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#include "swtdr_unit.h"

/* GRAIN PIANO never saves by itself: only SAVE writes the settings (its light and the screen's SAVE say what is not
 * saved), so nothing is ever pending, and what SAVE did not keep is gone at power-off, as on the device */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page '%s' preset '%s' piano %u held %d dirty %u", PAGE_NAME[ui.page], PRESET_NAME[set.preset],
             (unsigned)piano_ok, (int)hd.n, (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
