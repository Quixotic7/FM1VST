/* SPDX-License-Identifier: GPL-3.0-only */
/* The RAVE FM 2 core (https://github.com/MorrisKraken/ravefm2, the pinned, unmodified submodule cores/ravefm2, tag v2.0
 * = 0c7cc88): Maxime's early hardcore groovebox. Not a browser-unit Felucca fork (it has no web/emu): RAVE FM's own
 * code (firmware/rfm/engine: the sound, the music, the screens) is written against a small board API,
 * firmware/rfm/include/fm1.h, which the device serves from the Felucca / JIANT platform unit firmware/src/ravefm.c
 * (rfm_board.c, rfm_main.c: the HAL, the audio interrupt, the panel scan, the LCD's DMA, USB, the TRS jack, the flash
 * driver, the update entry) and the author's PC simulator from memory (tools/host/rfm_shot.c). This unit is that
 * board on the ABI, the engine's units compiled apart as tools/build_ravefm.py compiles them (core_ravefm2.cmake), in
 * the device's order:
 *
 *   ravefm.c / rfm_main.c / rfm_board.c        here
 *   rfm_main: tb_app_init, the audio on, the    init: the NOR image, MASTER's gain (rfm_knob_boot), tb_app_init
 *     loop: ota_service, the SysEx and MIDI     frame / idle (one device ms each): ota_service on the M-UPGRADE frame,
 *     rings drained, tb_app_tick                  the SysEx bytes reassembled (rfm_sysex_poll) and MIDI in
 *                                                 (rfm_midi_poll) to the app, then tb_app_tick (it paces its own
 *                                                 drawing: 30 a second)
 *   fm1_alnk0_irq: tb_engine_render(128),       audio(n): the same per 128 frames, Q23 * gain >> 8 (RFM_GAIN_MAX 181:
 *     MASTER's gain (Q8, a step a frame)          -3 dB, the engine's -3 dB ceiling at -6 dBFS), as int16 (>> 8)
 *   fm1_controls_read: fm1_in.notes / buttons,  the panel's keys and buttons (the same matrix order) and its taps, the
 *     fm1_enc_take (matrix order), MASTER        detents (matrix order: SELECT ALGORITHM K1..K4 PRESETS, as fm1.h), MASTER
 *     smoothed (x16, / 8)                         0..1023 smoothed the same way
 *   fm1_led_set / fm1_led_glow (0..13 buttons,  lit and glow per key id onto the panel by FM1_KEYMAP: lit full, the glow
 *     14..40 keys)                                (the backlight plane) at Felucca's DIM
 *   the screen: lcd.c (fill, blit, the bands)   one RGB565 frame buffer (native order; blit_be's pixels swapped back),
 *                                                 copied to the panel after each tick that drew
 *   the flash: FL_DATA_LO..HI (0x97000..       the same 292 KiB of the NOR image; fm1_flash_ptr reads it in place (the
 *     0xE0000), XIP reads in place                user's breaks, played from flash)
 *   usb.c / ota.c (FELUCCA_OTA 1)              the M-UPGRADE identity: ota.c through common/sysex_ota.h, FELUCCA_ID
 *                                                 "FM-1_RAVEFM2" (build_ravefm.py PRODUCT)
 *
 * The second core (FELUCCA_DUAL_CORE: the synths' voices, the reverb and the delay handed to it, a block behind):
 * tb_engine_mc_avail says none, so the engine runs them on the one core in the block, as its PC simulator does by
 * default. The load steps (tb_heavy: the synths thinned past 85 % / 95 % of a block) never come: simulated time.
 * Not here (hardware): the TRS jack, the battery (900 of 1023, as the simulator), the crash and hang screens, the boot
 * guard, the OCT- + OCT+ way to UBOOT (taken: the core halts), the screen's DMA timing.
 *
 * Macros and statics here are fm1core_rf_-prefixed. */
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the 1 MiB image */
#include "version.h"
#include "exit.h"                         /* exit / atexit -> fm1core_exit / fm1core_atexit (common/exit.h) */
#include "env.h"
#include "sysex.h"                        /* (core-glue/common) the frame buffer and the reply ring */

#include "../../cores/ravefm2/firmware/rfm/include/fm1.h"
void tb_engine_render(int32_t *out, unsigned n);    /* rfm/engine/tb_engine.c: n stereo frames, Q23 */
void tb_app_init(void);
void tb_app_tick(void);
extern volatile uint8_t tb_heavy;
extern volatile uint8_t tb_app_stage, tb_app_page;

