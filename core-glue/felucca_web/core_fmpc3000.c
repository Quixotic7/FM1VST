/* SPDX-License-Identifier: GPL-3.0-only */
/* The FMPC3000 core (https://github.com/jazzyrhythmer/fmpc3000, the pinned, unmodified submodule cores/fmpc3000):
 * Jazzy Rhythmer's four-sample chop sampler (eight SAMPL tracks over four user sample slots, chops on the keys, the
 * step sequencer with MPC3000-style swing and per-step locks); a fork of DEADACTIVE's Hortator, on Felucca. It has no
 * web/emu/felucca_web.c (so not fw_core.h): the unit is the simulator its tests use, tests/sim_core.c over
 * tests/sim_host.h (felucca.c's list of sources in its order, with the HAL as state the host drives;
 * docs/SIMULATOR.md), #included unmodified and driven as core_freitakt.c (another Hortator fork) drives its own:
 *
 *   ABI                  the simulator
 *   options / init       hflash (its 1 MiB in RAM): erased, then the staged bytes or a file; then main.c fm1_main's
 *                        own boot, not sim_init's, which leaves out draw_boot_title (the FMPC3000 start screen). Nor
 *                        its web-only parts: no first-visit demo (sim_demo.c: generated loops in the user slots and
 *                        four demo projects), no "returning visitor" load of slot 1 (the device boots the last saved
 *                        project, project_boot, or its power-on kit with empty patterns and EMPTY sample slots: a
 *                        fresh FMPC3000 is silent until the web editor uploads samples). The first UI frame is
 *                        430 ms after power-on, as fm1_main's waits have it
 *   frame / idle         the panel into fm1_in / sim_enc_acc / sim_master_raw (as sim_btn, sim_key, sim_enc,
 *                        sim_master), then ONE device millisecond: sim_render of the 44.1 samples due (the clock: the
 *                        audio ISR once per half, the main loop's UI frame every 15 ms of audio, sim_frame), TIMER5's
 *                        mout_tick, the main loop's services, the LEDs and the LCD out
 *   audio(128)           the ring sim_render filled (abuf's 24-bit Q15 << OUT_SHIFT), as s16 >> OUT_SHIFT: Q15 =
 *                        0 dBFS, as the felucca_web family
 *   midi_in              usb_app8.c midi_in_event (the device's EP1 path: channel messages and clock into the ring
 *                        the audio ISR drains, SysEx bytes to sysex_byte: its UBOOT key)
 *   midi_out_take        usb_app8.c midi_out_q (usb.config = 1: a host is there)
 *   flash / flash_dirty  hflash / a count of the frames whose erases or programs marked a sector (sim_dirty)
 *   flash_sync           settings_poll (a settings save or MIDI LEARN's map left for the STOP): written as soon as
 *                        the transport is stopped. Projects, samples and chop cuts are written when SAVEd / uploaded
 *                        (no autosave)
 *
 * Added here (what the simulator leaves out of felucca.c and main.c):
 *   - TIMER5's mout_tick: without it the sequencer's MIDI OUT, the MIDI KEYBOARD, SYNC and THRU send nothing;
 *   - ui_input between the frames (main.c's 15 ms wait), here once a millisecond;
 *   - the web editor (editor_proto.h, editor_backup.c, editor_pattern.c, editor_sample.c, editor.c: Hortator's
 *     protocol "HT", F0 7D 48 54 .., web/EDITOR_PROTOCOL.md, with the sample uploads) and its ED_RESTORE_LOCK, as
 *     felucca.c includes them. The simulator builds FELUCCA_OTA 0, so usb_app8.c's SysEx frame and out ring are out
 *     and the glue's stand in (common/sysex.h; a larger out ring). Where an update's SysEx pauses midi_out.c on the
 *     device (mout_paused), nothing pauses here;
 *   - the M-UPGRADE identity: the firmware's own ota.c (common/sysex_ota.h), answering the updater's handshake with
 *     FELUCCA_ID "FM-1_3000", tools/build.py's PRODUCT (FMPC3000's own on the Hub; the release workflow builds
 *     without --release, so not FM-1_9XY). No update;
 *   - OCT- + OCT+ held 5 s (UBOOT = exit(3), its countdown as main.c's ui_say), and the UBOOT SysEx key
 *     (F0 22 24 35 7D F7, usb.uboot_req), ignored.
 * Not here: the boot guard (main.c fm1_cstart), OCT- + OCT+ held at power-on (panel_setup, HARDWARE CALIBRATION: a
 * busy-wait), USB audio (FELUCCA_UAC 0: 2 or 10 channels on the device), TRS MIDI IN (uart_midi_poll is never
 * called), the serial console, Bluetooth (FELUCCA_BLE 0: the plain package, not the "+ Bluetooth MIDI" one). The
 * battery reads full and the JEDEC id is the first FM-1's, the simulator's values.
 * The version: FELUCCA_VERSION "DRUM-<VERSION.txt>" (core_fmpc3000.cmake), as tools/build.py gives it.
 *
 * Macros and statics here are fm1core_fpc_-prefixed (the firmware is in this unit). */
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"                      /* the panel (before sim_host.h's __attribute__ macro) */
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the staged bytes (fm1nor_stage) */
#include "version.h"
#include "exit.h"                         /* exit / atexit -> fm1core_exit / fm1core_atexit (common/exit.h) */
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */
#include "sysex.h"                        /* (core-glue/common) the frame buffer and the reply ring */

