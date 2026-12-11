/* SPDX-License-Identifier: GPL-3.0-only */
/* The XMOD core (https://github.com/KotMorderca/XMOD, the pinned, unmodified submodule cores/xmod): Kot Morderca's
 * MOD / XM tracker (FastTracker 2 and ProTracker songs, up to 32 channels, a sampler, songs saved in the flash) on
 * Felucca's hardware layer. XMOD has no Felucca web unit: its browser simulator (host/websim.c) is the pages and the
 * player without the device. So this unit is the DEVICE's: firmware/xmod.c's one compilation unit, replayed here in its
 * order with its options (below), over Felucca's header-only HAL and five of its source files (libc.c, lcd.c, usb.c,
 * storage_hw.c, ota.c) at the commit XMOD's tools/get_felucca.sh fetches, 440e62c (the second submodule
 * cores/xmod-felucca), every firmware/hal header read as xmod_hal.h (clang's -ivfsoverlay: core_xmod.cmake), and the
 * main loop (main.c fm1_main) on a coroutine. Modelled on core_modular1.c (Modular-1: the device's unit on Felucca's
 * HAL, the same way). Why xmod.c is replayed and not included: its xmod_plain_window_init sets the flash controller's
 * plain window with the chip's registers and pi32 asm (cli / csync / sti), which no host compiler takes; here the
 * window is the NOR image itself, so that function is a no-op. Everything else is xmod.c's, line for line, but
 * console.c's cdc_task, wrapped so that main.c's 20 ms frame wait ends the pass (fm1core_xm_cdc_task, below).
 *
 *   the main loop  main.c fm1_main on a coroutine (common/coro.h), from the boot (the 3 s splash) to the loop.
 *                  fm1_wdt_feed (the loop's top, the waits of the boot and the update entry) and the frame wait's
 *                  cdc_task end a pass: each tick(ms) runs one.
 *                  fm1_cstart's power-on record (the boot guard) is done before it; exit() inside parks it for good
 *   the clock      TIMER4 (fm1core_xm_t4) 24000 ticks per device ms, TIMER5's interrupt (main.c fm1_timer5_irq: fm1_ms,
 *                  usb_poll at 2 kHz) ten times per ms, in tick, before the pass
 *   the audio      ALNK0's interrupt (audio.c fm1_alnk0_irq, the real one: the player, MASTER, the MIDI clock out) once
 *                  per 256-frame half, served in the host's blocks; the I2S words (16-bit << 7) >> 8 to s16 (the
 *                  device's -6 dBFS ceiling). The player runs at the DAC's rate, 24 MHz / 544 (44117.6 Hz), as on the
 *                  device. An erase's stall is silence (common/nor.c)
 *   the panel      XMOD's buttons are the FM-1's matrix ids (Felucca's: OCT- OCT+ FX SEL ENV LFO EDIT GLO HOME SAVE ARP
 *                  SEQ PLAY REC = 0..13), encoder k = matrix encoder k: the factory table. Into fm1_in as the scan leaves
 *                  it: held masks, button and note-key edges, encoder steps; a tap is held for one pass. MASTER: the
 *                  ADC's 0..1023
 *   the LEDs       the device's planes (fm1_input.h): lit, mid, the glow, the breath
 *   the LCD        the ST7789's RAM (xmod_hal.h), big-endian as sent; dark while the panel is off
 *   the flash      common/nor.c's 1 MiB image: the song slots (store.c, 0x48000..0xDFFFF, layout.h) and the state
 *                  record, as the firmware writes them
 *   USB MIDI       Felucca's usb.c, its SIE answering at once: midi_in gives each packet to usb.c's midi_in_event (what
 *                  ep1_rx does with an EP1 OUT packet, with ep1_take's room rule), so notes and the transport reach
 *                  pages.c ui_midi and the SysEx frames ota.c (the M-UPGRADE identity FM-1_666); ep1_tx sends through
 *                  fm1_usb_ep_send(1, ..) into this glue's ring (the MIDI clock out: Start, F8, Stop). The host counts
 *                  as enumerated
 *   updates        the update key (F0 22 24 35 7F F7) and the UBOOT key (F0 22 24 35 7D F7) are cleared after each
 *                  interrupt: no update and no chip boot inside a core. An installer gets the identity, then no session
 * Not here: the USB serial port (CDC: the console and the song manager page, web/manager.html, which moves songs over
 * WebSerial: the ABI has MIDI only), USB audio, TRS MIDI, the boot guard's second failed boot, the crash and watchdog
 * paths, the CPU's time (the mixer's CPU line reads 0 %). XMOD_BUILD_ID (build_fw.py: a hash of the sources, so that a
 * new build's first start plays xmod-theme) is pages.c's own default, 1: an empty flash is a first start either way.
 *
 * Macros and statics here are fm1core_xm_-prefixed (the firmware is in this unit). */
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
#define _data_start fm1core_xm_data_start
#define _data_end fm1core_xm_data_end
#define _data_load fm1core_xm_data_load
#define _bss_start fm1core_xm_bss_start
#define _bss_end fm1core_xm_bss_end
#define _pool_start fm1core_xm_pool_start
#define _pool_end fm1core_xm_pool_end
#define _rt_start fm1core_xm_rt_start
#define _rt_end fm1core_xm_rt_end
#define _rt_load fm1core_xm_rt_load
#define _ustack_lo fm1core_xm_ustack_lo
#define _sstack_lo fm1core_xm_sstack_lo
#define _sstack_top fm1core_xm_sstack_top
#define _guard0 fm1core_xm_guard0
#define _guard1 fm1core_xm_guard1
#define _etext fm1core_xm_etext
#define isr_alnk0 fm1core_xm_isr_alnk0
#define isr_timer5 fm1core_xm_isr_timer5

