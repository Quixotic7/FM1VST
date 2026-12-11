/* SPDX-License-Identifier: GPL-3.0-only */
/* The Aurora core: AURORA by Andrew D'Amelio (https://github.com/andrewdamelio/aurora-fm1, the pinned, unmodified
 * submodule cores/aurora-fm1), generative ambient that plays by itself: pads through chords and back to a motif,
 * bells, a drone, wind and a huge reverb, under an aurora; the keys play pads, bells or a choir. The app is one file,
 * firmware/src/aurora.c, built on GR!MM's tree: it includes GR!MM's platform.c, dsp.c, hall.c and grimm_choir.h, from
 * GR!MM at the commit its build uses (tools/build_fwsc.sh GRIMM_REF b519acb = GR!MM v2.0.2: the second submodule
 * cores/aurora-fm1-grimm, unmodified). Built as its browser build is (build_web.sh: GRIMM_WEB, platform.c includes
 * GR!MM's firmware/src/fm1_web.c in place of the hardware), natively, as core_grimm.c builds GR!MM 3.0. The family glue
 * (dinghy_pre.h, dinghy_glue.h) runs the main loop as a coroutine; what the shim does its own way:
 *
 *   the yield     fm1_web.c's platform_poll is one device ms (fm1_ms++), then yields to the page (web_yield) once
 *                 its audio ring holds web_want frames: web_want is 0 here, so every poll yields (one pass a tick), and
 *                 web_yield is the coroutine's (fm1core_dg_poll). Its two imports are defined below (their wasm
 *                 import attributes neutralised while the firmware is compiled)
 *   the audio     the shim's own rendering in platform_poll is kept out (web_owed reset each tick): the glue's ISR
 *                 renders app_audio's 256-frame blocks (FM1CORE_DG_RENDER, below). AURORA applies MASTER itself
 *                 (app_audio asks fm1_master: the shim's web_master_q12, set to the device's MASTER curve before each
 *                 block) and writes the DAC's 24-bit words (Q15 << 7): the app's own out_usb16 makes them Q15,
 *                 rounded, as the device's USB audio
 *   the input     into the shim's fm1_in, edges (web_pressed / web_released / web_notes_pressed) and encoder steps
 *   MIDI out      the shim drops it: aurorafm1_hook/analog_tables.h points midi_send at the glue
 *   the flash     the power-on state (SAVE: settings_save, the shim's RAM copy) copied into the NOR image as the
 *                 device's platform.c keeps it (a DNGY record at 0xFC000), read back before the boot. AURORA uses no
 *                 other store (GR!MM's store.c and samples.c are not compiled in)
 *   SysEx         AURORA takes none of its own: every frame goes to ota.c (the M-UPGRADE identity FM-1_9441126,
 *                 tools/build_fwsc.sh AURORA_ID, every version)
 * Not here: SCREEN OFF's backlight, USB audio, the rescue, the boot guard (the shim has neither), and the device's two
 * build-time patches of GR!MM (tools/build_fwsc.sh: the newer flash chip, the newer screen's setup), device only. The
 * .pool section attribute Mach-O rejects: core_aurorafm1.cmake's FLAGS. */
#define GRIMM_WEB 1
#define FELUCCA_ID "FM-1_9441126"         /* tools/build_fwsc.sh AURORA_ID (GR!MM's build.py PRODUCT, patched) */
#include "dinghy_pre.h"

#define import_module(x) unused           /* (fm1_web.c's wasm imports: plain declarations here, defined below) */
#define import_name(x) unused
#include "aurora.c"
#undef import_module
#undef import_name
#include "exit_end.h"

/* platform.c's device layout (its device branch: not compiled here) */
#define FM1CORE_AUR_SETTINGS_AT 0x000FC000u

/* ---- the shim's imports */
uint32_t web_ticks(void) { return fm1t_ticks24(); }
void web_yield(void) { fm1core_dg_poll(); }

/* ---- MIDI out (aurorafm1_hook/analog_tables.h) */
static void fm1core_aur_midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    web_owed = 0;                         /* (the shim's own audio stays unrendered: the glue's ISR renders) */
    web_notes_pressed |= notes & ~web_key_mask;
    web_key_mask = notes;
    web_key_tap = 0;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    web_pressed |= down;
    web_released |= up;
    for (i = 0; i < 7u; i++)
        web_enc_steps[i] += enc[i];
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    const uint32_t lit = id < 14u ? web_led_btn >> id & 1u : id < 41u ? web_led_key >> (id - 14u) & 1u : 0u;
    return lit ? FM1P_LED_LIT : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)   /* fm1_web.c web_midi */
{
    if (mq_w - mq_r >= 64u)
        return 0;
    mq[mq_w % 64u][0] = st;
    mq[mq_w % 64u][1] = d1;
    mq[mq_w % 64u][2] = d2;
    mq_w++;
    return 1;
}
static uint32_t fm1core_aur_set_writes;
static void fm1core_dg_stores_load(void)
{
    uint32_t n = 0;
    web_want = 0;                         /* (every poll yields: one pass a tick) */
    if (!fm1core_dg_sector_read(FM1CORE_AUR_SETTINGS_AT, web_set, sizeof web_set, &n))
        web_set_len = (int32_t)n;         /* (platform.c settings_load: the length must match the app's) */
    else
        web_set_len = -1;
    fm1core_aur_set_writes = web_set_writes;
}
static void fm1core_aur_stores(void)
{
    if (web_set_writes != fm1core_aur_set_writes && web_set_len >= 0) {
        fm1core_aur_set_writes = web_set_writes;
        fm1core_dg_sector_save(FM1CORE_AUR_SETTINGS_AT, web_set, (uint32_t)web_set_len);
    }
}
static void fm1core_dg_stores_poll(void) { fm1core_aur_stores(); }
static int fm1core_dg_sync(void)
{
    fm1core_aur_stores();                 /* (SAVE writes the power-on state at once: nothing deferred) */
    return 1;
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u, scene %d, scale %d, root %d, %s%s", (unsigned)page, (int)g_scene, (int)g_scale,
             (int)g_root, g_run ? "playing" : "waiting", g_freeze ? ", frozen" : "");
}

/* ---- the output stage (dinghy_glue.h FM1CORE_DG_RENDER): MASTER into the app, its 24-bit words as Q15 */
static void fm1core_aur_render(int32_t *o, uint32_t frames, int32_t master_q12)
{
    memset(o, 0, (size_t)frames * 2u * sizeof *o);   /* (fm1_web.c's platform_poll hands app_audio a zeroed block) */
    web_master_q12 = master_q12;
    app_audio(o, frames);
    out_usb16(o, o, 2u * frames);         /* (in place: each word read before it is written) */
}
#define FM1CORE_DG_RENDER(o, n, q12) fm1core_aur_render((o), (n), (q12))

/* the M-UPGRADE identity (FELUCCA_ID above): every frame to ota.c */
#define FM1CORE_DG_OTA_C "../../cores/aurora-fm1-grimm/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#undef NB                                 /* (aurora.c's bell count: dinghy_glue.h has a local of that name) */
#include "dinghy_glue.h"
