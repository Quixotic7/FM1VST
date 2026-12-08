/* SPDX-License-Identifier: GPL-3.0-only */
/* The PT/FM core (https://github.com/hitosu/ptfm, tag v1.2 = b83a269, the pinned, unmodified submodule cores/ptfm):
 * Vasily Kazantsev's tracker (Pocket Tracker / Fusion Machine: patterns up to 16 tracks wide on DX7, Juno-106,
 * TB-303, CHIP engines and samples, FUSION, LOOPS, two DJ decks, effects, automations, MIDI). Not a Felucca fork: a
 * portable app (fw/core: app_init / app_poll / app_audio / app_sysex over fw/core/plat.h), compiled here as its own
 * units as emulator/build.py builds them (core_ptfm.cmake EXTRA_SOURCES), and this unit is plat.h on the ABI, after
 * the author's own browser platform, emulator/plat_web.c (whose notes hold here) and the device's fw/device/main.c:
 *
 *   plat_web.c / main.c                     here
 *   web_ms: a main-loop pass a millisecond  idle / frame: one device ms each: the SysEx frame waiting (PT/FM's
 *     when the main loop is free (a screen    F0 7D 50 54 to app_sysex, as main.c sysex_route), app_poll when the main
 *     transfer, an erase or a program keep    loop is free (the same busy model: the screen's rows 262 ns a byte, an
 *     it busy as on the FM-1), the halves     erase 17.1 ms, a program ~1.9 ms), then the halves due
 *     due: app_audio(256), out_convert        app_audio(256) and the device's last stage (fw/device/out.h: MASTER
 *     (MASTER squared, LINE GAIN, mono,       squared, LINE GAIN, OUTPUT mono, the soft ceiling: the codec's 24-bit
 *     the ceiling)                            words), >> 8 into the ABI's s16 (Q15 = the codec's full scale)
 *   plat_input: buttons by the FM-1's ids,  the panel's matrix buttons (= plat.h's B_*), keys, the matrix encoders
 *     the knobs' clicks, MASTER               (= plat.h's K_*: SELECT ALG K1..K4 PRESETS), MASTER (the pot, or a MIDI
 *                                             knob learned onto it until the pot moves: main.c's pot_at_midi)
 *   plat_led: a level an id; main.c's       the levels as main.c's scan shows them: 96 and up lit, under it the dim
 *     leds_apply: lit / dim planes            glow (two levels, as the FM-1)
 *   the flash: 1 MiB, the user area         the NOR image (common/nor.c), writable at 0x93000..0xE0000 and
 *     0x93000..0xE0000, 0xE5000..0xFF000      0xE5000..0xFF000 only; below plat_fw_end (the 1.2 release's image end,
 *                                             0x904F8, as its released emulator) the firmware's bytes read as 0x00
 *   MIDI: USB-MIDI in / out                 midi_in: channel messages, song position, realtime to plat_midi_rx (USB);
 *                                             SysEx frames to the SysEx buffer (common/sysex.h); out: the SysEx replies
 *                                             first, then plat_midi_tx's messages
 *   the second core (plat_web.c: jobs run   the same: core 2 "on" 2 s after power-on with SETTINGS' SECOND CORE, a
 *     at once, its time core 2's)             job run where it is handed over (one thread here), so VOICES 16 is 16
 *
 * Not here (hardware): USB audio (RECORD's tap is never set), the MIDI IN jack, the keys' sensed velocity (a host's
 * key velocity is used when KEYS VELOCITY is not CONSTANT; else KEYS VOLUME), the battery (-1: not known), the
 * update path (the M-UPGRADE handshake and update mode: the installer's identity FM-1_7101 is not answered), the
 * freeze and crash records, the core supplies, the debug build's part. The text tables are the plain ones (the
 * device's build packs them, fw/tools/gen_texts.py --rewrite; the author's UI tests compare both and they draw the
 * same screens). FACTORY RESET's restart halts the core (exit 0): the host powers it on again, the flash kept.
 *
 * Statics here are fm1core_pt_-prefixed (the app's names are plat_*, app_*, ui_*, player_*, store_* ..). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the 1 MiB image */
