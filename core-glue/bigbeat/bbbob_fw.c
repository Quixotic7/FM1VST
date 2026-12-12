/* SPDX-License-Identifier: GPL-3.0-only */
/* BB-BOB (https://github.com/TexasRADIO/bb-bob-firmware, the pinned submodule cores/bb-bob-firmware at r51): the
 * firmware's side of the glue. BB-BOB's device build is tools/build_target.py --base-machine (the R51 release's): the
 * engine units (swing.c, display.c, rodeo.c, panel.c, showbill.c, bank.c, art_bank.c, art2.c, bob_identity.c,
 * bb_base.c, timbre_bank.c, voice_bank.c: their own objects, core_bbbob.cmake) under src/fm1_main.c, which includes
 * src/fm1_base_main.inc: Felucca's hardware layer (vendor/fm1) below, the base machine's USB, TRS and SAFE MODE beside
 * it. This file is fm1_base_main.inc's boot and main loop over the engine, without the hardware (the same calls, in
 * the same order):
 *   power-on      the three banks validated in place in the flash (sw_timbre_bank_boot at 0xA0000, sw_voice_bank_boot
 *                 and sw_art2_open at 0xB4000, sw_art_bank_open at 0xE8000: the device copies that one to pool RAM
 *                 first, the same bytes), sw_period_timbres_boot, sw_call_tables_boot, sw_init(301026), the panel,
 *                 the show, the first classic tune prepared (sw_classic_ready_count), the first draw
 *   a pass        input (buttons, keys, encoders: sw_panel_*_poll, then sw_panel_service and the tune request), the
 *                 MASTER pot every 25 ms (bb_master_from_pot, sw_panel_master_poll), every 100 ms the visuals, the
 *                 panel's and the show's timers, the draw (the panel or the show: sw_showbill_panel_visible) and the
 *                 41 LEDs (sw_panel_led)
 *   the audio     sw_render of 128 frames (SW_HALF_FRAMES), float -> the device's DAC words (x 4194303 of 2^23: half
 *                 scale) -> int16 at the same scale
 * Not here (hardware, or the base machine's USB services): the matrix scan's timing, USB MIDI and its SysEx (remote
 * PLAY / STOP and telemetry, the bank console, the M-UPGRADE way home: bb_service, bb_bank_console_service,
 * ota_service), TRS MIDI, SAFE MODE and the boot record, the application hash (sw_bob_hash_application: the APP line
 * says "HOST", as in the author's browser player), the diagnostics. The firmware never writes the flash outside the
 * bank console and the update's staging, neither of which is built. */
#include <stdint.h>
#include <string.h>
#include "swing.h"
#include "display.h"
#include "panel.h"
#include "bob_identity.h"
#include "timbre_bank.h"
#include "voice_bank.h"
#include "bb_base.h"
#include "showbill.h"
#include "art_bank.h"
#include "art2.h"

extern unsigned char fm1nor_image[];
static const void *bbbob_xip(uint32_t off) { return fm1nor_image + off; }   /* (fm1_xip_ptr: the data area in place) */

static sw_engine band;
static sw_panel panel;
static sw_showbill showbill;
static sw_art_bank packed_art;
static bb_master bb_mst;
static float pcm[SW_HALF_FRAMES * 2];
uint16_t fm1core_bbbob_fb[240 * 240];      /* the panel's RAM: the colours byte-swapped, as lcd_blit sends them */
uint32_t fm1core_bbbob_fb_writes;
uint8_t fm1core_bbbob_leds[41];            /* fm1_led_key: id 0..13 buttons, 14 + k keys */
int32_t fm1core_bbbob_pot = 1023;          /* fm1_adc_read(FM1_ADC_MASTER): 0..1023 */
static uint32_t milliseconds, screen_time, adc_time, last_notes, boot_timbre, boot_voice, boot_art;

static void bbbob_feed(void) {}
static void rectangle(int x, int y, int w, int h, uint16_t colour, void *context)
{
    uint16_t swapped = (uint16_t)((colour >> 8) | (colour << 8));
    (void)context;
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            if (i >= 0 && i < 240 && j >= 0 && j < 240)
                fm1core_bbbob_fb[j * 240 + i] = swapped;
}
static void draw(void)
{
    if (sw_showbill_panel_visible(&showbill, &band, &panel)) {
        sw_showbill_on_screen(&showbill, 0);
        sw_panel_display(&band, &panel, rectangle, 0);
    } else {
        sw_showbill_on_screen(&showbill, 1);
        sw_showbill_draw(&showbill, &band, rectangle, 0);
    }
    fm1core_bbbob_fb_writes++;           /* (lcd_blit: the whole frame) */
}

