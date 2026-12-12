/* SPDX-License-Identifier: GPL-3.0-only */
/* The Son of Perk core: Son of Perk by ShadyBaklawa (https://github.com/ShadyBaklawa/son-of-perk, the pinned,
 * unmodified submodule cores/son-of-perk), an original 4-voice drum synth with an additive bass, in the workflow of
 * four-voice hybrid drum machines (Erica Synths' Perkons HD-01 named as the inspiration; no code, samples or presets
 * of it). On Dinghy (zvenson) before 0.6: platform.c, ota.c, usb.c, gfx.c and store.h are Dinghy's (no OberVave kit),
 * platform.c adds out_boost (the +6 dB output option); the app is firmware/src/perk.c with its perk_*.c / .h. Built as
 * its host mode (DINGHY_HOST), as the author's own host build (tests/run_host.sh) is. platform.c then includes
 * "../../tests/host.c", a program (script, WAV, main()): core_sonofperk.cmake maps that path to sonofperk_host.c
 * (clang's -ivfsoverlay), whose platform_poll is the coroutine's yield. The family glue (dinghy_pre.h, dinghy_glue.h)
 * runs the main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches (velocity 100, as on the FM-1 board)
 *   the flash      the device's own layout in the NOR image (sonofperk_host.c): the settings record ("PERK"), the
 *                  projects (slots) and your kits (blobs), as on the device
 *   SysEx          in: every frame goes to ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity FM-1_847 (tools/build.py FM1_ID, every FM-1 build); out: its replies
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 *   the output     MASTER is the glue's (the device's curve, after app_audio, the block zeroed first); GLO > SYSTEM >
 *                  OUTPUT +6 dB (out_boost) doubles it before the clip, as the device's ISR shifts the codec's word
 *                  one bit further
 * As in the author's host build, the audio-time meter's timer is left out (#ifndef DINGHY_HOST in perk.c). Not here:
 * USB audio, the TRS MIDI in, the battery, the rescue, the boot guard. */
#define DINGHY_HOST 1
#include "dinghy_pre.h"
#include "perk.c"
#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER (twice
 * that with the +6 dB output, out_boost: the device's ISR shifts the word 8 bits instead of 7) and the clip */
static void fm1core_sop_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    if (out_boost)
        q12 *= 2;
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_sop_render((o), (frames), (q12))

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
/* the stores are the NOR image itself (sonofperk_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the settings, projects and kits are saved by the app itself) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "project %u, track %u, tempo %u.%u, %s%s", (unsigned)set.slot + 1u, (unsigned)sel_trk + 1u,
             (unsigned)(tempo_x10 / 10u), (unsigned)(tempo_x10 % 10u), playing ? "playing" : "stopped",
             out_boost ? ", output +6 dB" : "");
}

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FELUCCA_ID "FM-1_847"             /* tools/build.py FM1_ID: one identity for every FM-1 build */
#define FM1CORE_DG_OTA_C "../../cores/son-of-perk/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
