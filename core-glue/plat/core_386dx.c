/* SPDX-License-Identifier: GPL-3.0-only */
/* The 386DX core: 386DX 2.0 by seajaysec (https://github.com/seajaysec/386-DX-FM1-KaraokeBot, the pinned, unmodified
 * submodule cores/386-DX-FM1-KaraokeBot at tag v2.0 = e0f06f2), a singing karaoke robot with a band on X0X's platform
 * (Felucca by way of X0X), built as one unit with the plat glue (core-glue/plat/README.md). The include list follows
 * the device's unity build (firmware/src/main.c) with the hardware left out: gfx.c, plat.h, Felucca's storage.c (on
 * the NOR image: the settings, the mode and the eight song slots), the app's headers, the panel calibration
 * (panel.c), the device's plat.h implementation (plat_fm1.c) and the UI (ui.c, with its pages and the companion
 * page's protocol, companion.h). The engine, the punch-in effects, the sung clips, the songs, the factory song, the
 * speech glue and its runtime, the singing hooks and the music (synth, drums, effects) are their own units, as
 * tools/build.py builds them (dx386_*.c), and so is eSpeak NG 1.52.0 as tools/prepare_espeak.py patches it (the
 * submodule cores/espeak-ng at the revision it checks; dx386_es_*.c; the generate step: dx386_gen.py).
 *
 * Its main loop (main_fm1.c fm1_main, the hardware's: not compiled) is plat_glue.h's, with the hooks below holding
 * its statements: each pass ui_service() (the MIDI in, the companion's SysEx, the sung clips prepared ahead, a save
 * waiting), the M-UPGRADE handshake (ota_service), then ui_frame() (the input every pass, the screen when it changed:
 * FM1CORE_PL_FRAME_MS 1). The boot as fm1_main: the song blanked, the engine, the speech engine, the song last saved
 * (Greensleeves into S1 the first time), the UI and the slot.
 *
 * What the device has beyond X0X's platform, and how it is taken here:
 *   - the second core (fm1_cpu1_run, main.c dx_speech_run): the speech jobs (a sung clip 100 to 250 ms on the
 *     device) run on it while the main loop waits and draws. Here the jobs run in place, as in the firmware's own
 *     browser emulator and host simulator (DX_HOST: speech.c voice_execute), within one pass of the main loop: the
 *     clock stands still meanwhile (simulated time), the audio goes on after it
 *   - the companion page's SysEx (F0 7D 4F 4D ..): usb.c gives every SysEx packet both to its frame collector (for
 *     ota.c) and to the app's MIDI queue (ui.c ui_midi reads it, companion.h answers with plat_midi_out). plat_glue.h's
 *     FM1CORE_PL_SX would keep SysEx out of the app's queue, so it is off: the MIDI-in hook copies each SysEx packet
 *     to ota.c's own collector and lets it on into the queue, as usb.c's ep1_rx does, and ota.c's replies go out
 *     through the same queue as the companion's
 *   - USB audio (uac_tap: the master output to the computer), the TRS jack, the MASTER's monitor-only gain (render_
 *     block: the knob scales the speaker and not the USB audio; here there is one output, scaled by the knob, as the
 *     speaker), the performance counters (plat_cycles: the 24 MHz timer), the interrupts' stack (none), SAFE MODE and
 *     the boot screens ("BUILDING VOICES")
 * The version: the tag's, 2.0; DX_BUILD, the build the screen and the companion page show, is the release's
 * ("386DX 2.0 (51dcd6c)": the release build's commit, not in the public history; the page compares it with its
 * changelog to offer an update). */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>                       /* before exit.h: its prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "nor.h"
#include "fifo.h"
#include "ticks.h"
#include "panel.h"
#include "exit.h"                         /* exit -> fm1core_exit (common/exit.h) */
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

#define X0X_HOST 1                        /* the device's .pool section off (plat.h X0X_POOL) */
#define DX_HOST 1                         /* (the app's headers: as its browser build) */
#define DX_BUILD "51dcd6c"                /* the release's build (tools/build.py build_version on the author's tree) */
#define FELUCCA_ID "FM-1_386020000"       /* the package identity: build.py --release 2.0 (FM-1_386 02 00 00), the Hub's */
#define FM1CORE_PL_FRAME_MS 1u            /* main_fm1.c: ui_frame every pass (the input; the screen when it changed) */
#include "plat_hal.h"
#include "sysex.h"

/* the note keys pressed since the last look (Felucca's fm1_input_note_edges: plat_keys counts a quick tap) */
static uint32_t dx386_note_edges;
static uint32_t fm1_input_note_edges(void)
{
    uint32_t e = dx386_note_edges;
    dx386_note_edges = 0;
    return e;
}
#define FM1CORE_PL_KEY_HOOK(down, up, held) (dx386_note_edges |= (down))

