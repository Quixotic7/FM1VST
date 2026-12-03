/* SPDX-License-Identifier: GPL-3.0-only */
/* The fm1-base family's HAL (core-glue/fm1base/README.md): what Charles Vestal's fm1-base platform (base/device:
 * unity.c, plat_fm1.c, panel.c, storage.c, radio_none.c) takes from felucca-bsp, on the host. It is the plat family's
 * HAL half (core-glue/plat/plat_hal.h: time, the debounced matrix, the encoders, the LED planes, the LCD, usb.c's MIDI
 * rings, storage.c's flash hooks on core-glue/common/nor.c) plus what fm1-base's plat_fm1.c reaches beyond it:
 *   fm1_led_dim_level   the glow's two strengths (DIM LO / DIM HI)
 *   fm1_irq_off / on    plat_lock (the 1 kHz tick's lock: one thread here)
 *   fm1_an, fm1_adc_*   the analog rows (plat_sense: the keys' readings; the converter is the scan's then)
 *   FL_IN, FL_XIP       the data area read in place (plat_data: the NOR image itself)
 *   ota_wire_send       a SysEx frame out (plat_sysex_send): with FM1CORE_PL_SX the managers' transport
 *                       (core-glue/plat/plat_sx.h, common/sysex_ota.h), else no SysEx path: dropped
 * Included by an fm1-base core's unit after fm1core.h, nor.h, ticks.h and panel.h, before the firmware's sources. */
#pragma once
#include "../plat/plat_hal.h"

static uint8_t fm1core_fb_dim_lo;                 /* the glow: 1 DIM LO, 0 DIM HI (fm1_led_dim_level) */
static void fm1_led_dim_level(uint32_t lo) { fm1core_fb_dim_lo = (uint8_t)(lo != 0); }
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}

/* the analog rows: plat_sense(1) hands the converter to the scan (fm1_an.con), which the host's key readings stand
 * in for (lib/touch.c app_host_key / app_host_tick, as the fm1-base host simulator feeds them) */
#define FM1_ADC_CON(a, b) ((uint16_t)(((a) << 8) | (b) | 0x8000u))
#define FM1_ADC_MASTER 0
static struct {
    volatile uint16_t con, pend, master, drive, probe;
} fm1_an;
static int32_t fm1core_fb_master_adc = 512;      /* the pot as the converter reads it (the glue's MASTER) */
static int32_t fm1_adc_read(int ch) { return ch == FM1_ADC_MASTER ? fm1core_fb_master_adc : -1; }

/* the data area (0x97000..0xDFFFF), read in place: the NOR image is the flash the XIP window shows */
#define FL_IN(off, n, lo, hi) ((uint32_t)(off) >= (uint32_t)(lo) && (uint32_t)(off) + (uint32_t)(n) <= (uint32_t)(hi))
#define FL_XIP(off) ((const uint8_t *)fm1nor_image + (uint32_t)(off))
#if defined FM1CORE_PL_SX && FM1CORE_PL_SX
static int ota_wire_send(const uint8_t *p, uint32_t n);   /* (the managers' transport: common/sysex_ota.h, later) */
#else
static int ota_wire_send(const uint8_t *p, uint32_t n)
{
    (void)p;
    (void)n;
    return -1;
}
#endif

/* ---- what a newer fm1-base (LOOM-8's, 71128a3) reaches beyond the HAL above; unused by AMB-1's (15dff6d) ---- */
/* felucca-bsp's steady mid level (fm1_input.h fm1_led_mid: lit one scan frame in FM1_LED_MID_N; plat_lights_mid):
 * a third plane, between lit and the glow (plat_glue.h FM1CORE_PL_MID_PLANE) */
