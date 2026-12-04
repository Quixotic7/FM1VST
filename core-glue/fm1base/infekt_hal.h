/* SPDX-License-Identifier: GPL-3.0-only */
/* InfeKt-FM1's HAL additions (core_infekt.c): what the author's fork of fm1-base and felucca-bsp (branch led-fade:
 * CHANGES-fm1-base.diff, CHANGES-felucca-bsp.diff in the release's tarball) reaches beyond fm1base_hal.h. Included by
 * core_infekt.c after fm1base_hal.h, before the firmware's sources.
 *
 *   fm1__fd, fm1_led_fade_set   felucca-bsp's fade group (fm1_input.h, local led-fade; plat_fm1.c plat_lights_fade):
 *                               a fourth level for some keys, chosen once a scan frame by two sigma-deltas. The host's
 *                               panel has the lit, mid and dim planes only: a fade at half of lit or more shows the
 *                               keys lit, below it in the glow (fm1core_ifk_fade_tick, every device ms)
 *   ble_sx_reply, ble_midi_sysex_send / _pump   radio.c's SysEx over Bluetooth (plat_sysex_send): no radio is built,
 *                               so no frame ever comes from Bluetooth and the reply flag stays 0 */
#pragma once

/* ---- the fade group */
#define FM1_LED_DIM_NS 1u                 /* (felucca-bsp's glow pulses; only their ratio to a frame matters there) */
#define FM1_LED_DIM_LO_NS 1u
#define FM1__BR_G(ns) ((uint32_t)(ns))   /* (the glow's share of a frame: unused here) */
#define fm1__br_sel fm1core_fb_dim_lo     /* (DIM LO chosen: fm1_led_dim_level) */
static struct {
    uint8_t on, nw;                       /* the group shows; plat_lights wrote a new picture under it */
    uint8_t lit[FM1P_NCOL], dim[FM1P_NCOL];   /* the picture under it (plat_lights' while on) */
    uint8_t k[FM1P_NCOL];                 /* the group's LEDs */
    uint32_t s;                           /* the lit share, /65536 */
} fm1__fd;
static void fm1core_ifk_fade_show(void)
{
    uint32_t c;
    for (c = 0; c < FM1P_NCOL; c++) {
        fm1_led[c] = (uint8_t)(fm1__fd.lit[c] | (fm1__fd.s >= 32768u ? fm1__fd.k[c] : 0u));
        fm1_led_dim[c] = (uint8_t)(fm1__fd.dim[c] | (fm1__fd.s < 32768u ? fm1__fd.k[c] : 0u));
    }
    fm1__fd.nw = 0;
}
static void fm1_led_fade_set(const uint8_t *g, uint32_t s, uint32_t glow)   /* g: the group (none, or s 0: off) */
{
    uint32_t c, any = 0;
    (void)glow;
    for (c = 0; c < FM1P_NCOL; c++)
        any |= g[c];
    if (!any || !s) {
        if (fm1__fd.on) {                 /* (off: the picture under it back) */
            fm1__fd.on = 0;
            for (c = 0; c < FM1P_NCOL; c++) {
                fm1_led[c] = fm1__fd.lit[c];
                fm1_led_dim[c] = fm1__fd.dim[c];
            }
        }
        return;
    }
    if (!fm1__fd.on)
        for (c = 0; c < FM1P_NCOL; c++) {
            fm1__fd.lit[c] = fm1_led[c];
            fm1__fd.dim[c] = fm1_led_dim[c];
        }
    for (c = 0; c < FM1P_NCOL; c++)
        fm1__fd.k[c] = g[c];
    fm1__fd.s = s;
    fm1__fd.on = 1;
    fm1core_ifk_fade_show();
}
static void fm1core_ifk_fade_tick(void)  /* (the scan's frame: a new picture under the group shown with it) */
{
    if (fm1__fd.on && fm1__fd.nw)
        fm1core_ifk_fade_show();
}

/* ---- SysEx over Bluetooth (radio.c): no radio here */
static uint8_t ble_sx_reply;
static int ble_midi_sysex_send(const uint8_t *f, uint32_t n)
{
    (void)f, (void)n;
    return -1;
}
static int ble_midi_sysex_pump(uint32_t ms)
{
    (void)ms;
    return 0;
}

/* ---- the flash part (unity.c: read at boot; plat_flash_id, plat_chip_uid) */
static uint32_t flash_jedec = 0x856014u;  /* the Puya P25Q80 (the host simulator's default, FM1_HOST_JEDEC) */
static uint8_t flash_uid[16];             /* the factory unique ID (the Bluetooth name's suffix): zeros here */

/* ---- main_fm1.c's render FIFO and midi_uart.c's counts (plat.h): the host renders each block when it falls due,
 * in simulated time (plat_glue.h), so the FIFO's depth (GLO > AUDIO > LATENCY) is kept and changes nothing; the TRS
 * jack's counts stay 0 (the host's MIDI comes as USB's) */
static int fm1core_ifk_fifo;
void plat_audio_fifo(int blocks) { fm1core_ifk_fifo = blocks < 0 ? 0 : blocks > 2 ? 2 : blocks; }
void plat_trs_stats(uint32_t c[4]) { c[0] = c[1] = c[2] = c[3] = 0; }
