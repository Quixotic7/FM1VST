/* SPDX-License-Identifier: GPL-3.0-only */
/* The glue for Tentacletunes' firmwares (NYMA, ABYSS), in two parts of one file. core_<id>.c sets FM1CORE_TT_P (the
 * entry points' prefix), then
 *   #include "tentacle_glue.h"           part 1: the C library, the helpers, the linker's symbols renamed
 *   #include "<firmware>/src/<name>.c"   the DEVICE's one unit, its hardware headers read as tentacle_hal.h
 *   #define FM1CORE_TT_INFO(buf, n)      the ui_info line
 *   #include "tentacle_glue.h"           part 2: the device around it, and the entry points (fw_desc.h's)
 * and nothing of the firmware's boot or loop is replayed by hand:
 *
 *   the main loop  app_main, the real one, on a coroutine (common/coro.h): the splash, the questions at power-on, the
 *                  intro, the endless loop. fm1_wdt_feed (every loop and wait of the firmware feeds it) ends a pass;
 *                  each tick runs one, so a save's fade-out (NYMA's audio_quiet) waits while the sound goes on.
 *                  fm1_cstart (the RAM's copies, the boot guard, the boot log's opening) is the chip's: not run, so
 *                  the boot log writes nothing (blog_on 0)
 *   the clock      TIMER4 24000 ticks a device ms; fm1_ms once a ms when the scan runs (fm1_timer5_irq's: its key
 *                  scan and its USB poll are the glue's)
 *   the audio      fm1_alnk0_irq, the real one, once per 128-frame block into the half played next; the codec's
 *                  24-bit words >> OUT_SHIFT to s16 (Q15 = 0 dBFS, as the family). A flash erase is silence (nor.c)
 *   the panel      the FM-1's matrix ids are the firmware's button numbers, encoder k = matrix encoder k: the factory
 *                  table. A tap is held for one pass
 *   the LEDs       the four planes (lit, mid, the glow, the breath) and the power-on sweep's picture
 *   the LCD        what the panel holds, shown when a pass ends (a picture still being sent is not shown half done)
 *   the flash      common/nor.c's 1 MiB image behind fl_*: the firmware's own formats and places
 *   USB MIDI       midi_in as usb.c's ep1_take / midi_in_event take it (a SysEx waits while one is pending), out as
 *                  ep1_tx sends it (SysEx first). M-UPGRADE's identity is the firmware's own ota.c. The update and
 *                  UBOOT keys are cleared: no update inside a core
 * Not here: TRS MIDI IN, the USB serial console, the crash screen, the CPU's time (0). */
#ifndef FM1CORE_TT_PART1
#define FM1CORE_TT_PART1
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the NOR image */
#include "coro.h"                         /* (core-glue/common) the main loop's coroutine */
#include "version.h"
#include "exit.h"                         /* exit / atexit -> fm1core_exit / fm1core_atexit (common/exit.h) */

/* the linker's symbols (app.ld) fm1_cstart walks (it is not run), and the vectors' entry stubs: the glue's own */
#define _data_start fm1core_tt_data_start
#define _data_end fm1core_tt_data_end
#define _data_load fm1core_tt_data_load
#define _bss_start fm1core_tt_bss_start
#define _bss_end fm1core_tt_bss_end
#define _pool_start fm1core_tt_pool_start
#define _pool_end fm1core_tt_pool_end
#define _rt_start fm1core_tt_rt_start
#define _rt_end fm1core_tt_rt_end
#define _rt_load fm1core_tt_rt_load
#define isr_alnk0 fm1core_tt_isr_alnk0
#define isr_timer5 fm1core_tt_isr_timer5
#define memset fm1core_tt_memset          /* libc.c's freestanding three */
#define memcpy fm1core_tt_memcpy
#define memcmp fm1core_tt_memcmp

#else                                     /* ---------------------------------------------- part 2 --- */
#undef memset
#undef memcpy
#undef memcmp
#include "exit_end.h"

