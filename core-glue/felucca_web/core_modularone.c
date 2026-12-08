/* SPDX-License-Identifier: GPL-3.0-only */
/* The Modular One core (https://github.com/bunglesociety/modular-one, the pinned, unmodified submodule cores/modular-one):
 * Bungle Society's (Alexis Arakis') film-music firmware on Felucca 0.9-beta (hugelton/Felucca e5a908d): the Modular Town
 * plugin's FM engine (TOWN), its delay, plate and island, a Game Boy green screen with the town by day and night, the
 * tape's player and sketchbook. Modular One has no emulator of the firmware (Felucca 0.9 had none; its web pages are the
 * installer and the Carnet), so this unit compiles the DEVICE's unit, firmware/src/felucca.c, with the HAL read as
 * modularone_hal.h (every firmware/hal header, by clang's -ivfsoverlay: core_modularone.cmake), and runs it as the chip
 * does. Modelled on core_modular1.c (Modular-1, also on Felucca's header-only HAL):
 *
 *   the main loop  main.c fm1_main on a coroutine (common/coro.h), from the boot to the loop's for (;;). fm1_wdt_feed
 *                  (every loop and every wait of the firmware feeds it) ends a pass: each tick(ms) runs one. fm1_cstart's
 *                  part that is not the chip's (the boot guard record of a power-on) is done before it; exit() inside
 *                  parks it for good (common/exit.h fm1core_exit_park)
 *   the clock      TIMER4 (fm1core_mo_t4) 24000 ticks per device ms, TIMER5's interrupt (main.c fm1_timer5_irq: the key
 *                  scan, usb_poll at 2 kHz, fm1_ms) ten times per ms, in tick, before the pass
 *   the audio      ALNK0's interrupt (audio.c fm1_alnk0_irq, the real one: the voices, the Modular Town effects, MASTER)
 *                  once per 128-frame block audio() asks for, into the half the hardware would play next; the I2S words
 *                  (24 bit in the low bits) >> 8 to s16. An erase's stall is silence (common/nor.c)
 *   the panel      main.c and panel.c read the FM-1's matrix ids (panel.c's factory table: OCT- OCT+ = 0, 1 ..), so the
 *                  panel table is the factory one (fm1p_panel_default). Into fm1_in as the scan leaves it: held masks,
 *                  button edges, the note keys, encoder steps; a tap is held for one pass. MASTER: the ADC's 0..1023.
 *                  The keys play at the firmware's own key velocity, as on the device (no key pressure in 0.9)
 *   the LEDs       fm1_led, the only plane Felucca 0.9 has
 *   the LCD        the ST7789's RAM (modularone_hal.h), big-endian as sent; dark while the panel is off
 *   the flash      common/nor.c's 1 MiB image (A), the device's offsets and formats: Felucca's store (settings,
 *                  projects, user presets, the user sample slots), the tape's songs and sketches (m1_book.c, the
 *                  sample slots 3 and 2), as the firmware writes them
 *   USB MIDI       the device's usb.c, its SIE answering at once: midi_in does with each packet what ep1_rx does with
 *                  an EP1 OUT packet (SysEx bytes to sysex_byte: the UBOOT / update keys, the editor's and M-UPGRADE
 *                  frames; channel messages into midi_in_q, no room: "retry"); usb_poll's ep1_tx (SysEx first, never
 *                  split) sends through fm1_usb_ep_send(1, ..) into this glue's out ring. The host counts as enumerated
 *                  (usb.config 1, set after usb_start). The main loop serves the frames: the web editor's protocol
 *                  (editor.c ed_service, its Carnet commands 40-46: the songs and sketches) and the M-UPGRADE handshake
 *                  (ota.c: the identity FM-1_891)
 *   updates        the update key (F0 22 24 35 7F F7, usb.ota_req) and the UBOOT key (F0 22 24 35 7D F7, usb.uboot_req)
 *                  are cleared after each interrupt: no update and no chip boot inside a core. An installer gets the
 *                  identity, then no session
 * Not here: TRS MIDI (FELUCCA_UART 0, the release's), the USB serial console's host (its ring fills and is dropped),
 * the boot guard's second failed boot (a core boots once per power-on), the crash and watchdog paths, the CPU's time
 * (INFO's CPU load reads 0 %).
 *
 * Macros and statics here are fm1core_mo_-prefixed (the firmware is in this unit). */
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the NOR image */
#include "coro.h"                         /* (core-glue/common) the main loop's coroutine */
#include "version.h"
#include "exit.h"                         /* exit / atexit -> fm1core_exit / fm1core_atexit (common/exit.h) */
#include "env.h"                          /* getenv -> NULL (common/env.h) */

