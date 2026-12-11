/* SPDX-License-Identifier: GPL-3.0-only */
/* The Adrift core (https://github.com/romainguy/adrift, the pinned, unmodified submodule cores/adrift): Romain Guy's
 * 16-voice, 6-part bucket-brigade resonator synthesizer. No Felucca: its app (src/app.c and the units behind it, its
 * own synth, UI and screen reader) has no platform code; the FM-1 build (src/platform/platform_fm1.c, on
 * hugelton/felucca-bsp), the browser (platform_web.c), the SDL simulator and the tests each drive it through
 * src/platform/platform.h and src/app.h. This unit drives it as platform_fm1.c does; the app's units are compiled as
 * they are (core_adrift.cmake EXTRA_SOURCES), and the bsp's update entry (external/felucca-bsp/chip/ota.c) answers the
 * updater's handshake over the glue's SysEx transport. Modelled on core_demake.c. The family's descriptor (fw_desc.h).
 *
 *   ABI                  platform_fm1.c
 *   init                 app_main: adrift_app_init (the preset store reads its 25 sectors at 0xC0000 in the NOR
 *                        image), MASTER snapped (sample_boot_master_pot: the host's MASTER, none = full gain, as the
 *                        app's own default), a first frame
 *   frame / idle         the main loop's pass: ota_service, the 27 keys (the screen reader's panel keys first, then
 *                        notes on the active group's channel, velocity 100, queued for the audio as kbd_midi_push
 *                        does), every 16 ms the UI (the encoders by k_panel_enc_map, the buttons by map_hw_buttons,
 *                        adrift_app_tick_ui into the frame buffer, the LEDs as update_panel_leds, then
 *                        adrift_preset_store_flush_pending)
 *   audio(128)           render_half for each 64-frame half: MIDI in (USB, at most 36) then the keys (48 in all), at
 *                        sample offset 0 (no arrival stamps here), adrift_app_audio_block_q23, the screen reader's
 *                        line-out mix, the DAC's 24-bit clip; then >> 8 to 16 bits. A sector erase is silence (the
 *                        device's flash_quiesce_enter silences the DMA buffer)
 *   midi_in              usb.c: channel messages and the clock / transport to the queue; SysEx to the frame buffer
 *   flash_sync           nothing waits: a user preset is written when SAVE confirms it
 *
 * The identity FM-1_462000400 and the USB names ("Adrift Synth", "Adrift FM-1") are platform_fm1.c's; the version
 * 0.4.0 the release tag's (build.sh release "${GITHUB_REF_NAME#v}"). The rate: the app's own ADRIFT_SAMPLE_RATE
 * (44118, the chip's I2S), served at the host's 44100 as the other bsp ports are. Not here: the update itself
 * (F0 22 24 35 7F F7 and UBOOT: no update inside a core), the boot guard, the second core
 * (adrift_platform_run_worker says no: the app renders every voice in place, as in the browser), the boot LED
 * animation (dark while the boot screen runs), the TRS jack, USB audio, the CPU meter (0 %).
 *
 * Statics here are fm1core_adr_-prefixed (and ota.c's ota_*). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the NOR image */
#include "version.h"
#include "sysex.h"                        /* (core-glue/common) the frame buffer and the reply ring */

#include "../../cores/adrift/src/app.h"   /* the app's API (platform.h, synth, ui, screen reader) */

#define FELUCCA_ID "FM-1_462000400"       /* platform_fm1.c */
#define FM1CORE_ADR_STORE_AT 0x000C0000u  /* platform_fm1.c ADRIFT_FLASH_PRESETS_LO: 25 x 4 KiB */
#define FM1CORE_ADR_HALF ADRIFT_BLOCK_SIZE   /* platform_fm1.c HALF_FRAMES (64) */
static uint32_t fm1_ms;                   /* the device's milliseconds (g_ms) */
static uint32_t fm1core_adr_writes, fm1core_adr_writes_failed;

