/* SPDX-License-Identifier: GPL-3.0-only */
/* The BAP-1 core: BAP-1 1.0.15 by s1nka (https://github.com/Sinka48/BAP-1, the pinned, unmodified submodule
 * cores/BAP-1 at tag v1.0.15 = 1964da7, GPL-3.0-only, with its submodules base = fm1-base @ 3ae2a65 and base/bsp =
 * felucca-bsp), a boom bap fork of HYP-1 (RedtailWorks), itself a fork of AMB-1, on the same fm1-base as AMB-1: built
 * as one unit with the fm1-base glue (core-glue/fm1base/README.md), from AMB-1's glue. The include list follows
 * fm1-base's device unity build (base/device/unity.c) with the hardware left out, as fm1-base's own host simulator
 * (base/host/plat_host.c) does: plat.h, the app's header, gfx.c, fm1-base's defaults (fm1b_config.h), the store
 * (base/device/storage.c on the NOR image, the app's APP_STORE_MAP), the screen reader (announce.c, nobody listening),
 * the panel calibration (panel.c), the build with no radio (radio_none.c), the device's plat.h implementation
 * (base/device/plat_fm1.c) and the app (app.c: the project, the UI, the runner). The engine (app/dsp/amb.c, with the
 * drums', instruments' and patterns' tables it includes) is its own unit (bap1_amb.c). The shared core is the plat
 * family's (core-glue/plat/plat_glue.h). The power-on seed is app.c's device plat_seed (MASTER and the timer, as the
 * ABI gives them). Its version is a build-time define (APP_VERSION): the release's (core_bap1.cmake). Left out:
 * USB audio in (fm1.toml usb_audio_in; no USB audio in a core).
 *
 * THE MANAGERS (research/managers-2026-10-19/MANAGERS.md; core-glue/plat/plat_sx.h): BAP-1's page is fm1-base's
 * installer (base/web/installer.html): it finds the unit by the M-UPGRADE identity, and its crash report asks the
 * firmware's log readout (F0 7D 4C 47 F7, "LG"); a screen reader talks to announce.c (7D 53 52). The device's main
 * loop (base/device/main_fm1.c fm1_main) gives each frame to the screen reader, the log readout and the remote
 * control, then runs ota_service (the M-UPGRADE handshake: felucca-bsp's chip/ota.c, compiled here through
 * common/sysex_ota.h with the package identity). The log readout is main_fm1.c's (the hardware's: its crash record,
 * the supplies' registers, Bluetooth's log, the timer's statistics); here it says what an emulated unit has: no
 * crash recorded, then its "end". The remote control (7D 4C 43, tools/fm1_remote.py, not a manager) as main_fm1.c
 * remote_frame (fm1base_remote.h; this fm1-base has no lease: ops 1-4), acked F0 7D 4C 43 op F7.
 * The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): the installer gets the
 * identity, no read requests (it times out), and nothing is written. */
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

#define APP_VERSION FM1CORE_VERSION
#define FELUCCA_ID "FM-1_26010015"       /* the package identity: build.py --release 1.0.15 (fm1.toml id_prefix FM-1_26 + 01 00 15) */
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
#define FM1SX_OTA_C "../../cores/BAP-1/base/bsp/chip/ota.c"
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
static void fm1core_bap1_log_line(const char *t)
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
static int fm1core_bap1_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_bap1_log_line("no crash recorded");
    fm1core_bap1_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base: no lease) */
static int fm1core_bap1_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
static void fm1core_bap1_sx_service(void)  /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) && (ann_frame(p, n, fm1_ms) || fm1core_bap1_log_frame(p, n) ||
                                                      fm1core_fb_remote_frame(p, n)))
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_bap1_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_bap1_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "BAP-1"             /* (app.h APP_NAME is still its parent's "HYP-1"; fm1.toml title) */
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
    app_init();                           /* the app's engine and its saved state (or defaults) */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
#ifdef APP_BOOT
    app_boot();
#endif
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
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        app_say("UPDATE MODE IN", d);
    } else {
        app_say("UPDATE MODE", "CANCELLED");
    }
}
/* the lazy save now, as ui.c does it: the bank is written while stopped (store_now, project_flush); while the music
 * plays only the theme, Tune and MIDI out (project_flush_globals), the pieces deferred */
static int fm1core_pl_sync(void)
{
    if (!project_pending())
        return 1;
    if (en_playing) {
        if (project_pending_globals())
            project_flush_globals();
        return 0;
    }
    project_flush();
    return !project_pending();
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u piece %u '%s' playing %u pending %u", (unsigned)ui.view, (unsigned)proj.piece,
             piece_name(proj.piece), (unsigned)en_playing, (unsigned)project_pending());
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
