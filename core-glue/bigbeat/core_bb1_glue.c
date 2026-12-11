/* SPDX-License-Identifier: GPL-3.0-only */
/* BB1's glue to and from the ABI (core-api/fm1core.h): the panel, the clock, the NOR image and the sound library,
 * over the firmware unit's plain functions (core_bb1.c: the firmware and the author's emulator driver, which see no
 * header of ours).
 *   init      the NOR's power-on (common/nor.c), then, as the author's installer leaves the FM-1, the sound library
 *             at 0xA0000 when the image holds none (an image that holds one keeps it, as an FM-1 keeps it across
 *             application updates; bb1_sounds.c), then the firmware's power-on (core_bb1.c)
 *   tick      the device ms (1000 + the ABI's: emu_init starts the clock at 1000), the TIMER5 scan's debounced keys
 *             and buttons (a press an edge at once, a release after the scan's ~9 ms), the encoders' detents
 *   frame     a main-loop pass, every 15 ms; idle: nothing (main.c's wait polls bb_target_input between passes, the
 *             author's emulator does not: one input pass per frame)
 *   audio     one 128-frame quantum per block, silent while a flash erase stalls (the device's erase holds the CPU)
 *   LEDs      lit, mid, breath (as mid) and the dim glow; the LCD as the firmware sent it
 * Not here (hardware): the second core (held: CPU0 renders, as the author's emulator), TRS MIDI, USB audio and serial,
 * the battery (full), the update loader and UBOOT. */
#include <stdio.h>
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "nor.h"
#include "../common/panel.h"

/* core_bb1.c */
extern int32_t fm1core_bb1_pot;
extern uint16_t fm1core_bb1_lcd[240u * 240u];
extern uint32_t fm1core_bb1_lcd_writes;
void fm1core_bb1_fw_init(uint8_t *btn, uint8_t *enc, int8_t *dir);
void fm1core_bb1_fw_ms(uint32_t ms);
void fm1core_bb1_fw_input(uint32_t buttons, uint32_t pressed, uint32_t released, uint32_t notes, uint32_t notes_pressed);
void fm1core_bb1_fw_enc(uint32_t i, int32_t steps);
void fm1core_bb1_fw_frame(void);
void fm1core_bb1_fw_audio(int16_t *o);
int fm1core_bb1_fw_midi_in(uint32_t pkt);
int fm1core_bb1_fw_midi_out(uint32_t *pkt);
const uint8_t *fm1core_bb1_fw_led(uint32_t plane);
uint32_t fm1core_bb1_fw_state(uint32_t what);
const char *fm1core_bb1_fw_kit(uint32_t layer);
/* bb1_sounds.c */
extern const unsigned char fm1core_bb1_sounds[];
extern const unsigned fm1core_bb1_sounds_len;
#define FM1CORE_BB1_SOUNDS_AT 0xA0000u    /* the installer's address (emu-release.c emu_sound_window) */

fm1panel_t fm1core_bb1_panel;
#define BB1P (&fm1core_bb1_panel)
static const int8_t FM1_KEYMAP_BB1[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;   /* hal/fm1_input.h's, the factory wiring */
#define FM1CORE_BB1_RELEASE_MS 9u
static fm1p_edges_t fm1core_bb1_keys_e, fm1core_bb1_btn_e;
static uint32_t fm1core_bb1_btn_held, fm1core_bb1_key_held, fm1core_bb1_btn_ms[32], fm1core_bb1_key_ms[32];
static uint32_t fm1core_bb1_up, fm1core_bb1_lib;

static void fm1core_bb1_out(void)
{
    const uint8_t *planes[4] = {fm1core_bb1_fw_led(0), fm1core_bb1_fw_led(1), fm1core_bb1_fw_led(2),
                                fm1core_bb1_fw_led(3)};
    static const uint8_t levels[4] = {FM1P_LED_LIT, FM1P_LED_MID, FM1P_LED_MID, FM1P_LED_DIM};
    fm1p_leds_planes(BB1P, planes, levels, 4, FM1P_PLAY_GREEN_POS);
    fm1p_lcd_out(BB1P, fm1core_bb1_lcd, fm1core_bb1_lcd_writes);
}

void fm1core_bb1_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every erase and program is written through) */
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}
int fm1core_bb1_boot_options(int fail, const char *reason, int stage)
{
    (void)fail;
    (void)reason;
    (void)stage;
    return 1;
}

void fm1core_bb1_init(int demo)
{
    (void)demo;
    if (BB1P->master)
        fm1core_bb1_pot = BB1P->master < 0 ? 0 : BB1P->master > 1023 ? 1023 : BB1P->master;
    fm1nor_open();
    if (memcmp(fm1nor_image + FM1CORE_BB1_SOUNDS_AT, "BBSK", 4) != 0) {
        fm1nor_write(FM1CORE_BB1_SOUNDS_AT, fm1core_bb1_sounds, fm1core_bb1_sounds_len);
        fm1core_bb1_lib = 1;
    }
    fm1core_bb1_fw_ms(1000u);
    fm1core_bb1_fw_init(BB1P->btn_id, BB1P->enc_id, BB1P->enc_dir);
    if (!BB1P->master)
        BB1P->master = fm1core_bb1_pot;
    fm1core_bb1_up = 1;
    BB1P->ready = 1;
    fm1core_bb1_out();
}

