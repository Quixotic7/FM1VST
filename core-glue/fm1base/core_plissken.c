/* SPDX-License-Identifier: GPL-3.0-only */
/* The plissken core: Plissken 0.35 by OscarDad (dustekin) and contributors (https://github.com/dustekin/plissken, the
 * pinned, unmodified submodule cores/plissken, tag v0.35 = bc82707, MPL-2.0, with fm1-base and felucca-bsp vendored
 * under base/, MPL-2.0) built as one unit with the fm1-base glue (core-glue/fm1base/README.md), from AMB-1's
 * (core_amb.c: base/ is AMB-1's fm1-base 9bca715 plus the author's plat_audio_status, which plat_fm1.c defines and
 * which stays 0 here: the device's checked audio start never fails). The include list follows fm1-base's device unity
 * build (base/device/unity.c) with the hardware left out: plat.h, the app's header, lib/touch.h, gfx.c, fm1-base's
 * defaults (fm1b_config.h), the store (storage.c on the NOR image, the app's APP_STORE_MAP: the settings, the panel
 * calibration, the Bluetooth stack's address, 16 user sequences and the three built-in ones' copies), the screen
 * reader (announce.c), the panel calibration (panel.c), the build with no radio (radio_none.c; fm1.toml ble = false),
 * the device's plat.h implementation (plat_fm1.c), the key sensing (lib/touch.c: APP_TOUCH, the keys' velocity and
 * pressure) and the app (app.c with its generated samples and pictures and the sequences in dsp/, on the device's
 * paths: PLAT_HOST off, which only drops the host simulator's own counters and test hooks). No o2 unit.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.35's: "0.35" and
 * FM-1_1981003500 (fm1.toml id_prefix FM-1_1981 + 00 35 00), from core_plissken.cmake.
 * The power-on: APP_BOOT's app_boot starts the app's own startup (the splash's scanline sweep, then the warning
 * screen with its portrait), drawn by app_frame; the platform's splash (APP_SPLASH, main_fm1.c's) is left out, as in
 * every core: app_splash is what app_frame calls when the sweep ends.
 * Saving: SAVE writes the settings at once and the sequencer's pages write their slots at once (app.c); nothing waits,
 * so flash_sync has nothing to do.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (base/device/main_fm1.c fm1_main) gives a SysEx frame
 * to the screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47) and the remote control (7D 4C 43, this
 * fm1-base's: no lease); Plissken has no app_sysex (no APP_SYSEX); then ota_service (the M-UPGRADE handshake:
 * felucca-bsp's chip/ota.c through common/sysex_ota.h with the package identity) every pass. The log readout says
 * what an emulated unit has: no crash recorded, then "end". The update key F0 22 24 35 7F F7 and UBOOT's
 * F0 22 24 35 7D F7 are not taken (plat_sx.h). */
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
#error "APP_VERSION: build.py --release's (core_plissken.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_plissken.cmake)"
#endif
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
#include "sys_text.c"                     /* the faces of the platform's own screens (panel.c's, unity.c's) */
#include "storage.c"
/* felucca-bsp's chip/ota.c (the M-UPGRADE identity) on the managers' transport, here where unity.c includes it:
 * plat_fm1.c's host reads (plat_host_read, plat_host_patience) are its ota_read, ota_try_ms, ota_deadline */
#define FM1SX_OTA_C "../../cores/plissken/base/bsp/chip/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
/* felucca-bsp's usb.c and guard, as plat_fm1.c reads them: the USB link never lost (a host is always there); the
 * guard's code window (plat_code_window) has no meaning here */
static volatile uint8_t midi_usb_lost;
static void fm1_guard_pc_extend(uint32_t end) { (void)end; }
#define ANN_NAME APP_NAME " " APP_VERSION
#include "ann_words.h"
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
#include "plat_fm1.c"
#ifdef APP_TOUCH
#define PLAT_HOST 1                       /* lib/touch.c's host part: app_host_key / app_host_tick (the readings) */
#include "touch.c"
#undef PLAT_HOST
#endif
#include "app.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7, "end" last
 * (the device's lines about its supplies' registers, Bluetooth's log and its timer have no counterpart here) */
static void fm1core_pks_log_line(const char *t)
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
static int fm1core_pks_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_pks_log_line("no crash recorded");
    fm1core_pks_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base: no lease) */
