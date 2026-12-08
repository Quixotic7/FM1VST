/* SPDX-License-Identifier: GPL-3.0-only */
/* What Jangada's HAL (cores/jangada/firmware/hal) gives its firmware beyond what the SLOOP family's sloop_hal.h
 * stands in for: included right after sloop_hal.h by jangada_firmware.h. Every name is the device HAL's own.
 *   - the second core's state (fm1_cpu1.h): fm1_c1_failed (never set: the inline jobs do not misread a mailbox),
 *     the wait counters, the stack read the menu shows;
 *   - the supplies (fm1_sys.h): menu 2ND CORE BOOST raises SYSVDD for core 1 on the device; nothing here;
 *   - fm1_delay_us (fm1_time.h): simulated time does not move inside a call;
 *   - LEDs (fm1_input.h): the breathing LEDs (fm1_led_breath: dark up to ~60 % of lit and back, ~1.1 s a cycle),
 *     turned into a level by core_jangada.c's output;
 *   - the flash (fm1_flash.h): fl_erase4k for editor.c's user sample slots, on common/nor.c (an erase stalls the
 *     audio for its time, as the device's interrupts-off window). */
#pragma once

#define FM1_SYSVDD_DUAL 15u                        /* (fm1_sys.h: 1.38 V) */
static void fm1_core_supply(uint32_t s, int irq)
{
    (void)s;
    (void)irq;
}
static void fm1_delay_us(uint32_t us) { (void)us; }
static uint8_t fm1_c1_failed;                      /* (fm1_cpu1.h) held for this session: never here */
static uint32_t fm1_c1_wait_max, fm1_c1_timeouts;
static uint32_t fm1_cpu1_stack_used(void) { return 0; }
static uint8_t fm1_led_breath[FM1_NCOL];          /* (fm1_input.h) breathing: same layout as fm1_led */
#define FM1_BREATH_FRAMES 1100u                    /* (a cycle in ms here: the device's ~1.1 s) */
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    *took = 0;
    return fm1nor_erase(off);
}