#define FELUCCA_ID "FM-1_RAVEFM2"         /* tools/build_ravefm.py PRODUCT (ravefm.c's default too) */

/* ---------------------------------------------------- the M-UPGRADE identity --- */
static fm1sx_in_t fm1core_rf_sxi;
static fm1sx_out_t fm1core_rf_sxo;
static uint32_t fm1core_rf_ms;            /* the device's milliseconds (fm1_ms) */
static int fm1core_rf_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
#define FM1SX_OTA_C "../../cores/ravefm2/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_rf_sxi
#define FM1SX_OTA_OUT fm1core_rf_sxo
#define FM1SX_OTA_MS() fm1core_rf_ms
#include "sysex_ota.h"

#include "exit_end.h"

/* ---- the glue's state ---- */
fm1panel_t fm1core_rf_panel;
#define FM1CORE_RF_PANEL (&fm1core_rf_panel)
#define FM1CORE_RF_HALF 128u              /* HALF_FRAMES: one render */
#define FM1CORE_RF_GAIN_MAX 181u          /* rfm_board.c RFM_GAIN_MAX */
#define FM1CORE_RF_FL_BASE 0x97000u       /* hal/fm1_flash.h FL_DATA_LO */
#define FM1CORE_RF_FL_SIZE (0xE0000u - 0x97000u)   /* .. FL_DATA_HI: 292 KiB */
static const int8_t fm1core_rf_keymap_t[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;   /* = fm1_input.h FM1_KEYMAP */
static uint8_t fm1core_rf_ready;
static uint32_t fm1core_rf_buttons, fm1core_rf_keys;            /* held, or tapped since the last read */
static int32_t fm1core_rf_enc[FM1P_NENC];                       /* detents owed, matrix order */
static int32_t fm1core_rf_knob = -1;                            /* rfm_board.c rfm_knob: the pot x16, smoothed */
static uint32_t fm1core_rf_gain, fm1core_rf_gain_target;
static uint8_t fm1core_rf_lit[41], fm1core_rf_glow[41], fm1core_rf_leds_dirty = 1;
static uint16_t fm1core_rf_fb[FM1P_LCD_W * FM1P_LCD_H];         /* the panel's RAM, native RGB565 */
static uint8_t fm1core_rf_fb_dirty;
static uint32_t fm1core_rf_halves, fm1core_rf_passes;
static uint32_t fm1core_rf_out[256], fm1core_rf_out_w, fm1core_rf_out_r;   /* USB-MIDI packets out */

/* ------------------------------------------------------------- the panel --- */
static int32_t fm1core_rf_pot(void)       /* the pot's reading, 0..1023 (none given: full) */
{
    const int32_t m = FM1CORE_RF_PANEL->master;
    return m > 0 ? (m > 1023 ? 1023 : m) : 1023;
}
static uint32_t fm1core_rf_gain_of(int32_t k10)   /* rfm_board.c rfm_gain_of: the square law */
{
    uint32_t k = k10 < 0 ? 0u : k10 > 1023 ? 1023u : (uint32_t)k10;
    return (k * k / 1023u) * FM1CORE_RF_GAIN_MAX / 1023u;
}
static void fm1core_rf_in(void)           /* held state and taps; the detents, always */
{
    fm1panel_t *p = FM1CORE_RF_PANEL;
    uint32_t i;
    fm1core_rf_keys |= (p->keys | fm1p_take_key_taps(p)) & ((1u << FM1P_NKEY) - 1u);
    fm1core_rf_buttons |= (p->buttons | fm1p_take_button_taps(p)) & ((1u << FM1P_NBTN) - 1u);
    for (i = 0; i < FM1P_NENC; i++)
        fm1core_rf_enc[i] += fm1p_take_enc(p, i);
}
void fm1_controls_init(void) {}
void fm1_controls_read(struct fm1_controls *s)
{
    fm1panel_t *p = FM1CORE_RF_PANEL;
    uint32_t e;
    if (!s)
        return;
    fm1core_rf_in();
    s->keys = fm1core_rf_keys;
    s->buttons = fm1core_rf_buttons;
    fm1core_rf_keys = p->keys & ((1u << FM1P_NKEY) - 1u);       /* (taps seen once; held ones stay) */
    fm1core_rf_buttons = p->buttons & ((1u << FM1P_NBTN) - 1u);
    for (e = 0; e < 7u; e++) {
        int32_t v = fm1core_rf_enc[e];
        fm1core_rf_enc[e] = 0;
        s->encoders[e] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
    }
    {                                     /* rfm_knob_poll: x16, an eighth of the way each read */
        const int32_t a = fm1core_rf_pot();
        fm1core_rf_knob = fm1core_rf_knob < 0 ? a * 16 : fm1core_rf_knob + (a * 16 - fm1core_rf_knob) / 8;
    }
    s->knob = (uint16_t)(fm1core_rf_knob / 16);
    s->battery = 900;                     /* (as the author's simulator: a charged battery) */
}
void tb_board_controls(const struct fm1_controls *c) { fm1core_rf_gain_target = fm1core_rf_gain_of(c->knob); }
void fm1_led_set(unsigned key, int on)
{
    if (key <= 40u && fm1core_rf_lit[key] != (on != 0))
        fm1core_rf_lit[key] = (uint8_t)(on != 0), fm1core_rf_leds_dirty = 1;
}
void fm1_led_glow(unsigned key, int on)
{
    if (key <= 40u && fm1core_rf_glow[key] != (on != 0))
        fm1core_rf_glow[key] = (uint8_t)(on != 0), fm1core_rf_leds_dirty = 1;
}
static void fm1core_rf_leds(void)         /* lit over glow, by FM1_KEYMAP */
{
    fm1panel_t *p = FM1CORE_RF_PANEL;
    int id;
    if (!fm1core_rf_leds_dirty)
        return;
    fm1core_rf_leds_dirty = 0;
    for (id = 0; id <= 40; id++)
        fm1p_led_id(p, &fm1core_rf_keymap_t[0][0], id,
                    fm1core_rf_lit[id] ? FM1P_LED_LIT : fm1core_rf_glow[id] ? FM1P_LED_DIM : FM1P_LED_OFF);
    p->led_play_green = p->led[FM1P_PLAY_GREEN_POS >> 3][(FM1P_PLAY_GREEN_POS & 7u) - 1u];
}
uint32_t fm1_millis(void) { return fm1core_rf_ms; }
void fm1_audio_stats_read(struct fm1_audio_stats *s)
{
    if (s) {
        memset(s, 0, sizeof *s);
        s->blocks = fm1core_rf_halves;
    }
}
unsigned tb_board_audio_load(int reset) { (void)reset; return 0; }   /* (simulated time: no load) */
unsigned tb_board_heap_free(void) { return 0; }

/* the second core: none (the engine runs its jobs itself, in the block) */
int tb_engine_mc_avail(void) { return 0; }
int tb_engine_mc_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn, (void)arg; return 0; }
int tb_engine_mc_wait(unsigned pct) { (void)pct; return 0; }
int tb_engine_mc_busy(void) { return 0; }
uint32_t tb_engine_ticks(void) { return 0; }
uint32_t tb_engine_block_ticks(void) { return 0; }
uint32_t tb_engine_c1_ticks(void) { return 0; }

