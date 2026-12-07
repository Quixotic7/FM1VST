/* SPDX-License-Identifier: GPL-3.0-only */
/* The Emerald YM core: Emerald YM 1.0.12 by Caspius Labs (https://github.com/caspiuslabs/emerald-ym, the pinned,
 * unmodified submodule cores/Emerald-YM at tag v1.0.12 = 2e4bf3b) built as one unit with the plat glue
 * (core-glue/plat/README.md). Emerald YM keeps DUB-1's platform (Felucca's layer through X0X, FoMni and AMB-1) and
 * replaces DUB-1's app with its own when built for the device (tools/build.py: -DEN_YM2612=1, firmware/src/main.c's
 * "#ifdef EN_YM2612" branch: ym/main.c). Its host simulator and browser emulator (host/amb_host.c, web/emu) still build
 * DUB-1's app and are not Emerald YM, so this unit follows the device's unity build (firmware/src/main.c) with the
 * hardware left out:
 *   libc.c's string helpers, gfx.c, plat.h, storage.c (on the NOR image), the updater's handshake (ota.c through
 *   common/sysex_ota.h), then ym/main.c's own: ym_prelude.c (the app state, panel.c, ym_settings.c, the MIDI mode,
 *   ym_ui.c, ym_leds.c), the MIDI out (ym_output.h, ym_midi_out.h, ym_midi_sync.h with ym/main.c's macros and its
 *   ymidi_output_block), the render (ym/main.c render_block) and ym_loop.c's ym_midi.c (USB MIDI in, the status SysEx).
 * ym_loop.c's fm1_main (boot, then a loop with a frame every 20 ms) is redone in the hooks below and plat_glue.h's
 * passes, line for line. The engine (ym/ym_engine.cpp with ymfm's OPN, ADPCM and SSG) is C++ in its own units
 * (emeraldym_engine.cpp and the ymfm files, as build.py's O2_UNITS).
 * Left out, as in the other plat cores: USB audio (EN_UAC: uac_tap), the TRS MIDI jack (EN_TRS), the render-load
 * guard (no wall clock: audio_cpu_pct 0, ym_overload never counts), SAFE MODE, the hardware calibration, the update
 * itself. Kept: the 1.1 s boot animation (yui_boot_tick: it is the app's own screen, dismissed by any press) */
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

#define EN_HOST 1                         /* plat.h: EN_POOL empty */
#define EN_VERSION FM1CORE_VERSION        /* build.py --release 1.0.12: VERSION "1.0.12" */
#define FELUCCA_ID "FM-1_68010012"        /* build.py --release 1.0.12: FM-1_68 + 01 00 12 */
#define FELUCCA_UAC 0                     /* (no USB audio: youtput_block's uac_tap left out) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity, the status request (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- usb.c's pieces the app reads --- */
/* EN_YM2612's usb.c: the USB state the MIDI out checks (a host is always there: configured, never suspended,
 * detached or reset; the update and UBOOT keys are never taken, plat_sx.h), the input ring's times (midi_input.h:
 * MIDI_INPUT_TIME = fm1_ticks, for the MIDI clock follower) and midi_out_try (1: queued) */
static struct {
    uint8_t config, suspended, detached, ota_req, uboot_req;
    uint32_t resets;
} fm1core_ey_usb = {1, 0, 0, 0, 0, 0};
#define usb fm1core_ey_usb
static uint32_t midi_in_at[MQ];
static volatile uint32_t midi_in_lost;    /* (the host waits instead: the ring never overflows here) */
static int midi_out_try(uint32_t pkt)
{
    if (usb.config && !usb.suspended && mo_w - mo_r < MQ) {
        midi_out_event(pkt);
        return 1;
    }
    return 0;
}
/* usb.c ep1_rx through midi_input_put: EN_YM2612's MIDI_USB_INPUT_PACKET clears the cable (port 0 = USB; the TRS
 * jack's 0x10 is not emulated), each packet stamped with fm1_ticks. Full: not taken (the host retries) */
