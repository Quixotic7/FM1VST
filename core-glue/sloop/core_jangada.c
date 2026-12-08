/* SPDX-License-Identifier: GPL-3.0-only */
/* The Jangada core unit (https://github.com/zednaked/jangada, the pinned, unmodified submodule cores/jangada): the
 * firmware (jangada_fw.c, jangada_firmware.h, the SLOOP family's sloop_hal.h with jangada_hal.h, over the submodule)
 * built as one translation unit with the glue that translates to and from the ABI's panel (core-api/fm1core.h): the
 * SLOOP family's sloop_core.c, unchanged but for its firmware file (jangada_fw.c):
 *   input    at the top of tick / frame / idle: the held keys and buttons, the taps (a press now, its release on
 *            the next tick), the encoder detents (matrix order, taken), MASTER (the pot, 0..1023)
 *   output   after init / frame / idle: the LEDs as levels (fm1_led lit = LIT, fm1_led_dim the glow = DIM,
 *            fm1_led_bg the backlight = FAINT at menu LIGHTS HIGH, dimmer at LOW / MID (fm1_led_bg_ns)) and the LCD
 *            (big-endian RGB565 as sent, counted)
 *   exit()   common/exit.h: a reboot / UBOOT halts the core (halted() = 0x100 | code), shutdown runs the handlers
 *   flash    common/nor.c's image
 * The identity: FM-1_910 and the version 1.0.1 (the release workflow's ./build.sh --release 1.0.1: tools/build.py
 * PRODUCT "FM-1_9" + X + Y, FELUCCA_VERSION "1.0.1"); FELUCCA_DATE the tag commit's (build.py build_date: the last
 * commit's date, as __DATE__ prints it). */
#define FELUCCA_ID "FM-1_910"
#define FELUCCA_VERSION "1.0.1"
#define FELUCCA_DATE "Oct 16 2026"
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "exit.h"
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

#include "jangada_fw.c"

#include "exit_end.h"

/* ---- the glue (hidden: reached only through the descriptor) ---- */
fm1panel_t fm1core_sl_panel;
#define FM1CORE_SL_PANEL (&fm1core_sl_panel)
static fm1p_edges_t fm1core_sl_keys_e, fm1core_sl_btn_e;   /* (taps: a press this tick, the release the next) */

static void fm1core_sl_in(void)                  /* MASTER (frame and idle read it too) */
{
    fm1core_sl_fw_master(FM1CORE_SL_PANEL->master);
}
static void fm1core_sl_out(void)
{
    fm1panel_t *p = FM1CORE_SL_PANEL;
    /* the backlight: FAINT at menu LIGHTS HIGH (a 2000 ns pulse a frame), dimmer for LOW / MID (500 / 1000 ns) */
    const uint32_t bg = fm1_led_bg_ns ? (fm1_led_bg_ns >= 2000u ? FM1P_LED_FAINT
                                         : 3u + (FM1P_LED_FAINT - 3u) * fm1_led_bg_ns / 2000u) : 0u;
    uint32_t c, l, changed = 0, br;
    {   /* Jangada's breathing LEDs (fm1_input.h): a smoothstep squared up to ~60 % of lit and back, ~1.1 s a cycle */
        const uint32_t ph = fm1_ms % FM1_BREATH_FRAMES, half = FM1_BREATH_FRAMES / 2u;
        const uint32_t t = (ph < half ? ph : FM1_BREATH_FRAMES - ph) * 256u / half;   /* 0..256 */
        const uint32_t s = t * t * (768u - 2u * t) >> 16;                              /* smoothstep, 0..256 */
        br = (s * s >> 8) * (FM1P_LED_LIT * 6u / 10u) >> 8;
    }
    for (c = 0; c < FM1P_NCOL; c++)
        for (l = 0; l < FM1P_NLINE; l++) {
            const uint32_t bit = 1u << (l + 1u);
            const int id = FM1_KEYMAP[l + 1u][c];
            uint32_t v = (fm1_led[c] & bit) ? FM1P_LED_LIT
                       : (fm1_led_dim[c] & bit) ? FM1P_LED_DIM
                       : (fm1_led_bg[c] & bit) ? bg : FM1P_LED_OFF;
            if ((fm1_led_breath[c] & bit) && br > v)
                v = br;                           /* (Jangada: breathing, its level now) */
            if (id >= 0 && fm1_led_lv[id]) {      /* (sloop_hal.h's soft levels: never set by Jangada) */
                const uint32_t lv = fm1_led_lv[id] > 16u ? 255u : fm1_led_lv[id] * 255u / 16u;
                if (lv > v)
                    v = lv;
            }
            if (p->led[c][l] != v) {
                p->led[c][l] = (uint8_t)v;
                changed = 1;
            }
        }
    {
        const uint8_t g = p->led[FM1P_PLAY_GREEN_POS >> 3][(FM1P_PLAY_GREEN_POS & 7u) - 1u];
        if (p->led_play_green != g)
            p->led_play_green = g;
    }
    (void)changed;
    fm1p_lcd_out(p, fm1core_sl_lcd, fm1core_sl_lcd_writes);
}

