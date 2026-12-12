/* SPDX-License-Identifier: GPL-3.0-only */
/* The WT-2 core: WT-2 rc40 by That Sounds Hot (DedrichVonDorn, https://github.com/DedrichVonDorn/WT-2, the pinned,
 * unmodified submodule cores/WT-2 at tag v40 = 14c2b6b), a wavetable synth, a fork of X0X on Felucca's platform (the
 * plat layout), built as one unit with the plat glue (core-glue/plat/README.md), X0X's glue (core_x0x.c: the same
 * plat_fm1.c and HAL additions) the model. Built as the release is: VARIANT=wt2 ./build-fw.sh (tools/build.py
 * variant_plan: -DWT_NODRUMS=1, its own tables, the packed wavetables and the user tables; identity FM-1_730; no
 * --release, so the version string is wt_ui.c's WT2_VERSION "rc40").
 * The include list follows the device's unity build (firmware/src/wt1.c) with the hardware left out, as the firmware's
 * own screen harness (tests/ui_host.c, WT-2's build) does: libc.c's string helpers, gfx.c, plat.h, Felucca's
 * storage.c (on the NOR image: the patches, the panel calibration), the user sample slots (slots.c, read in place from
 * the image), the panel calibration (panel.c), the device's plat.h implementation (plat_fm1.c), and the app
 * (wt_app.c: the synth's command queue, the wavetables in RAM (wt_tabs.c), the user tables in the flash (wt_usx.c) and
 * the screens and controls (wt_ui.c)). The synth core (core/wt_*.c) and the generated tables (build/gen/wt_data.c)
 * are their own units, -O2, as tools/build.py's O2_UNITS for WT-2 (core_wt2.cmake).
 *
 * main_wt.c (the boot, the audio interrupt, the main loop) is hardware: its steps are redone as plat_glue.h's hooks.
 * The boot: the user sample slots and user tables scanned (fm1_main), the landing screen's first frame, wt_boot (the
 * synth, the first three tables, the noise loops), wui_init, the second core asked for (plat_cpu2_set: here it runs
 * its job in place, as X0X's glue), the synth's hooks (wt_par_run, wt_par_wait, wt_clock, wt_midi_out). The render:
 * render_block's wt_render in 256-frame parts (no USB audio tap). The main loop: MASTER's square law, the editor's
 * SysEx (F0 7D 'W' 'T' .. to wui_sysex, else ota_service's M-UPGRADE handshake), wt_tabs_poll (a wavetable a patch
 * named, built a frame a pass), wui_frame every 16 ms (it reads the input itself: no input-only pass between).
 *
 * Left out: the second core (its jobs run in place, in order: the same sums), USB audio (the tap), the TRS jack, the
 * load meter and the unison shedding under load (wt_synth_load: no load measured in simulated time), the battery
 * (plat_battery: on USB power, as a host is), SAFE MODE, HARDWARE CALIBRATION, the crash note and the update. */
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

#define X0X_HOST 1                        /* the device's .pool section off (plat.h X0X_POOL) */
#define FELUCCA_ID "FM-1_730"             /* the package identity: build.py variant_plan for VARIANT=wt2 (the Hub's) */
#define FM1CORE_PL_SX 1                   /* the editor's patch transfer and the M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ------------------------------------------- what plat_fm1.c and the app need beyond the HAL half --- */
/* X0X's glue's stand-ins: the second core runs its job at once, in order (as the firmware's host harnesses), the
 * guards, the crash record, the performance counters, the interrupts' stack; and WT-2's fm1_power_init (the core
 * rails raised before the second core: nothing here), the ADC (MASTER comes through the glue: none read here) */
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
static void fm1_power_init(void) {}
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
static uint32_t fm1core_wt2_irq_stack[64];
#define _sstack_lo fm1core_wt2_irq_stack
#define _sstack_top (fm1core_wt2_irq_stack + 64)
/* the flash read in place through XIP (the user sample slots, the user tables): the NOR image */
static const uint8_t *fm1_xip_ptr(uint32_t off) { return (const uint8_t *)fm1nor_image + off; }
#define FM1_ADC_BATT 3
static int32_t fm1_adc_read(int ch) { (void)ch; return -1; }   /* (no reading: the battery unknown, on USB power) */
static void audio_silence(void) {}        /* (main_wt.c: an erase silences the DMA buffer: fm1nor_stall_take) */
/* THE WAITS. The main loop hands the synth a patch, a table or a command through wt_app.c's ring and waits, feeding
 * the watchdog, until the audio interrupt has taken it (wui_load_patch: wpatch_pending; tab_port_set: wq_r), with a
 * 100 ms limit on fm1_ms. Here no interrupt runs inside a call and the clock stands still, so such a wait would never
 * end: the watchdog feed does the interrupt's part instead, the ring's commands applied in order (wt_app.c wt_apply,
 * as wt_drain's first half does before a block; the MIDI in stays for the block), as the firmware's own screen
 * harness does (tests/ui_host.c: fm1_wdt_feed drains its queue) */
static void fm1core_wt2_wait(void);
#define fm1_wdt_feed fm1core_wt2_wait

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host harness: .noinit / .pool sections, alignment hints) */
/* libc.c: the freestanding device's memset / memcpy / memcmp under other names (the host's are used), then its string
 * helpers (str_cpy, fmt_int ...) as the UI calls them, as tests/ui_host.c does */
