/* SPDX-License-Identifier: GPL-3.0-only */
/* The PlayLoop FM core (https://github.com/PerplexOn/playloop-fm, the pinned, unmodified submodule cores/playloop-fm):
 * Perplex On's drum machine from the Playdate (four tracks of 16 steps, 48 factory sounds and a sound lab, 16
 * punch-in effects, patterns, song mode, a random generator, a library of 16 songs). Not a Felucca fork: a portable
 * application (app/: pl_app_init / pl_app_frame / pl_app_audio, the pl_platform.h and pl_ui.h plat_* services),
 * compiled here as its own units as tools/build.py builds them (core_playloopfm.cmake EXTRA_SOURCES), and a device
 * adapter on felucca-bsp (firmware/playloop/fm1_main.c) that is hardware from top to bottom (the ISRs, the ST7789's
 * SPI and its band compare, the LED scan, the NOR driver, USB audio and host). This unit redoes that adapter's work on
 * the ABI, in its order:
 *
 *   fm1_main.c                              here
 *   pl_fm1_main: MASTER read, pl_app_init   init: the NOR image, MASTER, pl_app_init(44100, 0) (the ABI's rate; the
 *     (FS_HZ 44117.647, 0)                    device's I2S runs at 44117.647 Hz), the first frame
 *   the loop: ota_service, then every       idle / frame (one device ms each): ota_service on the SysEx frame, then
 *     >= 16 ms (panel idle) input_read,       every 16 ms input_read (the labels by PANEL_BTN, the keys, the detents
 *     pl_app_frame, leds_out, lcd_begin;      by PANEL_ENC, MASTER every 40 ms smoothed / 4), pl_app_frame, the LEDs,
 *     else seq_schedule(0)                    the screen; else seq_schedule(0)
 *   fm1_alnk0_irq: pl_app_audio(128),       audio(n): the same per 128 frames, -6 dBFS scale (OUT_SCALE: Q15 = 0.5
 *     x OUT_SCALE (x2 on the left with the    full scale) as int16, the left doubled while the sync pulse is on
 *     sync pulse)
 *   plat_flash_*: 24 sectors, 0x93000..     the same sectors of the NOR image (sector_off); the background autosave's
 *     and 0xE8000.. (sector_off)              writes (plat_flash_prog_rt) are taken at once (no render to dodge)
 *   leds_out: ON / MID / BREATH / GLOW      levels: lit, MID, a breath on the clock (dark .. 60 % and back in ~1.1 s,
 *     planes, glow DIM or BRIGHT              30 % with DIM), the glow DIM (LEDS BRIGHT) or FAINT (LEDS DIM)
 *   plat_midi_rt (MIDI clock out from the   the core's MIDI out: the SysEx replies, then clock, start, stop
 *     audio interrupt), usb.c's MIDI in:      MIDI in: clock / start / continue / stop to seq_clock_in (SYNC MIDI IN),
 *     clock and transport to seq_clock_in     stamped with the render clock as it arrives; nothing else is played (the
 *                                             device takes notes only from a hosted grid)
 *   usb.c + ota.c (FELUCCA_OTA 1)          the M-UPGRADE identity: the bsp's own ota.c on common/sysex_ota.h,
 *                                           FELUCCA_ID FM-1_97010404 (tools/build.py --release 1.4.4)
 *
 * Not here (hardware): USB audio and its STEMS stream (the engine still keeps the stems apart in that mode), the USB
 * host (SETUP > USB GRID: Launchpad, monome; the port reports none), the screen mirror over USB (FELUCCA_MIRROR, the
 * author's viewer page), the TRS MIDI IN, Bluetooth (the plain build has none), the battery (0, as the device's input
 * never sets it), the screen's SPI speed (SAFE / FAST), the crash screen, the boot guard. The headphone jack reads
 * "plugged in" (as the author's simulator and browser emulator), so SYNC PULSE sends its clicks on the left channel.
 *
 * Macros and statics here are fm1core_pl_-prefixed. */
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

#include "pl_platform.h"
#include "pl_ui.h"
#include "pl_gfx.h"
#include "pl_port.h"

#ifndef PL_VERSION
#define PL_VERSION "1.4.4"                /* (firmware/playloop/playloop.c; tools/build.py --release) */
#endif
#define FELUCCA_ID "FM-1_97010404"        /* tools/build.py --release 1.4.4: FM-1_970 + 1, 04, 04 */

