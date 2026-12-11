/* SPDX-License-Identifier: GPL-3.0-only */
/* The GATOR core: GATOR by ivanvoid (npi3pak) (https://github.com/npi3pak/fm1-gator, the pinned, unmodified submodule
 * cores/fm1-gator, tag v0.6 = 92f923e), a monophonic macro-oscillator on Plaits' DSP (24 models, an 8-slot mod
 * matrix, two LFOs, an envelope, a low-pass gate, DRONE). Its platform is Felucca's, cut down from ORBIT 0.6.0
 * (firmware/sys: fw.c's unity build), with an app API of three calls: app_init, app_frame(input) every 15 ms and
 * app_audio(lr, 256) in the audio ISR. Here it is built as its own host simulator builds it (host/sim.c, FW_HOST):
 * the author's fake FM-1, host/host_hal.h (the ST7789 commands into a frame buffer, the panel, the LEDs, the ADC,
 * the MIDI rings), then firmware/sys's libc.c, lcd.c, gfx.c, input.c and the app (firmware/apps/gator/app.c); the
 * C++ engine (macro.cc, Plaits and stmlib) its own units (core_gator.cmake). The Dinghy family's glue (dinghy_pre.h,
 * dinghy_glue.h) runs the main loop as a coroutine: fm1core_gt_main below is fw.c main.c's fw_main without the
 * hardware (the splash for a second, then app_frame every FW_FRAME_MS, the input read once a frame).
 *
 *   the rate      FW_FS48=0: the firmware's 44.1 kHz build (tools/build.py --fs 44: the codec at 192 MHz / 17 / 256 =
 *                 44117.6 Hz, which Plaits' dsp.h takes as its rate), not the release's 48 kHz: the host plays 44100 Hz,
 *                 so the pitch is the device's (0.7 cent sharp, the 44.1 package's own) and the tables are
 *                 gen_tables.py 44's. The release ships only the 48 kHz package (v0.6: "48 kHz only")
 *   the audio     app_audio's block clipped to 16 bits (audio.c fw_audio_render, before its << 7 into the DAC's word);
 *                 MASTER is the app's own (app_frame: global.volume from the input's master, the ADC through
 *                 input.c's IIR), so no other gain (FM1CORE_DG_RENDER)
 *   the flash     storage.c, the firmware's own A/B records at 0xF7000.. (the bank of 16 presets), over common/nor.c's
 *                 image as flash.c's st_read / st_erase / st_prog (FL_STORE_OK's range)
 *   SysEx         every frame to ota.c's ota_service (the M-UPGRADE identity FM-1_906: tools/build.py --release 0.6),
 *                 as fw_service_usb does; its update steps refused
 *   MIDI          in: USB-MIDI packets into host_hal.h's ring (midi_in_q), cable 0; out: its ring (midi_out_q) drained
 *                 into the glue's queue after each pass
 *   the LEDs      host_leds per id (input.c fw_led_button / fw_led_note_key: 0..13 buttons, 14 + k keys), lit
 * Not here: the UBOOT combo (OCT- + OCT+ held 5 s: fw_uboot_combo jumps to the ROM loader), the rescue, the boot guard,
 * the TRS MIDI in (midi_uart.c), the battery (host_hal.h's ADC reads 700). */
#include "dinghy_pre.h"

#define FW_NAME "GATOR"                    /* firmware/apps/gator/name.txt */
#define FW_VERSION "0.6"                   /* tools/build.py --release 0.6: VERSION, identity FM-1_906 */
#define FELUCCA_ID "FM-1_906"
#define OTA_IDENTITY FELUCCA_ID            /* (flash.c's, without the rescue's FM-1_000) */

#include "host_hal.h"
#include "fw.h"
#include "fw_tables.h"
#include "fw_logo.h"

/* sim.c's and audio.c's statistics: the app reads cpu_q8 (its overload guard and the CPU readout) */
static fw_stats_t fw_stats;

/* the store: storage.c over the NOR image, as flash.c's hooks (FL_STORE_OK: the objects' sectors only) */
#define FM1CORE_GT_ST_LO 0xF7000u
#define FM1CORE_GT_ST_HI (0xF7000u + FW_STORE_SLOTS * 2u * 4096u)
#define FM1CORE_GT_ST_OK(off, n) ((off) >= FM1CORE_GT_ST_LO && (off) + (n) <= FM1CORE_GT_ST_HI)
static int st_read(uint32_t off, void *dst, uint32_t n) { return fm1nor_read(off, dst, n) ? -1 : 0; }
static int st_erase(uint32_t off) { return FM1CORE_GT_ST_OK(off, 4096u) && !fm1nor_erase(off) ? 0 : -8; }
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    return FM1CORE_GT_ST_OK(off, n) && !fm1nor_prog_span(off, src, n) ? 0 : -8;
}