uint32_t _data_start[1], _data_end[1], _data_load[1], _bss_start[1], _bss_end[1], _pool_start[1], _pool_end[1],
    _rt_start[1], _rt_end[1], _rt_load[1];
void isr_alnk0(void) {}
void isr_timer5(void) {}

#define FM1CORE_TT_CAT2(a, b) a##b
#define FM1CORE_TT_CAT(a, b) FM1CORE_TT_CAT2(a, b)
#define FM1CORE_TT(n) FM1CORE_TT_CAT(FM1CORE_TT_CAT(fm1core_, FM1CORE_TT_P), FM1CORE_TT_CAT(_, n))

/* ---- the glue's state (hidden: reached only through the descriptor) ---- */
fm1panel_t FM1CORE_TT(panel);
#define FM1CORE_TT_PANEL (&FM1CORE_TT(panel))
static fm1coro_t *fm1core_tt_co;
static uint8_t fm1core_tt_booted, fm1core_tt_whole;   /* whole: the last pass ended (not in a wait): show the LCD */
static uint32_t fm1core_tt_lcd_seen = 0xFFFFFFFFu;

/* ------------------------------------------------------ the HAL's hooks --- */
static void fm1core_tt_yield(void)
{
    if (!fm1coro_inside())
        return;
    fm1core_tt_whole = 1;
    fm1coro_yield();
}
static void fm1core_tt_wait_until(uint32_t t4)
{
    while (fm1coro_inside() && (int32_t)(t4 - fm1core_tt_t4) > 0) {
        fm1core_tt_whole = 0;
        fm1coro_yield();
    }
}
static void fm1core_tt_halt(int code, const char *why)
{
    printf("%s: %s: halted\n", FM1CORE_ID, why);
    fm1core_tt_whole = 1;
    fm1core_exit(code);                   /* (inside the main loop: parked there for good) */
}

/* -------------------------------------------------------- the main loop --- */
static void fm1core_tt_main(void *arg)
{
    (void)arg;
    app_main();
}
static int fm1core_tt_running(void) { return fm1core_tt_booted && !fm1core_halted() && !fm1coro_done(fm1core_tt_co); }
static void fm1core_tt_pass(void)
{
    if (fm1coro_resume(fm1core_tt_co) <= 0 && !fm1core_halted())
        fm1core_tt_halt(0, "the main loop returned");
}
static void fm1core_tt_clock_ms(void)     /* one device millisecond */
{
    fm1core_tt_t4 += 1000u * FM1_TICKS_PER_US;
    if (fm1core_tt_t5_on)
        fm1_ms++;
    if (usb.up)
        usb.config = 1;                   /* a host is there: MIDI out flows */
    if (usb.ota_req || usb.uboot_req) {
        usb.ota_req = usb.uboot_req = 0;
        printf("%s: an update or UBOOT requested over USB: ignored (no update inside a core)\n", FM1CORE_ID);
    }
}