/* ------------------------------------------------------------- the screen --- */
void fm1_screen_init(void) {}
void fm1_screen_fill(unsigned x, unsigned y, unsigned w, unsigned h, uint16_t c)
{
    unsigned i, j;
    for (j = y; j < y + h && j < FM1P_LCD_H; j++)
        for (i = x; i < x + w && i < FM1P_LCD_W; i++)
            fm1core_rf_fb[j * FM1P_LCD_W + i] = c;
    fm1core_rf_fb_dirty = 1;
}
static int fm1core_rf_valid(unsigned x, unsigned y, unsigned w, unsigned h, const void *px, size_t n)
{
    return px && w && h && x < 240u && y < 240u && w <= 240u - x && h <= 240u - y && n >= (size_t)w * h;
}
int fm1_screen_blit(unsigned x, unsigned y, unsigned w, unsigned h, const uint16_t *px, size_t n)
{
    unsigned i, j;
    if (!fm1core_rf_valid(x, y, w, h, px, n))
        return -1;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            fm1core_rf_fb[(y + j) * FM1P_LCD_W + x + i] = px[j * w + i];
    fm1core_rf_fb_dirty = 1;
    return 0;
}
int fm1_screen_submit(unsigned x, unsigned y, unsigned w, unsigned h, uint16_t *px, size_t n)
{
    return fm1_screen_blit(x, y, w, h, px, n);   /* (sent at once: never pending) */
}
int fm1_screen_pending(void) { return 0; }
void fm1_screen_blit_be(unsigned x, unsigned y, unsigned w, unsigned h, const uint16_t *px, unsigned stride)
{
    unsigned i, j;
    if (!px || !w || !h || x >= 240u || y >= 240u || w > 240u - x || h > 240u - y)
        return;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            const uint16_t v = px[j * stride + i];
            fm1core_rf_fb[(y + j) * FM1P_LCD_W + x + i] = (uint16_t)(v >> 8 | v << 8);
        }
    fm1core_rf_fb_dirty = 1;
}
void fm1_screen_sync(void) {}

