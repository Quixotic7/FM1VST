/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM1-xchord core: FM1-xchord 0.4.4 by XRCST (https://github.com/xrcstrecords/fm1-xchord, the pinned, unmodified
 * submodule cores/fm1-xchord at tag v0.4.4 = fe7c0a1), a chord and scale MIDI controller on AMBx's platform (AMB-1's
 * Felucca layout, as X0X), built as one unit with the plat glue (core-glue/plat/README.md). Its standalone firmware
 * has no plat.h API: firmware/src/app/xc_main.c gives the platform-free app (core/xc_app.c, xchord.c, xc_synth.c: the
 * same files its fm1-dock add-on and the browser "try" page run) an xc_plat_t over Felucca's HAL, and runs its main
 * loop. The include list follows the device's unity build (firmware/src/main.c) with the hardware left out: gfx.c,
 * plat.h, Felucca's storage.c (on the NOR image), panel.c, the app; then xc_main.c's platform (the canvas, the LED
 * picture, the MIDI out, the settings record at 0xFE000) and its loop, copied here with the HAL's stand-ins:
 *   - the timer ISR's part (xc_main.c fm1_timer5_irq): MIDI in's real-time bytes to xc_app_isr_clock, then xc_app_isr
 *     every ms (the sequencer, the strum): FM1CORE_PL_TICK_HOOK, before the ms's audio;
 *   - the main loop's pass (fm1_main): panel_poll, xc_app_tick, xc_app_draw, every ms (FM1CORE_PL_FRAME_MS 1);
 *   - the audio ISR (fm1_alnk0_irq): the preview sound (xc_synth.c, silent while SOUND is OFF), MASTER, the clip,
 *     the codec's 24 bits 6 dB under full scale.
 * Stand-ins: the keys' force. On the device the two bottom rows (F3 .. C5's analog keys) give a velocity from Velo's
 * sensing (sense.c, fm1-dock's settings) and the top row none (the app's FIXED one); here an analog-row key lands
 * with the host's key velocity (100 when none is given), the top row with 0, as on the device. Left out: Bluetooth LE
 * MIDI (EN_BLE 0: the BLUETOOTH page shows none, as the dock's build), the TRS jack's MIDI in, the splash and its
 * 300 ms, SAFE MODE, the update itself (the identity is answered: plat_sx.h). */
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

#define EN_BLE 0                          /* (no radio here: xc_plat_t's bt_mode / bt_state 0, as the dock's) */
#define EN_VERSION FM1CORE_VERSION
#define FELUCCA_ID "FM-1_45100404"        /* the package identity: build.py --release 0.4.4 (FM-1_451 0 04 04) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)
#include "gfx.c"
#include "app/plat.h"
#include "storage.c"
#include "app/panel.c"
#include "xchord.c"                       /* the shared core (core/) */
#include "xc_synth.c"
#include "xc_app.c"
#undef __attribute__

/* ---------------------------------------------------------------- xc_main.c's platform --- */
static xc_app_t app;
static volatile int32_t master_q12 = 2048;          /* the MASTER pot as a gain, Q12 */

static void p_cv_begin(int32_t w, int32_t h, uint16_t bg) { cv_begin((uint32_t)w, (uint32_t)h, bg); }
static void p_cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { cv_rect(x, y, w, h, c); }
static void p_cv_text(int32_t x, int32_t y, uint32_t big, const char *s, uint16_t c) { cv_text(x, y, big ? &FONT_L : &FONT_S, s, c); }
static int32_t p_text_w(uint32_t big, const char *s) { return text_w(big ? &FONT_L : &FONT_S, s); }
static void p_cv_blit(int32_t x, int32_t y) { cv_blit((uint32_t)x, (uint32_t)y); }

/* LEDs (xc_main.c p_leds): lit; the glow (fm1_led_dim); the in-scale keys at the LIGHT setting, which the device
 * shows on its two extra layers (1: the glow's 4 us pulse, 2: a 12 us pulse, ~1/8; 3: lit one frame in three; 4: one
 * in two). Here those keys are the second dim plane (FM1CORE_PL_DIM2_PLANE) at the level the setting gives */
static uint8_t led_pos[FM1_NKEY];
static uint8_t fm1core_xc_scale[FM1P_NCOL];         /* the in-scale keys (the device's fm1_led_bg / fm1_led_fg) */
static uint8_t fm1core_xc_light = 1;                /* the LIGHT setting they show at (1..4) */
static void led_pos_init(void)
{
    uint32_t id, p, r;
    for (id = 0; id < FM1_NKEY; id++) {
        led_pos[id] = 0xFF;
        for (p = 0; p < FM1_NCOL; p++)
            for (r = 1; r < 5u; r++)
                if (FM1_KEYMAP[r][p] == (int8_t)id)
                    led_pos[id] = (uint8_t)((p << 3) | r);
    }
}
static uint32_t xb_of_label(uint32_t b) { return b < B_OCTDN ? b + 2u : b - B_OCTDN; }   /* B_* -> XB_* */
static void p_leds(const uint8_t *keys, const uint8_t *buttons, uint32_t light)
{
    uint8_t nl[FM1_NCOL] = {0}, dl[FM1_NCOL] = {0}, sl[FM1_NCOL] = {0};
    uint32_t i, c;
    for (i = 0; i < NB + NKEYS; i++) {
        uint32_t id = i < NB ? panel.btn[i] : 14u + (i - NB);
        uint32_t v = i < NB ? buttons[xb_of_label(i)] : keys[i - NB];
        uint8_t q = led_pos[id];
        if (i == B_PLAY)                            /* PLAY's green LED (keyless position col 8, row PA5) */
            q = (uint8_t)((8u << 3) | 1u);
        if (q == 0xFF || !v)
            continue;
        if (v == XL_LIT)
            nl[q >> 3] |= (uint8_t)(1u << (q & 7u));
        else if (v == XL_SCALE)
            sl[q >> 3] |= (uint8_t)(1u << (q & 7u));
        else
            dl[q >> 3] |= (uint8_t)(1u << (q & 7u));
    }
    fm1core_xc_light = (uint8_t)(light < 1u ? 1u : light > 4u ? 4u : light);
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led[c] = nl[c];
        fm1_led_dim[c] = dl[c];
        fm1core_xc_scale[c] = sl[c];
    }
}
static uint8_t fm1core_xc_scale_level(void)
{
    static const uint8_t L[5] = {0, FM1P_LED_DIM, 64, FM1P_LED_MID, 128};
    return L[fm1core_xc_light];
}
#define FM1CORE_PL_DIM_ON 1               /* (the glow is its own plane on the device: always scanned) */
#define FM1CORE_PL_DIM2_PLANE fm1core_xc_scale
#define FM1CORE_PL_DIM2_ON 1
#define FM1CORE_PL_DIM2_LEVEL fm1core_xc_scale_level()