/* ---- the platform's storage (platform_fm1.c adrift_platform_storage_*): a sector per slot, written and verified */
bool adrift_platform_storage_available(void) { return true; }
bool adrift_platform_storage_read(uint8_t slot, uint8_t *dst, uint32_t len)
{
    if (slot >= ADRIFT_STORAGE_TOTAL_SLOTS || !dst || len > ADRIFT_STORAGE_SLOT_BYTES)
        return false;
    if (len == 0u)
        return true;
    return fm1nor_read(FM1CORE_ADR_STORE_AT + (uint32_t)slot * 0x1000u, dst, len) == 0;
}
bool adrift_platform_storage_write(uint8_t slot, const uint8_t *src, uint32_t len)
{
    uint32_t off = FM1CORE_ADR_STORE_AT + (uint32_t)slot * 0x1000u;
    uint8_t vbuf[ADRIFT_STORAGE_SLOT_BYTES];
    int rc;
    if (slot >= ADRIFT_STORAGE_TOTAL_SLOTS || !src || len == 0u || len > ADRIFT_STORAGE_SLOT_BYTES)
        return false;
    rc = fm1nor_erase(off);
    if (rc == 0)
        rc = fm1nor_prog_span(off, src, len);
    if (rc == 0 && (fm1nor_read(off, vbuf, len) != 0 || memcmp(vbuf, src, len) != 0))
        rc = -11;                         /* (the device's read-back check) */
    if (rc)
        fm1core_adr_writes_failed++;
    else
        fm1core_adr_writes++;
    return rc == 0;
}
bool adrift_platform_storage_erase(uint8_t slot)
{
    if (slot >= ADRIFT_STORAGE_TOTAL_SLOTS)
        return false;
    return fm1nor_erase(FM1CORE_ADR_STORE_AT + (uint32_t)slot * 0x1000u) == 0;
}
/* the second core (fm1_cpu1_run): none here, the app renders in place (its single-core fallback) */
bool adrift_platform_run_worker(void (*fn)(uint32_t arg), uint32_t arg)
{
    (void)fn;
    (void)arg;
    return false;
}
bool adrift_platform_wait_worker(void) { return false; }

/* ---- the platform's SysEx: one frame (usb.c), the update entry (felucca-bsp's ota.c) */
static fm1sx_in_t fm1core_adr_sxi;
static fm1sx_out_t fm1core_adr_sxo;
static int fm1core_adr_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
#define FM1SX_OTA_C "../../cores/adrift/external/felucca-bsp/chip/ota.c"
#define FM1SX_OTA_IN fm1core_adr_sxi
#define FM1SX_OTA_OUT fm1core_adr_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"