/* ---------------------------------------------------------------- MIDI --- */
int fm1_midi_send(const uint8_t *m, size_t n)       /* rfm_board.c: USB-MIDI event packets (a host is there) */
{
    uint32_t pk[8], np = 0, i;
    if (!m || !n)
        return -1;
    if (m[0] == 0xF0u) {
        const uint32_t need = (uint32_t)(n + 2u) / 3u;
        if (256u - (fm1core_rf_out_w - fm1core_rf_out_r) < need)
            return -1;
        for (i = 0; i < n; i += 3u) {
            const uint32_t r = (uint32_t)n - i, cin = r > 3u ? 4u : r == 3u ? 7u : r == 2u ? 6u : 5u;
            uint32_t p = cin | (uint32_t)m[i] << 8;
            if (r > 1u)
                p |= (uint32_t)m[i + 1u] << 16;
            if (r > 2u)
                p |= (uint32_t)m[i + 2u] << 24;
            fm1core_rf_out[fm1core_rf_out_w++ % 256u] = p;
        }
        return 0;
    }
    if (m[0] >= 0xF8u)
        pk[np++] = 0xFu | (uint32_t)m[0] << 8;
    else if (m[0] >= 0x80u && m[0] < 0xF0u) {
        const uint32_t two = (m[0] & 0xE0u) == 0xC0u;
        if (n < (two ? 2u : 3u))
            return -1;
        pk[np++] = (uint32_t)(m[0] >> 4) | (uint32_t)m[0] << 8 | (uint32_t)m[1] << 16 | (two ? 0u : (uint32_t)m[2] << 24);
    } else
        return -1;
    if (256u - (fm1core_rf_out_w - fm1core_rf_out_r) < np)
        return -1;
    for (i = 0; i < np; i++)
        fm1core_rf_out[fm1core_rf_out_w++ % 256u] = pk[i];
    return 0;
}
/* in: the device's rings, drained by the main loop (rfm_midi_poll, rfm_sysex_poll) */
#define FM1CORE_RF_MQ 256u
static uint32_t fm1core_rf_mi[FM1CORE_RF_MQ], fm1core_rf_mi_w, fm1core_rf_mi_r;
#define FM1CORE_RF_SX_RING 1024u
#define FM1CORE_RF_SX_MAX 320u            /* rfm_board.c RFM_SX_MAX */
static uint8_t fm1core_rf_sx_ring[FM1CORE_RF_SX_RING], fm1core_rf_sx_msg[FM1CORE_RF_SX_MAX], fm1core_rf_sx_on;
static uint32_t fm1core_rf_sx_w, fm1core_rf_sx_r, fm1core_rf_sx_len;
static void fm1core_rf_sx_put(uint32_t b)
{
    if (fm1core_rf_sx_w - fm1core_rf_sx_r < FM1CORE_RF_SX_RING)
        fm1core_rf_sx_ring[fm1core_rf_sx_w++ % FM1CORE_RF_SX_RING] = (uint8_t)b;
}
static void fm1core_rf_sysex_poll(void)  /* rfm_board.c rfm_sysex_poll */
{
    while (fm1core_rf_sx_r != fm1core_rf_sx_w) {
        const uint8_t b = fm1core_rf_sx_ring[fm1core_rf_sx_r++ % FM1CORE_RF_SX_RING];
        if (b == 0xF0u) {
            fm1core_rf_sx_on = 1;
            fm1core_rf_sx_len = 0;
        } else if ((b & 0x80u) && b != 0xF7u) {
            fm1core_rf_sx_on = 0;
            continue;
        }
        if (!fm1core_rf_sx_on)
            continue;
        if (fm1core_rf_sx_len < FM1CORE_RF_SX_MAX)
            fm1core_rf_sx_msg[fm1core_rf_sx_len++] = b;
        else
            fm1core_rf_sx_on = 0;
        if (b == 0xF7u && fm1core_rf_sx_on) {
            fm1core_rf_sx_on = 0;
            fm1_app_sysex(fm1core_rf_sx_msg, fm1core_rf_sx_len);
        }
    }
}
static void fm1core_rf_midi_poll(void)   /* rfm_board.c rfm_midi_poll (source 1: USB) */
{
    while (fm1core_rf_mi_r != fm1core_rf_mi_w) {
        const uint32_t pkt = fm1core_rf_mi[fm1core_rf_mi_r++ % FM1CORE_RF_MQ], cin = pkt & 15u;
        const uint32_t n = cin == 0xFu ? 1u : cin == 0xCu || cin == 0xDu ? 2u : 3u;
        uint8_t m[3];
        m[0] = (uint8_t)(pkt >> 8);
        m[1] = (uint8_t)(pkt >> 16);
        m[2] = (uint8_t)(pkt >> 24);
        fm1_app_midi_received(1u, m, n);
    }
}

