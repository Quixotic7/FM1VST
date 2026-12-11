/* SPDX-License-Identifier: GPL-3.0-only */
/* The NYMA core (https://github.com/Tentacletunes/nyma, the pinned, unmodified submodule cores/nyma): Tentacle's
 * four-voice drone synthesizer (27 granular key layers, reverb with FREEZE and SHIMMER, 20 animated moods, AUTO). It is
 * no Felucca: its own unit, firmware/src/nyma.c, on felucca-bsp. That device unit is compiled as it is, its hardware
 * headers read as tentacle_hal.h, and its app_main runs on a coroutine: tentacle_glue.h says how.
 * The drone starts stopped, as on the device: PLAY fades it in (the keys add layers to it, they play no notes).
 * The identity is the release's, FM-1_1350 (tools/build.py PRODUCT and nyma.c's own NYMA_ID). NYMA_BUILD, the
 * version line of the splash and the intro, is "v2.1" without the device build's date and commit. */
#define FM1CORE_TT_P nyma
#include "tentacle_glue.h"
/* NYMA 2.1: a flash write or erase darkens the LED row lines first (nyma.c nyma_leds_dark, its FL_IRQ_OFF_HOOK), with
 * the board's fm1__led_lines (bsp/boards/fm1/fm1_input.h, GPIO). No lines here: the LEDs are tentacle_hal.h's planes */
static void fm1__led_lines(uint32_t rowmask) { (void)rowmask; }
/* audio_halves (nyma.c: the audio interrupt counts the halves it has filled) read through a function. store.c's
 * st_fl_write_now waits for the next half before each 32-byte write with a bare loop (no fm1_wdt_feed), and simulated
 * time stands still inside a pass: the kept sound's save (3 s after any change) never ended (2.0.1's core hung there
 * too). Read on the main loop's coroutine, the pass ends (fm1_wdt_feed's yield): the audio and the clock go on, as the
 * interrupts do on the device. Read outside it (the audio interrupt's count; the host's flash sync, which runs
 * store_service itself): a sync counts a half as done, the interrupt's own read is plain */
static void fm1core_tt_yield(void);
static volatile uint32_t fm1core_nyma_halves_n;
static uint8_t fm1core_nyma_in_sync;
static volatile uint32_t *fm1core_nyma_halves(void)
{
    if (fm1coro_inside())
        fm1core_tt_yield();
    else if (fm1core_nyma_in_sync)
        fm1core_nyma_halves_n++;
    return &fm1core_nyma_halves_n;
}
#define audio_halves (*fm1core_nyma_halves())
#include "../../cores/nyma/firmware/src/nyma.c"
#undef audio_halves

#define FM1CORE_TT_INFO(buf, n) \
    snprintf((buf), (n), "page %s, drone %u%s%s", PAGES[ui.page].tag, (unsigned)ny.drone, \
             ny.p[P_AUTO] ? ", AUTO" : "", ui.live ? "" : ", starting")
/* the kept sound (store.c: written 3 s after the last change): now. Its sector full while the drone sounds: not yet */
static int fm1core_nyma_sync(void)
{
    if (!st_dirty || !flash_ok)
        return 1;
    st_due = fm1_ms;
    fm1core_nyma_in_sync = 1;
    store_service();
    fm1core_nyma_in_sync = 0;
    return !st_dirty;
}
#define FM1CORE_TT_SYNC() fm1core_nyma_sync()
#include "tentacle_glue.h"
