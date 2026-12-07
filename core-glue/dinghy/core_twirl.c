/* SPDX-License-Identifier: GPL-3.0-only */
/* The Twirl core: Twirl by euskali (https://github.com/euskali/FM1-TWIRL, the pinned, unmodified submodule
 * cores/fm1-twirl), a friendly four-track tracker (drums, bass, lead, keys; patterns chained into a song; eight songs,
 * twenty sounds to shape, lessons and PLAY ALONG) on Dinghy 0.6.1's platform.c over Felucca's, built as its host mode
 * (DINGHY_HOST), as the author's own host build is. platform.c then includes "../../tests/host.c", a program (script,
 * WAV, main()): core_twirl.cmake maps that path to twirl_host.c (clang's -ivfsoverlay), whose platform_poll is the
 * coroutine's yield. The family glue (dinghy_pre.h, dinghy_glue.h) runs the main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches
 *   the flash      the device's own layout in the NOR image (twirl_host.c): the songs in the slots, the prefs in the
 *                  settings, the shaped sounds in blob 0; written when quiet, as on the device
 *   SysEx          in: every frame goes to ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity FM-1_9281 (tools/build.py --release 0.1: FM-1_928 + the minor); out: its replies
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 * MASTER is the glue's (the device's curve, after app_audio, the block zeroed first). The kit's FM-1 Mirror
 * (kit_mirror.h, Patrick F. Kellogg's screen_mirror, MIT) and the backup (kit_backup.h) are compiled in but idle, as in
 * the author's host build: under DINGHY_HOST the mirror's sends return -1 and its frame source is the kit's host
 * no-op (renamed below, so ota.c keeps dinghy_glue.h's), so it never sees a hello and sends nothing; backup_poll
 * returns 0. VIBE LINK (kit_link.h) has no BLE here. Not here: USB audio, the TRS MIDI in, the battery, the rescue,
 * the boot guard (the device branch's). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"
/* the kit's host no-ops for the frames the FM-1 Mirror takes (kit_mirror.h, KIT_HOST_FRAMES): renamed, so they stay
 * idle and dinghy_glue.h's ota_frame_get / ota_frame_done are the ones ota.c uses */
#define ota_frame_get fm1core_twl_host_frame_get
#define ota_frame_done fm1core_twl_host_frame_done

#include "twirl.c"

#undef ota_frame_get
#undef ota_frame_done
#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the
 * clip */
static void fm1core_twl_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_twl_render((o), (frames), (q12))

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
/* the stores are the NOR image itself (twirl_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the deferred song save is the app's own, when it is quiet) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "song %u, tempo %u, pattern %c, %s", (unsigned)prefs.cur + 1u, (unsigned)song.tempo,
             'A' + (int)(ui.pat % NPAT), clk_run ? "playing" : "stopped");
}

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FELUCCA_ID "FM-1_9281"            /* tools/build.py --release 0.1: FM-1_928 + 1 */
#define FM1CORE_DG_OTA_C "../../cores/fm1-twirl/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
