/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-1 Multiverse's fake FM-1 for the multiverse1 / multiverse2 cores, in place of tests/host.c. The combined build's
 * platform (cores/fm1-multiverse-combined/shared/platform.c) includes "../../tests/host.c" by a relative path under
 * DINGHY_HOST; multiverse.cmake maps that path to this file with clang's -ivfsoverlay (the firmware tree stays
 * unmodified). It is included by every translation unit of the core, as on the device every unit carries the platform:
 *
 *   the launcher's unit (core_multiverse<n>.c: mv/launcher.c, the picker)   defines the shared state below
 *   each instrument's unit (multiverse_i_<key>.c: mv/mv_wrap.c over the instrument's own unchanged ktea.c, its
 *   engine and world; MV_INSTRUMENT)                                       declares it extern
 *
 * so there is one panel, one screen, one MIDI queue and one clock, as on the device, where mv/mv_inst_pre.h makes each
 * instrument's copy of the platform weak and the linker keeps the launcher's. The functions here are static in every
 * unit (each instrument has its own copy, over the same state).
 *
 * The shape is the instruments' own tests/host.c (one file, the same in all twelve: Dinghy's by zvenson), the FM-1
 * board, minus its script, files and main(), with:
 *   - the panel the glue drives (core_multiverse<n>.c fm1core_dg_hal_in): fm1_in, press and release edges, the
 *     encoders, the LEDs per id and their dim layer; fm1_input_edges(NULL) as the device's (the picker passes 0)
 *   - the flash as on the device: shared/store_io.h's combined-build layout over common/nor.c's image, in platform.c's
 *     record format ([magic][length][crc32] then the bytes, the header written last). The launcher's setting (the last
 *     instrument) at SETTINGS_AT; each instrument's settings and its two patch blobs in its own three sectors of the
 *     slots area, SLOTS_AT + (instrument * 3 + k) * 4 KiB; no slots (store_io.h: -1). Every record carries the
 *     launcher's magic "MVL1": on the device the launcher's copies of sector_load / area_save are the ones linked,
 *     with its STORE_MAGIC. So a unit's dump boots here and the other way round
 *   - lcd_sync calls LCD_IDLE (the app's MIDI in while a strip goes out), as the device's lcd.c does while it waits
 *   - USB-MIDI in (midi_get, source 1) and out (midi_send) through the glue's queues
 *   - platform_poll: the coroutine's yield (dinghy_pre.h). The clock (fm1_ms), the input and the audio are the glue's
 *     (tick, hal_in, the ISR), not the poll's */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef MV_INSTRUMENT
#define FM1CORE_MV_SHARED extern
#else
#define FM1CORE_MV_SHARED
#endif

#ifndef APP_NAME
#define APP_NAME "MULTIVERSE"
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FS 44100u
#define HALF_FRAMES 256u

/* ---- the shared state (the launcher's unit defines it) */
#define HOST_NENC 7
typedef struct { uint32_t notes, buttons; } fm1core_mv_in_t;
FM1CORE_MV_SHARED volatile uint32_t fm1_ms;
FM1CORE_MV_SHARED fm1core_mv_in_t fm1_in;
FM1CORE_MV_SHARED uint32_t host_edges, host_rel;
FM1CORE_MV_SHARED int32_t host_enc[HOST_NENC];
FM1CORE_MV_SHARED uint64_t host_leds, host_glow;   /* bit id: LED id lit / glowing (0..13 buttons, 14..40 keys) */
FM1CORE_MV_SHARED uint16_t fb[240 * 240];          /* the screen: 240 x 240 RGB565, as the ST7789 gets it */
FM1CORE_MV_SHARED uint8_t mq[64][3];               /* MIDI in (the glue's fm1core_dg_midi_put fills it) */
FM1CORE_MV_SHARED uint32_t mq_w, mq_r;
extern uint32_t mv_cur;                            /* the running instrument (mv/launcher.c defines it) */
void fm1core_mv_midi_send(uint32_t st, uint32_t d1, uint32_t d2);   /* MIDI out: the launcher unit's queue */

static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_edges;
    host_edges = 0;
    if (released)
        *released = host_rel;
    host_rel = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void) { return 0; }   /* (fm1_in.notes is the glue's) */