void fm1core_bb1_tick(uint32_t ms)
{
    uint32_t i, b, k, down, up, kdown;
    if (!fm1core_bb1_up)
        return;
    fm1core_bb1_fw_ms(1000u + ms);
    fm1core_bb1_pot = BB1P->master < 0 ? 0 : BB1P->master > 1023 ? 1023 : BB1P->master;
    b = fm1p_edges(&fm1core_bb1_btn_e, BB1P->buttons, fm1p_take_button_taps(BB1P), NULL, NULL);
    k = fm1p_edges(&fm1core_bb1_keys_e, BB1P->keys, fm1p_take_key_taps(BB1P), NULL, NULL);
    down = b & ~fm1core_bb1_btn_held;
    for (i = 0; i < FM1P_NBTN; i++) {
        const uint32_t m = 1u << i;
        if (down & m)
            fm1core_bb1_btn_ms[i] = ms;
        else if ((fm1core_bb1_btn_held & m) && !(b & m) && ms - fm1core_bb1_btn_ms[i] < FM1CORE_BB1_RELEASE_MS)
            b |= m;
    }
    up = fm1core_bb1_btn_held & ~b;
    fm1core_bb1_btn_held = b;
    kdown = k & ~fm1core_bb1_key_held;
    for (i = 0; i < FM1P_NKEY; i++) {
        const uint32_t m = 1u << i;
        if (kdown & m)
            fm1core_bb1_key_ms[i] = ms;
        else if ((fm1core_bb1_key_held & m) && !(k & m) && ms - fm1core_bb1_key_ms[i] < FM1CORE_BB1_RELEASE_MS)
            k |= m;
    }
    fm1core_bb1_key_held = k;
    fm1core_bb1_fw_input(b, down, up, k, kdown);
    for (i = 0; i < FM1P_NENC; i++) {
        int32_t s = fm1p_take_enc(BB1P, i);
        if (s)
            fm1core_bb1_fw_enc(i, s);
    }
}

void fm1core_bb1_frame(void)
{
    if (!fm1core_bb1_up)
        return;
    fm1core_bb1_fw_frame();
    fm1core_bb1_out();
}
void fm1core_bb1_idle(void) {}         /* (the author's emulator: one input pass per frame) */

void fm1core_bb1_audio(int16_t *out, uint32_t frames)
{
    uint32_t f;
    for (f = 0; f + FM1P_BLOCK <= frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        if (!fm1core_bb1_up || fm1nor_stall_take())
            memset(o, 0, FM1P_BLOCK * 2u * sizeof *o);
        else
            fm1core_bb1_fw_audio(o);
    }
    if (f < frames)
        memset(out + 2u * f, 0, (size_t)(frames - f) * 2u * sizeof *out);
}

int fm1core_bb1_midi_in(uint32_t pkt) { return fm1core_bb1_up ? fm1core_bb1_fw_midi_in(pkt) : 1; }
int fm1core_bb1_midi_out_take(uint32_t *pkt) { return fm1core_bb1_up ? fm1core_bb1_fw_midi_out(pkt) : 0; }

void fm1core_bb1_dump(void)
{
    printf("%s: fm1_ms %u  buttons %04X notes %07X  master %d  sound library: %u kits (boot check %u)%s\n",
           FM1CORE_ID, (unsigned)fm1core_bb1_fw_state(5), (unsigned)fm1core_bb1_fw_state(6),
           (unsigned)fm1core_bb1_fw_state(7), (int)fm1core_bb1_pot, (unsigned)fm1core_bb1_fw_state(3),
           (unsigned)fm1core_bb1_fw_state(4), fm1core_bb1_lib ? ", written into the image at this power-on" : "");
    printf("  flash: %s, %u writes, %u erases with the audio stalled\n",
           fm1nor_path()[0] ? fm1nor_path() : "RAM only", (unsigned)fm1nor_dirty(), (unsigned)fm1nor_stalls());
}
void fm1core_bb1_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
void fm1core_bb1_ui_info(char *buf, uint32_t n)
{
    const char *kit = fm1core_bb1_fw_kit(0);
    snprintf(buf, n, "focus %u page %u running %u sampled kits %u kit A '%s'", (unsigned)fm1core_bb1_fw_state(0),
             (unsigned)fm1core_bb1_fw_state(1), (unsigned)fm1core_bb1_fw_state(2), (unsigned)fm1core_bb1_fw_state(3),
             kit ? kit : "");
}
const int8_t *fm1core_bb1_keymap(void) { return &FM1_KEYMAP_BB1[0][0]; }
int fm1core_bb1_halted(void) { return 0; }
void fm1core_bb1_shutdown(void) { fm1nor_close(); }

uint8_t *fm1core_bb1_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_bb1_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_bb1_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_bb1_flash_sync(void) { return 1; }
