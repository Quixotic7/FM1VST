/* SPDX-License-Identifier: GPL-3.0-only */
/* fm1-dock's fake FM-1 for the fm1dock core (core_fm1dock.c). fm1-dock's host (firmware/src/dock.c) is built on
 * Dinghy's platform.c, whose host branch (DINGHY_HOST) includes "../../tests/host.c" by a relative path. fm1-dock's
 * own tests/host.c is Dinghy's small one (dinghy.c only: dock.c needs the flash, the image, the second core, the
 * boot guard, ...), so core_fm1dock.cmake maps that path to this file with clang's -ivfsoverlay; the firmware tree
 * stays unmodified.
 *
 * What platform.c's device branch (and the HAL under it) gives dock.c, on the Dinghy family glue (dinghy_pre.h /
 * dinghy_glue.h):
 *   the clock        fm1_ms (the glue's tick sets it), fm1_ticks the 24 MHz counter (common/ticks.h: simulated time,
 *                    so the top line's render load reads 0 %)
 *   the waits        fm1_wdt_feed and fm1_delay_ms yield the coroutine: dock.c waits on the clock and on the audio
 *                    ISR's block count (stop_module), which move only between passes here
 *   the panel        fm1_in, fm1_input_edges, fm1_input_note_edges, fm1_enc_take (core_fm1dock.c fm1core_dg_hal_in
 *                    fills them once a pass); the LEDs as Dinghy keeps them: fm1_led / fm1_led_dim, a byte per keymap
 *                    column, a bit per row (hal/fm1_input.h). The analog key sensing is off (fm1_an.con 0): every key
 *                    is a plain key at the host's velocity, as on an FM-1 whose sensing is not running
 *   the LCD          lcd_fill / lcd_blit (RGB565, byte-swapped as the ST7789 takes them) into the native frame buffer fb
 *                    the glue shows; gfx.c, the firmware's own, draws through them
 *   the flash        st_read / fl_write / fl_erase4k over common/nor.c's image with platform.c's FL_RANGE_OK (dock.c's
 *                    APP_FL_* areas, the settings sector, the update's staging); FM1_XIP(off) is the image itself
 *                    (core_fm1dock.c: the slot table and the built-in modules are written there at each power-on)
 *   the second core  not started (CPU1_NOSTART): cpu1_run takes no job, so a module does its work itself, as the
 *                    module ABI says it must when core 1 is missing
 *   USB              configured (the plugin's host has it as a MIDI device); usb_detach does nothing
 *   the updater      ota.c, the firmware's own: the M-UPGRADE identity answers; its flash steps are refused
 *   the rescue       recovery_main (OCT- held at power-on), fm1_reboot: core_fm1dock.c's park screen
 * Dinghy's platform shape by zvenson, Felucca's by Leo Kuroshita (Hügelton Instruments); GPL-3.0-only. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef APP_NAME
#define APP_NAME "FM1-DOCK"
#endif
#ifndef FELUCCA_ID
#define FELUCCA_ID "FM-1_921"                      /* tools/build.py PRODUCT: fm1-dock's identity, every release */
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FS 44100u                                  /* platform.c: the sample rate */
#define HALF_FRAMES 256u                           /* the I2S half: app_audio's block */
#define HALF_WORDS (HALF_FRAMES * 2u)
#define FM1_TICKS_PER_US 24u
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")

/* ---- the C library: libc.c's string helpers and rng (its memset / memcpy / memcmp are the C library's here) */
#define memset fm1core_dock_libc_memset
#define memcpy fm1core_dock_libc_memcpy
#define memcmp fm1core_dock_libc_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp

/* ---- time, interrupts, the watchdog */
/* fm1_ms: the device ms (the glue's tick sets it). On the device TIMER5 moves it under a loop that waits on it; here
 * it moves between passes only. dock.c's own waits yield (fm1_wdt_feed), but a module's code knows nothing of that:
 * OberVave's init() stands its splash for 2.4 s on the host's ms() alone. So a read that finds the clock where it was
 * for the 4096th time in one device ms, inside the main loop, is a wait on it: the next pass first */