#include "version.h"
#include "exit.h"                         /* exit -> fm1core_exit (common/exit.h) */
#include "exit_end.h"
#define FM1SX_IN_MAX 1024u                /* (main.c: a PT/FM message fits OTA_FRAME_MAX + 2 <= 1024) */
#include "sysex.h"                        /* (core-glue/common) the frame buffer and the reply ring */

#include "plat.h"
#include "app.h"
#include "ui_core.h"
#include "../../cores/ptfm/fw/device/out.h"   /* the analog out's last stage (portable, header-only) */

#ifndef PTFM_VERSION
#define PTFM_VERSION "1.2"                /* fw/VERSION: fw/tools/build.py --release's */
#endif
#define FM1CORE_PT_FW_END 0x904F8u        /* the 1.2 release's image end (dist/emulator/ptfm.wasm.js fwEnd 591096) */
#define FM1CORE_PT_HALF_US ((uint32_t)((uint64_t)PLAT_HALF * 1000000u / PLAT_RATE))   /* 5804 */
#define FM1CORE_PT_RING 4096u             /* frames made, waiting for the host (stereo s16) */
#define FM1CORE_PT_MIDI_IN 256u
#define FM1CORE_PT_MIDI_OUT 512u
#define FM1CORE_PT_C2_START_MS 2000u      /* plat_web.c: core 2 ready 2 s after power-on */