#define memset fm1core_xm_memset          /* libc.c's freestanding three */
#define memcpy fm1core_xm_memcpy
#define memcmp fm1core_xm_memcmp
#define memmove fm1core_xm_memmove        /* (xmod.c's own, below) */

/* ======================================================== firmware/xmod.c, replayed === */
/* ------------------------------------------------------------ build options --- */
#define FELUCCA_FLASH 1          /* flash driver (needed by the update entry) */
#define FELUCCA_OTA 1            /* M-UPGRADE update entry */
#define FELUCCA_OTA_DRYRUN 0
#define FELUCCA_CDC 1            /* USB serial console */
#define FELUCCA_CDC_DEFAULT 1
#define FELUCCA_UAC 1            /* USB audio: the FM-1 is also an audio input on the computer (audio.c) */
#define FELUCCA_UART 0           /* no TRS MIDI yet */
#define FELUCCA_CPU2 0
#define FM1_CPU1_USED 0
#ifndef FELUCCA_ID
#define FELUCCA_ID "FM-1_666"     /* (build_fw.py passes it too) */
#endif
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "XMOD 1.2.1"     /* (build.sh --release passes the tag's) */
#endif
#define XMOD_FIRMWARE 1

/* (the glue's: layout.h before the HAL, whose flash driver the overlay reads with the first HAL header: xmod_hal.h's
 * FL_RANGE_OK is xmod.c's, which names the songs' area) */
#include "layout.h"

/* ------------------------------------------------------------------- HAL --- */
#include <stdint.h>
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_input.h"
#include "fm1_timer.h"
#include "fm1_audio.h"
#include "fm1_adc.h"
#include "fm1_lcd_hw.h"

/* --------------------------------------------- Felucca's base, display, USB --- */
#include "libc.c"
#include "lcd.c"
#include "shim.h"                /* what Felucca's usb.c / ota.c expect from its core.h */
#include "usb.c"
/* XMOD keeps songs from the app area's tail on (layout.h): the flash driver may write there, and the
 * storage calls (storage_hw.c: st_erase, st_prog) take it as a storage area */