static void p_midi(uint32_t st, uint32_t d1, uint32_t d2)   /* a USB-MIDI packet, cable 0 (the radio: none here) */
{
    midi_out_event(st >> 4 | st << 8 | d1 << 16 | d2 << 24);
}

int plat_store_load(uint32_t obj, void *dst, uint32_t max) { return flash_ok ? st_load(obj, dst, max) : -1; }
int plat_store_save(uint32_t obj, const void *src, uint32_t len) { return flash_ok ? st_save(obj, src, len) : -9; }
#define REC_V3 (XC_SETTINGS_V2 + XC_PRESET_V3 * XC_NPRESETS)   /* 0.2 .. 0.3's record */
static union {
    struct {
        xc_settings_t s;
        uint8_t store[XC_STORE_SIZE];
    } r;
    uint8_t raw[REC_V3];
} rec;
static int p_save(const void *p, uint32_t n)
{
    (void)p;
    (void)n;
    rec.r.s = app.x.s;
    xc_store_pack(&app.x, app.pre, rec.r.store);
    return plat_store_save(OBJ_SET, &rec.r, sizeof rec.r);
}
static int p_save_presets(const void *p, uint32_t n) { return p_save(p, n); }

static const xc_plat_t PLAT = {p_cv_begin, p_cv_rect, p_cv_text, p_text_w, p_cv_blit, p_leds, p_midi, p_save,
                               p_save_presets, 0, 0, "XCHORD " EN_VERSION, 1, 0};