static volatile uint32_t fm1core_dock_ms;
static volatile uint32_t *fm1core_dock_ms_p(void)
{
    static uint32_t seen, reads;
    if (fm1core_dock_ms != seen) {
        seen = fm1core_dock_ms;
        reads = 0;
    } else if (++reads >= 4096u && fm1coro_inside()) {
        reads = 0;
        fm1core_dg_poll();
    }
    return &fm1core_dock_ms;
}
#define fm1_ms (*fm1core_dock_ms_p())
static uint32_t fm1_ticks(void) { return fm1t_ticks24(); }
static inline void fm1_irq_off(void) {}
static inline void fm1_irq_on(void) {}
static inline uint32_t irq_save(void) { return 0; }
static inline void irq_restore(uint32_t f) { (void)f; }
static void fm1_wdt_feed(void)                     /* (a wait on the clock or the ISR: the next pass) */
{
    if (fm1coro_inside())
        fm1core_dg_poll();
}
static void fm1_delay_ms(uint32_t n) { fm1core_dg_sleep(n); }

/* ---- the boot: a power-on reset, the guard clear, the supplies as stock */
#include "bootguard.h"
static bootguard_t bootguard;
static struct { uint8_t p3_rst; } fm1_boot = {1u};
static uint32_t fm1_supplies, fm1_power_err;
typedef struct { uint32_t vec, pc, rets, dbg, emu; } fm1_crash_t;   /* (hal/fm1_irq.h: dock.c's hb_fault reads these) */
static uint32_t fm1_dbg_cores(uint32_t dbg) { (void)dbg; return 0; }
static void fm1_guard_pc(uint32_t lo0, uint32_t hi0, uint32_t lo1, uint32_t hi1) { (void)lo0; (void)hi0; (void)lo1; (void)hi1; }
static void fm1_guard_lock_top(void) {}
static void fm1_guard_unlock_top(void) {}
static uint32_t _rt_start[1];                      /* (the linker's .ram_text start: dock.c's PC limits only) */

/* ---- the second core (src/cpu1.c's interface): not started, one core */
enum { CPU1_OFF, CPU1_NOSTART, CPU1_FAILED, CPU1_OK, CPU1_MISREAD, CPU1_SCREENING, CPU1_BARRED, CPU1_BLE, CPU1_SUPPLY };
static volatile uint8_t cpu1_state = CPU1_NOSTART;
static uint8_t cpu1_bar_why, cpu1_late;
static uint32_t cpu1_timeouts, cpu1_job_ticks, cpu1_job_worst, cpu1_screen_ticks;
static int cpu1_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn; (void)arg; return 0; }
static int cpu1_wait(void) { return 0; }
static int cpu1_busy(void) { return 0; }
static int cpu1_crashed(void) { return 0; }
static void cpu1_screen_begin(void) {}
static void cpu1_screen_end(void) {}
static void fm1_cpu1_hold(void) {}
static uint32_t cpu1_stack_free(void) { return 0; }   /* (its stack never painted: core 1 never started) */

/* ---- the panel: the keymap (hal/fm1_input.h FM1_KEYMAP, the factory one), the input as the glue hands it over */
#define FM1_NCOL 11u
#define FM1_NENC 7u
static const int8_t FM1_KEYMAP[6][FM1_NCOL] = FM1P_KEYMAP_INIT;
static struct { uint32_t notes, buttons; } fm1_in;
static uint32_t host_edges, host_released, host_note_taps;
static int32_t host_enc[FM1_NENC];
static uint8_t fm1_led[FM1_NCOL], fm1_led_dim[FM1_NCOL];   /* lit / glow: a bit per row */
static struct { uint16_t con, master; uint8_t master_ok, drive; } fm1_an;   /* (con 0: the analog rows not scanned) */
/* the ADC's settings word (hal/fm1_adc.h): 0, so dock.c's sense_cfg_set leaves fm1_an.con 0 and h_sense_keys() says no
 * key is sensed: every key plays from the key scan (dock.c's own path for keys without force sensing) */
