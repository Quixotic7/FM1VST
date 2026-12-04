/* SPDX-License-Identifier: GPL-3.0-only */
/* The FLAT-20 core: FLAT-20 (https://github.com/thenewwazoo/FLAT-20, the pinned, unmodified submodule cores/FLAT-20),
 * a circuit-level model of the MS-20 (KORG35 filters solved by Newton's method, the transistor VCA, RC envelopes, a
 * patch panel solved as nets) on Dinghy's platform.c over Felucca's, built as its host mode (DINGHY_HOST). platform.c
 * then includes "../../tests/host.c", a program (script, WAV, main()): core_flat20.cmake maps that path to
 * flat20_host.c (clang's -ivfsoverlay), whose platform_poll is the coroutine's yield. The family glue (dinghy_pre.h,
 * dinghy_glue.h) runs the main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches
 *   the flash      the device's own layout in the NOR image (flat20_host.c): the 26 presets in blob 0, the octave and
 *                  the preset in the settings ("FT21"); SAVE and a change of preset or octave are written 2 s later
 *                  when the sound is quiet, as on the device
 *   SysEx          in: a frame of the panel link (7D 46 32 30 .., ms20_link.h: CABLES from the Mac app) to the app's
 *                  app_sysex first, as the device's platform_poll does (APP_SYSEX), the rest to ota.c's ota_service
 *                  (the M-UPGRADE identity FM-1_1978, tools/build.py: every build); out: the link's STATE and LIVE
 *                  (sysex_send) and ota.c's replies
 *   the audio      app_audio in pieces of 32 frames, as the device's ISR asks for them, each through MASTER and the
 *                  clip (platform.c fm1_alnk0_irq)
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 * Not here: USB audio, the TRS MIDI in, the battery's reading (USB power: the bolt), the rescue, the boot guard (the
 * device branch's). The render's CPU readout (cpu_peak) is the device's own timer: never set in the host mode. */
#define DINGHY_HOST 1
#include "dinghy_pre.h"

#include "flat20.c"

#include "exit_end.h"

/* the ISR (platform.c fm1_alnk0_irq): the half buffer zeroed, then app_audio 32 frames at a time, each piece through
 * MASTER and the clip */
static void fm1core_ft20_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t b, i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    for (b = 0; b < frames; b += 32u) {
        int32_t *q = o + 2u * b;
        const uint32_t k = frames - b < 32u ? frames - b : 32u;
        app_audio(q, k);
        for (i = 0; i < 2u * k; i++) {
            const int32_t v = (int32_t)(((int64_t)q[i] * q12) >> 12);
            q[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
        }
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_ft20_render((o), (frames), (q12))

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
/* the stores are the NOR image itself (flat20_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the deferred saves, set_dirty / bank_dirty, are app_main's locals: not
                                             reachable; they are written 2 s after the change when quiet) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "preset %u %.12s%s, octave %d", (unsigned)set.preset + 1u, patch.name, edited ? "*" : "",
             (int)(int8_t)set.oct);
}

/* the M-UPGRADE identity and the panel link: platform.c's platform_poll gives each frame to the app first
 * (APP_SYSEX), and those it does not keep to ota_service */
#define FELUCCA_ID "FM-1_1978"            /* tools/build.py PRODUCT: FM-1_1978, every build */
#define FM1CORE_DG_OTA_C "../../cores/FLAT-20/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) ((void)(APP_SYSEX((p), (n)) || (fm1core_dg_ota_frame((p), (n)), 0)))

#include "dinghy_glue.h"
