/* SPDX-License-Identifier: GPL-3.0-only */
/* The CHOPPAH core: CHOPPAH 1.6 by Laurens Profittlich (https://github.com/profikid/fm1-break-choppah, the pinned,
 * unmodified submodule cores/fm1-break-choppah, MPL-2.0, with its own submodules base = fm1-base @ c8e0599 and
 * base/bsp = felucca-bsp @ 18eadad, MPL-2.0) built with the fm1-base glue (core-glue/fm1base/README.md). The app's
 * hooks follow LOAF BREAKER's glue (core_loafbreaker.c: a fork of CHOPPAH, the same app layout); the fm1-base layer
 * follows MORSE's and SY1's (core_morse.c, core_sy1.c: the same c8e0599 + 18eadad, felucca-bsp's chip/ota.c on its own
 * hooks), without the second core (fm1.toml has no cpu2), without lib/touch.c (no APP_TOUCH) and without backup.c
 * (fm1.toml has no backup). The include list follows fm1-base's device unity build (base/device/unity.c) with the
 * hardware left out: plat.h, the app's header, gfx.c, fm1-base's defaults (fm1b_config.h), the platform's screens in
 * the app's faces (sys_text.c, APP_SYS_TEXT), the store (storage.c on the NOR image, the app's APP_STORE_MAP: settings,
 * panel, Bluetooth, patterns, MATHCORE), the updater's framing (felucca-bsp's chip/ota.c: the M-UPGRADE identity), the
 * screen reader (announce.c), the panel calibration (panel.c), the build with no radio (radio_none.c: fm1.toml ble =
 * true with the own stack is not built, as in every fm1base core), the device's plat.h implementation (plat_fm1.c) and
 * the app (app.c: the break engine's glue, the bank, the pack, the sequencer, then ui/*.c). The engine (fm1.toml "o2":
 * app/dsp/*.c) is its own units.
 *
 * Its numbers (core_choppah.cmake): APP_VERSION "1.6" and FELUCCA_ID FM-1_86010600 (build.sh --release 1.6: fm1.toml
 * id_prefix FM-1_86 + 01 06 00).
 * Left out: the splash (APP_SPLASH: as in every core, plat_glue.h starts the UI at power-on); APP_OVERLOAD (the FX
 * chain sheds slots when the render runs late) has no audio timing on the host and is not called; USB audio in
 * (usb_audio_in: the FM-1 as a recording interface for a computer, nothing the app reads) and the update loader's own
 * screen (app/loader, swapped into felucca-bsp's loader by build.sh: device only).
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (base/device/main_fm1.c fm1_main) gives each SysEx
 * frame to the screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", then "end"), the
 * remote control (7D 4C 43, this fm1-base's: no lease) and the app's own (app_sysex, 7D 43 48: the break manager's
 * pack, INFO / BEGIN / WRITE / END / READ / DELETE into the data area 0x97000 and PLAT_XDATA1, ui/main.c); a frame none
 * took goes to ota_service (the M-UPGRADE handshake; usb_cmd has nothing in this build). The update key
 * F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h).
 *
 * Saving: SAVE (the button lit while something changed) writes the settings, the patterns and MATHCORE's scenes from
 * app_frame, as on the device; there is no lazy save to force. */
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
#error "APP_VERSION: build.py --release's (core_choppah.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_choppah.cmake)"
#endif
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_FB_MIRROR_DIM 1           /* (this fm1-base's mirror_leds: the glow's LEDs too; mirror_mid) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool sections) */
#include "plat.h"
#include "app.h"
#ifdef APP_TOUCH
#include "touch.h"
#endif
#include "gfx.c"
#include "fm1b_config.h"
#include "sys_text.c"                     /* the faces of the platform's own screens (panel.c's): the app's */
#include "storage.c"

/* felucca-bsp's chip/ota.c on the glue's transport (plat_sx.h), with unity.c's hooks on the core's HAL: the device's
 * ms, the wait (the watchdog fed), the update's staging area (OTA_AREA) on the NOR image. The update's own steps
 * (ota_session: its screen, its commit) are never reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/fm1-break-choppah/base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_ch_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_ch_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_ch_ota_in(off, n))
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
/* plat_fm1.c's SysEx stream (plat_sysex_begin / put / end, plat_sysex_room; app_sysex's replies through
 * plat_sysex_send) writes USB-MIDI packets into usb.c's SysEx ring: here the managers' out ring (plat_sx.h
 * fm1core_pl_sxo, the same CIN 4..7 packets), read by midi_out_take; the stream holds it (sx_busy) from begin to end */
static uint8_t sx_busy;
#define SXQ FM1SX_OUT_PKTS
#define sx_out_q fm1core_pl_sxo.q
#define so_w fm1core_pl_sxo.w
#define so_r fm1core_pl_sxo.r
#include "plat_fm1.c"
#undef SXQ
#undef sx_out_q
#undef so_w
#undef so_r

#include "app.c"                          /* (the device's paths: PLAT_HOST off) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", then "end" */
static void fm1core_ch_log_line(const char *t)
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
static int fm1core_ch_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_ch_log_line("no crash recorded");
#ifdef APP_LOG
    app_log(fm1core_ch_log_line);
#endif
    fm1core_ch_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_ch_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u) || fm1core_pl_sx_is(f, n, 0x43u, 0x48u);   /* (the pack: 7D 43 48) */
}
/* main_fm1.c fm1_main, each pass: a frame one service took is done; a frame none took goes to ota_service (usb_cmd:
 * nothing in this build) */
static void fm1core_ch_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_ch_log_frame(p, n) || fm1core_fb_remote_frame(p, n) || app_sysex(p, n))
            ota_frame_done();
        else
            ota_service();
    }
}
#define FM1CORE_PL_SX_ACCEPT fm1core_ch_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_ch_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

/* the 1 kHz tick (APP_TICK: the MIDI clock out on time), in the timer interrupt on the device (main_fm1.c: in_tick
 * around it, plat_fm1.c's MIDI out from it) */
#define FM1CORE_PL_TICK_HOOK()                                                                                 \
    do {                                                                                                       \
        in_tick = 1;                                                                                           \
        app_tick();                                                                                            \
        in_tick = 0;                                                                                           \
    } while (0)

static void fm1core_pl_flash_boot(void)  /* fm1_main: nothing (no backup.c: no restore record) */
{
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the engine, the bank and the pack, then the saved settings (or defaults) */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (GLOBAL's BLUETOOTH; no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block */
{
    app_render(lr, n, APP_GAIN(master_pos));
}
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: MASTER's position 0..4092 */
{
    fm1core_fb_master_adc = knob / 16;
    if (!fm1_an.con)
        fm1_an.master = (uint16_t)fm1core_fb_master_adc;
    master_pos = remote.master >= 0 ? (uint32_t)remote.master : (uint32_t)(knob / 4);
}
static void fm1core_pl_loop(void)
{
    ble_poll();
    app_loop();                           /* APP_LOOP: MIDI in (the clock, notes) */
}
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        app_say("UPDATE MODE IN", d);
    } else {
        app_say("UPDATE MODE", "CANCELLED");
    }
}
/* nothing to force: SAVE writes from app_frame, as on the device (no lazy save) */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u fx %u gpage %u dirty %u demo %u", (unsigned)ui.page, (unsigned)ui.fx_focus,
             (unsigned)ui.gpage, (unsigned)set_dirty, (unsigned)demo.on);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