/* the linker's symbols (app.ld) that main.c and fm1_guard.h name: the boot code that walks them (fm1_cstart) is not
 * run. Renamed into the glue's own */
#define _data_start fm1core_mo_data_start
#define _data_end fm1core_mo_data_end
#define _data_load fm1core_mo_data_load
#define _bss_start fm1core_mo_bss_start
#define _bss_end fm1core_mo_bss_end
#define _pool_start fm1core_mo_pool_start
#define _pool_end fm1core_mo_pool_end
#define _rt_start fm1core_mo_rt_start
#define _rt_end fm1core_mo_rt_end
#define _rt_load fm1core_mo_rt_load
#define _ustack_lo fm1core_mo_ustack_lo
#define _sstack_lo fm1core_mo_sstack_lo
#define _sstack_top fm1core_mo_sstack_top
#define _guard0 fm1core_mo_guard0
#define _guard1 fm1core_mo_guard1
#define _etext fm1core_mo_etext
#define isr_alnk0 fm1core_mo_isr_alnk0
#define isr_timer5 fm1core_mo_isr_timer5

#define memset fm1core_mo_memset          /* libc.c's freestanding three (renamed: the host's own stay the host's) */
#define memcpy fm1core_mo_memcpy
#define memcmp fm1core_mo_memcmp
#include "felucca.c"                      /* the device's unit (firmware/src), the HAL as modularone_hal.h */
#undef memset
#undef memcpy
#undef memcmp

#include "exit_end.h"

uint32_t fm1core_mo_data_start[1], fm1core_mo_data_end[1], fm1core_mo_data_load[1], fm1core_mo_bss_start[1],
    fm1core_mo_bss_end[1], fm1core_mo_pool_start[1], fm1core_mo_pool_end[1], fm1core_mo_rt_start[1],
    fm1core_mo_rt_end[1], fm1core_mo_rt_load[1];
char fm1core_mo_ustack_lo[4], fm1core_mo_sstack_lo[4], fm1core_mo_sstack_top[4], fm1core_mo_guard0[4],
    fm1core_mo_guard1[4], fm1core_mo_etext[4];
void fm1core_mo_isr_alnk0(void) {}        /* (the vectors' entry stubs, hal/fm1_isr.S: the glue calls the C handlers) */
void fm1core_mo_isr_timer5(void) {}

/* ---- the glue's state (hidden: reached only through the descriptor) ---- */
fm1panel_t fm1core_mo_panel;
#define FM1CORE_MO_PANEL (&fm1core_mo_panel)
static fm1coro_t *fm1core_mo_co;
static uint8_t fm1core_mo_booted;
static uint32_t fm1core_mo_lcd_seen = 0xFFFFFFFFu;
#define FM1CORE_MO_TXQ_N 256u             /* EP1 IN packets on their way to the host */
static uint32_t fm1core_mo_txq[FM1CORE_MO_TXQ_N], fm1core_mo_txq_w, fm1core_mo_txq_r;