void fm1core_bbbob_fw_init(void)
{
    sw_timbre_bank_boot(bbbob_xip(SW_TB_FLASH_OFFSET), SW_TB_SLOT_BYTES, bbbob_feed);
    sw_voice_bank_boot(bbbob_xip(SW_VB_FLASH_OFFSET), SW_VB_SLOT_BYTES, bbbob_feed);
    if (sw_voice_bank_status() == SW_VB_READY)
        sw_art2_open(bbbob_xip(SW_VB_FLASH_OFFSET), SW_VB_SLOT_BYTES, bbbob_feed);
    sw_period_timbres_boot(bbbob_feed);
    sw_call_tables_boot(bbbob_feed);
    boot_timbre = sw_timbre_bank_status() == SW_TB_READY;
    boot_voice = sw_voice_bank_status() == SW_VB_READY;
    sw_init(&band, 301026u);
    sw_panel_init(&panel);
    sw_showbill_init(&showbill);
    sw_showbill_set_art(0);
    band.master = band.master_target = 0;
    if (sw_art_bank_open(&packed_art, bbbob_xip(SW_ART_BANK_OFFSET), SW_ART_BANK_BYTES, bbbob_feed)) {
        sw_showbill_set_art(&packed_art.art);
        boot_art = (uint32_t)sw_art2_ready();
    }
    if (sw_classic_ready_count()) {
        sw_command(&band, SW_CLASSIC_MODE, 1);
        sw_prepare_classic(&band, band.classic_choice);
        band.classic_request = 0;
        sw_command(&band, SW_MASTER, 0);
    }
    draw();
    band.master = band.master_target = fm1core_bbbob_pot / 1023.f;
    milliseconds = screen_time = adc_time = 0;
    last_notes = 0;
}

void fm1core_bbbob_fw_ms(uint32_t ms) { milliseconds = ms; }

/* input(): the scan's edges and levels (buttons: matrix ids, OCT- 0 .. REC 13; notes: key bits), the encoders */
void fm1core_bbbob_fw_input(uint32_t pressed, uint32_t released, uint32_t levels, uint32_t downs, uint32_t notes,
                            const int32_t *enc)
{
    if (pressed | released)
        sw_showbill_touch(&showbill);
    sw_panel_buttons_poll(&band, &panel, pressed, released, levels);
    sw_panel_refresh_calls(&panel);
    {
        uint32_t changes = downs | (last_notes & ~notes);
        if (changes)
            sw_showbill_touch(&showbill);
        for (uint32_t i = 0; i < 27; i++)
            if (changes & (1u << i)) {
                uint32_t bit = 1u << i;
                sw_panel_keys_poll(&band, &panel, notes & bit, downs & bit, last_notes & bit);
            }
    }
    last_notes = notes;
    for (uint32_t i = 0; i < 7; i++)
        if (enc[i]) {
            sw_showbill_touch(&showbill);
            sw_panel_encoder(&band, &panel, i, enc[i]);
        }
    sw_panel_service(&band, &panel);
    if (band.classic_request && !band.pending_ready) {
        uint32_t request = band.classic_request;
        band.classic_request = 0;
        if (request == 1)
            sw_prepare_classic(&band, band.classic_choice);
        else
            sw_prepare(&band, band.song.seed + 1);
        if (!band.playing && band.pending_ready)
            sw_command(&band, SW_MASTER, (int)(band.master_target * 100.f + .5f));
    }
}

/* the rest of a main-loop pass: the pot every 25 ms, the screen and the LEDs every 100 ms */
void fm1core_bbbob_fw_pass(void)
{
    if (milliseconds - adc_time >= 25) {
        int level;
        adc_time = milliseconds;
        level = bb_master_from_pot(&bb_mst, fm1core_bbbob_pot);
        if (level >= 0)
            sw_panel_master_poll(&band, level);
    }
    if (milliseconds - screen_time >= 100) {
        sw_visual_advance(&band, milliseconds - screen_time);
        sw_panel_tick(&panel, milliseconds - screen_time);
        sw_panel_observe(&band, &panel);
        sw_showbill_tick(&showbill, &band, milliseconds - screen_time);
        screen_time = milliseconds;
        draw();
        for (uint32_t i = 0; i < 41; i++)
            fm1core_bbbob_leds[i] = (uint8_t)(sw_panel_led(&band, &panel, i) != 0);
    }
}

/* one 128-frame half: fm1_alnk0_irq's render and its DAC scale (pcm x 4194303 of the 24-bit DAC's 8388607) */
void fm1core_bbbob_fw_audio(int16_t *o)
{
    sw_render(&band, pcm, SW_HALF_FRAMES);
    for (uint32_t i = 0; i < SW_HALF_FRAMES * 2; i++) {
        float v = pcm[i] * 16383.5f;
        o[i] = (int16_t)(v > 32767.f ? 32767 : v < -32768.f ? -32768 : (int32_t)v);
    }
}

uint32_t fm1core_bbbob_fw_state(uint32_t what)
{
    switch (what) {
    case 0: return panel.page;
    case 1: return band.playing;
    case 2: return band.classic_mode ? band.song.classic_id : 0;
    case 3: return boot_timbre | boot_voice << 1 | boot_art << 2;
    case 4: return sw_classic_ready_count();
    case 5: return band.bar;
    case 6: return sw_showbill_mode(&showbill, &band);
    default: return 0;
    }
}
const char *fm1core_bbbob_fw_title(void)
{
    return band.song.classic_id ? sw_classic_title(band.song.classic_id - 1) : "Original tune";
}