#include "layout.h"
#define FL_RANGE_OK(off, n) (FL_IN(off, n, XMOD_SONGS_LO, XMOD_SONGS_HI) || FL_STORE_OK(off, n) || \
                             FL_IN(off, n, FL_OTA_LO, FL_OTA_HI))
#include "fm1_flash.h"
#undef FL_STORE_OK
#define FL_STORE_OK(off, n) (FL_IN(off, n, XMOD_SONGS_LO, XMOD_SONGS_HI) || FL_IN(off, n, FL_DATA_LO, FL_DATA_HI) || \
                             FL_IN(off, n, FL_GLOB_LO, FL_GLOB_HI) || FL_IN(off, n, FL_AUTO_LO, FL_VBANK_HI))
#include "storage_hw.c"

/* fl_plain_window_init with the window from the songs on (the chip's flash controller: SFCENC registers, the cache
 * dropped with the interrupts off). Here the flash is read straight from the NOR image: nothing to set up */
static void xmod_plain_window_init(void) {}
#include "ota.c"

/* ------------------------------------------------------------- XMOD --- */
void *memmove(void *d, const void *s, unsigned n)   /* (libc.c has none) */
{
    uint8_t *a = d;
    const uint8_t *b = s;
    if (a < b)
        while (n--)
            *a++ = *b++;
    else
        while (n--)
            a[n] = b[n];
    return d;
}

#define SONG_SECTION __attribute__((section(".pool")))   /* the arena and the edit buffer: the big RAM */
#include "../engine/song.c"
#include "../engine/player.c"
#include "../engine/ft2_tables.c"
#include "font.h"
#include "songs.h"
#include "audio.c"
#include "gfx.c"
#include "splash.c"
#include "ui.c"
#define cdc_task fm1core_xm_cdc_task_real   /* (the glue's: main.c's wait, below) */
#include "console.c"
#undef cdc_task
/* main.c's loop waits for its 20 ms frame spinning on midi_drain, ota_service and cdc_task while TIMER5's interrupt
 * moves fm1_ms; here no interrupt comes inside a pass, so the wait would never end. cdc_task (console.c's, the serial
 * console) is the wait's last call: a second call in the same device millisecond ends the pass (the coroutine
 * yields), so the wait runs once per ms until its frame is due, as the device's spin does many times per ms. Its other
 * calls (once in the frame, once while the UBOOT notice shows) run as they are */
static void fm1core_xm_cdc_task(void)
{
    static uint32_t seen = 0xFFFFFFFFu;
    fm1core_xm_cdc_task_real();
    if (seen == fm1_ms && fm1coro_inside())
        fm1coro_yield();
    seen = fm1_ms;
}
#define cdc_task fm1core_xm_cdc_task
#include "main.c"
#undef cdc_task
/* ========================================================== end of xmod.c === */
#undef memset
#undef memcpy
#undef memcmp
#undef memmove

#include "exit_end.h"

uint32_t fm1core_xm_data_start[1], fm1core_xm_data_end[1], fm1core_xm_data_load[1], fm1core_xm_bss_start[1],
    fm1core_xm_bss_end[1], fm1core_xm_pool_start[1], fm1core_xm_pool_end[1], fm1core_xm_rt_start[1],
    fm1core_xm_rt_end[1], fm1core_xm_rt_load[1];
char fm1core_xm_ustack_lo[4], fm1core_xm_sstack_lo[4], fm1core_xm_sstack_top[4], fm1core_xm_guard0[4],
    fm1core_xm_guard1[4], fm1core_xm_etext[4];
void fm1core_xm_isr_alnk0(void) {}        /* (the vectors' entry stubs, hal/fm1_isr.S: the glue calls the C handlers) */
void fm1core_xm_isr_timer5(void) {}

