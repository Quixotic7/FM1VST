/* SPDX-License-Identifier: GPL-3.0-only */
/* The P-Vox core: P-Vox by Hanz Volt (https://github.com/HanzVolt/P-Vox, the pinned, unmodified submodule cores/P-Vox,
 * its FM-1 build v1.3p-7869-fm1), a Polivoks-style synth (two oscillators, the Polivoks filter, the AMP and FILTER
 * envelopes with their drawings and a live scope, cutoff glide, SUB, PITCH ENV, 63 factory and 10 DARK presets), with
 * the Core2-FxSeq extras: arpeggiator, a 64-step sequencer, drums (synth voices and a sample pool), PAD REC, delay and
 * reverb, on Dinghy's platform.c over Felucca's (the measurement platform, by way of Dinghy), built as its host mode
 * (DINGHY_HOST), as the author's own host build is (tests/host.c, host/Makefile). platform.c then includes
 * "../../tests/host.c", a program (script, WAV, main()): core_pvox.cmake maps that path to pvox_host.c (clang's
 * -ivfsoverlay), whose platform_poll is the coroutine's yield. After core_hv303.c (the same author and platform.c).
 * The family glue (dinghy_pre.h, dinghy_glue.h) runs the main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches
 *   the flash      the device's own layout in the NOR image (pvox_host.c): presets in blobs 5..7, the sequencer and
 *                  drums in blobs 1 / 2, PAD REC in blob 0, the settings sector, written by the app as on the device
 *   SysEx          in: every frame goes to ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity FM-1_7869 (tools/build.py FM1_IDENTITY); out: its replies
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 *
 * THE OUTPUT STAGE is the device ISR's (platform.c fm1_alnk0_irq): the half zeroed, app_audio, the oscilloscope's copy
 * (poli_scope.h poli_scope_capture, before MASTER), then out_mute.h's out_gain_block with MASTER (the glue's, the
 * device's curve). The spectrum footer reads the playing half as the device's main-loop peek does
 * (smk_audio_snap_playing_q15: the last block's left channel, after MASTER), through the hook the author's own host
 * builds use (SMK_SPEC_HOST_FEED, host/Makefile).
 * One core: the device runs the delay, the reverb and the drum voices on core 1 (poli_c2fx.c); its host branch runs
 * each job in line at once, the same code (the wet a half late either way).
 * NOT HERE, as the author's host build leaves them out (DINGHY_HOST): the power-on load screen (poli_boot.c: the
 * ПОЛИВОКС title and the HV logo, the voice, the P-VOX panel splash and its sting; the synth page comes up at once),
 * the flash page's user drum sounds over SysEx (APP_SYSEX pv_usr_sysex, xtra_usr_attach: the factory drum sounds
 * play), the preset-load fade (PV_MUTE: a load is immediate), the block timer, USB audio, the TRS MIDI in, the battery,
 * the rescue and the boot guard. */
#define DINGHY_HOST 1
#include "dinghy_pre.h"
#include "volt.c"
#include "out_mute.h"                     /* (platform.c's device branch: MASTER and the preset-load fade) */
#include "exit_end.h"

/* the ISR: platform.c fm1_alnk0_irq's half (zeroed, app_audio, the scope's copy, MASTER), the clip in out_gain_block */
static int16_t fm1core_pv_spec[128];        /* the last block's left channel after MASTER (the device's playing half) */
static void fm1core_pv_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    if (frames == HALF_FRAMES)
        poli_scope_capture(o);            /* (the device's half is 256 frames: the scope reads 128 of them) */
    out_gain_block(o, 2u * frames, q12);
    for (i = 0; i < 128u && i < frames; i++)
        fm1core_pv_spec[i] = (int16_t)o[2u * i];
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_pv_render((o), (frames), (q12))
int smk_spectrum_host_snap(int16_t *dst, int n)   /* poli_ui.c's SMK_SA_SNAP (SMK_SPEC_HOST_FEED) */
{
    int i;
    if (!dst || n < 1)
        return 0;
    if (n > 128)
        n = 128;
    for (i = 0; i < n; i++)
        dst[i] = fm1core_pv_spec[i];
    return n;
}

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
/* the stores are the NOR image itself (pvox_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the saves are the app's own: SAVE, the sequencer's and PAD REC's) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    poli_nav_view_t v;
    poli_nav_view(&v);
    snprintf(buf, n, "section %d window %d/%d preset mode %d arp/seq %s bpm %d", v.section, v.window + 1, v.nwindows,
             poli_preset_mode(), xtra_running() ? "running" : "stopped", xtra_bpm());
}

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FELUCCA_ID "FM-1_7869"            /* tools/build.py FM1_IDENTITY (the FM-1 build's, every release) */
#define FM1CORE_DG_OTA_C "../../cores/P-Vox/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
