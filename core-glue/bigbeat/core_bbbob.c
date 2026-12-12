/* SPDX-License-Identifier: GPL-3.0-only */
/* BB-BOB's glue to and from the ABI (core-api/fm1core.h): the panel, the clock, the NOR image and the three banks,
 * over the firmware side (bbbob_fw.c: fm1_base_main.inc's boot and main loop over the engine), after core_bb1_glue.c.
 *   init      the NOR's power-on (common/nor.c), then the R51 full package's banks where its installer writes them
 *             (bbbob_banks.c: timbres 0xA0000, show / voice 0xB4000, art 0xE8000), written into the image when it
 *             does not hold them already (the firmware itself never writes there), then the firmware's power-on
 *   tick      the device ms, the scan's debounced buttons and keys (a release held for the scan's ~9 ms, as
 *             core_bb1_glue.c), the encoders' detents, then a main-loop pass's input (fm1_base_main.inc input())
 *   frame     the rest of a pass: the MASTER pot, every 100 ms the show / panel draw and the LEDs (the firmware's own
 *             timers); idle: nothing
 *   audio     one 128-frame half per block, silent while a flash erase stalls
 *   LEDs      fm1_led_key's 41 ids (0..13 buttons, 14 + k keys) lit, placed through the FM-1's key map
 * Not here: USB MIDI and its SysEx (remote PLAY / STOP, telemetry, the bank console, the M-UPGRADE identity), TRS
 * MIDI, SAFE MODE, the battery (bbbob_fw.c). The buttons are matrix ids in Felucca's default panel (OCT- 0, OCT+ 1,
 * FX 2 .. REC 13: src/panel.h SWP_OCT_DOWN ..), the encoders Felucca's (0 SELECT, 1 ALGO, 2..5 K1..K4, 6 PRESETS). */
#include <stdio.h>
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "nor.h"
#include "../common/panel.h"

/* bbbob_fw.c */
extern uint16_t fm1core_bbbob_fb[240 * 240];
extern uint32_t fm1core_bbbob_fb_writes;
extern uint8_t fm1core_bbbob_leds[41];
extern int32_t fm1core_bbbob_pot;
void fm1core_bbbob_fw_init(void);
void fm1core_bbbob_fw_ms(uint32_t ms);
void fm1core_bbbob_fw_input(uint32_t pressed, uint32_t released, uint32_t levels, uint32_t downs, uint32_t notes,
                            const int32_t *enc);
void fm1core_bbbob_fw_pass(void);
void fm1core_bbbob_fw_audio(int16_t *o);
uint32_t fm1core_bbbob_fw_state(uint32_t what);
const char *fm1core_bbbob_fw_title(void);
/* bbbob_banks.c */
extern const unsigned char fm1core_bbbob_timbres[], fm1core_bbbob_voice[], fm1core_bbbob_art[];
extern const unsigned fm1core_bbbob_timbres_len, fm1core_bbbob_voice_len, fm1core_bbbob_art_len;
#define FM1CORE_BBBOB_TIMBRES_AT 0xA0000u /* src/timbre_bank.h SW_TB_FLASH_OFFSET */
#define FM1CORE_BBBOB_VOICE_AT 0xB4000u   /* src/voice_bank.h SW_VB_FLASH_OFFSET */
#define FM1CORE_BBBOB_ART_AT 0xE8000u     /* src/art_bank.h SW_ART_BANK_OFFSET */

fm1panel_t fm1core_bbbob_panel;
#define BBP (&fm1core_bbbob_panel)
static const int8_t FM1_KEYMAP_BBBOB[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;   /* vendor/fm1/hal/fm1_input.h's */
#define FM1CORE_BBBOB_RELEASE_MS 9u
static fm1p_edges_t fm1core_bbbob_keys_e, fm1core_bbbob_btn_e;
static uint32_t fm1core_bbbob_btn_held, fm1core_bbbob_key_held, fm1core_bbbob_btn_ms[32], fm1core_bbbob_key_ms[32];
static uint32_t fm1core_bbbob_up, fm1core_bbbob_written;

static void fm1core_bbbob_out(void)
{
    uint32_t r, c;
    for (r = 1; r <= FM1P_NLINE; r++)
        for (c = 0; c < FM1P_NCOL; c++) {
            const int id = FM1_KEYMAP_BBBOB[r][c];
            BBP->led[c][r - 1] = id >= 0 && id < 41 && fm1core_bbbob_leds[id] ? FM1P_LED_LIT : FM1P_LED_OFF;
        }
    BBP->led_play_green = 0;
    fm1p_lcd_out(BBP, fm1core_bbbob_fb, fm1core_bbbob_fb_writes);
}

void fm1core_bbbob_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every erase and program is written through) */
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}
int fm1core_bbbob_boot_options(int fail, const char *reason, int stage)
{
    (void)fail;
    (void)reason;
    (void)stage;
    return 1;
}

static void fm1core_bbbob_bank(uint32_t at, const unsigned char *b, unsigned n)
{
    if (memcmp(fm1nor_image + at, b, n) != 0) {
        fm1nor_write(at, b, n);
        fm1core_bbbob_written++;
    }
}

