/* SPDX-License-Identifier: GPL-3.0-only */
/* The firmware the Jangada core runs: the ONE include list (included once, by jangada_fw.c), from the unmodified
 * submodule cores/jangada. Jangada is a Felucca 1.0.x fork that carries much of SLOOP 2.2..2.5 (the layers, the
 * punch-in effects, the master bus, the autosave, the second core after X0X), so the SLOOP family's glue fits it:
 * this file is sloop_firmware.h's twin for Jangada's own unity unit, firmware/src/felucca.c, in its order, with the
 * device's HAL headers (firmware/hal/fm1_*.h) replaced by the family's sloop_hal.h (unchanged, read only) plus
 * jangada_hal.h (what Jangada's HAL has beyond SLOOP's), as the firmware's own host builds replace them
 * (tests/hostsim.c, tests/c1_host.h).
 * Built out (they need the hardware), as in the SLOOP cores: FELUCCA_OTA (usb.c's SysEx plumbing, the M-UPGRADE
 * update session and recovery.c; editor.c, the web editor's SysEx, and ota.c's identity are built on the glue's
 * transport instead: sloop_sx.h), FELUCCA_CDC (console.c), FELUCCA_UAC (USB audio in), FELUCCA_UART (the TRS jack).
 * lcd.c (the SPI driver) is replaced by sloop_hal.h's lcd_fill / lcd_blit. main.c IS built: its felucca_init and
 * master_boot are called verbatim; fm1_main / fm1_cstart / the TIMER5 ISR are compiled and never run (jangada_fw.c
 * is their loop, on the ABI's clock). The second core: fm1_cpu1_run hands a job over, fm1_cpu1_wait runs it inline
 * (sloop_hal.h), as tests/c1_host.h does with one core. */
#include <stddef.h>
#include <stdint.h>
#include "nor.h"                                   /* (core-glue/common) the image the XIP window reads */

#define FM1CORE_SL_SLOOP 1                         /* (sloop_hal.h's variants: Jangada is none of them) */
#define FM1CORE_SL_DX 2
#define FM1CORE_SL_ORBIT 3
#define FM1CORE_SL_NMS 4
#define FM1CORE_SL_KARMA 5
#define FM1CORE_SL_JANGADA 6
#define FM1CORE_SL_FW FM1CORE_SL_JANGADA
#define FM1CORE_SL_C1_BAR 1                        /* (sloop_hal.h: fm1_cpu1_halt, fm1_c1_mb for main.c / console.c) */

/* ------------------------------------------------------------- the HAL --- */
#define __attribute__(x)                           /* (.pool / .noinit / .lowram sections, alignment: the host) */
#include "felucca_tables.h"
#define memset felucca_memset                      /* libc.c is the device's (freestanding): kept off the host's */
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#include "sloop_hal.h"
#include "jangada_hal.h"
#ifndef FELUCCA_CPU2
#define FELUCCA_CPU2 1                             /* (felucca.c: the second core at power-on) */
#endif
#include "gfx.c"
#include "core.h"

/* ------------------------------------------------------------ the sound --- */
#include "engines.c"
#include "mod.c"
#include "drums.c"
#include "params.c"
#include "voice.c"
#include "slicer.c"
#define FELUCCA_UAC 0
#define C1_ON() fm1_c1_on
#define C1_RUN(fn, arg) fm1_cpu1_run(fn, arg)
#define C1_WAIT() fm1_cpu1_wait()
#include "fx.c"
#define FELUCCA_OTA 0
#define FELUCCA_OTA_DRYRUN 0
#define FELUCCA_CDC 0
#define FELUCCA_UAC_TONE 0
#define FELUCCA_DX7 1                              /* (usb.c dx_byte: DX7 SysEx into the FM6 engine, fm6_sysex.c) */
#include "usb.c"
#define FELUCCA_UART 0                             /* (TRS MIDI: the UART is hardware; MIDI comes in over "USB") */
#include "seq.c"
#include "audio.c"
#include "panel.c"
#include "ui.c"
#include "icons.c"
#include "ui_draw.c"
#include "ui_menu.c"
#include "ui_input.c"

/* --------------------------------------------- storage, presets, projects --- */
#define FELUCCA_FLASH 1
static void audio_silence(void) {}                 /* (felucca.c: the DMA buffer zeroed for an erase; nor.c's stall
                                                    * gives the same silence here) */
#include "storage.c"
#include "upreset.c"
#include "project.c"
#include "fm6_bank.c"
#include "sloop_sx.h"                              /* ota.c (the identity) and editor.c, where felucca.c has them */
#include "fm6_sysex.c"
/* main.c's two external functions (the TIMER5 ISR, the reset entry) would be emitted and pull in the device's USB
 * and boot code (inline asm): made static and unused, so the compiler drops them; felucca_init stays callable */
#define fm1_timer5_irq fm1core_sl_t5_unused(void); static void fm1core_sl_t5
#define fm1_cstart fm1core_sl_cstart_unused(void); static void fm1core_sl_cstart
#include "main.c"
#undef fm1_timer5_irq
#undef fm1_cstart
#undef __attribute__
