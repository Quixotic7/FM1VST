/* SPDX-License-Identifier: GPL-3.0-only */
/* The Redoutable core: REDOUTABLE 0.4.2 by GT RedLink (gtredlink, https://github.com/gtredlink/redoutable, the pinned,
 * unmodified submodule cores/redoutable at tag v0.4.2 = 69674f1), a live-coding groovebox ("Strudel by blocks") on
 * the plat layout (its app/plat.h, "OMNI platform ... from X0X's", with MONK-1's key sensing in sense.c), built as one
 * unit with the plat glue (core-glue/plat/README.md). Niagara Drift's glue (core_niagaradrift.c, the same HAL
 * additions: fm1_input_held, the LED PWM frames, the analog rows' settings, the headphone jack) is the model.
 * The include list follows the device's unity build (firmware/src/main.c) with the hardware left out, as the
 * firmware's own host simulator (host/red_host.c) and browser emulator (web/emu/red_web.c) do: gfx.c, plat.h,
 * Felucca's storage.c (on the NOR image: the boot state, the panel calibration, the eight save slots, the selected
 * slot), the key pressure (sense.c), the panel calibration (panel.c), the device's plat.h implementation
 * (plat_fm1.c), the ROM help, the UI state and its save / load (ui_state.h), the screens (ui_draw.c) and the input
 * (ui_input.c). The synth (dsp/synth.c) is its own unit (redoutable_synth.c); the cycle engine is C++11 (core/*.cc,
 * core_redoutable.cmake), as tools/build.py compiles both.
 *
 * main_fm1.c (the boot, the audio interrupt, the main loop) is hardware: its pieces are redone here as plat_glue.h's
 * hooks. The boot: red_engine_init, red_synth_init, ui_init, then red_project_load (the boot copy and the selected
 * slot). The render (fm1core_pl_render): main_fm1.c render_block, carried over (the engine advanced a block, its note
 * events to the synth and to USB / TRS MIDI out on the track's channel with clean note-offs, the LFO, the synth's
 * render at MASTER). The main loop: MASTER's curve (a square law to 3277, then the drive), plat_pressure_poll each pass
 * (fm1core_pl_loop), ui_frame every 16 ms, else ui_input_only.
 *
 * Left out: the boot splash's 1.1 s wait (ui_draw_splash is not called: the UI starts at power-on, as in the host
 * simulator and the browser emulator), the second core (main.c FM1_CPU1 0: none on the device either), USB audio
 * (uac_tap), the TRS jack, SAFE MODE, HARDWARE CALIBRATION (OCT- + OCT+ at power-on). No analog samples reach sense.c
 * (the ABI's keys are digital): plat_pressure is 0 while a key is held, as on a unit with no pressure; "nothing plays
 * from it yet" (plat_fm1.c), so nothing is lost. The audio load (plat_cpu_pct) reads 0 (simulated time).
 * Its version and identity: tools/build.py's (VERSION 0.4.2 -> RED_VERSION, PRODUCT FM-1_4700402). */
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
#include "exit.h"
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

#define OM_HOST 1                         /* the device's .pool section off (plat.h OM_POOL) */
#define RED_VERSION "0.4.2"               /* tools/build.py VERSION (its -DRED_VERSION) */
#define FELUCCA_ID "FM-1_4700402"         /* the package identity: tools/build.py PRODUCT (the Hub's) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ------------------------------------------- what plat_fm1.c needs beyond the HAL half --- */
/* its HAL additions (firmware/hal/fm1_input.h, fm1_adc.h; MONK-1's): the LED PWM frames, the analog rows' settings and
 * the battery reading, the headphone jack. */
#define FM1_LED_PHASES 32u
static uint8_t fm1_led_pwm[FM1_LED_PHASES][FM1P_NCOL];   /* the LEDs lit in each of 32 frames (a level's share) */
static struct {
    volatile int32_t master;
    uint8_t immediate, drive, probe;
    uint16_t con;
} fm1_an;
#define FM1_ADC_CON(div, delay) ((uint32_t)((div) & 7u) | 8u | ((uint32_t)((delay) & 15u) << 12))
static int fm1_jack_phones(void) { return 1; }   /* (a computer's output: as the browser emulator, RED_WEB) */
static uint16_t fm1_batt_raw(void) { return 0; } /* no battery reading: plat_battery_mv 0, pct -1 (unknown) */

/* usb.c: each MIDI packet's time in us beside it (midi_in_t, MQ_NOW_US; plat_fm1.c plat_midi_in, plat_us). Here the
 * simulated us, stamped as the glue queues the packet (FM1CORE_PL_MIDI_IN_HOOK, before plat_glue.h's push) */