fm1panel_t fm1core_pt_panel;
#define FM1CORE_PT_PANEL (&fm1core_pt_panel)
static const int8_t fm1core_pt_keymap_t[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;   /* = hal/fm1_input.h FM1_KEYMAP */
static uint8_t fm1core_pt_ready;

/* ---------------------------------------------------------------- time --- */
static uint64_t fm1core_pt_us;            /* the device's time */
static uint64_t fm1core_pt_main_us;       /* the main loop's: ahead while it draws or writes the flash */
static uint8_t fm1core_pt_in_main;        /* the main loop is running (its time for plat_us) */
static uint32_t fm1core_pt_ms;            /* milliseconds since power-on */
static uint64_t fm1core_pt_samples;       /* (the halves due: 44100 a second against 1000 ms) */
static uint32_t fm1core_pt_halves, fm1core_pt_passes;

uint32_t plat_ms(void) { return fm1core_pt_ms; }
uint32_t plat_us(void) { return (uint32_t)(fm1core_pt_in_main ? fm1core_pt_main_us : fm1core_pt_us); }
static void fm1core_pt_busy(uint32_t us)  /* the main loop is taken this long (drawing, the flash) */
{
    if (fm1core_pt_in_main)
        fm1core_pt_main_us += us;
}

/* --------------------------------------------------------------- input --- */
static uint32_t fm1core_pt_buttons, fm1core_pt_notes;     /* held, or tapped since the last plat_input */
static int32_t fm1core_pt_knobs[K_COUNT], fm1core_pt_knobs_pre[K_COUNT];
static uint8_t fm1core_pt_pre_on;
static int32_t fm1core_pt_master10 = 1023;               /* MASTER now (main.c master10) */
static int32_t fm1core_pt_pot = -1;                       /* the pot as last read; a change takes MASTER back */
static int fm1core_pt_curve;                              /* SETTINGS' KEYS VELOCITY (0 CONSTANT) */

static int16_t fm1core_pt_clamp16(int32_t s) { return (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s); }
static void fm1core_pt_in(void)          /* the panel into the latch: held state and taps, the clicks, MASTER */
{
    fm1panel_t *p = FM1CORE_PT_PANEL;
    const uint32_t b = (p->buttons | fm1p_take_button_taps(p)) & ((1u << B_COUNT) - 1u);
    const uint32_t k = (p->keys | fm1p_take_key_taps(p)) & ((1u << 27) - 1u);
    uint32_t i;
    if (((b & ~fm1core_pt_buttons) || (k & ~fm1core_pt_notes)) && !fm1core_pt_pre_on) {
        for (i = 0; i < K_COUNT; i++)     /* (a new press: the clicks so far came before it, plat.h knob_pre) */
            fm1core_pt_knobs_pre[i] = fm1core_pt_knobs[i];
        fm1core_pt_pre_on = 1;
    }
    fm1core_pt_buttons |= b;
    fm1core_pt_notes |= k;
    for (i = 0; i < K_COUNT; i++)
        fm1core_pt_knobs[i] += fm1p_take_enc(p, i);   /* (the scan's encoders are plat.h's knobs: main.c) */
    if (p->master > 0 && p->master != fm1core_pt_pot) {
        fm1core_pt_pot = p->master;
        fm1core_pt_master10 = p->master > 1023 ? 1023 : p->master;
    }
}
void plat_input(plat_input_t *in)
{
    fm1panel_t *p = FM1CORE_PT_PANEL;
    int k;
    in->buttons = fm1core_pt_buttons;
    in->notes = fm1core_pt_notes;
    fm1core_pt_buttons = p->buttons & ((1u << B_COUNT) - 1u);   /* (taps seen once; held ones stay) */
    fm1core_pt_notes = p->keys & ((1u << 27) - 1u);
    for (k = 0; k < K_COUNT; k++) {
        in->knob[k] = fm1core_pt_clamp16(fm1core_pt_knobs[k]);
        in->knob_pre[k] = fm1core_pt_clamp16(fm1core_pt_pre_on ? fm1core_pt_knobs_pre[k] : fm1core_pt_knobs[k]);
        fm1core_pt_knobs[k] = 0;
    }
    fm1core_pt_pre_on = 0;
    in->master = (uint16_t)fm1core_pt_master10;
}
uint32_t plat_notes(void) { return FM1CORE_PT_PANEL->keys & ((1u << 27) - 1u); }
void plat_key_touch(int curve) { fm1core_pt_curve = curve >= 1 && curve <= 3 ? curve : 0; }
int plat_key_vel(int n)                  /* a host's velocity (fm1panel_t key_vel), when KEYS VELOCITY reads one */
{
    if (n < 0 || n >= 27 || !fm1core_pt_curve)
        return 0;
    return fm1p_vel(FM1CORE_PT_PANEL, (uint32_t)n, 0);
}
int plat_key_reading(int n) { (void)n; return 0; }   /* (no driven readings: no aftertouch from the keys) */
void plat_master_set(uint16_t v) { fm1core_pt_master10 = v > 1023u ? 1023 : (int32_t)v; }   /* (until the pot moves) */

/* ---------------------------------------------------------------- LEDs --- */
static uint8_t fm1core_pt_leds[LED_COUNT];
static uint8_t fm1core_pt_leds_dirty = 1;
void plat_led(int id, uint8_t level)
{
    if (id >= 0 && id < LED_COUNT && fm1core_pt_leds[id] != level) {
        fm1core_pt_leds[id] = level;
        fm1core_pt_leds_dirty = 1;
    }
}
static void fm1core_pt_leds_out(void)    /* main.c leds_apply: 96 and up lit, under it the dim glow */
{
    fm1panel_t *p = FM1CORE_PT_PANEL;
    int i;
    if (!fm1core_pt_leds_dirty)
        return;
    fm1core_pt_leds_dirty = 0;
    for (i = 0; i < LED_COUNT; i++) {
        const uint8_t v = fm1core_pt_leds[i] >= 96u ? FM1P_LED_LIT : fm1core_pt_leds[i] ? FM1P_LED_DIM : FM1P_LED_OFF;
        int c, l;
        if (i == LED_PLAY_G)
            p->led_play_green = v;
        else if (fm1p_led_pos(&fm1core_pt_keymap_t[0][0], i, &c, &l))
            p->led[c][l] = v;
    }
}

/* -------------------------------------------------------------- screen --- */
void plat_lcd_rows(int y, int h, const uint16_t *px)
{
    fm1panel_t *p = FM1CORE_PT_PANEL;
    uint32_t i, n;
    if (y < 0) {
        px -= y * PLAT_W;
        h += y;
        y = 0;
    }
    if (y + h > PLAT_H)
        h = PLAT_H - y;
    if (h <= 0)
        return;
    n = (uint32_t)h * PLAT_W;
    for (i = 0; i < n; i++)               /* (the panel's RAM: big-endian as sent) */
        p->lcd[(uint32_t)y * PLAT_W + i] = (uint16_t)(px[i] >> 8 | px[i] << 8);
    p->lcd_writes++;
    fm1core_pt_busy(n * 2u * 262u / 1000u);   /* (plat_web.c: 60 MHz SPI and the drawing, ~30.2 ms a full frame) */
}
int plat_screen_lost(void) { return 0; }  /* (no screen of the platform's own: no update here) */

/* --------------------------------------------------------------- audio --- */
static int16_t fm1core_pt_half[PLAT_HALF * 2];
static int32_t fm1core_pt_conv[PLAT_HALF * 2];
static int16_t fm1core_pt_ring[FM1CORE_PT_RING * 2u];
static uint32_t fm1core_pt_ring_w, fm1core_pt_ring_r;
static int fm1core_pt_mono, fm1core_pt_line_db;
static int fm1core_pt_c2_sw = 1;          /* SETTINGS' SECOND CORE */
void plat_output(int mono, int line_gain_db)
{
    fm1core_pt_mono = mono;
    fm1core_pt_line_db = line_gain_db;
}
void plat_usb_gain(int db) { (void)db; }  /* (no USB audio) */
void plat_cpu(plat_cpu_t *c, int reset)
{
    (void)reset;
    memset(c, 0, sizeof *c);
    c->half_us = FM1CORE_PT_HALF_US;
    c->halves = fm1core_pt_halves;
    c->c2_state = !fm1core_pt_c2_sw ? PLAT_C2_OFF : fm1core_pt_ms < FM1CORE_PT_C2_START_MS ? PLAT_C2_STARTING : PLAT_C2_ON;
}
int plat_c2_half(void) { return fm1core_pt_ms >= FM1CORE_PT_C2_START_MS && fm1core_pt_c2_sw; }
void plat_c2_post(void (*job)(uint32_t), uint32_t j) { job(j); }   /* (one thread: the job at once, the device's order) */
void plat_c2_enable(int on) { fm1core_pt_c2_sw = on != 0; }
int plat_c2_wait(void) { return 0; }
void plat_supplies(int stock) { (void)stock; }
void plat_ram(plat_ram_t *r) { r->total = 512u * 1024u; r->ram_text = 4096u; r->variables = 49024u; r->screen = 3840u; }

static void fm1core_pt_one_half(void)    /* the audio interrupt's work: a half, through the device's last stage */
{
    uint32_t k;
    app_audio(fm1core_pt_half, PLAT_HALF);
    out_convert(fm1core_pt_half, fm1core_pt_conv, PLAT_HALF,
                (out_master_q12(fm1core_pt_master10) * out_line_gain_q12(fm1core_pt_line_db)) >> 12, fm1core_pt_mono);
    for (k = 0; k < PLAT_HALF; k++) {     /* (the codec's 24-bit words as s16: Q15 = its full scale) */
        const uint32_t i = (fm1core_pt_ring_w++ % FM1CORE_PT_RING) * 2u;
        fm1core_pt_ring[i] = (int16_t)(fm1core_pt_conv[2u * k] >> 8);
        fm1core_pt_ring[i + 1u] = (int16_t)(fm1core_pt_conv[2u * k + 1u] >> 8);
    }
    fm1core_pt_halves++;
}

/* --------------------------------------------------------------- flash --- */
#define FM1CORE_PT_USER1 0x093000u
#define FM1CORE_PT_USER1_END 0x0E0000u
#define FM1CORE_PT_USER2 0x0E5000u
#define FM1CORE_PT_USER2_END 0x0FF000u
uint32_t plat_fw_end(void) { return FM1CORE_PT_FW_END; }
static int fm1core_pt_writable(uint32_t addr, uint32_t n)   /* the user area: the device writes nothing else */
{
    const uint32_t end = addr + n;
    if (end < addr)
        return 0;
    if (addr >= FM1CORE_PT_USER1 && end <= FM1CORE_PT_USER1_END)
        return 1;
    return addr >= FM1CORE_PT_USER2 && end <= FM1CORE_PT_USER2_END;
}
const uint8_t *plat_flash_ptr(uint32_t addr)
{
    return addr >= FM1CORE_PT_USER1 && addr < FM1CORE_PT_USER2_END ? fm1nor_flash() + addr : 0;
}
int plat_flash_read(uint32_t addr, void *dst, uint32_t n)
{
    uint32_t below;
    if (addr >= 0x100000u || n > 0x100000u - addr)
        return -1;
    below = addr < FM1CORE_PT_FW_END ? (FM1CORE_PT_FW_END - addr < n ? FM1CORE_PT_FW_END - addr : n) : 0u;
    memset(dst, 0x00, below);             /* (the firmware's image: written, not this core's to show) */
    if (n > below)
        memcpy((uint8_t *)dst + below, fm1nor_flash() + addr + below, n - below);
    if (addr < FM1CORE_PT_USER1)          /* direct reads: ~6 us + 0.72 us a byte, in 256-B windows */
        fm1core_pt_busy((n + 255u) / 256u * 6u + n * 72u / 100u);
    return 0;
}
int plat_flash_erase(uint32_t addr)
{
    if (addr & 0xFFFu || !fm1core_pt_writable(addr, 4096u))
        return -1;
    fm1nor_erase(addr);
    fm1core_pt_busy(17100u);
    return 0;
}
int plat_flash_prog(uint32_t addr, const void *src, uint32_t n)
{
    if (!n || n > 256u || (addr & 0xFFu) + n > 256u || !fm1core_pt_writable(addr, n))
        return -1;
    fm1nor_prog(addr, src, n);            /* (NOR: a program only clears bits) */
    fm1core_pt_busy(n == 256u ? 1700u : 1930u);
    return 0;
}

/* --------------------------------------------------------------- SysEx --- */
static fm1sx_in_t fm1core_pt_sxi;
static fm1sx_out_t fm1core_pt_sxo;
static uint8_t fm1core_pt_sx_msg[FM1SX_IN_MAX + 2u];
static int fm1core_pt_sx_accept(const uint8_t *f, uint32_t n)   /* PT/FM's: 7D 50 54 (main.c sysex_route) */
{
    return n >= 3u && f[0] == 0x7Du && f[1] == 0x50u && f[2] == 0x54u;
}
int plat_sysex_send(const uint8_t *msg, uint32_t n) { return fm1sx_send(&fm1core_pt_sxo, msg, n) < 0 ? -1 : 0; }
static void fm1core_pt_sysex_route(void) /* main.c sysex_route: a waiting PT/FM message to the app, whole */
{
    const uint8_t *p;
    uint32_t n;
    if (!fm1sx_frame(&fm1core_pt_sxi, &p, &n))
        return;
    fm1core_pt_sx_msg[0] = 0xF0u;
    memcpy(fm1core_pt_sx_msg + 1, p, n);
    fm1core_pt_sx_msg[n + 1u] = 0xF7u;
    fm1sx_done(&fm1core_pt_sxi);
    app_sysex(fm1core_pt_sx_msg, n + 2u);
}

/* ---------------------------------------------------------------- MIDI --- */
static plat_midi_t fm1core_pt_mi[FM1CORE_PT_MIDI_IN];
static uint32_t fm1core_pt_mi_w, fm1core_pt_mi_r;
static uint32_t fm1core_pt_mo[FM1CORE_PT_MIDI_OUT];
static uint32_t fm1core_pt_mo_w, fm1core_pt_mo_r;
int plat_midi_rx(plat_midi_t *e)
{
    if (fm1core_pt_mi_r == fm1core_pt_mi_w)
        return 0;
    *e = fm1core_pt_mi[fm1core_pt_mi_r++ % FM1CORE_PT_MIDI_IN];
    return 1;
}
int plat_midi_tx(const uint8_t m[3])     /* a USB-MIDI packet: CIN from the status (realtime 0xF, else its high nibble) */
{
    uint32_t cin;
    if (m[0] < 0x80u || fm1core_pt_mo_w - fm1core_pt_mo_r >= FM1CORE_PT_MIDI_OUT)
        return -1;
    cin = m[0] >= 0xF8u ? 0xFu : m[0] == 0xF2u ? 0x3u : m[0] >= 0xF0u ? 0xFu : (uint32_t)(m[0] >> 4);
    fm1core_pt_mo[fm1core_pt_mo_w++ % FM1CORE_PT_MIDI_OUT] =
        cin | (uint32_t)m[0] << 8 | (m[0] >= 0xF8u ? 0u : (uint32_t)(m[1] & 127u) << 16 |
                                    ((m[0] & 0xE0u) == 0xC0u ? 0u : (uint32_t)(m[2] & 127u) << 24));
    return 0;
}
int plat_midi_tx_at(const uint8_t m[3], int frame) { (void)frame; return plat_midi_tx(m); }   /* (untimed, plat_web.c) */
uint32_t plat_usb_resets(void) { return 0; }
int plat_usb_up(void) { return 1; }
int plat_usb_power(void) { return 1; }
int plat_fast(void (*fn)(const plat_input_t *in, uint32_t ms)) { (void)fn; return 0; }   /* (the caller ticks itself) */

/* ---------------------------------------------------------------- rest --- */
int plat_battery(void) { return -1; }
void plat_idle(void) {}
uint32_t plat_lock(void) { return 0; }    /* (the audio and the main loop share one thread here) */
void plat_unlock(uint32_t was) { (void)was; }
void plat_step(uint32_t step) { (void)step; }
void plat_fault(const char *why)
{
    printf("%s: PT/FM fault: %s\n", FM1CORE_ID, why);
    fm1core_exit(1);                      /* (plat.h: never returns; here it does, the core halted: every entry point a
                                           * no-op from the caller's return on) */
}
void plat_restart(void)                   /* FACTORY RESET: the power switch's restart, the flash kept */
{
    printf("%s: FACTORY RESET done: the device restarts\n", FM1CORE_ID);
    fm1core_exit(0);
}

/* ------------------------------------------------------- the device's time --- */
static void fm1core_pt_ms_run(void)      /* a millisecond: the main loop's pass when it is free, then the halves due */
{
    if (fm1core_pt_main_us <= fm1core_pt_us) {
        fm1core_pt_main_us = fm1core_pt_us;
        fm1core_pt_in_main = 1;
        fm1core_pt_sysex_route();
        app_poll();
        fm1core_pt_in_main = 0;
        fm1core_pt_passes++;
    }
    fm1core_pt_us += 1000u;
    fm1core_pt_ms++;
    fm1core_pt_samples += PLAT_RATE;
    while (fm1core_pt_samples >= (uint64_t)PLAT_HALF * 1000u && !fm1core_halted()) {
        fm1core_pt_samples -= (uint64_t)PLAT_HALF * 1000u;
        fm1core_pt_one_half();
    }
}

/* ------------------------------------------------------- entry points --- */
int fm1core_pt_halted(void) { return fm1core_halted(); }
void fm1core_pt_shutdown(void) { fm1core_run_exit(); }

void fm1core_pt_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}

