/* SPDX-License-Identifier: GPL-3.0-only */
/* BB1 (https://github.com/TexasRADIO/bb1-firmware, the pinned submodule cores/bb1-firmware): the firmware unit. BB1
 * is a Felucca fork whose own browser build (big-beat/emulator: compile.py, host_prep.py, emu-release.c) is the
 * model: the firmware's unity build (firmware/src/felucca.c) preprocessed and rewritten by bb1_prep.py into
 * bb1_unity.c (the build's bb1/ folder), with the author's emulator driver (emu-release.c) appended; the other BB
 * units are their own objects (core_bb1.cmake). As in the author's build, what follows the preprocessed firmware
 * includes no header (its own libc's prototypes are already there): this file is the firmware's side of the glue,
 * plain functions that core_bb1_glue.c (the ABI: core-api/fm1core.h) calls:
 *   the linker's symbols and the ISR entries the firmware names (big-beat/emulator/wasm_host.c's)
 *   bb1_prep.py's hooks: the NOR's three primitives and the XIP window (common/nor.c's image), the MASTER pot, the
 *   ST7789 at the firmware's SPI calls (wasm_host.c's, into a big-endian frame as sent)
 *   power-on: emu_init (the author's: panel, felucca_init, the target, the factory, the sound library's boot check,
 *   the UI) with the flash and USB up, then what main.c's startup also does and the emulator leaves out
 *   (master_boot, the editor's and MIDI's init)
 *   a main-loop pass as emu_frame runs it (bb_target_input, bank service, LEDs, draw) with the main loop's MASTER
 *   poll, settings save, editor service and M-UPGRADE handshake (ota_service: the identity); the audio quantum as
 *   emu_audio renders it (bb_target_half_begin, then audio_block four times); MIDI in through usb.c's EP1 path
 *   (midi_in_event; a SysEx frame waits while the last one is unread or unanswered), out from its rings as ep1_tx
 *   drains them */
#include "bb1_unity.c"

/* ---- the linker's symbols (as the firmware declares them) and the ISR entries: named, never used on a host ---- */
uint32_t _bss_start[1], _bss_end[1], _data_start[1], _data_end[1], _data_load[1], _pool_start[1], _pool_end[1];
uint32_t _rt_start[1], _rt_end[1], _rt_load[1], _bb_c1_sstack_top[1], _bb_c1_ustack[1], _bb_c1_ustack_top[1];
char _etext[1], _guard0[1], _guard1[1], _sstack_lo[1], _sstack_top[1], _ustack_lo[1];
void isr_alnk0(void) {}
void isr_timer5(void) {}
void bb_c1_entry(void) {}

/* ---- the NOR (common/nor.c, declared here: no header after the firmware) ---- */
extern unsigned char fm1nor_image[];
int fm1nor_read(uint32_t off, void *dst, uint32_t n);
int fm1nor_erase(uint32_t off);
int fm1nor_prog_span(uint32_t off, const void *src, uint32_t n);
unsigned char *const bb1_xip0 = fm1nor_image + 0x4000u;    /* CPU 0x02000000 = flash 0x4000 (hal/fm1_xip.h) */
int bb1_fl_read(unsigned off, void *dst, unsigned n) { return fm1nor_read(off, dst, n) ? -2 : 0; }
int bb1_fl_erase(unsigned off) { return fm1nor_erase(off) ? -2 : 0; }
int bb1_fl_write(unsigned off, const void *src, unsigned n) { return fm1nor_prog_span(off, src, n) ? -2 : 0; }

/* ---- the MASTER pot (0..1023, the panel's), the battery full ---- */
int32_t fm1core_bb1_pot = 1023;
int bb1_adc(unsigned ch)
{
    if (ch == FM1_ADC_MASTER)
        return fm1core_bb1_pot;
    return ch == FM1_ADC_BATT ? 800 : -1;
}

/* ---- the ST7789 at the firmware's SPI calls: the panel's RAM, big-endian RGB565 as sent ---- */
uint16_t fm1core_bb1_lcd[240u * 240u];
uint32_t fm1core_bb1_lcd_writes;
static unsigned bb1_cmd, bb1_x0, bb1_x1 = 239, bb1_y0, bb1_y1 = 239, bb1_x, bb1_y;
void host_panel_cmd(unsigned c)
{
    bb1_cmd = c;
    if (c == 0x2Cu) {
        bb1_x = bb1_x0;
        bb1_y = bb1_y0;
    }
}
void host_panel_data(const void *p, unsigned n)
{
    const uint8_t *b = p;
    unsigned i;
    if (bb1_cmd == 0x2Au && n >= 4u) {
        bb1_x0 = (unsigned)b[0] << 8 | b[1];
        bb1_x1 = (unsigned)b[2] << 8 | b[3];
    } else if (bb1_cmd == 0x2Bu && n >= 4u) {
        bb1_y0 = (unsigned)b[0] << 8 | b[1];
        bb1_y1 = (unsigned)b[2] << 8 | b[3];
    } else if (bb1_cmd == 0x2Cu) {
        for (i = 0; i + 1u < n; i += 2u) {
            if (bb1_x < 240u && bb1_y < 240u)
                fm1core_bb1_lcd[bb1_y * 240u + bb1_x] = (uint16_t)(b[i] | (unsigned)b[i + 1u] << 8);
            if (++bb1_x > bb1_x1) {
                bb1_x = bb1_x0;
                if (++bb1_y > bb1_y1)
                    bb1_y = bb1_y0;
            }
        }
        fm1core_bb1_lcd_writes++;
    }
}