int fm1core_sl_halted(void) { return fm1core_halted(); }
void fm1core_sl_shutdown(void) { fm1core_run_exit(); }

void fm1core_sl_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    fm1core_exit_cleanup = fm1nor_close;  /* (exit: the flash file closed, later writes RAM only) */
    fm1core_sl_fw_options(flash_path, no_flash, save_on_exit, headless);
}
int fm1core_sl_boot_options(int fail, const char *reason, int stage)
{
    return fm1core_sl_fw_boot_options(fail, reason, stage);
}
void fm1core_sl_init(int demo)
{
    fm1panel_t *p = FM1CORE_SL_PANEL;
    fm1core_exit_cleanup = fm1nor_close;
    if (p->master)
        fm1core_sl_fw_master(p->master);
    fm1core_sl_fw_init(demo);
    fm1p_panel_default(p);                        /* (the halted guard: still a valid table) */
    if (fm1core_halted())
        return;
    fm1core_sl_fw_panel_table(p->btn_id, p->enc_id, p->enc_dir);
    if (!p->master)
        p->master = fm1core_sl_master;            /* the firmware's default MASTER (fm1_adc_read's) */
    p->ready = 1;
    fm1core_sl_out();
}
void fm1core_sl_tick(uint32_t ms)
{
    fm1panel_t *p = FM1CORE_SL_PANEL;
    int32_t enc[FM1P_NENC];
    uint32_t i, keys, buttons;
    if (fm1core_halted())
        return;
    fm1core_sl_in();
    keys = fm1p_edges(&fm1core_sl_keys_e, p->keys, fm1p_take_key_taps(p), NULL, NULL);
    buttons = fm1p_edges(&fm1core_sl_btn_e, p->buttons, fm1p_take_button_taps(p), NULL, NULL);
    for (i = 0; i < FM1P_NENC; i++)
        enc[i] = fm1p_take_enc(p, i);
    fm1core_sl_fw_tick(ms, buttons, keys, enc);
}
void fm1core_sl_frame(void)
{
    if (fm1core_halted())
        return;
    fm1core_sl_in();
    fm1core_sl_fw_frame();
    if (!fm1core_halted())
        fm1core_sl_out();
}
void fm1core_sl_idle(void)
{
    if (fm1core_halted())
        return;
    fm1core_sl_in();
    fm1core_sl_fw_idle();
    fm1core_sl_out();
}
void fm1core_sl_audio(int16_t *stereo, uint32_t frames)
{
    if (fm1core_halted())
        memset(stereo, 0, (size_t)frames * 2u * sizeof *stereo);
    else
        fm1core_sl_fw_audio(stereo, frames);
}
int fm1core_sl_midi_in(uint32_t pkt) { return fm1core_halted() ? 1 : fm1core_sl_fw_midi_in(pkt); }
int fm1core_sl_midi_out_take(uint32_t *pkt) { return fm1core_halted() ? 0 : fm1core_sl_fw_midi_out_take(pkt); }
void fm1core_sl_dump(void) { fm1core_sl_fw_dump(); }
void fm1core_sl_stats(uint32_t *shed, uint32_t *cpu_pct) { fm1core_sl_fw_stats(shed, cpu_pct); }
void fm1core_sl_ui_info(char *buf, uint32_t n) { fm1core_sl_fw_ui_info(buf, n); }
const int8_t *fm1core_sl_keymap(void) { return &FM1_KEYMAP[0][0]; }

/* ---- the flash (fm1core.h ABI 2): common/nor.c ---- */
uint8_t *fm1core_sl_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_sl_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_sl_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_sl_flash_sync(void)
{
    if (fm1core_halted() || !FM1CORE_SL_PANEL->ready)
        return 1;
    return fm1core_sl_fw_flash_sync();
}