/* ota.c's SysEx: usb.c's frame collector (sysex_byte) and the replies (ota_wire_send) */
static int dx386_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
static fm1sx_in_t dx386_sxi;
static fm1sx_out_t dx386_sxo;
static int dx386_midi_in(uint32_t pkt)    /* usb.c ep1_rx: a SysEx packet to the collector too, and on into the queue */
{
    const uint32_t cin = pkt & 15u;
    if (cin >= 4u && cin <= 7u && !fm1sx_in_would_refuse(&dx386_sxi, pkt))
        fm1sx_in_pkt(&dx386_sxi, pkt);
    return 0;
}
#define FM1CORE_PL_MIDI_IN_HOOK(pkt) dx386_midi_in(pkt)

/* what plat_fm1.c needs of the HAL beyond the plat family's: the performance counters, the interrupts' stack, the
 * USB audio's state (none) */
static int fm1_perf_cycles_run(void) { return 0; }   /* (no CPU cycle counter: plat_cycles is the 24 MHz timer) */
static uint32_t fm1_perf_cycles(void) { return fm1_ticks(); }
static void fm1_perf_stalls(uint32_t s[3]) { s[0] = s[1] = s[2] = 0; }
static void fm1_perf_stalls_enable(int on) { (void)on; }
static uint32_t dx386_irq_stack[64];
#define _sstack_lo dx386_irq_stack
#define _sstack_top (dx386_irq_stack + 64)
static struct {
    uint32_t alt, flowing, go, pkts, underruns, missed, sample_peak, render_peak;
} uac;                                    /* (no USB audio stream) */

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (the device's .pool / .noinit sections: as the host builds) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
static void audio_silence(void) {}        /* (main.c: an erase silences the DMA buffer: the NOR image's stall) */
#include "storage.c"
#include "app/engine.h"
#include "app/speech.h"
#include "app/song.h"
#include "app/vocal.h"
#define FS RATE
static void speech_background_service(void);
void dx_speech_idle(void) {}              /* (main.c: the wait for the second core; the jobs run in place here) */
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/ui.c"
#undef __attribute__
static void fm1_reboot(void) { exit(2); } /* (a restart: the core halts as the unit resets) */
void plat_restart(void)                   /* main_fm1.c: the companion's soft reset (52) */
{
    fm1_reboot();
}

/* ---------------------------------------------------------------- the M-UPGRADE identity --- */
/* The installer (the hub's, fm1ota-style) finds the unit by the M-UPGRADE identity: main_fm1.c's loop runs
 * ota_service (the firmware's ota.c, through common/sysex_ota.h). The update key F0 22 24 35 7F F7 and UBOOT's
 * F0 22 24 35 7D F7 are not accepted: no read requests follow (the installer times out), nothing is written. */
#define FM1SX_OTA_C "../../cores/386-DX-FM1-KaraokeBot/firmware/src/ota.c"
#define FM1SX_OTA_IN dx386_sxi
#define FM1SX_OTA_OUT dx386_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "386DX"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_frame()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) { fm1sx_in_init(&dx386_sxi, dx386_sx_accept); }
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main, after panel_init and led_pos_init */
{
    plat_perf_init();
    song_blank(&song);
    engine_init();
    if (dx_speech_init() != 0)
        printf("386DX: the speech engine did not start\n");   /* (the device: SAFE MODE) */
}
static int dx386_boot_slot = -1;
static void fm1core_pl_ui_start(void)
{
    dx386_boot_slot = ui_boot_song(0);   /* the song last saved, else a new one (Greensleeves into S1 the first time) */
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();
    ui_boot_slot(dx386_boot_slot < SONG_SLOTS ? dx386_boot_slot : -1);
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block: the engine, then MASTER */
{
    static float monitor_gain;
    const float target = (float)plat_master() / 4096.0f;
    uint32_t j;
    engine_render(lr, n);
    for (j = 0; j < n; j++) {
        monitor_gain += 0.002f * (target - monitor_gain);
        lr[2u * j] = (int32_t)((float)lr[2u * j] * monitor_gain);
        lr[2u * j + 1u] = (int32_t)((float)lr[2u * j + 1u] * monitor_gain);
    }
}
static void fm1core_pl_master(int32_t knob)
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = (k10 * k10) >> 8;        /* 0 .. ~4096 */
}
static void fm1core_pl_loop(void)        /* main_fm1.c fm1_main, each pass before ui_frame */
{
    uint32_t pkt;
    ui_service();
    ota_service();                        /* M-UPGRADE handshake (the update key's ota_req: never set) */
    while (fm1sx_take(&dx386_sxo, &pkt))  /* (its reply: usb.c's out queue, as the companion's) */
        midi_out_event(pkt);
}
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[] = "UPDATE MODE IN 0..";
        d[15] = (char)('0' + left);
        ui_say(d);
    } else {
        ui_say("UPDATE MODE CANCELLED");
    }
}
/* songs are written when SAVE (or the companion) asks, at once or when the song stops (ui_service: save_soon,
 * save_when_stopped); nothing else waits for the flash */
static int fm1core_pl_sync(void) { return !ui.save_soon && !ui.save_when_stopped; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u track %u slot %d playing %u poetry %u dirty %u", (unsigned)ui.page, (unsigned)ui.track,
             (int)ui.slot, (unsigned)eng_playing, (unsigned)ui.poetry, (unsigned)ui.dirty);
}

#include "plat_glue.h"
#include "exit_end.h"