static int fm1core_ey_midi_in(uint32_t pkt)
{
    if (mi_w - mi_r >= MQ)
        return 0;
    midi_in_q[mi_w % MQ] = pkt & ~0xf0u;
    midi_in_at[mi_w % MQ] = fm1_ticks();
    RING_PUBLISH();
    mi_w++;
    return 1;
}
#define FM1CORE_PL_MIDI_IN_HOOK(pkt) fm1core_ey_midi_in(pkt)

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host builds: .pool, .noinit) */
/* libc.c: the freestanding device's memset / memcpy / memcmp under other names (the host's are used), then its
 * string helpers (str_len, str_cpy, fmt_int: the UI's) */
#define memset fm1core_ey_memset
#define memcpy fm1core_ey_memcpy
#define memcmp fm1core_ey_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static void lcd_init(void) {}             /* (the panel's RAM: plat_hal.h) */
#define FL_FAR(fn) fn                     /* (the device's XIP -> RAM far call: one address space here) */
#include "app/plat.h"
#include "storage.c"

/* the updater's handshake (firmware/src/ota.c, through common/sysex_ota.h): ym_midi.c's yusb_service owns the frame
 * (the status request 7D 45 4D 59 01, else ota_service). The update key F0 22 24 35 7F F7 and UBOOT's are not taken
 * (plat_sx.h): an installer gets the identity, then times out; nothing is written */
#define FM1SX_OTA_C "../../cores/Emerald-YM/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"

/* ym/main.c's records the status reply reads (its .noinit debug block and boot guard: the glue's guard counts) */
#define DBG_MAGIC 0x44424731u
static struct {
    uint32_t magic, halves, max_us, nested, in_audio, late, timer_irqs, ui_frames;
    uint32_t last_us, cpu_q8, boots, stage;
    uint32_t crash_seen;
} en_dbg;
static struct {
    uint32_t magic, failed, pending;
} bootguard;

/* ym/main.c: the app (its first line) */
#include "ym/ym_prelude.c"

/* ym/main.c: the MIDI out, published from the render (the audio owner), with its macros */
#define HALF_FRAMES 256u
#define REND_FRAMES 256u
#include "ym/ym_output.h"
#define YMO_SEND(packet) midi_out_try(packet)
#define YMO_SOURCE_ENABLED(s) (ys_song_output_mask & (1u << (s)))
#include "ym/ym_midi_out.h"
#undef YMO_SOURCE_ENABLED
#undef YMO_SEND
static struct ym_midi_output ymidi_output;
#define YMS_SEND(packet) midi_out_try(packet)
#define YMS_TICKET() mo_w
#define YMS_PENDING(ticket) ((int32_t)(mo_r - (ticket)) < 0)
#define YMS_DROP() (mo_r = mo_w)
#include "ym/ym_midi_sync.h"
#undef YMS_SEND
#undef YMS_TICKET
#undef YMS_PENDING
#undef YMS_DROP
static struct ym_midi_sync ymidi_sync;
static void ymidi_output_block(void)     /* (ym/main.c, unchanged) */
{
    struct ym_midi_state v;
    uint32_t enabled = ymidi_out && ym_overload < 8u && !usb.ota_req && !usb.uboot_req;
    uint32_t ready = usb.config && !usb.suspended && !usb.detached;
    if (!ready)
        mo_r = mo_w;
    ym_midi_snapshot(&v);
    if (!yms_update(&ymidi_sync, &v, enabled, ready, usb.resets, ymidi_revision)) {
        v.playing = 0;
        for (uint32_t s = 0; s < 12u; s++)
            v.note[s] = -1;
    }
    if (ymidi_sync.recover)
        ymidi_output.panic = 9u;
    if (ymidi_sync.blocked)
        ymidi_clock_fault = 1;
    ymo_update(&ymidi_output, &v, enabled, ready, usb.resets, ymidi_revision, enabled ? ymidi_physical : 0,
               v.transpose);
}
/* ym_loop.c: USB MIDI in and the status request (yusb_service) */
#include "ym/ym_midi.c"
#undef __attribute__

