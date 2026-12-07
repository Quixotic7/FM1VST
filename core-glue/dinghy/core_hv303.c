/* SPDX-License-Identifier: GPL-3.0-only */
/* The HV-303 core: HV-303 90s Acid Dreambox by Hanz Volt (https://github.com/HanzVolt/HV-303, the pinned, unmodified
 * submodule cores/HV-303; its FM-1 tree fm1/), a TB-303 circuit model (ORIGINAL and DEVILFISH) with a 16-pattern
 * sequencer, ACID GEN / EVOLVE, 808 / 909 drums, the GHOST generative pad, delay, reverb, a 10-band EQ, LIVE and RADIO
 * (a show director with a robot DJ), on Dinghy's platform.c over Felucca's (the P-Vox copy, with the mirror and the
 * second core), built as its host mode (DINGHY_HOST), as the author's own host build is (fm1/tests/host.c). platform.c
 * then includes "../../tests/host.c", a program (script, WAV, main()): core_hv303.cmake maps that path to
 * hv303_host.c (clang's -ivfsoverlay), whose platform_poll is the coroutine's yield. The family glue (dinghy_pre.h,
 * dinghy_glue.h) runs the main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches
 *   the flash      the device's own layout in the NOR image (hv303_host.c): blob 2 ("T303"), written by the app's
 *                  SAVE, as on the device
 *   SysEx          in: every frame goes to ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity FM-1_3030 (release.sh: TB303_ID); out: its replies
 *   MIDI clock     F8 / FA / FB / FC / F2 reach tbc_rx from the app's MIDI poll, as in the author's host (no TIMER5)
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 * MASTER is the glue's (the device's curve, after app_audio, the block zeroed first; out_mute.h's fade around a flash
 * write is the device branch's, as in the author's host). One core: the device starts core 1 for the drum lane, the
 * pad and the robot's plate rows (APP_CORE2_BOOT, not under DINGHY_HOST); the host branch runs them on the one core,
 * the same code. The screen mirror (tb303_mirror.c) is compiled in but has no link (hv303_host.c), so it sends
 * nothing. The host-only test hooks (TB_* / RB_* / RADIO_* environment variables, log files) find no environment here.
 * Not here: USB audio, the TRS MIDI in, the battery, the rescue, the boot guard, the block timer (the SETUP page says
 * "(HOST)" for the load, as the author's host does). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"
#include "volt.c"
#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the
 * clip */
static void fm1core_hv_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_hv_render((o), (frames), (q12))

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
/* the stores are the NOR image itself (hv303_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the saves are the app's own: SAVE, RADIO MIX after a show) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "pattern %u, tempo %u, page %u, model %s, %s", (unsigned)tbs.cur_pat + 1u, (unsigned)tb_bpm,
             (unsigned)ui_page, kn[TBK_MODEL] ? "DEVILFISH" : "ORIGINAL", tbs.running ? "playing" : "stopped");
}

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FELUCCA_ID "FM-1_3030"            /* release.sh: FM1_ID (TB303_ID), fm1/tools/build.py PRODUCT */
#define FM1CORE_DG_OTA_C "../../cores/HV-303/fm1/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
