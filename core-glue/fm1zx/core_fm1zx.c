/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 ZX core (https://github.com/okulik/fm1-zx, the pinned, unmodified submodule cores/fm1-zx): Orest Kulik's
 * ZX Spectrum 48K emulator for the FM-1. FM-1 ZX has no emulator build of its firmware (its tests and its web demo
 * run the release image in fm1-emu), so this core is its DEVICE build, with felucca-bsp's hardware headers read as
 * fm1zx_hal.h (clang's -ivfsoverlay: core.cmake). This unit is platform/fm1's main.c, audio.c, input.c, fmsave.c,
 * usbota.c (with felucca-bsp's chip/usb.c and chip/ota.c, as on the device) and lcd.c; the machine (core/, the Z80
 * libraries), the FM sound (core/sound) and the hardware-free firmware (app/) are core.cmake's EXTRA_SOURCES, built
 * as the device builds them (the device's renamed RAMTEXT / XIP copies are the same code, called directly here). The
 * data the device links: the 48K ROM (zx_rom_data) and the built-in game pack, which fmzx-pack (the firmware's Rust
 * host tool) builds from games/games.toml in the generate step (fm1zx_embed.py makes both headers). Running it as
 * the chip does:
 *
 *   the main loop  main.c fmzx_main on a coroutine (common/coro.h), from the boot to the loop's for (;;): fm1_wdt_feed
 *                  (once a pass of the loop, and each ms of the LCD's boot waits) ends a pass, each tick(ms) runs
 *                  one. fmzx_cstart (crt0's start-up: the chip's clocks, RAM copies, the UBOOT gesture) is not run:
 *                  a core boots once per power-on, its statics zero
 *   the clock      TIMER4 (fm1core_zx_t4) 24000 ticks per device ms, TIMER5's interrupt (main.c fm1_timer5_irq: the
 *                  key scan, usbota_poll_isr at 2 kHz: fm1_ms and usb_poll) ten times per ms, in tick, before the pass
 *   the audio      ALNK0's interrupt (audio.c fm1_alnk0_irq, the real one: the FIFO the main loop fills a Spectrum
 *                  frame at a time, its gain, its mute) once per 128-frame block audio() asks for, into the half the
 *                  hardware would play next; the I2S words (Q23) >> 8 to s16. The main loop runs a Spectrum frame
 *                  whenever fewer than 1024 samples are queued, as on the device (paced by the audio out). The
 *                  device's DAC runs at 24 MHz / 544 (44117.6 Hz) and the beeper at 750000 / 17 (the same): played
 *                  here at the ABI's 44100 Hz, 0.04 % low. An erase's stall is silence (common/nor.c)
 *   the panel      FM-1 ZX reads the FM-1's matrix ids (keymap.h: buttons 0..13 OCT- OCT+ FX SCL ENV LFO EDIT GLO
 *                  HOME SAVE ARP SEQ PLAY REC, notes 0..26, encoders SELECT ALGORITHM K1..K4 PRESETS): the factory
 *                  table (fm1p_panel_default). Into fm1_in as the scan leaves it: held masks, edges, encoder steps;
 *                  a tap is held for one pass. MASTER: the ADC's 0..1023 (the game's volume, every 10 frames).
 *                  No LEDs (FM-1 ZX lights none)
 *   the LCD        lcd.c's own driver on an ST7789 by its commands (fm1zx_hal.h): RGB444 as the release sends it
 *                  (FMZX_LCD_RGB565 0), the band scheduler's budget at the boot's divider (4), shown as RGB565
 *   the flash      common/nor.c's 1 MiB image (A), the device's offsets and format: the saved game (fmsave.c, 13
 *                  sectors at 0xEA000, docs/save-format.md) through usbota.c's fmzx_flash_* and felucca-bsp's API
 *   USB MIDI       felucca-bsp's usb.c, its SIE answering at once: midi_in gives each packet to usb.c's midi_in_event
 *                  (what ep1_rx does with an EP1 OUT packet, with ep1_take's room rules: no room, "retry"); the main
 *                  loop's usbota_service drops the MIDI (FM-1 ZX plays none) and answers the FM-1 Firmware Hub's
 *                  handshake (ota.c: the identity FM-1_048); usb_poll's ep1_tx sends the replies through
 *                  fm1_usb_ep_send(1, ..) into this glue's out ring. The host counts as enumerated (usb.config 1)
 *   updates        the update key (F0 22 24 35 7F F7, usb.ota_req) and the UBOOT key (F0 22 24 35 7D F7,
 *                  usb.uboot_req) are cleared after each interrupt: no update and no chip boot inside a core. An
 *                  installer gets the identity, then no session
 * Not here: the boot probe (FMZX_BOOT_PROBE 0, as the release), the crash and watchdog paths, the CPU's time.
 *
 * Macros and statics here are fm1core_zx_-prefixed (the firmware is in this unit). */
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

/* the generate step's data (core.cmake): the ROM (the device's rom_data.c) and the built-in game pack */
#include "fm1zx_rom_data.h"               /* zx_rom_data[16384] */
#include "fm1zx_pack_data.h"              /* fm1core_zx_pack[], fm1core_zx_pack_len */

/* what the device's build gives these units (platform/fm1/CMakeLists.txt): the release's flags, and usbota.c's USB
 * identity. usbota.c's flash write regions and the unique-ID read, here before main.c pulls in the HAL */
#define FMZX_LCD_DIVIDER 4
#define FMZX_LCD_RGB565 0
#define FMZX_BOOT_PROBE 0
#define FMZX_PRODUCT "FM-1_048"
#define FELUCCA_ID "FM-1_048"
#define FELUCCA_USB_PRODUCT "FM-1 ZX"
#define FELUCCA_USB_MANUFACTURER "FM-1 ZX contributors"
#define FELUCCA_USB_SERIAL_FN fmzx_usb_serial
#define FM1_FLASH_WRITE_REGIONS(X) X(0xE0000u, 0xE5000u) X(0xEA000u, 0xF7000u)
#define FL_UID 1

/* main.c's start-up from crt0 (fmzx_cstart) is the chip's: never called here, so never compiled (a static that
 * nothing uses); main.c's later "void fmzx_cstart(void)" keeps this internal linkage */
static void fm1core_zx_cstart_unused(void);
#define fmzx_cstart fm1core_zx_cstart_unused
/* main.c's open_pack finds the pack after the image (the first 4 KiB boundary after _app_image_end, up to
 * _app_slot_end: 32-bit addresses); here the pack is the generated array. The device's definition becomes an unused
 * static (open_pack(void) -> fm1core_zx_open_pack_void()), its call this glue's (open_pack() ->
 * fm1core_zx_open_pack_()), which does the same with the array: pack_open on it, pack_base, the game count */
static uint32_t fm1core_zx_open_pack_(void);
#define open_pack(v) fm1core_zx_open_pack_##v()

#include "main.c"                         /* the device's units (platform/fm1), the HAL as fm1zx_hal.h */
#include "audio.c"
#include "input.c"
#include "fmsave.c"
#include "usbota.c"                       /* (with bsp/chip/usb.c and ota.c) */
#include "lcd.c"
#undef far                                /* (lcd.c's name for its table) */
#undef open_pack
#undef fmzx_cstart

#include "exit_end.h"

static uint32_t fm1core_zx_open_pack_(void)
{
    uint32_t count = 0;
    if (pack_open(fm1core_zx_pack, fm1core_zx_pack_len, &count) == ZX_OK) {
        pack_base = fm1core_zx_pack;
        return count;
    }
    pack_base = 0;
    return 0;
}

/* ---- the glue's state (hidden: reached only through the descriptor) ---- */
fm1panel_t fm1core_zx_panel;
#define FM1CORE_ZX_PANEL (&fm1core_zx_panel)
static fm1coro_t *fm1core_zx_co;
static uint8_t fm1core_zx_booted;
static uint32_t fm1core_zx_lcd_seen = 0xFFFFFFFFu;
static uint16_t fm1core_zx_lcd_shown[240u * 240u];  /* what the panel shows: its RAM, or dark while off */
#define FM1CORE_ZX_TXQ_N 256u             /* EP1 IN packets on their way to the host */
static uint32_t fm1core_zx_txq[FM1CORE_ZX_TXQ_N], fm1core_zx_txq_w, fm1core_zx_txq_r;

/* ------------------------------------------------- the HAL's hooks (fm1zx_hal.h) --- */
static void fm1core_zx_yield(void)
{
    if (fm1coro_inside())
        fm1coro_yield();
}
static void fm1core_zx_sleep_ms(uint32_t ms)  /* fm1_delay_ms: TIMER4's time, as the device's busy-wait */
{
    const uint32_t t0 = fm1core_zx_t4;
    if (!fm1coro_inside())
        return;
    do
        fm1coro_yield();
    while (fm1core_zx_t4 - t0 < ms * 1000u * FM1_TICKS_PER_US);
}
static void fm1core_zx_halt(int code, const char *why)
{
    printf("%s: %s: halted\n", FM1CORE_ID, why);
    fm1core_exit(code);                   /* (inside the main loop: parked there for good) */
}
static void fm1core_zx_ep1_out(const void *p, uint32_t n)   /* (ep1_tx: up to 16 packets, little-endian words) */
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t i;
    for (i = 0; i + 3u < n; i += 4u) {
        if (fm1core_zx_txq_w - fm1core_zx_txq_r >= FM1CORE_ZX_TXQ_N)
            fm1core_zx_txq_r++;           /* (the host does not read: the oldest goes, as a host's buffer would drop) */
        fm1core_zx_txq[fm1core_zx_txq_w % FM1CORE_ZX_TXQ_N] =
            (uint32_t)b[i] | (uint32_t)b[i + 1] << 8 | (uint32_t)b[i + 2] << 16 | (uint32_t)b[i + 3] << 24;
        fm1core_zx_txq_w++;
    }
}

