/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 Again core: FM-1 Again by PolarPatch (https://github.com/PolarPatch/FM-1-Again, the pinned, unmodified
 * submodule cores/FM-1-Again, tag v1.0.7 = c131a7c: GPL-3.0-only as a whole, with its own submodules base = fm1-base
 * @ 3039770 and base/bsp = felucca-bsp @ fdd709f, MPL-2.0) built as one unit with the fm1-base glue
 * (core-glue/fm1base/README.md): the fm1-base is the a22 core's (core_a22.c), backup, the service's coroutine and the
 * keys' velocity as core_echofield.c. The include list follows fm1-base's device unity build (base/device/unity.c)
 * with the hardware left out; the app (app/app.c with core.c, engine/, dsp/, wave.h, boot.h, net.h, saver.h: one unit,
 * fm1.toml has no "o2") is compiled on the device's paths (PLAT_HOST off), so its MIDI clock runs on plat_ticks24.
 *
 * THE RADIO is not built (radio_none.c: FM1B_BLE 0, so REC's Bluetooth does nothing, as in the firmware's own
 * --no-ble build; btdev.c, APP_BTDEV, finds nothing). The LINK page's Wi-Fi and Ableton Link calls (net.h) are
 * answered below as a unit whose Wi-Fi never comes up: the mode is kept, no address, no peers, no port opened. So
 * Link, the access point and MIDI over Wi-Fi do nothing, and nothing here reaches a network. wifi_own.c and base/link/
 * are not compiled.
 *
 * THE SCREENSAVER'S FILM (fm1.toml resources: app/media/again_saver.bin, concert footage that is not under the GPL) is
 * NOT in this core: on the FM-1 it is no part of the firmware image either (the installer writes it to its own flash
 * region). FM1B_RES is 0, plat_res says none, and the app has no screensaver ("without it, no screensaver", saver.h).
 *
 * MIDI in is stamped where it lands (fm1.toml midi_stamp = true): midi_in_t24, beside usb.c's queue, is filled by
 * plat_glue.h's MIDI hook with the simulated clock.
 *
 * Version (APP_VERSION "1.0.7") and package identity (FELUCCA_ID FM-1_242010007: fm1.toml's id_prefix FM-1_242 + 01 00
 * 07) are build.py --release 1.0.7's, derived by core_fm1again.cmake from its version.
 * Left out, as in every core: the splash (the app's own boot screen, boot.h, is drawn), the screen mirror (fm1.toml
 * mirror: the host shows the screen itself) and USB audio.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): as fm1-base's main loop (base/device/main_fm1.c fm1_main): the screen
 * reader (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", "end"), the remote control (7D 4C
 * 43), then, for a frame none took, ota_service (the M-UPGRADE handshake) and usb_cmd: backup and restore (backup.c:
 * the settings) and the companion services (companion.c: the editor page's parameters, the settings and CHOP's sample
 * as files; the sample is kept in XDATA1 on the NOR image). The service runs on a coroutine, as a restore waits. The
 * update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken. */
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
#error "APP_VERSION: build.py --release's (core_fm1again.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_fm1again.cmake)"
#endif
#define FM1B_BACKUP 1                     /* fm1.toml backup = true (build.py opt_flags) */
#define FM1B_COMPANION 1                  /* fm1.toml companion = true */
#define FM1B_MIDI_STAMP 1                 /* fm1.toml midi_stamp = true */
#define FM1B_MIRROR 0                     /* (fm1.toml mirror = true: not built, above) */
#define FM1B_RES 0                        /* (fm1.toml resources: the film, not built, above) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_PL_SX_CORO 1              /* (a restore waits for the host: the service's coroutine) */
#define FM1CORE_FB_MIRROR_DIM 1           /* (this fm1-base's mirror_leds: the glow's LEDs too; mirror_mid) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool / .ram_text sections) */
#include "plat.h"
#include "app.h"
#ifdef APP_TOUCH
#include "touch.h"
#endif
#include "gfx.c"
#include "fm1b_config.h"
#include "sys_text.c"
#include "storage.c"

