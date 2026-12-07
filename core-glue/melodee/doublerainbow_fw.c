/* SPDX-License-Identifier: GPL-3.0-only */
/* The firmware side of the Double Rainbow core: the firmware sources (doublerainbow_firmware.h) and the emu_fw_*
 * hooks the family's glue calls (melodee_glue.h), written against Double Rainbow 1.1's own power-on and main loop
 * (firmware/src/main.c fm1_main: Melodee 0.13.1's with dr_splash, dr_boot and dr_frame), with nothing of the
 * firmware changed. It is melodee_fw.c's (Melodee 1.5.1) with 0.13.1's main.c in the place of 1.5.1's: no CPU1
 * worker, no resource cache, no pattern_poll / wire_release; persist_boot before settings_init; the MASTER pot into
 * song.master_q12; Double Rainbow's screen while it is on.
 *
 * THE MAIN LOOP RUNS ON A COROUTINE (core-glue/common/coro.h), as in the Melodee core: main.c's fm1_main never
 * returns and waits (fm1_delay_ms(30), (400), the frame pacing `while (fm1_ms - m < 15) ui_input();`, panel_setup's
 * loops). me_main is that loop; it yields where the device waits and is resumed once per device millisecond by
 * frame() and idle(). An exit() on it (UBOOT) parks it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "fm1core.h"                      /* the panel's constants (EMU_*); before hostsim's __attribute__ */
#include "panel.h"                        /* (core-glue/common) fm1p_emu_hal_t */

typedef fm1p_emu_hal_t emu_hal_t;
emu_hal_t emu_hal;
/* hal/fm1_input.h FM1_KEYMAP: key id at (physical column, packed row bit), -1 = none */
const int8_t emu_keymap[6][EMU_NCOL] = FM1P_KEYMAP_INIT;

#include "doublerainbow_firmware.h"

/* ------------------------------------------------------------- flash --- */
static uint8_t emu_save_on_exit;
void emu_fw_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    emu_save_on_exit = (uint8_t)(save_on_exit != 0);
    fm1nor_options(flash_path, no_flash, headless, "build/doublerainbow/flash.bin");
}

/* the boot-loop guard: the firmware's bootguard record (core.h), as main.c fm1_cstart counts it: the second failed
 * boot in a row enters UBOOT. fail: the failed boots counted before this reset (< 0: a clean record) */
int emu_fw_boot_options(int fail, const char *reason, int stage)
{
    (void)reason;
    (void)stage;
    bootguard.magic = BOOTGUARD_MAGIC;
    if (fail >= 0) {
        bootguard.failed = (uint32_t)fail;
        bootguard.pending = 1;
    } else {
        bootguard.failed = bootguard.pending = 0;
    }
    return 1;
}
static int emu_boot_guard(void)                   /* main.c fm1_cstart; 1: UBOOT (halted) */
{
    if (bootguard.magic != BOOTGUARD_MAGIC) {
        bootguard.magic = BOOTGUARD_MAGIC;
        bootguard.failed = 0;
        bootguard.pending = 0;
    }
    if (bootguard.pending)
        bootguard.failed++;
    bootguard.pending = 1;
    if (bootguard.failed >= 2u) {
        bootguard.failed = 0;
        bootguard.pending = 0;
        printf("boot: UBOOT (two failed boots in a row)\n");
        fflush(stdout);
        exit(3);
        return 1;
    }
    return 0;
}

static void emu_fw_exit(void)                     /* at shutdown: a queued settings save written */
{
    if (emu_save_on_exit)
        persist_pending = 1;
    if (persist_pending)
        settings_poll();
}

/* main.c melodee_init (static there; main.c is the device's boot and cannot be built on the host): the parts with
 * their default sounds and patterns (TRK_DEF), as Melodee 0.13.1 has it. Verbatim (Double Rainbow 1.1). */