void fm1core_pt_init(int demo)
{
    fm1panel_t *p = FM1CORE_PT_PANEL;
    (void)demo;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_open();
    fm1sx_in_init(&fm1core_pt_sxi, fm1core_pt_sx_accept);
    fm1sx_out_reset(&fm1core_pt_sxo);
    fm1p_panel_default(p);                /* the FM-1's wiring: plat.h's B_* are the matrix ids, K_* the encoders */
    if (p->master > 0) {                  /* (main.c: MASTER as it stands, before the first sound) */
        fm1core_pt_pot = p->master;
        fm1core_pt_master10 = p->master > 1023 ? 1023 : p->master;
    }
    fm1core_pt_in();                      /* (held at power-on: in the input from the start) */
    fm1core_pt_in_main = 1;
    app_init();                           /* the store, the player, the first screen */
    fm1core_pt_in_main = 0;
    fm1core_pt_ready = 1;
    p->ready = 1;
    fm1core_pt_leds_out();
}

void fm1core_pt_tick(uint32_t ms) { (void)ms; }   /* (frame / idle run the device's millisecond themselves) */

static void fm1core_pt_main(void)
{
    if (fm1core_halted() || !fm1core_pt_ready)
        return;
    fm1core_pt_in();
    fm1core_pt_ms_run();
    fm1core_pt_leds_out();
}
void fm1core_pt_frame(void) { fm1core_pt_main(); }
void fm1core_pt_idle(void) { fm1core_pt_main(); }

