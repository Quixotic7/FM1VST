/* SPDX-License-Identifier: GPL-3.0-only */
/* The FractalScope core: FractalScope 3.1 by bitmat1 (https://github.com/bitmat1/FractalScope, the pinned, unmodified
 * submodule cores/FractalScope at v3.1 = c739b81, MPL-2.0: four instruments made of fractals and chaos, one per slot,
 * slots 1-3 three oscillators a voice, slot 4 DRUMS on a fractal and Euclidean sequencer) built as one unit with the
 * fm1-base glue (core-glue/fm1base/README.md). Its repository has no fm1-base of its own (build.sh and
 * docs/DEVELOPING.md clone charlesvestal/fm1-base main into base/, unpinned), so fm1-base is a second submodule,
 * cores/fractalscope-fm1-base = fm1-base @ a2ee947 (main when v3.1 was tagged, 2026-12-11 23:11 UTC), with its own
 * bsp = felucca-bsp @ cd8d138. This unit follows core_starfish.c's fm1-base layer (fm1-base 94bfb85: backup and
 * restore, backup.c, fm1.toml backup = true; the keys' readings, APP_TOUCH) with the app's own SysEx (APP_SYSEX:
 * presets to and from the computer, F0 7D 46 52 .., sysex.c, and the editor web/fractalscope-editor.html) and its
 * 10 kHz tick (APP_TICK_FAST: the MIDI clock out, plat_midi_rt) as core_stack.c has them. The include list follows
 * fm1-base's device unity build (device/unity.c) with the hardware left out; the DSP (fm1.toml "o2": app/dsp/*.c) is
 * its own units, compiled with PLAT_HOST as build.py's host and browser builds compile them. app.c is compiled on the
 * device's paths (PLAT_HOST off: the intro at power-on, plat_ticks24's seeds); only app_expect (host.c) is host-only.
 *
 * Version: build.py --release 3.1: APP_VERSION "3.1", package identity FM-1_830030100 (core_fractalscope.cmake).
 *
 * Left out, as in every core: the splash (APP_SPLASH: plat_glue.h starts the UI at power-on, and the app's intro runs
 * from app_ui_init), USB audio in and out, the radio (radio_none.c), the battery (APP_BATTERY_RAW: plat_fm1.c's
 * readings of the core's HAL), the debug stats (fm1.toml debug_stats: device-only, FM1B_DBGSTATS 0), the MIDI stamps
 * (midi_stamp) and audio_ahead (device-only build flags). fm1.toml headphones = true: FM1B_HEADPHONES 0, no jack here.
 * APP_OVERLOAD (app_overload: shed a voice past 90 % of a block) is never called: simulated time has no overload.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (device/main_fm1.c fm1_main) lets go a stream the app
 * left open (plat_sysex_hold), then gives each SysEx frame to the screen reader (announce.c, 7D 53 52), the log
 * readout (7D 4C 47: "no crash recorded", then "end"), the remote control (7D 4C 43) and the app (app_sysex,
 * 7D 46 52), then runs ota_service (the M-UPGRADE handshake) at a frame none took and hands the frames in the update's
 * framing to usb_cmd: backup (0x42) and restore (0x41) of the settings and the banks (backup.c), on the service's
 * coroutine (FM1CORE_PL_SX_CORO) as a restore waits for the host and for SEL. The update key F0 22 24 35 7F F7 and
 * UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h). */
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
#error "APP_VERSION: the release build's (core_fractalscope.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_fractalscope.cmake)"
#endif
#define FM1B_BACKUP 1                     /* fm1.toml backup = true (build.py opt_flags) */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1B_MIRROR 0                     /* (fm1.toml mirror = true: not built, above) */
#define FM1B_HEADPHONES 0                 /* (fm1.toml headphones = true: no jack here, above) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_PL_SX_CORO 1              /* (a restore waits for the host and for SEL: the service's coroutine) */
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
#include "sys_text.c"
#include "storage.c"

/* felucca-bsp's chip/ota.c on the glue's transport (plat_sx.h), with unity.c's hooks on the core's HAL: the device's
 * ms, the wait (the watchdog fed: the coroutine yields), the update's staging area (OTA_AREA; backup.c keeps its
 * journal record there) on the NOR image. The update's own steps (ota_session: its screen, its commit) are never
 * reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/fractalscope-fm1-base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_fsc_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_fsc_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_fsc_ota_in(off, n))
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
#ifdef APP_TICK_FAST
static int usb_midi_rt(uint32_t pkt)      /* (usb.c's: EP1 at once; 1 taken) */
{
    if (!midi_out_room())
        return 0;
    midi_out_event(pkt);
    return 1;
}
#endif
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
/* this fm1-base's backlight (plat_fm1.c plat_backlight): no backlight here; the level is kept, nothing reads it */
static void fm1_lcd_backlight(int on) { (void)on; }
/* this fm1-base's supply reading (plat_fm1.c plat_supply_read, APP_BATTERY_RAW: the chip's P33 registers, read by
 * main_fm1.c's loop): never read here, plat_battery_charging stays -1 (unknown) */
static uint8_t fm1_p33_read(uint32_t reg)
{
    (void)reg;
    return 0;
}
/* app.h FM1B_ERASE_SLICED 1 on this fm1-base (felucca-bsp fm1_flash.h / fm1_flash_slice.h: plat_data_erase_begin /
 * _more step an erase a window a call, suspended between them): one erase of the NOR image, done in the first window
 * (fm1base_hal.h's data_erase too). Nothing waits on it, so the sound goes on (fm1nor_set_stall_ms(0) at boot, as
 * core_a22.c). A program in windows (fl_write_sliced, while USB audio is taken: never here) is fl_write */