static void emu_melodee_init(void)
{
    uint32_t i;
    chain_defaults(&chain_config);
    pattern_init();
    for (i = 0; i < G_COUNT; i++)
        song.g[i] = GP[i].def;
    undo_depth++;                             /* (no undo copy of the power-on loads) */
    fm6_init();                               /* every track's FM6 patch: the init voice */
    cz_init();
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        track_defaults(t);
        set_engine_of(t, TRK_DEF[i][0]);
        apply_preset_to(t, TRK_DEF[i][1]);    /* with its sends */
        t->engine = t->eng_req;
        track_defaults_steps(t);              /* (a sound load never touches them) */
        if (TRK_DEF[i][2])
            load_pat16(t, PATTERNS[TRK_DEF[i][2] - 1u].note, PATTERNS[TRK_DEF[i][2] - 1u].flags);
        pat_sig[i] = steps_sig(t);            /* a default pattern, not the user's */
        pat_last[i] = TRK_DEF[i][2];
    }
    undo_depth--;
    song.sel = 0;
    song.master_q12 = 2048;
    ui.home = 1;
    ui.force = 1;
}

#define EMU_RELEASE_MS 9u            /* hal/fm1_input.h: a release needs ~9 ms open (FM1_DEB_RELEASE) */
static uint32_t in_btn, in_key;      /* the debounced state the tick delivers */
static uint32_t btn_ms[32], key_ms[32];
static uint8_t emu_uboot_left;       /* main.c's OCT- + OCT+ countdown (ui.uboot), for ui_info */
static fm1coro_t *emu_co;            /* the main loop (me_main) */

static void me_delay(uint32_t ms)    /* fm1_delay_ms on the coroutine */
{
    uint32_t t0 = fm1_ms;
    while (fm1_ms - t0 < ms)
        fm1coro_yield();
}

static void me_uboot(const char *what, const char *log)   /* main.c: the UBOOT screen, then the reset */
{
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 110, 240, &AF_M, what, T_THEME, 1);
    bootguard.pending = 0;                        /* intentional reset: not a failed boot */
    printf("doublerainbow: %s\n", log);
    exit(3);                                      /* (the device: usb_detach, fm1_enter_uboot); parks the loop */
}

/* main.c fm1_main from the timer's start: the wait, Calibration if OCT- + OCT+ are held, the GLO values as last used
 * and the BOOT project, Double Rainbow from power-on, the splash's end, then the loop. Its body in main.c's order;
 * built out with the hardware: usb_retry, ua_off_apply (USB audio), ota_session (the update; ed_service and
 * ota_service are in), cdc_task; the battery ADC (song.batt_raw stays 0) */
