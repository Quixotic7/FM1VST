/* SPDX-License-Identifier: GPL-3.0-only */
/* MC-1 (https://github.com/dspaudio/mc-1, the pinned, unmodified submodule cores/mc-1 at tag v1.2.0 = 10a2240:
 * GPL-3.0-only): the core unit. MC-1 is its own groovebox (an LA-PCM / acid / synthesized-drum engine, a sequencer,
 * a project store and a UI that draws RGB565 strips) in portable C (src/), which its device app (firmware/app.c, on
 * ORBIT's copy of the SLOOP / Felucca HAL) and its host preview (host/bridge.c, tools/host.c) both build unchanged.
 * This core is a third host of src/ on the ABI (core-api/fm1core.h): the unit includes src/ as firmware/app.c does,
 * and does what app.c's main loop, audio interrupt and timer do, without the hardware:
 *   init      fm1_cstart: mc_init, mc_ui_init, the project from the store (src/store.c's A/B records, 0x99000 and
 *             0xA2000 on the NOR image, firmware/app.c's read_flash / erase_flash / program_flash ranges)
 *   frame /   fm1_main's loop, each pass: mc_ui_tick; the buttons' press / release edges to mc_ui_button_state (app.c's
 *   idle      buttons[] table: UI order -> matrix id), the knobs' detents to mc_ui_encoder_at (encoders[]), the keys
 *             (mc_ui_key; a key let go: mc_key off on the part it was played on, held_part / held_note), MASTER into
 *             engine.master (the quadratic curve to MC_MASTER_MAX), a demo load and a SAVE (stopped only, as app.c),
 *             the LEDs (panel_modes.h / panel_leds.h, unchanged: PLAY's green die at column 8 line 1, as fm1_led_key);
 *             the screen: the 30 strips of mc_ui_strip every 16 ms (the device sends them a few at a time from
 *             panel_refresh.c's scheduler; the picture is the same)
 *   audio     fm1_alnk0_irq: the MIDI in queue to the engine (connection_midi_input: USB, source 1), mc_render's
 *             128 frames, the engine's MIDI out to the out queue (connection_midi_output); the DMA's level as the
 *             device's: int16 << 7 in the 24-bit word (its -6 dB ceiling), so >> 1 here
 *   SysEx     ota.c's M-UPGRADE identity (OTA_IDENTITY FM-1_900, common/sysex_ota.h: its flash hooks refuse); the
 *             update key and UBOOT's are not taken
 * Not here: the second core (MC_DUAL_CORE: CPU1 renders three melodic voices, six drums and the four FX banks there;
 * mc_render is src/'s single-thread path, as the host preview's, the same voices and banks), USB audio (uac_tap), the
 * TRS jack, the performance / stage probes (MC_PERF_PROBE, MC_RENDER_PROFILE: the 0x71 SysEx diagnostics), the OCT- +
 * OCT+ 5 s UBOOT hold, the update itself and the stock-firmware path. Version: VERSION's; identity: FIRMWARE.json's. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "../common/version.h"
#include "exit.h"
#include "env.h"
#include "nor.h"
#include "sysex.h"
#include "exit_end.h"
#include "../common/panel.h"

/* ---- MC-1's portable sources, as firmware/app.c includes them (MC_DSP_SPLIT unset: effects and engine here) ---- */
#include "../../cores/mc-1/src/effects.c"
#include "../../cores/mc-1/src/demo.c"
#include "../../cores/mc-1/src/engine.c"
#include "../../cores/mc-1/src/factory.c"
#include "../../cores/mc-1/src/project.c"
#include "../../cores/mc-1/src/store.c"
#include "../../cores/mc-1/src/ui.c"
#include "../../cores/mc-1/src/midi.c"
#include "../../cores/mc-1/firmware/panel_modes.h"
#include "../../cores/mc-1/firmware/panel_leds.h"

static const int8_t FM1CORE_MC_KEYMAP[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;
fm1panel_t fm1core_mc_panel;
static McEngine engine;
static McUi ui;
static uint16_t fm1core_mc_screen[FM1P_LCD_W * FM1P_LCD_H];
static uint32_t fm1core_mc_ms, fm1core_mc_frame_at, fm1core_mc_prev_b, fm1core_mc_notes;
static uint8_t fm1core_mc_up, fm1core_mc_first, fm1core_mc_flash_ok;
static uint8_t held_part[27], held_note[27];

/* ---- the store: firmware/app.c's McStorage on the NOR image (FL_RANGE_OK: 0x99000..0xAB000) ---- */
#define FM1CORE_MC_RANGE_OK(off, n) ((uint32_t)(off) >= 0x99000u && (uint32_t)(off) <= 0xab000u && \
                                     (uint32_t)(n) <= 0xab000u - (uint32_t)(off))