/* ------------------------------------------------------------- the flash --- */
static int fm1core_rf_fl_in(uint32_t off, size_t n) { return off <= FM1CORE_RF_FL_SIZE && n <= FM1CORE_RF_FL_SIZE - off; }
uint32_t fm1_flash_size(void) { return FM1CORE_RF_FL_SIZE; }
const uint8_t *fm1_flash_ptr(uint32_t off)
{
    return off < FM1CORE_RF_FL_SIZE ? fm1nor_flash() + FM1CORE_RF_FL_BASE + off : 0;
}
int fm1_flash_read(uint32_t off, void *d, size_t n)
{
    if (!d || !fm1core_rf_fl_in(off, n))
        return FM1_FLASH_INVALID;
    return n && fm1nor_read(FM1CORE_RF_FL_BASE + off, d, (uint32_t)n) ? FM1_FLASH_IO : FM1_FLASH_OK;
}
int fm1_flash_write(uint32_t off, const void *src, size_t n)
{
    if (!src || !fm1core_rf_fl_in(off, n))
        return FM1_FLASH_INVALID;
    return n && fm1nor_prog_span(FM1CORE_RF_FL_BASE + off, src, (uint32_t)n) ? FM1_FLASH_IO : FM1_FLASH_OK;
}
int fm1_flash_erase(uint32_t off)
{
    if ((off & (FM1_FLASH_SECTOR_BYTES - 1u)) || !fm1core_rf_fl_in(off, FM1_FLASH_SECTOR_BYTES))
        return FM1_FLASH_INVALID;
    return fm1nor_erase(FM1CORE_RF_FL_BASE + off) ? FM1_FLASH_IO : FM1_FLASH_OK;
}

/* ------------------------------------------------------- entry points --- */
int fm1core_rf_halted(void) { return fm1core_halted(); }
void fm1core_rf_shutdown(void) { fm1core_run_exit(); }

void fm1core_rf_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}

void fm1core_rf_init(int demo)
{
    fm1panel_t *p = FM1CORE_RF_PANEL;
    (void)demo;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_open();
    fm1sx_in_init(&fm1core_rf_sxi, fm1core_rf_sx_accept);
    fm1sx_out_reset(&fm1core_rf_sxo);
    fm1p_panel_default(p);                /* (RAVE FM reads the raw matrix: no calibration of its own) */
    fm1core_rf_ms = 0;
    fm1core_rf_knob = fm1core_rf_pot() * 16;   /* rfm_knob_boot: the first half at the knob's level */
    fm1core_rf_gain = fm1core_rf_gain_target = fm1core_rf_gain_of(fm1core_rf_pot());
    fm1_screen_fill(0, 0, FM1P_LCD_W, FM1P_LCD_H, 0);
    tb_app_init();                        /* RAVE FM: its sound, its projects' index, the boot screen */
    fm1core_rf_ready = 1;
    p->ready = 1;
    fm1core_rf_in();                      /* (held at power-on: in the input from the start) */
    fm1core_rf_leds();
    fm1p_lcd_out_native(p, fm1core_rf_fb);
}

void fm1core_rf_tick(uint32_t ms)
{
    if (fm1core_halted() || !fm1core_rf_ready)
        return;
    fm1core_rf_ms = ms;
    fm1core_rf_in();
}