static void me_main(void *arg)
{
    int32_t knob = 512 * 16;
    (void)arg;
    me_delay(30);
    if ((fm1_in.buttons & 3u) == 3u) {
        panel_setup();                            /* OCT- + OCT+ held at power-on */
        settings_save();
    }
    glo_restore();                                /* CLK TUNE MIDI ROUT as last used, */
    project_boot();                               /* then the BOOT project or the template (theirs win) */
    dr_boot();                                    /* Double Rainbow from power-on (dr.c) */
    me_delay(400);
    lcd_fill(0, 0, 240, 240, T_BG);

    for (;;) {
        uint32_t m = fm1_ms;
        if (fm1_ms > 30000u && bootguard.pending) {   /* a crash or hang in the first 30 s counts */
            bootguard.pending = 0;
            bootguard.failed = 0;
        }
        {   /* the MASTER pot (ADC) through its IIR */
            int32_t a = emu_hal.master;
            uint32_t k10;
            a = a < 0 ? 0 : a > 1023 ? 1023 : a;
            knob += (a * 16 - knob) / 8;
            k10 = (uint32_t)(knob / 16);
            song.master_q12 = (k10 * k10) >> 8;   /* 0 .. ~4096 */
        }
        {   /* OCT- + OCT+ held 5 s: UBOOT; the countdown shows from 2 s, letting go cancels it */
            static uint32_t t0;
            uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
            if ((fm1_in.buttons & both) != both) {
                if (ui.uboot) {
                    ui.uboot = 0;
                    ui.force = 1;
                    ui_message("UPDATE CANCELLED");
                }
                t0 = fm1_ms;
            } else if (fm1_ms - t0 > 2000u && fm1_ms - t0 <= 5000u) {
                uint32_t left = (5000u - (fm1_ms - t0) + 999u) / 1000u;
                if (left != ui.uboot) {
                    ui.uboot = (uint8_t)left;
                    ui.force = 1;
                }
            } else if (fm1_ms - t0 > 5000u) {
                me_uboot("UBOOT", "OCT- + OCT+ held 5 s: UBOOT");
                return;
            }
            emu_uboot_left = ui.uboot;
        }
        cz_service();
        fm6_service();                            /* DX7 SysEx for FM6, a pending FM6 settings save */
        ed_service();                             /* web editor SysEx (doublerainbow_firmware.h: the managers) */
        ota_service();                            /* M-UPGRADE handshake (its update, usb.ota_req, never starts here) */
        usb.ota_req = 0;
        if (usb.uboot_req) {                      /* SysEx F0 22 24 35 7D F7: a core is not updated that way */
            usb.uboot_req = 0;
            printf("doublerainbow: UBOOT requested over USB: ignored (no update inside a core)\n");
        }
        melodee_dbg.ui_frames++;
        melodee_dbg.page = ui.page;
        melodee_dbg.home = ui.home;
        melodee_dbg.stage = 1;
        if (!dr_frame()) {                        /* Double Rainbow's screen while it is on (dr.c) */
            ui_input();
            glo_poll();                           /* a kept GLO value changed: the settings, later */
            settings_poll();                      /* queued settings save: only while stopped */
            melodee_dbg.stage = 2;
            ui_leds();
            ui_draw();
        } else
            settings_poll();                      /* (Double Rainbow's too: the kid's name, the website's) */
        melodee_dbg.stage = 9;
        while (fm1_ms - m < 15u) {                /* ~60 UI frames/s at most */
            fm1coro_yield();                      /* (the next device ms) */
            if (!drm.on)
                ui_input();
            ed_service();                         /* editor replies without waiting for the next frame */
        }
    }
}