/* ---------------------------------------------------- the M-UPGRADE identity --- */
static fm1sx_in_t fm1core_pl_sxi;
static fm1sx_out_t fm1core_pl_sxo;
static uint32_t fm1core_pl_ms;            /* the device's milliseconds (fm1_ms) */
static int fm1core_pl_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
#define FM1SX_OTA_C "../../cores/playloop-fm/firmware/bsp/chip/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1core_pl_ms
#include "sysex_ota.h"

#include "exit_end.h"

/* ---- the glue's state ---- */
fm1panel_t fm1core_pl_panel;
#define FM1CORE_PL_PANEL (&fm1core_pl_panel)
#define FM1CORE_PL_HALF 128u              /* HALF_FRAMES: one render */
#define FM1CORE_PL_SCALE 16383.5f         /* OUT_SCALE 4194176 (Q15 << 7, -6 dBFS) as int16: >> 8 */
static const uint8_t fm1core_pl_btn[NBTN] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};   /* fm1_main.c PANEL_BTN */
static const uint8_t fm1core_pl_enc[NENC] = {0, 1, 6, 2, 3, 4, 5};                           /* PANEL_ENC */
static const int8_t fm1core_pl_keymap_t[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;   /* = fm1_input.h FM1_KEYMAP */
static uint8_t fm1core_pl_ready, fm1core_pl_flash_ok;
static uint32_t fm1core_pl_buttons, fm1core_pl_keys;            /* held, or tapped since the last frame */
static int32_t fm1core_pl_enc_steps[FM1P_NENC];                 /* detents owed, matrix order */
static pl_input_t fm1core_pl_inp;
static int32_t fm1core_pl_pot_sm = 800 * 16;                     /* fm1_main.c pot_sm */
static uint32_t fm1core_pl_pot_at, fm1core_pl_last_frame;
static uint8_t fm1core_pl_leds_level = 1, fm1core_pl_palette, fm1core_pl_invert;
static uint32_t fm1core_pl_frames, fm1core_pl_halves;
static uint32_t fm1core_pl_rt[64], fm1core_pl_rt_w, fm1core_pl_rt_r;   /* MIDI clock out (from the render) */
static uint16_t fm1core_pl_lcd[FM1P_LCD_W * FM1P_LCD_H];

/* ------------------------------------------------------------- the services --- */
/* the flash: 24 sectors in the bsp's XDATA areas, 0x93000..0x96FFF and 0xE8000..0xFBFFF (fm1_main.c sector_off) */
static uint32_t fm1core_pl_sector_off(int s)
{
    return s < 4 ? 0x93000u + (uint32_t)s * 4096u : 0xE8000u + (uint32_t)(s - 4) * 4096u;
}
int plat_flash_read(int s, uint32_t off, void *dst, uint32_t n)
{
    if (!fm1core_pl_flash_ok || s < 0 || s >= 24 || off + n > 4096u) return -1;
    return fm1nor_read(fm1core_pl_sector_off(s) + off, dst, n) ? -1 : 0;
}
int plat_flash_erase(int s)
{
    if (!fm1core_pl_flash_ok || s < 0 || s >= 24) return -1;
    return fm1nor_erase(fm1core_pl_sector_off(s)) ? -1 : 0;
}
int plat_flash_prog(int s, uint32_t off, const void *src, uint32_t n)
{
    if (!fm1core_pl_flash_ok || s < 0 || s >= 24 || off + n > 4096u) return -1;
    return fm1nor_prog_span(fm1core_pl_sector_off(s) + off, src, n) ? -1 : 0;
}
/* the background autosave's write (while playing): on the device only in the gap after a render; here at once */
int plat_flash_prog_rt(int s, uint32_t off, const void *src, uint32_t n)
{
    if (!fm1core_pl_flash_ok || s < 0 || s >= 24 || n == 0 || n > 32u || off + n > 4096u || (off & 255u) + n > 256u)
        return -1;
    return plat_flash_prog(s, off, src, n);
}
void plat_audio_stats(uint32_t *late, uint32_t *after_flash) { *late = 0; *after_flash = 0; }

int plat_headphones(void) { return 1; }  /* (as the author's simulator and browser emulator: the stub) */
void plat_set_usb_only(int mode) { eng_set_stems(mode == 2); }   /* (no USB audio or host here) */
void plat_set_screen_safe(int safe) { (void)safe; }
void plat_set_palette(int idx, int invert)
{
    fm1core_pl_palette = (uint8_t)(idx < 0 || idx > 5 ? 0 : idx);   /* (fm1_main.c's range, 0..5) */
    fm1core_pl_invert = (uint8_t)(invert != 0);
}
void plat_set_leds_level(int lv) { fm1core_pl_leds_level = (uint8_t)(lv < 0 ? 0 : lv > 2 ? 2 : lv); }
const char *plat_version(void) { return "PLAYLOOP FM " PL_VERSION; }
void plat_uboot(void)
{
    printf("%s: UPDATE MODE\n", FM1CORE_ID);
    fm1core_exit(3);                      /* (the device: the update mode; the core halts) */
}

/* no Bluetooth (the plain build), no USB host */
int plat_bt_avail(void) { return 0; }
void plat_bt_enable(int on) { (void)on; }
int plat_bt_state(void) { return 0; }
const char *plat_bt_peer(void) { return ""; }
int plat_grid_state(void) { return 0; }
const char *plat_grid_detail(void) { return "off"; }
const char *plat_grid_why(void) { return ""; }
int plat_grid_model(void) { return 0; }
int plat_grid_cols(void) { return 0; }
int plat_grid_room(void) { return 0; }
void plat_grid_send(const uint8_t *msg, int n) { (void)msg; (void)n; }

/* MIDI clock / start / stop out, from the render (plat_midi_rt: the device's only USB MIDI out) */
void plat_midi_rt(uint8_t st)
{
    if (fm1core_pl_rt_w - fm1core_pl_rt_r < 64u)
        fm1core_pl_rt[fm1core_pl_rt_w++ % 64u] = 0x0Fu | (uint32_t)st << 8;
}

/* ------------------------------------------------------------- input --- */
static void fm1core_pl_in(void)          /* held state and taps into the frame's latch; the detents, always */
{
    fm1panel_t *p = FM1CORE_PL_PANEL;
    uint32_t i;
    fm1core_pl_keys |= (p->keys | fm1p_take_key_taps(p)) & ((1u << NKEYS) - 1u);
    fm1core_pl_buttons |= (p->buttons | fm1p_take_button_taps(p)) & ((1u << FM1P_NBTN) - 1u);
    for (i = 0; i < FM1P_NENC; i++)
        fm1core_pl_enc_steps[i] += fm1p_take_enc(p, i);
}
static void fm1core_pl_input_read(uint32_t ms)   /* fm1_main.c input_read */
{
    fm1panel_t *p = FM1CORE_PL_PANEL;
    uint32_t i, b = fm1core_pl_buttons;
    pl_input_t *in = &fm1core_pl_inp;
    in->buttons = 0;
    for (i = 0; i < NBTN; i++)
        if ((b >> fm1core_pl_btn[i]) & 1u) in->buttons |= 1u << i;
    in->keys = fm1core_pl_keys & ((1u << NKEYS) - 1u);
    fm1core_pl_buttons = p->buttons & ((1u << FM1P_NBTN) - 1u);   /* (taps seen once; held ones stay) */
    fm1core_pl_keys = p->keys & ((1u << NKEYS) - 1u);
    for (i = 0; i < NENC; i++) {
        in->enc[i] = (int16_t)fm1core_pl_enc_steps[fm1core_pl_enc[i]];
        fm1core_pl_enc_steps[fm1core_pl_enc[i]] = 0;
    }
    if (ms - fm1core_pl_pot_at >= 40u) {  /* the MASTER pot: polled, smoothed */
        int32_t a = p->master > 0 ? p->master : 800;
        fm1core_pl_pot_at = ms;
        fm1core_pl_pot_sm += (a * 16 - fm1core_pl_pot_sm) / 4;
        in->master = (uint16_t)(fm1core_pl_pot_sm / 16);
    }
    in->usb = 1;                          /* (a host is there) */
}

/* ------------------------------------------------------------- output --- */
static uint32_t fm1core_pl_br_t0;
static uint8_t fm1core_pl_br_on;
static uint32_t fm1core_pl_breath(int any)   /* the breath plane's level now (hal/fm1_input.h's curve) */
{
    uint32_t x, s, pk;
    if (!any) {
        fm1core_pl_br_on = 0;
        return 0;
    }
    if (!fm1core_pl_br_on) {
        fm1core_pl_br_on = 1;
        fm1core_pl_br_t0 = fm1core_pl_ms;
    }
    x = (512u + (fm1core_pl_ms - fm1core_pl_br_t0) * 10u / 11u) & 1023u;
    x = x * 512u / 1024u;
    x = x & 256u ? 511u - x : x;
    s = x * x * (765u - 2u * x) / 65025u;
    s = s * s / 255u;
    pk = fm1core_pl_leds_level == 1 ? 77u : 154u;   /* (DIM: the low glow's breath) */
    return s * pk / 256u;
}
static void fm1core_pl_leds(void)        /* fm1_main.c leds_out: the app's level per control onto the matrix */
{
    fm1panel_t *p = FM1CORE_PL_PANEL;
    uint32_t i, br;
    int any = 0;
    const uint8_t glow = fm1core_pl_leds_level == 0 ? 0u : fm1core_pl_leds_level == 1 ? FM1P_LED_FAINT * 2u : FM1P_LED_DIM;
    for (i = 0; i < NLEDS; i++)
        any |= pl_leds[i] == LED_BREATH;
    br = fm1core_pl_breath(any);
    memset(p->led, 0, sizeof p->led);
    for (i = 0; i < NLEDS; i++) {
        const int id = i < NBTN ? fm1core_pl_btn[i] : (int)(14u + (i - NBTN));   /* matrix id */
        int col, line;
        uint8_t v = 0;
        switch (pl_leds[i]) {
        case LED_ON: v = FM1P_LED_LIT; break;
        case LED_MID: v = FM1P_LED_MID; break;
        case LED_BREATH: v = (uint8_t)br; break;
        case LED_GLOW: v = glow; break;
        default: break;
        }
        if (fm1p_led_pos(&fm1core_pl_keymap_t[0][0], id, &col, &line))
            p->led[col][line] = v;
    }
    p->led_play_green = p->led[FM1P_PLAY_GREEN_POS >> 3][(FM1P_PLAY_GREEN_POS & 7u) - 1u];
}
static void fm1core_pl_screen(void)      /* the 1-bit canvas in the palette's ink and paper (q_convert) */
{
    const uint16_t ink = PL_PALETTES[fm1core_pl_palette][fm1core_pl_invert ? 1 : 0];
    const uint16_t paper = PL_PALETTES[fm1core_pl_palette][fm1core_pl_invert ? 0 : 1];
    uint32_t y, x;
    for (y = 0; y < GH; y++)
        for (x = 0; x < GW; x++)
            fm1core_pl_lcd[y * GW + x] = (g_fb[y * GSTRIDE + (x >> 3)] & (0x80u >> (x & 7u))) ? ink : paper;
    fm1p_lcd_out_native(FM1CORE_PL_PANEL, fm1core_pl_lcd);
}

/* ------------------------------------------------------- entry points --- */
int fm1core_pl_halted(void) { return fm1core_halted(); }
void fm1core_pl_shutdown(void) { fm1core_run_exit(); }

void fm1core_pl_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}