/* ---- the glue's state (hidden: reached only through the descriptor) */
fm1panel_t fm1core_adr_panel;
#define FM1CORE_ADR_PANEL (&fm1core_adr_panel)
static const int8_t fm1core_adr_kmap[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;
static uint8_t fm1core_adr_ready, fm1core_adr_off;
static fm1p_edges_t fm1core_adr_bedge, fm1core_adr_kedge;
static uint32_t fm1core_adr_ui_ms, fm1core_adr_prev_log, fm1core_adr_held, fm1core_adr_sounding;
static uint8_t fm1core_adr_key_note[27], fm1core_adr_key_chan[27];
static uint16_t fm1core_adr_fb[ADRIFT_SCREEN_W * ADRIFT_SCREEN_H];
static int32_t fm1core_adr_q23[2u * FM1CORE_ADR_HALF];
#define FM1CORE_ADR_MQ 256u               /* usb.c's MIDI ring (MQ) */
static uint32_t fm1core_adr_mi[FM1CORE_ADR_MQ], fm1core_adr_mi_w, fm1core_adr_mi_r;
#define FM1CORE_ADR_KQ 32u                /* platform_fm1.c KBD_Q_LEN */
static adrift_midi_msg_t fm1core_adr_kq[FM1CORE_ADR_KQ];
static uint32_t fm1core_adr_kq_w, fm1core_adr_kq_r;

static void fm1core_adr_kbd_push(uint8_t status, uint8_t d1, uint8_t d2)   /* kbd_midi_push */
{
    adrift_midi_msg_t *m;
    if (fm1core_adr_kq_w - fm1core_adr_kq_r >= FM1CORE_ADR_KQ)
        return;
    m = &fm1core_adr_kq[fm1core_adr_kq_w++ % FM1CORE_ADR_KQ];
    m->status = status;
    m->data1 = d1;
    m->data2 = d2;
    m->sample_offset = 0u;
}

/* ------------------------------------------------------------- input --- */
/* platform_fm1.c k_panel_enc_map: parameter slots K1..K4 (matrix 2..5), then SELECT (0), PRESETS (6), ALGORITHM (1) */
static const uint8_t FM1CORE_ADR_ENC[ADRIFT_NUM_ENC] = {2, 3, 4, 5, 0, 6, 1};

static uint32_t fm1core_adr_map_buttons(uint32_t hw_b)   /* platform_fm1.c map_hw_buttons (matrix ids 0..13) */
{
    uint32_t out = 0u;
    if (hw_b & (1u << 0)) out |= ADRIFT_BTN_OCT_DOWN;
    if (hw_b & (1u << 1)) out |= ADRIFT_BTN_OCT_UP;
    if (hw_b & (1u << 2)) out |= ADRIFT_BTN_FX;
    if (hw_b & (1u << 3)) out |= ADRIFT_BTN_PAGE_1;
    if (hw_b & (1u << 4)) out |= ADRIFT_BTN_PAGE_2;
    if (hw_b & (1u << 5)) out |= ADRIFT_BTN_PAGE_3;
    if (hw_b & (1u << 6)) out |= ADRIFT_BTN_PAGE_4;
    if (hw_b & (1u << 7)) out |= ADRIFT_BTN_PAGE_5;
    if (hw_b & (1u << 8)) out |= ADRIFT_BTN_HOME;
    if (hw_b & (1u << 9)) out |= ADRIFT_BTN_SAVE_PRESET;
    if (hw_b & (1u << 10)) out |= ADRIFT_BTN_ARP;
    if (hw_b & (1u << 11)) out |= ADRIFT_BTN_GROUP_CFG;
    if (hw_b & (1u << 12)) out |= ADRIFT_BTN_PANIC;
    return out;                           /* (REC, 13: unmapped) */
}

static void fm1core_adr_keys(uint32_t cur)   /* app_main: the 27-key scan, the highest key first */
{
    const adrift_synth_t *s = adrift_app_get_synth();
    const adrift_ui_t *ui = adrift_app_get_ui();
    adrift_screen_reader_t *sr = adrift_app_get_screen_reader();
    uint32_t diff = cur ^ fm1core_adr_held;
    uint8_t ch;
    int32_t k;
    if (!diff)
        return;
    if (cur != 0u && ui->boot_active)
        adrift_ui_dismiss_boot(adrift_app_get_ui());
    ch = (uint8_t)((adrift_synth_active_group(s)->midi_channel - 1u) & 0x0Fu);
    for (k = 26; k >= 0; k--) {
        const uint32_t bit = 1u << (uint32_t)k;
        bool is_down, rel_bk11 = false, consumed;
        if (!(diff & bit))
            continue;
        is_down = (cur & bit) != 0u;
        consumed = adrift_sr_handle_panel_key(sr, ui, s, (uint8_t)k, is_down, &rel_bk11);
        if (rel_bk11 && fm1core_adr_key_note[ADRIFT_SR_KEY_MOD_BK11] <= 127u) {
            fm1core_adr_kbd_push((uint8_t)(0x80u | fm1core_adr_key_chan[ADRIFT_SR_KEY_MOD_BK11]),
                                 fm1core_adr_key_note[ADRIFT_SR_KEY_MOD_BK11], 0u);
            fm1core_adr_key_note[ADRIFT_SR_KEY_MOD_BK11] = 0xFFu;
            fm1core_adr_sounding &= ~(1u << ADRIFT_SR_KEY_MOD_BK11);
        }
        if (is_down) {
            int32_t n;
            if (consumed) {
                fm1core_adr_key_note[k] = 0xFFu;
                fm1core_adr_sounding &= ~bit;
                continue;
            }
            n = adrift_synth_map_kbd_key(s, k - 7);
            if (n >= 0) {
                fm1core_adr_key_note[k] = (uint8_t)n;
                fm1core_adr_key_chan[k] = ch;
                fm1core_adr_sounding |= bit;
                fm1core_adr_kbd_push((uint8_t)(0x90u | ch), (uint8_t)n, 100u);
            } else {
                fm1core_adr_key_note[k] = 0xFFu;
                fm1core_adr_sounding &= ~bit;
            }
        } else {
            fm1core_adr_sounding &= ~bit;
            if (fm1core_adr_key_note[k] <= 127u) {
                fm1core_adr_kbd_push((uint8_t)(0x80u | fm1core_adr_key_chan[k]), fm1core_adr_key_note[k], 0u);
                fm1core_adr_key_note[k] = 0xFFu;
            }
        }
    }
    fm1core_adr_held = cur;
}

/* ------------------------------------------------------------- output --- */
static void fm1core_adr_leds(uint32_t buttons_held)   /* platform_fm1.c update_panel_leds */
{
    static const uint8_t k_page_led[5] = {3u, 4u, 5u, 6u, 7u};
    fm1panel_t *p = FM1CORE_ADR_PANEL;
    const adrift_ui_t *ui = adrift_app_get_ui();
    const adrift_synth_t *s = adrift_app_get_synth();
    const bool arp_active = adrift_synth_active_group(s)->patch.arp.mode != ADRIFT_ARP_OFF;
    const bool fx_active = adrift_fx_is_active(&s->fx_params);
    const bool in_modal = ui->in_preset_menu || ui->in_scale_menu || ui->in_save_menu;
    const uint8_t active_btn = k_page_led[ui->page % 5u];
    uint32_t b, k;
    if (ui->boot_active) {                /* (the device's boot animation: dark here) */
        for (b = 0; b < 41u; b++)
            fm1p_led_id(p, &fm1core_adr_kmap[0][0], (int)b, FM1P_LED_OFF);
        return;
    }
    for (b = 0; b < 14u; b++) {
        const bool lit = b != 13u &&
            ((!in_modal && !ui->in_scope && !ui->in_group_menu && !ui->in_arp_menu && !ui->in_fx_menu &&
              b == active_btn) ||
             (in_modal && (b == 0u || b == 1u)) ||
             (b == 2u && ((!in_modal && !ui->in_scope && ui->in_fx_menu) || fx_active)) ||
             (b == 9u && (ui->in_save_menu || ui->save_toast_frames > 0u)) ||
             (b == 10u && ((!in_modal && !ui->in_scope && ui->in_arp_menu) || arp_active)) ||
             (b == 11u && !in_modal && !ui->in_scope && ui->in_group_menu) ||
             (b == 8u && !in_modal && ui->in_scope) || ((buttons_held >> b) & 1u));
        fm1p_led_id(p, &fm1core_adr_kmap[0][0], (int)b, lit ? FM1P_LED_LIT : FM1P_LED_OFF);
    }
    for (k = 0; k < 27u; k++)
        fm1p_led_id(p, &fm1core_adr_kmap[0][0], (int)(14u + k),
                    (fm1core_adr_sounding >> k) & 1u ? FM1P_LED_LIT : FM1P_LED_OFF);
}

static void fm1core_adr_ui(void)          /* app_main: the 16 ms UI pass */
{
    fm1panel_t *p = FM1CORE_ADR_PANEL;
    adrift_input_state_t in;
    adrift_dirty_t dirty;
    uint32_t e, held, log_btn;
    for (e = 0; e < ADRIFT_NUM_ENC; e++) {
        int32_t d = fm1p_take_enc(p, FM1CORE_ADR_ENC[e]);
        in.enc_delta[e] = (int8_t)(d > 64 ? 64 : d < -64 ? -64 : d);
    }
    held = fm1p_edges(&fm1core_adr_bedge, p->buttons & 0x3FFFu, fm1p_take_button_taps(p) & 0x3FFFu, NULL, NULL);
    log_btn = fm1core_adr_map_buttons(held);
    in.buttons_down = log_btn;
    in.buttons_pressed = log_btn & ~fm1core_adr_prev_log;
    in.buttons_released = fm1core_adr_prev_log & ~log_btn;
    fm1core_adr_prev_log = log_btn;
    in.master_pot = (int16_t)(p->master > 0 ? (p->master > 1023 ? 1023 : p->master) : -1);
    in.cpu_load_pct = 0;
    in.text_char = 0;
    in.text_cmd = ADRIFT_TEXT_CMD_NONE;
    adrift_dirty_clear(&dirty);
    adrift_app_tick_ui(&in, fm1core_adr_fb, &dirty);
    fm1p_lcd_out_native(p, fm1core_adr_fb);
    fm1core_adr_leds(held);
    (void)adrift_preset_store_flush_pending();
}

/* ------------------------------------------------------------ the pass --- */
static void fm1core_adr_pass(void)
{
    fm1panel_t *p = FM1CORE_ADR_PANEL;
    uint32_t keys;
    if (fm1core_adr_off || !fm1core_adr_ready)
        return;
    ota_service();
    keys = fm1p_edges(&fm1core_adr_kedge, p->keys & 0x7FFFFFFu, fm1p_take_key_taps(p) & 0x7FFFFFFu, NULL, NULL);
    fm1core_adr_keys(keys);
    if (fm1_ms - fm1core_adr_ui_ms >= 16u) {
        fm1core_adr_ui_ms = fm1_ms;
        fm1core_adr_ui();
    }
}

/* ------------------------------------------------------- entry points --- */
int fm1core_adr_halted(void) { return fm1core_adr_off; }
void fm1core_adr_shutdown(void)
{
    fm1core_adr_off = 1;
    fm1nor_close();
}

void fm1core_adr_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write reaches the image at once; shutdown closes the file) */
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}