static int fm1core_pks_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
static void fm1core_pks_sx_service(void)  /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) && (ann_frame(p, n, fm1_ms) || fm1core_pks_log_frame(p, n) ||
                                                      fm1core_fb_remote_frame(p, n)))
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_pks_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_pks_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_fb_sense_tick(void)  /* the keys' readings, while plat_sense is on (the converter is the scan's) */
{
#ifdef APP_KEY_SENSE
    if (fm1_an.con)
        app_host_tick();
#endif
}
#if defined APP_TICK
#define FM1CORE_PL_TICK_HOOK()                                                                                 \
    do {                                                                                                       \
        fm1core_fb_sense_tick();                                                                               \
        in_tick = 1;                                                                                           \
        app_tick();                       /* 1 kHz, in the timer interrupt on the device */                    \
        in_tick = 0;                                                                                           \
    } while (0)
#elif defined APP_KEY_SENSE
#define FM1CORE_PL_TICK_HOOK() fm1core_fb_sense_tick()
#endif
#ifdef APP_KEY_SENSE
/* the keys' velocity and pressure (an app with APP_TOUCH): the panel's key_vel / key_lean become the readings the
 * scan would hand the app, through lib/touch.c's own host model (app_host_key: a key landing at a velocity, pressed
 * a percentage more; app_host_tick: the samples every 2 ms while plat_sense is on), as fm1-base's host simulator and
 * browser emulator feed them (base/web/emu/emu_web.c web_key) */
extern fm1panel_t fm1core_pl_panel;
static uint8_t fm1core_fb_vel[NKEYS], fm1core_fb_lean[NKEYS];
static void fm1core_fb_keys(uint32_t down, uint32_t up, uint32_t held)
{
    uint32_t k;
    for (k = 0; k < NKEYS; k++) {
        const uint8_t lean = fm1p_lean(&fm1core_pl_panel, k);
        if ((down >> k) & 1u) {
            fm1core_fb_vel[k] = fm1p_vel(&fm1core_pl_panel, k, 100);   /* (none given: 100, the emulator's) */
            fm1core_fb_lean[k] = lean;
            app_host_key(k, fm1core_fb_vel[k], lean);
        } else if ((up >> k) & 1u) {
            app_host_key(k, 0, 0);
        } else if (((held >> k) & 1u) && lean != fm1core_fb_lean[k]) {
            fm1core_fb_lean[k] = lean;
            app_host_key(k, fm1core_fb_vel[k], lean);   /* the lean changed: the same landing, pressed more */
        }
    }
}
#define FM1CORE_PL_KEY_HOOK(down, up, held) fm1core_fb_keys(down, up, held)
#endif

static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the instruments, the samples' tables, the saved settings and sequences */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
    app_boot();                           /* (APP_BOOT) the app's own startup: the splash sweep, then the warning */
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
static void fm1core_pl_loop(void)
{
    ble_poll();
#ifdef APP_LOOP
    app_loop();
#endif
}
/* the countdown: Plissken has no app_say; the platform's own box, as main_fm1.c enter_uboot draws its line (the app
 * repaints its screen in a later frame) */
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[20] = "UPDATE MODE IN 0..";
        d[15] = (char)('0' + left);
        sys_box(0, 110, 240, SYS_S, d, C_WHITE, 1);
    } else {
        sys_box(0, 110, 240, SYS_S, "UPDATE MODE CANCELLED", C_WHITE, 1);
        ui_drawn = 0u;
    }
}
/* nothing waits to be saved: SAVE and the sequencer's pages write at once (above) */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "instrument %u %s play %u groove %u/%u seq %u screen %u tempo %d perf %u save_failed %u",
             (unsigned)selected_instrument, instrument_names[selected_instrument < INSTRUMENTS ? selected_instrument : 0],
             (unsigned)requested_play, (unsigned)groove_active, (unsigned)groove_playing, (unsigned)sequence_playing,
             (unsigned)sequence_screen, (int)requested_tempo, (unsigned)performance_mode, (unsigned)save_failed);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
