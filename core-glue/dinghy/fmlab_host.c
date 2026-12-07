/* SPDX-License-Identifier: GPL-3.0-only */
/* FM Lab's fake FM-1 for the fmlab core (core_fmlab.c), in place of its tests/host.c. platform.c includes
 * "../../tests/host.c" by a relative path under DINGHY_HOST; that file is a program (a script, a WAV, PPM files,
 * .bin and .syx files, main(), exit at its end), so core_fmlab.cmake maps the path to this file with clang's
 * -ivfsoverlay: the firmware tree stays unmodified.
 *
 * The shape is FM Lab's tests/host.c (Dinghy's, zvenson, as FM Lab grew it), the FM-1 board, minus its script, files
 * and main(), with:
 *   - the panel the glue drives (core_fmlab.c fm1core_dg_hal_in): fm1_in, press and release edges (held buttons
 *     stay in fm1_in.buttons, so EDIT / ENV / GLO / SEL holds work as on the device), the encoders, the LEDs per id
 *     and their dim layer (the author's host has none)
 *   - the flash as on the device (platform.c's device branch) over common/nor.c's image: the settings record
 *     ("DNGY", up to 512 B, a shorter one loaded as an older build's) at 0xFC000, the eight voice banks ("FMLB",
 *     32 packed DX7 voices, two sectors each, the data at +16) at platform.c's BANK_ADDR, so a unit's dump boots
 *     here and the other way round
 *   - USB-MIDI in (midi_get) and out (midi_send) through the glue's queues; sysex_send (the bank and voice dumps)
 *     through the glue's SysEx out
 *   - the battery full and no USB host (the author's host: three bars, no charging animation); fm1_ticks 0, so
 *     the load meter reads 0 and the voice shedding (v_shed, past 85 % of the block) never starts: the device's
 *     timing is not this machine's (the app itself shows "HOST / NOT DEVICE TIMING" on its diagnostics)
 *   - platform_poll: the coroutine's yield (dinghy_pre.h). The clock (fm1_ms), the input and the audio are the glue's
 *     (tick, hal_in, the ISR), not the poll's */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef APP_NAME
#define APP_NAME "FM LAB"
#endif
#ifndef APP_VER
#define APP_VER "DEV"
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
static int32_t fm1_enc_take(uint32_t e) { int32_t d = e < 7u ? host_enc[e] : 0; if (e < 7u) host_enc[e] = 0; return d; }
static uint64_t host_leds, host_glow;           /* bit id: LED id lit / glowing (0..13 buttons, 14..40 keys) */
static void fm1_led_key(uint32_t id, int on) { if (id < 64u) { if (on) host_leds |= (uint64_t)1 << id; else host_leds &= ~((uint64_t)1 << id); } }
static void fm1_led_key_glow(uint32_t id, int on) { if (id < 64u) { if (on) host_glow |= (uint64_t)1 << id; else host_glow &= ~((uint64_t)1 << id); } }
#define FM1_ADC_MASTER 0u
#define FM1_ADC_BATT 1u
static int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? 1023 : 800; }
static int32_t batt_raw = 800;                  /* (a full battery: three bars) */
static int fm1_usb_host(void) { return 0; }
#define FM1_TICKS_PER_US 24u
static uint32_t fm1_ticks(void) { return 0; }   /* (no device clock: the load reads 0, nothing is shed) */
static uint32_t fm1_micros(void) { return fm1_ms * 1000u; }
#define RING_PUBLISH() ((void)0)                /* (the audio runs between the main loop's passes) */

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
#define CV_MAX (240u * 136u)                    /* (platform.c's) */
#include "gfx.c"

