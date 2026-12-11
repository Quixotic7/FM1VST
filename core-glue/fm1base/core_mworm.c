/* SPDX-License-Identifier: GPL-3.0-only */
/* The M-WORM core: M-WORM 1.5.11 by RAWJUNGLE (https://github.com/RAWJUNGLE/M-WORM, the pinned, unmodified submodule
 * cores/M-WORM: GPL-3.0-only, with fm1-base and felucca-bsp vendored under src/fm1-base/ and src/fm1-base/vendor/bsp,
 * MPL-2.0) built with the fm1-base glue (core-glue/fm1base/README.md), from HADAL-1's glue (core_hadal1.c: the nearest
 * fm1-base). The include list follows fm1-base's device unity build (src/fm1-base/device/unity.c) with the hardware
 * left out: plat.h, the app's header, gfx.c, fm1-base's defaults (fm1b_config.h), the platform's screen faces
 * (sys_text.c), the store (storage.c on the NOR image, the app's APP_STORE_MAP: its settings and the panel
 * calibration; the pattern banks, the project, the live mode and the user wavetable M-WORM keeps in the data area
 * itself, plat_data / _write / _erase), the updater's framing (felucca-bsp's chip/ota.c: the M-UPGRADE identity), the
 * screen reader (announce.c), the panel calibration (panel.c), the build with no radio (radio_none.c, fm1.toml
 * ble = false), the device's plat.h implementation (plat_fm1.c), the second core simulated (below) and the app (app.c).
 * The WORM core (div64.c, worm/worm_*.c) is fm1.toml's "o2" units, compiled apart (core_mworm.cmake).
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are the release build's (BUILD_EN.md: build.py mworm, no
 * --release): "DEV" and FM-1_239300 (fm1.toml id_prefix FM-1_2393 + 00), from core_mworm.cmake.
 * THE SECOND CORE (fm1.toml cpu2 = true, FM1B_CPU2): each job runs at once, in order, on the host's one thread, as
 * fm1-base's host simulator runs it (worm_synth.c: the upper voices "on core 2", summed in the one-core order).
 * fm1.toml's USB features, compiled as on the device (FM1B_USB_HOST, FM1B_MSC: app.c's paths) with the host
 * simulator's stand-ins (src/fm1-base/host/plat_host.c), as there is no USB port here:
 *   USB MIDI host (GLO > MIDI)   asking turns it on and it keeps LOOKING (no device ever comes), no messages
 *   USB disk mode (GLO > USB)    the disk is offered and stays WAITING (no computer ever mounts it); leaving it
 *                                flushes and returns, as on the device
 * Left out, as in every core: the splash (APP_SPLASH_RGB: plat_glue.h starts the UI at power-on), the render's own
 * time (simulated time: APP_OVERLOAD's shedding never fires; the BPM page's CPU / XRUN read 0), USB audio in (the
 * OUTPUT modes, APP_USB_MODE: the core's output is the host's audio), the TRS port.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (main_fm1.c fm1_main) gives a SysEx frame to the
 * screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47) and the remote control (7D 4C 43); M-WORM has no
 * app_sysex; then, every pass, ota_service (the M-UPGRADE handshake); usb_cmd has nothing (no backup; the
 * screen mirror, fm1.toml mirror = true since 1.5.11, is USB only and not built here). The
 * log readout says no crash recorded, then "end". The update key and UBOOT's are not taken (plat_sx.h). */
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
#error "APP_VERSION: the release build's (core_mworm.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_mworm.cmake)"
#endif
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true: the second core, simulated (below) */
#define FM1B_USB_HOST 1                   /* fm1.toml usb_host = true (the stand-ins below) */
#define FM1B_MSC 1                        /* fm1.toml msc = true (the stand-ins below) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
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
 * ms, the wait (the watchdog fed: the coroutine yields), the update's staging area (OTA_AREA; backup.c keeps its
 * journal record there) on the NOR image. The update's own steps (ota_session: its screen, its commit) are never
 * reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/M-WORM/src/fm1-base/vendor/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_mw_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_mw_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_mw_ota_in(off, n))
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
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading): not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
static volatile uint8_t midi_usb_lost;   /* (usb.c's: the host's link never drops here; plat_usb_lost says 0) */
static void fm1_guard_pc_extend(uint32_t end) { (void)end; }   /* (the guard's code window, plat_code_window: no meaning here) */
/* fm1.toml usb_host: felucca-bsp's chip/usb_host.c is hardware (not built): the host simulator's view (plat_host.c),
 * asked for it keeps looking, nothing ever connects */
volatile uint32_t fm1_uh_dbg;            /* (usb_host.c's diagnostics word, app.c reads it) */
volatile uint32_t fm1_uh_rx, fm1_uh_raw, fm1_uh_txd, fm1_uh_line;   /* (1.5.11: usb_host.c's other diagnostics words, 0) */
static uint32_t fm1core_mw_uh_on;
static void usb_host_switch(uint32_t on) { fm1core_mw_uh_on = on; }
static int usb_host_active(void) { return fm1core_mw_uh_on != 0; }
static int usb_host_connected(void) { return 0; }
static uint32_t usb_host_message(void) { return USBH_MSG_NONE; }
/* felucca-bsp's breathing plane (this fm1-base's fm1_input.h fm1_led_breath: the LEDs pulsing; plat_lights_breath, OCT-/+
 * and the open page): shown at the steady mid level beside fm1_led_mid (FM1CORE_PL_MID_PLANE below) */