/* -------------------------------------------------------- input, output --- */
static void fm1core_tt_in(void)           /* the panel into fm1_in as the scan leaves it */
{
    fm1panel_t *p = FM1CORE_TT_PANEL;
    const uint32_t b = (p->buttons | fm1p_take_button_taps(p)) & 0x3FFFu;
    uint32_t n;
    fm1_in.pressed |= b & ~fm1_in.buttons;
    fm1_in.released |= fm1_in.buttons & ~b;
    fm1_in.buttons = b;
    fm1_in.notes = (p->keys | fm1p_take_key_taps(p)) & ((1u << 27) - 1u);
    for (n = 0; n < FM1_NENC; n++)
        fm1_in.enc_steps[n] = (int16_t)(fm1_in.enc_steps[n] + fm1p_take_enc(p, n));
    fm1core_tt_master = p->master < 0 ? 0 : p->master > 1023 ? 1023 : p->master;
}
/* the breath (fm1_input.h): 1024 frames of ~1.1 ms, dark .. ~60 % of lit and back, a smoothstep squared */
static uint8_t fm1core_tt_breath(void)
{
    uint32_t x = (fm1_ms * 10u / 11u & 1023u) >> 1;
    x = x & 256u ? 511u - x : x;
    x = x * x * (768u - 2u * x) >> 16;
    return (uint8_t)(x * x / 255u * 154u / 256u);
}
static void fm1core_tt_out(void)
{
    fm1panel_t *p = FM1CORE_TT_PANEL;
    const uint8_t *planes[4] = {fm1_led, fm1_led_mid, fm1_led_dim, fm1_led_breath};
    const uint8_t levels[4] = {FM1P_LED_LIT, FM1P_LED_MID, FM1P_LED_DIM, fm1core_tt_breath()};
    const uint32_t f = (fm1core_tt_t4 - fm1core_tt_an_t0) / (1100u * FM1_TICKS_PER_US);   /* (a scan frame: 1.1 ms) */
    uint32_t c, l;
    if (fm1core_tt_an_run) {              /* the sweep owns the LEDs until it is stopped (a button down: its end) */
        for (c = 0; c < FM1_NCOL; c++)
            for (l = 0; l < FM1P_NLINE; l++) {
                const int32_t id = FM1_KEYMAP[l + 1u][c];
                uint32_t a = id < 0 ? 0u : fm1_anim_level(fm1_in.notes | fm1_in.buttons ? FM1_ANIM_FRAMES : f,
                                                          (uint32_t)id, fm1core_tt_an_glow);
                uint32_t lv = (a & 0x7Fu) * 255u / 64u;
                if ((a & FM1_ANIM_GLOW) && lv < FM1P_LED_DIM)
                    lv = FM1P_LED_DIM;
                p->led[c][l] = (uint8_t)(lv > 255u ? 255u : lv);
            }
        p->led_play_green = p->led[FM1P_PLAY_GREEN_POS >> 3][(FM1P_PLAY_GREEN_POS & 7u) - 1u];
    } else {
        fm1p_leds_planes(p, planes, levels, 4, FM1P_PLAY_GREEN_POS);
    }
    if (fm1core_tt_whole && fm1core_tt_lcd_writes != fm1core_tt_lcd_seen && fm1core_tt_lcd_on && fm1core_tt_bl) {
        fm1core_tt_lcd_seen = fm1core_tt_lcd_writes;
        fm1p_lcd_out(p, fm1core_tt_lcd, fm1core_tt_lcd_writes);
    }
}

