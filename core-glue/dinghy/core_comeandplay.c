/* SPDX-License-Identifier: GPL-3.0-only */
/* The COME AND PLAY core: COME AND PLAY by FranP (https://github.com/FranPeeeee/come-and-play-fm1, the pinned,
 * unmodified submodule cores/come-and-play-fm1), a generative drum machine (six lines from a style and a complexity,
 * 41 kits synthesised by SLOOP's drum engine or sampled, snapshots, a library, four LFOs, live FX) on Dinghy's
 * platform.c over Felucca's, built as its host mode (DINGHY_HOST). platform.c then includes "../../tests/host.c", a
 * program (script, WAV, main()): core_comeandplay.cmake maps that path to comeandplay_host.c (clang's -ivfsoverlay),
 * whose platform_poll is the coroutine's yield. The family glue (dinghy_pre.h, dinghy_glue.h) runs the main loop, as
 * core_conductor.c (the same Dinghy shim):
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches
 *   the flash      the device's own layout in the NOR image (comeandplay_host.c): settings 0xFC000, the blobs
 *                  0xF4000.. (the snapshot bank, the user kits), the eight library slots of four sectors 0x97000..,
 *                  tagged "PLAY" (slots SLOT ^ PLAY); the main loop's own saves when stopped and quiet
 *   MIDI           in: the glue's queue (source 1, USB); clock and transport (F8 FA FB FC) also to MIDI_RT_HOOK as
 *                  they arrive, as usb.c hands them (kit_clock.h's clock lock takes the timing there); out: midi_send
 *   SysEx          in: every frame goes to ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity; out: its replies. The FM-1 Mirror (kit_mirror.h, Patrick F. Kellogg's
 *                  screen_mirror) and the USB backup (kit_backup.h) are built out under DINGHY_HOST (no USB in the
 *                  host: their sends fail, their frame source is a no-op, renamed below so ota.c's is the glue's)
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 * MASTER is the glue's (the device's curve, after app_audio, the block zeroed first). Not here: USB audio, the TRS
 * MIDI in, the battery, the rescue, the boot guard (the device branch's), the link mode's MASTER CC (host branch). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"
#define ota_frame_get fm1core_cap_host_frame_get
#define ota_frame_done fm1core_cap_host_frame_done

#include "comeandplay.c"

#undef ota_frame_get
#undef ota_frame_done
#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the
 * clip */
static void fm1core_cap_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_cap_render((o), (frames), (q12))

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
    if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)
        MIDI_RT_HOOK(st);                 /* (usb.c: the app takes the timing here, the queue only tells it) */
    mq[mq_w % 64u][0] = st;
    mq[mq_w % 64u][1] = d1;
    mq[mq_w % 64u][2] = d2;
    mq[mq_w % 64u][3] = 1u;               /* (USB) */
    mq_w++;
    return 1;
}
/* the stores are the NOR image itself (comeandplay_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the main loop's deferred save is app_main's local state: not reachable;
                                             it writes 2 s after the last change, stopped and quiet) */
}
static void fm1core_dg_info(char *buf, uint32_t n) { snprintf(buf, n, "COME AND PLAY"); }

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FELUCCA_ID "FM-1_950206"          /* tools/build.py --release 2.6: FM-1_95 0X 0Y */
#define FM1CORE_DG_OTA_C "../../cores/come-and-play-fm1/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
