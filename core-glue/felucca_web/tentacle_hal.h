/* SPDX-License-Identifier: GPL-3.0-only */
/* The hardware layer on the host for Tentacletunes' firmwares (NYMA, ABYSS: core_nyma.c, core_abyss.c). Both are one
 * unit (firmware/src/<name>.c) on a copy of felucca-bsp (firmware/bsp, MPL-2.0: SFRs at fixed addresses, pi32v2 asm)
 * and Felucca's firmware/hal/fm1_uart.h. Each core's CMake (tentacle.cmake) has clang's -ivfsoverlay read THIS file
 * for every one of those fm1_*.h headers, so the submodule compiles unmodified; the guard below makes the second and
 * later ones empty. The bsp's own usb.c, ota.c, libc.c and fm1_led_anim.h are the real ones. After matryoshka_hal.h.
 *
 * The same names and shapes as the real headers, with the state the glue (tentacle_glue.h) drives:
 *   time       TIMER4 (24 MHz) is fm1core_tt_t4, 24000 ticks per device ms (no time passes inside a call);
 *              fm1_delay_ms waits in device time (the coroutine yields)
 *   watchdog   fm1_wdt_feed ends a main-loop pass: the coroutine yields (every loop and wait of the firmware feeds it:
 *              the main loop, the splash, the intro, the fade before a save's erase, the questions at power-on)
 *   input      fm1_in's held masks, the buttons' edges, the encoders' steps, written by the glue from the panel
 *   LEDs       the four planes; the power-on sweep's picture from the real fm1_led_anim.h
 *   audio      ALNK0: a half buffer always pending; fm1_audio_free_half the half audio() is about to play
 *   ADC        MASTER (ch 4) the panel's pot 0..1023, the rest full
 *   flash      fl_*_ram on common/nor.c's 1 MiB image, with the real driver's range rule (FL_RANGE_OK) and returns
 *   LCD        an ST7789 by its commands (CASET / RASET / RAMWR into its RAM, big-endian as sent). A transfer takes
 *              the 12 MHz SPI's time (n x 8 bits: a full frame ~77 ms, gfx.c): fm1_lcd_wait waits for its end, so the
 *              screens are drawn at the device's pace. Before the scan runs (the boot) it does not wait
 *   USB        the SIE answers, nothing more: the glue feeds usb.c's midi_in_event and drains its rings itself
 *   UART1      the TRS jack: no bytes (the ABI's MIDI is USB)
 *   reset      fm1_reboot / fm1_enter_uboot / fm1_enter_update halt the core (exit)
 * IRQs, the guard unit, the watchdog's arming, the mailbox and the second core's stop are no-ops. */
#ifndef FM1CORE_TT_HAL_H
#define FM1CORE_TT_HAL_H
#include <stdint.h>
#include <string.h>
#include "nor.h"
#include "panel.h"                                  /* (mem* below: __builtin_, the names are the firmware's own libc.c here) */

#define FM1_INLINE static inline

/* the glue's (tentacle_glue.h, after the firmware) */
static void fm1core_tt_yield(void);                 /* fm1_wdt_feed: the pass ends (inside the coroutine) */
static void fm1core_tt_wait_until(uint32_t t4);     /* until TIMER4 reaches t4 (a wait inside a pass) */
static void fm1core_tt_halt(int code, const char *why);

/* ------------------------------------------------ fm1_time.h, fm1_sys.h, fm1_cpu1_stop.h --- */
#define FM1_TICKS_PER_US 24u
static uint32_t fm1core_tt_t4;                      /* TIMER4's count */
static inline void fm1_time_init(void) {}
static inline uint32_t fm1_ticks(void) { return fm1core_tt_t4; }
static inline uint32_t fm1_micros(void) { return fm1core_tt_t4 / FM1_TICKS_PER_US; }
static inline void fm1_delay_us(uint32_t us) { (void)us; }
static inline void fm1_delay_ms(uint32_t ms) { fm1core_tt_wait_until(fm1core_tt_t4 + ms * 1000u * FM1_TICKS_PER_US); }
static struct {
    uint8_t p3_rst;                                 /* bit0 power-on */
    uint32_t rst_src;
    uint8_t wdt_con;
} fm1_boot = {1, 0, 0};
static void fm1_reset_reason(void) {}
static void fm1_wdt_arm(uint8_t t) { (void)t; }
static void fm1_wdt_feed(void) { fm1core_tt_yield(); }
static void fm1_reboot(void) { fm1core_tt_halt(0, "reboot"); }
static void fm1_enter_uboot(void) { fm1core_tt_halt(3, "UBOOT (the chip's update mode)"); }
static void fm1_enter_update(const uint8_t *parm) { (void)parm; fm1core_tt_halt(3, "the update loader"); }
static void fm1_mailbox_clear(void) {}
static void fm1_cpu1_stop(void) {}