/* ---------------------------------------------------------------- ym_loop.c fm1_main, redone --- */
static uint32_t fm1core_ey_seed = 20261026, fm1core_ey_boot_until;
/* the frame, every 20 ms (ym_loop.c: "if(fm1_ms-last_frame>=20u){...}"), unchanged but for the names */
static void fm1core_ey_frame(void)
{
    uint32_t pressed = 0, raw_pressed = fm1_input_edges(0);
    int32_t d;
    uint32_t oldtempo = ytempo, olddensity = ydensity, oldmutation = ymutation;
    int32_t oldtranspose = ytranspose;
    en_dbg.ui_frames++;
    for (uint32_t i = 0; i < NB; i++)
        if (raw_pressed & (1u << panel.btn[i]))
            pressed |= 1u << i;
    youtput_controls(pressed);
    ymidi_controls(pressed);
    if (pressed & (1u << B_PLAY))
        ymidi_play();
    if (pressed & (1u << B_HOME)) {
        ysong.enabled ^= 1u;
        ys_song_profile(&ysong, ysong_reset_pending ? 1u : ym_bar(), ysong_reset_pending ? 0u : ym_step());
        if (ysong.done)
            yplaying = 0;
        ys_song_apply();
    }
    if (pressed & (1u << B_REC)) {
        uint32_t f = irq_save();
        fm1core_ey_seed ^= fm1_ms + 0x9e3779b9u;
        ym_reseed(fm1core_ey_seed ? fm1core_ey_seed : 1);
        yclock.events = yclock.phase = 0;
        irq_restore(f);
        ypost();
        yrec_until = fm1_ms + 180u;
    }
    if (pressed & (1u << B_SEQ)) {
        ymutation = ymutation ? 0 : 35;
        ypost();
    }
    if (pressed & (1u << B_SAVE)) {
        if (ys_dirty) {
            yplaying = 0;
            ypost();
            ys_quiet_at = fm1_ms;
        }
        ys_retry(fm1_ms);
    }
    if (pressed & (1u << B_FX))
        yfx_kind[yinstrument] = (yfx_kind[yinstrument] + 1u) % 3u;
    if (pressed & (1u << B_ARP)) {
        ypsg ^= 1u;
        ym_psg_enable(ypsg);
    }
    d = fm1_enc_take(panel.enc[EN_SELECT]) * panel.dir[EN_SELECT];
    if (d) {
        int32_t next = ((int32_t)yinstrument + d) % 12;
        if (next < 0)
            next += 12;
        yinstrument = (uint32_t)next;
    }
    d = fm1_enc_take(panel.enc[EN_PRESET]) * panel.dir[EN_PRESET];
    if (d) {
        uint32_t value = (uint32_t)clamp((int32_t)ylevels[yinstrument] + d * 5, 0, 100);
        if (value != ylevels[yinstrument]) {
            ylevels[yinstrument] = value;
            ym_instrument_level(yinstrument, ys_song_level(&ysong, yinstrument, value));
            ys_changed(fm1_ms);
        }
    }
    d = fm1_enc_take(panel.enc[EN_ALGO]) * panel.dir[EN_ALGO];
    if (d) {
        uint32_t effect = yfx_kind[yinstrument];
        uint32_t value = (uint32_t)clamp((int32_t)yfx_values[yinstrument][effect] + d * 5, 0, 100);
        if (value != yfx_values[yinstrument][effect]) {
            yfx_values[yinstrument][effect] = value;
            ym_effect(yinstrument, effect, value);
            ys_changed(fm1_ms);
        }
    }
    d = fm1_enc_take(panel.enc[EN_K1]) * panel.dir[EN_K1];
    ytempo = (uint32_t)clamp((int32_t)ytempo + d, 80, 180);
    if (d) {
        yc_internal(&yclock);
        ypost();
    }
    d = fm1_enc_take(panel.enc[EN_K2]) * panel.dir[EN_K2];
    ydensity = (uint32_t)clamp((int32_t)ydensity + d * 2, 0, 100);
    d = fm1_enc_take(panel.enc[EN_K3]) * panel.dir[EN_K3];
    ymutation = (uint32_t)clamp((int32_t)ymutation + d * 2, 0, 100);
    d = fm1_enc_take(panel.enc[EN_K4]) * panel.dir[EN_K4];
    ytranspose = clamp(ytranspose + d, -12, 12);
    if (oldtempo != ytempo || olddensity != ydensity || oldmutation != ymutation || oldtranspose != ytranspose) {
        ypost();
        ys_changed(fm1_ms);
    }
    if (ys_due(fm1_ms, yplaying || fm1_in.notes || ymidi_keys)) {
        ys_state = YS_WRITING;
        ydisplay();
        lcd_sync();
        ys_commit(fm1_ms);
    }
    ys_song_service();
    yled_update();
    if (fm1core_ey_boot_until && ((int32_t)(fm1core_ey_boot_until - fm1_ms) > 0) && !pressed && !yplaying &&
        !fm1_in.notes && !ymidi_keys) {
        yui_boot_tick(1100u - (fm1core_ey_boot_until - fm1_ms));
    } else {
        fm1core_ey_boot_until = 0;
        ydisplay();
    }
}

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "Emerald YM"
#define FM1CORE_PL_FRAME_MS 20u           /* ym_loop.c: a frame every 20 ms */
#define FM1CORE_PL_UI_FRAME() fm1core_ey_frame()
#define FM1CORE_PL_UI_INPUT() ((void)0)   /* (between frames the loop only polls: fm1core_pl_loop) */
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* ym_leds.c's dim plane, fm1_led_dim_div 4 */
#define FM1CORE_PL_PALETTE 0u             /* fm1_main: palette_set(0) */
/* the device's default MASTER position: its ADC's IIR starts at 512 (ym_loop.c knob = 512 * 16) */
#define FM1CORE_PL_DEFAULT_MASTER 512
static int fm1core_ey_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || fm1core_pl_sx_is(f, n, 0x45u, 0x4Du);   /* (and the status request: 7D 45 4D ..) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_ey_sx_accept
#define FM1CORE_PL_SX_SERVICE() ((void)0) /* (yusb_service, in the loop below, is the frame's one dispatcher) */
static void led_pos_init(void) { yled_init(); }
static void fm1core_pl_flash_boot(void) {}   /* (ota_boot_cleanup: no update is ever staged here) */
static void fm1core_pl_app_boot(void)    /* fm1_main, after panel_init and yled_init */
{
    ym_init(fm1core_ey_seed);
    ys_load();
    yclock.bpm = ytempo;
    ym_psg_enable(ypsg);
    ys_song_reset();
}
static void fm1core_pl_ui_start(void)
{
    lcd_init();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    yui_boot();
    /* fm1_main: fm1_delay_ms(30), then the boot animation's 1100 ms (any press, PLAY or a key ends it) */
    fm1core_ey_boot_until = fm1_ms + 30u + 1100u;
}
/* ym/main.c render_block: one half (256 frames) through youtput_block (the master gain, GLO's USB-only fade), then
 * the MIDI out of that block. (The load measure needs the device's clock: 0 here) */
