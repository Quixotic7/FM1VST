/* SPDX-License-Identifier: GPL-3.0-only */
/* The BOURDON core: BOURDON (https://github.com/kevinsint/bourdon, the pinned, unmodified submodule cores/bourdon),
 * Kevin Sint's drone instrument, one unit (app/main.c) straight on felucca-bsp (its submodule bsp). It is not a
 * Dinghy app: only the glue is the Dinghy family's (dinghy_pre.h, dinghy_glue.h), because the shape is the same, an
 * app_main() that never returns, 256-frame int32 blocks and a screen drawn by rectangles. main.c is compiled whole, as
 * the device's (scripts/compile.sh): its boot, its main loop, its audio interrupt and its SysEx service are its own.
 * Only felucca-bsp's hardware files are replaced: core_bourdon.cmake puts empty files with their names (fm1_*.h,
 * libc.c, usb.c) first on the include path, and their calls are here. bsp/chip's ota.c (the M-UPGRADE identity) and
 * fm1_flash_policy.h (the write regions) are the real ones. The stand-ins:
 *
 *   the main loop   usb_retry, which the loop calls once a turn and nothing else calls: the coroutine's yield, one
 *                   turn each device ms. The boot (fm1_cstart: the boot guard, the copy of .data and of the RAM code,
 *                   the guards) is not run: app_main is
 *   the clock       uptime_ms_count (TIMER5's) is the device ms; fm1_ticks is simulated time, which stands still
 *                   inside a call, so the load shown (SEL held) is always 0 %
 *   the input       fm1_in, the edges and the encoders' steps, as felucca-bsp numbers them (the panel's matrix ids)
 *   the audio       fm1_alnk0_irq, asked for one half at a time (fm1_audio_pending: a half is free; which: they
 *                   alternate). The MASTER knob is the engine's own (fm1_adc_read, 0..1023). The engine writes the
 *                   DAC's 24 bits: >> 8 here
 *   the flash       the NOR image with the driver's write regions: fl_jedec is the P25Q80 (0x856014), which main.c
 *                   takes (its saves are on). SAVE writes 0xE5000 / 0xE6000 at once, with the erase's silence
 *   SysEx           each frame waits for the loop's ota_service (the identity FM-1_2090041, app_id.h). The update and
 *                   the update mode are never asked for (usb.ota_req, usb.uboot_req stay 0). BOURDON plays no MIDI
 *   the rest        the watchdog, interrupts, guards, the backlight, the crash record (none) and the serial port (no
 *                   one listens): nothing */
#include "dinghy_pre.h"
#include "fm1_flash_policy.h"             /* bsp/chip: FL_IN, FL_WRITE_OK, FL_ERR_* (no registers) */

/* ---------------------------------------------------- felucca-bsp's calls, as main.c has them --- */
/* fm1_time.h, fm1_sys.h, fm1_irq.h, fm1_guard.h, fm1_timer.h */
#define FM1_GUARD_STACK 1u
#define FM1_GUARD_WRITE 2u
#define FM1_GUARD_BUS 4u
#define FM1_GUARD_PC 8u
#define FM1_CRASH_MAGIC 0x43525348u
typedef struct { uint32_t magic; } fm1_crash_t;
static fm1_crash_t fm1_crash;             /* (no crash recorded) */
static uint32_t fm1_ticks(void) { return fm1t_ticks24(); }
static void fm1_delay_ms(uint32_t ms) { (void)ms; }       /* (only before a restart: never reached) */
static void fm1_time_init(void) {}
static void fm1_wdt_arm(uint32_t v) { (void)v; }
static void fm1_wdt_feed(void) {}
static void fm1_reboot(void) {}
static void fm1_enter_uboot(void) {}
static void fm1_enter_update(const uint8_t *parm) { (void)parm; }
static void fm1_irq_init(void) {}
static void fm1_irq_enable_all(void) {}
static void fm1_irq_off(void) {}          /* (0.41's stage_take: the audio never interrupts the loop here) */
static void fm1_irq_on(void) {}
static void fm1_guard_enable(uint32_t what) { (void)what; }
static void fm1_guard_lock_top(void) {}
static void fm1_timer5_ack(void) {}
static void fm1_timer5_start(void (*isr)(void), uint32_t prio) { (void)isr; (void)prio; }
void isr_timer5(void) {}                  /* (fm1_isr.S's entries: never called) */
void isr_alnk0(void) {}
uint32_t _data_start[1], _data_end[1], _data_load[1], _bss_start[1], _bss_end[1];   /* (app.ld's: fm1_cstart is not run) */
uint32_t _rt_start[1], _rt_end[1], _rt_load[1];