void emu_fw_init(int demo)
{
    struct timespec ts;
    uint32_t i;
    (void)demo;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    emu_t0_ns = (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
    if (emu_hal.ready == 2u)                      /* simulated time (set before init) */
        emu_sim = 1;
    fm1core_exit_park = fm1coro_park;
    fm1sx_in_init(&fm1core_me_sxi, fm1core_me_sx_accept);
    fm1sx_out_reset(&fm1core_me_sxo);

    /* power-on, main.c fm1_cstart + fm1_main's order up to the timer's start: the guard, the flash (persist_boot:
     * settings, projects, pattern banks, user presets, the FM6 / CZ / Prophet banks), the settings applied, the
     * startup screen (dr_splash), the panel table, the parts, the audio, USB */
    if (emu_boot_guard())
        return;
    fm1nor_open();                                /* (common/nor.c: erased, then the stage or the file) */
    persist_boot();
    settings_init();
    dr_splash();                                  /* Double Rainbow's startup screen (dr.c) */
    if (melodee_dbg.magic != DBG_MAGIC) {
        memset(&melodee_dbg, 0, sizeof melodee_dbg);
        melodee_dbg.magic = DBG_MAGIC;
    }
    melodee_dbg.boots++;
    melodee_dbg.max_us = 0;
    melodee_dbg.in_audio = 0;
    panel_init();
    emu_melodee_init();
    audio_init();
    atexit(emu_fw_exit);
    usb.up = 1;                                   /* a host is there: MIDI out flows (usb.c midi_out_event) */
    usb.config = 1;
    for (i = 0; i < EMU_NB; i++)
        emu_hal.btn_id[i] = panel.btn[i];
    for (i = 0; i < EMU_NE - 1u; i++) {
        emu_hal.enc_id[i] = panel.enc[i];
        emu_hal.enc_dir[i] = panel.dir[i];
    }
    emu_hal.led_play_green = 0;                   /* (Melodee lights no green PLAY LED) */
    if (!emu_hal.master)
        emu_hal.master = 724;                     /* -> master_q12 2047, as melodee_init's 2048 */
    emu_hal.ready = 1;
    emu_co = fm1coro_new(me_main, NULL, 0);
    if (!emu_co) {
        printf("doublerainbow: no memory for the main loop's stack\n");
        exit(1);
        return;
    }
    fm1coro_resume(emu_co);                       /* (up to its first wait: the 30 ms after the timer's start) */
}

/* the 1 ms timer (fm1_input_tick's edges): a press is an edge at once, a release only after the key was held
 * EMU_RELEASE_MS; the buttons' release edges too (hal/fm1_input.h fm1_in.released: dr.c's taps) */
void emu_fw_tick(uint32_t ms)
{
    uint32_t b, k, i, down;
    if (emu_sim)
        emu_sim_ms = ms;
    if ((int32_t)(ms - fm1_ms) > 0)
        fm1_ms = ms;
    b = emu_hal.buttons | emu_hal.buttons_tap;
    emu_hal.buttons_tap = 0;
    k = emu_hal.keys | emu_hal.keys_tap;
    emu_hal.keys_tap = 0;
    down = b & ~in_btn;
    for (i = 0; i < EMU_NBTN; i++) {
        uint32_t m = 1u << i;
        if (down & m)
            btn_ms[i] = ms;
        else if ((in_btn & m) && !(b & m) && ms - btn_ms[i] < EMU_RELEASE_MS)
            b |= m;                               /* (held at least the debounce time) */
    }
    host_released |= in_btn & ~b;
    in_btn = b;
    host_pressed |= down;
    down = k & ~in_key;
    for (i = 0; i < EMU_NKEY; i++) {
        uint32_t m = 1u << i;
        if (down & m)
            key_ms[i] = ms;
        else if ((in_key & m) && !(k & m) && ms - key_ms[i] < EMU_RELEASE_MS)
            k |= m;
    }
    in_key = k;
    host_notes |= down;
    fm1_in.buttons = in_btn;
    fm1_in.notes = in_key;
    for (i = 0; i < EMU_NENC; i++) {
        int32_t s = emu_hal.enc[i];
        emu_hal.enc[i] = 0;
        host_enc[i] += s;
    }
}

static void emu_fw_run(void)
{
    if (emu_co && !fm1core_halted())
        fm1coro_resume(emu_co);
}
void emu_fw_frame(void) { emu_fw_run(); }
void emu_fw_idle(void) { emu_fw_run(); }
static void emu_fw_free(void)
{
    if (emu_co)
        fm1coro_free(emu_co);
    emu_co = 0;
}

void emu_fw_audio(int16_t *out, uint32_t frames)  /* the ALNK0 ISR, one half buffer per EMU_BLOCK */
{
    uint32_t f, i;
    for (f = 0; f + HALF_FRAMES <= frames; f += HALF_FRAMES) {
        const int32_t *h;
        if (fm1nor_stall_take()) {                /* a flash erase on the device: IRQs off, the buffer zeroed */
            for (i = 0; i < HALF_WORDS; i++)
                out[2u * f + i] = 0;
            continue;
        }
        emu_half ^= 1u;
        fm1_alnk0_irq();
        h = &abuf[emu_half * HALF_WORDS];
        for (i = 0; i < HALF_WORDS; i++) {        /* 24-bit (Q15 << OUT_SHIFT) -> Q15 = 0 dBFS */
            int32_t v = h[i] >> OUT_SHIFT;
            out[2u * f + i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    }
}

int emu_fw_midi_in(uint32_t pkt)
{
    if (MQ - (mi_w - mi_r) < EP1_ROOM - 16u)      /* (usb.c ep1_take: room kept for TRS MIDI) */
        return 0;
    if (fm1sx_in_would_refuse(&fm1core_me_sxi, pkt))
        return 0;
    midi_in_event(pkt);
    fm1sx_in_pkt(&fm1core_me_sxi, pkt);
    return 1;
}

int emu_fw_midi_out_take(uint32_t *pkt)
{
    if (fm1sx_take(&fm1core_me_sxo, pkt))
        return 1;                                 /* (usb.c ep1_tx: SysEx first, never split by notes) */
    if (mo_r == mo_w)
        return 0;
    *pkt = midi_out_q[mo_r % MQ];
    mo_r++;
    return 1;
}

void emu_fw_dump(void)
{
    uint32_t c, i;
    printf("fm1_in: notes %07X buttons %04X  fm1_ms %u  pending edges %04X / notes %07X\n",
           (unsigned)fm1_in.notes, (unsigned)fm1_in.buttons, (unsigned)fm1_ms, (unsigned)host_pressed,
           (unsigned)host_notes);
    printf("  leds:");
    for (c = 0; c < FM1_NCOL; c++)
        printf(" %02X/%02X/%02X", fm1_led[c], fm1_led_dim[0][c], fm1_led_dim[1][c]);
    printf("  (lit/keys/buttons per column; masks %u %u)\n", fm1_led_dim_mask[0], fm1_led_dim_mask[1]);
    for (i = 0; i < NTRK; i++) {
        uint32_t v, n = 0;
        for (v = 0; v < NVOICE; v++)
            n += trk[i].v[v].active;
        printf("  part %u%s: %s preset %u, voices %u, level %d\n", (unsigned)i + 1u, i == song.sel ? "*" : "",
               ENGINES[eng_idx(trk[i].engine)]->name, (unsigned)trk[i].preset, (unsigned)n, (int)trk[i].p[P_LEVEL]);
    }
    printf("  double rainbow %u, character %u; playing %u bpm %d page %u home %u master_q12 %u  midi in %u out %u\n",
           (unsigned)drm.on, (unsigned)dr.ch, (unsigned)song.playing, (int)song.g[G_BPM], (unsigned)ui.page,
           (unsigned)ui.home, (unsigned)song.master_q12, (unsigned)(mi_w - mi_r), (unsigned)(mo_w - mo_r));
    printf("  flash: %s, %u writes, %u erases with the audio stalled (%u blocks)%s\n",
           fm1nor_path()[0] ? fm1nor_path() : "RAM only", (unsigned)fm1nor_dirty(), (unsigned)fm1nor_stalls(),
           (unsigned)fm1nor_stall_blocks(), persist_pending ? ", a settings save pending" : "");
}

void emu_fw_ui_info(char *buf, uint32_t n)        /* the screen the last frame drew */
{
    if (drm.on)
        snprintf(buf, n, "double rainbow: character %u codex %u page %u uboot %u", (unsigned)dr.ch,
                 (unsigned)drm.codex, (unsigned)drm.page, (unsigned)emu_uboot_left);
    else
        snprintf(buf, n, "melodee: %s page %u '%s' part %u menu %u msg '%s' uboot %u", ui.home ? "home" : "page",
                 (unsigned)ui.page, ui.home ? "HOME" : cur_page()->title, (unsigned)song.sel + 1u, (unsigned)ui.menu,
                 ui.msg_t ? ui.msg : "", (unsigned)emu_uboot_left);
}

void emu_fw_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = shed_count;
    *cpu_pct = song.cpu_q8 * 100u / 256u;
}