#define FELUCCA_ID "FM-1_3000"           /* tools/build.py PRODUCT (felucca.c's default): the package identity */
#define ED_RESTORE_LOCK 1                 /* felucca.c: seq.c / ui.c refuse edits while the editor restores */

#include "../../cores/fmpc3000/tests/sim_core.c"   /* the simulator's core: sim_host.h, the firmware, sim_demo / lab */

/* ------------------------------- the web editor and the M-UPGRADE identity --- */
static fm1sx_in_t fm1core_fpc_sxi;
static fm1sx_out_t fm1core_fpc_sxo;
static int fm1core_fpc_sx_accept(const uint8_t *f, uint32_t n)   /* the editor's 7D "HT", the updater's 00 32 */
{
    return fm1sx_is_mupg(f, n) || (n >= 3u && f[0] == 0x7Du && f[1] == 0x48u && f[2] == 0x54u);
}
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1sx_send(&fm1core_fpc_sxo, p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_fpc_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_fpc_sxi); }
#define FM1SX_OTA_TRANSPORT_DONE 1
#define SXQ FM1SX_OUT_PKTS                /* editor.c ed_ring_ok: a push only into a half-empty ring */
#define so_w (fm1core_fpc_sxo.w)
#define so_r (fm1core_fpc_sxo.r)
#define FM1SX_OTA_C "../../cores/fmpc3000/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_fpc_sxi
#define FM1SX_OTA_OUT fm1core_fpc_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
/* felucca.c's list, in its order */
#include "../../cores/fmpc3000/firmware/src/editor_proto.h"
#include "../../cores/fmpc3000/firmware/src/editor_backup.c"
#include "../../cores/fmpc3000/firmware/src/editor_pattern.c"
#include "../../cores/fmpc3000/firmware/src/editor_sample.c"
#include "../../cores/fmpc3000/firmware/src/editor.c"
#undef so_w
#undef so_r
#undef SXQ

#include "exit_end.h"

/* ---- the glue's state (hidden: reached only through the descriptor) ---- */
fm1panel_t fm1core_fpc_panel;
#define FM1CORE_FPC_PANEL (&fm1core_fpc_panel)
#define FM1CORE_FPC_BOOT_MS 430u          /* main.c fm1_main: 30 + 400 ms between the start screen and the loop */
#define FM1CORE_FPC_RING 4096u            /* frames (a power of two): a millisecond renders 44 or 45 */
static uint8_t fm1core_fpc_ready;
static uint32_t fm1core_fpc_devms;         /* device milliseconds run */
static uint64_t fm1core_fpc_rendered;      /* samples sim_render produced */
static int16_t fm1core_fpc_ring[2u * FM1CORE_FPC_RING];
static uint32_t fm1core_fpc_rw, fm1core_fpc_rr;
static uint32_t fm1core_fpc_writes;       /* frames in which the firmware erased or programmed */