/* the panel (xc_main.c panel_poll): the buttons by label to fm1-dock's ids, the keys, the knobs, MASTER (the hook) */
static uint32_t keys_prev, btn_prev, fm1core_xc_note_edges;
static uint32_t sense_mask;                         /* the analog rows' keys (PA7 / PA8): they give a velocity */
static void sense_start(void)
{
    uint32_t c;
    for (c = 0; c < FM1_NCOL; c++) {
        if (FM1_KEYMAP[3][c] >= 14) sense_mask |= 1u << (FM1_KEYMAP[3][c] - 14);
        if (FM1_KEYMAP[4][c] >= 14) sense_mask |= 1u << (FM1_KEYMAP[4][c] - 14);
    }
}
static uint32_t fm1_input_note_edges(void)          /* the keys pressed since the last call (the scan's edges) */
{
    uint32_t e = fm1core_xc_note_edges;
    fm1core_xc_note_edges = 0;
    return e;
}
#define FM1CORE_PL_KEY_HOOK(down, up, held) (fm1core_xc_note_edges |= (down))
extern fm1panel_t fm1core_pl_panel;                 /* (plat_glue.h's: the host's panel, its key_vel) */
static uint32_t fm1core_xc_vel(uint32_t k)          /* (the stand-in for Velo's sensing: the host's velocity) */
{
    const uint32_t v = fm1core_pl_panel.key_vel[k];
    return v ? v : 100u;
}
static void panel_poll(void)
{
    uint32_t rel, pr = fm1_input_edges(&rel), id, keys, quick, k, e, cur = fm1_in.buttons;
    rel = btn_prev & ~cur;                          /* (the HAL half gives presses only: the releases from the state) */
    pr |= cur & ~btn_prev;
    btn_prev = cur;
    for (id = 0; id < 14u; id++) {
        uint32_t lbl;
        if (!(((pr | rel) >> id) & 1u))
            continue;
        for (lbl = 0; lbl < NB && panel.btn[lbl] != id; lbl++)
            ;
        if (lbl == NB)
            continue;
        if ((pr >> id) & 1u)
            xc_app_button(&app, xb_of_label(lbl), 1);
        if ((rel >> id) & 1u)
            xc_app_button(&app, xb_of_label(lbl), 0);
    }
    keys = fm1_in.notes & ((1u << NKEYS) - 1u);
    quick = fm1_input_note_edges() & ~keys & ~keys_prev;
    for (k = 0; k < NKEYS; k++) {
        uint32_t b = 1u << k;
        const uint32_t vel = (sense_mask & b) ? fm1core_xc_vel(k) : 0u;   /* (top row: the app's FIXED one) */
        if ((keys & ~keys_prev & b) || (quick & b))
            xc_app_key(&app, k, 1, vel);
        if ((keys_prev & ~keys & b) || (quick & b))
            xc_app_key(&app, k, 0, 0);
    }
    keys_prev = keys;
    {
        static const uint8_t ROLE[NE] = {XK_SELECT, XK_ALGORITHM, XK_PRESETS, XK_K1, XK_K2, XK_K3, XK_K4};
        for (e = 0; e < NE; e++) {
            int32_t c = fm1_enc_take(panel.enc[e]) * panel.dir[e];
            if (c)
                xc_app_enc(&app, ROLE[e], c);
        }
    }
}

/* the timer ISR's part (xc_main.c fm1_timer5_irq): MIDI in's real-time bytes (the clock for EXT sync; nothing else
 * of MIDI in is read), then the sequencer and the strum, every ms */
static uint8_t app_ready;
static void fm1core_xc_tick(void)
{
    if (!app_ready)
        return;
    while (mi_r != mi_w) {
        uint32_t st = (midi_in_q[mi_r % MQ] >> 8) & 0xFFu;
        if (!xc_app_isr_clock(&app, st, fm1_ms))
            break;
        mi_r++;
    }
    xc_app_isr(&app, fm1_ms);
}
#define FM1CORE_PL_TICK_HOOK() fm1core_xc_tick()

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer finds the unit by the M-UPGRADE identity: the main loop runs ota_service (the firmware's ota.c,
 * through common/sysex_ota.h). The update key and UBOOT's are not taken (plat_sx.h): nothing is written */
