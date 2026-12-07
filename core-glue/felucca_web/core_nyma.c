/* SPDX-License-Identifier: GPL-3.0-only */
/* The NYMA core (https://github.com/Tentacletunes/nyma, the pinned, unmodified submodule cores/nyma): Tentacle's
 * four-voice drone synthesizer (27 granular key layers, reverb with FREEZE and SHIMMER, 20 animated moods, AUTO). It is
 * no Felucca: its own unit, firmware/src/nyma.c, on felucca-bsp. That device unit is compiled as it is, its hardware
 * headers read as tentacle_hal.h, and its app_main runs on a coroutine: tentacle_glue.h says how.
 * The drone starts stopped, as on the device: PLAY fades it in (the keys add layers to it, they play no notes).
 * The identity is the release's, FM-1_1350 (tools/build.py PRODUCT and nyma.c's own NYMA_ID). NYMA_BUILD, the
 * version line of the splash and the intro, is "v2.0.1" without the device build's date and commit. */
#define FM1CORE_TT_P nyma
#include "tentacle_glue.h"
#include "../../cores/nyma/firmware/src/nyma.c"

#define FM1CORE_TT_INFO(buf, n) \
    snprintf((buf), (n), "page %s, drone %u%s%s", PAGES[ui.page].tag, (unsigned)ny.drone, \
             ny.p[P_AUTO] ? ", AUTO" : "", ui.live ? "" : ", starting")
/* the kept sound (store.c: written 3 s after the last change): now. Its sector full while the drone sounds: not yet */
static int fm1core_nyma_sync(void)
{
    if (!st_dirty || !flash_ok)
        return 1;
    st_due = fm1_ms;
    store_service();
    return !st_dirty;
}
#define FM1CORE_TT_SYNC() fm1core_nyma_sync()
#include "tentacle_glue.h"
