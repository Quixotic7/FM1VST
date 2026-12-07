/* SPDX-License-Identifier: GPL-3.0-only */
/* The MONK-1 core: MONK-1 (https://github.com/charlesvestal/fm1-monk, the pinned, unmodified submodule
 * cores/fm1-monk: MonkSynth's formant voice with twelve singers, on Velo's key sensing, from FoMni) built as one unit
 * with the plat glue (core-glue/plat/README.md). The include list follows the device's unity build
 * (firmware/src/main.c) with the hardware left out, as the firmware's own browser emulator (web/emu/monk_web.c) does:
 * libc.c's string helpers, gfx.c, plat.h, Felucca's storage.c (on the NOR image: the project, the panel
 * calibration), the app's header, the screen reader (announce.c), the key sensing (sense.c), the panel calibration
 * (panel.c), the device's plat.h implementation (plat_fm1.c), the project, the characters' inflater and the mouth
 * (inflate.c, face.c) and the UI. The voice (dsp/monk.c) is its own unit (monk_monk.c), as tools/build.py builds it
 * (O2_UNITS). FoMni's glue (core_fomni.c) is the model, with Niagara Drift's stand-ins for the analog rows'
 * settings (core_niagaradrift.c, also on MONK-1's HAL).
 *
 * THE KEYS: on the device velocity and aftertouch come from Velo's sensing (sense.c), fed by the scan interrupt with
 * each analog key's pulled-up and driven readings (main.c FM1_INPUT_ANALOG / _DRIVE) and the top row's PA10 probe
 * (FM1_INPUT_PROBE). The ABI's keys are digital with a velocity and a lean (key_vel, key_lean), so this unit makes
 * those readings from them, as the author's browser emulator does (monk_web.c scan / web_key, carried over): every
 * 2 ms each held analog key (F3 .. C5) gets a pulled-up reading under PRESS and, when sense.c asks, a driven one at
 * the depth its calibration maps to the key's velocity (none given: 100), then deeper by the lean that ui.c's
 * pressure() reads as that aftertouch; a top-row key gets the probe's rise for its velocity on its press (no
 * aftertouch, as on the FM-1). So velocity and pressure go through the firmware's own code.
 *
 * Left out: USB audio (uac_tap), the TRS jack, the splash (its 400 ms), the analog conversion time and its timeouts
 * (plat_analog_us: 60, as the browser emulator; 0 timeouts), the capacitance probe (plat_cap_probe: 0), SAFE MODE.
 *
 * Its version: tools/build.py --release 0.10.1 (the release workflow): identity FM-1_45001001, version "0.10.1 BETA"
 * (build.py appends BETA to every release's version string). */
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

#define OM_HOST 1                         /* the device's .pool section off (plat.h OM_POOL) */
#define OM_VERSION FM1CORE_VERSION " BETA"   /* build.py --release: X.Y.Z + " BETA" */
#define FELUCCA_ID "FM-1_45001001"        /* the package identity: build.py --release 0.10.1 (FM-1_45 00 10 01) */
#define FM1CORE_PL_SX 1                   /* the screen reader and the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ------------------------------------------- what plat_fm1.c needs beyond the HAL half --- */
/* MONK-1's HAL additions (firmware/hal/fm1_input.h, fm1_adc.h): the analog rows' settings and measures, the
 * capacitance probe; the out ring's drop count (usb.c). MASTER comes through the glue (fm1core_pl_master). */
static struct {
    volatile int32_t master;
    uint8_t immediate, drive, probe, selftest, time_req;
    uint16_t con;
    uint32_t us, timeouts;
} fm1_an = {0, 0, 0, 0, 0, 0, 0, 60u, 0};   /* us: one conversion, as the browser emulator says */
#define FM1_ADC_CON(div, delay) ((uint32_t)((div) & 7u) | 8u | ((uint32_t)((delay) & 15u) << 12))
static uint32_t fm1_cap_probe(uint32_t row) { (void)row; return 0; }
static uint32_t mo_dropped;               /* (plat_hal.h's out ring drops nothing a host takes) */

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host builds) */
/* libc.c: the freestanding device's memset / memcpy / memcmp under other names (the host's are used), then its
 * string helpers as the UI calls them */
