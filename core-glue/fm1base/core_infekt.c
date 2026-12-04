/* SPDX-License-Identifier: GPL-3.0-only */
/* The InfeKt-FM1 core: InfeKt-FM1 1.19.8 by J0KERPACK (https://github.com/j0kerpack/InfeKt-FM1, the pinned, unmodified
 * submodule cores/InfeKt-FM1, GPL-3.0-only; its source in firmware/cleaner/) on the author's modified fm1-base and
 * felucca-bsp (MPL-2.0: the repository's downloads/infekt-fm1-1.19.8-fm1-base-src.tar.gz, unpacked into the build
 * folder by core_infekt.cmake) built as one unit with the fm1-base glue (core-glue/fm1base/README.md). It follows
 * core_vesper.c (VESPER's fm1-base is the nearest to the fork's upstream 4587fda) with the second core simulated as
 * core_chimeravocal.c, btdev.c (APP_BTDEV) and lib/touch.c's host part (APP_TOUCH). The include list is fm1-base's
 * device unity build (base/device/unity.c) with the hardware left out: plat.h, the app's header, lib/touch.h, gfx.c,
 * fm1-base's defaults (fm1b_config.h), the platform's screen faces (sys_text.c), the store (storage.c on the NOR image,
 * the app's APP_STORE_MAP; the six user banks are the app's own bank store, bankstore.c, through plat_data_*), the
 * updater's framing (felucca-bsp's chip/ota.c: the M-UPGRADE identity), the screen reader (announce.c), the panel
 * calibration (panel.c), the build with no radio (radio_none.c), the device's plat.h implementation (plat_fm1.c),
 * btdev.c, lib/touch.c and the app (app.c, which includes ui.c, bankstore.c, waves.c, splash.c, remote.c, patchx.c).
 * The engine (fm1.toml "o2": make_engine.py's output and bench.c) is its own units.
 *
 * The release build's flags (build_multi_ble.sh: the Bluetooth build with two parts) come from core_infekt.cmake:
 * FM1B_BLE and FM1B_BLE_CENTRAL stay 1 so the app is that build's (its GLO pages, its memory plan), but no radio is
 * built: radio_none.c's ble_none.c answers (Bluetooth never ready, no devices found). app.c is compiled with PLAT_HOST,
 * as the author's host simulator (tools/perf/host/mk.sh mble) compiles it: the lent reverb memory and the RAM-code
 * spare are statics, NIGHT's LCD voltages are not sent, the note-start code is not warmed (a flash cache's matter).
 *
 * THE SECOND CORE (fm1.toml cpu2 = true: half the voices): as Chimera Vocal's glue and fm1-base's host simulator run
 * it, a job runs at once, in order, on the host's one thread, plat_core() 1 while it runs; never given up or barred.
 * fm1-base's device half (cpu2.c) is not built; plat_fm1.c's plat_core is renamed away.
 *
 * AUDIO: the device renders APP_BLOCK (128) frames a half; plat_glue.h's block is 256, rendered here as two calls of
 * 128 (fm1core_pl_render), so the sequencer, the MIDI input and the governor run per 128 frames as on the device.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 1.19.8's: "1.19.8" and
 * FM-1_49011908 (fm1.toml id_prefix FM-1_49 + 01 19 08). Left out, as in every core: the splash (APP_SPLASH: the
 * stored boot image or the name; plat_glue.h starts the UI at power-on).
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (base/device/main_fm1.c fm1_main) gives each SysEx
 * frame to the screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", then "end"),
 * the remote control (7D 4C 43) and the app's own (app_sysex: the patch extension 7D 49 58, the remote editor
 * 7D 52 45, the user waves and the boot image 7D 56 46, the bank upload 7D 42 55, a single dump 00 20 33 01 .. 10),
 * then runs ota_service (the M-UPGRADE handshake). The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are
 * not taken (plat_sx.h).
 *
 * Saving: SAVE, the bank pages and the pages' own saves write at once, as on the device; the settings are kept until
 * SAVE (AUTO SAVE OFF); the drum kit is saved a while after its last change (flash_sync saves it now, below). */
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
#error "APP_VERSION: build.py --release's (core_infekt.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_infekt.cmake)"
#endif
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"
#include "infekt_hal.h"                   /* what the fork of fm1-base and felucca-bsp reaches beyond the HAL above */

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool sections) */
#include "plat.h"
#include "app.h"
#include "touch.h"
#include "gfx.c"
#include "fm1b_config.h"
#include "sys_text.c"
#include "storage.c"

/* felucca-bsp's chip/ota.c on the glue's transport (plat_sx.h), with unity.c's hooks on the core's HAL */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_ifk_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_ifk_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_ifk_ota_in(off, n))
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

static volatile uint8_t midi_usb_lost;   /* (usb.c's: the host's link never drops here) */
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
/* plat_fm1.c's SysEx stream (plat_sysex_begin / put / end) writes USB-MIDI packets into usb.c's SysEx ring: here the
 * managers' out ring (plat_sx.h fm1core_pl_sxo, the same CIN 4..7 packets); the stream holds it (sx_busy) */