/* ------------------------------------------------ fm1_irq.h, fm1_guard.h, fm1_timer.h --- */
typedef struct {
    uint32_t magic, count, vec, pc, rets, emu, dbg, sp, psr, icfg, uptime_ms;
} fm1_crash_t;
static void fm1_fault(const fm1_crash_t *c);
static void fm1_irq_init(void) {}
static void fm1_irq_enable_all(void) {}
static inline uint32_t irq_save(void) { return 0; }
static inline void irq_restore(uint32_t f) { (void)f; }
#define FM1_GUARD_STACK 1u
#define FM1_GUARD_WRITE 2u
#define FM1_GUARD_BUS 4u
#define FM1_GUARD_PC 8u
static void fm1_guard_enable(uint32_t which) { (void)which; }
static void fm1_guard_lock_top(void) {}
static uint8_t fm1core_tt_t5_on;                    /* the 10 kHz scan runs: the clock and the input are live */
static inline void fm1_timer5_start(void (*isr)(void), uint32_t prio) { (void)isr; (void)prio; fm1core_tt_t5_on = 1; }
static inline void fm1_timer5_ack(void) {}

/* ---------------------------------------------------------------- fm1_audio.h, fm1_adc.h --- */
#define FM1_AUDIO_HALF 0x80u
static uint8_t fm1core_tt_audio_on;
static uint32_t fm1core_tt_half;                    /* the half the next render fills */
static inline void fm1_audio_init(int32_t *buf, uint32_t half_words, void (*isr)(void), uint32_t prio)
{
    (void)buf; (void)half_words; (void)isr; (void)prio;
    fm1core_tt_audio_on = 1;
}
static inline uint8_t fm1_audio_pending(void) { return FM1_AUDIO_HALF; }
static inline void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static inline uint32_t fm1_audio_free_half(void) { return fm1core_tt_half; }
static inline void fm1_audio_ack_half(void) {}
static inline void fm1_audio_stop(void) { fm1core_tt_audio_on = 0; }
enum { FM1_ADC_BATT = 3, FM1_ADC_MASTER = 4 };
static int32_t fm1core_tt_master = 700;             /* the pot, 0..1023 (the panel's) */
static void fm1_adc_init(void) {}
static int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? fm1core_tt_master : 1023; }

/* --------------------------------------------------------------- fm1_flash.h --- */
#define FL_FAR(fn) (fn)
#define FL_DATA_LO      0x00097000u
#define FL_DATA_HI      0x000E0000u
#define FL_GLOB_LO      0x000FC000u
#define FL_GLOB_HI      0x000FF000u
#define FL_OTA_LO       0x000E0000u
#define FL_OTA_HI       0x000E5000u
#define FL_AUTO_LO      0x000E5000u
#define FL_AUTO_HI      0x000E7000u
#define FL_XDATA0_LO    0x00093000u
#define FL_XDATA0_HI    0x00097000u
#define FL_XDATA1_LO    0x000E7000u
#define FL_XDATA1_HI    0x000FC000u
#define FL_IN(off, n, lo, hi) ((uint32_t)(off) >= (lo) && (uint32_t)(off) <= (hi) && \
                               (uint32_t)(n) <= (hi) - (uint32_t)(off))