#define memset fm1core_monk_memset
#define memcpy fm1core_monk_memcpy
#define memcmp fm1core_monk_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
static void audio_silence(void) {}        /* (main_fm1.c: an erase silences the DMA buffer: fm1nor_stall_take) */
#include "storage.c"
#include "app/app.h"
#define ANN_NAME "MONK-1 " OM_VERSION
#define ANN_DATA OM_POOL
#include "ann_words.h"                    /* the link to MONK-1's words file (tools/gen_words.py) */
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "app/sense.c"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/project.c"
#include "app/inflate.c"
#include "app/face.c"
#include "app/ui.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c's loop runs the screen reader's frame (announce.c), then ota_service (the firmware's ota.c, through
 * common/sysex_ota.h: the M-UPGRADE identity). The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are
 * not taken (plat_sx.h): nothing is written, the core runs on. */
#define FM1SX_OTA_C "../../cores/fm1-monk/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_monk_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n);
}
static void fm1core_monk_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) && ann_frame(p, n, fm1_ms))   /* a screen reader's, before the updater */
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_monk_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_monk_sx_service()

/* ---------------------------------------------------------------- the keys, as the sensing reads them --- */
/* web/emu/monk_web.c's model (scan, land_for, web_key), carried over unchanged but for its inputs: the ABI's
 * key_vel (none given: 100) and key_lean (0..100 % -> the page's press 0..1) */
extern fm1panel_t fm1core_pl_panel;
#define FM1CORE_MONK_PULL_DOWN 300u       /* a seated key's pulled-up reading (under PRESS) */
static uint8_t fm1core_monk_vel[NKEYS];   /* 0 = up; else the velocity it lands with */
static float fm1core_monk_press[NKEYS];   /* 0..1 */
static uint16_t fm1core_monk_land[NKEYS]; /* the driven reading it landed at */
static uint32_t fm1core_monk_t0[NKEYS];   /* when it seated */
static uint32_t fm1core_monk_top;         /* the top-row keys held at the last look (their probe given) */

/* the driven reading that key k's calibration maps to velocity v (sense_velocity_d, inverted) */
static uint16_t fm1core_monk_land_for(uint32_t k, uint32_t v)
{
    const sense_key_t *s = &sn_key[k];
    float r0 = (float)(s->dfloor > SN_DBASE ? s->dfloor - SN_DBASE : 1u), r1 = (float)(s->dceil - SN_DBASE);
    float c = (float)(sn_cfg.d_curve ? sn_cfg.d_curve : 1u) * 0.01f, t;
    if (v >= 127u)
        return (uint16_t)(s->dfloor > 1u ? s->dfloor - 1u : 1u);
    t = 1.0f - powf(((float)v - 1.0f) / 126.0f, 1.0f / c);
    return (uint16_t)(SN_DBASE + (uint32_t)(r0 * powf(r1 / r0, t) + 0.5f));
}

