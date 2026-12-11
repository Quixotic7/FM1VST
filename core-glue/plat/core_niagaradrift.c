/* SPDX-License-Identifier: GPL-3.0-only */
/* The Niagara Drift core: Niagara Drift (https://github.com/evanyerburgh/niagara-drift, the pinned, unmodified
 * submodule cores/niagara-drift, a FoMni fork with a two-drone engine) built as one unit with the plat glue
 * (core-glue/plat/README.md). The include list follows the device's unity build (firmware/src/main.c) with the
 * hardware left out, as the firmware's own host simulator (host/omni_host.c) does: gfx.c, plat.h, Felucca's storage.c
 * (on the NOR image: the sound and bank A, the panel calibration, banks B and C), the app's header, the key pressure
 * (sense.c), the panel calibration (panel.c), the device's plat.h implementation (plat_fm1.c), the project and the UI,
 * with 0.3's screen reader (announce.c) and MIDI packet times (usb.c's midi_in_t, MQ_NOW_US). The drone engine
 * (dsp/drone.c, with drone_fx.c and 0.4's drone_plaits.c and drone_strings.c) is its own unit (niagaradrift_drone.c);
 * 0.4's Plaits engines are C++ units (core_niagaradrift.cmake). 0.4's second core (main.c OM_CPU2, main_fm1.c c2_start:
 * the strings and the engines handed to it each block) is not simulated: as in the firmware's host and browser builds,
 * dr_render runs both itself (dr_pl_hand NULL, dr_st_avail 1). 0.4.1's audio a block ahead (main.c OM_AUDIO_AHEAD,
 * main_fm1.c fm1_alnk0_irq, audio_commit.c) is the device's interrupt and DMA, not here: the core renders each block
 * when it is asked for, as the host and browser builds do.
 * Its version is a build-time define (OM_VERSION, "DEV" by default): the hub's version (core_niagaradrift.cmake). */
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
#define OM_PLAITS 1                       /* 0.4's drones' engines, as build.py builds them (ui.c, look.c: their pages) */
#define OM_PRESSURE_MIDI 0                /* 0.4.1: the keys' raw readings as CC only in a measuring build (main.c's default) */
#define OM_VERSION FM1CORE_VERSION
#define FELUCCA_ID "FM-1_8000401"          /* the package identity: build.py --release 0.4.1 (FM-1_8 00 04 01) */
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
static int fm1core_nd_midi_in(uint32_t pkt)
{
    (void)pkt;
    midi_in_t[mi_w % MQ] = MQ_NOW_US();   /* (a full queue drops the packet: a slot nobody reads) */
    return 0;                             /* not taken: on to the queue */
}
#define FM1CORE_PL_MIDI_IN_HOOK(pkt) fm1core_nd_midi_in(pkt)

/* 0.3.1's fm1_input_held (firmware/hal/fm1_input.h: plat_fm1.c's plat_buttons takes one look at the panel, no tap
 * between two looks lost): the debounced matrix's edges, gathered each device ms after the input (the tick hook: the
 * HAL's scan, here once a ms), given to the firmware's own fm1_taps() (firmware/hal/fm1_taps.h, unmodified) at each
 * look, then taken, as the device does */
#include "../../cores/niagara-drift/firmware/hal/fm1_taps.h"
static uint32_t fm1core_nd_b, fm1core_nd_n;               /* what the last ms saw held */
static uint32_t fm1core_nd_bp, fm1core_nd_br, fm1core_nd_np, fm1core_nd_nr;   /* edges since the last look */
static void fm1core_nd_scan(void)
{
    const uint32_t b = fm1_in.buttons, n = fm1_in.notes;
    fm1core_nd_bp |= b & ~fm1core_nd_b;
    fm1core_nd_br |= fm1core_nd_b & ~b;
    fm1core_nd_np |= n & ~fm1core_nd_n;
    fm1core_nd_nr |= fm1core_nd_n & ~n;
    fm1core_nd_b = b;
    fm1core_nd_n = n;
}
#define FM1CORE_PL_TICK_HOOK() fm1core_nd_scan()
static uint32_t fm1_input_held(uint32_t *notes)
{
    static uint32_t seen_b, seen_n;
    const uint32_t b = fm1_taps(fm1_in.buttons, fm1core_nd_bp, fm1core_nd_br, &seen_b);
    *notes = fm1_taps(fm1_in.notes, fm1core_nd_np, fm1core_nd_nr, &seen_n);
    fm1core_nd_bp = fm1core_nd_br = fm1core_nd_np = fm1core_nd_nr = 0;
    return b;
}

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
#include "storage.c"
#include "app/app.h"
#define ANN_NAME "Niagara Drift " OM_VERSION   /* (main.c's screen reader, as fomni's glue: its SAYs on the managers' SysEx) */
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

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer (the hub's, fm1ota-style) finds the unit by the M-UPGRADE identity: main_fm1.c's loop runs the screen
 * reader's frame, then dbg_service (ota.c's frames: the identity; its BACKUP / RESTORE, the staged restore (0.3's
 * 0x74 / 0x75, restore_core.c) and load commands are main_fm1.c's, not built, so not answered). The update key
 * F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the
 * installer times out), nothing is written, the core runs on. */
