/* SPDX-License-Identifier: GPL-3.0-only */
/* RUPTURE (https://github.com/SikkenWorks/RUPTURE, the pinned submodule cores/RUPTURE): the core unit. RUPTURE is a
 * native FM-1 application (vendor/etch-v1.88-source/firmware/fm1-native: bringup.c and the units build.py links
 * with it) on Felucca's HAL, with no emulator of its own. This unit is bringup.c (its reset entry, its main loop,
 * the UI, usb.c, ota.c, the store's flash side, the audio ISR: one translation unit on the device too) over
 * sikken_hal.h and hal/fm1_flash.h (the core's VFS overlay reads them in the place of the device's hal/fm1_*.h,
 * sikken.cmake), and the glue that translates to and from the ABI's panel (core-api/fm1core.h). The DSP and the
 * codecs (audio_core.c, native_fx.c, .. 15 units) are their own units (core_rupture.cmake EXTRA_SOURCES), as build.py
 * builds them.
 *
 * THE FIRMWARE RUNS ON A COROUTINE (core-glue/common/coro.h): fm1_cstart, the device's reset entry, from its first
 * line (its boot: the splash, the store, the project; then the main loop, which never returns). It yields where the
 * device waits for its interrupts (sikken_hal.h: fm1_wdt_feed, fm1_delay_ms) and is resumed once per device ms by
 * frame() / idle(). What runs in its place:
 *   TIMER5 (fm1_timer5_irq: the input scan, etch_ms, usb_poll)   tick(ms): etch_ms / fm1_ms = the device ms, the
 *            panel's keys, buttons and encoder detents into fm1_in, debounced as below; USB is configured
 *   ALNK0 (fm1_alnk0_irq)    audio(): once per 128-frame block, its DMA half (Q15 << 7) out as s16
 *   EP1 (usb_poll's MIDI)    midi_in: usb.c midi_in_event (the MIDI ring, the SysEx frame ota.c answers);
 *                            midi_out_take: usb.c's SysEx reply ring first, then its MIDI out ring
 * KEY PRESSURE (2.1.0: GLO > KEY PRESSURE, off by default): rupture_touch_adc.h is the firmware's, its registers the
 * ones below. Its two halves run where TIMER5 runs them (fm1core_ru_timer5: ten scan ticks per ms, a column each);
 * a conversion is ready at the next one. While PRESS is on, MASTER and the battery come from there too.
 * SAVING (2.1.0): the firmware fades out, waits (50 ms at most) until its ISR has filled both DMA halves with zeros, and
 * only then reads or writes the flash. The NOR's erase stall is off (SIKKEN_STALL_MS 0): its silent blocks skip the
 * ISR, so a second access behind an erase timed out there, which stops the audio until HOME + PLAY.
 * Input: the main loop reads the buttons every 25 ms (bringup.c: their level, its own edges) and the audio ISR the
 * keys every block, so a press is held at least FM1CORE_SK_HOLD_MS here (a tap shorter than the main loop's poll
 * would be lost; a finger is never that short). MASTER: the pot, 0..1023.
 * Output: the LEDs as levels (fm1_led lit, fm1_led_mid MID, fm1_led_dim DIM; the first wins), the LCD (lcd.c's
 * window writes decoded, sikken_hal.h).
 * Not here (the hardware): USB audio (ETCH_NATIVE_UAC 0: the device's --usb-audio-48k feeds the computer, a core's
 * audio is its output), the TRS jack, the update session (usb.ota_req: M-UPGRADE's F0 22 24 35 7F F7) and the USB
 * UBOOT key (usb.uboot_req: F0 22 24 35 7D F7): both are dropped as they arrive, the core plays on
 * (core-glue/common/README.md, sysex). OCT- + OCT+ held 5 s (UBOOT), OCT- held at power-on, a second failed boot in
 * a row (the boot guard: boot_options): exit 3, the core halts. */
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) */
#include "version.h"
#include "exit.h"
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

/* ---- what the device's linker script gives fm1_cstart: its copy loops (.bss, .pool, .data, .ram_text) run over
 * nothing here (a core's RAM is fresh, its data initialised, at each power-on) ---- */