/* ------------------------------------------------------------- flash --- */
/* the image is the simulator's hflash: erased at power-on, then the staged bytes (ABI 2) or a file, read at power-on
 * and rewritten whole after a millisecond in which the firmware wrote and at shutdown */
static char fm1core_fpc_path[1024];        /* "" RAM only, FM1CORE_FLASH_STAGED, or the file */
static uint32_t fm1core_fpc_file_writes;
static void fm1core_fpc_note_writes(void) /* sim_dirty's marks (st_erase / st_prog) into the count, cleared */
{
    uint32_t i, any = 0;
    for (i = 0; i < sizeof sim_dirty / sizeof sim_dirty[0]; i++)
        any |= sim_dirty[i];
    if (any) {
        fm1core_fpc_writes++;
        sim_flash_clean();
    }
}
static void fm1core_fpc_file_write(void)
{
    FILE *f;
    fm1core_fpc_note_writes();
    if (!fm1core_fpc_path[0] || !strcmp(fm1core_fpc_path, FM1CORE_FLASH_STAGED) ||
        fm1core_fpc_file_writes == fm1core_fpc_writes)
        return;
    f = fopen(fm1core_fpc_path, "wb");
    if (f) {
        fwrite(hflash, 1, sizeof hflash, f);
        fclose(f);
    }
    fm1core_fpc_file_writes = fm1core_fpc_writes;
}
static void fm1core_fpc_flash_open(void)  /* the power-on */
{
    sim_flash_reset();
    if (!strcmp(fm1core_fpc_path, FM1CORE_FLASH_STAGED)) {
        uint32_t n = fm1nor_stage_len();
        if (n > sizeof hflash)
            n = sizeof hflash;
        if (n && fm1nor_stage_bytes())
            memcpy(hflash, fm1nor_stage_bytes(), n);
    } else if (fm1core_fpc_path[0]) {
        FILE *f = fopen(fm1core_fpc_path, "rb");
        if (f) {
            size_t got = fread(hflash, 1, sizeof hflash, f);
            (void)got;                    /* (short: the rest stays erased) */
            fclose(f);
        }
    }
    fm1core_fpc_file_writes = fm1core_fpc_writes;
}
static void fm1core_fpc_cleanup(void)     /* exit / shutdown: the file current, later writes RAM only */
{
    fm1core_fpc_file_write();
    fm1core_fpc_path[0] = 0;
}

/* -------------------------------------------------------------- UBOOT --- */
/* main.c's loop: OCT- + OCT+ held 5 s (a countdown in the top bar from 2 s, letting go cancels it), and the UBOOT
 * SysEx (usb.uboot_req), which a core does not act on */
static uint32_t fm1core_fpc_uboot_t0, fm1core_fpc_uboot_shown;
static int fm1core_fpc_uboot(void)        /* 1: UBOOT (the core halts) */
{
    const uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
    if ((fm1_in.buttons & both) != both) {
        if (fm1core_fpc_uboot_shown)
            ui_say("UPDATE MODE ", "CANCELLED");
        fm1core_fpc_uboot_shown = 0;
        fm1core_fpc_uboot_t0 = fm1_ms;
    } else if (fm1_ms - fm1core_fpc_uboot_t0 > 2000u && fm1_ms - fm1core_fpc_uboot_t0 <= 5000u) {
        uint32_t left = (5000u - (fm1_ms - fm1core_fpc_uboot_t0) + 999u) / 1000u;
        if (left != fm1core_fpc_uboot_shown) {
            char d[4] = {(char)('0' + left), '.', '.', 0};
            ui_say("UPDATE MODE IN ", d);
            fm1core_fpc_uboot_shown = left;
        }
    } else if (fm1_ms - fm1core_fpc_uboot_t0 > 5000u) {
        lcd_fill(0, 0, 240, 240, C_BLACK);
        draw_text_box(0, 110, 240, &FONT_S, "UBOOT", RGB(80, 120, 255), 1);
        printf("%s: OCT- + OCT+ held 5 s: UBOOT\n", FM1CORE_ID);
        fm1core_exit(3);                  /* (the device: fm1_enter_uboot) */
        return 1;
    }
    if (usb.uboot_req) {                  /* SysEx F0 22 24 35 7D F7: the device resets into the ROM's USB boot (an
                                           * installer's first step); a core is not updated that way: ignored */
        usb.uboot_req = 0;
        printf("%s: UBOOT requested over USB: ignored (no update inside a core)\n", FM1CORE_ID);
    }
    return 0;
}

