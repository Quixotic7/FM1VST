/* SPDX-License-Identifier: GPL-3.0-only */
/* The Sillon core: Sillon (https://github.com/gtredlink/sillon, the pinned, unmodified submodule cores/sillon), built
 * on Niagara Drift (a FoMni fork with a two-drone engine), as one unit with the plat glue (core-glue/plat/README.md),
 * after core_niagaradrift.c. The include list follows the device's unity build (firmware/src/main.c) with the
 * hardware left out: gfx.c, plat.h, Felucca's storage.c (on the NOR image), the app's header, the key pressure
 * (sense.c), the panel calibration (panel.c), the device's plat.h implementation (plat_fm1.c), the project and the
 * UI, with the screen reader (announce.c) and MIDI packet times (usb.c's midi_in_t, MQ_NOW_US). The drone engine
 * (dsp/drone.c, with drone_fx.c, drone_plaits.c, drone_strings.c and Sillon's sillon.c) is its own unit
 * (sillon_drone.c); the Plaits engines are C++ units (core_sillon.cmake). The second core (main.c OM_CPU2,
 * main_fm1.c c2_start: Sillon's voices, the strings, the FX and the engines handed to it each block) is not
 * simulated: as in the firmware's host build, dr_render runs them itself (dr_pl_hand NULL). main_fm1.c's boot is
 * Niagara Drift 0.4.1's (the same calls), its audio rendered each block when asked for.
 * Version and identity: the release's (build.py --release 2.0.1: OM_VERSION "2.0.1", FM-1_8 02 00 01). */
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
#define OM_PLAITS 1                       /* the drones' engines, as build.py builds them (ui.c, look.c: their pages) */
#define OM_NO_STRINGS 1                   /* (build.py: Sillon replaced FX 3/3 Strings with Master Live FX) */
#define OM_VERSION FM1CORE_VERSION
#define FELUCCA_ID "FM-1_8020001"          /* the package identity: build.py --release 2.0.1 (FM-1_8 02 00 01) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ------------------------------------------- what plat_fm1.c needs beyond the HAL half --- */
/* MONK-1's HAL additions (firmware/hal/fm1_input.h, fm1_adc.h, fm1_jack.h): the LED PWM frames, the analog row
 * sampling's settings, the headphone jack. No analog samples reach sense.c here (the ABI's keys are digital): every
 * key stays open to it, so plat_pressure is 0 while held and the pressure crossfade does not move. */
#define FM1_LED_PHASES 32u
static uint8_t fm1_led_pwm[FM1_LED_PHASES][FM1P_NCOL];   /* the LEDs lit in each of 32 frames (a level's share) */
static struct {
    volatile int32_t master;
    uint8_t immediate, drive, probe;
    uint16_t con;
} fm1_an;
#define FM1_ADC_CON(div, delay) ((uint32_t)((div) & 7u) | 8u | ((uint32_t)((delay) & 15u) << 12))
static int fm1_jack_phones(void) { return 1; }   /* (a computer's output, no Speaker low cut: as web/emu does) */

/* 0.3's usb.c: each MIDI packet's time in us beside it (midi_in_t, MQ_NOW_US; plat_fm1.c plat_midi_in, plat_us: the
 * MIDI clock in). Here the simulated us (common/ticks.h: the device ms's start, so to the ms), stamped as the glue
 * queues the packet (FM1CORE_PL_MIDI_IN_HOOK, before plat_glue.h's push into midi_in_q[mi_w]) */
#define MQ_NOW_US() fm1t_us()
static uint32_t midi_in_t[MQ];
static int fm1core_sl_midi_in(uint32_t pkt)
{
    (void)pkt;
    midi_in_t[mi_w % MQ] = MQ_NOW_US();   /* (a full queue drops the packet: a slot nobody reads) */
    return 0;                             /* not taken: on to the queue */
}
#define FM1CORE_PL_MIDI_IN_HOOK(pkt) fm1core_sl_midi_in(pkt)

/* 0.3.1's fm1_input_held (firmware/hal/fm1_input.h: plat_fm1.c's plat_buttons takes one look at the panel, no tap
 * between two looks lost): the debounced matrix's edges, gathered each device ms after the input (the tick hook: the
 * HAL's scan, here once a ms), given to the firmware's own fm1_taps() (firmware/hal/fm1_taps.h, unmodified) at each
 * look, then taken, as the device does */
#include "../../cores/sillon/firmware/hal/fm1_taps.h"
static uint32_t fm1core_sl_b, fm1core_sl_n;               /* what the last ms saw held */
static uint32_t fm1core_sl_bp, fm1core_sl_br, fm1core_sl_np, fm1core_sl_nr;   /* edges since the last look */
static void fm1core_sl_scan(void)
{
    const uint32_t b = fm1_in.buttons, n = fm1_in.notes;
    fm1core_sl_bp |= b & ~fm1core_sl_b;
    fm1core_sl_br |= fm1core_sl_b & ~b;
    fm1core_sl_np |= n & ~fm1core_sl_n;
    fm1core_sl_nr |= fm1core_sl_n & ~n;
    fm1core_sl_b = b;
    fm1core_sl_n = n;
}
#define FM1CORE_PL_TICK_HOOK() fm1core_sl_scan()
static uint32_t fm1_input_held(uint32_t *notes)
{
    static uint32_t seen_b, seen_n;
    const uint32_t b = fm1_taps(fm1_in.buttons, fm1core_sl_bp, fm1core_sl_br, &seen_b);
    *notes = fm1_taps(fm1_in.notes, fm1core_sl_np, fm1core_sl_nr, &seen_n);
    fm1core_sl_bp = fm1core_sl_br = fm1core_sl_np = fm1core_sl_nr = 0;
    return b;
}

