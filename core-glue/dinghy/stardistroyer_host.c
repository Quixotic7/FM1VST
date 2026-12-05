/* SPDX-License-Identifier: GPL-3.0-only */
/* Star Distroyer's fake FM-1 for the stardistroyer core (core_stardistroyer.c), in place of its tests/host.c. platform.c includes
 * "../../tests/host.c" by a relative path under DINGHY_HOST; that file is a program (a script, a WAV, PPM files,
 * main(), exit at its end), so core_stardistroyer.cmake maps the path to this file with clang's -ivfsoverlay: the
 * firmware tree stays unmodified.
 *
 * The shape is Star Distroyer's tests/host.c (Dinghy's, zvenson), the FM-1 board, minus its script, files and main(), with:
 *   - the panel the glue drives (core_stardistroyer.c fm1core_dg_hal_in): fm1_in, press and release edges, the encoders,
 *     the LEDs per id and their dim layer
 *   - the flash as on the device: the firmware's own store_io.h (each save in two copies, store.h's places: the
 *     settings, the blobs, the slots and their second copies), included here over common/nor.c's image as the
 *     device's platform.c includes it over its flash driver (st_read, fl_erase4k, fl_write: a 256-byte page a
 *     program, the erase's stall the glue's), with the app's STORE_MAGIC ("SDST"), so a unit's dump boots here and
 *     the other way round. (The firmware's own host build keeps one copy: tests/host.c)
 *   - USB-MIDI in (midi_get, source 1) and out (midi_send) through the glue's queues
 *   - platform_poll: the coroutine's yield (dinghy_pre.h). The clock (fm1_ms), the input and the audio are the glue's
 *     (tick, hal_in, the ISR), not the poll's */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef APP_NAME
#define APP_NAME "DINGHY"
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FS 44100u
#define HALF_FRAMES 256u

static volatile uint32_t fm1_ms;
#define HOST_NENC 7
static struct { uint32_t notes, buttons; } fm1_in;
static uint32_t host_edges, host_rel;
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_edges;
    host_edges = 0;
    *released = host_rel;
    host_rel = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void) { return 0; }   /* (fm1_in.notes is the glue's) */
static int32_t host_enc[HOST_NENC];
static int32_t fm1_enc_take(uint32_t e) { int32_t v = host_enc[e % HOST_NENC]; host_enc[e % HOST_NENC] = 0; return v; }
static uint64_t host_leds, host_glow;           /* bit id: LED id lit / glowing (0..13 buttons, 14..40 keys) */
static void fm1_irq_off(void) {}                 /* (the audio runs between the main loop's passes) */
static void fm1_irq_on(void) {}
static void fm1_led_key(uint32_t id, int on) { if (on) host_leds |= (uint64_t)1 << id; else host_leds &= ~((uint64_t)1 << id); }
static void fm1_led_key_glow(uint32_t id, int on) { if (on) host_glow |= (uint64_t)1 << id; else host_glow &= ~((uint64_t)1 << id); }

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
#ifndef CV_MAX
#define CV_MAX (240u * 64u)
#endif
#include "gfx.c"

/* storage: the device's store_io.h over the NOR image (platform.c's device branch: st_read, fl_erase4k, fl_write) */
#include "store.h"
static uint8_t flash_ok = 1;
static void fm1_wdt_feed(void) {}
static int st_read(uint32_t off, void *dst, uint32_t n) { return fm1nor_read(off, dst, n); }
static int fl_erase4k(uint32_t off, uint32_t *took_us)
{
    *took_us = 45000u;                    /* (the NOR's stall: ~45 ms of silent blocks, as the device's IRQs off) */
    return fm1nor_erase(off);
}
static int fl_write(uint32_t off, const uint8_t *src_ram, uint32_t n) { return fm1nor_prog_span(off, src_ram, n); }
#include "store_io.h"

/* MIDI in (the glue's fm1core_dg_midi_put fills it: USB, source 1) and out */
static uint8_t mq[64][3];
static uint32_t mq_w, mq_r;
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (mq_r == mq_w) return 0;
    *st = mq[mq_r % 64u][0]; *d1 = mq[mq_r % 64u][1]; *d2 = mq[mq_r % 64u][2];
    mq_r++;
    return 1;
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }

static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);
static void platform_poll(void) { fm1core_dg_poll(); }
