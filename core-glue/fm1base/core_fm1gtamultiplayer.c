/* SPDX-License-Identifier: GPL-3.0-only */
/* The fm1gtamultiplayer core: FM1_GTA Multiplayer (https://github.com/mlwilki/FM1_GTA_multiplayer, the pinned,
 * unmodified submodule cores/FM1_GTA_multiplayer, tag v0.2.2 = 7a42822, GPL-3.0-only by its README (no LICENSE file at
 * the tag), with its submodules base = fm1-base @ f4bd9c5 and base/bsp = felucca-bsp @ fdd709f, MPL-2.0) built as one
 * unit with the fm1-base glue (core-glue/fm1base/README.md). mlwilki's "Out on Parole" (src/: the game, FM1_GTA's,
 * ported from shaydex-codes/outonparole) on fm1-base through the app's own bridge of foma's fm1.h (app/fm1.h), app/app.c
 * a unity build of src/*.c plus app/net_mp.h (the multiplayer). This unit is A22's (core_a22.c, fm1-base 3039770; the
 * changes to f4bd9c5 are the device's: main_fm1.c's audio lookahead, the 396 MHz choice, the update's SysEx end, sd.c)
 * without the second core (fm1.toml has no cpu2) and app.c's reaches past plat.h (this app.c has none), with FM-1
 * Again's Wi-Fi stand-ins (core_fm1again.c) and the few more net_mp.h calls. No app SysEx, no lib/touch.c, no o2, no
 * backup.
 *
 * THE RADIO is not built: no Bluetooth (radio_none.c: FM1B_BLE 0; fm1.toml ble = true, ble_stack = "own") and NO Wi-Fi
 * (fm1.toml wifi = true, wifi_stack = "own", wifi_jank = true: device/wifi_own.c and wifi/ are not compiled). net_mp.h's
 * calls are answered below as a unit whose Wi-Fi never comes up: the mode and the JANK group are kept, no address, no
 * network joined or kept, no UDP port opened, nothing sent. So the multiplayer (Home Wi-Fi LAN, MODE JANK, the browser
 * relay) does nothing here and nothing reaches a network: THIS CORE IS THE SINGLE-PLAYER GAME. The Wi-Fi menu (EDIT
 * while paused) is drawn, showing no connection. The release's build.sh patch of base/device/wifi_own.c (the Wi-Fi MAC
 * from the chip's UID) touches a file this core does not build.
 *
 * Version (APP_VERSION "0.2.2") and package identity (FELUCCA_ID FM-1_107000202: fm1.toml's id_prefix FM-1_107 + 00 02
 * 02) are build.py --release 0.2.2's (build.sh --release), derived by core_fm1gtamultiplayer.cmake from its version.
 * Left out, as in every core: the splash, the screen mirror and USB audio (fm1.toml usb_audio_in / out = false).
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (base/device/main_fm1.c fm1_main) gives each SysEx
 * frame to the screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", then "end") and
 * the remote control (7D 4C 43), then runs ota_service (the M-UPGRADE handshake; usb_cmd has nothing in this build:
 * no backup). The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h). */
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
#error "APP_VERSION: build.py --release's (core_fm1gtamultiplayer.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_fm1gtamultiplayer.cmake)"
#endif
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_FB_MIRROR_DIM 1           /* (this fm1-base's mirror_leds: the glow's LEDs too; mirror_mid) */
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
 * ms, the wait (the watchdog fed), the update's staging area (OTA_AREA) on the NOR image. The update's own steps
 * (ota_session: its screen, its commit) are never reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/FM1_GTA_multiplayer/base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_gtm_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_gtm_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_gtm_ota_in(off, n))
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
/* plat_fm1.c's SysEx stream writes USB-MIDI packets into usb.c's SysEx ring: here the managers' out ring (plat_sx.h
 * fm1core_pl_sxo, the same CIN 4..7 packets), read by midi_out_take */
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

/* Wi-Fi (device/wifi_own.c, wifi/: not built), as app/net_mp.h calls it: a radio that never comes up. The mode and the
 * JANK group are kept (net_mp.h reads them back), everything else is off, empty or refused */
static int fm1core_gtm_wifi_m = WIFI_MODE_OFF, fm1core_gtm_wifi_g = 1;
void plat_wifi_mode(int mode) { fm1core_gtm_wifi_m = mode; }
int plat_wifi_get_mode(void) { return fm1core_gtm_wifi_m; }
int plat_wifi_group(void) { return fm1core_gtm_wifi_g; }
void plat_wifi_set_group(int g)
{
    if (g >= 1 && g <= 9)
        fm1core_gtm_wifi_g = g;
}
int plat_wifi_state(void) { return WIFI_OFF; }
int plat_wifi_step(void) { return WIFI_STEP_OFF; }
const char *plat_wifi_why(void) { return ""; }
const char *plat_wifi_ssid(void) { return ""; }
int plat_wifi_rssi(void) { return 0; }
uint32_t plat_wifi_addr(void) { return 0; }
int plat_wifi_saved(int i, char *ssid)
{
    (void)i;
    if (ssid)
        ssid[0] = 0;
    return 0;
}
int plat_wifi_quality(struct plat_wifi_quality *q)
{
    memset(q, 0, sizeof *q);
    return 0;
}
int plat_net_udp_open(uint16_t port, void (*rx)(void *ctx, uint32_t src_ip, uint16_t src_port, const uint8_t *p,
                                                uint32_t n, int64_t at_us), void *ctx)
{
    (void)port, (void)rx, (void)ctx;
    return -1;
}
void plat_net_udp_close(uint16_t port) { (void)port; }
int plat_net_udp_send(uint16_t src_port, uint32_t ip, uint16_t port, const void *p, uint32_t n)
{
    (void)src_port, (void)ip, (void)port, (void)p, (void)n;
    return -1;
}

#include "app.c"                          /* (the device's paths: PLAT_HOST off; src/*.c and net_mp.h in it) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", then "end" */
static void fm1core_gtm_log_line(const char *t)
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
static int fm1core_gtm_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_gtm_log_line("no crash recorded");
    fm1core_gtm_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_gtm_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
/* main_fm1.c fm1_main, each pass: a frame one service took is done; a frame none took goes to ota_service (usb_cmd:
 * nothing in this build) */
static void fm1core_gtm_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_gtm_log_frame(p, n) || fm1core_fb_remote_frame(p, n))
            ota_frame_done();
        else
            ota_service();
    }
}
#define FM1CORE_PL_SX_ACCEPT fm1core_gtm_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_gtm_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_pl_flash_boot(void)  /* fm1_main: nothing (no backup.c: no restore record) */
{
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the game's sound */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();                        /* setup (the saved game, if any), then mp_init: the Wi-Fi asked for */
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block (no USB audio) */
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
/* nothing to force: the game saves at once (src/main.c save_game -> settings_save -> plat_store_save) */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "mode %u ticks %u mp %u", (unsigned)game_mode, (unsigned)game_ticks, (unsigned)mp_mode);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
