/* SPDX-License-Identifier: GPL-3.0-only */
/* The Saadet core: Saadet 1.1.0 by Kerem Kilic (Ellic Studio) (https://github.com/keremimo/saadet, the pinned,
 * unmodified submodule cores/saadet; MPL-2.0 in its fm1-base build, LICENSING.md), a two-part synthesizer, on fm1-base
 * (Charles Vestal, MPL-2.0) and felucca-bsp at Saadet's pins (tools/build_base.py REV 3c4a57e, BSP_REV 41a6e86): a
 * submodule of its own, cores/saadet-fm1-base. After RemoteFM1IOS's native core of Saadet 0.1.1 (cores/saadet) and
 * core_tekstuur.c (an fm1-base beside its app).
 *
 * The sources are those of Saadet's host simulator (./build.sh --host): the app (platform/app.c, its platform half,
 * PLAT_HOST as there) and the o2 unit platform/instrument.c (saadet_instrument.c), with fm1-base's device files in place
 * of host/plat_host.c, the hardware left out. Saadet's overlay of fm1-base (tools/base_overlay.py) patches USB audio,
 * Bluetooth, the second core, the boot, the LED scan and panel.c's calibration save: hardware paths none of which is
 * compiled here, or done below (the LED planes, the SysEx byte tap).
 *
 * What differs from app.c's host build (its functions renamed below, ours after it):
 *   - the flash: sd_flash / sd_read / sd_erase / sd_write use the core's NOR image (core-glue/common/nor.c), which the
 *     host keeps, at the device's addresses: the user sounds, the favourites, the settings, the last state.
 *   - the LEDs: the lit plane and the three dim planes shown at their PWM duty (sd_core_leds_out).
 *   - sd_sysex_send: into the managers' out ring.
 * The second core: instrument.c's host build renders its half inline (MELODEE_DUAL_CORE 0).
 *
 * PPG: the author's builds have the PPG Wave 2.2's wavetables, envelopes, natural sounds and programs from local images
 * that are never committed (private/ppg; LICENSING.md). Here saadet_ppg.py makes the same headers from the builder's own
 * V3 dump (FM1_PPG_ROM_DIR, core_saadet.cmake); the 100 factory programs are another of PPG's banks than the author's
 * when the folder has only the tape's. All six engines are here: PROPHET, FM6, CZ-1, JUNO-106, HYDRA and PPG.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h), in main_fm1.c's order: the screen reader (7D 53 52), the log readout (7D 4C
 * 47), the remote control (7D 4C 43), the app's own (app_sysex: Saadet Studio's editor protocol 7D 46 4C, device
 * inquiry, native Prophet, Juno-106 and HYDRA messages), then ota_service (the M-UPGRADE identity). Every byte also
 * goes to saadet_sysex_byte as it comes, as Saadet's patched usb.c does (DX7 and CZ-1 banks, longer than a frame).
 * The update key and UBOOT's are not taken. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>                       /* before exit.h: its prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "nor.h"
#include "fifo.h"
#include "ticks.h"
#include "panel.h"
#include "exit.h"
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

#ifndef APP_VERSION
#error "APP_VERSION: build.py --release's (core_saadet.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_saadet.cmake)"
#endif
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup: Saadet's own is in its editor protocol) */
#define FM1B_MIRROR 0
#define FM1B_CPU2 0                       /* (the second core is the app's own, not built) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_PL_SX_CORO 1
#define FM1CORE_FB_MIRROR_DIM 0               /* (this fm1-base's mirror_leds: lit only) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool sections) */
#include "plat.h"
#include "app.h"
#include "gfx.c"
#include "fm1b_config.h"
#include "sys_text.c"
#include "storage.c"

/* felucca-bsp's chip/ota.c on the glue's transport (plat_sx.h), with unity.c's hooks on the core's HAL: the device's
 * ms, the wait (the watchdog fed: the coroutine yields), the update's staging area (OTA_AREA) on the NOR image. The
 * update's own steps (ota_session: its screen, its commit) are never reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/saadet-fm1-base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_sd_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_sd_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_sd_ota_in(off, n))
        return -8;
    return fm1nor_prog_span(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)
{
    (void)step;
    (void)code;
}
static void ota_commit(const uint8_t *parm) { (void)parm; }

/* felucca-bsp's usb.c and guard, as plat_fm1.c reads them: the USB link never lost (a host is always there); no
 * guarded PC range to extend */