/* ------------------------------------------------- the HAL's hooks (modularone_hal.h) --- */
static void fm1core_mo_yield(void)
{
    if (fm1coro_inside())
        fm1coro_yield();
}
static void fm1core_mo_sleep_ms(uint32_t ms)  /* fm1_delay_ms: TIMER4's time, as the device's busy-wait */
{
    const uint32_t t0 = fm1core_mo_t4;
    if (!fm1coro_inside())
        return;
    do
        fm1coro_yield();
    while (fm1core_mo_t4 - t0 < ms * 1000u * FM1_TICKS_PER_US);
}
static void fm1core_mo_halt(int code, const char *why)
{
    printf("%s: %s: halted\n", FM1CORE_ID, why);
    fm1core_exit(code);                   /* (inside the main loop: parked there for good) */
}
static void fm1core_mo_ep1_out(const void *p, uint32_t n)   /* (ep1_tx: up to 16 packets, little-endian words) */
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t i;
    for (i = 0; i + 3u < n; i += 4u) {
        if (fm1core_mo_txq_w - fm1core_mo_txq_r >= FM1CORE_MO_TXQ_N)
            fm1core_mo_txq_r++;           /* (the host does not read: the oldest goes, as a host's buffer would drop) */
        fm1core_mo_txq[fm1core_mo_txq_w % FM1CORE_MO_TXQ_N] =
            (uint32_t)b[i] | (uint32_t)b[i + 1] << 8 | (uint32_t)b[i + 2] << 16 | (uint32_t)b[i + 3] << 24;
        fm1core_mo_txq_w++;
    }
}

/* ------------------------------------------------------------- the main loop --- */
static void fm1core_mo_main(void *arg)
{
    (void)arg;
    /* fm1_cstart's records of a power-on (the rest of it is the chip's: clocks, the vectors, the RAM's copies) */
    bootguard.magic = BOOTGUARD_MAGIC;
    bootguard.failed = 0;
    bootguard.pending = 1;
    fm1_main();
}
static int fm1core_mo_running(void) { return fm1core_mo_booted && !fm1core_halted() && !fm1coro_done(fm1core_mo_co); }
static void fm1core_mo_pass(void)
{
    if (fm1coro_resume(fm1core_mo_co) <= 0 && !fm1core_halted()) {
        printf("%s: the main loop returned: halted\n", FM1CORE_ID);
        fm1core_exit(0);
    }
}

/* one device millisecond: TIMER4, TIMER5's interrupt ten times (the key scan is the glue's; fm1_ms; usb_poll and the
 * TRS poll every fifth) */
static void fm1core_mo_clock_ms(void)
{
    uint32_t i;
    if (usb.up && !usb.config)
        usb.config = 1;                   /* (enumerated: the host's SET_CONFIGURATION, which no SIE brings here) */
    for (i = 0; i < 10u; i++) {
        fm1core_mo_t4 += 100u * FM1_TICKS_PER_US;
        if (fm1core_mo_t5_on)
            fm1_timer5_irq();
    }
    if (usb.ota_req) {                    /* the update key: no update inside a core */
        usb.ota_req = 0;
        printf("%s: the update command (F0 22 24 35 7F F7): ignored (no update inside a core)\n", FM1CORE_ID);
    }
    if (usb.uboot_req) {                  /* the UBOOT key: the chip's USB boot, not a core's */
        usb.uboot_req = 0;
        printf("%s: UBOOT requested over USB: ignored (no update inside a core)\n", FM1CORE_ID);
    }
}

/* ------------------------------------------------------------------ input --- */
/* the panel into fm1_in as the scan leaves it: a tap (down and up within the ms) held for this ms, so the next pass
 * sees its release */
static void fm1core_mo_in(void)
{
    fm1panel_t *p = FM1CORE_MO_PANEL;
    const uint32_t b = (p->buttons | fm1p_take_button_taps(p)) & 0x3FFFu;
    const uint32_t k = (p->keys | fm1p_take_key_taps(p)) & ((1u << 27) - 1u);
    uint32_t n;
    fm1_in.pressed |= b & ~fm1_in.buttons;
    fm1_in.released |= fm1_in.buttons & ~b;
    fm1_in.buttons = b;
    fm1_in.notes_pressed |= k & ~fm1_in.notes;
    fm1_in.notes = k;
    for (n = 0; n < FM1_NENC; n++)
        fm1_in.enc_steps[n] = (int16_t)(fm1_in.enc_steps[n] + fm1p_take_enc(p, n));
    if (p->master > 0)
        fm1core_mo_master = p->master > 1023 ? 1023 : p->master;
}