/* ------------------------------------------------------ the entry points --- */
int FM1CORE_TT(halted)(void) { return fm1core_halted(); }
void FM1CORE_TT(shutdown)(void) { fm1core_run_exit(); }
void FM1CORE_TT(options)(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write reaches the image at once) */
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}
void FM1CORE_TT(init)(int demo)
{
    fm1panel_t *p = FM1CORE_TT_PANEL;
    (void)demo;
    if (fm1core_tt_booted)
        return;
    fm1core_exit_cleanup = fm1nor_close;
    fm1core_exit_park = fm1coro_park;
    fm1nor_open();
    fm1p_panel_default(p);
    if (p->master <= 0)
        p->master = 700;
    fm1core_tt_co = fm1coro_new(fm1core_tt_main, NULL, 0);
    if (!fm1core_tt_co) {
        printf("%s: no memory for the main loop's stack: halted\n", FM1CORE_ID);
        fm1core_exit(1);
        return;
    }
    fm1core_tt_booted = 1;
    fm1core_tt_in();                      /* (held at power-on) */
    fm1core_tt_pass();                    /* the boot, up to its first wait */
    fm1core_tt_out();
    p->ready = 1;
}
void FM1CORE_TT(tick)(uint32_t ms)
{
    (void)ms;                             /* (one device ms per tick: the clock is TIMER4's) */
    if (!fm1core_tt_running())
        return;
    fm1core_tt_in();
    fm1core_tt_clock_ms();
    fm1core_tt_pass();
}
void FM1CORE_TT(frame)(void)
{
    if (fm1core_tt_booted)
        fm1core_tt_out();
}
void FM1CORE_TT(idle)(void)
{
    if (fm1core_tt_booted)
        fm1core_tt_out();
}
void FM1CORE_TT(audio)(int16_t *out, uint32_t frames)
{
    while (frames) {
        const uint32_t k = frames < HALF_FRAMES ? frames : HALF_FRAMES;
        uint32_t i;
        if (!fm1core_tt_running() || !fm1core_tt_audio_on || fm1nor_stall_take()) {
            memset(out, 0, (size_t)k * 2u * sizeof *out);
        } else {
            const int32_t *o = &abuf[fm1core_tt_half * HALF_WORDS];
            fm1_alnk0_irq();
            for (i = 0; i < 2u * k; i++) {
                const int32_t v = o[i] >> OUT_SHIFT;
                out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
            fm1core_tt_half ^= 1u;
        }
        out += 2u * k;
        frames -= k;
    }
}
int FM1CORE_TT(midi_in)(uint32_t pkt)
{
    if (!fm1core_tt_running())
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (!usb.config || MQ - (mi_w - mi_r) < EP1_ROOM || (sx_ready && (pkt >> 8 & 0xFFu) == 0xF0u))
        return 0;                         /* (the host keeps the packet, as the endpoint would) */
    midi_in_event(pkt);
    return 1;
}
int FM1CORE_TT(midi_out_take)(uint32_t *pkt)   /* usb.c ep1_tx: SysEx first, never split by notes */
{
    if (fm1core_halted())
        return 0;
    if (so_r != so_w) {
        *pkt = sx_out_q[so_r % SXQ];
        so_r++;
        return 1;
    }
    if (sx_busy || mo_r == mo_w)
        return 0;
    *pkt = midi_out_q[mo_r % MQ];
    mo_r++;
    return 1;
}
void FM1CORE_TT(ui_info)(char *buf, uint32_t n)
{
    if (!buf || !n)
        return;
    if (!fm1core_tt_booted)
        snprintf(buf, n, "off");
    else
        FM1CORE_TT_INFO(buf, n);
}
void FM1CORE_TT(dump)(void)
{
    char s[160];
    FM1CORE_TT(ui_info)(s, sizeof s);
    printf("%s %s: ms %u, %s; master %d, buttons %04X, keys %07X; flash %u writes, %u erases; main loop stack %u B, "
           "%u passes\n", FM1CORE_ID, FM1CORE_VERSION, (unsigned)fm1_ms, s, (int)fm1core_tt_master,
           (unsigned)fm1_in.buttons, (unsigned)fm1_in.notes, (unsigned)fm1nor_dirty(), (unsigned)fm1nor_stalls(),
           (unsigned)fm1coro_stack_peak(fm1core_tt_co), (unsigned)fm1coro_resumes(fm1core_tt_co));
}
void FM1CORE_TT(stats)(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;                         /* (no CPU time here) */
}
const int8_t *FM1CORE_TT(keymap)(void) { return &FM1_KEYMAP[0][0]; }
uint8_t *FM1CORE_TT(flash)(void) { return fm1nor_flash(); }
uint32_t FM1CORE_TT(flash_dirty)(void) { return fm1nor_dirty(); }
int FM1CORE_TT(flash_stage)(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int FM1CORE_TT(flash_sync)(void) { return FM1CORE_TT_SYNC(); }

/* the module's unload: the main loop's stack */
__attribute__((destructor)) static void fm1core_tt_fini(void)
{
    if (fm1core_tt_co && !fm1coro_inside()) {
        fm1coro_free(fm1core_tt_co);
        fm1core_tt_co = NULL;
    }
}
#endif
