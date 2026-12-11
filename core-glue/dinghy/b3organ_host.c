/* SPDX-License-Identifier: GPL-3.0-only */
/* B3 ORGAN's fake FM-1 for the b3organ core (core_b3organ.c), in place of its tests/host.c. platform.c includes
 * "../../tests/host.c" under DINGHY_HOST (and nothing else of the device: its host branch is that file alone); that
 * file is a program (a script, a WAV, PPM files, main(), exit at its end), so core_b3organ.cmake maps the path to
 * this file with clang's -ivfsoverlay: the firmware tree stays unmodified.
 *
 * The shape is the organ's own tests/host.c (R-Jeb, on Dinghy's by zvenson), the FM-1 board (BOARD_SMK37 0), minus
 * its script, files and main(), with:
 *   - the panel the glue drives (core_b3organ.c fm1core_dg_hal_in): fm1_in, press and release edges, the encoders.
 *     On the FM-1 the organ lights no LED (fm1_led_key is the SMK-37's only; its host's is a no-op, as here)
 *   - the flash as on the device (platform.c's device branch) over common/nor.c's image: settings_load / _save (the
 *     sound now, up to 256 bytes, at SETTINGS_AT 0xFC000) and data_load / _save (the 16 user programs, up to 1 KiB, at
 *     DATA_AT 0xFD000), each one 4 KiB sector in platform.c's record format ([magic "DNGY"][length][crc32] then the
 *     bytes, the header written last), so a unit's dump boots here and the other way round
 *   - the app's own SysEx (the web editor's F0 7D 42 33 ..): sysex_get hands the app the frame the glue put in the
 *     mailbox (core_b3organ.c: frames that start with 7D, as platform.c's sysex_get takes them; the rest go to ota.c),
 *     sysex_done frees it, sysex_send (whole F0 .. F7 messages) goes out as USB-MIDI SysEx packets
 *   - USB-MIDI in (midi_get, from the glue's queue) and out (midi_send)
 *   - the battery: 4 bars, as the host's default (HOST_BATT)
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
#define FM1_NENC 7u
static struct { uint32_t notes, buttons; } fm1_in;
static void fm1_led_key(uint32_t id, int on) { (void)id; (void)on; }
static uint32_t host_edges, host_rel;
static uint32_t fm1_input_edges(uint32_t *released) { uint32_t b = host_edges; host_edges = 0; *released = host_rel; host_rel = 0; return b; }
static uint32_t fm1_input_note_edges(void) { return 0; }   /* (fm1_in.notes is the glue's) */
static int32_t host_enc[8];
static int32_t fm1_enc_take(uint32_t e) { int32_t d = host_enc[e & 7u]; host_enc[e & 7u] = 0; return d; }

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
#define CV_MAX (240u * 64u)                   /* as the firmware (platform.c): what the canvas holds */
#endif
#include "gfx.c"

/* storage: platform.c's blob_load / blob_save over the NOR image, at its FM-1 offsets */
#define FM1CORE_B3_SETTINGS_AT 0x000FC000u     /* platform.c SETTINGS_AT (FM-1) */
#define FM1CORE_B3_DATA_AT 0x000FD000u         /* platform.c DATA_AT (FM-1) */
#define FM1CORE_B3_MAGIC 0x59474E44u           /* platform.c SETTINGS_MAGIC "DNGY" */
static int fm1core_b3_load(uint32_t at, void *p, uint32_t n)   /* 0: loaded; else p is untouched */
{
    uint32_t h[3];
    if (n > 4096u - sizeof h || fm1nor_read(at, h, sizeof h) || h[0] != FM1CORE_B3_MAGIC || h[1] != n)
        return -1;
    if (fm1core_dg_crc32(fm1nor_image + at + sizeof h, n) != h[2])
        return -1;
    memcpy(p, fm1nor_image + at + sizeof h, n);
    return 0;
}
static int fm1core_b3_save(uint32_t at, const void *p, uint32_t n)
{
    uint32_t h[3] = {FM1CORE_B3_MAGIC, n, 0};
    if (n > 4096u - sizeof h)
        return -1;
    h[2] = fm1core_dg_crc32((const uint8_t *)p, n);
    if (fm1nor_erase(at))
        return -8;
    if (fm1nor_prog_span(at + sizeof h, p, n))
        return -8;
    return fm1nor_prog_span(at, h, sizeof h);   /* the header last: a cut save stays invalid */
}
static int settings_load(void *p, uint32_t n) { return n > 256u ? -1 : fm1core_b3_load(FM1CORE_B3_SETTINGS_AT, p, n); }
static int settings_save(const void *p, uint32_t n) { return n > 256u ? -1 : fm1core_b3_save(FM1CORE_B3_SETTINGS_AT, p, n); }
static int data_load(void *p, uint32_t n) { return n > 1024u ? -1 : fm1core_b3_load(FM1CORE_B3_DATA_AT, p, n); }
static int data_save(const void *p, uint32_t n) { return n > 1024u ? -1 : fm1core_b3_save(FM1CORE_B3_DATA_AT, p, n); }

/* SysEx: the app's frame (the bytes between F0 and F7, from 7D) waits in the mailbox until sysex_done */
static uint8_t host_sx[640];
static uint32_t host_sx_n, host_sx_ready;
static int sysex_get(const uint8_t **p, uint32_t *n) { if (!host_sx_ready) return 0; *p = host_sx; *n = host_sx_n; return 1; }
static void sysex_done(void) { host_sx_ready = 0; }
static int sysex_send(const uint8_t *p, uint32_t n) { fm1core_dg_sysex_out(p, n); return 0; }   /* (whole F0 .. F7) */

/* MIDI in (the glue's fm1core_dg_midi_put fills it: USB) and out */
static uint8_t mq[64][3];
static uint32_t mq_w, mq_r;
static volatile uint8_t midi_in_overflow;       /* (usb.c's on the device) */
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

static uint32_t battery_state(void) { return 4u; }   /* (the host's HOST_BATT default: four bars) */
static void platform_poll(void) { fm1core_dg_poll(); }