#define FL_RANGE_OK(off, n) (FL_IN(off, n, FL_XDATA0_LO, FL_DATA_HI) || FL_IN(off, n, FL_OTA_LO, FL_GLOB_HI))
static uint32_t fl_jedec_ram(void) { return 0x856014u; }   /* a 1 MiB part FM-1s have */
static int fl_erase4k_ram(uint32_t off, uint32_t *took_us)
{
    if (!FL_RANGE_OK(off, 0x1000u) || (off & 0xFFFu))
        return -1;
    if (took_us)
        *took_us = 45000u;
    return fm1nor_erase(off) ? -2 : 0;
}
static int fl_read_ram(uint32_t off, uint8_t *dst, uint32_t n) { return fm1nor_read(off, dst, n) ? -2 : 0; }
static int fl_erase4k(uint32_t off, uint32_t *took_us) { return fl_erase4k_ram(off, took_us); }
static int fl_write(uint32_t off, const void *src, uint32_t n)
{
    return !FL_RANGE_OK(off, n) ? -1 : fm1nor_prog_span(off, src, n) ? -2 : 0;
}

/* -------------------------------------------------------------- fm1_lcd_hw.h --- */
static uint16_t fm1core_tt_lcd[240u * 240u];        /* the panel's RAM as sent (big-endian bytes) */
static uint32_t fm1core_tt_lcd_writes;
static uint32_t fm1core_tt_lcd_done;                /* TIMER4 when the last transfer ends */
static uint8_t fm1core_tt_lcd_cmd, fm1core_tt_lcd_on, fm1core_tt_bl;
static uint32_t fm1core_tt_xs, fm1core_tt_xe = 239u, fm1core_tt_ys, fm1core_tt_ye = 239u, fm1core_tt_x, fm1core_tt_y;
static inline void fm1_lcd_hw_init(void) {}
static inline void fm1_lcd_backlight(uint32_t on) { fm1core_tt_bl = (uint8_t)(on != 0); fm1core_tt_lcd_writes++; }
static inline void fm1_lcd_baud(uint32_t b) { (void)b; }
static inline void fm1_lcd_deselect(void) {}
static void fm1_lcd_wait(void)
{
    if (fm1core_tt_t5_on)                           /* (the time runs: not under the boot's first pictures) */
        fm1core_tt_wait_until(fm1core_tt_lcd_done);
}
static inline void fm1_lcd_send_cmd(uint8_t c)
{
    fm1core_tt_lcd_cmd = c;
    if (c == 0x2Cu) {
        fm1core_tt_x = fm1core_tt_xs;
        fm1core_tt_y = fm1core_tt_ys;
    } else if (c == 0x28u || c == 0x29u) {
        fm1core_tt_lcd_on = c == 0x29u;
        fm1core_tt_lcd_writes++;
    }
}
static void fm1_lcd_send_data(const void *p, uint32_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t i;
    if ((int32_t)(fm1core_tt_lcd_done - fm1core_tt_t4) < 0)
        fm1core_tt_lcd_done = fm1core_tt_t4;
    fm1core_tt_lcd_done += n * 16u;                 /* (8 bits at 12 MHz: 16 ticks of 24 MHz a byte) */
    if (fm1core_tt_lcd_cmd == 0x2Au && n >= 4u) {
        fm1core_tt_xs = (uint32_t)b[0] << 8 | b[1];
        fm1core_tt_xe = (uint32_t)b[2] << 8 | b[3];
    } else if (fm1core_tt_lcd_cmd == 0x2Bu && n >= 4u) {
        fm1core_tt_ys = (uint32_t)b[0] << 8 | b[1];
        fm1core_tt_ye = (uint32_t)b[2] << 8 | b[3];
    } else if (fm1core_tt_lcd_cmd == 0x2Cu) {       /* whole pixels (gfx.c sends rows) */
        for (i = 0; i + 1u < n; i += 2u) {
            if (fm1core_tt_y > fm1core_tt_ye || fm1core_tt_y >= 240u)
                break;
            if (fm1core_tt_x < 240u)
                __builtin_memcpy(&fm1core_tt_lcd[fm1core_tt_y * 240u + fm1core_tt_x], b + i, 2u);
            if (++fm1core_tt_x > fm1core_tt_xe) {
                fm1core_tt_x = fm1core_tt_xs;
                fm1core_tt_y++;
            }
        }
        fm1core_tt_lcd_writes++;
    }
}

