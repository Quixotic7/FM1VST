/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM Lab core: FM Lab (https://github.com/jsmith13/fm_lab, the pinned, unmodified submodule cores/fm_lab), a
 * six-operator FM synthesizer built to learn FM on (the DX7 engine of dxsloop, Dexed's msfa in integer C; every
 * parameter under a knob with the sound playing; the algorithm drawn and lit by the sound, envelopes to scale, a
 * spectrum; an arpeggiator and a one-phrase looper) on Dinghy's platform.c over Felucca's, built as its host mode
 * (DINGHY_HOST), as the author's own host build is. platform.c then includes "../../tests/host.c", a program (script,
 * WAV, main()): core_fmlab.cmake maps that path to fmlab_host.c (clang's -ivfsoverlay), whose platform_poll is the
 * coroutine's yield. The family glue (dinghy_pre.h, dinghy_glue.h) runs the main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches
 *   the flash      the device's own layout in the NOR image (fmlab_host.c): the settings record at 0xFC000, the
 *                  eight voice banks at platform.c's BANK_ADDR; written when quiet, as on the device
 *   SysEx          in: every frame goes first to the app's app_sysex (DX7 voice / bank dumps and their requests),
 *                  what it does not take to ota.c's ota_service, as the device's sysex_service does: the M-UPGRADE
 *                  identity FM-1_974 (tools/build.py --release 1.4.0: FM-1_97 + the minor); out: the dumps and replies
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 * The audio: app_audio renders Q23 (the 24-bit DAC's words); MASTER and the clip as the device's fm1_alnk0_irq, then
 * to 16 bits as the author's host does (rounded). One core: the release build gives up to four voices to the second
 * core (FM_CPU1); the host mode renders them all on one (the author's host runners' FM_CPU1=0, the serial path the
 * worker's results are tested against, the same sound). Not here: USB audio, the TRS MIDI in, the battery, the rescue,
 * the boot guard (the device branch's). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"

#include "fmlab.c"

#include "exit_end.h"

/* the ISR: the block zeroed first, app_audio (Q23), then MASTER and the 24-bit clip (platform.c fm1_alnk0_irq), then
 * 16 bits, rounded (tests/host.c) */
static void fm1core_fml_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        v = v > 8388607 ? 8388607 : v < -8388607 ? -8388607 : v;
        v = (v + 128) >> 8;
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_fml_render((o), (frames), (q12))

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
/* the stores are the NOR image itself (fmlab_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the deferred settings save is the app's own: 2 s after, when quiet) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u, %u voices sounding", (unsigned)page, (unsigned)__builtin_popcount(v_lit));
}

/* the M-UPGRADE identity, and the app's SysEx first (platform.c sysex_service: the app gets first refusal) */
#define FELUCCA_ID "FM-1_974"             /* tools/build.py --release 1.4.0: FM-1_97 + 4 */
#define FM1CORE_DG_OTA_C "../../cores/fm_lab/firmware/src/ota.c"
static void fm1core_dg_ota_frame(const uint8_t *p, uint32_t n);
static void fm1core_fml_sysex(const uint8_t *p, uint32_t n)
{
    if (!app_sysex(p, n))
        fm1core_dg_ota_frame(p, n);
}
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_fml_sysex((p), (n))
/* a DX7 32-voice bank dump in is 4104 bytes (the device takes it whole) */
#define FM1CORE_DG_SX_MAX 4200u

#include "dinghy_glue.h"