static void fm1core_pl_render(int32_t *lr, uint32_t n)
{
    en_dbg.in_audio = 1;
    for (uint32_t k = 0; k < n; k += REND_FRAMES)
        youtput_block(lr + 2u * k, REND_FRAMES, master_q12, yusb_only);
    ymidi_output_block();
    en_dbg.halves++;
    en_dbg.in_audio = 0;
}
static void fm1core_pl_master(int32_t knob)   /* fm1_main: k = knob / 16, master_q12 = k * k >> 8 */
{
    const uint32_t k = (uint32_t)(knob / 16);
    ymaster_adc = k;
    master_q12 = (k * k) >> 8;
}
static void fm1core_pl_loop(void)        /* fm1_main's loop, each pass, after MASTER and the UBOOT hold */
{
    yusb_service();
    ymidi_physical = fm1_in.notes;
    {
        static uint32_t previous = 0xffffffffu;
        uint32_t held = ym_overload >= 8u ? 0 : fm1_in.notes | ymidi_keys;
        if (held != previous) {
            ym_live_keys(held);
            previous = held;
        }
    }
    if ((ym_overload >= 8 || ymidi_clock_fault) && yplaying) {
        yplaying = 0;
        ypost();
    }
}
static void fm1core_pl_uboot_say(uint32_t left) { (void)left; }   /* (fm1_main shows no countdown) */
/* the lazy save now: ym_settings.c's record (OBJ_PROJ) as its quiet-time autosave writes it, at once (the device
 * waits for 3 s without playing or keys; a host's save does not wait) */
static int fm1core_pl_sync(void)
{
    if (!ys_dirty)
        return 1;
    ys_commit(fm1_ms);
    return !ys_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "playing %u bar %u instrument %u song %u midi_out %u save %u", (unsigned)yplaying,
             (unsigned)ym_bar(), (unsigned)yinstrument, (unsigned)ysong.enabled, (unsigned)ymidi_out,
             (unsigned)ys_state);
}

#include "plat_glue.h"
#include "exit_end.h"