typedef struct {
    uint32_t slice_us, windows;
    uint8_t held;
} fls_job_t;
#define FLS_START 0u
#define FLS_RESUME 1u
#define FLS_SUSPENDED 1
#define FLS_SLICES_MAX 200u
#define FLS_SLICE_NOW() 1000u
#define FL_ERASE_HELD() (flash_held++)
static int fl_erase_window(uint32_t off, uint32_t op, fls_job_t *j)
{
    if (op != FLS_START)
        return 0;
    j->windows++;
    return fm1nor_erase(off);
}
static int fl_erase_stepped_end(uint32_t off, const fls_job_t *j)
{
    (void)off;
    (void)j;
    return 0;
}
static int usb_audio_taken(void) { return 0; }
static int fl_write_sliced(uint32_t off, const uint8_t *src, uint32_t n) { return fl_write(off, src, n); }
/* plat_fm1.c's SysEx stream (plat_sysex_begin / put / end, plat_sysex_room) writes USB-MIDI packets into usb.c's
 * SysEx ring: here the managers' out ring (plat_sx.h fm1core_pl_sxo, the same CIN 4..7 packets), read by
 * midi_out_take; the stream holds it (sx_busy) from begin to end */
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
#include "btdev.c"                        /* (APP_BTDEV: the Setup page's Bluetooth devices: no Bluetooth here, none found) */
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
/* main_fm1.c's debug stats (fm1.toml debug_stats: dbgstats.c, snapshots in flash every 5 minutes, device-only): off,
 * as main_fm1.c has them without FM1B_DBGSTATS. app_stats / app_stats_quiet are compiled, unused */
void plat_stats_enable(int on) { (void)on; }
int plat_stats_on(void) { return 0; }
int32_t plat_stack_least_ever(int k)
{
    (void)k;
    return -1;
}
/* the resource region (fm1.toml has none): none */
const uint8_t *plat_res(uint32_t *len)
{
    if (len)
        *len = 0;
    return 0;
}

#ifdef APP_TOUCH
#define PLAT_HOST 1                       /* lib/touch.c's host part: app_host_key / app_host_tick (the readings) */
#include "touch.c"
#undef PLAT_HOST
#endif
#include "app.c"                          /* (the device's paths: PLAT_HOST off; only app_expect is host-only) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", then "end" (FractalScope has no APP_LOG) */
static void fm1core_fsc_log_line(const char *t)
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
static int fm1core_fsc_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_fsc_log_line("no crash recorded");
    fm1core_fsc_log_line("end");
    return 1;
}
/* main_fm1.c usb_cmd: a frame in the update's framing that ota_service did not take: backup and restore (the mirror,
 * the resources, the companion and APP_USB_CMD are not built) */
static void fm1core_fsc_usb_cmd(uint32_t d)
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
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_fsc_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u) || fm1core_pl_sx_is(f, n, 0x46u, 0x52u);
}
/* main_fm1.c fm1_main, each pass: a stream the app left open let go (APP_SYSEX); a frame one service took is done;
 * the updater and usb_cmd only at the frame none took; then a backup streaming */
static void fm1core_fsc_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    plat_sysex_hold();
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_fsc_log_frame(p, n) || fm1core_fb_remote_frame(p, n) ||
            app_sysex(p, n))
            ota_frame_done();
        else
            fm1core_fsc_usb_cmd(ota_service());
    }
    bu_step();
}
#define FM1CORE_PL_SX_ACCEPT fm1core_fsc_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_fsc_sx_service()
#define FM1CORE_PL_SX_WORK() (fm1core_pl_sxi.ready || bu.on)

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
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
/* each device ms after the input: the keys' readings, then app.h APP_TICK_FAST's ten 10 kHz ticks (the MIDI clock
 * out), as main_fm1.c's timer interrupt runs them (in_tick: plat_lock's view, plat_fm1.c). FractalScope has no
 * APP_TICK: its clock runs in the render */
static void fm1core_fsc_tick(void)
{
    int i;
    fm1core_fb_sense_tick();
    in_tick = 1;
    for (i = 0; i < 10; i++)
        app_tick_fast();
    in_tick = 0;
}
#define FM1CORE_PL_TICK_HOOK() fm1core_fsc_tick()
#ifdef APP_KEY_SENSE
/* the keys' velocity and pressure (APP_TOUCH): the panel's key_vel / key_lean become the readings the scan would hand
 * the app, through lib/touch.c's own host model (as core_amb.c) */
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
    fm1nor_set_stall_ms(0);               /* (app.h FM1B_ERASE_SLICED: the sound goes on through each erase) */
    rs_boot();
#ifdef APP_STORE_POOL
    st_pool_boot();                       /* (storage.c's pooled store: not this app's) */
#endif
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the saved settings and Bank X (or the factory's), the engine */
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
/* nothing to force: SAVE writes the presets and the settings are written by app_frame when due, as on the device */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u slot %u preset %u intro %u saver %u", (unsigned)fu.page, (unsigned)ed_slot + 1u,
             (unsigned)slot[ed_slot].preset, (unsigned)intro_on, (unsigned)(saver_is_on() != 0));
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
