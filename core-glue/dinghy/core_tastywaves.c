/* SPDX-License-Identifier: GPL-3.0-only */
/* The TastyWaves core: TastyWaves (https://github.com/marksweiss/tastywaves, the pinned, unmodified submodule
 * cores/tastywaves) by Mark Weiss, a 12-voice wavetable synth (two oscillators a voice over 12 factory tables and 8 user
 * slots, a resonant filter, two envelopes, an LFO, four effects, an arpeggiator, two step sequencers) on Dinghy's
 * platform.c over Felucca's, built as its host mode (DINGHY_HOST). platform.c then includes "../../tests/host.c", a
 * program (script, WAV, main()): core_tastywaves.cmake maps that path to tastywaves_host.c (clang's -ivfsoverlay),
 * whose platform_poll runs the VW link's service and yields. The family glue (dinghy_pre.h, dinghy_glue.h) runs the
 * main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches, the app's fixed velocity (as on the device)
 *   the flash      the device's own layout in the NOR image (tastywaves_host.c): the settings record, the user patch
 *                  log, the 8 user wavetable slots, as the device writes them
 *   SysEx          in: each frame first to the VW link (wtlink.h wt_service: the web tool's HELLO, DIR, uploads, READ,
 *                  the patch commands of patchlink.h), then to ota.c's ota_service (the M-UPGRADE identity FM-1_937),
 *                  as the device's platform_poll hands them; out: their replies
 *   the LEDs       host_led per id (0..13 buttons, 14 + k keys) lit
 * MASTER is the glue's (platform.c's curve, after app_audio, the block zeroed first). Not here: USB audio, the USB
 * rescue (OCT- at power-on) and the boot guard (the device branch's), the update itself (no flash writes outside the
 * app's areas). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"

#include "tastywaves.c"

#include "exit_end.h"

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    host_edges |= down;
    host_rel |= up;
    for (i = 0; i < HOST_NENC; i++)
        host_enc[i] += enc[i];
}
static uint8_t fm1core_dg_led_level(uint32_t id) { return id < 64u && (host_led >> id & 1u) ? FM1P_LED_LIT : FM1P_LED_OFF; }
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    if (mq_w - mq_r >= 64u)
        return 0;
    mq[mq_w % 64u][0] = st;
    mq[mq_w % 64u][1] = d1;
    mq[mq_w % 64u][2] = d2;
    mq_w++;
    return 1;
}
/* the stores are the NOR image itself (tastywaves_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
/* the app's deferred settings save (app_main: 2 s after a change, when quiet) lives in app_main's locals: it is
 * written when the app writes it. Patches are written the moment they are saved (the patch log) */
static int fm1core_dg_sync(void) { return 1; }
static void fm1core_dg_info(char *buf, uint32_t n);   /* (below: it reads the VW link's state) */

/* the managers' SysEx: platform_poll gives each frame to the VW link first, then to ota_service */
static void fm1core_tw_sysex(const uint8_t *p, uint32_t n);
#define FELUCCA_ID "FM-1_937"                   /* tools/build.py PRODUCT (every release) */
#define FM1CORE_DG_OTA_C "../../cores/tastywaves/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_tw_sysex((p), (n))

#include "dinghy_glue.h"

/* the VW link (platform.c includes it on the device, after ota.c: its SysEx helpers) */
#include "wtlink.h"
static void fm1core_tw_service(void) { wt_service(); }
static void fm1core_tw_sysex(const uint8_t *p, uint32_t n)
{
    fm1core_dg_ota_p = p;
    fm1core_dg_ota_n = n;
    wt_service();                                /* (a VW link frame: taken and answered) */
    if (fm1core_dg_ota_p)
        ota_service();                           /* (the rest: the updater's) */
    fm1core_dg_ota_p = NULL;
}
/* ui_info: the page, its tab, the patch (1..8 factory, 9.. user), an upload running */
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u tab %u, patch %u%s", (unsigned)pn.page, (unsigned)pn.tab[pn.page % UI_P_N],
             (unsigned)pn.slot + 1u, wt.busy ? ", a table upload" : "");
}