#define FM1SX_OTA_C "../../cores/fm1-xchord/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_xchord_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
#define FM1CORE_PL_SX_ACCEPT fm1core_xchord_sx_accept
#define FM1CORE_PL_SX_SERVICE() ota_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "FM1-xchord"
#define FM1CORE_PL_FRAME_MS 1u            /* (fm1_main: the whole pass every time; xc_app_draw paces the screen) */
static void fm1core_xc_pass(void)
{
    app.now = fm1_ms;
    panel_poll();
    xc_app_tick(&app, fm1_ms);
    xc_app_draw(&app, 0);
}
#define FM1CORE_PL_UI_FRAME() fm1core_xc_pass()
#define FM1CORE_PL_UI_INPUT() fm1core_xc_pass()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* xc_main.c fm1_main: the settings record (0.4's, 0.2 .. 0.3's, 0.1's) */
{
    int n;
    sense_start();
    n = plat_store_load(OBJ_SET, &rec, sizeof rec);
    if (n == (int)sizeof rec.r) {
        xc_app_init(&app, &PLAT, &rec.r.s, sizeof rec.r.s, rec.r.store, sizeof rec.r.store, 0);
    } else if (n == (int)REC_V3) {
        xc_app_init(&app, &PLAT, rec.raw, XC_SETTINGS_V2, rec.raw + XC_SETTINGS_V2, REC_V3 - XC_SETTINGS_V2, 0);
    } else {
        n = plat_store_load(OBJ_SET_V01, &rec.r.s, sizeof rec.r.s);
        xc_app_init(&app, &PLAT, n > 0 ? &rec.r.s : 0, n > 0 ? (uint32_t)n : 0u, 0, 0, 0);
    }
    xc_seed(&app.x, fm1_ticks() | 1u);
    app_ready = 1;
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    keys_prev = fm1_in.notes & ((1u << NKEYS) - 1u);
    btn_prev = fm1_in.buttons;
    fm1_input_edges(0);
    fm1_input_note_edges();
    xc_app_tick(&app, fm1_ms);
    xc_app_draw(&app, 1);
}
/* the audio ISR (fm1_alnk0_irq): the preview sound, MASTER, the clip at Q15, then << 7: the codec's 24 bits */
static void fm1core_pl_render(int32_t *lr, uint32_t n)
{
    uint32_t i;
    memset(lr, 0, (size_t)n * 2u * sizeof *lr);
    xc_app_audio(&app, lr, n);
    for (i = 0; i < 2u * n; i++) {
        int32_t v = (lr[i] * master_q12) >> 12;
        lr[i] = (v > 32767 ? 32767 : v < -32767 ? -32767 : v) << 7;
    }
}
static void fm1core_pl_master(int32_t knob)   /* panel_poll: the pot through the IIR, squared */
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = (int32_t)((k10 * k10) >> 8);
}
static void fm1core_pl_loop(void) {}
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[20] = "UPDATE MODE IN 0..";
        d[15] = (char)('0' + left);
        draw_text_box(0, 112, 240, &FONT_S, d, C_HI, 1);
    } else {
        xc_app_draw(&app, 1);
    }
}
/* the lazy save now: what the app's autosave would write once the notes are let go (the settings, the slots and the
 * sequence: one record) */
static int fm1core_pl_sync(void)
{
    xc_t *x = &app.x;
    if (x->changed == app.saved_changed && x->seq_changed == app.saved_seq && !app.pre_dirty)
        return 1;
    if (p_save(0, 0))
        return 0;
    app.saved_changed = x->changed;
    app.saved_seq = x->seq_changed;
    app.pre_dirty = 0;
    return 1;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u preset %u sounding %u seq_run %u", (unsigned)app.page, (unsigned)app.x.s.preset,
             (unsigned)app.x.sounding, (unsigned)app.x.seq_run);
}

#include "plat_glue.h"
#include "exit_end.h"
