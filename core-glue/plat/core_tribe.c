/* SPDX-License-Identifier: GPL-3.0-only */
/* The TRIBE core: TRIBE (https://github.com/apiel/fm1-tribe, the pinned, unmodified submodule cores/fm1-tribe), a
 * ten-track groovebox, a fork of X0X with its own app (firmware/src/tribe/), built as one unit with the plat glue
 * (core-glue/plat/README.md). The include list follows the device's unity build (firmware/src/x0x.c) with the
 * hardware left out, as the firmware's own host simulator (host/tribe_host.c, also its browser emulator's) does:
 * gfx.c, plat.h, Felucca's storage.c (on the NOR image: the settings, the panel calibration), the user sample slots
 * (slots.c, read in place from the image at 0xA0000), the panel calibration (panel.c), the device's plat.h
 * implementation (plat_fm1.c: the clip log in the store window from 0x97000, raw NOR, on the image as on the device)
 * and TRIBE's UI (tribe/draw.c, ui.c). The engines, the mix and the store are their own units, as tools/build.py
 * builds them (O2_UNITS: tribe_*.c wrappers, -O2, no fused multiply-add). X0X's glue (core_x0x.c) is the model for
 * the HAL stand-ins; TRIBE's main loop has none of X0X 1.3's managers (no backup, editor or screen reader: x0x.c does
 * not include them), only ota.c's M-UPGRADE identity.
 *
 * Left out: USB audio (uac_tap), the TRS jack, the start-up screen (splash_static / splash_squares: the ten squares
 * lit one by one, ~1.2 s; its host and browser builds skip it too), the battery (USB power: plat_battery 4 while
 * configured, as the device says), SAFE MODE. The second core (the 909 / 808 voices handed over) runs its job at once
 * on the one thread, as X0X's core.
 *
 * Its version: tools/build.py --release 0.3-beta (the hub's package FM-1_9000300): identity FM-1_9000300, version
 * "0.3-BETA" (X0X_VERSION; TRIBE's screens do not show it). */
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
#include "exit.h"                         /* exit / atexit -> fm1core_exit / fm1core_atexit (common/exit.h) */
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

#define X0X_HOST 1                        /* the device's .pool section off (plat.h X0X_POOL), the host's string.h */
#define X0X_VERSION "0.3-BETA"            /* build.py --release 0.3-beta: the release upper-cased */
#define FELUCCA_ID "FM-1_9000300"         /* the package identity: tools/build.py --release 0.3-beta (FM-1_9 00 03 00) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool sections, alignment hints) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
#include "storage.c"

/* what plat_fm1.c needs of the HAL beyond the plat family's (core_x0x.c's): the second core runs its job at once, in
 * order (the 909 and 808 render "there": the split path, the same sums), the guards, the crash record, the
 * performance counters, the interrupts' stack; TRIBE's faint key LEDs (fm1_input.h: on every second dim frame) */
static int fm1_c1_on, fm1_c1_gave_up;
static struct {
    uint32_t bad;
} fm1_c1_mb;
static int fm1_cpu1_start(void)
{
    fm1_c1_on = 1;
    return 0;
}
static void fm1_cpu1_hold(void) { fm1_c1_on = 0; }
static int fm1_cpu1_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fm1_c1_on)
        return 0;
    fn(arg);
    return 1;
}
static int fm1_cpu1_wait(void) { return 0; }
#define FM1_GUARD_PC 0u
static int fm1_guard_top_locked(void) { return 0; }
static void fm1_guard_unlock_top(void) {}
static void fm1_guard_lock_top(void) {}
static void fm1_guard_pc_open(void) {}
static void fm1_guard_enable(uint32_t g) { (void)g; }
static int fm1_perf_cycles_run(void) { return 0; }   /* (no CPU cycle counter: plat_cycles is the 24 MHz timer) */
static uint32_t fm1_perf_cycles(void) { return fm1_ticks(); }
static void fm1_perf_stalls(uint32_t s[3]) { s[0] = s[1] = s[2] = 0; }
static void fm1_perf_stalls_enable(int on) { (void)on; }
static uint32_t fm1core_tribe_irq_stack[64];
#define _sstack_lo fm1core_tribe_irq_stack
#define _sstack_top (fm1core_tribe_irq_stack + 64)
static uint8_t fm1_led_faint[FM1_NCOL];

/* usb.c's SysEx hooks (FELUCCA_OTA 1) on the glue's transport (plat_sx.h) */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "ota.c"
/* x0x.c's hooks for ota.c on the core's HAL; the update's own steps (ota_session) are never reached here */
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int ota_erase(uint32_t off)
{
    (void)off;
    return -8;
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    (void)off;
    (void)p;
    (void)n;
    return -8;
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)
{
    (void)step;
    (void)code;
}
static void ota_commit(const uint8_t *parm) { (void)parm; }
#define SMP_USER_XIP(k) ((const uint8_t *)fm1nor_image + 0xA0000u + (uint32_t)(k) * 0x14000u)
#include "app/slots.c"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "tribe/tribe.h"
#include "tribe/draw.c"
#include "tribe/ui.c"
#undef __attribute__
#undef _sstack_lo
#undef _sstack_top

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c's loop runs ota_service (the M-UPGRADE handshake). The update key F0 22 24 35 7F F7 and UBOOT's
 * F0 22 24 35 7D F7 are not taken (plat_sx.h): the installer gets the identity and no read requests */
static int fm1core_tribe_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
static void fm1core_tribe_sx_service(void) { (void)ota_service(); }
#define FM1CORE_PL_SX_ACCEPT fm1core_tribe_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_tribe_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "TRIBE"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the glow, the dim buttons and keys: one scan frame in GLOW_DIV */
#define FM1CORE_PL_DIM2_PLANE fm1_led_faint   /* the faint keys: every second dim frame (half the dim's light) */
#define FM1CORE_PL_DIM2_LEVEL (FM1P_LED_DIM / 2)
#define FM1CORE_PL_DIM2_ON (fm1_led_dim_div != 0)
static void fm1core_pl_flash_boot(void)  /* fm1_main: the user sample slots read */
{
    uint32_t k;
    for (k = 0; k < SMP_USER_SLOTS; k++)
        smp_user_scan(k);
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* fm1_main, after panel_init and led_pos_init */
{
    plat_perf_init();
    project_defaults();                   /* the starting clips ... */
    store_load();                         /* ... replaced by whatever was saved */
    engine_init();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block, one 256-frame part */
{
    engine_render(lr, n);
    engine_load(0, n);                    /* the block's cost: none measured (simulated time; the browser's) */
}
static void fm1core_pl_master(int32_t knob)
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = (k10 * k10) >> 8;        /* 0 .. ~4096 */
}
static void fm1core_pl_loop(void) {}
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        ui_say("UPDATE MODE IN ", d);
    } else {
        ui_say("UPDATE MODE CANCELLED", 0);
    }
}
/* nothing lazy: a clip, a track or the settings are written when SAVE (or its hold) asks, as on the device */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "track %u playing %u unsaved %d bpm %u", (unsigned)ui.trk, (unsigned)dk_playing,
             store_dirty(), (unsigned)proj.set.bpm_x10);
}

#include "plat_glue.h"
#include "exit_end.h"
