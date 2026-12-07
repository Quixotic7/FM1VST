/* SPDX-License-Identifier: GPL-3.0-only */
/* COLD CASE 1.0 (https://github.com/saulofilho/cold-case-fm1, the pinned submodule cores/cold-case-fm1): a KARMA 3.1
 * fork (SLOOP's line) whose felucca.c is KARMA's with three more units (cases.c, stakeout.c, lean.c: coldcase_hook/,
 * core_coldcase.cmake), so the SLOOP-family glue (sloop_core.c) runs it as KARMA, on one core. Its main.c is KARMA's
 * plus the first night (cc_first_night on an empty project, in felucca_init: called verbatim) */
#define FM1CORE_SL_FW 5                   /* FM1CORE_SL_KARMA (sloop_firmware.h) */
#define FELUCCA_ID "FM-1_1955"            /* tools/build.py PRODUCT: COLD CASE's own in every build */
#define CC_DUAL_CORE 0                    /* one core: fx.c renders every part itself (CC_DUAL_CORE=0, its single build) */
#define CC_ANN 0                          /* no screen-reader link (its SysEx needs the OTA plumbing: as KARMA's glue) */
#define sloop_splash cc_splash            /* splash.c: COLD CASE's boot screen */

/* its web editor speaks Felucca's protocol under its own header, F0 7D 43 43 ("CC", editor.c ED_HDR*, web/editor.html),
 * not FL (7D 46 4C): sloop_sx.h's frame filter (fm1sx_is_fl || fm1sx_is_mupg) holds CC frames too. sysex.h first
 * (#pragma once: sloop_sx.h's include is then a no-op), so the macro reaches only the filter's call */
#include "sysex.h"
static int fm1core_cc_is_ed(const uint8_t *f, uint32_t n)
{
    return n >= 3u && f[0] == 0x7Du && f[1] == 0x43u && f[2] == 0x43u;
}
#define fm1sx_is_fl(f, n) (fm1sx_is_fl(f, n) || fm1core_cc_is_ed(f, n))

#include "sloop_core.c"
