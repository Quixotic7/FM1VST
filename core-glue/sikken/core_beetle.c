/* SPDX-License-Identifier: GPL-3.0-only */
/* BEETLE (https://github.com/SikkenWorks/BEETLE, the pinned submodule cores/BEETLE): the core unit. BEETLE is
 * SikkenWorks' six-channel tracker, a native FM-1 application (firmware/fm1-native: bringup.c with TRACK_FIRMWARE,
 * the track_* units and the units build.py links with it) grown from ETCH's app, on Felucca's HAL, with no emulator
 * in C of its own (its simulator.html is a JavaScript model). The same glue as ETCH and RUPTURE (sikken_glue.h,
 * sikken_hal.h, hal/fm1_flash.h; core_rupture.c's header says what runs in the place of the device's interrupts).
 * This unit is bringup.c, unmodified (no pi32v2 instruction in it), over the family's HAL (the core's VFS overlay,
 * sikken.cmake), and the glue; build.py's other units are their own (core_beetle.cmake EXTRA_SOURCES). Not here: USB
 * audio (ETCH_NATIVE_UAC 0), the TRS jack, the update session and the USB UBOOT key (both dropped as they arrive).
 * OCT- held at power-on: exit 3, the core halts. Input: a button press is held at least 120 ms. */
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) */
#include "version.h"
#include "exit.h"
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

/* ---- what the device's linker script (beetle_app.ld) gives fm1_cstart: its copy loops (.bss, .pool, the USB audio
 * RAM, .data, .ram_text) run over nothing here (a core's RAM is fresh, its data initialised, at each power-on) ---- */
static uint32_t fm1core_sk_lnk[1];
#define _bss_start fm1core_sk_lnk
#define _bss_end fm1core_sk_lnk
#define _pool_start fm1core_sk_lnk
#define _pool_end fm1core_sk_lnk
#define _usb_audio_start fm1core_sk_lnk
#define _usb_audio_end fm1core_sk_lnk
#define _data_load fm1core_sk_lnk
#define _data_start fm1core_sk_lnk
#define _data_end fm1core_sk_lnk
#define _rt_load fm1core_sk_lnk
#define _rt_start fm1core_sk_lnk
#define _rt_end fm1core_sk_lnk

/* BEETLE's hal/fm1_input.h latches EDIT (6) + SEL (3) held together in its 10 kHz scan (fm1_in.chords), so a chord
 * pressed and let go between two UI polls is not lost, and fm1_input_chord_events() takes it; the family's HAL has
 * no such field, so the latch is here: set in the glue's TIMER5 ms (SIKKEN_TIMER5, below), taken the same way. */
static volatile uint32_t fm1core_bt_chords;
static uint32_t fm1_input_chord_events(void);

/* libc.c is the device's (freestanding, included by bringup.c): its memset / memcpy / memcmp kept off the host's */
#define memset etch_libc_memset
#define memcpy etch_libc_memcpy
#define memcmp etch_libc_memcmp
#include "bringup.c"                      /* (the submodule's, unmodified) */
#undef memset
#undef memcpy
#undef memcmp

/* the page and project of the dump (sikken_glue.h) */
#define SIKKEN_PAGE_NAME() etch_ui_title(native_page)
#define SIKKEN_PROJECT (native_project_browser + 1u)
#define FM1CORE_SK_HOLD_MS 120u
static uint32_t fm1_input_chord_events(void)
{
    const uint32_t e = fm1core_bt_chords;
    fm1core_bt_chords = 0u;
    return e;
}
static void fm1core_bt_timer5(void)
{
    if ((fm1_in.buttons & ((1u << 3) | (1u << 6))) == ((1u << 3) | (1u << 6)))
        fm1core_bt_chords |= 1u;
    fm1_in.frames++;
}
#define SIKKEN_TIMER5() fm1core_bt_timer5()
#include "sikken_glue.h"
