/* SPDX-License-Identifier: GPL-3.0-only */
/* The PERILCROSSER core: PERILCROSSER 1.0.0 by PerilCrosser (https://github.com/PerilCrosser/perilcrosser-fm1, the
 * pinned, unmodified submodule cores/perilcrosser-fm1, tag v1.0.0 = 8a0913e, MPL-2.0, with its own submodules base =
 * fm1-base @ b7043f9 and base/bsp = felucca-bsp, MPL-2.0) built with the fm1-base glue (core-glue/fm1base/README.md),
 * from CTL-1's (core_ctl1.c) without lib/touch.c (no APP_TOUCH) and the 1 kHz tick (no APP_TICK). The include list
 * follows fm1-base's device unity build (base/device/unity.c) with the hardware left out: plat.h, the app's header,
 * gfx.c, fm1-base's defaults (fm1b_config.h), the store (storage.c on the NOR image, the app's APP_STORE_MAP: the panel
 * calibration, the Bluetooth stack's address, the settings), the screen reader (announce.c), the panel calibration
 * (panel.c), the build with no radio (radio_none.c), the device's plat.h implementation (plat_fm1.c), the Bluetooth
 * MIDI keyboards' list (lib/btdev.c: APP_BTDEV, over ble_none.c: never any) and the app (app/app.c with the music
 * tables, the staff, the drills, Scale Flow and Chord ID it includes, on the device's paths: PLAT_HOST off, which only
 * drops the host simulator's own commands and checks). The voice (app/voice.c, fm1.toml "o2") is its own unit.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 1.0.0's: "1.0.0" and
 * FM-1_70010000 (fm1.toml id_prefix FM-1_70 + 01 00 00), from core_perilcrosser.cmake.
 * Left out, as in every core: the splash (APP_SPLASH: the owner's compass; plat_glue.h starts the UI at power-on, and
 * app_ui_init, which leaves the boot picture to the platform, paints over nothing), Bluetooth (the release is built
 * with ble and ble_central: here none, so the Bluetooth page's scan finds no keyboard), the render's own time.
 *
 * Saving: SAVE writes the settings at once (app.c set_store, OBJ_SETTINGS); nothing is saved later by itself, so
 * flash_sync has nothing to do.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (base/device/main_fm1.c fm1_main) gives a SysEx frame
 * to the screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47) and the remote control (7D 4C 43, this
 * fm1-base's: no lease); PERILCROSSER has no app_sysex (no APP_SYSEX); then ota_service (the M-UPGRADE handshake:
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
#error "APP_VERSION: build.py --release's (core_perilcrosser.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_perilcrosser.cmake)"
#endif
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
/* (no FM1CORE_FB_MIRROR_DIM: this fm1-base b7043f9 calls mirror_leds with the lit LEDs only, no mirror_mid) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool sections) */
#include "plat.h"
#include "app.h"
#include "gfx.c"
#include "fm1b_config.h"
#include "sys_text.c"                     /* the faces of the platform's own screens (panel.c's, unity.c's) */
#include "storage.c"
/* felucca-bsp's chip/ota.c (the M-UPGRADE identity) on the managers' transport, here where unity.c includes it:
 * plat_fm1.c's host reads (plat_host_read, plat_host_patience) are its ota_read, ota_try_ms, ota_deadline */
#define FM1SX_OTA_C "../../cores/perilcrosser-fm1/base/bsp/chip/ota.c"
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
#include "btdev.c"                        /* (APP_BTDEV: the Bluetooth keyboard page; no Bluetooth here, none found) */
#include "app.c"                          /* (the device's paths: PLAT_HOST off) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7, "end" last */
static void fm1core_pcx_log_line(const char *t)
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
static int fm1core_pcx_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_pcx_log_line("no crash recorded");
    fm1core_pcx_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base: no lease) */
static int fm1core_pcx_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
/* main_fm1.c fm1_main, each pass: the screen reader, the log readout, the remote control (a frame one of them took is
 * done); then ota_service (the M-UPGRADE handshake; other SysEx is dropped; the update key's ota_req: not taken) */
static void fm1core_pcx_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) &&
        (ann_frame(p, n, fm1_ms) || fm1core_pcx_log_frame(p, n) || fm1core_fb_remote_frame(p, n)))
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();
}
#define FM1CORE_PL_SX_ACCEPT fm1core_pcx_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_pcx_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level (the hint keys) */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the score's tables, the saved settings (or defaults), the voice */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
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
/* nothing waits to be saved: SAVE writes the settings at once (above) */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "screen %d menu %d kind %d step %d dirty %d chord '%s'", screen, menu_pick, (int)drill.set.kind,
             (int)drill.pos, (int)set_dirty, chord.sym);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