/* ----------------------------------------------------------------- output --- */
/* the breath (fm1_input.h): frames of ~1.1 ms, fm1_br_step a frame, 0 and 1023 dark, 512 the peak; the level a
 * smoothstep squared x the peak (~60 % of lit, ~30 % with DIM LO) */
static uint8_t fm1core_mo_breath(void)
{
    static uint32_t ph, last_ms, acc;
    uint32_t x, s;
    acc += (fm1_ms - last_ms) * 10u;
    last_ms = fm1_ms;
    while (acc >= 11u) {
        acc -= 11u;
        ph = (ph + fm1_br_step) & 1023u;
    }
    x = ph < 512u ? ph : 1023u - ph;      /* 0..511 */
    s = x * x * (3u * 512u - 2u * x) / 512u / 512u;                  /* smoothstep, 0..511 */
    return (uint8_t)(s * s / 511u * (fm1core_mo_dim_level == 1u ? 77u : 154u) / 511u);
}
static void fm1core_mo_out(void)
{
    fm1panel_t *p = FM1CORE_MO_PANEL;
    const uint8_t *planes[4] = {fm1_led, fm1_led_mid, fm1_led_dim, fm1_led_breath};
    uint8_t levels[4] = {FM1P_LED_LIT, FM1P_LED_MID, FM1P_LED_DIM, 0};
    levels[2] = fm1core_mo_dim_level == 2u ? 64u : fm1core_mo_dim_level == 1u ? FM1P_LED_FAINT : FM1P_LED_DIM;
    levels[3] = fm1core_mo_breath();
    fm1p_leds_planes(p, planes, levels, 4, FM1P_PLAY_GREEN_POS);
    if (fm1core_mo_lcd_writes != fm1core_mo_lcd_seen) {
        if (fm1core_mo_lcd_on && fm1core_mo_bl)
            memcpy(fm1core_mo_lcd_shown, fm1core_mo_lcd, sizeof fm1core_mo_lcd_shown);
        else
            memset(fm1core_mo_lcd_shown, 0, sizeof fm1core_mo_lcd_shown);
        fm1core_mo_lcd_seen = fm1core_mo_lcd_writes;
        fm1p_lcd_out(p, fm1core_mo_lcd_shown, fm1core_mo_lcd_writes);
    }
}