void fm1core_pt_audio(int16_t *out, uint32_t frames)
{
    uint32_t k;
    if (fm1core_halted() || !fm1core_pt_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        return;
    }
    for (k = 0; k < frames; k++) {
        if (fm1core_pt_ring_r == fm1core_pt_ring_w) {   /* (never in the ABI's order: the halves run ahead) */
            out[2u * k] = out[2u * k + 1u] = 0;
            continue;
        }
        {
            const uint32_t i = (fm1core_pt_ring_r++ % FM1CORE_PT_RING) * 2u;
            out[2u * k] = fm1core_pt_ring[i];
            out[2u * k + 1u] = fm1core_pt_ring[i + 1u];
        }
    }
}

int fm1core_pt_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 0xFu, st = (pkt >> 8) & 0xFFu;
    plat_midi_t *e;
    if (fm1core_halted() || !fm1core_pt_ready)
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (cin >= 0x4u && cin <= 0x7u) {     /* SysEx: PT/FM's frames to the buffer, the rest drained */
        if (fm1sx_in_would_refuse(&fm1core_pt_sxi, pkt))
            return 0;                     /* (a message waits for the main loop: this one after it) */
        fm1sx_in_pkt(&fm1core_pt_sxi, pkt);
        return 1;
    }
    if (st < 0x80u || st == 0xF0u || st == 0xF7u || (st > 0xF2u && st < 0xF8u) || st == 0xF1u)
        return 1;                         /* (plat.h: channel messages, song position, realtime only) */
    if (fm1core_pt_mi_w - fm1core_pt_mi_r >= FM1CORE_PT_MIDI_IN)
        return 0;                         /* (the queue full: retry) */
    e = &fm1core_pt_mi[fm1core_pt_mi_w % FM1CORE_PT_MIDI_IN];
    e->m[0] = (uint8_t)st;
    e->m[1] = st >= 0xF8u ? 0u : (uint8_t)((pkt >> 16) & 127u);
    e->m[2] = st >= 0xF8u || (st & 0xE0u) == 0xC0u ? 0u : (uint8_t)((pkt >> 24) & 127u);
    e->src = PLAT_MIDI_USB;
    e->ms = fm1core_pt_ms;
    fm1core_pt_mi_w++;
    return 1;
}
int fm1core_pt_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted())
        return 0;
    if (fm1sx_take(&fm1core_pt_sxo, pkt))   /* (the SysEx replies first, never split by notes) */
        return 1;
    if (fm1core_pt_mo_r == fm1core_pt_mo_w)
        return 0;
    *pkt = fm1core_pt_mo[fm1core_pt_mo_r++ % FM1CORE_PT_MIDI_OUT];
    return 1;
}