static int fm1core_mc_read(uint32_t off, void *out, unsigned n)
{
    if (!FM1CORE_MC_RANGE_OK(off, n))
        return -1;
    return fm1nor_read(off, out, n);
}
static int fm1core_mc_erase(uint32_t off)
{
    if (!FM1CORE_MC_RANGE_OK(off, 4096u))
        return -1;
    return fm1nor_erase(off);
}
static int fm1core_mc_program(uint32_t off, const void *data, unsigned n)
{
    if (!FM1CORE_MC_RANGE_OK(off, n))
        return -1;
    return fm1nor_prog_span(off, data, n);
}
static const McStorage storage = {fm1core_mc_read, fm1core_mc_erase, fm1core_mc_program};

/* ---- MIDI: usb.c's rings (4-byte USB-MIDI packets) ---- */
#define FM1CORE_MC_MQ 256u
static uint32_t fm1core_mc_mi[FM1CORE_MC_MQ], fm1core_mc_mo[FM1CORE_MC_MQ];
static uint32_t fm1core_mc_mi_w, fm1core_mc_mi_r, fm1core_mc_mo_w, fm1core_mc_mo_r;
static void fm1core_mc_midi_input(void)   /* connection_midi_input, USB only (source 1) */
{
    unsigned count;
    for (count = 0; count < FM1CORE_MC_MQ && fm1core_mc_mi_r != fm1core_mc_mi_w; count++) {
        const uint32_t packet = fm1core_mc_mi[fm1core_mc_mi_r++ % FM1CORE_MC_MQ];
        const unsigned cin = packet & 15u, length = cin == 15 ? 1u : cin == 12 || cin == 13 ? 2u : 3u;
        unsigned i;
        for (i = 0; i < length; i++)
            mc_midi_byte(&engine, 1, (uint8_t)(packet >> (8u * (i + 1))));
    }
}
static void fm1core_mc_midi_output(void)  /* connection_midi_output */
{
    McMidiMessage message;
    unsigned count;
    for (count = 0; count < 256u; count++) {
        unsigned status, cin;
        uint32_t packet;
        if (fm1core_mc_mo_w - fm1core_mc_mo_r >= FM1CORE_MC_MQ)
            break;
        if (!mc_midi_pop(&engine, &message))
            break;
        status = message.data[0];
        cin = status >= 0xF8u ? 15u : status == 0xF2u ? 3u : status >= 0xF0u ? 2u : status >> 4;
        packet = cin | (uint32_t)status << 8;
        if (message.length > 1)
            packet |= (uint32_t)message.data[1] << 16;
        if (message.length > 2)
            packet |= (uint32_t)message.data[2] << 24;
        fm1core_mc_mo[fm1core_mc_mo_w++ % FM1CORE_MC_MQ] = packet;
    }
}

/* ---- the M-UPGRADE identity: ota.c on common/sysex.h's transport ---- */
static int fm1core_mc_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
static fm1sx_in_t fm1core_mc_sxi;
static fm1sx_out_t fm1core_mc_sxo;
#define FELUCCA_ID "FM-1_900"
#define OTA_IDENTITY "FM-1_900"           /* firmware/app.c (FIRMWARE.json "identity") */
#define FM1SX_OTA_C "../../cores/mc-1/firmware/update/ota.c"
#define FM1SX_OTA_IN fm1core_mc_sxi
#define FM1SX_OTA_OUT fm1core_mc_sxo
#define FM1SX_OTA_MS() fm1core_mc_ms
static void ota_probe_request(const uint8_t *body, uint32_t n);
#include "sysex_ota.h"
static void ota_probe_request(const uint8_t *body, uint32_t n)   /* (MC_PERF_PROBE's diagnostics: not here) */
{
    (void)body;
    (void)n;
}