static volatile uint8_t midi_usb_lost;
static void fm1_guard_pc_extend(uint32_t end) { (void)end; }
#define ANN_NAME APP_NAME " " APP_VERSION
#include "ann_words.h"
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading): not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
#include "plat_fm1.c"
#include "btdev.c"
/* Saadet's platform half as its host build compiles it; its flash, LED and SysEx functions are replaced below */
#define PLAT_HOST 1
#define sd_flash_ok sd_host_flash_ok
#define sd_flash sd_host_flash
#define sd_read sd_host_read
#define sd_erase sd_host_erase
#define sd_write sd_host_write
#define sd_lights sd_host_lights
#define sd_sysex_send sd_host_sysex_send
#include "app.c"
#undef sd_flash_ok
#undef sd_flash
#undef sd_read
#undef sd_erase
#undef sd_write
#undef sd_lights
#undef sd_sysex_send
#undef PLAT_HOST
#undef __attribute__

int sd_sysex_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }   /* app.c's, on the device */

/* the flash: the NOR image (app.c's data windows, sd_data_ok) */
int sd_flash_ok(void) { return 1; }
const uint8_t *sd_flash(uint32_t off) { return sd_data_ok(off, 1u) ? FL_XIP(off) : 0; }
int sd_read(uint32_t off, void *dst, uint32_t n) { return sd_data_ok(off, n) ? fm1nor_read(off, dst, n) : -1; }
int sd_erase(uint32_t off) { return (off & 4095u) || !sd_data_ok(off, 4096u) ? -1 : fm1nor_erase(off); }
int sd_write(uint32_t off, const void *src, uint32_t n)
{
    return sd_data_ok(off, n) ? fm1nor_prog_span(off, src, n) : -1;
}
/* the LEDs (the device's sd_lights: fm1_led, and the three dim planes and their masks, which the base's overlay of
 * fm1_input.h lights (SD_LED_PLANE) in the scan frames where !(sd_led_phase & mask), the phase moving once a scan
 * frame (~1 ms): a PWM duty of 1 / (mask + 1), 0xFF dark, that the eye sees as a steady level). Here they are kept
 * as they are and drawn as those levels (sd_core_leds_out, as FM1VST's Melodee glue draws the same planes): not
 * gated by a phase moving once a UI frame (15 ms), which lit a 1/4 plane one frame in four, a 1/2 one every other
 * frame: the keys and buttons flickered */
static uint8_t sd_core_dim[3][11], sd_core_mask[3] = {255u, 255u, 255u};
void sd_lights(const uint8_t *bright, const uint8_t *dim, const uint8_t *masks)
{
    uint32_t c, p;
    for (c = 0; c < 11u; c++)
        fm1_led[c] = bright[c];
    for (p = 0; p < 3u; p++) {
        for (c = 0; c < 11u; c++)
            sd_core_dim[p][c] = dim[p * 11u + c];
        sd_core_mask[p] = masks[p];
    }
}
/* plat_glue.h's fm1core_pl_out, its LEDs: fm1_led lit, else the brightest duty holding an LED (the overlay ORs the
 * planes in each scan frame, and the duties nest: the brightest one's frames). fm1-base's own planes too
 * (plat_lights' glow, plat_lights_mid), which Saadet does not use. Saadet has no PLAY green (common/panel.h
 * fm1p_leds_brightest: dark) */