static uint8_t fm1_led_mid[FM1P_NCOL];
/* usb.c's out ring: its room (0: no host; a host is always there) and the connection's number (one, never again) */
static uint32_t midi_out_room(void) { return MQ - (fm1core_pl_mo_w - fm1core_pl_mo_r); }
static uint32_t midi_out_link(void) { return 1u; }
/* the data area's two more windows (felucca-bsp fm1_flash.h; plat.h checks them against its own) */
/* (felucca-bsp fm1_flash_policy.h: the app area's end, 0x93000 unless a glue passes its firmware's fm1.toml app_end as
 * FL_APP_END with FM1B_APP_END, as LOOM-8 0.22 does; XDATA0 and the data area follow it as there) */
#ifndef FL_APP_END
#define FL_APP_END 0x00093000u
#endif
#define FL_XDATA0_LO (FL_APP_END < 0x00097000u ? FL_APP_END : 0x00097000u)
#define FL_XDATA0_HI 0x00097000u
#define FL_XDATA1_LO 0x000E7000u
#define FL_XDATA1_HI 0x000FC000u
#define FL_AUTO_LO 0x000E5000u
#define FL_AUTO_HI 0x000E7000u
/* plat_data_erase / plat_data_write (a user sample bank): felucca-bsp's RAM driver on the NOR image (an erase stalls
 * the audio there, as audio_silence does on the device) */
static void audio_silence(void) {}
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    *took = 0;
    return fm1nor_erase(off);
}
static int fl_write(uint32_t off, const void *p, uint32_t n) { return fm1nor_prog_span(off, p, n); }
/* the screen mirror (FM1B_MIRROR, device/mirror.c) is not built: unity.c's stand-ins for it */
static uint32_t mirror_in_buttons(void) { return 0; }
static uint32_t mirror_in_keys(void) { return 0; }
static int32_t mirror_in_enc(int role) { (void)role; return 0; }
static uint32_t mirror_in_master(uint32_t pot) { return pot; }
static void mirror_enc(int role, int32_t n) { (void)role, (void)n; }
#if defined FM1CORE_FB_MIRROR_DIM && FM1CORE_FB_MIRROR_DIM
/* fm1-base 9bca715 on (AMB-1 1.3.1, CTL-1 1.0.1): the mirror's view has the glow's LEDs too and the mid plane
 * (plat_lights, plat_lights_mid) */
static void mirror_leds(uint32_t buttons, uint32_t keys, uint32_t dim_buttons, uint32_t dim_keys)
{
    (void)buttons, (void)keys, (void)dim_buttons, (void)dim_keys;
}
static void mirror_mid(uint32_t buttons, uint32_t keys) { (void)buttons, (void)keys; }
#else
static void mirror_leds(uint32_t buttons, uint32_t keys) { (void)buttons, (void)keys; }
#endif

/* ---- what fm1-base 9bca715 (AMB-1 1.3.1, CTL-1 1.0.1) reaches beyond the above ---- */
/* felucca-bsp's fm1_irq.h fm1_icfg (plat_lock.c: the lock nests on icfg bit 9, the global enable): the main loop's
 * view, interrupts on (fm1_irq_off / on do nothing here: one thread) */
static uint32_t fm1_icfg(void) { return 0x200u; }
/* felucca-bsp's fm1_sys.h fm1_cnum (plat_core: which core runs the caller): the first, the only one here */
static uint32_t fm1_cnum(void) { return 0u; }

/* ---- what fm1-base 3039770 (A22 0.7.2) reaches beyond the above; unused by the older ones ---- */
/* felucca-bsp's fm1_flash_policy.h: the app area's end (no fm1.toml app_end: no bigger slot) and the data area's start
 * (plat.h checks them against its own) */
#define FL_DATA_LO (FL_APP_END > 0x00097000u ? FL_APP_END : 0x00097000u)   /* (FL_APP_END: above, with XDATA0) */
/* app.h FM1B_ERASE_SLICED 1: main_fm1.c's data_erase (felucca-bsp fl_erase4k_sliced: windows of about 1 ms, the sound
 * on between them) is one erase of the NOR image; none ever held the sound (unity.c flash_held: plat_flash_held 0).
 * The sound goes on through one: its core calls fm1nor_set_stall_ms(0) (core_a22.c) */
static uint32_t flash_held;
static int data_erase(uint32_t off) { return fm1nor_erase(off); }
