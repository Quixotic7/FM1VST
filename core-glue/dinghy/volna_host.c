/* SPDX-License-Identifier: GPL-3.0-only */
/* Volna's fake FM-1 for the Volna core (core_volna.c), in place of its tests/host.c. platform.c includes
 * "../../tests/host.c" by a relative path under DINGHY_HOST; that file is a program (a script, a WAV, PPM files,
 * main(), exit at its end), so core_volna.cmake maps the path to this file with clang's -ivfsoverlay: the firmware
 * tree stays unmodified.
 *
 * The shape is Volna's tests/host.c (Dinghy's, zvenson, with Volna's additions), FM-1 board only, minus its script,
 * files, perf counter and main(), with:
 *   - the panel the glue drives (core_volna.c fm1core_dg_hal_in): fm1_in, press and release edges, the encoders, the
 *     LEDs per id (lit, and the glow layer fm1_led_key_glow)
 *   - the storage as on the device (platform.c's device branch, store.h's FM-1 layout) over common/nor.c's image:
 *     [magic][length][crc32] then the bytes, the header written last; under STORE_MAGIC ("VOLN") the settings
 *     (0xFC000), the 8 blobs (0xF4000..) and the 2 copies of the pattern library (0xDC000..), the 13 patch sectors
 *     (0x97000..) under "PTCH" ^ STORE_MAGIC, the slots (Volna keeps none) under "SLOT" ^ STORE_MAGIC. The 4 user
 *     wavetables (0xA4000.., 14 sectors each) are played in place, from the image as from the device's XIP window
 *   - MIDI in (midi_get: 1, from USB) and out (midi_send) into the glue's queue; the editor's replies
 *     (host_sysex_out, ota_wire_send on the device) as USB-MIDI SysEx packets
 *   - the battery: no reading (batt_q4 0: nothing drawn on SETUP), no USB host (batt_usb)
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
static uint32_t fm1_input_edges(uint32_t *released) { uint32_t b = host_edges; host_edges = 0; *released = host_rel; host_rel = 0; return b; }
static uint32_t fm1_input_note_edges(void) { return 0; }   /* (fm1_in.notes is the glue's) */
static int32_t host_enc[HOST_NENC];
static int32_t fm1_enc_take(uint32_t e) { int32_t v = host_enc[e % HOST_NENC]; host_enc[e % HOST_NENC] = 0; return v; }
static uint64_t host_leds, host_glow;           /* bit id: LED id lit / glowing (0..13 buttons, 14..40 keys) */
static void fm1_irq_off(void) {}                 /* (the audio runs between the main loop's passes) */
static void fm1_irq_on(void) {}
static void fm1_led_key(uint32_t id, int on) { if (id < 64u) { if (on) host_leds |= (uint64_t)1 << id; else host_leds &= ~((uint64_t)1 << id); } }
static void fm1_led_key_glow(uint32_t id, int on) { if (id < 64u) { if (on) host_glow |= (uint64_t)1 << id; else host_glow &= ~((uint64_t)1 << id); } }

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
#include "gfx.c"                                /* (its .pool canvas: core_volna.c's section -> aligned) */