/* ------------------------------------------------------------ the entry points --- */
int fm1core_mo_halted(void) { return fm1core_halted(); }
void fm1core_mo_shutdown(void) { fm1core_run_exit(); }
void fm1core_mo_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write reaches the image at once) */
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, NULL);
}
void fm1core_mo_init(int demo)
{
    fm1panel_t *p = FM1CORE_MO_PANEL;
    (void)demo;
    if (fm1core_mo_booted)
        return;
    fm1core_exit_cleanup = fm1nor_close;
    fm1core_exit_park = fm1coro_park;
    fm1nor_open();
    fm1p_panel_default(p);
    if (p->master <= 0)
        p->master = 512;                  /* (none given: the pot at half) */
    fm1core_mo_co = fm1coro_new(fm1core_mo_main, NULL, 0);
    if (!fm1core_mo_co) {
        printf("%s: no memory for the main loop's stack: halted\n", FM1CORE_ID);
        fm1core_exit(1);
        return;
    }
    fm1core_mo_booted = 1;
    fm1core_mo_in();                      /* (held at power-on) */
    fm1core_mo_pass();                    /* the boot, up to its first wait */
    fm1core_mo_out();
    p->ready = 1;
}
void fm1core_mo_tick(uint32_t ms)
{
    (void)ms;                             /* (one device ms per tick: the clock is TIMER4's) */
    if (!fm1core_mo_running())
        return;
    fm1core_mo_in();
    fm1core_mo_clock_ms();
    fm1core_mo_pass();
}
void fm1core_mo_frame(void)
{
    if (fm1core_mo_running())
        fm1core_mo_out();
}
void fm1core_mo_idle(void)
{
    if (fm1core_mo_running())
        fm1core_mo_out();
}
void fm1core_mo_audio(int16_t *out, uint32_t frames)
{
    while (frames) {
        const uint32_t k = frames < HALF_FRAMES ? frames : HALF_FRAMES;
        uint32_t i;
        if (!fm1core_mo_running() || !fm1core_mo_audio_on || fm1nor_stall_take()) {
            memset(out, 0, (size_t)k * 2u * sizeof *out);
        } else {
            const int32_t *o;
            fm1core_mo_half ^= 1u;        /* (the half the hardware plays next) */
            fm1_alnk0_irq();
            o = &abuf[fm1core_mo_half * HALF_WORDS];
            for (i = 0; i < 2u * k; i++) {
                const int32_t v = o[i] >> 8;
                out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
        }
        out += 2u * k;
        frames -= k;
    }
}
int fm1core_mo_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 15u;
    if (!fm1core_mo_running())
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (cin >= 4u && cin <= 7u) {         /* SysEx (usb.c ep1_rx): its bytes to sysex_byte */
        const uint32_t nb = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
        uint32_t k;
        if (sx_ready && ((pkt >> 8) & 0xFFu) == 0xF0u)
            return 0;                     /* (a frame waits for the main loop: the next one's F0 waits, where the
                                           * device would drop that frame and the host resend it) */
        for (k = 0; k < nb; k++)
            sysex_byte((uint8_t)(pkt >> (8u + 8u * k)));
    } else if (cin >= 8u && cin <= 0xEu) {
        if (mi_w - mi_r >= MQ)
            return 0;                     /* (the ring full: the packet waits, the host retries) */
        midi_in_q[mi_w % MQ] = pkt;
        mi_w++;
    }
    return 1;
}
int fm1core_mo_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted() || fm1core_mo_txq_r == fm1core_mo_txq_w)
        return 0;
    *pkt = fm1core_mo_txq[fm1core_mo_txq_r % FM1CORE_MO_TXQ_N];
    fm1core_mo_txq_r++;
    return 1;
}
void fm1core_mo_dump(void)
{
    printf("%s %s: ms %u, page %u, home %u, track %u, master %d, playing %u; flash writes %u, erases %u; main loop "
           "stack %u B, %u passes; midi in ring %u, out %u\n",
           FM1CORE_ID, FM1CORE_VERSION, (unsigned)fm1_ms, (unsigned)ui.page, (unsigned)ui.home, (unsigned)song.sel,
           (int)fm1core_mo_master, (unsigned)song.playing, (unsigned)fm1nor_dirty(), (unsigned)fm1nor_stalls(),
           (unsigned)fm1coro_stack_peak(fm1core_mo_co), (unsigned)fm1coro_resumes(fm1core_mo_co),
           (unsigned)(mi_w - mi_r), (unsigned)(fm1core_mo_txq_w - fm1core_mo_txq_r));
}
void fm1core_mo_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    if (shed)
        *shed = 0;
    if (cpu_pct)
        *cpu_pct = 0;                     /* (no CPU time here) */
}
void fm1core_mo_ui_info(char *buf, uint32_t n)
{
    if (!buf || !n)
        return;
    if (!fm1core_mo_booted) {
        snprintf(buf, n, "off");
        return;
    }
    snprintf(buf, n, "%s page %u, track %u%s", ui.home ? "home" : "edit", (unsigned)ui.page, (unsigned)song.sel + 1u,
             song.playing ? ", playing" : "");
}
const int8_t *fm1core_mo_keymap(void) { return &FM1_KEYMAP[0][0]; }
uint8_t *fm1core_mo_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_mo_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_mo_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_mo_flash_sync(void) { return 1; }   /* (every write reaches the image at once: SAVE writes it whole) */

/* the module's unload: the main loop's stack */
__attribute__((destructor)) static void fm1core_mo_fini(void)
{
    if (fm1core_mo_co && !fm1coro_inside()) {
        fm1coro_free(fm1core_mo_co);
        fm1core_mo_co = NULL;
    }
}