/* felucca-bsp's chip/ota.c on the glue's transport (plat_sx.h), with unity.c's hooks on the core's HAL: the device's
 * ms, the wait (the watchdog fed: the coroutine yields), the update's staging area (OTA_AREA; backup.c keeps its
 * journal record there) on the NOR image. The update's own steps (ota_session: its screen, its commit) are never
 * reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/FM-1-Again/base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_ag_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_ag_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_ag_ota_in(off, n))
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

#define ANN_NAME APP_NAME " " APP_VERSION
#include "ann_words.h"
#include "announce.c"
static uint8_t backup_streaming(void);
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), a backup
                                                          * streaming: not sent (unity.c's) */
{
    if (backup_streaming())
        return -1;
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
/* felucca-bsp's usb.c and guard, as plat_fm1.c reads them: the USB link never lost (a host is always there); no
 * guarded PC range to extend; each MIDI packet's landing time beside midi_in_q (FELUCCA_MIDI_STAMP) */
static volatile uint8_t midi_usb_lost;
static void fm1_guard_pc_extend(uint32_t end) { (void)end; }
static uint32_t midi_in_t24[MQ];
/* plat_fm1.c's SysEx stream writes USB-MIDI packets into usb.c's SysEx ring: here the managers' out ring (as
 * core_a22.c) */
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
/* the resource region (res.c, not built): none */
const uint8_t *plat_res(uint32_t *len)
{
    if (len)
        *len = 0;
    return 0;
}

/* Wi-Fi and Ableton Link (device/wifi_own.c, link/: not built), as app/net.h calls them: a radio that never comes up.
 * The mode is kept (net_apply compares it), everything else is off, empty or refused */
static int fm1core_ag_wifi_m = WIFI_MODE_OFF;
void plat_wifi_mode(int mode) { fm1core_ag_wifi_m = mode; }
int plat_wifi_get_mode(void) { return fm1core_ag_wifi_m; }
int plat_wifi_state(void) { return WIFI_OFF; }
const char *plat_wifi_why(void) { return ""; }
uint32_t plat_wifi_addr(void) { return 0; }
int plat_wifi_ap_state(void) { return WIFI_AP_OFF; }
int plat_wifi_ap_name(char *name)
{
    name[0] = 0;
    return 0;
}
int plat_wifi_ap_default_key(char *out)
{
    out[0] = 0;
    return 0;
}
uint32_t plat_wifi_ap_clients(void) { return 0; }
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
void plat_link_enable(int on) { (void)on; }
int plat_link_on(void) { return 0; }
uint32_t plat_link_peers(void) { return 0; }
int32_t plat_link_mpb(void) { return 0; }
int64_t plat_link_beat_at(int64_t us)
{
    (void)us;
    return -1;
}
int64_t plat_link_phase(int64_t ub, int64_t quantum_ub)
{
    int64_t r = quantum_ub > 0 ? ub % quantum_ub : 0;
    return r < 0 ? r + quantum_ub : r;
}
int plat_link_playing(void) { return 0; }
void plat_link_set_tempo(int32_t mpb) { (void)mpb; }
void plat_link_set_playing(int play) { (void)play; }
int64_t plat_link_now(void) { return (int64_t)fm1_ms * 1000; }

#include "backup.c"
/* unity.c's hooks for backup.c (fm1-base's "backup and restore" section, on the core's HAL: the same statements) */
static uint8_t backup_streaming(void) { return bu.on; }
static int rs_fetch(uint32_t addr, uint8_t *dst, uint32_t n) { return ota_read(addr, dst, n); }
static int rs_note(uint32_t addr)                   /* (past the question: no session deadline, 3 tries) */
{
    uint8_t b[8];
    ota_deadline = 0;
    return ota_read(addr, b, 8);
}
static int rs_playing(void) { return app_backup_playing() != 0; }
static void rs_screen(const char *a, const char *b)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    sys_box(0, 92, 240, SYS_S, a, C_WHITE, 1);
    if (b)
        sys_box(0, 124, 240, SYS_S, b, C_HI, 1);
}
static void rs_begin(void)                          /* a backup is coming: patient now (5 s a read, 2 min in all) */
{
    app_panic();
    ota_try_ms = 5000u;
    ota_deadline = ota_now_ms() + 120000u;
}
static void rs_show(uint32_t pct)
{
    char b[8];
    uint32_t i = 0;
    if (pct >= 100u)
        b[i++] = '1';
    if (pct >= 10u)
        b[i++] = (char)('0' + pct / 10u % 10u);
    b[i++] = (char)('0' + pct % 10u);
    b[i++] = '%';
    b[i] = 0;
    if (!pct)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    sys_box(0, 92, 240, SYS_S, "RESTORE", C_WHITE, 1);
    sys_box(0, 124, 240, SYS_S, b, C_HI, 1);
}
static int rs_ask(void)                             /* SEL yes, HOME no; playing or 60 s: no. The hand's buttons only */
{
    uint32_t t0 = fm1_ms, was = plat_buttons() & ~mirror_in_buttons() & ~remote.btn;
    rs_screen("RESTORE FROM USB?", "SEL yes   HOME no");
    sys_box(0, 156, 240, SYS_S, APP_BACKUP_WHAT, C_GRAY, 1);
    ann_say("Restore from USB? It " APP_BACKUP_WHAT ". SEL: yes. HOME: no.", 0, ANN_NOW | ANN_KEEP);
    while (fm1_ms - t0 < 60000u) {
        uint32_t b = plat_buttons() & ~mirror_in_buttons() & ~remote.btn, down = b & ~was;
        fm1_wdt_feed();
        was = b;
        if (down >> B_SEL & 1u)
            return 1;
        if ((down >> B_HOME & 1u) || rs_playing())
            return 0;
    }
    return 0;
}
static void rs_reload(void)
{
    app_panic();
    app_backup_restored();
}
static int rs_rec_erase(void) { return ota_erase(RS_REC); }
static int rs_rec_prog(uint32_t off, const void *src, uint32_t n) { return ota_prog(RS_REC + off, src, n); }
static int rs_rec_read(uint32_t off, void *dst, uint32_t n) { return ota_fread(RS_REC + off, dst, n); }
static int bu_room(void)                            /* the SysEx ring empty: a frame goes in whole (a host is there) */
{
    return !fm1sx_out_queued(&fm1core_pl_sxo);
}
static int bu_send(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
static void bu_flush(void) { app_backup_flush(); }
static void bu_hold(int on) { app_backup_hold(on); }
#include "companion.c"
/* unity.c's hooks for companion.c, on the managers' ring (a host is always there: one connection) */
static int cp_send(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
static int cp_room(uint32_t n)
{
    return !sx_busy && !backup_streaming() && FM1SX_OUT_PKTS - fm1sx_out_queued(&fm1core_pl_sxo) >= (n + 2u) / 3u;
}
static uint32_t cp_link(void) { return 1u; }
static int cp_held(void) { return backup_streaming(); }
#if ST_BOUNCED
static int cp_obj_read(uint32_t obj, uint32_t off, uint8_t *dst, uint32_t n)
{
    if (!flash_ok || obj >= OBJ_NOBJ)
        return -1;
    return st_load_at(obj, off, dst, n);
}
#else
static int cp_obj_read(uint32_t obj, uint32_t off, uint8_t *dst, uint32_t n)
{
    st_hdr_t h;
    if (!flash_ok || obj >= OBJ_NOBJ || st_current(obj, &h) < 0 || off > h.len || n > h.len - off)
        return -1;
    memcpy(dst, st_buf + off, n);
    return 0;
}
#endif
#define PLAT_HOST 1                       /* lib/touch.c's host part: app_host_key / app_host_tick (the readings) */
#include "touch.c"
#undef PLAT_HOST
#include "btdev.c"                        /* (APP_BTDEV: no Bluetooth here, none found) */
#include "app.c"                          /* (the device's paths: PLAT_HOST off) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7, "end" last */
static void fm1core_ag_log_line(const char *t)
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
static int fm1core_ag_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_ag_log_line("no crash recorded");
    fm1core_ag_log_line("end");
    return 1;
}
/* main_fm1.c usb_cmd: a frame in the update's framing that ota_service did not take: backup and restore, then the
 * companion's; the resources' and the mirror's are not built */
static void fm1core_ag_usb_cmd(uint32_t d)
{
    if (d < 7u || ota_dec[2] == 0x11u)
        return;
    if (d == 11u && ota_dec[2] == BU_REQ && bu_rd32(ota_dec + 6) == BU_MAGIC && flash_ok) {
        bu_start(app_backup_playing());   /* a backup to the host: streamed by bu_step, playing on */
        return;
    }
    if (d == 15u && ota_dec[2] == RS_REQ && flash_ok) {   /* a restore from the host */
        uint32_t len = ota_rd32(ota_dec + 6), crc = ota_rd32(ota_dec + 10);
        int begun = 0, rc;
        if (bu.on)
            bu_stop();                    /* (a backup streaming: given up) */
        ota_try_ms = 300u;                /* its head first: a host that does not answer costs a second */
        ota_deadline = ota_now_ms() + 3000u;
        rc = restore_rx(len, crc, &begun);
        ota_try_ms = 5000u;
        ota_deadline = 0;
        if (begun)
            app_ui_init();                /* the screen again (restored: everything reloaded) */
        app_say(rc == RS_E_PLAYING ? "STOP FIRST" : "RESTORE FROM USB",
                !rc ? "RESTORED" : rc == RS_E_PLAYING ? "then restore" : rc == RS_E_NO ? "NOTHING CHANGED" : "NOT RESTORED");
        return;
    }
    (void)comp_cmd(ota_dec, d);           /* the companion services (companion.c); no APP_USB_CMD */
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_ag_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
/* main_fm1.c fm1_main, each pass: a frame one service took is done; a frame none took goes to ota_service and usb_cmd;
 * then the backup streaming and the companion's watched parameters */
static void fm1core_ag_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_ag_log_frame(p, n) || fm1core_fb_remote_frame(p, n))
            ota_frame_done();
        else
            fm1core_ag_usb_cmd(ota_service());
    }
    bu_step();
}
#define FM1CORE_PL_SX_ACCEPT fm1core_ag_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_ag_sx_service()
#define FM1CORE_PL_SX_WORK() (fm1core_pl_sxi.ready || bu.on)

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
static int fm1core_ag_midi_stamp(void)   /* the packet's landing time (it is queued next, or refused) */
{
    midi_in_t24[mi_w % MQ] = fm1_ticks();
    return 0;
}
#define FM1CORE_PL_MIDI_IN_HOOK(pkt) fm1core_ag_midi_stamp()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_fb_sense_tick(void)  /* the keys' readings, while plat_sense is on (the converter is the scan's) */
{
#ifdef APP_KEY_SENSE
    if (fm1_an.con)
        app_host_tick();
#endif
}
#ifdef APP_KEY_SENSE
#define FM1CORE_PL_TICK_HOOK() fm1core_fb_sense_tick()
/* the keys' velocity (APP_TOUCH): the panel's key_vel / key_lean become the readings the scan would hand the app,
 * through lib/touch.c's own host model (as core_amb.c) */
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

static void fm1core_pl_flash_boot(void)  /* fm1_main: a restore's commit cut short by a power loss finished */
{
    rs_boot();
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the engine, the saved settings, CHOP's sample */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block (USB audio full off: no USB audio) */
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
    if (!fm1core_pl_sx_held)
        comp_step();                      /* the companion: what a watched parameter did (main_fm1.c, each pass) */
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
/* nothing to force: only SAVE writes the settings (app.c), as on the device */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u inst %u run %u bd %u dirty %u", (unsigned)set.page, (unsigned)set.inst, (unsigned)ck.run,
             (unsigned)gr.bd, (unsigned)set_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