#define FM1_ADC_CON(div, delay) 0u
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_edges;
    host_edges = 0;
    if (released)
        *released = host_released;
    host_released = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void)
{
    uint32_t t = host_note_taps;
    host_note_taps = 0;
    return t;
}
static int32_t fm1_enc_take(uint32_t e)
{
    int32_t d;
    if (e >= FM1_NENC)
        return 0;
    d = host_enc[e];
    host_enc[e] = 0;
    return d;
}
static void fm1_led_key(uint32_t id, int on)      /* (hal/fm1_input.h's) */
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

/* ---- the screen: 240 x 240 RGB565 (native), as the panel shows it; gfx.c draws through these. lcd.c's two hooks
 * (1.1): lcd_yield (input.c's: the input stage's tick while a transfer goes out; none goes out here, a draw takes
 * no time, so lcd_sync never calls it) and lcd_mi (BIG SCREEN, hb_mirror.h: an add-on, so never set here, since a
 * deploy is refused; each rectangle drawn goes to it as lcd.c sends it) */
static uint16_t fb[240 * 240];
static void (*lcd_yield)(void);
#ifdef LCD_MIRROR
static const hb_mirror_t *lcd_mi;
#endif
static void lcd_sync(void) {}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = c;
#ifdef LCD_MIRROR
    if (lcd_mi)
        lcd_mi->fill(x, y, w, h, c);
#endif
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u) {
                const uint16_t c = px[j * w + i];
                fb[(y + j) * 240u + x + i] = (uint16_t)(c >> 8 | c << 8);
            }
#ifdef LCD_MIRROR
    if (lcd_mi)
        lcd_mi->px(x, y, w, h, px);
#endif
}
#ifndef CV_MAX
#define CV_MAX (240u * 64u)
#endif
#include "gfx.c"

/* ---- the sound: platform.c's levels (the MASTER pot's gain, the app's level: CC7 VOLUME); the output stage is
 * core_fm1dock.c's FM1CORE_DG_RENDER, as platform.c's fm1_alnk0_irq. fm1_audio_stop: the park screen's silence */
static volatile int32_t master_q12 = 2048;
static uint32_t master_k10 = 0xFFFFu;
static volatile int32_t app_vol_q12 = 4096;
static volatile uint8_t in_audio;
static uint8_t fm1core_dock_audio_off;
static void fm1_audio_stop(void) { fm1core_dock_audio_off = 1; }

/* ---- USB: configured; the SysEx out ring (usb.c's so_w / so_r) is the glue's queue, always drained */
static struct { uint32_t config, ota_req, uboot_req; } usb = {1u, 0, 0};
static uint32_t so_w, so_r;
static void usb_detach(void) {}

/* ---- USB-MIDI in: platform.c's ring of 4-byte packets (dock.c's BLE-MIDI path writes into it too) */
#define MQ 64u
static volatile uint32_t midi_in_q[MQ];
static volatile uint32_t mi_w, mi_r;
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    uint32_t pk;
    if (mi_r == mi_w)
        return 0;
    pk = midi_in_q[mi_r % MQ];
    mi_r++;
    *st = (uint8_t)(pk >> 8);
    *d1 = (uint8_t)(pk >> 16);
    *d2 = (uint8_t)(pk >> 24);
    return 1;
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }

/* ---- the flash: platform.c's device functions over common/nor.c (st_read anywhere; erase and program only where
 * platform.c's FL_RANGE_OK allows: the update's staging, the settings sector, dock.c's own areas) */
#ifndef SETTINGS_AT
#define SETTINGS_AT 0x000FC000u
#endif
#ifndef APP_FL_LO
#define APP_FL_LO 0u
#define APP_FL_HI 0u
#endif
#ifndef APP_FL_KEEP_LO
#define APP_FL_KEEP_LO 0u
#define APP_FL_KEEP_HI 0u
#endif
#define FL_OTA_LO 0x000E0000u                      /* hal/fm1_flash.h */
#define FL_OTA_HI 0x000E5000u
#define FL_IN(off, n, lo, hi) ((uint32_t)(off) >= (lo) && (uint32_t)(off) <= (hi) && \
                               (uint32_t)(n) <= (hi) - (uint32_t)(off))