/* -------------------------------------------------------------- fm1_input.h --- */
#include "fm1_led_anim.h"                           /* (the real one: the sweep's picture, no hardware) */
#define FM1_NCOL 11u
#define FM1_NKEY 41u                                /* ids: 0..13 buttons, 14..40 note keys */
#define FM1_NENC 7u
static const int8_t FM1_KEYMAP[6][FM1_NCOL] = FM1P_KEYMAP_INIT;   /* (the same table) */
static volatile struct {
    uint32_t notes;                                 /* bit n = note key n (0 = F3 .. 26 = G5) */
    uint32_t buttons;                               /* bit i = button i (0..13) */
    uint32_t pressed, released;                     /* button edges since the last fm1_input_edges() */
    int16_t enc_steps[FM1_NENC];                    /* + = clockwise */
} fm1_in;
static uint8_t fm1_led[FM1_NCOL], fm1_led_dim[FM1_NCOL], fm1_led_breath[FM1_NCOL], fm1_led_mid[FM1_NCOL];
static uint32_t fm1core_tt_an_t0;                   /* the sweep: TIMER4 when it started */
static uint8_t fm1core_tt_an_run, fm1core_tt_an_glow;
static void fm1_input_init(void) {}
static void fm1_input_tick(void) {}                 /* (the scan: the glue's fm1core_tt_in) */
static int32_t fm1_enc_take(uint32_t e)
{
    int32_t s = fm1_in.enc_steps[e];
    fm1_in.enc_steps[e] = 0;
    return s;
}
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t p = fm1_in.pressed;
    if (released)
        *released = fm1_in.released;
    fm1_in.pressed = fm1_in.released = 0;
    return p;
}
static void fm1_led_key(uint32_t id, int on)
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                if (on)
                    fm1_led[p] |= (uint8_t)(1u << r);
                else
                    fm1_led[p] &= (uint8_t)~(1u << r);
            }
}
static void fm1_led_anim_start(uint32_t glow)
{
    __builtin_memset(fm1_led, 0, sizeof fm1_led);
    __builtin_memset(fm1_led_dim, 0, sizeof fm1_led_dim);
    __builtin_memset(fm1_led_breath, 0, sizeof fm1_led_breath);
    __builtin_memset(fm1_led_mid, 0, sizeof fm1_led_mid);
    fm1core_tt_an_t0 = fm1core_tt_t4;
    fm1core_tt_an_glow = glow != 0u;
    fm1core_tt_an_run = 1;
}
static void fm1_led_anim_stop(void) { fm1core_tt_an_run = 0; }

/* ---------------------------------------------------------------- fm1_uart.h, fm1_usb.h --- */
static inline void fm1_uart1_midi_init(volatile uint8_t *ring, uint32_t len) { (void)ring; (void)len; }
static inline uint32_t fm1_uart1_rx_take(void) { return 0; }   /* (no bytes on the TRS jack) */
static inline void fm1_usb_reset(void) {}
static inline void fm1_usb_attach(void *ep0) { (void)ep0; }
static inline void fm1_usb_off(void) {}
static inline uint32_t fm1_usb_sie_on(void) { return 4u; }
static inline void fm1_usb_sie_wr_start(uint32_t r, uint32_t v) { (void)r; (void)v; }
static inline void fm1_usb_sie_rd_start(uint32_t r) { (void)r; }
static inline uint32_t fm1_usb_sie_done(void) { return 0x8000u; }
static inline uint32_t fm1_usb_sie_data(void) { return 0; }
static inline void fm1_usb_ep0_buf(void *p) { (void)p; }
static inline void fm1_usb_ep_txbuf(uint32_t ep, void *p) { (void)ep; (void)p; }
static inline void fm1_usb_ep_rxbuf(uint32_t ep, void *p) { (void)ep; (void)p; }
static inline void fm1_usb_ep0_send(void *p, uint32_t n) { (void)p; (void)n; }
static inline void fm1_usb_ep_send(uint32_t ep, void *p, uint32_t n) { (void)ep; (void)p; (void)n; }
static inline void fm1_usb_rx_sync(void) {}
static inline void fm1_usb_ep_enable(uint32_t eps) { (void)eps; }
static inline uint32_t fm1_usb_sof_take(void) { return 1u; }

#endif
