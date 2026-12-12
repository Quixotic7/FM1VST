/* SPDX-License-Identifier: GPL-3.0-only */
/* The Subtract 101 core: Subtract 101 0.1-beta7 by BestChickCorea (https://github.com/BestChickCorea/subtract-101, the
 * pinned, unmodified submodule cores/subtract-101 at tag v0.1-beta7 = 5b322df, MPL-2.0, with its submodules base =
 * fm1-base @ cf3ad9c and base/bsp = felucca-bsp @ eb01a61, MPL-2.0), a subtractive synth with a Learning Hub and an
 * Ear Trainer, built as one unit with the fm1-base glue (core-glue/fm1base/README.md). No stable release on GitHub
 * (every tag a pre-release): pinned the newest tag, the Firmware Hub's 0.1-beta7.
 * Its fm1-base is LOOM-8's (4ac1a16) and 14 commits on (the cards, the companion's parameter hooks, the battery's
 * filter, Wi-Fi; device/plat_fm1.c changed by one line, plat_remote_keys): this unit is the fm1-base unit of
 * swtdr34mz's cores (core-glue/fm1base/swtdr_a_hal.h, copied here and named for this core, not included: the same
 * device files, plat_fm1.c's APP_BATTERY_RAW supply reading and backup.c with fm1.toml backup = true), with no second
 * core (fm1.toml has no cpu2), no lib/touch.c and no app_tick (app.h asks for neither).
 *
 * The include list follows fm1-base's device unity build (device/unity.c) with the hardware left out: plat.h, the
 * app's header, gfx.c, fm1-base's defaults (fm1b_config.h), the platform's screens (sys_text.c), the store (storage.c
 * on the NOR image, the app's APP_STORE_MAP: U01-U64 in two objects, the settings, the panel), the updater's framing
 * (felucca-bsp's chip/ota.c: the M-UPGRADE identity and a restore's pulls), the screen reader (announce.c), the panel
 * calibration (panel.c), the build with no radio (radio_none.c, fm1.toml has no ble), the device's plat.h
 * implementation (plat_fm1.c), backup.c and the app (app.c: the panel, the screens, the lessons, the ear trainer, the
 * rhythm generator, the patches). The app is compiled on the device's paths (PLAT_HOST off); fm1.toml's "o2" units
 * (the engine: app/dsp/sub_patch.c, sub_engine.c, sub_fx.c) are their own units.
 *
 * THE BATTERY (APP_BATTERY_RAW): plat_fm1.c's plat_supply_read takes the chip's P33 power registers twice a second
 * (main_fm1.c), as here: 5 V on the supply (LDO5V_DET) and the charger not running: plat_battery_charging 1. The
 * cell's reading stays unread (plat_battery_raw 0: on USB power).
 *
 * LEFT OUT, as in every core: the splash at boot (plat_glue.h starts the UI at power-on), the render's own time
 * (app_overload, APP_OVERLOAD's voice shedding past 90 %, is never called; plat_cpu_pct and plat_xruns are 0:
 * simulated time), USB audio, the TRS jack.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): main_fm1.c fm1_main gives each SysEx frame to the screen reader
 * (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", then "end") and the remote control
 * (7D 4C 43), else runs ota_service (the M-UPGRADE handshake) and usb_cmd: backup (0x42, streamed by bu_step) and
 * restore (0x41: pulled from the host, then RESTORE FROM USB? on the screen, SEL yes / HOME no) of the U patches and
 * the settings (the site's backup page), on a coroutine (FM1CORE_PL_SX_CORO) that yields where the device feeds its
 * watchdog. The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h).
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.1-beta7's: "0.1-BETA7" and
 * FM-1_101000100 (fm1.toml id_prefix FM-1_101 + 00 01 00); core_subtract101.cmake gives both. */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1B_BACKUP 1                     /* fm1.toml backup = true (build.py opt_flags) */
#define FM1CORE_SWA_OTA_C "../../cores/subtract-101/base/bsp/chip/ota.c"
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
#error "APP_VERSION: build.py --release's (core_<id>.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_<id>.cmake)"
#endif
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#if FM1B_BACKUP
#define FM1CORE_PL_SX_CORO 1              /* (a restore waits for the host and for SEL: the service's coroutine) */
#endif
#define FM1CORE_FB_MIRROR_DIM 1           /* (this fm1-base's mirror_leds: the glow's LEDs too; mirror_mid) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* felucca-bsp's fm1_sys.h fm1_p33_read (the header above): P3_LDO5V_CON (0xA1) bit 5, 5 V present; P3_CHG_CON0 (0x1A)
 * bit 0, the charger, off; P3_CHG_READ (0x19) bit 0, full, no */
