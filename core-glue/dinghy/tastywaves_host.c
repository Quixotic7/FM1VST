/* SPDX-License-Identifier: GPL-3.0-only */
/* TastyWaves' fake FM-1 for the tastywaves core (core_tastywaves.c), in place of its tests/host.c. platform.c includes
 * "../../tests/host.c" by a relative path under DINGHY_HOST; that file is a program (a script, a WAV, PPM files,
 * main(), exit at its end), so core_tastywaves.cmake maps the path to this file with clang's -ivfsoverlay: the
 * firmware tree stays unmodified.
 *
 * The shape is its tests/host.c (Dinghy's, zvenson; TastyWaves' additions by Mark Weiss), the FM-1 board, minus its
 * script, files and main(), with the device's parts where the host's are stand-ins (platform.c's device branch):
 *   - the panel the glue drives (core_tastywaves.c fm1core_dg_hal_in): fm1_in, press and release edges (the host's
 *     release edges are always 0, the device's are not), the encoders, the LEDs per id
 *   - the flash as on the device over common/nor.c's image, with platform.c's write window (FL_RANGE_OK): the settings
 *     record at 0xFC000 (platform.c's [magic "DNGY"][length][crc32] then the bytes), the user patch log
 *     (patchlog.h, 0xE5000..0xE8FFF) and the 8 user wavetable slots of the VW link (wtlink.h, 0x97000..0xDEFFF, the
 *     self-test sector 0xDF000), so a unit's dump boots here and the other way round. The engine reads a user table
 *     through the XIP window (fl_xip_i16): here, the image itself
 *   - the VW link itself (wtlink.h: the web tool's wavetables and patches): its two polls are declared here and come
 *     with wtlink.h after the glue (core_tastywaves.c), where ota.c's SysEx helpers are; platform_poll runs its
 *     service (session timeouts, the first slot scan) before the coroutine's yield, as the device's does
 *   - the power-on splash: the device always draws it, the host only with DINGHY_SPLASH set (getenv below)
 *   - fm1_ticks: the simulated clock (common/ticks.h), not the computer's (the arpeggiator's random seed, the CPU
 *     meter: deterministic; the meter reads no real CPU)
 *   - USB-MIDI in (midi_get) and out (midi_send) through the glue's queues; the arp trace is the host's log: nothing */
#include <stdint.h>
#include <stdio.h>
#include "usertab.h"
#include <stdlib.h>
#include <string.h>

#ifndef APP_NAME
#define APP_NAME "TASTYWAVES"
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FS 44100u
#define HALF_FRAMES 256u

/* SPLASH_ON (tastywaves.c): the device's splash, always */
static char *fm1core_tw_getenv(const char *name) { return name && !strcmp(name, "DINGHY_SPLASH") ? (char *)"1" : (char *)0; }
#undef getenv
#define getenv fm1core_tw_getenv

#define FM1_TICKS_PER_US 24u
static uint32_t fm1_ticks(void) { return fm1t_ticks24(); }

static volatile uint32_t fm1_ms;
static uint32_t wt_ui_poll(void);                /* wtlink.h, after the glue (core_tastywaves.c) */
static void wt_user_poll(uint32_t t1, uint32_t t2);
static void fm1core_tw_service(void);            /* platform_poll's wt_service (core_tastywaves.c) */
#define HOST_NENC 7
static struct { uint32_t notes, buttons, frames; uint8_t raw[11]; } fm1_in;   /* frames / raw: the boot scan's (0 here) */
static uint32_t host_edges, host_rel;
static int32_t host_enc[HOST_NENC];
static uint64_t host_led;
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_edges;
    host_edges = 0;
    *released = host_rel;
    host_rel = 0;
    return b;
}
static int32_t fm1_enc_take(uint32_t e) { int32_t v = host_enc[e % HOST_NENC]; host_enc[e % HOST_NENC] = 0; return v; }
static void fm1_led_key(uint32_t id, int on)
{
    if (id < 64u) {
        if (on)
            host_led |= (uint64_t)1 << id;
        else
            host_led &= ~((uint64_t)1 << id);
    }
}