static void fm1core_pl_frame_now(uint32_t ms)   /* the loop's frame: input, the app, the LEDs, the screen */
{
    fm1core_pl_last_frame = ms;
    fm1core_pl_input_read(ms);
    pl_app_frame(&fm1core_pl_inp, ms);
    for (unsigned i = 0; i < NENC; i++)
        fm1core_pl_inp.enc[i] = 0;
    fm1core_pl_leds();
    fm1core_pl_screen();
    fm1core_pl_frames++;
}

void fm1core_pl_init(int demo)
{
    fm1panel_t *p = FM1CORE_PL_PANEL;
    (void)demo;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_open();
    fm1core_pl_flash_ok = 1;              /* (the device: a known JEDEC id) */
    fm1sx_in_init(&fm1core_pl_sxi, fm1core_pl_sx_accept);
    fm1sx_out_reset(&fm1core_pl_sxo);
    fm1p_panel_default(p);                /* = fm1_main.c's PANEL_BTN / PANEL_ENC, every knob clockwise + */
    fm1core_pl_ms = 0;
    fm1core_pl_pot_sm = (p->master > 0 ? p->master : 800) * 16;   /* (pl_fm1_main: the first reading) */
    fm1core_pl_inp.master = (uint16_t)(fm1core_pl_pot_sm / 16);
    fm1core_pl_pot_at = 0;
    pl_app_init((float)FM1P_FS, 0);
    fm1core_pl_ready = 1;
    p->ready = 1;
    fm1core_pl_in();                      /* (held at power-on: in the input from the start) */
    fm1core_pl_frame_now(0);
}