#define FM1SX_OTA_C "../../cores/niagara-drift/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_niagaradrift_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n);
}
static void fm1core_niagaradrift_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) && ann_frame(p, n, fm1_ms))   /* a screen reader's, before the updater */
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_niagaradrift_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_niagaradrift_sx_service()

/* ---------------------------------------------------------------- the LEDs --- */
/* plat_fm1.c draws the levels below 255 as PWM frames (fm1_led_pwm: lit in d of 32): to the ABI's planes, lit in
 * half the frames or more the mid level, fewer the dim one */
static uint8_t fm1core_nd_mid[FM1P_NCOL];
static void fm1core_nd_leds(void)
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
        fm1core_nd_mid[c] = mid;
        fm1_led_dim[c] = dim;
    }
}

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "Niagara Drift"
/* the live knob labels and readouts (common/rd_cols.h): the values row as app/look.c lk_values draws it (knob_param,
 * the card's name, lk_text then lk_line2's second line after a space; Shift's move added to a pitch as heard; the
 * glyphs "\xC2\xB1" as "+-" and "\xC3\x97" as "x"; 0.4: an engine picked and waiting shown at once, pl_shown); no
 * knob there "". Nothing given on the splash, a global knob's big readout (SELECT, ALGORITHM, PRESETS: lk_readout),
 * 0.4's list of choices (lk_list_pop, while ui.ls_until runs) and the RESTORE FROM USB? question */
#include "rd_cols.h"
static void fm1core_niagaradrift_ascii(char *d, const char *s, int n)
{
    int j = 0;
    while (*s && j < n - 2) {
        if ((uint8_t)s[0] == 0xC2u && (uint8_t)s[1] == 0xB1u)
            d[j++] = '+', d[j++] = '-', s += 2;
        else if ((uint8_t)s[0] == 0xC3u && (uint8_t)s[1] == 0x97u)
            d[j++] = 'x', s += 2;
        else
            d[j++] = *s++;
    }
    d[j] = 0;
}
static void fm1core_niagaradrift_rd(void)
{
    const int held = (int)(ui.btn >> B_SEL & 1u);
    int sh[G], i;
    rdc_begin();
    if (!ui.splash_done || rq || plat_ms() < ui.glab_until || (ui.ls_p && (int32_t)(ui.ls_until - plat_ms()) > 0))
        return;
    for (i = 0; i < G; i++) {                  /* (as lk_values: Shift's move of each drone, cents) */
        const float c = dr_gest_pitch(i) * 100.0f;
        sh[i] = (int)(c + (c >= 0.0f ? 0.5f : -0.5f));
    }
    for (i = 0; i < 4; i++) {
        const int p = knob_param(i), second = held && sel_job(ui.view, i) >= 0;
        const knob_t kn = VIEW_KNOB[ui.view][i];
        const int g = kn.g < G ? kn.g : LK_G, is_pitch = kn.p == GP_PITCH && kn.g < G;
        const char *name;
        char t[16], t2[16], w[40], v8[24];
        int v, mode;
        if (p < 0) {
            rdc_col((uint32_t)i, "", "");
            continue;
        }
        v = proj.par[p];
#if OM_PLAITS
        if (p == P_PL_ENG_0 || p == P_PL_ENG_1)   /* (as lk_values: a pick waiting to start) */
            v = pl_shown(p - P_PL_ENG_0);
#endif
        if (is_pitch && (p == P_PLINK_OFF ? sh[1] != sh[0] : sh[g] != 0))
            v += p == P_PLINK_OFF ? sh[1] - sh[0] : sh[g];
        name = second ? (p == P_SUBW_0 || p == P_SUBW_1 ? "Sub wave" : sel_job_name(p))
             : p == P_DLY_MIX || p == P_REV_MIX ? "Mix"
             : card_name(p);
        lk_text(p, v, t);
        t2[0] = 0;
        mode = second ? 0 : lk_line2(p, v, t, t2);
        if (mode && t2[0])                     /* (the second line: under it, or in the meter band; '>' an arrow) */
            snprintf(w, sizeof w, "%s %s", t, t2[0] == '>' ? t2 + 1 : t2);
        else
            snprintf(w, sizeof w, "%s", t);
        fm1core_niagaradrift_ascii(v8, w, (int)sizeof v8);
        rdc_col((uint32_t)i, name, v8);
    }
}
#define FM1CORE_PL_UI_FRAME() ((ui_frame(), fm1core_nd_leds()), fm1core_niagaradrift_rd())
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the dim PWM levels */
#define FM1CORE_PL_DIM_ON 1               /* (no glow divider: the PWM frames instead) */
#define FM1CORE_PL_MID_PLANE fm1core_nd_mid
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