static uint32_t fm1core_sk_lnk[1];
#define _bss_start fm1core_sk_lnk
#define _bss_end fm1core_sk_lnk
#define _pool_start fm1core_sk_lnk
#define _pool_end fm1core_sk_lnk
#define _data_load fm1core_sk_lnk
#define _data_start fm1core_sk_lnk
#define _data_end fm1core_sk_lnk
#define _rt_load fm1core_sk_lnk
#define _rt_start fm1core_sk_lnk
#define _rt_end fm1core_sk_lnk

/* ---- rupture_touch_adc.h's registers: PA7 / PA8's pin controls (written only), the SARADC's and the analog switch's,
 * and the key scan's column and LED lines (the sampled key's LED is dark for one 100 us column: not drawn) ---- */
enum { FM1_PA, FM1_DIR = 0, FM1_OUT, FM1_HD0, FM1_HD, FM1CORE_RU_NPR };
static uint32_t fm1core_ru_pa[FM1CORE_RU_NPR], fm1core_ru_adc_con, fm1core_ru_adc_res, fm1core_ru_wla_con0;
static uint8_t fm1__tick_col;
#define FM1_PR(port, reg) (fm1core_ru_pa[(port) + (reg)])
#define FM1_ADC_CON fm1core_ru_adc_con
#define FM1_ADC_RES fm1core_ru_adc_res
#define FM1_WLA_CON0 fm1core_ru_wla_con0
#define FM1__LIT(col) ((void)(col), 0u)
static void fm1__led_lines(uint32_t rowmask) { (void)rowmask; }

/* libc.c is the device's (freestanding, included by bringup.c): its memset / memcpy / memcmp kept off the host's */
#define memset rupture_memset
#define memcpy rupture_memcpy
#define memcmp rupture_memcmp
#include "bringup.c"                      /* (the patched copy: core_rupture.cmake) */
#undef memset
#undef memcpy
#undef memcmp

/* the page and project of the dump (sikken_glue.h) */
#define SIKKEN_PAGE_NAME() (ru_page < RU_PAGE_COUNT ? ru_page_names[ru_page] : "?")
#define SIKKEN_PROJECT ru_project_slot
#define SIKKEN_STALL_MS 0u
static void fm1core_ru_timer5(void);
#define SIKKEN_TIMER5() fm1core_ru_timer5()
#include "sikken_glue.h"

/* ---- the touch ADC's conversion: MASTER (4) and the battery (3) as fm1_adc_read; a held key on PA7 (0) / PA8 (1) its
 * contact's resistance. The firmware takes a note's first reading as the light touch and a lower one as more force
 * (rupture_key_touch.h: 3 counts of dead band, then 480 counts full scale at LOW, its widest range), so the host's
 * aftertouch 0..100 % is 800 down to 317 counts, the whole of LOW's range. No aftertouch: 800, no added pressure */
#define FM1CORE_RU_TOUCH_LIGHT 800u
#define FM1CORE_RU_TOUCH_SPAN 483u
static void fm1core_ru_adc_run(void)
{
    const uint32_t ch = (fm1core_ru_adc_con >> 8) & 15u;
    if (!fm1_touch_pending)
        return;
    if (ch <= 1u) {
        const int id = FM1_KEYMAP[ch ? 4 : 3][fm1__tick_col];
        fm1core_ru_adc_res = FM1CORE_RU_TOUCH_LIGHT;
        if (id >= 14)
            fm1core_ru_adc_res -= fm1p_lean(FM1CORE_SK_PANEL, (uint32_t)id - 14u) * FM1CORE_RU_TOUCH_SPAN / 100u;
    } else {
        fm1core_ru_adc_res = (uint32_t)fm1_adc_read(ch);
    }
    fm1core_ru_adc_con |= 0x80u;          /* done */
}
static void fm1core_ru_timer5(void)       /* fm1_timer5_irq's scan side, 10 kHz: a column a tick, a frame per 11 */
{
    uint32_t i;
    for (i = 0; i < 10u; i++) {
        ru_touch_adc_before_scan();
        if (++fm1__tick_col >= FM1_NCOL) {
            fm1__tick_col = 0;
            fm1_in.frames++;
        }
        ru_touch_adc_after_scan(0);
        fm1core_ru_adc_run();
    }
}
