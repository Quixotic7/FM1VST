/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 Multiverse cores' launcher unit (core_multiverse1.c, core_multiverse2.c: one each, a module each), after
 * the unit's FELUCCA_ID. FM-1 Multiverse by Matias Gay (https://github.com/matiasg-rgb/fm1-multiverse-combined, the
 * pinned, unmodified submodule cores/fm1-multiverse-combined): several instruments in one firmware, each compiled
 * unchanged from its own standalone tree in instruments/ (a Maradonna / K-Tea fork of Dinghy), over one shared Dinghy /
 * Felucca platform (shared/). At power-on mv/launcher.c draws the picker: a key (1 = the lowest key) starts that
 * instrument; a knob or OCT- / OCT+ moves the cursor and PLAY starts it; untouched for 4 s, the last one used starts.
 * To change, switch off and on (here: restart the core).
 *
 * As tools/build_combo.py builds it: this unit is the launcher (mv/launcher.c with the platform: here its host mode,
 * DINGHY_HOST, whose tests/host.c is multiverse_host.c), and each instrument is its own unit (multiverse_i_<key>.c:
 * mv/mv_wrap.c over that instrument's firmware/src minus the platform files, which come from shared/). The device makes
 * the instruments' platform copies weak (mv/mv_inst_pre.h) so the linker keeps the launcher's; here multiverse_host.c
 * gives the instruments the launcher's state (extern) and its own static functions over it. The family glue
 * (dinghy_pre.h, dinghy_glue.h) runs the launcher's app_main as the main loop:
 *
 *   the input      into fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are switches
 *                  (velocity 100, as on the FM-1 board)
 *   the flash      the device's own layout in the NOR image (multiverse_host.c): the launcher's record, each
 *                  instrument's settings and two patch blobs in its own three sectors
 *   SysEx          in: every frame goes to shared/ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity (FELUCCA_ID, build_combo.py's VOLS); out: its replies
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 *   the output     MASTER is the glue's (the device's curve, after app_audio, the block zeroed first)
 * Not here: USB audio, the TRS MIDI in, the rescue, the boot guard, the SMK-37 board. */
#define DINGHY_HOST 1
#define APP_VER "0.1"                     /* tools/build_combo.py build_app: -DAPP_VER="0.1" */
#include "dinghy_pre.h"
#include "launcher.c"
#include "exit_end.h"

/* MIDI out for every unit (multiverse_host.c midi_send): the glue's queue is this unit's */
void fm1core_mv_midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the clip */
static void fm1core_mv_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_mv_render((o), (frames), (q12))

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
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    return id >= 64u ? FM1P_LED_OFF : host_leds >> id & 1u ? FM1P_LED_LIT : host_glow >> id & 1u ? FM1P_LED_DIM : FM1P_LED_OFF;
}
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
/* the stores are the NOR image itself (multiverse_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the settings and patches are saved by the instrument itself) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    if (mv_run)
        snprintf(buf, n, "%s %s, instrument %u: %s", "FM-1 MULTIVERSE", MV_TITLE, (unsigned)mv_cur + 1u, MV_NAMES[mv_cur]);
    else
        snprintf(buf, n, "%s %s, the picker", "FM-1 MULTIVERSE", MV_TITLE);
}

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FM1CORE_DG_OTA_C "../../cores/fm1-multiverse-combined/shared/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