/* ------------------------------------------------------------- the main loop --- */
static void fm1core_zx_main(void *arg)
{
    (void)arg;
    fmzx_main();
}
static int fm1core_zx_running(void) { return fm1core_zx_booted && !fm1core_halted() && !fm1coro_done(fm1core_zx_co); }
static void fm1core_zx_pass(void)
{
    if (fm1coro_resume(fm1core_zx_co) <= 0 && !fm1core_halted()) {
        printf("%s: the main loop returned: halted\n", FM1CORE_ID);
        fm1core_exit(0);
    }
}

/* one device millisecond: TIMER4, TIMER5's interrupt ten times (the key scan is the glue's; usbota_poll_isr every
 * fifth: fm1_ms, usb_poll) */
static void fm1core_zx_clock_ms(void)
{
    uint32_t i;
    if (usb.up && !usb.config)
        usb.config = 1;                   /* (enumerated: the host's SET_CONFIGURATION, which no SIE brings here) */
    for (i = 0; i < 10u; i++) {
        fm1core_zx_t4 += 100u * FM1_TICKS_PER_US;
        if (fm1core_zx_t5_on)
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
static void fm1core_zx_in(void)
{
    fm1panel_t *p = FM1CORE_ZX_PANEL;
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
        fm1core_zx_master = p->master > 1023 ? 1023 : p->master;
}

/* ----------------------------------------------------------------- output --- */
static void fm1core_zx_out(void)
{
    fm1panel_t *p = FM1CORE_ZX_PANEL;
    if (fm1core_zx_lcd_writes != fm1core_zx_lcd_seen) {
        if (fm1core_zx_lcd_on && fm1core_zx_bl)
            memcpy(fm1core_zx_lcd_shown, fm1core_zx_lcd, sizeof fm1core_zx_lcd_shown);
        else
            memset(fm1core_zx_lcd_shown, 0, sizeof fm1core_zx_lcd_shown);
        fm1core_zx_lcd_seen = fm1core_zx_lcd_writes;
        fm1p_lcd_out(p, fm1core_zx_lcd_shown, fm1core_zx_lcd_writes);
    }
}

/* ------------------------------------------------------------ the entry points --- */
int fm1core_zx_halted(void) { return fm1core_halted(); }
void fm1core_zx_shutdown(void) { fm1core_run_exit(); }
void fm1core_zx_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write reaches the image at once) */
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, NULL);
}
void fm1core_zx_init(int demo)
{
    fm1panel_t *p = FM1CORE_ZX_PANEL;
    (void)demo;
    if (fm1core_zx_booted)
        return;
    fm1core_exit_cleanup = fm1nor_close;
    fm1core_exit_park = fm1coro_park;
    fm1nor_open();
    fm1p_panel_default(p);
    if (p->master <= 0)
        p->master = 512;                  /* (none given: the pot at half) */
    fm1core_zx_co = fm1coro_new(fm1core_zx_main, NULL, 0);
    if (!fm1core_zx_co) {
        printf("%s: no memory for the main loop's stack: halted\n", FM1CORE_ID);
        fm1core_exit(1);
        return;
    }
    fm1core_zx_booted = 1;
    fm1core_zx_in();                      /* (held at power-on) */
    fm1core_zx_pass();                    /* the boot, up to its first wait */
    fm1core_zx_out();
    p->ready = 1;
}
void fm1core_zx_tick(uint32_t ms)
{
    (void)ms;                             /* (one device ms per tick: the clock is TIMER4's) */
    if (!fm1core_zx_running())
        return;
    fm1core_zx_in();
    fm1core_zx_clock_ms();
    fm1core_zx_pass();
}
void fm1core_zx_frame(void)
{
    if (fm1core_zx_running())
        fm1core_zx_out();
}
void fm1core_zx_idle(void)
{
    if (fm1core_zx_running())
        fm1core_zx_out();
}
void fm1core_zx_audio(int16_t *out, uint32_t frames)
{
    while (frames) {
        const uint32_t k = frames < AUDIO_BLOCK_FRAMES ? frames : AUDIO_BLOCK_FRAMES;
        uint32_t i;
        if (!fm1core_zx_running() || !fm1core_zx_audio_on || fm1nor_stall_take()) {
            memset(out, 0, (size_t)k * 2u * sizeof *out);
        } else {
            const int32_t *o;
            fm1core_zx_half ^= 1u;        /* (the half the hardware plays next) */
            fm1_alnk0_irq();
            o = &abuf[fm1core_zx_half * HALF_WORDS];
            for (i = 0; i < 2u * k; i++) {
                const int32_t v = o[i] >> 8;
                out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
        }
        out += 2u * k;
        frames -= k;
    }
}
int fm1core_zx_midi_in(uint32_t pkt)
{
    if (!fm1core_zx_running())
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (MQ - (mi_w - mi_r) < EP1_ROOM || !sx_fits(3u))
        return 0;                         /* (ep1_take's rules: the packet waits, the host retries) */
    midi_in_event(pkt);
    return 1;
}
int fm1core_zx_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted() || fm1core_zx_txq_r == fm1core_zx_txq_w)
        return 0;
    *pkt = fm1core_zx_txq[fm1core_zx_txq_r % FM1CORE_ZX_TXQ_N];
    fm1core_zx_txq_r++;
    return 1;
}
static const char *fm1core_zx_view_name(int v)
{
    static const char *const names[] = {"picker", "game", "menu", "keys", "keyboard", "paused", "message", "saved"};
    return v >= 0 && v < (int)(sizeof names / sizeof names[0]) ? names[v] : "?";
}
void fm1core_zx_dump(void)
{
    printf("%s %s: ms %u, view %s, game %u (%s), frames %u, underruns %u, overflows %u, lcd pending %u, saved %d, "
           "save %s; flash writes %u, erases %u; main loop stack %u B, %u passes; midi in ring %u, out %u\n",
           FM1CORE_ID, FM1CORE_VERSION, (unsigned)fm1_ms, fm1core_zx_view_name(menu_view(&mn)),
           (unsigned)game.index, game.loaded ? "loaded" : "not loaded", (unsigned)fmzx_stats.frames,
           (unsigned)fmzx_stats.underruns, (unsigned)fmzx_stats.overflows, (unsigned)fmzx_stats.pending,
           (int)mn.saved, fmsave_busy() ? "busy" : "idle", (unsigned)fm1nor_dirty(), (unsigned)fm1nor_stalls(),
           (unsigned)fm1coro_stack_peak(fm1core_zx_co), (unsigned)fm1coro_resumes(fm1core_zx_co),
           (unsigned)(mi_w - mi_r), (unsigned)(fm1core_zx_txq_w - fm1core_zx_txq_r));
}
void fm1core_zx_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    if (shed)
        *shed = fmzx_stats.underruns;
    if (cpu_pct)
        *cpu_pct = 0;                     /* (no CPU time here) */
}
void fm1core_zx_ui_info(char *buf, uint32_t n)
{
    if (!buf || !n)
        return;
    if (!fm1core_zx_booted) {
        snprintf(buf, n, "off");
        return;
    }
    snprintf(buf, n, "view %s, game %u%s, frames %u", fm1core_zx_view_name(menu_view(&mn)), (unsigned)game.index,
             game.loaded ? "" : " (not loaded)", (unsigned)fmzx_stats.frames);
}
const int8_t *fm1core_zx_keymap(void) { return &FM1_KEYMAP[0][0]; }
uint8_t *fm1core_zx_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_zx_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_zx_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_zx_flash_sync(void) { return 1; }   /* (every write reaches the image at once) */

/* the module's unload: the main loop's stack */
__attribute__((destructor)) static void fm1core_zx_fini(void)
{
    if (fm1core_zx_co && !fm1coro_inside()) {
        fm1coro_free(fm1core_zx_co);
        fm1core_zx_co = NULL;
    }
}