void fm1core_adr_init(int demo)
{
    fm1panel_t *p = FM1CORE_ADR_PANEL;
    uint32_t k;
    (void)demo;
    fm1sx_in_init(&fm1core_adr_sxi, fm1core_adr_sx_accept);
    fm1sx_out_reset(&fm1core_adr_sxo);
    fm1nor_open();
    fm1p_panel_default(p);                /* (the FM-1's factory wiring: platform_fm1.c's matrix ids) */
    for (k = 0; k < 27u; k++)
        fm1core_adr_key_note[k] = 0xFFu;
    (void)ota_boot_cleanup();             /* (app_main, the flash found) */
    adrift_app_init();
    if (p->master > 0)                    /* sample_boot_master_pot: snapped before the audio starts */
        adrift_synth_set_master_pot(adrift_app_get_synth(), (int16_t)(p->master > 1023 ? 1023 : p->master), true);
    fm1core_adr_ready = 1;
    p->ready = 1;
    fm1core_adr_ui_ms = fm1_ms;
    fm1core_adr_ui();                     /* (a first frame: the boot screen) */
}
void fm1core_adr_tick(uint32_t ms) { fm1_ms = ms; }
void fm1core_adr_frame(void) { fm1core_adr_pass(); }
void fm1core_adr_idle(void) { fm1core_adr_pass(); }