static int32_t fm1_enc_take(uint32_t e) { int32_t v = host_enc[e % HOST_NENC]; host_enc[e % HOST_NENC] = 0; return v; }
static void fm1_irq_off(void) {}                 /* (the audio runs between the main loop's passes) */
static void fm1_irq_on(void) {}
static void fm1_led_key(uint32_t id, int on) { if (on) host_leds |= (uint64_t)1 << id; else host_leds &= ~((uint64_t)1 << id); }
static void fm1_led_key_glow(uint32_t id, int on) { if (on) host_glow |= (uint64_t)1 << id; else host_glow &= ~((uint64_t)1 << id); }

#ifdef LCD_IDLE
static void LCD_IDLE(void);
#endif
static void lcd_sync(void)
{
#ifdef LCD_IDLE
    LCD_IDLE();                           /* (the device calls it while the strip goes out: once here) */
#endif
}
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

/* ---- storage: shared/store_io.h over the NOR image, at store.h's FM-1 offsets */
#include "store.h"
#define FM1CORE_MV_MAGIC 0x314C564Du         /* mv/launcher.c STORE_MAGIC "MVL1": the linked copies' magic */
static int area_load(uint32_t at, uint32_t max, uint32_t magic, void *p, uint32_t n)
{
    uint32_t h[3];
    (void)magic;
    if (n > max || fm1nor_read(at, h, sizeof h) || h[0] != FM1CORE_MV_MAGIC || h[1] != n)
        return -1;
    if (fm1core_dg_crc32(fm1nor_image + at + sizeof h, n) != h[2])
        return -1;
    memcpy(p, fm1nor_image + at + sizeof h, n);
    return 0;
}
static int area_save(uint32_t at, uint32_t sectors, uint32_t magic, const void *p, uint32_t n)
{
    uint32_t h[3] = {FM1CORE_MV_MAGIC, n, 0}, k;
    (void)magic;
    if (n > sectors * 0x1000u - sizeof h)
        return -1;
    h[2] = fm1core_dg_crc32((const uint8_t *)p, n);
    for (k = 0; k < sectors; k++)
        if (fm1nor_erase(at + k * 0x1000u))
            return -8;
    if (fm1nor_prog_span(at + sizeof h, p, n))
        return -8;
    return fm1nor_prog_span(at, h, sizeof h);   /* the header last: a cut save stays invalid */
}
static int sector_load(uint32_t at, void *p, uint32_t n)   /* a load that fails leaves p as it was */
{
    static uint8_t buf[SECTOR_MAX];
    if (n > sizeof buf || area_load(at, SECTOR_MAX, FM1CORE_MV_MAGIC, buf, n))
        return -1;
    memcpy(p, buf, n);
    return 0;
}
#define FM1CORE_MV_SECT(k) (SLOTS_AT + (mv_cur * 3u + (k)) * 0x1000u)
static int settings_load(void *p, uint32_t n) { return sector_load(FM1CORE_MV_SECT(0u), p, n); }
static int settings_save(const void *p, uint32_t n) { return area_save(FM1CORE_MV_SECT(0u), 1u, FM1CORE_MV_MAGIC, p, n); }
static int blob_load(uint32_t i, void *p, uint32_t n) { return i < 2u ? sector_load(FM1CORE_MV_SECT(1u + i), p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n) { return i < 2u ? area_save(FM1CORE_MV_SECT(1u + i), 1u, FM1CORE_MV_MAGIC, p, n) : -1; }
static int slot_load(uint32_t i, void *p, uint32_t n) { (void)i; (void)p; (void)n; return -1; }   /* (store_io.h: no slots) */
static int slot_save(uint32_t i, const void *p, uint32_t n) { (void)i; (void)p; (void)n; return -1; }

/* ---- MIDI */
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (mq_r == mq_w) return 0;
    *st = mq[mq_r % 64u][0]; *d1 = mq[mq_r % 64u][1]; *d2 = mq[mq_r % 64u][2];
    mq_r++;
    return 1;
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_mv_midi_send(st, d1, d2); }

static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);
static void platform_poll(void) { fm1core_dg_poll(); }
