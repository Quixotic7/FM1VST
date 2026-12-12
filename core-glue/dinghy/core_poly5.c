/* SPDX-License-Identifier: GPL-3.0-only */
/* The POLY5 core: POLY5 by B. Danos (questron5000) (https://github.com/questron5000/poly5, the pinned, unmodified
 * submodule cores/poly5), five lofi synths in one: each note goes to the next synth (round robin), a random one, all
 * of them or one; 24 factory patches with their own sequences, an arpeggiator, a step sequencer, master effects and
 * tape wow. On Dinghy 0.5 (zvenson), in the repository's dinghy/ folder: platform.c, ota.c, usb.c, gfx.c and store.h
 * are Dinghy's (no OberVave kit yet), the app is dinghy/firmware/src/poly5.c (APP=poly5 ./build.sh). Built as its
 * host mode (DINGHY_HOST), as the author's own host build (tests/run_host.sh) is. platform.c then includes
 * "../../tests/host.c", a program (script, WAV, main()): core_poly5.cmake maps that path to poly5_host.c (clang's
 * -ivfsoverlay), whose platform_poll is the coroutine's yield. The family glue (dinghy_pre.h, dinghy_glue.h) runs the
 * main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches (velocity 100, as on the FM-1 board)
 *   the flash      the device's own layout in the NOR image (poly5_host.c): the settings record ("PLY5": the patch
 *                  and the octave, 2 s after a change when quiet) and the blobs (your 32 patches and their
 *                  sequences), as on the device
 *   SysEx          in: every frame goes to ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity FM-1_9455012 (tools/build.py POLY5_ID, every FM-1 build); out: its replies
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 * MASTER is the glue's (the device's curve, after app_audio, the block zeroed first). As in the author's host build,
 * the device-only parts of poly5.c are left out (#ifndef DINGHY_HOST: the audio-time meter's timer, the USB audio
 * report, the reset before an install). Not here: USB audio, the TRS MIDI in, the battery, the rescue, the boot guard,
 * the web build's web/web.c (DINGHY_WEB, not defined). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"
#include "poly5.c"
#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the
 * clip */
static void fm1core_p5_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_p5_render((o), (frames), (q12))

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
/* the stores are the NOR image itself (poly5_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the settings and the patches are saved by the app itself) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    static const char *const modes[M_N] = {"single", "round robin", "unison", "random"};
    snprintf(buf, n, "patch %u, mode %s, octave %d, sequencer tempo %u", (unsigned)patch_i,
             mode < M_N ? modes[mode] : "?", (int)k_oct, (unsigned)lfo_tempo);
}

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FELUCCA_ID "FM-1_9455012"         /* tools/build.py POLY5_ID: every FM-1 build, dev or release (since 1.4) */
#define FM1CORE_DG_OTA_C "../../cores/poly5/dinghy/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