/* storage: platform.c's device layout and record format over the NOR image */
#define FM1CORE_FML_SETTINGS_AT 0x000FC000u
#define FM1CORE_FML_SETTINGS_MAGIC 0x59474E44u  /* "DNGY" */
#define FM1CORE_FML_BANK_AT 0x000FD000u         /* bank 0: the two sectors after the settings */
#define FM1CORE_FML_BANK_HI_AT 0x000F6000u      /* banks 1..3 */
#define FM1CORE_FML_BANK_LO_AT 0x000EE000u      /* banks 4..7 */
#define FM1CORE_FML_BANK_SECTORS 2u
#define FM1CORE_FML_BANK_N 8u
#define FM1CORE_FML_BANK_MAGIC 0x424C4D46u      /* "FMLB" */
static uint32_t fm1core_fml_bank_addr(uint32_t b)
{
    return b == 0u ? FM1CORE_FML_BANK_AT : b < 4u ? FM1CORE_FML_BANK_HI_AT + (b - 1u) * FM1CORE_FML_BANK_SECTORS * 0x1000u
                                                  : FM1CORE_FML_BANK_LO_AT + (b - 4u) * FM1CORE_FML_BANK_SECTORS * 0x1000u;
}
static uint32_t settings_loaded_length;
static int settings_load(void *p, uint32_t n)   /* 0: loaded (a shorter record: an older build's, the rest untouched) */
{
    uint32_t h[3];
    settings_loaded_length = 0;
    if (n > 512u || fm1nor_read(FM1CORE_FML_SETTINGS_AT, h, sizeof h) || h[0] != FM1CORE_FML_SETTINGS_MAGIC)
        return -1;
    if (h[1] == 0u || h[1] > n)
        return -1;
    if (fm1core_dg_crc32(fm1nor_image + FM1CORE_FML_SETTINGS_AT + sizeof h, h[1]) != h[2])
        return -1;
    memcpy(p, fm1nor_image + FM1CORE_FML_SETTINGS_AT + sizeof h, h[1]);
    settings_loaded_length = h[1];
    return 0;
}
static int settings_save(const void *p, uint32_t n)
{
    uint32_t h[3] = {FM1CORE_FML_SETTINGS_MAGIC, n, 0};
    if (n > 512u)
        return -1;
    h[2] = fm1core_dg_crc32((const uint8_t *)p, n);
    if (fm1nor_erase(FM1CORE_FML_SETTINGS_AT))
        return -8;
    if (fm1nor_prog_span(FM1CORE_FML_SETTINGS_AT + sizeof h, p, n))
        return -8;
    return fm1nor_prog_span(FM1CORE_FML_SETTINGS_AT, h, sizeof h);   /* the header last */
}
static int bank_read(uint32_t b, void *p, uint32_t n)
{
    uint32_t h[3], at;
    if (b >= FM1CORE_FML_BANK_N || n > FM1CORE_FML_BANK_SECTORS * 0x1000u - 16u)
        return -1;
    at = fm1core_fml_bank_addr(b);
    if (fm1nor_read(at, h, sizeof h) || h[0] != FM1CORE_FML_BANK_MAGIC || h[1] != n)
        return -1;
    if (fm1core_dg_crc32(fm1nor_image + at + 16u, n) != h[2])
        return -1;
    memcpy(p, fm1nor_image + at + 16u, n);
    return 0;
}
static int bank_write(uint32_t b, const void *p, uint32_t n)
{
    uint32_t h[3] = {FM1CORE_FML_BANK_MAGIC, n, 0}, s, at;
    if (b >= FM1CORE_FML_BANK_N || n > FM1CORE_FML_BANK_SECTORS * 0x1000u - 16u)
        return -1;
    at = fm1core_fml_bank_addr(b);
    h[2] = fm1core_dg_crc32((const uint8_t *)p, n);
    for (s = 0; s < FM1CORE_FML_BANK_SECTORS; s++)
        if (fm1nor_erase(at + s * 0x1000u))
            return -8;
    if (fm1nor_prog_span(at + 16u, p, n))
        return -8;
    return fm1nor_prog_span(at, h, sizeof h);
}

/* MIDI in (the glue's fm1core_dg_midi_put fills it) and out; SysEx out (a whole F0..F7) through the glue */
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
static int sysex_send(const uint8_t *p, uint32_t n)
{
    fm1core_dg_sysex_out(p, n);
    return 0;
}

static int app_sysex(const uint8_t *p, uint32_t n);
static void app_audio(int32_t *out, uint32_t n);
static void app_main(void);
static void platform_poll(void) { fm1core_dg_poll(); }