/* ---- the glue's state (hidden: reached only through the descriptor) ---- */
fm1panel_t fm1core_xm_panel;
#define FM1CORE_XM_PANEL (&fm1core_xm_panel)
static fm1coro_t *fm1core_xm_co;
static uint8_t fm1core_xm_booted;
static uint32_t fm1core_xm_lcd_seen = 0xFFFFFFFFu;
#define FM1CORE_XM_TXQ_N 256u             /* EP1 IN packets on their way to the host */
static uint32_t fm1core_xm_txq[FM1CORE_XM_TXQ_N], fm1core_xm_txq_w, fm1core_xm_txq_r;
static int16_t fm1core_xm_out[2u * HALF_FRAMES];   /* the last half rendered, as s16, and how much of it is left */
static uint32_t fm1core_xm_out_left;

/* ------------------------------------------------- the HAL's hooks (xmod_hal.h) --- */
static void fm1core_xm_yield(void)
{
    if (fm1coro_inside())
        fm1coro_yield();
}
static void fm1core_xm_sleep_ms(uint32_t ms)  /* fm1_delay_ms: TIMER4's time, as the device's busy-wait */
{
    const uint32_t t0 = fm1core_xm_t4;
    if (!fm1coro_inside())
        return;
    do
        fm1coro_yield();
    while (fm1core_xm_t4 - t0 < ms * 1000u * FM1_TICKS_PER_US);
}
static void fm1core_xm_halt(int code, const char *why)
{
    printf("%s: %s: halted\n", FM1CORE_ID, why);
    fm1core_exit(code);                   /* (inside the main loop: parked there for good) */
}
static void fm1core_xm_ep1_out(const void *p, uint32_t n)   /* (ep1_tx: up to 16 packets, little-endian words) */
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t i;
    for (i = 0; i + 3u < n; i += 4u) {
        if (fm1core_xm_txq_w - fm1core_xm_txq_r >= FM1CORE_XM_TXQ_N)
            fm1core_xm_txq_r++;           /* (the host does not read: the oldest goes, as a host's buffer would drop) */
        fm1core_xm_txq[fm1core_xm_txq_w % FM1CORE_XM_TXQ_N] =
            (uint32_t)b[i] | (uint32_t)b[i + 1] << 8 | (uint32_t)b[i + 2] << 16 | (uint32_t)b[i + 3] << 24;
        fm1core_xm_txq_w++;
    }
}

/* ------------------------------------------------------------- the main loop --- */
static void fm1core_xm_main(void *arg)
{
    (void)arg;
    /* fm1_cstart's records of a power-on (the rest of it is the chip's: clocks, the vectors, the RAM's copies) */
    bootguard.magic = BOOTGUARD_MAGIC;
    bootguard.failed = 0;
    bootguard.pending = 1;
    fm1_main();
}
static int fm1core_xm_running(void) { return fm1core_xm_booted && !fm1core_halted() && !fm1coro_done(fm1core_xm_co); }
static void fm1core_xm_pass(void)
{
    if (fm1coro_resume(fm1core_xm_co) <= 0 && !fm1core_halted()) {
        printf("%s: the main loop returned: halted\n", FM1CORE_ID);
        fm1core_exit(0);
    }
}

/* one device millisecond: TIMER4, TIMER5's interrupt ten times (the key scan is the glue's; fm1_ms; usb_poll every
 * fifth) */