static void fm1core_adr_half(int16_t *o)  /* platform_fm1.c render_half */
{
    adrift_midi_msg_t ev[48];
    uint32_t nev = 0, i;
    while (fm1core_adr_mi_r != fm1core_adr_mi_w && nev < 36u) {
        const uint32_t pkt = fm1core_adr_mi[fm1core_adr_mi_r++ % FM1CORE_ADR_MQ];
        ev[nev].status = (uint8_t)(pkt >> 8);
        ev[nev].data1 = (uint8_t)(pkt >> 16);
        ev[nev].data2 = (uint8_t)(pkt >> 24);
        ev[nev].sample_offset = 0u;
        nev++;
    }
    while (fm1core_adr_kq_r != fm1core_adr_kq_w && nev < 48u)
        ev[nev++] = fm1core_adr_kq[fm1core_adr_kq_r++ % FM1CORE_ADR_KQ];
    adrift_app_audio_block_q23(fm1core_adr_q23, FM1CORE_ADR_HALF, ev, nev);
    adrift_app_mix_line_out_q23(fm1core_adr_q23, FM1CORE_ADR_HALF);
    for (i = 0; i < 2u * FM1CORE_ADR_HALF; i++) {
        int32_t v = fm1core_adr_q23[i];
        v = v > 8388607 ? 8388607 : v < -8388608 ? -8388608 : v;   /* FM1_AUDIO_SAMPLE_MAX / _MIN */
        o[i] = (int16_t)(v >> 8);
    }
}
void fm1core_adr_audio(int16_t *out, uint32_t frames)
{
    uint32_t f;
    if (fm1core_adr_off || !fm1core_adr_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        return;
    }
    for (f = 0; f < frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        uint32_t h;
        if (fm1nor_stall_take()) {        /* an erase: flash_quiesce_enter silences the DMA buffer */
            memset(o, 0, FM1P_BLOCK * 2u * sizeof *o);
            continue;
        }
        for (h = 0; h < FM1P_BLOCK; h += FM1CORE_ADR_HALF)
            fm1core_adr_half(o + 2u * h);
    }
}