/* fm1_input.h */
#define FM1_NENC 7u
#define FM1_INPUT_HZ 10000u
#define FM1_BTN_OCT_DOWN 0u
#define FM1_BTN_OCT_UP 1u
static struct {
    uint32_t buttons, notes, pressed, released, notes_pressed;
    int16_t enc_steps[FM1_NENC];
} fm1_in;
static uint64_t fm1core_brd_leds;         /* bit id: LED id lit (0..13 buttons, 14..40 keys) */
static void fm1_input_init(void) {}
static void fm1_input_tick(void) {}
static uint32_t fm1_input_edges(uint32_t *released)
{
    const uint32_t p = fm1_in.pressed;
    if (released)
        *released = fm1_in.released;
    fm1_in.pressed = fm1_in.released = 0;
    return p;
}
static uint32_t fm1_input_note_edges(void)
{
    const uint32_t p = fm1_in.notes_pressed;
    fm1_in.notes_pressed = 0;
    return p;
}
static int32_t fm1_enc_take(uint32_t e)
{
    const int32_t s = fm1_in.enc_steps[e];
    fm1_in.enc_steps[e] = 0;
    return s;
}
static void fm1_led_key(uint32_t id, int on)
{
    if (on)
        fm1core_brd_leds |= (uint64_t)1 << id;
    else
        fm1core_brd_leds &= ~((uint64_t)1 << id);
}

/* fm1_adc.h */
#define FM1_ADC_MASTER 0u
extern fm1panel_t fm1core_dg_panel;       /* (dinghy_glue.h's) */
static void fm1_adc_init(void) {}
static int32_t fm1_adc_read(uint32_t ch)
{
    const int32_t m = fm1core_dg_panel.master;
    (void)ch;
    return m < 0 ? 0 : m > 1023 ? 1023 : m;
}

/* fm1_audio.h */
#define FM1_AUDIO_HALF 0x80u
#define FM1_AUDIO_RATE 44100u
#define FM1_AUDIO_RATE_DEN 544u
#define FM1_AUDIO_CHANNELS 2u
static uint32_t fm1core_brd_half;         /* the half that is free */
static uint8_t fm1_audio_pending(void) { return FM1_AUDIO_HALF; }
static void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static void fm1_audio_ack_half(void) {}
static uint32_t fm1_audio_free_half(void) { return fm1core_brd_half; }
static int fm1_audio_init_checked(int32_t *buf, uint32_t words, uint32_t half, uint32_t rate, void (*isr)(void),
                                  uint32_t prio)
{
    (void)buf; (void)words; (void)half; (void)rate; (void)isr; (void)prio;
    return 0;                             /* (started) */
}

/* fm1_lcd.h: native RGB565 in, into the glue's fb */
static uint16_t fb[FM1P_LCD_W * FM1P_LCD_H];
static int fm1core_brd_inside(uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    return x < FM1P_LCD_W && y < FM1P_LCD_H && w <= FM1P_LCD_W - x && h <= FM1P_LCD_H - y;
}
static void fm1_lcd_init(void) {}
static void fm1_lcd_backlight(int on) { (void)on; }
static int fm1_lcd_fill_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t rgb)
{
    uint32_t i, j;
    if (!w || !h)
        return 0;
    if (!fm1core_brd_inside(x, y, w, h))
        return -2;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++)
            fb[j * FM1P_LCD_W + i] = rgb;
    return 0;
}
static int fm1_lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *pixels, uint32_t pixel_count)
{
    uint32_t j;
    if (!w || !h)
        return 0;
    if (!fm1core_brd_inside(x, y, w, h) || !pixels || pixel_count < w * h)
        return -2;
    for (j = 0; j < h; j++)
        memcpy(&fb[(y + j) * FM1P_LCD_W + x], &pixels[j * w], w * sizeof *pixels);
    return 0;
}

