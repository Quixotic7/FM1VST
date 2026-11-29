/* SPDX-License-Identifier: GPL-3.0-only */
/* The ABYSS core (https://github.com/Tentacletunes/abyss, the pinned, unmodified submodule cores/abyss): Szabolcs'
 * (Tentacletunes) experimental noise synthesizer (three cross-modulating oscillators, six noises, six drives, two
 * feedback delays, up to four voices). It is no Felucca: its own unit, firmware/src/abyss.c, on felucca-bsp. That
 * device unit is compiled as it is, its hardware headers read as tentacle_hal.h, and its app_main runs on a
 * coroutine: tentacle_glue.h says how.
 * The identity is the release's, FM-1_1300 (tools/build.py PRODUCT and abyss.c's own ABYSS_ID). ABYSS_BUILD, the
 * splash's version line, is "v1.0.1" without the device build's date and commit. */
#define FM1CORE_TT_P abyss
#include "tentacle_glue.h"
#include "../../cores/abyss/firmware/src/abyss.c"

static void fm1core_abyss_info(char *buf, uint32_t n)
{
    char name[40];
    pr_name(pr_entry(ui.pr_cur), name);
    snprintf(buf, n, "page %s, sound '%s'%s", PAGES[ui.page].tag, name, ab.drone ? ", DRONE" : "");
}
#define FM1CORE_TT_INFO(buf, n) fm1core_abyss_info((buf), (n))
/* the settings record (presets.c set_service: written 3 s after the last change): now */
static int fm1core_abyss_sync(void)
{
    if (set_dirty && flash_ok) {
        set_due = fm1_ms;
        set_service(pr_entry(ui.pr_cur));
    }
    return 1;
}
#define FM1CORE_TT_SYNC() fm1core_abyss_sync()
#include "tentacle_glue.h"