void fm1core_bbbob_init(int demo)
{
    (void)demo;
    if (BBP->master)
        fm1core_bbbob_pot = BBP->master < 0 ? 0 : BBP->master > 1023 ? 1023 : BBP->master;
    fm1nor_open();
    fm1core_bbbob_bank(FM1CORE_BBBOB_TIMBRES_AT, fm1core_bbbob_timbres, fm1core_bbbob_timbres_len);
    fm1core_bbbob_bank(FM1CORE_BBBOB_VOICE_AT, fm1core_bbbob_voice, fm1core_bbbob_voice_len);
    fm1core_bbbob_bank(FM1CORE_BBBOB_ART_AT, fm1core_bbbob_art, fm1core_bbbob_art_len);
    fm1p_panel_default(BBP);              /* (Felucca's default panel: BB-BOB's matrix ids) */
    fm1core_bbbob_fw_ms(0);
    fm1core_bbbob_fw_init();
    if (!BBP->master)
        BBP->master = fm1core_bbbob_pot;
    fm1core_bbbob_up = 1;
    BBP->ready = 1;
    fm1core_bbbob_out();
}

void fm1core_bbbob_tick(uint32_t ms)
{
    uint32_t i, b, k, down, up, kdown;
    int32_t enc[FM1P_NENC];
    if (!fm1core_bbbob_up)
        return;
    fm1core_bbbob_fw_ms(ms);
    fm1core_bbbob_pot = BBP->master < 0 ? 0 : BBP->master > 1023 ? 1023 : BBP->master;
    b = fm1p_edges(&fm1core_bbbob_btn_e, BBP->buttons, fm1p_take_button_taps(BBP), NULL, NULL);
    k = fm1p_edges(&fm1core_bbbob_keys_e, BBP->keys, fm1p_take_key_taps(BBP), NULL, NULL);
    down = b & ~fm1core_bbbob_btn_held;
    for (i = 0; i < FM1P_NBTN; i++) {
        const uint32_t m = 1u << i;
        if (down & m)
            fm1core_bbbob_btn_ms[i] = ms;
        else if ((fm1core_bbbob_btn_held & m) && !(b & m) && ms - fm1core_bbbob_btn_ms[i] < FM1CORE_BBBOB_RELEASE_MS)
            b |= m;
    }
    up = fm1core_bbbob_btn_held & ~b;
    fm1core_bbbob_btn_held = b;
    kdown = k & ~fm1core_bbbob_key_held;
    for (i = 0; i < FM1P_NKEY; i++) {
        const uint32_t m = 1u << i;
        if (kdown & m)
            fm1core_bbbob_key_ms[i] = ms;
        else if ((fm1core_bbbob_key_held & m) && !(k & m) && ms - fm1core_bbbob_key_ms[i] < FM1CORE_BBBOB_RELEASE_MS)
            k |= m;
    }
    fm1core_bbbob_key_held = k;
    for (i = 0; i < FM1P_NENC; i++)
        enc[i] = fm1p_take_enc(BBP, i);
    fm1core_bbbob_fw_input(down, up, b, kdown, k, enc);   /* (input(): every main-loop pass) */
}

void fm1core_bbbob_frame(void)
{
    if (!fm1core_bbbob_up)
        return;
    fm1core_bbbob_fw_pass();
    fm1core_bbbob_out();
}
void fm1core_bbbob_idle(void) {}

void fm1core_bbbob_audio(int16_t *out, uint32_t frames)
{
    uint32_t f;
    for (f = 0; f + FM1P_BLOCK <= frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        if (!fm1core_bbbob_up || fm1nor_stall_take())
            memset(o, 0, FM1P_BLOCK * 2u * sizeof *o);
        else
            fm1core_bbbob_fw_audio(o);
    }
    if (f < frames)
        memset(out + 2u * f, 0, (size_t)(frames - f) * 2u * sizeof *out);
}

int fm1core_bbbob_midi_in(uint32_t pkt)
{
    (void)pkt;
    return 1;                             /* (USB MIDI's services are not built: taken and dropped) */
}
int fm1core_bbbob_midi_out_take(uint32_t *pkt)
{
    (void)pkt;
    return 0;
}

void fm1core_bbbob_dump(void)
{
    const uint32_t banks = fm1core_bbbob_fw_state(3);
    printf("%s: page %u playing %u tune %u '%s' banks: timbres %u voice %u art %u%s\n", FM1CORE_ID,
           (unsigned)fm1core_bbbob_fw_state(0), (unsigned)fm1core_bbbob_fw_state(1),
           (unsigned)fm1core_bbbob_fw_state(2), fm1core_bbbob_fw_title(), banks & 1u, banks >> 1 & 1u, banks >> 2 & 1u,
           fm1core_bbbob_written ? " (written into the image at this power-on)" : "");
    printf("  flash: %s, %u writes, %u erases with the audio stalled\n",
           fm1nor_path()[0] ? fm1nor_path() : "RAM only", (unsigned)fm1nor_dirty(), (unsigned)fm1nor_stalls());
}
void fm1core_bbbob_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
void fm1core_bbbob_ui_info(char *buf, uint32_t n)
{
    const uint32_t banks = fm1core_bbbob_fw_state(3);
    snprintf(buf, n, "page %u playing %u tune %u '%s' bar %u show %u classics %u banks %u%u%u",
             (unsigned)fm1core_bbbob_fw_state(0), (unsigned)fm1core_bbbob_fw_state(1),
             (unsigned)fm1core_bbbob_fw_state(2), fm1core_bbbob_fw_title(), (unsigned)fm1core_bbbob_fw_state(5),
             (unsigned)fm1core_bbbob_fw_state(6), (unsigned)fm1core_bbbob_fw_state(4), banks & 1u, banks >> 1 & 1u,
             banks >> 2 & 1u);
}
const int8_t *fm1core_bbbob_keymap(void) { return &FM1_KEYMAP_BBBOB[0][0]; }
int fm1core_bbbob_halted(void) { return 0; }
void fm1core_bbbob_shutdown(void) { fm1nor_close(); }

uint8_t *fm1core_bbbob_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_bbbob_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_bbbob_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_bbbob_flash_sync(void) { return 1; }