/* ------------------------------------------------------------- input --- */
/* the panel into the simulator's input, as sim_btn / sim_key / sim_enc / sim_master take it: held masks with the
 * press edges latched until the UI takes them (a tap: pressed now, released at the next ms), the detents by matrix
 * encoder (the panel's enc[] is already by matrix id with each role's direction), MASTER as the ADC */
static void fm1core_fpc_in(void)
{
    fm1panel_t *p = FM1CORE_FPC_PANEL;
    const uint32_t b = (p->buttons | fm1p_take_button_taps(p)) & 0x3FFFu;
    const uint32_t k = (p->keys | fm1p_take_key_taps(p)) & ((1u << 27) - 1u);
    uint32_t i;
    fm1_in.pressed |= b & ~fm1_in.buttons;
    fm1_in.buttons = b;
    fm1_in.notes_pressed |= k & ~fm1_in.notes;
    fm1_in.notes = k;
    for (i = 0; i < FM1P_NENC; i++)
        sim_enc_acc[i] += fm1p_take_enc(p, i);
    if (p->master > 0)
        sim_master_raw = (uint32_t)(p->master > 1023 ? 1023 : p->master);
}

/* ------------------------------------------------------------- output --- */
/* the LEDs as levels. MENU > BACKLIGHT OFF (led_dim_on 0): fm1_led, lit or dark. Otherwise the UI's four layers per
 * column (led_dim.c led_lay: full, mid, glow, breath), which the device's scan turns into PWM: full LIT, mid (25 % of
 * the frames) MID, the glow DIM (BACKLIGHT DIM HI) or faint (DIM LO), the breath its level now (led_dim.c's curve:
 * dark .. ~60 % of lit and back in LED_BR_FRAMES frames of ~1.1 ms, from its peak) */
#define FM1CORE_FPC_GLOW_LO 24u
static uint32_t fm1core_fpc_br_t0;
static uint8_t fm1core_fpc_br_on;
static uint32_t fm1core_fpc_breath(void)
{
    uint32_t c, any = 0, x;
    for (c = 0; c < FM1_NCOL; c++)
        any |= led_lay[c] >> 24;
    if (!led_dim_on || !any) {
        fm1core_fpc_br_on = 0;
        return 0;
    }
    if (!fm1core_fpc_br_on) {
        fm1core_fpc_br_on = 1;
        fm1core_fpc_br_t0 = fm1_ms;
    }
    x = (LED_BR_FRAMES / 2u + (fm1_ms - fm1core_fpc_br_t0) * 10u / 11u) & (LED_BR_FRAMES - 1u);
    return led_br_level(x) * 255u >> 16;
}
static uint8_t fm1core_fpc_led(uint32_t c, uint32_t r, uint32_t breath)
{
    const uint32_t bit = 1u << r;
    uint32_t lay, lv = 0;
    if (!led_dim_on)
        return (fm1_led[c] & bit) ? FM1P_LED_LIT : FM1P_LED_OFF;
    lay = led_lay[c];
    if (lay & bit)
        return FM1P_LED_LIT;
    if ((lay >> 8) & bit)
        lv = FM1P_LED_MID;
    if (((lay >> 16) & bit) && led_glow_w) {
        const uint32_t g = led_glow_w <= LED_GLOW_LO ? FM1CORE_FPC_GLOW_LO : FM1P_LED_DIM;
        if (g > lv)
            lv = g;
    }
    if (((lay >> 24) & bit) && breath > lv)
        lv = breath;
    return (uint8_t)(lv > 255u ? 255u : lv);
}
static void fm1core_fpc_out(void)
{
    fm1panel_t *p = FM1CORE_FPC_PANEL;
    const uint32_t br = fm1core_fpc_breath();
    uint32_t c, l;
    for (c = 0; c < FM1_NCOL; c++)
        for (l = 0; l < FM1P_NLINE; l++)
            p->led[c][l] = fm1core_fpc_led(c, l + 1u, br);
    p->led_play_green = p->led[FM1P_PLAY_GREEN_POS >> 3][(FM1P_PLAY_GREEN_POS & 7u) - 1u];
    fm1p_lcd_out_native(p, fb);           /* (fb is native RGB565: lcd_blit swaps the canvas's bytes into it) */
    fm1core_fpc_note_writes();
    if (fm1core_fpc_file_writes != fm1core_fpc_writes)
        fm1core_fpc_file_write();
}

