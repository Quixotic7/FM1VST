/* SPDX-License-Identifier: GPL-3.0-only */
/* The firmware the Bigorna core runs: the ONE include list (included once, by bigorna_fw.c), from the unmodified
 * submodule cores/bigorna. It follows the firmware's own unity unit, firmware/src/fw.c, in its order and with its
 * settings, the device's HAL headers (firmware/hal/fm1_*.h) replaced by bigorna_hal.h and bigorna_hal/fm1_flash.h, as
 * core-glue/tonitor/tonitor_firmware.h does for Tonitor, Bigorna's parent. What is built out (it needs the hardware),
 * and why:
 *   lcd.c         the ST7789's SPI driver: bigorna_hal.h's lcd_fill / lcd_blit write the panel's RAM instead
 *   midi_uart.c   the TRS jack's UART1 + DMA: MIDI comes in over "USB" (the core's midi_in)
 *   FELUCCA_UAC   0: usb.c's USB audio out (master + six tracks) feeds the computer over the cable; a core's audio is
 *                 its output
 *   TELEMETRY     0 (fw.c's default: a diagnostic build's SysEx reports)
 * usb.c IS built, with FELUCCA_OTA 1 as fw.c builds it: its MIDI rings, its SysEx assembly (the UBOOT key, the
 * update's start, the one frame it keeps for the main loop) and its SysEx reply ring are the firmware's own, the
 * core's midi_in / midi_out_take take the place of its EP1 (usb_poll, the SIE, is never run). ota.c (the installer's
 * identity) and backup.c (the backup page) answer on them, as on the device.
 * main.c IS built: its audio ISR (fm1_alnk0_irq), audio_init, the flash hooks (st_read, fl_erase4k_quiet, the
 * projects' and ota.c's), splash are called verbatim; fm1_cstart (the reset entry), TIMER5's ISR and fm1_main (the
 * boot and the main loop, which never return) are compiled and never run: bigorna_fw.c is their twin on the ABI's
 * clock. */
#include <stddef.h>
#include <stdint.h>
#include "nor.h"                                   /* (core-glue/common) the flash image */
#include "coro.h"                                  /* the main loop's coroutine (the waits yield on it) */
#include "ticks.h"

/* ---- fw.c's settings ---- */
#ifndef FW_ID
#define FW_ID "FM-1_8059"                          /* the package identity (tools/build.py sets it: core_bigorna.cmake) */
#endif
#ifndef FW_VERSION
#define FW_VERSION "BUILD 59"
#endif
#define FW_NAME "BIGORNA"
#define FELUCCA_ID FW_ID
#define TELEMETRY 0
#define FELUCCA_OTA 1
#define FELUCCA_OTA_DRYRUN 0
#define FELUCCA_CDC 0
#define FELUCCA_UAC 0                              /* (fw.c: 1; see above) */
#define UAC_NBLK 8u
#define UAC_NMAX 6u
#define FELUCCA_UAC_48K 0
#define HALF_FRAMES 256u
#define FM1_CORE1 1

#define NELEM(a) (sizeof(a) / sizeof((a)[0]))
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
static volatile uint32_t fm1_ms;                   /* milliseconds since boot (TIMER5; here the ABI's tick) */

/* ------------------------------------------------------------- the HAL --- */
#include "bigorna_hal.h"                           /* fm1_time.h .. fm1_lcd_hw.h (this folder) */
#define RAMTAB                                     /* (fw.c: the .data section; one memory here) */
#include "fw_tables.h"
#include "bootguard.h"
bootguard_t bootguard;                             /* (.noinit on the device: the core's boot_options sets it) */

/* libc.c is the device's (freestanding): its memset / memcpy / memcmp / memmove kept off the host's */
#define memset bigorna_memset
#define memcpy bigorna_memcpy
#define memcmp bigorna_memcmp
#define memmove bigorna_memmove
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#undef memmove

/* ------------------------------------------------------- fw.c's order --- */
#include "dsp.h"
#include "speech.c"
#include "gfx.c"
#include "sound.h"
#include "voice.c"
#include "osc.c"
#include "fmt.c"
#include "fmd.c"
#include "wav.c"
#include "fx.c"
#include "mangle.c"
#include "usb.c"
#include "midi.c"
#include "tracks.c"
#include "params.c"
#include "gen.c"
#include "ui.c"
#include "projects.c"
#include "setup.c"
#include "backup.c"
#include "phrase.c"
#include "logo.c"

/* main.c's two external functions that would run the device (the TIMER5 ISR, the reset entry) are made static and
 * unused, so the compiler drops them and what only they reach (fm1_main, recovery_main, usb_start / usb_poll and
 * the USB registers); fm1_alnk0_irq and the rest stay callable */
#define fm1_timer5_irq fm1core_bg_t5_unused(void); static void fm1core_bg_t5
#define fm1_cstart fm1core_bg_cstart_unused(void); static void fm1core_bg_cstart
#include "main.c"
#undef fm1_timer5_irq
#undef fm1_cstart