/* Sillon's plat_fm1.c additions for its Resources page: the battery divider (fm1_adc.h fm1_batt_raw, the input
 * scan's ADC ch3) reads nothing here (0: "the reading isn't there", as on its host build, so the page shows no
 * battery), and the linker's section symbols (app.ld) name one empty spot each: RAM and pool used read 0 */
static uint32_t fm1_batt_raw(void) { return 0; }
uint32_t fm1core_sl_lnk[1];
#define _data_start fm1core_sl_lnk
#define _bss_end fm1core_sl_lnk
#define _pool_start fm1core_sl_lnk
#define _pool_end fm1core_sl_lnk

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
#include "storage.c"
#include "app/app.h"
#define ANN_NAME "Sillon " OM_VERSION   /* (main.c's screen reader, as fomni's glue: its SAYs on the managers' SysEx) */
#include "ann_words.h"
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "app/sense.c"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/project.c"
#include "app/ui.c"
#undef __attribute__
uint32_t plat_cpu1_pct(void) { return 0; }   /* (main_fm1.c: CPU1's job time; the second core is not simulated) */

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer (the hub's, fm1ota-style) finds the unit by the M-UPGRADE identity: main_fm1.c's loop runs the screen
 * reader's frame, then dbg_service (ota.c's frames: the identity; its BACKUP / RESTORE, the staged restore (0.3's
 * 0x74 / 0x75, restore_core.c) and load commands are main_fm1.c's, not built, so not answered). The update key
 * F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the
 * installer times out), nothing is written, the core runs on. */
#define FM1SX_OTA_C "../../cores/sillon/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_sillon_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n);
}
static void fm1core_sillon_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) && ann_frame(p, n, fm1_ms))   /* a screen reader's, before the updater */
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_sillon_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_sillon_sx_service()

/* ---------------------------------------------------------------- the LEDs --- */
/* plat_fm1.c draws the levels below 255 as PWM frames (fm1_led_pwm: lit in d of 32): to the ABI's planes, lit in
 * half the frames or more the mid level, fewer the dim one */
static uint8_t fm1core_sl_mid[FM1P_NCOL];
static void fm1core_sl_leds(void)
{
    uint32_t c, r, f;
    for (c = 0; c < FM1P_NCOL; c++) {
        uint8_t mid = 0, dim = 0;
        for (r = 0; r < 8u; r++) {
            const uint8_t m = (uint8_t)(1u << r);
            uint32_t on = 0;
            if (fm1_led[c] & m)
                continue;
            for (f = 0; f < FM1_LED_PHASES; f++)
                on += (fm1_led_pwm[f][c] & m) != 0;
            if (on >= FM1_LED_PHASES / 2u)
                mid |= m;
            else if (on)
                dim |= m;
        }
        fm1core_sl_mid[c] = mid;
        fm1_led_dim[c] = dim;
    }
}

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "Sillon"
/* (no live knob labels / readouts, rd1: not in this port) */
#define FM1CORE_PL_UI_FRAME() (ui_frame(), fm1core_sl_leds())
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the dim PWM levels */
#define FM1CORE_PL_DIM_ON 1               /* (no glow divider: the PWM frames instead) */
#define FM1CORE_PL_MID_PLANE fm1core_sl_mid
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main */
{
    plat_pressure_init();
    dr_init();
    project_load();                       /* defaults when nothing (or another format) is saved */
    project_apply();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n) { dr_render(lr, n, master_q12); }
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: a square law to the clean top (3277), then the drive */
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = k10 < 819u ? 3277u * k10 * k10 / (819u * 819u) : 3277u + (k10 - 819u) * 819u / 204u;
}
static void fm1core_pl_loop(void) { plat_pressure_poll(); }
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        ui_say("UPDATE MODE IN", d);
    } else {
        ui_say("UPDATE MODE", "CANCELLED");
    }
}
/* the lazy save now (ui.c autosave: a few seconds after the last change, the drone stopped, nothing touched); while
 * the drone plays or fades the device never erases: deferred */
static int fm1core_pl_sync(void)
{
    if (!ui.dirty)
        return 1;
    if (ui.playing || dr_fade > 0.0f)
        return 0;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = plat_ms();
    }
    return !ui.dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u bank %u scene %d playing %u dirty %u", (unsigned)ui.view, (unsigned)proj.bank,
             (int)ui.scene_at, (unsigned)ui.playing, (unsigned)ui.dirty);
}

#include "plat_glue.h"
#include "exit_end.h"