void fm1core_pl_tick(uint32_t ms)
{
    if (fm1core_halted() || !fm1core_pl_ready)
        return;
    fm1core_pl_ms = ms;
    fm1core_pl_in();
}

static void fm1core_pl_main(void)        /* pl_fm1_main's loop, one pass per device ms */
{
    if (fm1core_halted() || !fm1core_pl_ready)
        return;
    fm1core_pl_in();
    ota_service();                        /* the installer's handshake */
    if (fm1core_halted())
        return;
    if (fm1core_pl_ms - fm1core_pl_last_frame >= 16u)
        fm1core_pl_frame_now(fm1core_pl_ms);
    else
        seq_schedule(0);
}
void fm1core_pl_frame(void) { fm1core_pl_main(); }
void fm1core_pl_idle(void) { fm1core_pl_main(); }

void fm1core_pl_audio(int16_t *out, uint32_t frames)
{
    static float l[FM1CORE_PL_HALF], r[FM1CORE_PL_HALF];
    if (fm1core_halted() || !fm1core_pl_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        return;
    }
    while (frames) {
        const uint32_t n = frames > FM1CORE_PL_HALF ? FM1CORE_PL_HALF : frames;
        const float sl = eng_sync_out() ? 2.0f * FM1CORE_PL_SCALE : FM1CORE_PL_SCALE;
        uint32_t i;
        pl_app_audio(l, r, (int)n);
        for (i = 0; i < n; i++) {
            const float a = l[i] * sl, b = r[i] * FM1CORE_PL_SCALE;
            out[2u * i] = (int16_t)(a > 32767.0f ? 32767 : a < -32768.0f ? -32768 : (int32_t)a);
            out[2u * i + 1u] = (int16_t)(b > 32767.0f ? 32767 : b < -32768.0f ? -32768 : (int32_t)b);
        }
        fm1core_pl_halves++;
        out += 2u * n;
        frames -= n;
    }
}