/* ------------------------------------------------------- entry points --- */
int fm1core_fpc_halted(void) { return fm1core_halted(); }
void fm1core_fpc_shutdown(void) { fm1core_run_exit(); }

void fm1core_fpc_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    const char *p = no_flash || (headless && !flash_path) ? "" : flash_path ? flash_path : "build/" FM1CORE_ID "/flash.bin";
    (void)save_on_exit;                   /* (every write reaches the image at once; shutdown flushes the file) */
    snprintf(fm1core_fpc_path, sizeof fm1core_fpc_path, "%s", p);
    fm1core_exit_cleanup = fm1core_fpc_cleanup;
}

/* at shutdown (the core's exit handlers): what the firmware left for the STOP is written if it is stopped
 * (settings_poll), and the file flushed (fm1core_fpc_cleanup) */
static void fm1core_fpc_at_exit(void)
{
    if (fm1core_fpc_ready && flash_ok)
        settings_poll();
}

void fm1core_fpc_init(int demo)
{
    fm1panel_t *p = FM1CORE_FPC_PANEL;
    uint32_t i;
    (void)demo;
    fm1core_exit_cleanup = fm1core_fpc_cleanup;
    fm1sx_in_init(&fm1core_fpc_sxi, fm1core_fpc_sx_accept);
    fm1sx_out_reset(&fm1core_fpc_sxo);
    fm1core_fpc_flash_open();
    if (p->master > 0)                    /* (0: the simulator's default, 800) */
        sim_master_raw = (uint32_t)(p->master > 1023 ? 1023 : p->master);
    fm1core_fpc_in();                     /* held at power-on: SEQ is SAFE START (ui.c safe_start_check) */
    /* the power-on: main.c fm1_main's order */
    persist_boot();
    settings_init();
    lcd_init();
    draw_boot_title();                    /* ui_menu.c: the FMPC3000 start screen */
    memset(&felucca_dbg, 0, sizeof felucca_dbg);
    felucca_dbg.magic = DBG_MAGIC;
    felucca_dbg.boots = 1;
    panel_init();
    drum_boot_init();                     /* (main.c felucca_init: the last saved project, project_boot) */
    audio_init();
    usb.up = 1;                           /* a host is there: MIDI out flows (usb_app8.c midi_out_event) */
    usb.config = 1;
    sim_knob = (int32_t)sim_master_raw * 16;   /* (MASTER settled: no glide from the middle) */
    sim_next_frame = (uint64_t)FM1CORE_FPC_BOOT_MS * FS / 1000u;   /* (fm1_main's waits: the first UI frame after
                                           * them, the audio and the panel running) */
    fm1core_fpc_note_writes();
    fm1core_fpc_file_writes = fm1core_fpc_writes;   /* (the boot's own writes, if any, reach the file at the next one) */
    fm1core_atexit(fm1core_fpc_at_exit);
    for (i = 0; i < FM1P_NB; i++)
        p->btn_id[i] = panel.btn[i];
    for (i = 0; i < FM1P_NE - 1u; i++) {
        p->enc_id[i] = panel.enc[i];
        p->enc_dir[i] = (int8_t)(panel.dir[i] < 0 ? -1 : 1);
    }
    p->master = (int32_t)sim_master_raw;
    fm1core_fpc_uboot_t0 = fm1_ms;
    fm1core_fpc_ready = 1;
    p->ready = 1;
    fm1core_fpc_out();
}
void fm1core_fpc_tick(uint32_t ms) { (void)ms; }
static void fm1core_fpc_ms_run(void)      /* frame / idle: the input, the device's millisecond, the output */
{
    uint64_t due;
    uint32_t k, frames = felucca_dbg.ui_frames;
    if (fm1core_halted() || !fm1core_fpc_ready)
        return;
    fm1core_fpc_in();
    if (fm1core_fpc_uboot())
        return;
    fm1core_fpc_devms++;
    due = (uint64_t)fm1core_fpc_devms * FS / 1000u;
    while (fm1core_fpc_rendered < due) {
        uint32_t n = (uint32_t)(due - fm1core_fpc_rendered);
        if (n > SIM_MAX_FRAMES)
            n = SIM_MAX_FRAMES;
        sim_render(n);
        for (k = 0; k < n; k++) {
            const uint32_t i = (fm1core_fpc_rw++ % FM1CORE_FPC_RING) * 2u;
            int32_t l = (int32_t)(sim_out[2u * k] * 8388608.0f) >> OUT_SHIFT;
            int32_t r = (int32_t)(sim_out[2u * k + 1u] * 8388608.0f) >> OUT_SHIFT;
            fm1core_fpc_ring[i] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
            fm1core_fpc_ring[i + 1u] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
        }
        fm1core_fpc_rendered += n;
    }
    if (fm1core_fpc_rw - fm1core_fpc_rr > FM1CORE_FPC_RING)   /* (never in the ABI's order: audio() keeps up) */
        fm1core_fpc_rr = fm1core_fpc_rw - FM1CORE_FPC_RING;
    /* TIMER5's 10 ticks of this millisecond (felucca.c fm1_timer5_irq): what midi_out.c scheduled (MIDI OUT, SYNC's
     * clock, THRU, the MIDI KEYBOARD) into the USB ring. It times an event for when the DAC plays it, a half buffer
     * after its render began; here the render's sound goes out at once, so the ticks run that half ahead */
    for (k = 0; k < 10u; k++)
        mout_tick((uint32_t)((((uint64_t)fm1core_fpc_devms - 1u) * 10u + k) * MOUT_TICK) + MOUT_HALF_TICKS, 0);
    /* main.c's loop: the 15 ms wait after a frame (ui_input, ed_service), the services */
    if (felucca_dbg.ui_frames) {          /* (not before the first frame: fm1_main's power-on waits) */
        if (felucca_dbg.ui_frames == frames)
            ui_input();
        ed_service();                     /* the web editor */
        ota_service();                    /* the M-UPGRADE handshake */
    }
    fm1core_fpc_out();
}
void fm1core_fpc_frame(void) { fm1core_fpc_ms_run(); }
void fm1core_fpc_idle(void) { fm1core_fpc_ms_run(); }
void fm1core_fpc_audio(int16_t *out, uint32_t frames)
{
    uint32_t k;
    if (fm1core_halted() || !fm1core_fpc_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        return;
    }
    for (k = 0; k < frames; k++) {
        if (fm1core_fpc_rr == fm1core_fpc_rw) {
            out[2u * k] = out[2u * k + 1u] = 0;
            continue;
        }
        {
            const uint32_t i = (fm1core_fpc_rr++ % FM1CORE_FPC_RING) * 2u;
            out[2u * k] = fm1core_fpc_ring[i];
            out[2u * k + 1u] = fm1core_fpc_ring[i + 1u];
        }
    }
}
int fm1core_fpc_midi_in(uint32_t pkt)
{
    if (fm1core_halted() || !fm1core_fpc_ready)
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (MQ - (mi_w - mi_r) < 8u)          /* (usb_app8.c ep1_take: room kept for TRS MIDI) */
        return 0;
    if (fm1sx_in_would_refuse(&fm1core_fpc_sxi, pkt))
        return 0;                         /* (a frame waits for the main loop: this one after it) */
    midi_in_event(pkt);                   /* (as the device's endpoint takes it) */
    fm1sx_in_pkt(&fm1core_fpc_sxi, pkt);
    return 1;
}
int fm1core_fpc_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted())
        return 0;
    if (fm1sx_take(&fm1core_fpc_sxo, pkt))
        return 1;                         /* (usb_app8.c ep1_tx: SysEx first, never split by notes) */
    if (mo_r == mo_w)
        return 0;
    *pkt = midi_out_q[mo_r % MQ];
    mo_r++;
    return 1;
}
void fm1core_fpc_dump(void)
{
    uint32_t c, i;
    printf("%s: fm1_ms %u  buttons %04X notes %07X  master %u  led_dim %u\n", FM1CORE_ID, (unsigned)fm1_ms,
           (unsigned)fm1_in.buttons, (unsigned)fm1_in.notes, (unsigned)sim_master_raw, (unsigned)led_dim_on);
    printf("  leds fm1_led/led_lay:");
    for (c = 0; c < FM1_NCOL; c++)
        printf(" %02X/%08X", fm1_led[c], (unsigned)led_lay[c]);
    printf("\n");
    for (i = 0; i < NTRK; i++)
        printf("  track %u%s: model %s, level %d\n", (unsigned)i + 1u, i == song.sel ? "*" : "",
               N_MODEL[(uint32_t)trk[i].p[P_MODEL] % NMODELS], (int)trk[i].p[P_LEVEL]);
    printf("  playing %u page %u home %u master_q12 %u cpu %u%% sheds %u  midi in %u out %u\n",
           (unsigned)song.playing, (unsigned)ui.page, (unsigned)ui.home, (unsigned)song.master_q12,
           (unsigned)(song.cpu_q8 * 100u / 256u), (unsigned)song.sheds, (unsigned)(mi_w - mi_r),
           (unsigned)(mo_w - mo_r));
    printf("  flash: %s, %u writes%s\n", fm1core_fpc_path[0] ? fm1core_fpc_path : "RAM only",
           (unsigned)fm1core_fpc_writes, ui.persist_pending ? ", a settings save pending" : "");
}
void fm1core_fpc_ui_info(char *buf, uint32_t n)   /* the screen the last frame drew */
{
    snprintf(buf, n, "%s page %u '%s' track %u menu %u msg '%s' playing %u", ui.home ? "home" : "page",
             (unsigned)ui.page, ui.home ? "HOME" : cur_page()->title, (unsigned)song.sel + 1u, (unsigned)ui.menu,
             ui.msg_t ? ui.msg : "", (unsigned)song.playing);
}
void fm1core_fpc_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = song.sheds;
    *cpu_pct = song.cpu_q8 * 100u / 256u;
}
const int8_t *fm1core_fpc_keymap(void) { return &FM1_KEYMAP[0][0]; }

/* ---- the flash (fm1core.h ABI 2) ---- */
uint8_t *fm1core_fpc_flash(void) { return hflash; }
uint32_t fm1core_fpc_flash_dirty(void)
{
    fm1core_fpc_note_writes();
    return fm1core_fpc_writes;
}
int fm1core_fpc_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
/* make the image current: what settings_poll writes once the transport stops (a settings save asked for while
 * playing, MIDI LEARN's map). 1: current; 0: the firmware defers a write (the transport runs) */
int fm1core_fpc_flash_sync(void)
{
    int ok;
    if (fm1core_halted() || !fm1core_fpc_ready || !flash_ok)
        return 1;
    settings_poll();
    ok = !ui.persist_pending && !ui.ml.save;
    fm1core_fpc_file_write();
    return ok;
}