/* ---- the panel ---- */
static void fm1_led_key(uint32_t id, int on)   /* hal/fm1_input.h: PLAY's green die at column 8, line 1 */
{
    fm1panel_t *p = &fm1core_mc_panel;
    int c, l;
    if (id == 12u) {
        p->led_play_green = on ? FM1P_LED_LIT : 0;
        return;
    }
    if (fm1p_led_pos(&FM1CORE_MC_KEYMAP[0][0], (int)id, &c, &l))
        p->led[c][l] = on ? FM1P_LED_LIT : 0;
}
static int fm1core_mc_limit(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void fm1core_mc_pass(void)         /* one pass of fm1_main's loop */
{
    static const uint8_t buttons[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
    static const uint8_t encoders[7] = {0, 1, 6, 2, 3, 4, 5};
    fm1panel_t *p = &fm1core_mc_panel;
    const uint32_t now = fm1core_mc_ms;
    const uint32_t bt = fm1p_take_button_taps(p), kt = fm1p_take_key_taps(p);
    const uint32_t b = p->buttons & 0x3FFFu, current = p->keys & 0x7FFFFFFu;
    const uint32_t pressed = (b & ~fm1core_mc_prev_b) | bt, released = (fm1core_mc_prev_b & ~b) | (bt & ~b);
    unsigned i;
    mc_ui_tick(&ui, now);
    ota_service();                        /* (app.c: mc_ota_entry_service: the M-UPGRADE handshake) */
    for (i = 0; i < 14u; i++)
        if ((pressed | released) & (1u << buttons[i])) {
            if (pressed & (1u << buttons[i]))
                mc_ui_button_state(&engine, &ui, i, 1);
            if (released & (1u << buttons[i]))
                mc_ui_button_state(&engine, &ui, i, 0);
        }
    fm1core_mc_prev_b = b;
    for (i = 0; i < 7u; i++) {
        const int step = fm1p_take_enc(p, encoders[i]);
        if (step)
            mc_ui_encoder_at(&engine, &ui, i, step, now);
    }
    {   /* a tap shorter than the pass: down then up, as two edges */
        const uint32_t seen = current | (kt & ~fm1core_mc_notes);
        unsigned pass;
        for (pass = 0; pass < 2u; pass++) {
            const uint32_t k = pass ? current : seen;
            for (i = 0; i < 27u; i++)
                if ((k ^ fm1core_mc_notes) & (1u << i)) {
                    ui.preset_popup = ui.encoder_active = 0;
                    if (k & (1u << i)) {
                        held_part[i] = engine.selected;
                        held_note[i] = (uint8_t)fm1core_mc_limit(53 + (int)i + ui.octave * 12, 12, 108);
                        mc_ui_key(&engine, &ui, i, 1);
                        if (ui.pattern_keys & (1u << i))
                            held_part[i] = 255;
                    } else if (ui.pattern_keys & (1u << i))
                        mc_ui_key(&engine, &ui, i, 0);
                    else if (held_part[i] < 3)
                        mc_key(&engine, held_part[i], held_note[i], 100, 0);
                }
            fm1core_mc_notes = k;
        }
    }
    {
        const unsigned value = (unsigned)fm1core_mc_limit(p->master, 0, 1023);
        engine.master = (uint32_t)((uint64_t)value * value * MC_MASTER_MAX / (1023u * 1023u));
    }
    if (ui.load_request) {
        const unsigned demo = ui.load_request - 1u;
        ui.load_request = 0;
        if (!engine.playing) {
            mc_demo_load(&engine, demo);
            mc_ui_init(&ui);
            ui.message = "DEMO LOADED - PLAY";
        }
    }
    if (ui.save_request) {
        ui.save_request = 0;
        if (!engine.playing && fm1core_mc_flash_ok)
            ui.message = mc_store_save(&storage, &engine.project) == 0 ? "SAVED" : "SAVE FAILED";
        else
            ui.message = "FLASH UNAVAILABLE";
    }
    mc_panel_button_leds(mc_panel_led_mask(&engine, &ui, now), fm1_led_key);
    mc_panel_key_leds(engine.playing, engine.step, fm1core_mc_notes, fm1_led_key);
    if (fm1core_mc_first || now - fm1core_mc_frame_at >= 16u) {
        unsigned y;
        fm1core_mc_first = 0;
        fm1core_mc_frame_at = now;
        mc_ui_prepare_frame(&engine, &ui);
        for (y = 0; y < FM1P_LCD_H; y += 8u)
            mc_ui_strip(&engine, &ui, y, 8, fm1core_mc_screen + y * FM1P_LCD_W);
        fm1p_lcd_out_native(p, fm1core_mc_screen);
    }
    {
        uint32_t pkt;
        while (fm1sx_take(&fm1core_mc_sxo, &pkt))   /* the identity's reply, ahead of the notes (usb.c ep1_tx) */
            if (fm1core_mc_mo_w - fm1core_mc_mo_r < FM1CORE_MC_MQ)
                fm1core_mc_mo[fm1core_mc_mo_w++ % FM1CORE_MC_MQ] = pkt;
    }
}

/* ---- the ABI ---- */
int fm1core_mc_halted(void) { return fm1core_halted(); }
void fm1core_mc_shutdown(void) { fm1core_run_exit(); }

void fm1core_mc_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}

void fm1core_mc_init(int demo)
{
    fm1panel_t *p = &fm1core_mc_panel;
    uint32_t seq;
    (void)demo;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_open();
    fm1p_panel_default(p);                /* app.c's buttons[] / encoders[] address the matrix ids */
    if (p->master <= 0)
        p->master = 1023;
    fm1core_mc_ms = 0;
    fm1core_mc_prev_b = fm1core_mc_notes = 0;
    fm1core_mc_first = 1;
    fm1sx_in_init(&fm1core_mc_sxi, fm1core_mc_sx_accept);
    mc_init(&engine);
    mc_ui_init(&ui);
    fm1core_mc_flash_ok = 1;              /* (JEDEC 0x856014: the FM-1's part) */
    (void)mc_store_load(&storage, &engine.project, &seq);
    fm1core_mc_up = 1;
    p->ready = 1;
    fm1core_mc_pass();
}

void fm1core_mc_tick(uint32_t ms) { fm1core_mc_ms = ms; }
void fm1core_mc_frame(void)
{
    if (fm1core_halted() || !fm1core_mc_up)
        return;
    fm1core_mc_pass();
}
void fm1core_mc_idle(void) { fm1core_mc_frame(); }

void fm1core_mc_audio(int16_t *out, uint32_t frames)   /* fm1_alnk0_irq, one 128-frame half each */
{
    uint32_t f, i;
    for (f = 0; f + FM1P_BLOCK <= frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        if (fm1core_halted() || !fm1core_mc_up || fm1nor_stall_take()) {   /* (a store's erase: audio_pause) */
            memset(o, 0, FM1P_BLOCK * 2u * sizeof *o);
            continue;
        }
        fm1core_mc_midi_input();
        mc_render(&engine, o, FM1P_BLOCK);
        fm1core_mc_midi_output();
        for (i = 0; i < 2u * FM1P_BLOCK; i++)
            o[i] = (int16_t)(o[i] / 2);   /* the DMA's int16 << 7 of 24 bits: its -6 dB ceiling */
    }
    if (f < frames)
        memset(out + 2u * f, 0, (size_t)(frames - f) * 2u * sizeof *out);
}

int fm1core_mc_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 15u;
    if (fm1core_halted() || !fm1core_mc_up)
        return 1;
    if (cin >= 4u && cin <= 7u) {         /* usb.c: SysEx to the frame collector (ota.c) */
        if (fm1sx_in_would_refuse(&fm1core_mc_sxi, pkt))
            return 0;
        return fm1sx_in_pkt(&fm1core_mc_sxi, pkt);
    }
    if (!((cin >= 8u && cin <= 0xEu) || (cin == 0xFu && (uint8_t)(pkt >> 8) >= 0xF8u)))
        return 1;                         /* (usb.c ep1_rx: channel messages and real time only) */
    if (fm1core_mc_mi_w - fm1core_mc_mi_r >= FM1CORE_MC_MQ)
        return 0;
    fm1core_mc_mi[fm1core_mc_mi_w++ % FM1CORE_MC_MQ] = pkt;
    return 1;
}
int fm1core_mc_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted() || fm1core_mc_mo_r == fm1core_mc_mo_w)
        return 0;
    *pkt = fm1core_mc_mo[fm1core_mc_mo_r++ % FM1CORE_MC_MQ];
    return 1;
}

/* ---- diagnostics ---- */
void fm1core_mc_ui_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u selected %u playing %u pattern %u step %u bpm %u preset %u/%u/%u", (unsigned)ui.page,
             (unsigned)engine.selected, (unsigned)engine.playing, (unsigned)engine.pattern, (unsigned)engine.step,
             (unsigned)engine.project.bpm, (unsigned)ui.preset[0], (unsigned)ui.preset[1], (unsigned)ui.preset[2]);
}
void fm1core_mc_dump(void)
{
    char b[160];
    fm1core_mc_ui_info(b, sizeof b);
    printf("mc1: %u ms; %s\n", (unsigned)fm1core_mc_ms, b);
    printf("  flash: %s, %u writes\n", fm1nor_path()[0] ? fm1nor_path() : "RAM only", (unsigned)fm1nor_dirty());
}
void fm1core_mc_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
const int8_t *fm1core_mc_keymap(void) { return &FM1CORE_MC_KEYMAP[0][0]; }

/* ---- the flash (ABI 2): common/nor.c. MC-1 writes only when SAVE asks (stopped): nothing waits ---- */
uint8_t *fm1core_mc_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_mc_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_mc_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_mc_flash_sync(void) { return 1; }