/* ---- the power-on (after the NOR's) ---- */
void fm1core_bb1_fw_init(uint8_t *btn, uint8_t *enc, int8_t *dir)
{
    uint32_t i;
    flash_ok = 1;                         /* (the JEDEC check reads the SPI: the image is the FM-1's flash) */
    usb.config = 1;                       /* a host is there, configured (MIDI in and out) */
    emu_init();
    master_boot();
    bb_editor_target_init();
    bb_midi_reset();
    for (i = 0; i < NB; i++)
        btn[i] = panel.btn[i];
    for (i = 0; i < NE; i++) {
        enc[i] = panel.enc[i];
        dir[i] = panel.dir[i];
    }
}

/* ---- the scan's debounced state (fm1_in), the device ms ---- */
void fm1core_bb1_fw_ms(uint32_t ms) { fm1_ms = ms; }
void fm1core_bb1_fw_input(uint32_t buttons, uint32_t pressed, uint32_t released, uint32_t notes, uint32_t notes_pressed)
{
    fm1_in.buttons = buttons;
    fm1_in.pressed |= pressed;
    fm1_in.released |= released;
    fm1_in.notes = notes;
    fm1_in.notes_pressed |= notes_pressed;
}
void fm1core_bb1_fw_enc(uint32_t i, int32_t steps)
{
    if (i < sizeof fm1_in.enc_steps / sizeof fm1_in.enc_steps[0])
        fm1_in.enc_steps[i] = (int16_t)(fm1_in.enc_steps[i] + steps);
}

/* ---- a main-loop pass (main.c's wait between passes polls bb_target_input again; the author's emulator does not,
 * and neither does this core: one input pass per frame) ---- */
void fm1core_bb1_fw_frame(void)
{
    master_poll();
    bb_editor_target_service();
    if (sx_ready && so_w == so_r)         /* (an empty out ring: its reply never waits on the ring, which only the
                                           * host drains, between calls) */
        ota_service();                    /* the M-UPGRADE handshake (identity); an update is never run */
    bb_target_input();
    bb_target_bank_service();
    settings_poll();
    bb_target_leds();
    bb_target_draw();
    fm1_in.pressed = fm1_in.released = 0;
    fm1_in.notes_pressed = 0;
}

/* ---- one 128-frame quantum (emu_audio's): the DAC's 24-bit stereo -> int16 ---- */
static int32_t bb1_ab[2u * 32u];
void fm1core_bb1_fw_audio(int16_t *o)
{
    uint32_t q, i;
    bb_target_half_begin();
    for (q = 0; q < 4u; q++) {
        audio_block(bb1_ab, 32u);
        for (i = 0; i < 64u; i++) {            /* (the DAC's 24 bits: the author's player scales them by 256 / 2^31) */
            int32_t v = bb1_ab[i] >> 8;
            o[64u * q + i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    }
}

/* ---- MIDI: usb.c's EP1 path in (its room check: ep1_take's), its rings out (SysEx first: ep1_tx) ---- */
int fm1core_bb1_fw_midi_in(uint32_t pkt)
{
    if (sizeof midi_in_q / sizeof midi_in_q[0] - (mi_w - mi_r) < 24u)
        return 0;
    /* a SysEx frame while the last one waits for the main loop (usb.c keeps one: sysex_byte drops the next) or for
     * the editor's reply or snapshot to go out (bb_editor_rx drops it): not now, the host retries (a USB NAK) */
    if ((pkt & 15u) >= 4u && (pkt & 15u) <= 7u && ((pkt >> 8) & 0xFFu) == 0xF0u &&
        (sx_ready || bb_editor_target.reply_pending || bb_editor_target.snapshot_active))
        return 0;
    midi_in_event(pkt);
    return 1;
}
int fm1core_bb1_fw_midi_out(uint32_t *pkt)
{
    if (so_r != so_w) {
        *pkt = sx_out_q[so_r % (sizeof sx_out_q / sizeof sx_out_q[0])];
        so_r++;
        return 1;
    }
    if (!sx_busy && mo_r != mo_w) {
        *pkt = midi_out_q[mo_r % (sizeof midi_out_q / sizeof midi_out_q[0])];
        mo_r++;
        return 1;
    }
    return 0;
}

/* ---- the LEDs (packed row bits per column: lit, mid, breath, the dim glow) and what ui_info / dump say ---- */
const uint8_t *fm1core_bb1_fw_led(uint32_t plane)
{
    return plane == 0 ? fm1_led : plane == 1 ? fm1_led_mid : plane == 2 ? fm1_led_breath : fm1_led_dim;
}
uint32_t fm1core_bb1_fw_state(uint32_t what)
{
    switch (what) {
    case 0: return emu_focus();
    case 1: return emu_nav_page();
    case 2: return emu_running();
    case 3: return emu_sound_kits();
    case 4: return emu_sound_check();
    case 5: return fm1_ms;
    case 6: return fm1_in.buttons;
    case 7: return fm1_in.notes;
    default: return 0;
    }
}
const char *fm1core_bb1_fw_kit(uint32_t layer) { return emu_ui_loaded_kit_name(layer); }