int fm1core_pl_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 0xFu, st = (pkt >> 8) & 0xFFu;
    if (fm1core_halted() || !fm1core_pl_ready)
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (fm1sx_in_would_refuse(&fm1core_pl_sxi, pkt))
        return 0;                         /* (a handshake waits for the main loop: this one after it) */
    if (cin == 0xFu && (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)) {
        seq_clock_in((uint8_t)st, eng_now());   /* (host_service: SYNC MIDI IN, stamped in samples) */
        return 1;
    }
    fm1sx_in_pkt(&fm1core_pl_sxi, pkt);   /* (SysEx: the update's handshake; the rest is drained, as the device) */
    return 1;
}
int fm1core_pl_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted())
        return 0;
    if (fm1sx_take(&fm1core_pl_sxo, pkt))   /* (common/sysex.h: the replies first) */
        return 1;
    if (fm1core_pl_rt_r != fm1core_pl_rt_w) {
        *pkt = fm1core_pl_rt[fm1core_pl_rt_r++ % 64u];
        return 1;
    }
    return 0;
}

void fm1core_pl_dump(void)
{
    printf("%s: ms %u  frames %u halves %u  page %d  %s  bpm %d  master %u  flash: %s\n", FM1CORE_ID,
           (unsigned)fm1core_pl_ms, (unsigned)fm1core_pl_frames, (unsigned)fm1core_pl_halves, U.page,
           Q.playing ? "playing" : "stopped", (int)S.bpm, (unsigned)fm1core_pl_inp.master,
           fm1nor_path()[0] ? fm1nor_path() : "RAM only");
}
void fm1core_pl_ui_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page '%s' %s bpm %d", page_name(U.page), Q.playing ? "playing" : "stopped", (int)S.bpm);
}
void fm1core_pl_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
const int8_t *fm1core_pl_keymap(void) { return &fm1core_pl_keymap_t[0][0]; }

/* ---- the flash (fm1core.h ABI 2) ---- */
uint8_t *fm1core_pl_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_pl_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_pl_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
/* the autosave now (pl_ui.c: 4 s after the last change; stopped: the slot written at once; playing: the background
 * save, page by page into sectors erased ahead), if anything waits; 1 current, 0 not now (playing, nothing erased) */
int fm1core_pl_flash_sync(void)
{
    int guard = 0, r;
    if (!fm1core_pl_ready || fm1core_halted())
        return 1;
    if (!U.bg && U.dirty) {
        if (!Q.playing) {
            U.dirty = 0;
            plat_save_slot(0);
            return 1;
        }
        if (store_bg_start() != 0)
            return 0;
        U.dirty = 0;
        U.bg = 1;
    }
    while (U.bg && guard++ < 4096) {
        r = store_bg_step();
        if (r <= 0) {
            U.bg = 0;
            if (r < 0) {
                U.dirty = 1;
                return 0;
            }
        }
    }
    return !U.dirty && !U.bg;
}