static void fm1core_monk_keys(void)       /* each device ms, after the input (the tick hook) */
{
    const uint32_t analog = plat_analog_mask(), held = fm1_in.notes & ((1u << NKEYS) - 1u);
    const uint32_t now = fm1_ms;
    uint32_t k;
    for (k = 0; k < NKEYS; k++) {         /* web_key: the panel's velocity and lean */
        const int on = (int)(held >> k & 1u);
        fm1core_monk_vel[k] = on ? fm1p_vel(&fm1core_pl_panel, k, 100) : 0;
        fm1core_monk_press[k] = on ? (float)fm1p_lean(&fm1core_pl_panel, k) * 0.01f : 0.0f;
        if (analog >> k & 1u)
            continue;
        if (on && !(fm1core_monk_top >> k & 1u)) {   /* the probe's rise above its open reading that maps to vel */
            const uint32_t lo = sn_cfg.t_lo, hi = sn_cfg.t_hi > lo ? sn_cfg.t_hi : lo + 1u;
            uint32_t i;
            for (i = 0; i < 8u; i++)
                sense_probe(k, 100u, 0);
            sense_probe(k, 100u + lo + ((uint32_t)fm1core_monk_vel[k] - 1u) * (hi - lo) / 126u, 1);
        } else if (!on && (fm1core_monk_top >> k & 1u)) {
            sense_probe(k, 100u, 0);
        }
        fm1core_monk_top = on ? fm1core_monk_top | 1u << k : fm1core_monk_top & ~(1u << k);
    }
    if (now & 1u)                         /* scan: every 2 ms, each analog key's samples */
        return;
    for (k = 0; k < NKEYS; k++) {
        if (!(analog >> k & 1u))
            continue;
        if (!fm1core_monk_vel[k]) {
            if (sn_key[k].st != SN_OPEN)
                sense_sample(k, 1023u, now * 24000u, 0);
            continue;
        }
        if (sn_key[k].st == SN_OPEN) {
            fm1core_monk_land[k] = fm1core_monk_land_for(k, fm1core_monk_vel[k]);
            fm1core_monk_t0[k] = 0;
        }
        sense_sample(k, FM1CORE_MONK_PULL_DOWN, now * 24000u, 0);
        if (sense_want_drive(k)) {
            uint32_t d = fm1core_monk_land[k];
            if (sn_key[k].st == SN_DOWN && !fm1core_monk_t0[k])
                fm1core_monk_t0[k] = now;
            /* past ui.c's settling (its zero follows the key down for P_SETTLE ms): the lean that pressure() reads
             * as the press, below where it has the key resting */
            if (fm1core_monk_t0[k] && now - fm1core_monk_t0[k] > P_SETTLE + 20u && p_on[k] &&
                fm1core_monk_press[k] > 0.0f) {
                float lean = P_DEAD + fm1core_monk_press[k] * P_SPAN((float)proj.p_sens * 0.01f);
                float r = p_base[k] / powf(2.0f, lean);
                d = SN_DBASE + (uint32_t)(r > 2.0f ? r : 2.0f);
            }
            sense_sample(k, d, now * 24000u, 1);
        }
    }
}
#define FM1CORE_PL_TICK_HOOK() fm1core_monk_keys()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "MONK-1"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main, after panel_init and led_pos_init */
{
    sense_init(plat_analog_mask());
    sense_setup();
    monk_init();
    project_load();                       /* defaults when nothing (or another format) is saved */
    project_apply();
}
static void fm1core_pl_ui_start(void) { ui_init(); }   /* (main_fm1.c: the splash stays until ui_init draws) */
static void fm1core_pl_render(int32_t *lr, uint32_t n) { monk_render(lr, n, master_q12); }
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
        ui_say("UPDATE MODE IN", d);
    } else {
        ui_say("UPDATE MODE", "CANCELLED");
    }
}
/* ui.c's autosave (4 s after the last touch, at most every 10 s) now, without its waits */
static int fm1core_pl_sync(void)
{
    if (!ui.dirty)
        return 1;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = plat_ms();
    }
    return !ui.dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    const uint32_t k = ui.nstack ? ui.stack[ui.nstack - 1u] : 0u;
    snprintf(buf, n, "page %u character %u held %u vel %u at %u hold %u dirty %u", (unsigned)proj.page,
             (unsigned)proj.character, (unsigned)ui.nstack, ui.nstack ? (unsigned)(sense_is_analog(k) ? sn_key[k].vel : top_vel(k)) : 0u,
             ui.nstack ? (unsigned)at_sent[k] : 0u, (unsigned)ui.hold, (unsigned)ui.dirty);
}

#include "plat_glue.h"
#include "exit_end.h"