/* the screen: 240 x 240 RGB565, as the ST7789 gets it (gfx.c sends the bytes swapped) */
static uint16_t fb[240 * 240];
static void lcd_sync(void) {}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = c;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u) {
                uint16_t c = px[j * w + i];
                fb[(y + j) * 240u + x + i] = (uint16_t)(c >> 8 | c << 8);
            }
}
#define CV_MAX (240u * 64u)
#include "gfx.c"

/* ---- the flash: platform.c's offsets and write window over the NOR image */
#define SETTINGS_AT 0x000FC000u
#define WT_TEST_AT 0x000DF000u
#define WT_W_LO 0x00097000u
#define WT_W_HI 0x000DF000u
#define PL_W_LO 0x000E5000u
#define PL_W_HI 0x000E9000u
#define FM1CORE_TW_IN(off, n, lo, hi) ((off) >= (lo) && (n) <= (hi) - (lo) && (off) - (lo) <= (hi) - (lo) - (n))
#define FM1CORE_TW_RANGE_OK(off, n)                                                                                 \
    (FM1CORE_TW_IN(off, n, SETTINGS_AT, SETTINGS_AT + 0x1000u) || FM1CORE_TW_IN(off, n, WT_TEST_AT, WT_TEST_AT + 0x1000u) || \
     FM1CORE_TW_IN(off, n, WT_W_LO, WT_W_HI) || FM1CORE_TW_IN(off, n, PL_W_LO, PL_W_HI))
static uint8_t flash_ok = 1;                     /* (the device: the expected 1 MiB part) */
static void fm1_wdt_feed(void) {}
static uint32_t crc32(const uint8_t *p, uint32_t n) { return fm1core_dg_crc32(p, n); }
static int st_read(uint32_t off, void *dst, uint32_t n) { return fm1nor_read(off, dst, n) ? -2 : 0; }
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    *took = 0;
    if ((off & 0xFFFu) || !FM1CORE_TW_RANGE_OK(off, 0x1000u))
        return -8;
    *took = FM1NOR_ERASE_MS * 1000u;
    return fm1nor_erase(off) ? -8 : 0;
}
static int fl_write(uint32_t off, const uint8_t *s, uint32_t n)
{
    if (!FM1CORE_TW_RANGE_OK(off, n))
        return -8;
    return fm1nor_prog_span(off, s, n) ? -8 : 0;
}
/* the XIP window (hal/fm1_flash.h): the flash read as memory; set up by fl_plain_window_init on the device */
static void fl_plain_window_init(void) {}
static const volatile uint8_t *fl_xip_vptr(uint32_t off) { return (const volatile uint8_t *)(fm1nor_image + off); }
static const int16_t *fl_xip_i16(uint32_t off) { return (const int16_t *)(const void *)(fm1nor_image + off); }

/* settings: platform.c's record in its sector (the glue's Dinghy sector format, the same "DNGY" header) */
static int settings_load(void *p, uint32_t n)
{
    if (!flash_ok || n > 256u)
        return -1;
    return fm1core_dg_sector_load(SETTINGS_AT, p, n);
}
static int settings_save(const void *p, uint32_t n)
{
    if (!flash_ok || n > 256u)
        return -1;
    return fm1core_dg_sector_save(SETTINGS_AT, p, n);
}

#include "patchlog.h"
static int quiet(void);                           /* engine.h */
#include "patchlink.h"

/* MIDI in (the glue's fm1core_dg_midi_put fills it: USB) and out */
static uint8_t mq[64][3];
static uint32_t mq_w, mq_r;
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (mq_r == mq_w)
        return 0;
    *st = mq[mq_r % 64u][0];
    *d1 = mq[mq_r % 64u][1];
    *d2 = mq[mq_r % 64u][2];
    mq_r++;
    return 1;
}
static void host_arp_trace(int on, uint32_t n) { (void)on; (void)n; }
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }

static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);
static void platform_poll(void)                   /* the device's: the VW link's service, then the pass ends */
{
    fm1core_tw_service();
    fm1core_dg_poll();
}