/* libc.c's memset / memcpy / memcmp are the C library's here (its string helpers and rng are the app's) */
#define memset fm1core_gt_libc_memset
#define memcpy fm1core_gt_libc_memcpy
#define memcmp fm1core_gt_libc_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#include "storage.c"
static int fw_store_load(uint32_t slot, void *dst, uint32_t max)   /* flash.c's */
{
    if (slot >= FW_STORE_SLOTS)
        return -1;
    return st_load(slot, dst, max);
}
static int fw_store_save(uint32_t slot, const void *src, uint32_t len)
{
    if (slot >= FW_STORE_SLOTS)
        return -1;
    return st_save(slot, src, len);
}
#include "lcd.c"
#include "gfx.c"
#include "input.c"
#include "app.c"

#include "exit_end.h"

#define fb host_fb                         /* (dinghy_glue.h's name for the frame buffer) */

/* ---- the main loop: main.c's fw_main without the hardware */
#define FM1CORE_GT_FRAME_MS 15u            /* main.c FW_FRAME_MS */
#define FM1CORE_GT_SPLASH_MS 1000u         /* main.c FW_SPLASH_MS */
static volatile uint8_t fm1core_gt_audio_on;
static void platform_poll(void) { fm1core_dg_poll(); }
static void fm1core_gt_splash(void)        /* main.c fw_splash */
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    if (FW_LOGO) {
        draw_logo();
        draw_text_box(0, 1, 236, &FONT_S, FW_VERSION, C_GRAY, 2);
        return;
    }
    draw_text_box(0, 96, 240, &FONT_S, FW_NAME, C_WHITE, 1);
    draw_text_box(0, 120, 240, &FONT_S, FW_VERSION, C_GRAY, 1);
}
static void app_main(void)
{
    fw_input_t in;
    uint32_t t0;
    lcd_init();
    fm1core_gt_splash();
    t0 = fm1_ms;
    app_init();
    fm1core_gt_audio_on = 1;               /* (fw_audio_start, after app_init) */
    while (fm1_ms - t0 < FM1CORE_GT_SPLASH_MS)
        platform_poll();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    for (;;) {
        const uint32_t m = fm1_ms;
        fw_input_read(&in);
        app_frame(&in);
        while (fm1_ms - m < FM1CORE_GT_FRAME_MS)
            platform_poll();
    }
}

/* the ISR's block: audio.c fw_audio_render (the clip to 16 bits; MASTER is the app's) */
static void fm1core_gt_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    (void)q12;
    if (!fm1core_gt_audio_on) {
        memset(o, 0, (size_t)frames * 2u * sizeof *o);
        return;
    }
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++)
        o[i] = o[i] > 32767 ? 32767 : o[i] < -32768 ? -32768 : o[i];
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_gt_render((o), (frames), (q12))

/* ---- the hooks (dinghy_glue.h) */
extern fm1panel_t fm1core_dg_panel;
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    int32_t a = fm1core_dg_panel.master;
    fm1_in.notes_pressed |= notes & ~fm1_in.notes;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    fm1_in.pressed |= down;
    fm1_in.released |= up;
    for (i = 0; i < 7u; i++)
        fm1_in.enc_steps[i] = (int16_t)(fm1_in.enc_steps[i] + enc[i]);
    host_adc_master = a < 0 ? 0 : a > 1023 ? 1023 : a;   /* (the MASTER pot's ADC: input.c's IIR and the app's curve) */
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    return id < 64u && host_leds >> id & 1u ? FM1P_LED_LIT : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    const uint32_t cin = st >= 0xF0u ? 0xFu : (uint32_t)st >> 4;
    if (mi_w - mi_r >= MQ)
        return 0;
    midi_in_q[mi_w % MQ] = cin | (uint32_t)st << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24;
    mi_w++;
    return 1;
}
static void fm1core_dg_stores_load(void) {}   /* (storage.c reads the image itself) */
static void fm1core_dg_stores_poll(void)      /* the MIDI out ring (input.c fw_midi_send) into the glue's queue */
{
    while (mo_r != mo_w)
        fm1core_dg_midi_pkt(midi_out_q[mo_r++ % MQ]);   /* (cable 0: CIN | status | d1 | d2, as usb.c sends it) */
}
static int fm1core_dg_sync(void) { return 1; }   /* (SAVE writes the bank at once: nothing deferred) */
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "preset %u, model %s", (unsigned)bank.current + 1u,
             patch.engine >= 0 && patch.engine < MACRO_ENGINES ? MODEL_NAME[patch.engine] : "?");
}

/* the M-UPGRADE identity: every SysEx frame to ota.c's ota_service (main.c fw_service_usb) */
#define FM1CORE_DG_OTA_C "../../cores/fm1-gator/firmware/sys/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