static uint32_t fm1core_rf_way_t0;
static void fm1core_rf_main(void)        /* rfm_main's loop, one pass per device ms */
{
    fm1panel_t *p = FM1CORE_RF_PANEL;
    if (fm1core_halted() || !fm1core_rf_ready)
        return;
    fm1core_rf_in();
    if ((p->buttons & 3u) != 3u || p->keys)
        fm1core_rf_way_t0 = fm1core_rf_ms;   /* OCT- + OCT+ held 5 s, nothing else: the way out (UBOOT) */
    else if (fm1core_rf_ms - fm1core_rf_way_t0 > 5000u) {
        printf("%s: UBOOT\n", FM1CORE_ID);
        fm1core_exit(3);
        return;
    }
    ota_service();                        /* the updater's handshake */
    fm1core_rf_sysex_poll();
    fm1core_rf_midi_poll();
    tb_app_tick();
    fm1core_rf_passes++;
    fm1core_rf_leds();
    if (fm1core_rf_fb_dirty) {
        fm1core_rf_fb_dirty = 0;
        fm1p_lcd_out_native(p, fm1core_rf_fb);
    }
}
void fm1core_rf_frame(void) { fm1core_rf_main(); }
void fm1core_rf_idle(void) { fm1core_rf_main(); }

void fm1core_rf_audio(int16_t *out, uint32_t frames)
{
    static int32_t o[2u * FM1CORE_RF_HALF];
    if (fm1core_halted() || !fm1core_rf_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        return;
    }
    while (frames) {
        const uint32_t n = frames > FM1CORE_RF_HALF ? FM1CORE_RF_HALF : frames;
        uint32_t i, g = fm1core_rf_gain;
        const uint32_t gt = fm1core_rf_gain_target;
        tb_engine_render(o, n);
        for (i = 0; i < n; i++) {             /* fm1_alnk0_irq: MASTER's gain, a step a frame */
            int32_t l, r;
            if (g < gt)
                g++;
            else if (g > gt)
                g--;
            l = ((o[2u * i] * (int32_t)g) >> 8) >> 8;
            r = ((o[2u * i + 1u] * (int32_t)g) >> 8) >> 8;
            out[2u * i] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
            out[2u * i + 1u] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
        }
        fm1core_rf_gain = g;
        fm1core_rf_halves++;
        out += 2u * n;
        frames -= n;
    }
}

int fm1core_rf_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 0xFu;
    if (fm1core_halted() || !fm1core_rf_ready)
        return 1;
    if (cin >= 0x4u && cin <= 0x7u) {     /* SysEx: every byte to RAVE FM (usb.c RFM_SYSEX_BYTE) and the frame to the
                                           * updater's handshake */
        const uint32_t nb = cin == 0x4u || cin == 0x7u ? 3u : cin == 0x6u ? 2u : 1u;
        uint32_t i;
        if (fm1sx_in_would_refuse(&fm1core_rf_sxi, pkt))
            return 0;
        for (i = 0; i < nb; i++)
            fm1core_rf_sx_put((pkt >> (8u + 8u * i)) & 0xFFu);
        fm1sx_in_pkt(&fm1core_rf_sxi, pkt);
        return 1;
    }
    if (cin < 0x8u && cin != 0x2u && cin != 0x3u)
        return 1;                         /* (misc / reserved CINs: dropped) */
    if (fm1core_rf_mi_w - fm1core_rf_mi_r >= FM1CORE_RF_MQ)
        return 0;                         /* (full: retry) */
    fm1core_rf_mi[fm1core_rf_mi_w++ % FM1CORE_RF_MQ] = pkt;
    return 1;
}
int fm1core_rf_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted())
        return 0;
    if (fm1sx_take(&fm1core_rf_sxo, pkt))
        return 1;
    if (fm1core_rf_out_r != fm1core_rf_out_w) {
        *pkt = fm1core_rf_out[fm1core_rf_out_r++ % 256u];
        return 1;
    }
    return 0;
}

void fm1core_rf_dump(void)
{
    printf("%s: ms %u  halves %u passes %u  stage %u page %u  knob %d gain %u  flash: %s\n", FM1CORE_ID,
           (unsigned)fm1core_rf_ms, (unsigned)fm1core_rf_halves, (unsigned)fm1core_rf_passes, (unsigned)tb_app_stage,
           (unsigned)tb_app_page, (int)(fm1core_rf_knob / 16), (unsigned)fm1core_rf_gain,
           fm1nor_path()[0] ? fm1nor_path() : "RAM only");
}
void fm1core_rf_ui_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u", (unsigned)tb_app_page);
}
void fm1core_rf_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
const int8_t *fm1core_rf_keymap(void) { return &fm1core_rf_keymap_t[0][0]; }

/* ---- the flash (fm1core.h ABI 2) ---- */
uint8_t *fm1core_rf_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_rf_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_rf_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
/* RAVE FM saves only on a press of SAVE (rfm_board.c's note), at once: nothing waits */
int fm1core_rf_flash_sync(void) { return 1; }