static uint8_t fm1_p33_read(uint32_t reg) { return reg == 0xA1u ? 0x20u : 0u; }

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
 * ms, the wait (the watchdog fed), the update's staging area (OTA_AREA; backup.c keeps its journal record there) on
 * the NOR image. The update's own steps (ota_session: its screen, its commit) are never reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include FM1CORE_SWA_OTA_C
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_s101_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_s101_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_s101_ota_in(off, n))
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
#if FM1B_BACKUP
static uint8_t backup_streaming(void);
#endif
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), a backup
                                                          * streaming: not sent (unity.c's) */
{
#if FM1B_BACKUP
    if (backup_streaming())
        return -1;
#endif
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
/* plat_fm1.c's SysEx stream writes USB-MIDI packets into usb.c's SysEx ring: here the managers' out ring (plat_sx.h
 * fm1core_pl_sxo, the same CIN 4..7 packets), read by midi_out_take; the stream holds it (sx_busy) from begin to end */
static uint8_t sx_busy;
#define SXQ FM1SX_OUT_PKTS
#define sx_out_q fm1core_pl_sxo.q
#define so_w fm1core_pl_sxo.w
#define so_r fm1core_pl_sxo.r
#if FM1B_CPU2
#define plat_core fm1core_s101_dev_core    /* (the device's, fm1_cnum: the simulated second core's below) */
#endif
#include "plat_fm1.c"
#if FM1B_CPU2
#undef plat_core
#endif
#undef SXQ
#undef sx_out_q
#undef so_w
#undef so_r

#if FM1B_CPU2
/* the second core, simulated (plat_host.c's): a job runs at once, in order; never given up */
static int fm1core_s101_c2_on, fm1core_s101_c2_in_job;
int plat_cpu2_set(int on)
{
    fm1core_s101_c2_on = on != 0;
    return 0;
}
int plat_cpu2_on(void) { return fm1core_s101_c2_on; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fm1core_s101_c2_on)
        return 0;
    fm1core_s101_c2_in_job = 1;
    fn(arg);
    fm1core_s101_c2_in_job = 0;
    return 1;
}
uint32_t plat_core(void) { return (uint32_t)fm1core_s101_c2_in_job; }
int plat_cpu2_wait(void) { return 0; }
void plat_cpu2_sync(void) {}
int plat_cpu2_busy(void) { return 0; }   /* (a job ran at once) */
int plat_cpu2_gave_up(void) { return 0; }
uint32_t plat_cpu2_bad(void) { return 0; }
int plat_cpu2_barred(void) { return 0; }
uint32_t plat_cpu2_stack(void) { return 0; }
#endif

#if FM1B_BACKUP
#include "backup.c"
/* unity.c's hooks for backup.c (this fm1-base's, on the core's HAL: the same statements) */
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
#endif

#ifdef APP_TOUCH
#define PLAT_HOST 1                       /* lib/touch.c's host part: app_host_key / app_host_tick (the readings) */
#include "touch.c"
#undef PLAT_HOST
#endif
#include "app.c"                          /* (the device's paths: PLAT_HOST off) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", the app's own lines (APP_LOG), "end" last */
static void fm1core_s101_log_line(const char *t)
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
static int fm1core_s101_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_s101_log_line("no crash recorded");
#ifdef APP_LOG
    app_log(fm1core_s101_log_line);
#endif
    fm1core_s101_log_line("end");
    return 1;
}
/* main_fm1.c usb_cmd: a frame in the update's framing that ota_service did not take: backup and restore (the mirror,
 * the companion and APP_USB_CMD are not built) */
static void fm1core_s101_usb_cmd(uint32_t d)
{
#if FM1B_BACKUP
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
    }
#else
    (void)d;
#endif
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_s101_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
/* main_fm1.c fm1_main, each pass: a frame one service took is done; else ota_service and usb_cmd; then the backup
 * streaming */
static void fm1core_s101_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n) && (ann_frame(p, n, fm1_ms) || fm1core_s101_log_frame(p, n) ||
                                  fm1core_fb_remote_frame(p, n)))
        ota_frame_done();
    else
        fm1core_s101_usb_cmd(ota_service());
#if FM1B_BACKUP
    bu_step();
#endif
}
#define FM1CORE_PL_SX_ACCEPT fm1core_s101_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_s101_sx_service()
#if FM1B_BACKUP
#define FM1CORE_PL_SX_WORK() (fm1core_pl_sxi.ready || bu.on)
#endif

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

/* each device ms, after the input: the keys' readings while plat_sense is on (the converter is the scan's:
 * APP_TOUCH), then app_tick (APP_TICK), in the timer interrupt on the device (in_tick: plat_lock's view) */
static void fm1core_s101_tick(void)
{
#ifdef APP_KEY_SENSE
    if (fm1_an.con)
        app_host_tick();
#endif
#ifdef APP_TICK
    in_tick = 1;
    app_tick();
    in_tick = 0;
#endif
}
#define FM1CORE_PL_TICK_HOOK() fm1core_s101_tick()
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
#if FM1B_BACKUP
    rs_boot();
#endif
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* device/main_fm1.c fm1_main */
{
    app_init();                           /* the engine, then the saved state (or the defaults) */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
/* main_fm1.c render_block (no USB audio), in the app's own block (APP_BLOCK: 128 frames): the plat glue's is 256 */
_Static_assert(256u % APP_BLOCK == 0u, "app.h's APP_BLOCK fits the plat glue's block");
static void fm1core_pl_render(int32_t *lr, uint32_t n)
{
    uint32_t k;
    for (k = 0; k < n; k += APP_BLOCK)
        app_render(lr + 2u * k, APP_BLOCK, APP_GAIN(master_pos));
}
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: MASTER's position 0..4092 */
{
    fm1core_fb_master_adc = knob / 16;
    if (!fm1_an.con)
        fm1_an.master = (uint16_t)fm1core_fb_master_adc;
    master_pos = remote.master >= 0 ? (uint32_t)remote.master : (uint32_t)(knob / 4);
}
static void fm1core_pl_loop(void)        /* main_fm1.c: the supply read twice a second, the radio's tasks */
{
#ifdef APP_BATTERY_RAW
    static uint32_t supply_t;
    if (fm1_ms - supply_t >= 500u) {
        plat_supply_read();
        supply_t = fm1_ms;
    }
#endif
    ble_poll();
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

/* nothing lazy to force: app.c writes the U patches and the settings when they are saved (SAVE, the lessons' own) */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "focus %u slot %u saving %u glo %u latch %u", (unsigned)ui.focus, (unsigned)set.slot,
             (unsigned)ui.saving, (unsigned)ui.glo, (unsigned)ui.latch);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