#define MQ_NOW_US() fm1t_us()
static uint32_t midi_in_t[MQ];
static int fm1core_red_midi_in(uint32_t pkt)
{
    (void)pkt;
    midi_in_t[mi_w % MQ] = MQ_NOW_US();
    return 0;                             /* not taken: on to the queue */
}
#define FM1CORE_PL_MIDI_IN_HOOK(pkt) fm1core_red_midi_in(pkt)

/* fm1_input_held (firmware/hal/fm1_input.h: plat_fm1.c's plat_buttons takes one look at the panel, no tap between two
 * looks lost): the debounced matrix's edges, gathered each device ms after the input (the tick hook), given to the
 * firmware's own fm1_taps() (firmware/hal/fm1_taps.h, unmodified) at each look, then taken, as the device does */
#include "../../cores/redoutable/firmware/hal/fm1_taps.h"
static uint32_t fm1core_red_b, fm1core_red_n;             /* what the last ms saw held */
static uint32_t fm1core_red_bp, fm1core_red_br, fm1core_red_np, fm1core_red_nr;   /* edges since the last look */
static void fm1core_red_scan(void)
{
    const uint32_t b = fm1_in.buttons, n = fm1_in.notes;
    fm1core_red_bp |= b & ~fm1core_red_b;
    fm1core_red_br |= fm1core_red_b & ~b;
    fm1core_red_np |= n & ~fm1core_red_n;
    fm1core_red_nr |= fm1core_red_n & ~n;
    fm1core_red_b = b;
    fm1core_red_n = n;
}
#define FM1CORE_PL_TICK_HOOK() fm1core_red_scan()
static uint32_t fm1_input_held(uint32_t *notes)
{
    static uint32_t seen_b, seen_n;
    const uint32_t b = fm1_taps(fm1_in.buttons, fm1core_red_bp, fm1core_red_br, &seen_b);
    *notes = fm1_taps(fm1_in.notes, fm1core_red_np, fm1core_red_nr, &seen_n);
    fm1core_red_bp = fm1core_red_br = fm1core_red_np = fm1core_red_nr = 0;
    return b;
}

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator) */
#include "gfx.c"
#include "dsp/fastmath.h"
#include "app/plat.h"
static void audio_silence(void) {}        /* (main_fm1.c: an erase silences the DMA buffer: fm1nor_stall_take) */
#include "storage.c"
#include "engine_bridge.h"
#include "dsp/synth.h"
#include "app/sense.c"
#include "app/panel.c"
/* plat_fm1.c's RAM and pool use come from the device linker's symbols (app.ld): there are none in a core. Its two
 * readers are renamed away (all four symbols one dummy: they read 0) and the host simulator's figures given instead
 * (host/red_host.c: 96 KB of RAM, 312 KB of pool), as the browser emulator shows them */