/* the storage: platform.c's area_load / area_save over the NOR image, store.h's FM-1 offsets */
#include "store.h"
#define SLOT_MAGIC 0x544F4C53u                  /* "SLOT" (platform.c) */
#define PSEC_MAGIC 0x48435450u                  /* "PTCH" (platform.c) */
static int fm1core_vo_area_load(uint32_t at, uint32_t max, uint32_t magic, void *p, uint32_t n)   /* straight into p */
{
    uint32_t h[3];
    if (n > max || fm1nor_read(at, h, sizeof h) || h[0] != magic || h[1] != n || fm1nor_read(at + sizeof h, p, n))
        return -1;
    return fm1core_dg_crc32((const uint8_t *)p, n) == h[2] ? 0 : -1;
}
static int fm1core_vo_area_save(uint32_t at, uint32_t sectors, uint32_t magic, const void *p, uint32_t n)
{
    uint32_t h[3] = {magic, n, 0}, k;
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
static int fm1core_vo_sector_load(uint32_t at, void *p, uint32_t n)   /* p untouched on a failure */
{
    static uint8_t buf[SECTOR_MAX];
    if (n > sizeof buf || fm1core_vo_area_load(at, SECTOR_MAX, STORE_MAGIC, buf, n))
        return -1;
    memcpy(p, buf, n);
    return 0;
}
static int settings_load(void *p, uint32_t n) { return fm1core_vo_sector_load(SETTINGS_AT, p, n); }
static int settings_save(const void *p, uint32_t n) { return fm1core_vo_area_save(SETTINGS_AT, 1u, STORE_MAGIC, p, n); }
static int blob_load(uint32_t i, void *p, uint32_t n) { return i < NBLOB ? fm1core_vo_sector_load(BLOBS_AT + i * 0x1000u, p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n) { return i < NBLOB ? fm1core_vo_area_save(BLOBS_AT + i * 0x1000u, 1u, STORE_MAGIC, p, n) : -1; }
static int patlib_load(uint32_t i, void *p, uint32_t n) { return i < PATLIB_COPIES ? fm1core_vo_sector_load(PATLIB_AT + i * 0x1000u, p, n) : -1; }
static int patlib_save(uint32_t i, const void *p, uint32_t n) { return i < PATLIB_COPIES ? fm1core_vo_area_save(PATLIB_AT + i * 0x1000u, 1u, STORE_MAGIC, p, n) : -1; }
static int slot_load(uint32_t i, void *p, uint32_t n) { return i < NSLOT ? fm1core_vo_area_load(SLOTS_AT + i * SLOT_SECT * 0x1000u, SLOT_MAX, SLOT_MAGIC ^ STORE_MAGIC, p, n) : -1; }
static int slot_save(uint32_t i, const void *p, uint32_t n) { return i < NSLOT ? fm1core_vo_area_save(SLOTS_AT + i * SLOT_SECT * 0x1000u, SLOT_SECT, SLOT_MAGIC ^ STORE_MAGIC, p, n) : -1; }
static int psec_load(uint32_t k, void *p, uint32_t n) { return k < PSEC_N ? fm1core_vo_area_load(SLOTS_AT + k * 0x1000u, SECTOR_MAX, PSEC_MAGIC ^ STORE_MAGIC, p, n) : -1; }
static int psec_save(uint32_t k, const void *p, uint32_t n) { return k < PSEC_N ? fm1core_vo_area_save(SLOTS_AT + k * 0x1000u, 1u, PSEC_MAGIC ^ STORE_MAGIC, p, n) : -1; }
static const uint8_t *uwt_xip(uint32_t k) { return k < UWT_N ? fm1nor_image + UWT_AT + k * UWT_SECT * 0x1000u : 0; }
static int uwt_erase(uint32_t k, uint32_t first, uint32_t count)
{
    uint32_t i;
    if (k >= UWT_N || first > UWT_SECT || count > UWT_SECT - first) return -1;
    for (i = 0; i < count; i++)
        if (fm1nor_erase(UWT_AT + (k * UWT_SECT + first + i) * 0x1000u)) return -8;
    return 0;
}
static int uwt_prog(uint32_t k, uint32_t off, const uint8_t *p, uint32_t n)
{
    if (k >= UWT_N || off > UWT_SECT * 0x1000u || n > UWT_SECT * 0x1000u - off) return -1;
    return fm1nor_prog_span(UWT_AT + k * UWT_SECT * 0x1000u + off, p, n);
}

/* MIDI in (the glue's fm1core_dg_midi_put fills it: USB) and out */
static uint8_t mq[64][3];
static uint32_t mq_w, mq_r;
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    if (mq_r == mq_w) return 0;
    *st = mq[mq_r % 64u][0]; *d1 = mq[mq_r % 64u][1]; *d2 = mq[mq_r % 64u][2];
    mq_r++;
    return 1;                                   /* (the source: 1 USB) */
}
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }
static int host_sysex_out(const uint8_t *p, uint32_t n)   /* the editor's replies, F0 .. F7 */
{
    fm1core_dg_sysex_out(p, n);
    return 0;
}

static int32_t batt_q4;
static int batt_usb(void) { return 0; }

static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);
static void platform_poll(void) { fm1core_dg_poll(); }
