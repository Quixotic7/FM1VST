/* SPDX-License-Identifier: GPL-3.0-only */
/* The DRONE core: DRⓄNE ("DRONE") by PHRAGMENTS (https://github.com/MatejGyarfas/drone-fm1, the pinned,
 * unmodified submodule cores/drone-fm1), a dark ambient drone synthesizer: nine engines (detuned swarms, layers,
 * resonators, a choir, grains cut live from what the others play, and more) into a reverb up to FREEZE; the keys
 * latch. Built on Dinghy 0.6.1 (zvenson), renamed DRONE: platform.c, ota.c, usb.c, gfx.c, lcd.c, store.h and the kit
 * are Dinghy 0.6.1's with DINGHY_HOST spelt DRONE_HOST (store.h's magic "DRNE", platform.c's identity and the LIGHTS
 * backlight), so this is core_dinghyfw.c's shape with the app firmware/src/drone.c. Built as its host mode
 * (DRONE_HOST), as the author's own host build is (not DRONE_PLUGIN: the device's band budget). platform.c then
 * includes "../../tests/host.c", a program (script, WAV, main()): core_drne.cmake maps that path to drne_host.c (clang's
 * -ivfsoverlay), whose platform_poll is the coroutine's yield. The family glue (dinghy_pre.h, dinghy_glue.h) runs the
 * main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches (velocity 100, as on the FM-1 board)
 *   the flash      the device's own layout in the NOR image (drne_host.c): the settings record ("DRNE": the sound and
 *                  the settings, SAVE held), as on the device
 *   SysEx          in: every frame goes to ota.c's ota_service, as the device's platform_poll hands them: the
 *                  M-UPGRADE identity FM-1_9460 (tools/build.py PRODUCT, every release); out: its replies
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys) lit, host_glow dim
 * MASTER is the glue's (the device's curve, after app_audio, the block zeroed first). The kit's FM-1 Mirror
 * (kit_mirror.h, Patrick F. Kellogg's screen_mirror, MIT) and the backup (kit_backup.h) are compiled in but idle, as in
 * the author's host build. Not here: USB audio, the TRS MIDI in, the battery, the rescue, the boot guard (the device
 * branch's), the plugin's plugin/drone_host.c (DRONE_PLUGIN, not defined). */
#define DRONE_HOST 1                      /* (Dinghy's DINGHY_HOST, as DRONE names it) */
#include "dinghy_pre.h"
/* the kit's host no-ops for the frames the FM-1 Mirror takes (kit_mirror.h, KIT_HOST_FRAMES): renamed, so they stay
 * idle and dinghy_glue.h's ota_frame_get / ota_frame_done are the ones ota.c uses */
#define ota_frame_get fm1core_drn_host_frame_get
#define ota_frame_done fm1core_drn_host_frame_done

#include "drone.c"

#undef ota_frame_get
#undef ota_frame_done
#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the
 * clip */
static void fm1core_drn_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_drn_render((o), (frames), (q12))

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
/* the stores are the NOR image itself (drne_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the save is the app's own: SAVE held) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "engine %u, octave %d, channel %u, tempo %u", (unsigned)p_engine + 1u, (int)(int8_t)set.oct,
             (unsigned)set.ch, (unsigned)set.tempo);
}

/* the M-UPGRADE identity: platform.c's platform_poll gives every frame to ota_service */
#define FELUCCA_ID "FM-1_9460"            /* tools/build.py PRODUCT: DRONE's own, the same for every release */
#define FM1CORE_DG_OTA_C "../../cores/drone-fm1/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