/* fm1_flash.h: the NOR image, behind the driver's own write regions (fm1_flash_policy.h) */
static uint32_t fl_jedec(void) { return 0x856014u; }
static int fl_erase4k(uint32_t off, uint32_t *took_us)
{
    if ((off & 0xFFFu) || !FL_WRITE_OK(off, 0x1000u))
        return FL_ERR_RANGE;
    if (took_us)
        *took_us = 45000u;                /* (common/nor.c's erase) */
    return fm1nor_erase(off) ? FL_ERR_WEL : 0;
}
static int fl_write(uint32_t off, const uint8_t *src, uint32_t n)
{
    if (!FL_WRITE_OK(off, n))
        return FL_ERR_RANGE;
    return fm1nor_prog_span(off, src, n) ? FL_ERR_WEL : 0;
}
static int fl_read(uint32_t off, uint8_t *dst, uint32_t n)
{
    return !FL_READ_OK(off, n) || fm1nor_read(off, dst, n) ? FL_ERR_RANGE : 0;
}

/* usb.c: the two requests (never made), a serial port without a listener, and ota.c's frames: one at a time, kept
 * until the loop's ota_service has answered it */
#define CI_N 16u
#define CO_N 16u
static struct { uint8_t uboot_req, ota_req; } usb;
static struct { uint8_t dtr; } cdc;
static uint8_t cdc_in[CI_N], cdc_out[CO_N];
static uint32_t ci_r, ci_w, co_r, co_w;
static uint8_t fm1core_brd_sx[640];
static uint32_t fm1core_brd_sx_n;
static uint8_t fm1core_brd_sx_full;
static void usb_start(void) {}
static void usb_poll(void) {}
static void usb_detach(void) {}
static void usb_retry(uint32_t now) { (void)now; fm1core_dg_poll(); }   /* the main loop's turn: the yield */
static int ota_wire_send(const uint8_t *p, uint32_t n)
{
    fm1core_dg_sysex_out(p, n);
    return 0;
}
static int ota_frame_get(const uint8_t **p, uint32_t *n)
{
    if (!fm1core_brd_sx_full)
        return 0;
    *p = fm1core_brd_sx;
    *n = fm1core_brd_sx_n;
    return 1;
}
static void ota_frame_done(void) { fm1core_brd_sx_full = 0; }

#include "../../cores/bourdon/app/main.c"

#include "exit_end.h"

/* ---- the hooks (dinghy_glue.h) */
#define fm1_ms uptime_ms_count            /* the app's clock: the glue sets it each tick */

/* one half, as the audio interrupt is asked for it */
static void fm1core_brd_render(int32_t *o, uint32_t frames)
{
    const int32_t *h = audio_buffer + fm1core_brd_half * AUDIO_HALF_WORDS;
    uint32_t i;
    _Static_assert(DRONE_BLOCK_FRAMES == 256u, "dinghy_glue.h renders 256 frames");
    fm1_alnk0_irq();
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = h[i] >> 8;
        o[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
    }
    fm1core_brd_half ^= 1u;
}
#define FM1CORE_DG_RENDER(o, frames, q12) ((void)(q12), fm1core_brd_render((o), (frames)))

static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    fm1_in.notes_pressed |= notes & ~fm1_in.notes;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    fm1_in.pressed |= down;
    fm1_in.released |= up;
    for (i = 0; i < FM1_NENC; i++)
        fm1_in.enc_steps[i] = (int16_t)(fm1_in.enc_steps[i] + enc[i]);
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    return id < 64u && (fm1core_brd_leds >> id & 1u) ? FM1P_LED_LIT : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    (void)st; (void)d1; (void)d2;
    return 1;                             /* (BOURDON takes no MIDI notes: dropped) */
}
/* the store is the NOR image itself, and SAVE writes at once */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void) { return 1; }
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u, OP%u, voices on %u%u%u, sounding %u, save %s %d", (unsigned)panel.page,
             (unsigned)selected_voice + 1u, (unsigned)drone_controls.voice[0].on, (unsigned)drone_controls.voice[1].on,
             (unsigned)drone_controls.voice[2].on, (unsigned)voices_sounding, store_error ? "error" : "slot",
             (int)(store_error ? store_error : store_slot));
}

/* SysEx in: into ota.c's frame; the next one waits until the loop has answered this one */
static void fm1core_brd_sysex(const uint8_t *p, uint32_t n)
{
    if (n > sizeof fm1core_brd_sx)
        return;
    memcpy(fm1core_brd_sx, p, n);
    fm1core_brd_sx_n = n;
    fm1core_brd_sx_full = 1;
}
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_brd_sysex((p), (n))
#define FM1CORE_DG_SYSEX_READY() (!fm1core_brd_sx_full)

#include "dinghy_glue.h"