static uint8_t sx_busy;
#define SXQ FM1SX_OUT_PKTS
#define sx_out_q fm1core_pl_sxo.q
#define so_w fm1core_pl_sxo.w
#define so_r fm1core_pl_sxo.r
#define plat_core fm1core_ifk_dev_core    /* (the device's, fm1_cnum: the simulated second core's below) */
#include "plat_fm1.c"
#undef plat_core
#undef SXQ
#undef sx_out_q
#undef so_w
#undef so_r
#define PLAT_HOST 1                       /* lib/touch.c's host part: app_host_key / app_host_tick (the readings) */
#include "touch.c"
#undef PLAT_HOST
#include "btdev.c"                        /* (APP_BTDEV: GLO's Bluetooth devices; no Bluetooth here, none found) */

/* the second core, simulated (plat_host.c's, as core_chimeravocal.c): a job runs at once, in order; never given up */
static int fm1core_ifk_c2_on, fm1core_ifk_c2_in_job;
int plat_cpu2_set(int on)
{
    fm1core_ifk_c2_on = on != 0;
    return 0;
}
int plat_cpu2_on(void) { return fm1core_ifk_c2_on; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fm1core_ifk_c2_on)
        return 0;
    fm1core_ifk_c2_in_job = 1;
    fn(arg);
    fm1core_ifk_c2_in_job = 0;
    return 1;
}
uint32_t plat_core(void) { return (uint32_t)fm1core_ifk_c2_in_job; }
int plat_cpu2_wait(void) { return 0; }
void plat_cpu2_sync(void) {}
int plat_cpu2_busy(void) { return 0; }   /* (a job ran at once) */
int plat_cpu2_gave_up(void) { return 0; }
uint32_t plat_cpu2_bad(void) { return 0; }
int plat_cpu2_barred(void) { return 0; }
uint32_t plat_cpu2_stack(void) { return 0; }

#define PLAT_HOST 1                       /* app.c as the author's host simulator builds it (above) */
#include "app.c"
#undef PLAT_HOST
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7, "end" last */
static void fm1core_ifk_log_line(const char *t)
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
static int fm1core_ifk_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_ifk_log_line("no crash recorded");
    fm1core_ifk_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 */
/* the app's own frames by their first bytes (app_sysex checks the whole frame) */
static int fm1core_ifk_ours(const uint8_t *f, uint32_t n)
{
    return fm1core_pl_sx_is(f, n, 0x49u, 0x58u) || fm1core_pl_sx_is(f, n, 0x52u, 0x45u) ||
           fm1core_pl_sx_is(f, n, 0x56u, 0x46u) || fm1core_pl_sx_is(f, n, 0x42u, 0x55u) ||
           (n >= 4u && f[0] == 0x00u && f[1] == 0x20u && f[2] == 0x33u && f[3] == 0x01u);
}
static int fm1core_ifk_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u) || fm1core_ifk_ours(f, n);
}
/* main_fm1.c fm1_main, each pass: a frame one service took is done; a frame none took goes to ota_service */
static void fm1core_ifk_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_ifk_log_frame(p, n) || fm1core_fb_remote_frame(p, n) || app_sysex(p, n))
            ota_frame_done();
        else
            ota_service();
    }
}
#define FM1CORE_PL_SX_ACCEPT fm1core_ifk_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_ifk_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

#ifdef APP_KEY_SENSE
static void fm1core_fb_sense_tick(void)  /* the keys' readings, while plat_sense is on (the converter is the scan's);
                                          * the fade group's picture (infekt_hal.h) */
{
    if (fm1_an.con)
        app_host_tick();
    fm1core_ifk_fade_tick();
}
#define FM1CORE_PL_TICK_HOOK() fm1core_fb_sense_tick()
/* the keys' velocity (APP_TOUCH): the panel's key_vel / key_lean become the readings the scan would hand the app,
 * through lib/touch.c's own host model (as core_echofield.c) */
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

static void fm1core_pl_flash_boot(void)  /* fm1_main: nothing (no backup.c: no restore record) */
{
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the engine, the second core, the saved settings, the banks, the waves */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block, a device half (APP_BLOCK) a call */
{
    uint32_t i;
    for (i = 0; i + APP_BLOCK <= n; i += APP_BLOCK)
        app_render(lr + 2u * i, APP_BLOCK, APP_GAIN(master_pos));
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
/* the lazy save now: kit_idle's (the drum kit a while after its last change) without its wait; the beat running:
 * deferred, as the device never writes the flash then (sp_runs). The settings and the patterns wait for SAVE
 * (AUTO SAVE OFF, as shipped), the journal for its own idle moment (app_frame) */
static int fm1core_pl_sync(void)
{
    if (!kv.dirty_t)
        return 1;
    if (sp_runs())
        return 0;
    kit_save();
    return !kv.dirty_t;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %d patch %u unsaved %d", (int)ui.view, (unsigned)set.patch, sv_unsaved());
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