static void fm1core_xm_clock_ms(void)
{
    uint32_t i;
    if (usb.up && !usb.config)
        usb.config = 1;                   /* (enumerated: the host's SET_CONFIGURATION, which no SIE brings here) */
    for (i = 0; i < 10u; i++) {
        fm1core_xm_t4 += 100u * FM1_TICKS_PER_US;
        if (fm1core_xm_t5_on)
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
static void fm1core_xm_in(void)
{
    fm1panel_t *p = FM1CORE_XM_PANEL;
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
        fm1core_xm_master = p->master > 1023 ? 1023 : p->master;
}

/* ----------------------------------------------------------------- output --- */
/* the breath (fm1_input.h): frames of ~1.1 ms, fm1_br_step a frame, 0 and 1023 dark, 512 the peak; the level a
 * smoothstep squared x the peak (~60 % of lit, ~30 % with DIM LO) */
static uint8_t fm1core_xm_breath(void)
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
    return (uint8_t)(s * s / 511u * (fm1core_xm_dim_level == 1u ? 77u : 154u) / 511u);
}
static void fm1core_xm_out_panel(void)
{
    fm1panel_t *p = FM1CORE_XM_PANEL;
    const uint8_t *planes[4] = {fm1_led, fm1_led_mid, fm1_led_dim, fm1_led_breath};
    uint8_t levels[4] = {FM1P_LED_LIT, FM1P_LED_MID, FM1P_LED_DIM, 0};
    levels[2] = fm1core_xm_dim_level == 2u ? 64u : fm1core_xm_dim_level == 1u ? FM1P_LED_FAINT : FM1P_LED_DIM;
    levels[3] = fm1core_xm_breath();
    fm1p_leds_planes(p, planes, levels, 4, FM1P_PLAY_GREEN_POS);
    if (fm1core_xm_lcd_writes != fm1core_xm_lcd_seen) {
        if (fm1core_xm_lcd_on && fm1core_xm_bl)
            memcpy(fm1core_xm_lcd_shown, fm1core_xm_lcd, sizeof fm1core_xm_lcd_shown);
        else
            memset(fm1core_xm_lcd_shown, 0, sizeof fm1core_xm_lcd_shown);
        fm1core_xm_lcd_seen = fm1core_xm_lcd_writes;
        fm1p_lcd_out(p, fm1core_xm_lcd_shown, fm1core_xm_lcd_writes);
    }
}

/* ------------------------------------------------------------ the entry points --- */
int fm1core_xm_halted(void) { return fm1core_halted(); }
void fm1core_xm_shutdown(void) { fm1core_run_exit(); }
void fm1core_xm_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write reaches the image at once) */
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, NULL);
}
void fm1core_xm_init(int demo)
{
    fm1panel_t *p = FM1CORE_XM_PANEL;
    (void)demo;
    if (fm1core_xm_booted)
        return;
    fm1core_exit_cleanup = fm1nor_close;
    fm1core_exit_park = fm1coro_park;
    fm1nor_open();
    fm1p_panel_default(p);
    if (p->master <= 0)
        p->master = 512;                  /* (none given: the pot at half) */
    fm1core_xm_co = fm1coro_new(fm1core_xm_main, NULL, 0);
    if (!fm1core_xm_co) {
        printf("%s: no memory for the main loop's stack: halted\n", FM1CORE_ID);
        fm1core_exit(1);
        return;
    }
    fm1core_xm_booted = 1;
    fm1core_xm_in();                      /* (held at power-on) */
    fm1core_xm_pass();                    /* the boot, up to its first wait */
    fm1core_xm_out_panel();
    p->ready = 1;
}
void fm1core_xm_tick(uint32_t ms)
{
    (void)ms;                             /* (one device ms per tick: the clock is TIMER4's) */
    if (!fm1core_xm_running())
        return;
    fm1core_xm_in();
    fm1core_xm_clock_ms();
    fm1core_xm_pass();
}
void fm1core_xm_frame(void)
{
    if (fm1core_xm_running())
        fm1core_xm_out_panel();
}
void fm1core_xm_idle(void)
{
    if (fm1core_xm_running())
        fm1core_xm_out_panel();
}
/* the host's blocks from the device's 256-frame halves: a half rendered (audio.c fm1_alnk0_irq) when the last is used
 * up, into the half the hardware plays next */
