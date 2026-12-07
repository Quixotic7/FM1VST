/* SPDX-License-Identifier: GPL-3.0-only */
/* zp12 core: the SPI NOR driver API of firmware/hal/fm1_flash.h (as the simulator's sim/hal/fm1_flash.h gives it,
 * the same windows and checks) on the core's NOR image, common/nor.c: an erase sets a 4 KiB sector to 0xFF and
 * stalls the audio for its time (the device's interrupts-off window), a program clears bits inside one 256-byte page,
 * every change is counted and written through to the flash file. Found first on the include path
 * (core_zp12.cmake), ahead of sim/hal.
 *
 * As in the simulator, this header comes after usb.c in zp12.c's includes and cuts the USB device off from here on
 * (usb.c's register paths never run); the glue (core_zp12.c) moves USB-MIDI packets in and out of usb.c's own rings
 * and SysEx frame (midi_in_event, midi_out_q, sx_out_q). */
#pragma once
#include <stdint.h>
#include "fm1_xip.h"
#include "nor.h"
#define FL_XIP(off)     FM1_XIP(off)
#define FL_DATA_LO      0x00097000u
#define FL_DATA_HI      0x000E0000u
#define FL_GLOB_LO      0x000FC000u
#define FL_GLOB_HI      0x000FF000u
#define FL_OTA_LO       0x000E0000u
#define FL_OTA_HI       0x000E5000u
#define FL_IN(off, n, lo, hi) ((uint32_t)(off) >= (lo) && (uint32_t)(off) <= (hi) && \
                               (uint32_t)(n) <= (hi) - (uint32_t)(off))
#define FL_STORE_OK(off, n) (FL_IN(off, n, FL_DATA_LO, FL_DATA_HI) || FL_IN(off, n, FL_GLOB_LO, FL_GLOB_HI))
#ifndef FL_RANGE_OK
#define FL_RANGE_OK(off, n) (FL_STORE_OK(off, n) || FL_IN(off, n, FL_OTA_LO, FL_OTA_HI))
#endif
#define FL_FAR(fn) (fn)
#define FL_JEDEC_OK(id) ((id) == 0x856014u || (id) == 0xB36014u)
static uint32_t fl_jedec_ram(void) { return 0x856014u; }
static uint32_t fl_status_ram(void) { return 0; }
static int fl_erase4k_ram(uint32_t off, uint32_t *took_us)
{
    if (!FL_RANGE_OK(off, 0x1000u) || (off & 0xFFFu))
        return -1;
    *took_us = 45000u;
    return fm1nor_erase(off) ? -1 : 0;
}
static int fl_prog_ram(uint32_t off, const uint8_t *src, uint32_t n, uint32_t *took_us)
{
    if (!FL_RANGE_OK(off, n) || n == 0 || n > 256u || ((off & 0xFFu) + n) > 256u)
        return -1;
    *took_us = 700u;
    return fm1nor_prog(off, src, n) ? -1 : 0;
}
static int fl_read_ram(uint32_t off, uint8_t *dst, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) dst[i] = fm1nor_image[(off + i) & 0xFFFFFu];
    return 0;
}
static void fl_plain_window_init(void) {}
static inline uint32_t irq_save(void) { return 0; }
static inline void irq_restore(uint32_t f) { (void)f; }
static int fl_erase4k(uint32_t off, uint32_t *took_us) { return fl_erase4k_ram(off, took_us); }
static int fl_write(uint32_t off, const uint8_t *src_ram, uint32_t n)
{
    uint32_t took;
    while (n) {
        uint32_t chunk = 256u - (off & 0xFFu);
        int rc;
        if (chunk > n) chunk = n;
        if ((rc = fl_prog_ram(off, src_ram, chunk, &took)) != 0) return rc;
        off += chunk; src_ram += chunk; n -= chunk;
    }
    return 0;
}
static int fl_verify_xip(uint32_t off, const uint8_t *ref, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) if (fm1nor_image[off + i] != ref[i]) return -(int)(i + 1);
    return 0;
}

/* no USB device: the glue moves the packets (see the top) */
#define usb_start() ((void)0)
#define usb_retry(t) ((void)(t))
#define usb_poll() ((void)0)
#define usb_detach() ((void)0)