void fm1core_pt_dump(void)
{
    printf("%s: ms %u  passes %u halves %u  inst %04X octave %d  unsaved %u  master %d  flash: %s\n", FM1CORE_ID,
           (unsigned)fm1core_pt_ms, (unsigned)fm1core_pt_passes, (unsigned)fm1core_pt_halves, (unsigned)ui_cur.inst,
           (int)ui_cur.octave, (unsigned)ui_unsaved, (int)fm1core_pt_master10,
           fm1nor_path()[0] ? fm1nor_path() : "RAM only");
}
void fm1core_pt_ui_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "inst %02X:%02X octave %d song %02X pattern %02X%s", (unsigned)(ui_cur.inst >> 8),
             (unsigned)(ui_cur.inst & 0xFFu), (int)ui_cur.octave, (unsigned)ui_cur.song, (unsigned)ui_cur.pattern,
             ui_unsaved ? " unsaved" : "");
}
void fm1core_pt_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
const int8_t *fm1core_pt_keymap(void) { return &fm1core_pt_keymap_t[0][0]; }

/* ---- the flash (fm1core.h ABI 2) ---- */
uint8_t *fm1core_pt_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_pt_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_pt_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
/* PT/FM writes only on SAVE (or a seeding, a FACTORY RESET): every write reaches the image at once; nothing waits */
int fm1core_pt_flash_sync(void) { return 1; }