void fm1core_xm_audio(int16_t *out, uint32_t frames)
{
    while (frames) {
        uint32_t k, i;
        if (!fm1core_xm_out_left) {
            if (!fm1core_xm_running() || !fm1core_xm_audio_on || fm1nor_stall_take()) {
                memset(fm1core_xm_out, 0, sizeof fm1core_xm_out);
            } else {
                const int32_t *o;
                fm1core_xm_half ^= 1u;    /* (the half the hardware plays next) */
                fm1_alnk0_irq();
                o = &abuf[fm1core_xm_half * HALF_WORDS];
                for (i = 0; i < 2u * HALF_FRAMES; i++) {
                    const int32_t v = o[i] >> 8;
                    fm1core_xm_out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
                }
            }
            fm1core_xm_out_left = HALF_FRAMES;
        }
        k = frames < fm1core_xm_out_left ? frames : fm1core_xm_out_left;
        memcpy(out, &fm1core_xm_out[2u * (HALF_FRAMES - fm1core_xm_out_left)], (size_t)k * 2u * sizeof *out);
        fm1core_xm_out_left -= k;
        out += 2u * k;
        frames -= k;
    }
}
int fm1core_xm_midi_in(uint32_t pkt)
{
    if (!fm1core_xm_running())
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (MQ - (mi_w - mi_r) < EP1_ROOM)
        return 0;                         /* (ep1_take's rule: the packet waits, the host retries) */
    if (sx_ready && (pkt & 15u) >= 4u && (pkt & 15u) <= 7u && ((pkt >> 8) & 0xFFu) == 0xF0u)
        return 0;                         /* (a frame waits for the main loop: the next one's F0 waits, where the
                                           * device would drop that frame and the host resend it) */
    midi_in_event(pkt);
    return 1;
}
int fm1core_xm_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted() || fm1core_xm_txq_r == fm1core_xm_txq_w)
        return 0;
    *pkt = fm1core_xm_txq[fm1core_xm_txq_r % FM1CORE_XM_TXQ_N];
    fm1core_xm_txq_r++;
    return 1;
}
static const char *const FM1CORE_XM_PAGES[NPAGES] = {"HOME", "SEQ", "ENV", "LFO", "GLO", "SAVE", "FX"};
void fm1core_xm_dump(void)
{
    printf("%s %s: ms %u, page %s, song %d, playing %u, row %u, edit %u; flash writes %u, erases %u; main loop "
           "stack %u B, %u passes; midi in ring %u, out %u\n",
           FM1CORE_ID, FM1CORE_VERSION, (unsigned)fm1_ms, FM1CORE_XM_PAGES[ui.page % NPAGES], ui.song_cur,
           (unsigned)player_playing(), (unsigned)ui.row, (unsigned)ui.edit, (unsigned)fm1nor_dirty(),
           (unsigned)fm1nor_stalls(), (unsigned)fm1coro_stack_peak(fm1core_xm_co),
           (unsigned)fm1coro_resumes(fm1core_xm_co), (unsigned)(mi_w - mi_r),
           (unsigned)(fm1core_xm_txq_w - fm1core_xm_txq_r));
}
void fm1core_xm_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    if (shed)
        *shed = 0;
    if (cpu_pct)
        *cpu_pct = 0;                     /* (no CPU time here) */
}
void fm1core_xm_ui_info(char *buf, uint32_t n)
{
    if (!buf || !n)
        return;
    if (!fm1core_xm_booted) {
        snprintf(buf, n, "off");
        return;
    }
    snprintf(buf, n, "page %s, %s, row %u%s", FM1CORE_XM_PAGES[ui.page % NPAGES],
             player_playing() ? "playing" : "stopped", (unsigned)ui.row, ui.edit ? ", edit" : "");
}
const int8_t *fm1core_xm_keymap(void) { return &FM1_KEYMAP[0][0]; }
uint8_t *fm1core_xm_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_xm_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_xm_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_xm_flash_sync(void) { return 1; }   /* (every write reaches the image at once: SAVE writes a song whole) */

/* the module's unload: the main loop's stack */
__attribute__((destructor)) static void fm1core_xm_fini(void)
{
    if (fm1core_xm_co && !fm1coro_inside()) {
        fm1coro_free(fm1core_xm_co);
        fm1core_xm_co = NULL;
    }
}