#define memset fm1core_wt2_memset
#define memcpy fm1core_wt2_memcpy
#define memcmp fm1core_wt2_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#include "gfx.c"
#include "app/plat.h"
#include "storage.c"
/* usb.c's SysEx hooks on the glue's transport (plat_sx.h): one F0..F7 message out, the frame waiting for the main
 * loop, its release; the editor's answers and the updater's handshake go out through them */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "ota.c"
/* wt1.c's hooks for ota.c on the core's HAL: the device's ms, the wait; the update's own steps (ota_session, its
 * erase, program, screen and commit) are never reached: the update key is not taken (plat_sx.h) */
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int ota_erase(uint32_t off) { (void)off; return -8; }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return -8; }
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { (void)parm; }
#include "app/slots.c"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/wt_app.c"
static void fm1core_wt2_wait(void)
{
    uint32_t n = 0;
    while (wq_r != wq_w && n++ < WCQ) {
        uint32_t r = wq_r;
        wt_apply(wq_t[r % WCQ], wq_a[r % WCQ], wq_b[r % WCQ]);
        wq_r = r + 1u;
    }
}
#undef fm1_wdt_feed
#undef __attribute__
#undef _sstack_lo
#undef _sstack_top

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_wt.c fm1_main, each pass: the editor's patch transfer (F0 7D 'W' 'T' .., thatsoundshot.com/wt-2/editor/: the
 * patches, the parameters, the user wavetables) answered by wui_sysex, else ota_service (the M-UPGRADE handshake). The
 * update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): nothing is written. */
static int fm1core_wt2_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || (n >= 3u && f[0] == 0x7Du && f[1] == 'W' && f[2] == 'T');
}
static void fm1core_wt2_sx_service(void)  /* main_wt.c fm1_main's SysEx step, unchanged */
{
    const uint8_t *fp;
    uint32_t fn;
    static uint8_t sxo[480];
    if (ota_frame_get(&fp, &fn) && fn >= 4u && fp[0] == 0x7D && fp[1] == 'W' && fp[2] == 'T') {
        uint32_t rl = wui_sysex(fp + 3, fn - 3u, sxo);
        ota_frame_done();
        if (rl)
            ota_wire_send(sxo, rl);
    } else
        ota_service();                    /* M-UPGRADE handshake */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_wt2_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_wt2_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "WT-2"
static uint32_t fm1core_wt2_last_frame;
static void fm1core_wt2_frame(void)       /* main_wt.c: ~60 frames/s at most (every 16 device ms) */
{
    if (fm1_ms - fm1core_wt2_last_frame >= 16u) {
        fm1core_wt2_last_frame = fm1_ms;
        wui_frame();
    }
}
#define FM1CORE_PL_UI_FRAME() fm1core_wt2_frame()
#define FM1CORE_PL_UI_INPUT() fm1core_wt2_frame()   /* (no input-only pass: wui_frame reads the panel itself) */
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the glow and the dim keys: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void)  /* fm1_main: the user sample slots and the user tables read */
{
    uint32_t k;
    for (k = 0; k < SMP_USER_SLOTS; k++)
        smp_user_scan(k);
    ut_scan();                            /* rc25: the user wavetables in the flash */
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* fm1_main, after panel_init and led_pos_init */
{
    plat_perf_init();
    boot_landing();                       /* WT-2: the landing screen's first frame while the tables build */
    if (wt_boot() != 0)
        fprintf(stderr, "wt2: TABLE BUILD FAILED\n");   /* (the device stops there: its boot guard takes over) */
    wui_init();
    plat_cpu2_set(1);                     /* the second core, at power-on before the audio (here: its jobs in place) */
    wt_par_run = wt_par_run_fn;
    wt_par_wait = plat_cpu2_wait;
    wt_clock = plat_cycles;
    wt_midi_out = plat_midi_out;
}
/* WT-2 keeps the already-drawn landing frame (never a black frame); the first wui_frame comes 16 device ms on. (On the
 * device the clock has run a few hundred ms by then: wui_input times the landing from its first pass, and a pass at
 * ms 0 would read as "3.5 s passed" (fm1_ms - 1, unsigned) and skip it) */
static void fm1core_pl_ui_start(void) { fm1core_wt2_last_frame = fm1_ms; }
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_wt.c render_block: wt_render in 256-frame parts */
{
    wt_render(lr, n, 0);
}
static void fm1core_pl_master(int32_t knob)
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = (k10 * k10) >> 8;        /* 0 .. ~4096 */
}
static void fm1core_pl_loop(void) { wt_tabs_poll(); }   /* rc23: a frame of a wavetable a patch has named, if one waits */
static void fm1core_pl_uboot_say(uint32_t left)   /* main_wt.c: the countdown in the bottom row, nothing on cancel */
{
    if (left) {
        char d[24] = "UPDATE MODE IN  ...";
        d[15] = (char)('0' + left);
        lcd_fill(0, 220, 240, 20, C_BLACK);
        draw_text_box(0, 222, 240, &FONT_S, d, C_HI, 1);
    }
}
/* no lazy save: WT-2 writes a patch when it is saved (wt_ui.c), at once */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u splash %u playing %u voices %d tables %d", (unsigned)wui.page, (unsigned)wui.splash,
             (unsigned)synth.seq.run, wt_synth_active_voices(&synth), (int)tabs.missing);
}

#include "plat_glue.h"
#include "exit_end.h"