static uint8_t fm1_led_breath[FM1P_NCOL];
#include "plat_fm1.c"
/* fm1.toml msc: device/msc.c is the USB drive (hardware, not built): the host simulator's (plat_host.c), the disk
 * offered and never mounted */
static const plat_disk_t *fm1core_mw_disk;
void plat_disk_mode(const plat_disk_t *d)
{
    if (!d && fm1core_mw_disk && fm1core_mw_disk->flush)
        fm1core_mw_disk->flush();
    fm1core_mw_disk = d;
}
int plat_disk_poll(void) { return fm1core_mw_disk ? PLAT_DISK_WAITING : PLAT_DISK_OFF; }
uint32_t plat_disk_idle_ms(void) { return 0; }
/* the second core (cpu2.c, not built): simulated as fm1-base's host simulator has it (base/host/plat_host.c): a job
 * runs at once, in order, on the one thread; the same sums as the device's split. Never given up */
static int fm1core_mw_cpu2_on;
int plat_cpu2_set(int on) { fm1core_mw_cpu2_on = on; return 0; }
int plat_cpu2_on(void) { return fm1core_mw_cpu2_on; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fm1core_mw_cpu2_on)
        return 0;
    fn(arg);
    return 1;
}
int plat_cpu2_wait(void) { return 0; }
void plat_cpu2_sync(void) {}
int plat_cpu2_busy(void) { return 0; }
int plat_cpu2_gave_up(void) { return 0; }
uint32_t plat_cpu2_bad(void) { return 0; }
int plat_cpu2_barred(void) { return 0; }
uint32_t plat_cpu2_stack(void) { return 0; }
#include "app.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7, "end" last */
static void fm1core_mw_log_line(const char *t)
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
static int fm1core_mw_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_mw_log_line("no crash recorded");
    fm1core_mw_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 */
static int fm1core_mw_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
/* main_fm1.c fm1_main, each pass: a frame one service took is done; a frame none took goes to ota_service (the
 * device runs ota_service every pass; with no frame it has nothing to do) */
static void fm1core_mw_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_mw_log_frame(p, n) || fm1core_fb_remote_frame(p, n))
            ota_frame_done();
        else
            ota_service();                /* (usb_cmd: nothing in this build) */
    }
}
#define FM1CORE_PL_SX_ACCEPT fm1core_mw_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_mw_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_PALETTE APP_PALETTE
static const uint8_t *fm1core_mw_mid_plane(void)   /* the mid plane: plat_lights_mid's, and the breathing LEDs */
{
    static uint8_t m[FM1P_NCOL];
    uint32_t c;
    for (c = 0; c < FM1P_NCOL; c++)
        m[c] = (uint8_t)(fm1_led_mid[c] | fm1_led_breath[c]);
    return m;
}
#define FM1CORE_PL_MID_PLANE fm1core_mw_mid_plane()
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_pl_flash_boot(void)  /* fm1_main: nothing (no backup.c: no restore record) */
{
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* (the engine, the saved project and bank, the second core) */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block, without USB audio */
{
    app_render(lr, n, APP_GAIN(master_pos));   /* (uac_mix.h: nothing more with no computer on USB) */
}
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: MASTER's position 0..4092 */
{
    fm1core_fb_master_adc = knob / 16;
    if (!fm1_an.con)
        fm1_an.master = (uint16_t)fm1core_fb_master_adc;
    master_pos = remote.master >= 0 ? (uint32_t)remote.master : (uint32_t)(knob / 4);
}
static void fm1core_pl_loop(void)        /* main_fm1.c fm1_main, each pass: APP_LOOP (the USB disk's poll) */
{
    ble_poll();
    app_loop();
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
/* the lazy save: M-WORM writes as it goes (SAVE, a bank change); the GLO settings and the live mode's state wait for
 * STOP (worm_ui.c proj_pend / lm, static there) and are written then, as on the device */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)   /* the bank and pattern, playing, the cores */
{
    snprintf(buf, n, "M-WORM bank %d pattern %d run %d cores %d", W.bank + 1, W.slot + 1, W.run, plat_cpu2_on() ? 2 : 1);
}

#include "../plat/plat_glue.h"
/* main_fm1.c's two the app reaches (device path, app.c): HOME + SAVE held 2 s (app.c return_to_update) enters the
 * update mode as the device's enter_uboot does (the core halts, plat_glue.h); the USB recording's counters (none) */
void fm1_enter_uboot(void) { fm1core_pl_uboot("UPDATE MODE"); }
void fm1_uac_stats(uint32_t *und, uint32_t *miss, uint32_t *max_us) { *und = *miss = *max_us = 0; }
void fm1_uac_stats2(uint32_t *ovr, uint32_t *late, uint32_t *stall) { *ovr = *late = *stall = 0; }   /* (1.5.11, main_fm1.c) */
#include "exit_end.h"