#define FL_RANGE_OK(off, n) ((FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || FL_IN(off, n, SETTINGS_AT, SETTINGS_AT + 0x1000u) || \
                              FL_IN(off, n, APP_FL_LO, APP_FL_HI)) && \
                             ((uint32_t)(off) + (uint32_t)(n) <= APP_FL_KEEP_LO || (uint32_t)(off) >= APP_FL_KEEP_HI))
#define FL_JEDEC_OK(id) ((id) == 0x856014u || (id) == 0xB36014u)
/* the XIP window: the image itself (dock.c reads its slot table, the modules and the deployed table through it) */
#define FM1_XIP(off) ((uint32_t)(uintptr_t)fm1nor_image + (uint32_t)(off))
static uint8_t flash_ok = 1;
static uint32_t flash_id = 0x856014u;              /* the Puya P25Q80 of the FM-1 (hal/fm1_flash.h) */
static int st_read(uint32_t off, void *dst, uint32_t n) { return fm1nor_read(off, dst, n) ? -1 : 0; }
static int fl_write(uint32_t off, const void *p, uint32_t n)
{
    if (!FL_RANGE_OK(off, n))
        return -8;
    return fm1nor_prog_span(off, p, n) ? -1 : 0;
}
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    if (took)
        *took = FM1NOR_ERASE_MS * 1000u * FM1_TICKS_PER_US;
    if ((off & 0xFFFu) || !FL_RANGE_OK(off, 0x1000u))
        return -8;
    return fm1nor_erase(off) ? -1 : 0;
}
static int fl_verify_xip(uint32_t off, const void *p, uint32_t n)   /* 0: the flash holds p */
{
    return off <= FM1NOR_SIZE && n <= FM1NOR_SIZE - off && !memcmp(fm1nor_image + off, p, n) ? 0 : -1;
}
static void fl_plain_window_init(void) {}
static void fl_csync(void) {}

/* ---- the updater: ota.c, the firmware's own, for the M-UPGRADE identity (FM-1_921); its update steps are refused
 * (nothing here sets usb.ota_req). Its frame is the one core_fm1dock.c hands it (fm1core_dock_ota_frame) */
static uint8_t recovery_active;
#define OTA_IDENTITY (recovery_active ? "FM-1_000" : FELUCCA_ID)
static const uint8_t *fm1core_dock_ota_p;
static uint32_t fm1core_dock_ota_n;
static int ota_wire_send(const uint8_t *p, uint32_t n)
{
    fm1core_dg_sysex_out(p, n);
    return 0;
}
static int ota_frame_get(const uint8_t **p, uint32_t *n)
{
    if (!fm1core_dock_ota_p)
        return 0;
    *p = fm1core_dock_ota_p;
    *n = fm1core_dock_ota_n;
    return 1;
}
static void ota_frame_done(void) { fm1core_dock_ota_p = NULL; }
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) {}
static int ota_erase(uint32_t off) { (void)off; return -8; }
static int ota_prog(uint32_t off, const void *p, uint32_t n) { (void)off; (void)p; (void)n; return -8; }
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code) { (void)step; (void)code; }
static void ota_commit(const uint8_t *parm) { (void)parm; }
#include "ota.c"

/* ---- the rescue and the restart: core_fm1dock.c's park screen */
static void recovery_main(void);
static void fm1_reboot(void);

/* ---- the main loop's duties (platform.c platform_poll): the SysEx frames are handed over at the tick
 * (core_fm1dock.c fm1core_dock_sysex), MASTER is the glue's pot, then the next pass */
static void platform_poll(void)
{
    if (fm1_ms >= 30000u && bootguard.pending)
        bootguard_clear(&bootguard);
    fm1core_dg_poll();
}