#define _data_start fm1core_red_linker_sym
#define _bss_end fm1core_red_linker_sym
#define _pool_start fm1core_red_linker_sym
#define _pool_end fm1core_red_linker_sym
uint32_t fm1core_red_linker_sym[1];
#define plat_ram_used fm1core_red_dev_ram_used
#define plat_pool_used fm1core_red_dev_pool_used
#include "app/plat_fm1.c"
#undef plat_ram_used
#undef plat_pool_used
#undef _data_start
#undef _bss_end
#undef _pool_start
#undef _pool_end
uint32_t plat_ram_used(void) { return 96u * 1024u; }
uint32_t plat_pool_used(void) { return 312u * 1024u; }
#include "app/help_rom.h"
#include "app/ui_state.h"
#include "app/ui_draw.c"
#include "app/ui_input.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer (the hub's, fm1ota-style) finds the unit by the M-UPGRADE identity: main_fm1.c's loop leaves the
 * frames to ota.c (usb.c's ota collector). The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not
 * taken (plat_sx.h): no read requests follow (the installer times out), nothing is written, the core runs on. */
#define FM1SX_OTA_C "../../cores/redoutable/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_redoutable_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
static void fm1core_redoutable_sx_service(void) { ota_service(); }   /* M-UPGRADE handshake */
#define FM1CORE_PL_SX_ACCEPT fm1core_redoutable_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_redoutable_sx_service()

/* ---------------------------------------------------------------- the LEDs --- */
/* plat_fm1.c draws the levels below 255 as PWM frames (fm1_led_pwm: lit in d of 32): to the ABI's planes, lit in
 * half the frames or more the mid level, fewer the dim one (as Niagara Drift's glue) */
static uint8_t fm1core_red_mid[FM1P_NCOL];
static void fm1core_red_leds(void)
{
    uint32_t c, r, f;
    for (c = 0; c < FM1P_NCOL; c++) {
        uint8_t mid = 0, dim = 0;
        for (r = 0; r < 8u; r++) {
            const uint8_t m = (uint8_t)(1u << r);
            uint32_t on = 0;
            if (fm1_led[c] & m)
                continue;
            for (f = 0; f < FM1_LED_PHASES; f++)
                on += (fm1_led_pwm[f][c] & m) != 0;
            if (on >= FM1_LED_PHASES / 2u)
                mid |= m;
            else if (on)
                dim |= m;
        }
        fm1core_red_mid[c] = mid;
        fm1_led_dim[c] = dim;
    }
}

/* ---------------------------------------------------------------- the render --- */
/* main_fm1.c render_block (v0.4.2), carried over without the load meter and USB audio: the engine advanced a block,
 * each note event to the synth and to MIDI out on the track's channel (drums as GM notes), a gate's note-off when it
 * runs out, the LFO, the synth at MASTER */
#define RED_FS 44100u
static int8_t g_midi_note[RED_NUM_TRACKS] = {-1, -1, -1, -1, -1, -1, -1, -1};
static int32_t g_midi_rem[RED_NUM_TRACKS] = {0, 0, 0, 0, 0, 0, 0, 0};
static inline uint8_t drum_to_gm_midi(int8_t d)
{
    static const uint8_t GM[4] = {36, 38, 42, 47}; /* Kick, Snare, CHat, Perc */
    return GM[(uint8_t)d & 3u];
}
static void fm1core_red_render(int32_t *o, uint32_t frames)
{
    red_note_event_t ev[RED_MAX_EVENTS];
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        if (g_midi_note[t] >= 0) {
            g_midi_rem[t] -= (int32_t)frames;
            if (g_midi_rem[t] <= 0) {
                uint8_t ch = t;
                uint8_t note = (uint8_t)g_midi_note[t];
                plat_midi_out(0x08u | ((uint32_t)(0x80u | ch) << 8) | ((uint32_t)note << 16));
                g_midi_note[t] = -1;
            }
        }
    }
    uint32_t nev = red_engine_advance(frames, (float)RED_FS, ev, RED_MAX_EVENTS);
    float sec_per_cycle = 240.0f / red_engine_get_bpm();
    for (uint32_t i = 0; i < nev; i++) {
        uint8_t t = ev[i].track;
        float gate_sec = ev[i].gate_cycles * sec_per_cycle;
        red_synth_trigger(t, ev[i].pitch, ev[i].velocity, gate_sec);
        if (t < RED_NUM_TRACKS) {
            if (g_midi_note[t] >= 0)
                plat_midi_out(0x08u | ((uint32_t)(0x80u | t) << 8) | ((uint32_t)g_midi_note[t] << 16));
            uint8_t mnote = ((t & 3u) == 3u) ? drum_to_gm_midi(ev[i].pitch) : (uint8_t)ev[i].pitch;
            plat_midi_out(0x09u | ((uint32_t)(0x90u | t) << 8) |
                          ((uint32_t)mnote << 16) | ((uint32_t)ev[i].velocity << 24));
            g_midi_note[t] = (int8_t)mnote;
            g_midi_rem[t] = (int32_t)(gate_sec * (float)RED_FS);
        }
    }
    {
        red_lfo_cfg_t lfo;
        red_lfo_get(&lfo);
        red_synth_set_lfo(lfo.target, red_lfo_value());
    }
    red_synth_render(o, frames, master_q12, (float)RED_FS);
}

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "Redoutable"
#define FM1CORE_PL_UI_FRAME() (ui_frame(), fm1core_red_leds())
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the dim PWM levels */
#define FM1CORE_PL_DIM_ON 1               /* (no glow divider: the PWM frames instead) */
#define FM1CORE_PL_MID_PLANE fm1core_red_mid
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main, after panel_init and led_pos_init */
{
    plat_pressure_init();
    red_engine_init();
    red_synth_init();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();                            /* clears the UI state first ... */
    red_project_load();                   /* ... then restore state, saved_hash and the selected slot */
    g_ui.force_redraw = 1;
}
static void fm1core_pl_render(int32_t *lr, uint32_t n) { fm1core_red_render(lr, n); }
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: a square law to the clean top (3277), then the drive */
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = k10 < 819u ? 3277u * k10 * k10 / (819u * 819u) : 3277u + (k10 - 819u) * 819u / 204u;
}
static void fm1core_pl_loop(void) { plat_pressure_poll(); }
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        ui_say("UPDATE MODE IN", d);
    } else {
        ui_say("UPDATE MODE", "CANCELLED");
    }
}
/* no lazy save: Redoutable writes only when SAVE is pressed (a slot and the boot copy, at once) */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u track %u playing %u bpm %d scene %u slot %d", (unsigned)g_ui.view,
             (unsigned)g_ui.sel_track, (unsigned)red_engine_is_playing(), (int)(red_engine_get_bpm() + 0.5f),
             (unsigned)red_scene_get_active(), (int)g_ui.saved_slot);
}

#include "plat_glue.h"
#include "exit_end.h"
