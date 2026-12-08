/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-1 ZX's hardware layer on the host (core_fm1zx.c). FM-1 ZX keeps felucca-bsp (2a5af3d, MPL-2.0) vendored in
 * platform/fm1/bsp: header-only drivers (chip/fm1_*.h, boards/fm1/fm1_*.h: SFRs at fixed addresses, pi32v2 asm) that
 * platform/fm1/{main,lcd,audio,input,usbota}.c and bsp/chip/{usb,ota}.c include by name. core.cmake has clang's
 * -ivfsoverlay read THIS file for every one of them, so the submodule compiles unmodified; the guard below makes the
 * second and later ones empty (no #pragma once: the overlay gives one file several names). The flash's range rules and
 * its chunking are felucca-bsp's own (chip/fm1_flash_policy.h and fm1_flash_api.h, included as they are); only the
 * RAM driver under them is the NOR image. Modelled on core-glue/felucca_web/modular1_hal.h (Felucca's older HAL).
 *
 * The same names and shapes as the real headers, with the state the glue drives:
 *   time       TIMER4 (24 MHz) is fm1core_zx_t4, advanced by the glue (2400 ticks per TIMER5 interrupt, ten per ms);
 *              fm1_delay_ms waits in device time (the main loop's coroutine yields), fm1_delay_us returns
 *   watchdog   fm1_wdt_feed is the end of a main-loop pass (main.c feeds it once a pass, lcd.c's boot waits each ms):
 *              the coroutine yields
 *   input      fm1_in as fm1_input.h keeps it (debounced held masks, edges, encoder steps), written by the glue from
 *              the panel; the scan (fm1_input_tick) is the glue's. FM-1 ZX lights no LED
 *   audio      ALNK0: a half buffer always pending; fm1_audio_free_half the half the glue's audio() is about to play
 *   ADC        MASTER (ch 4) the panel's pot 0..1023, the battery (ch 3) full
 *   flash      the RAM driver (fl_*_ram) on common/nor.c's 1 MiB image: JEDEC 0x856014 (the Puya part: FM-1 ZX
 *              saves only on a part the update may write), no unique ID (the USB serial reads "0")
 *   LCD        an ST7789 by its commands: COLMOD 3A (03 RGB444, 12 bits a pixel, the release's mode; 55 RGB565),
 *              CASET / RASET / RAMWR into a 240 x 240 panel RAM, kept as RGB565 big-endian (the ST7789 widens
 *              4 bits to 5 / 6 by repeating the top bits); dark until DISPON 29. Every SPI transfer is done at once
 *   USB        the SIE answers every access at once and reads 0. The glue hands MIDI packets to usb.c's own
 *              midi_in_event (what ep1_rx does with an EP1 OUT packet) and takes what ep1_tx sends through
 *              fm1_usb_ep_send(1, ..) (fm1core_zx_ep1_out, the glue's ring)
 *   reset      fm1_reboot / fm1_enter_uboot / fm1_enter_update halt the core (exit); none is reached in normal use
 * IRQs, the second core, the watchdog's arming, GPIO and the mailbox are no-ops. */
#ifndef FM1CORE_ZX_HAL_H
#define FM1CORE_ZX_HAL_H
#include <stdint.h>
#include <string.h>
#include "nor.h"

#ifndef FM1_INLINE
#define FM1_INLINE static inline
#endif

/* the glue's (core_fm1zx.c, after the firmware) */
static void fm1core_zx_yield(void);                 /* fm1_wdt_feed: the pass ends (inside the coroutine) */
static void fm1core_zx_sleep_ms(uint32_t ms);       /* fm1_delay_ms */
static void fm1core_zx_halt(int code, const char *why);
static void fm1core_zx_ep1_out(const void *p, uint32_t n);   /* EP1 IN: the packets usb.c's ep1_tx sends */

/* ---------------------------------------------------------------- fm1_time.h --- */
#define FM1_TICKS_PER_US 24u
static uint32_t fm1core_zx_t4;                      /* TIMER4's count */
static inline void fm1_time_init(void) {}
static inline uint32_t fm1_ticks(void) { return fm1core_zx_t4; }
static inline uint32_t fm1_micros(void) { return fm1core_zx_t4 / FM1_TICKS_PER_US; }
static inline void fm1_delay_us(uint32_t us) { (void)us; }
static inline void fm1_delay_ms(uint32_t ms) { fm1core_zx_sleep_ms(ms); }

/* ----------------------------------------------------------------- fm1_sys.h --- */
#define FM1_UPDATA_PARM_LEN 112u
static void fm1_wdt_arm(uint8_t t) { (void)t; }
static void fm1_wdt_feed(void) { fm1core_zx_yield(); }
static void fm1_wdt_stop(void) {}
static void fm1_reboot(void) { fm1core_zx_halt(0, "reboot"); }
static void fm1_enter_uboot(void) { fm1core_zx_halt(3, "UBOOT (the chip's USB boot)"); }
static void fm1_core_reset(void) { fm1core_zx_halt(0, "core reset"); }
static void fm1_enter_update(const uint8_t *parm) { (void)parm; fm1core_zx_halt(3, "the update loader"); }
static void fm1_updata_parm_clear(void) {}
static void fm1_mailbox_clear(void) {}

/* ---------------------------------------------------------- fm1_cpu1_stop.h --- */
static inline void fm1_cpu1_stop(void) {}

/* ----------------------------------------------------------------- fm1_irq.h --- */
#define FM1_IRQ_TARGET 1
enum { FM1_IRQ_EXCEPTION = 1, FM1_IRQ_ALNK0 = 11, FM1_IRQ_SPI1 = 16, FM1_IRQ_UART1 = 20 };
static inline void fm1_irq_off(void) {}
static inline void fm1_irq_on(void) {}
#define FM1_CRASH_MAGIC 0x43525348u          /* "CRSH" */
typedef struct {
    uint32_t magic, count, vec, pc, rets, emu, dbg, sp, psr, icfg, uptime_ms;
    uint32_t etm[4];
    uint32_t early;
} fm1_crash_t;
static void fm1_fault(const fm1_crash_t *c);  /* (main.c's: never called here, no crash is recorded) */
static void fm1_irq_init(void) {}
static void fm1_irq_attach(uint32_t n, void (*h)(void), uint32_t prio) { (void)n; (void)h; (void)prio; }
static void fm1_irq_mask(uint32_t n) { (void)n; }
static void fm1_irq_enable_all(void) {}

/* ---------------------------------------------------------------- fm1_gpio.h --- */
static volatile uint32_t fm1core_zx_gpio[8][8];     /* (main.c's UBOOT gesture writes PA2: not run, a core boots once) */
#define FM1_PR(p, r) (fm1core_zx_gpio[(p) & 7][((r) >> 2) & 7])
enum { FM1_PA = 0, FM1_PB = 1, FM1_PC = 2, FM1_PH = 7 };
enum { FM1_OUT = 0x00, FM1_IN = 0x04, FM1_DIR = 0x08, FM1_DIE = 0x0C, FM1_PU = 0x10, FM1_PD = 0x14 };

/* --------------------------------------------------------------- fm1_timer.h --- */
static uint8_t fm1core_zx_t5_on;
static inline void fm1_timer5_start(void (*isr)(void), uint32_t prio) { (void)isr; (void)prio; fm1core_zx_t5_on = 1; }
static inline void fm1_timer5_ack(void) {}

/* --------------------------------------------------------------- fm1_audio.h --- */
#define FM1_AUDIO_HALF 0x80u
enum { FM1_AUDIO_OK = 0 };
static int32_t *fm1core_zx_abuf;
static uint32_t fm1core_zx_half_words;
static uint8_t fm1core_zx_audio_on;
static uint32_t fm1core_zx_half;                    /* the half the next render fills */
static inline int fm1_audio_init(int32_t *buf, uint32_t half_words, void (*isr)(void), uint32_t prio)
{
    (void)isr;
    (void)prio;
    fm1core_zx_abuf = buf;
    fm1core_zx_half_words = half_words;
    fm1core_zx_audio_on = 1;
    return FM1_AUDIO_OK;
}
static inline uint8_t fm1_audio_pending(void) { return FM1_AUDIO_HALF; }
static inline void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static inline uint32_t fm1_audio_free_half(void) { return fm1core_zx_half; }
static inline void fm1_audio_ack_half(void) {}
static inline void fm1_audio_stop(void) { fm1core_zx_audio_on = 0; }

/* ----------------------------------------------------------------- fm1_adc.h --- */
enum { FM1_ADC_ROW_PA7 = 0, FM1_ADC_ROW_PA8 = 1, FM1_ADC_BATT = 3, FM1_ADC_MASTER = 4 };
static int32_t fm1core_zx_master = 512;             /* the pot, 0..1023 (the panel's) */
static void fm1_adc_init(void) {}
static int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? fm1core_zx_master : 1023; }

/* -------------------------------------------------------------- fm1_lcd_hw.h --- */
static uint16_t fm1core_zx_lcd[240u * 240u];        /* the panel's RAM as RGB565, big-endian as an ST7789 sends it */
static uint32_t fm1core_zx_lcd_writes;
static uint8_t fm1core_zx_lcd_cmd, fm1core_zx_lcd_arg[4], fm1core_zx_lcd_argn, fm1core_zx_lcd_on, fm1core_zx_bl = 1;
static uint8_t fm1core_zx_colmod = 0x55u;           /* the reset value (RGB565 here; 0x66 on the part, unused) */
static uint8_t fm1core_zx_lcd_px_n, fm1core_zx_lcd_px_b[3];  /* the bytes of a pixel (or of two in RGB444) so far */
static uint32_t fm1core_zx_xs, fm1core_zx_xe = 239u, fm1core_zx_ys, fm1core_zx_ye = 239u, fm1core_zx_x, fm1core_zx_y;
static uint32_t fm1_lcd_timeouts;
static volatile uint32_t fm1core_zx_spi_con = 0x8000u;   /* SPI1_CON: bit 15 the transfer done, always */
#define FM1_LCD_SPI_CON fm1core_zx_spi_con
static inline void fm1_lcd_hw_init(void) {}
static inline void fm1_lcd_backlight(uint32_t on) { fm1core_zx_bl = (uint8_t)(on != 0); fm1core_zx_lcd_writes++; }
static inline void fm1_lcd_baud(uint32_t b) { (void)b; }
static int fm1_lcd_wait(void) { return 0; }
static inline void fm1_lcd_spi_off(void) {}
static inline void fm1_lcd_deselect(void) {}
static inline void fm1_lcd_send_cmd(uint8_t c)
{
    fm1core_zx_lcd_cmd = c;
    fm1core_zx_lcd_argn = 0;
    fm1core_zx_lcd_px_n = 0;
    if (c == 0x2Cu) {
        fm1core_zx_x = fm1core_zx_xs;
        fm1core_zx_y = fm1core_zx_ys;
    } else if (c == 0x01u) {                      /* SWRESET: the defaults, display off */
        fm1core_zx_colmod = 0x55u;
        fm1core_zx_lcd_on = 0;
        fm1core_zx_lcd_writes++;
    } else if (c == 0x28u || c == 0x10u) {
        fm1core_zx_lcd_on = 0;
        fm1core_zx_lcd_writes++;
    } else if (c == 0x29u) {
        fm1core_zx_lcd_on = 1;
        fm1core_zx_lcd_writes++;
    }
}
static void fm1core_zx_lcd_px(uint16_t rgb565)
{
    if (fm1core_zx_y > fm1core_zx_ye || fm1core_zx_y >= 240u)
        return;                                      /* (past the window: dropped, as the panel does) */
    if (fm1core_zx_x < 240u)
        fm1core_zx_lcd[fm1core_zx_y * 240u + fm1core_zx_x] = (uint16_t)(rgb565 >> 8 | (uint16_t)(rgb565 << 8));
    if (++fm1core_zx_x > fm1core_zx_xe) {
        fm1core_zx_x = fm1core_zx_xs;
        fm1core_zx_y++;
    }
}
static uint16_t fm1core_zx_444(uint32_t r, uint32_t g, uint32_t b)   /* 4 bits each -> RGB565 */
{
    return (uint16_t)((r << 1 | r >> 3) << 11 | (g << 2 | g >> 2) << 5 | (b << 1 | b >> 3));
}
static inline void fm1_lcd_send_data(const void *p, uint32_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    uint32_t i;
    switch (fm1core_zx_lcd_cmd) {
    case 0x3Au:
        if (n)
            fm1core_zx_colmod = b[0];
        break;
    case 0x2Au:
    case 0x2Bu:
        for (i = 0; i < n && fm1core_zx_lcd_argn < 4u; i++)
            fm1core_zx_lcd_arg[fm1core_zx_lcd_argn++] = b[i];
        if (fm1core_zx_lcd_argn == 4u) {
            const uint32_t s = (uint32_t)fm1core_zx_lcd_arg[0] << 8 | fm1core_zx_lcd_arg[1];
            const uint32_t e = (uint32_t)fm1core_zx_lcd_arg[2] << 8 | fm1core_zx_lcd_arg[3];
            if (fm1core_zx_lcd_cmd == 0x2Au) {
                fm1core_zx_xs = s;
                fm1core_zx_xe = e;
            } else {
                fm1core_zx_ys = s;
                fm1core_zx_ye = e;
            }
        }
        break;
    case 0x2Cu:
    case 0x3Cu:
        for (i = 0; i < n; i++) {
            fm1core_zx_lcd_px_b[fm1core_zx_lcd_px_n++] = b[i];
            if ((fm1core_zx_colmod & 7u) == 3u) {    /* RGB444: R1G1 B1R2 G2B2 */
                if (fm1core_zx_lcd_px_n == 3u) {
                    const uint8_t *q = fm1core_zx_lcd_px_b;
                    fm1core_zx_lcd_px(fm1core_zx_444(q[0] >> 4, q[0] & 15u, q[1] >> 4));
                    fm1core_zx_lcd_px(fm1core_zx_444(q[1] & 15u, q[2] >> 4, q[2] & 15u));
                    fm1core_zx_lcd_px_n = 0;
                }
            } else if (fm1core_zx_lcd_px_n == 2u) {  /* RGB565, high byte first */
                fm1core_zx_lcd_px((uint16_t)(fm1core_zx_lcd_px_b[0] << 8 | fm1core_zx_lcd_px_b[1]));
                fm1core_zx_lcd_px_n = 0;
            }
        }
        fm1core_zx_lcd_writes++;
        break;
    default:
        break;
    }
}

/* -------------------------------------------------------------- fm1_input.h --- */
#define FM1_NCOL 11u
#define FM1_NKEY 41u              /* ids: 0..13 buttons, 14..40 note keys */
#define FM1_NENC 7u
#define FM1_SETTLE_US 10u
static const int8_t FM1_KEYMAP[6][FM1_NCOL] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
enum { FM1_BTN_OCT_DOWN = 0, FM1_BTN_OCT_UP = 1 };
static volatile struct {
    uint32_t notes;              /* debounced: bit n = note key n (0 = F3 .. 26 = G5) */
    uint32_t buttons;            /* debounced: bit i = button i (0..13) */
    uint32_t pressed, released;  /* button edges since the last fm1_input_edges() */
    uint32_t notes_pressed;      /* note-key press edges since the last fm1_input_note_edges() */
    int16_t enc_steps[FM1_NENC]; /* + = clockwise */
} fm1_in;
static uint8_t fm1_led[FM1_NCOL];
static uint8_t fm1_led_dim[FM1_NCOL];
static void fm1__sr_word(uint32_t w) { (void)w; }   /* (the 595 chain: main.c's UBOOT gesture only, not run) */
static uint32_t fm1__rows(void) { return 0; }
static void fm1_input_init(void) {}
static void fm1_input_tick(void) {}                 /* (the scan: the glue's fm1core_zx_in) */
static inline uint32_t fm1__lock(void) { return 0; }
static inline void fm1__unlock(uint32_t v) { (void)v; }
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
static uint32_t fm1_input_note_edges(void)
{
    uint32_t p = fm1_in.notes_pressed;
    fm1_in.notes_pressed = 0;
    return p;
}

/* --------------------------------------------------------------- fm1_flash.h --- */
/* felucca-bsp's policy (the write regions usbota.c gives, FL_IN, the error codes) and its API (fl_write's checks and
 * page chunks, fl_read's), as they are; the RAM driver under them on the NOR image */
#include "fm1_flash_policy.h"
#undef FL_RAM_OK
#define FL_RAM_OK(p, n) ((void)(p), (void)(n), 1)   /* (every buffer is RAM here) */
#define RAMINL static inline
#define FL_FAR(fn) (fn)
#define FM1CORE_ZX_JEDEC 0x856014u                  /* the Puya part: one FM-1 ZX writes its save to */
static inline uint32_t irq_save(void) { return 0; }
static inline void irq_restore(uint32_t f) { (void)f; }
static uint32_t fl_jedec_ram(void) { return FM1CORE_ZX_JEDEC; }
static uint32_t fl_status_ram(void) { return 0; }
static int fl_uid_ram(uint8_t *dst) { (void)dst; return FL_ERR_MODE; }   /* (no unique ID: usb.c's serial "0") */
static int fl_erase4k_ram(uint32_t off, uint32_t *took_us)
{
    if (!FL_WRITE_OK(off, 0x1000u) || (off & 0xFFFu))
        return FL_ERR_RANGE;
    if (took_us)
        *took_us = 45000u;
    return fm1nor_erase(off) ? FL_ERR_RANGE : 0;
}
static int fl_prog_ram(uint32_t off, const uint8_t *src, uint32_t n, uint32_t *took_us)
{
    if (!FL_WRITE_OK(off, n) || n == 0 || n > 256u || ((off & 0xFFu) + n) > 256u)
        return FL_ERR_RANGE;                         /* one page, no wrap */
    if (took_us)
        *took_us = 700u;
    return fm1nor_prog(off, src, n) ? FL_ERR_RANGE : 0;
}
static int fl_read_ram(uint32_t off, uint8_t *dst, uint32_t n)
{
    if (!FL_READ_OK(off, n))
        return FL_ERR_RANGE;
    return fm1nor_read(off, dst, n) ? FL_ERR_RANGE : 0;
}
/* the read window (fm1_xip.h): the NOR image */
#define FM1_XIP(off) (fm1nor_image + (uint32_t)(off))
#define FL_XIP(off) FM1_XIP(off)
#include "fm1_flash_api.h"

/* ----------------------------------------------------------------- fm1_usb.h --- */
static inline void fm1_usb_reset(void) {}
static inline void fm1_usb_attach(void *ep0) { (void)ep0; }
static inline void fm1_usb_off(void) {}
static inline void fm1_usb_host_attach(void *ep0) { (void)ep0; }
static inline uint32_t fm1_usb_line(void) { return 0; }
static inline uint32_t fm1_usb_sie_on(void) { return 4u; }
static inline void fm1_usb_sie_wr_start(uint32_t r, uint32_t v) { (void)r; (void)v; }
static inline void fm1_usb_sie_rd_start(uint32_t r) { (void)r; }
static inline uint32_t fm1_usb_sie_done(void) { return 0x8000u; }
static inline uint32_t fm1_usb_sie_data(void) { return 0; }
static inline void fm1_usb_ep0_buf(void *p) { (void)p; }
static inline void fm1_usb_ep_txbuf(uint32_t ep, void *p) { (void)ep; (void)p; }
static inline void fm1_usb_ep_rxbuf(uint32_t ep, void *p) { (void)ep; (void)p; }
static inline void fm1_usb_ep0_send(void *p, uint32_t n) { (void)p; (void)n; }
static inline void fm1_usb_ep_send(uint32_t ep, void *p, uint32_t n)
{
    if (ep == 1u)
        fm1core_zx_ep1_out(p, n);
}
static inline void fm1_usb_ep4_txbuf(void *p) { (void)p; }
static inline void fm1_usb_ep4_rxbuf(void *p) { (void)p; }
static inline void fm1_usb_ep4_send(void *p, uint32_t n) { (void)p; (void)n; }
static inline void fm1_usb_rx_sync(void) {}
static inline void fm1_usb_ep_enable(uint32_t eps) { (void)eps; }
static inline uint32_t fm1_usb_sof_take(void) { return 1u; }

#endif