static void fm1core_adr_mi_put(uint32_t pkt)
{
    if (fm1core_adr_mi_w - fm1core_adr_mi_r < FM1CORE_ADR_MQ)
        fm1core_adr_mi[fm1core_adr_mi_w++ % FM1CORE_ADR_MQ] = pkt;
}
static void fm1core_adr_rt(uint32_t b)    /* render_half: the clock and transport (CIN F or 5) */
{
    if (b >= 0xF8u)
        fm1core_adr_mi_put(0xFu | b << 8);
}
int fm1core_adr_midi_in(uint32_t pkt)     /* usb.c midi_in_event */
{
    uint32_t cin = pkt & 15u, st = (pkt >> 8) & 0xFFu;
    if (fm1core_adr_off || !fm1core_adr_ready)
        return 1;
    if (FM1CORE_ADR_MQ - (fm1core_adr_mi_w - fm1core_adr_mi_r) < 8u)
        return 0;                         /* (the host keeps the packet) */
    if (fm1sx_in_would_refuse(&fm1core_adr_sxi, pkt))
        return 0;                         /* (a frame waits for the pass: this one after it) */
    pkt &= ~0xF0u;                        /* cable 0 */
    if (cin >= 4u && cin <= 7u) {         /* SysEx (CIN 5: also a lone realtime byte) */
        uint32_t k, nb = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
        for (k = 0; k < nb; k++) {
            uint32_t b = (pkt >> (8u * (k + 1u))) & 0xFFu;
            if (b >= 0xF8u)
                fm1core_adr_rt(b);
        }
        fm1sx_in_pkt(&fm1core_adr_sxi, pkt);
        return 1;
    }
    fm1sx_in_pkt(&fm1core_adr_sxi, pkt); /* (a status ends a frame) */
    if (cin == 0xFu && st >= 0xF8u) {
        fm1core_adr_rt(st);
        return 1;
    }
    if (cin >= 8u && cin <= 0xEu && (st >> 4) == cin)
        fm1core_adr_mi_put(pkt);
    return 1;
}
int fm1core_adr_midi_out_take(uint32_t *pkt)
{
    if (fm1core_adr_off)
        return 0;
    return fm1sx_take(&fm1core_adr_sxo, pkt);   /* (Adrift sends no MIDI: only the update's replies) */
}
void fm1core_adr_dump(void)
{
    const adrift_synth_t *s = adrift_app_get_synth();
    printf("%s: fm1_ms %u  preset %u  group %u  page %u  store writes %u (failed %u)  flash %s\n", FM1CORE_ID,
           (unsigned)fm1_ms, (unsigned)s->preset_index, (unsigned)s->edit_group,
           (unsigned)adrift_app_get_ui()->page, (unsigned)fm1core_adr_writes, (unsigned)fm1core_adr_writes_failed,
           fm1nor_path()[0] ? fm1nor_path() : "RAM only");
}
void fm1core_adr_ui_info(char *buf, uint32_t n)
{
    const adrift_ui_t *ui = adrift_app_get_ui();
    snprintf(buf, n, "preset %u, group %u, page %u%s", (unsigned)adrift_app_get_synth()->preset_index,
             (unsigned)adrift_app_get_synth()->edit_group + 1u, (unsigned)ui->page + 1u,
             ui->boot_active ? ", boot" : "");
}
void fm1core_adr_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
const int8_t *fm1core_adr_keymap(void) { return &fm1core_adr_kmap[0][0]; }

/* ---- the flash (fm1core.h ABI 2) */
uint8_t *fm1core_adr_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_adr_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_adr_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_adr_flash_sync(void)
{
    (void)adrift_preset_store_flush_pending();
    return 1;
}
