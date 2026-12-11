/* SPDX-License-Identifier: GPL-3.0-only */
/* The stranger_synth core: STRANGER SYNTH (https://github.com/swtdr34mz-afk/STRANGER_SYNTH, the pinned, unmodified
 * submodule cores/stranger-synth, tag v0.9.0 = 356356c, MPL-2.0, with its submodules fm1-base = fm1-base @ b0c384b and
 * fm1-base/bsp = felucca-bsp @ 7b77bfb, MPL-2.0), one unit over the author's shared one (swtdr_unit.h: what it
 * includes, what differs from the device, the managers' SysEx). fm1.toml: backup, the second core (half the voices:
 * simulated), velocity and pressure from the keys (APP_TOUCH), blocks of 256 frames. app.c includes its drawing
 * (gfx2.c, film.c, scenes.c); the engine is one o2 unit (dsp/engine.c). Its LINK (SAVE: the USB port as a MIDI host
 * for a second FM-1, fm1.toml usb_host) is not built: the port stays a device, LINK says LOOKING and finds nothing
 * (plat_usb_host_state USBH_OFF); MIDI clock and a kick (channel 10, note 36) still come in from the host.
 * APP_VERSION and FELUCCA_ID are build.py --release 0.10.1's: "0.10.1" and FM-1_576001001 (core_stranger_synth.cmake). */
#define SWTDR_OTA_C "../../cores/stranger-synth/fm1-base/bsp/chip/ota.c"
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true */
#include "swtdr_unit.h"

/* the lazy save now: app_frame's (only in a quiet moment: no voice, no effect, no cue) without its 3 s wait and its
 * fade; else deferred */
static int fm1core_pl_sync(void)
{
    if (!set_dirty)
        return 1;
    if (eng_voices() != 0 || ui.fx || eng_fx_busy() || ui.cue_cur)
        return 0;
    settings_save();
    return !set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u preset '%s' scene %u mirror %u voices %d arp %u fx %u dirty %u", (unsigned)ui.page,
             PR.name, (unsigned)film.scene, film.mirror > 0.5f ? 1u : 0u, (int)eng_voices(), (unsigned)set.arp,
             (unsigned)ui.fx, (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