static int sd_core_leds_out(fm1panel_t *p)
{
    const uint8_t *const planes[6] = {fm1_led, sd_core_dim[0], sd_core_dim[1], sd_core_dim[2], fm1_led_mid,
                                      fm1_led_dim};
    const uint8_t levels[6] = {FM1P_LED_LIT, fm1p_duty_level(sd_core_mask[0]), fm1p_duty_level(sd_core_mask[1]),
                               fm1p_duty_level(sd_core_mask[2]), FM1P_LED_MID,
                               (uint8_t)(fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)};
    return fm1p_leds_brightest(p, planes, levels, 6);
}

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7, "end" last */
static void fm1core_sd_log_line(const char *t)
{
    uint8_t f[48];
    uint32_t n = 0;
    f[n++] = 0xF0;
    f[n++] = 0x7D;
    f[n++] = 0x4C;
    f[n++] = 0x47;
    while (*t && n < sizeof f - 1u)
        f[n++] = (uint8_t)(*t++ & 0x7Fu);
    f[n++] = 0xF7;
    fm1core_pl_sx_send(f, n);
}
static int fm1core_sd_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_sd_log_line("no crash recorded");
    fm1core_sd_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 */
/* any frame: usb.c's collector takes every header, and app_sysex reads several makers' (Sequential 01, Roland 41, the
 * universal 7E, its own 7D) */
static int fm1core_sd_sx_accept(const uint8_t *f, uint32_t n)
{
    (void)f;
    return n > 0u;
}
static void fm1core_sd_sx_service(void) /* main_fm1.c fm1_main, each pass */
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_sd_log_frame(p, n) || fm1core_fb_remote_frame(p, n) || app_sysex(p, n))
            ota_frame_done();
        else
            (void)ota_service();          /* the M-UPGRADE handshake; another frame is dropped */
    }
}
#define FM1CORE_PL_SX_ACCEPT fm1core_sd_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_sd_sx_service()
#define FM1CORE_PL_SX_WORK() (fm1core_pl_sxi.ready)
/* every SysEx byte also to the app's own stream parsers (tools/base_overlay.py patch_usb: sysex_byte) */
static int fm1core_sd_sx_pkt(fm1sx_in_t *s, uint32_t pkt)
{
    static const uint8_t len[4] = {3, 1, 2, 3};   /* CIN 4..7 */
    const uint32_t nb = len[pkt & 3u];
    uint32_t i;
    for (i = 0; i < nb; i++)
        saadet_sysex_byte((uint8_t)(pkt >> (8u * (i + 1u))));
    return fm1sx_in_pkt(s, pkt);
}

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)
#define FM1CORE_PL_DIM_ON 1
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's */

int saadet_core_sync(void);               /* saadet_instrument.c: the rest's autosave and the settings, now */

static void fm1core_pl_flash_boot(void) { ota_boot_cleanup(); }
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();
    radio_boot_note();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n) { app_render(lr, n, APP_GAIN(master_pos)); }
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: MASTER's position 0..4092 */
{
    fm1core_fb_master_adc = knob / 16;
    if (!fm1_an.con)
        fm1_an.master = (uint16_t)fm1core_fb_master_adc;
    master_pos = remote.master >= 0 ? (uint32_t)remote.master : (uint32_t)(knob / 4);
}
static void fm1core_pl_loop(void) { ble_poll(); }
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        app_say("UPDATE MODE IN", d);
    } else {
        app_say("UPDATE MODE", "CANCELLED");
    }
}
/* the device saves by itself (sound.c autosave_poll: once at rest, not while playing; persist.c settings_poll):
 * the same now */
static int fm1core_pl_sync(void) { return saadet_core_sync(); }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    int e = -1, all = -1, held = -1;
    saadet_expect("engine", &e);
    saadet_expect("engines", &all);
    saadet_expect("held", &held);
    snprintf(buf, n, "engine %d of %d shown, held %d", e, all, held);
}

/* fm1core_pl_out's LED planes (lit, glow) -> sd_core_leds_out above; its SysEx packets through the byte tap */
#define fm1p_leds_planes(panel_, planes_, levels_, n_, green_) \
    ((void)(planes_), (void)(levels_), (void)(n_), (void)(green_), sd_core_leds_out(panel_))
#define fm1sx_in_pkt(s_, pkt_) fm1core_sd_sx_pkt((s_), (pkt_))
#include "../plat/plat_glue.h"
#undef fm1sx_in_pkt
#undef fm1p_leds_planes
#include "exit_end.h"
