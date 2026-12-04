/* SPDX-License-Identifier: GPL-3.0-only */
/* BAILE's fake FM-1 for the BAILE core (core_baile.c), in place of its tests/host.c (a program: script, WAV, main).
 * platform.c includes "../../tests/host.c" by a relative path under DINGHY_HOST, so core_baile.cmake maps that path to
 * this file with clang's -ivfsoverlay: the firmware tree stays unmodified. The shape is its tests/host.c, after KAWA's
 * and Dinghy's (zvenson), minus the script, with:
 *   - the panel the glue drives (core_baile.c fm1core_dg_hal_in): fm1_in, press and release edges, the note edges,
 *     the encoders; the LEDs per id (host_leds: 0 off, 1 glow, 2 lit)
 *   - the settings in platform.c's own sector at 0xFC000 ("BAIL", length, crc32, then the bytes) of common/nor.c's image
 *   - USB-MIDI in (the glue's queue) and out; platform_poll the coroutine's yield, then the app's own poll (MIDI in,
 *     the clock out), in the device's platform_poll's order
 * The projects and the user's samples are the app's own RAM arrays under DINGHY_HOST (kawa_edit.c host_flash,
 * kawa_sysex.c kw_flash): core_baile.c copies them to and from the image. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef APP_NAME
#define APP_NAME "BAILE"
#endif
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FS 44100u
#define HALF_FRAMES 256u
#define FM1_TICKS_PER_US 24u
#define RING_PUBLISH() ((void)0)
#define STORE_LO 0x00097000u                    /* (kawa.c's, set for the device build only) */
#define STORE_HI 0x000E0000u

static volatile uint32_t fm1_ms;
static struct { uint32_t notes, buttons; } fm1_in;
static uint32_t host_pressed, host_released, host_note_edges;
static int32_t host_enc[7];
static uint32_t fm1_ticks(void) { return fm1_ms * 24000u; }
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = host_pressed;
    *released = host_released;
    host_pressed = host_released = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void) { uint32_t e = host_note_edges; host_note_edges = 0; return e; }
static int32_t fm1_enc_take(uint32_t e) { int32_t d = host_enc[e % 7u]; host_enc[e % 7u] = 0; return d; }
static uint8_t host_led_state[41];
static void host_leds(const uint8_t *w) { memcpy(host_led_state, w, 41); }
static unsigned str_len(const char *s) { return (unsigned)strlen(s); }

/* the screen: 240 x 240 RGB565, as the ST7789 gets it (byte-swapped) */
static uint16_t fb[240 * 240];
static void lcd_sync(void) {}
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

/* the settings: platform.c's sector, [magic "BAIL"][length][crc32] then the bytes, the header written last */
#define FM1CORE_BA_SETTINGS_AT 0x000FC000u
#define FM1CORE_BA_MAGIC 0x4C494142u
static int settings_load(void *p, uint32_t n)
{
    uint8_t buf[256];
    uint32_t h[3];
    if (n > sizeof buf || fm1nor_read(FM1CORE_BA_SETTINGS_AT, h, sizeof h) || h[0] != FM1CORE_BA_MAGIC || h[1] != n)
        return -1;
    if (fm1nor_read(FM1CORE_BA_SETTINGS_AT + sizeof h, buf, n) || fm1core_dg_crc32(buf, n) != h[2])
        return -1;
    memcpy(p, buf, n);
    return 0;
}
static int settings_save(const void *p, uint32_t n)
{
    uint32_t h[3] = {FM1CORE_BA_MAGIC, n, 0};
    if (n > 256u)
        return -1;
    h[2] = fm1core_dg_crc32((const uint8_t *)p, n);
    if (fm1nor_erase(FM1CORE_BA_SETTINGS_AT) || fm1nor_prog_span(FM1CORE_BA_SETTINGS_AT + sizeof h, p, n))
        return -8;
    return fm1nor_prog_span(FM1CORE_BA_SETTINGS_AT, h, sizeof h);
}

/* MIDI in (the glue's fm1core_dg_midi_put fills it) and out */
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
static int app_sysex(const uint8_t *p, uint32_t n);
static void app_poll(void);
static void platform_poll(void)
{
    fm1core_dg_poll();                          /* (the next device millisecond: input and SysEx delivered) */
    app_poll();
}
