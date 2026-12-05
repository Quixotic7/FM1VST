/* SPDX-License-Identifier: GPL-3.0-only */
/* CLATTER Pocket (https://github.com/clickysteve/clatter-pocket, the pinned, unmodified submodule
 * cores/clatter-pocket): the core unit. CLATTER Pocket is the Erica Synths LXR-02's drum synthesis (by way of
 * CLATTER) as the FM-1's instrument on M-VAVE's open APP: its firmware/fm1/build.sh takes fm1_open (the submodule
 * third_party/fm1_open), removes the stock instrument application (app/screen.c, project.c, presets.c, samples.c,
 * transfer.c, midi_router.c, fm_library.c, fm_factory.c), puts firmware/fm1/replace/clatter_pocket_app.c in its place
 * and patches app/audio_output.c and app/board/audio.c to render through it. What remains of fm1_open is the board
 * layer (app/board/: the hardware) and the output mix (app/audio_output.c), over the binary SDK's control loop. So
 * this unit is the SDK and the board for the app, after fm1_open's own browser platform (web/engine/Simulator.c,
 * which is the stock app's and cannot be used): the app (clatter_pocket_app.c) is included here unmodified, the
 * engine, panel and sequencer files are their own units with the device build's flags (core_clatter.cmake).
 *
 *   init      the NOR (common/nor.c: the SDK's user partition at 0, 536576 bytes, fm1_flash_size: the store's four
 *             sectors at 430080, as on the device); groove_screen_init, as the SDK calls it at power-on
 *   control   groove_screen_control, the SDK's control task: every 10 ms of device time (fm1_open's Simulator.c
 *             runs it on the same period) and at once after an input change or a request (fm1_control_request).
 *             The engine starts 1.5 s after power-on (START_MS), as on the device; HOME held then is SAFE MODE
 *   input     fm1_controls: the panel's held keys and buttons in the APP's matrix order (fm1p_panel_default), a tap
 *             held for one control pass, the detents since the last read, MASTER as the pot (0..1023)
 *   audio     clatter_pocket_render (the patched audio.c's call), one 128-frame block of Q23 stereo, then
 *             fm1_output_mix's master gain (audio_output.c: a ramp of 8 a block to the app's level 0..127, then
 *             the 24-bit clip); the int16 ABI is the top 16 bits. No USB or Bluetooth audio in (silence)
 *   MIDI in   USB-MIDI packets: channel and system messages to fm1_app_midi_received (FM1_MIDI_USB), as the SDK's
 *             router does; SysEx to fm1_app_sysex (inert: the SDK's own updater is not here)
 *   LEDs, LCD fm1_led_set by key id (0..13 buttons, 14 + k keys), on / off; fm1_screen_blit's native RGB565 into a
 *             240 x 240 frame, sent when it changed
 * Not here: the SDK's firmware update (its M-UPGRADE identity is FM-1_8133700, build.sh), Bluetooth (configure and
 * role succeed, nothing links), the DIN/TRS port, the battery, the audio interrupt's CPU timer (the status line's
 * CPU reads 0.0 %, as a -DPOCKET_DIAGNOSTICS=0 build), fm1_build_id (the SDK's build hash: zeros here). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "../common/version.h"
#include "exit.h"
#include "env.h"
#include "nor.h"

/* the board's audio header (app/board/fm1_audio.h) reads the audio timer's registers: here a timer that stands
 * still (the app's CPU line then reads 0.0 %), the rate the host plays at (the device's I2S runs at 44118 Hz:
 * the sequencer's clock is the engine's block count over this rate, so the tempo is the one heard here) */
#include "fm1_audio.h"
#undef FM1_AUDIO_TIMER_COUNT
#undef FM1_AUDIO_TIMER_PERIOD
#undef FM1_AUDIO_HARDWARE_RATE
#define FM1_AUDIO_TIMER_COUNT 0u
#define FM1_AUDIO_TIMER_PERIOD 0xFFFFFFFFu
#define FM1_AUDIO_HARDWARE_RATE 44100u
#define POCKET_BARRIER() __asm__ volatile("" ::: "memory")   /* (csync on the chip; one thread here) */

#include "clatter_pocket_app.c"

#include "exit_end.h"
#include "../common/panel.h"

static const int8_t FM1CORE_CLT_KEYMAP[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;

/* ---- the SDK: the device ---- */
static uint32_t fm1core_clt_ms;
uint32_t fm1_millis(void) { return fm1core_clt_ms; }
uint32_t fm1_device_irq_save(void) { return 0; }
void fm1_device_irq_restore(uint32_t state) { (void)state; }
void fm1_device_fence(void) {}
uint32_t fm1_device_clock(void) { return 240000000u; }
const unsigned char fm1_build_id[32];
void fm1_audio_stats_read(struct fm1_audio_stats *stats) { memset(stats, 0, sizeof *stats); }
int fm1_bluetooth_configure(unsigned features) { (void)features; return 0; }
int fm1_ble_set_role(enum fm1_ble_role role) { (void)role; return 0; }
static int fm1core_clt_request;
void fm1_control_request(void) { fm1core_clt_request = 1; }

/* ---- the SDK: the controls and the LEDs ---- */
fm1panel_t fm1core_clt_panel;
static uint32_t fm1core_clt_keys, fm1core_clt_btns, fm1core_clt_tap_k, fm1core_clt_tap_b;
static int32_t fm1core_clt_enc[FM1P_NENC];
static int32_t fm1core_clt_master = 1023;
static uint8_t fm1core_clt_led[41];
void fm1_controls_init(void) {}
void fm1_controls_read(struct fm1_controls *value)
{
    unsigned i;
    value->keys = fm1core_clt_keys | fm1core_clt_tap_k;
    value->buttons = fm1core_clt_btns | fm1core_clt_tap_b;
    fm1core_clt_tap_k = fm1core_clt_tap_b = 0;   /* (a tap is seen down by one read, up by the next) */
    for (i = 0; i < 7u; i++) {
        const int32_t d = fm1core_clt_enc[i];
        value->encoders[i] = (int16_t)(d > 32767 ? 32767 : d < -32767 ? -32767 : d);
        fm1core_clt_enc[i] -= value->encoders[i];
    }
    value->knob = (uint16_t)fm1core_clt_master;
    value->battery = 1023;
}
void fm1_led_set(unsigned key, int on)
{
    if (key < sizeof fm1core_clt_led)
        fm1core_clt_led[key] = on != 0;
}

/* ---- the SDK: the screen (native-endian RGB565) ---- */
static uint16_t fm1core_clt_px[240 * 240];
static uint32_t fm1core_clt_lcd_rev, fm1core_clt_lcd_sent;
void fm1_screen_init(void)
{
    memset(fm1core_clt_px, 0, sizeof fm1core_clt_px);
    fm1core_clt_lcd_rev++;
}
int fm1_screen_pending(void) { return 0; }
int fm1_screen_blit(unsigned x, unsigned y, unsigned w, unsigned h, const uint16_t *pixels, size_t count)
{
    unsigned j;
    if (!pixels || x >= 240u || y >= 240u || w > 240u - x || h > 240u - y || count < (size_t)w * h)
        return -1;
    for (j = 0; j < h; j++)
        memcpy(fm1core_clt_px + (y + j) * 240u + x, pixels + (size_t)j * w, (size_t)w * sizeof *pixels);
    fm1core_clt_lcd_rev++;
    return 0;
}

/* ---- the SDK: the user flash partition, the first 536576 bytes of the NOR image ---- */
#define FM1CORE_CLT_FLASH 536576u        /* GROOVE_FLASH_BYTES, ui/pocket_store.c PARTITION_BYTES */
uint32_t fm1_flash_size(void) { return FM1CORE_CLT_FLASH; }
int fm1_flash_read(uint32_t at, void *data, size_t bytes)
{
    if (!data || at > FM1CORE_CLT_FLASH || bytes > FM1CORE_CLT_FLASH - at)
        return FM1_FLASH_INVALID;
    memcpy(data, fm1nor_image + at, bytes);
    return 0;
}
int fm1_flash_write(uint32_t at, const void *data, size_t bytes)
{
    const uint8_t *s = data;
    size_t i;
    if (!data || at > FM1CORE_CLT_FLASH || bytes > FM1CORE_CLT_FLASH - at)
        return FM1_FLASH_INVALID;
    for (i = 0; i < bytes; ++i)
        if ((fm1nor_image[at + i] & s[i]) != s[i])
            return FM1_FLASH_NEEDS_ERASE;
    if (bytes) {
        memcpy(fm1nor_image + at, data, bytes);
        fm1nor_written(at, (uint32_t)bytes);
    }
    return 0;
}
int fm1_flash_erase(uint32_t at)
{
    if (at % FM1_FLASH_SECTOR_BYTES || at > FM1CORE_CLT_FLASH - FM1_FLASH_SECTOR_BYTES)
        return FM1_FLASH_INVALID;
    return fm1nor_erase(at) ? FM1_FLASH_INVALID : 0;
}

/* ---- the control task ---- */
static fm1p_edges_t fm1core_clt_keys_e, fm1core_clt_btn_e;
static uint32_t fm1core_clt_last_ctl;
static uint8_t fm1core_clt_up;

static int fm1core_clt_in(void)          /* the panel into the controls; 1 if anything moved */
{
    fm1panel_t *p = &fm1core_clt_panel;
    uint32_t bt, kt, i, moved = 0;
    int32_t m;
    bt = fm1p_take_button_taps(p);
    kt = fm1p_take_key_taps(p);
    moved |= (p->buttons ^ fm1core_clt_btns) | (p->keys ^ fm1core_clt_keys) | bt | kt;
    fm1core_clt_btns = p->buttons;
    fm1core_clt_keys = p->keys;
    fm1core_clt_tap_b |= bt & ~p->buttons;
    fm1core_clt_tap_k |= kt & ~p->keys;
    for (i = 0; i < FM1P_NENC; i++) {
        const int32_t d = fm1p_take_enc(p, i);
        if (i < 7u && d) {
            fm1core_clt_enc[i] += d;
            moved = 1;
        }
    }
    m = p->master < 0 ? 0 : p->master > 1023 ? 1023 : p->master;
    if (m != fm1core_clt_master) {
        fm1core_clt_master = m;
        moved = 1;
    }
    return moved != 0;
}

static void fm1core_clt_out(void)
{
    fm1panel_t *p = &fm1core_clt_panel;
    static uint8_t shown[41];
    unsigned i;
    for (i = 0; i < sizeof shown; i++)
        if (fm1core_clt_led[i] != shown[i]) {
            shown[i] = fm1core_clt_led[i];
            fm1p_led_id(p, &FM1CORE_CLT_KEYMAP[0][0], (int)i, shown[i] ? 255 : 0);
        }
    if (fm1core_clt_lcd_rev != fm1core_clt_lcd_sent) {
        fm1core_clt_lcd_sent = fm1core_clt_lcd_rev;
        fm1p_lcd_out_native(p, fm1core_clt_px);
    }
}

static void fm1core_clt_control(int force)
{
    if (force || fm1core_clt_request || fm1core_clt_tap_b || fm1core_clt_tap_k ||
        fm1core_clt_ms - fm1core_clt_last_ctl >= 10u) {
        fm1core_clt_request = 0;
        fm1core_clt_last_ctl = fm1core_clt_ms;
        groove_screen_control();
    }
}

int fm1core_clt_halted(void) { return fm1core_halted(); }
void fm1core_clt_shutdown(void) { fm1core_run_exit(); }

void fm1core_clt_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write goes through: nothing kept to save at exit) */
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
}

void fm1core_clt_init(int demo)
{
    fm1panel_t *p = &fm1core_clt_panel;
    (void)demo;
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_set_stall_ms(0);               /* (the SDK keeps the audio running while it programs: FM1_AUDIO_CODE) */
    fm1nor_open();
    fm1p_panel_default(p);                /* the APP's ids are the FM-1's matrix (fm1_input.h: OCT- OCT+ FX .. REC) */
    fm1core_clt_master = p->master > 0 ? (p->master > 1023 ? 1023 : p->master) : 1023;
    p->master = fm1core_clt_master;
    memset(&fm1core_clt_keys_e, 0, sizeof fm1core_clt_keys_e);
    memset(&fm1core_clt_btn_e, 0, sizeof fm1core_clt_btn_e);
    fm1core_clt_ms = 0;
    groove_screen_init();
    fm1core_clt_last_ctl = 0;
    fm1core_clt_up = 1;
    p->ready = 1;
    fm1core_clt_out();
}

void fm1core_clt_tick(uint32_t ms)
{
    if (fm1core_halted() || !fm1core_clt_up)
        return;
    fm1core_clt_ms = ms;
    fm1core_clt_control(fm1core_clt_in());
}
void fm1core_clt_frame(void)
{
    if (fm1core_halted() || !fm1core_clt_up)
        return;
    fm1core_clt_control(fm1core_clt_in());
    fm1core_clt_out();
}
void fm1core_clt_idle(void)
{
    if (fm1core_halted() || !fm1core_clt_up)
        return;
    fm1core_clt_control(fm1core_clt_in());
}

/* ---- the audio: the patched audio.c (clatter_pocket_render) and fm1_output_mix's gain and clip ---- */
static int32_t fm1core_clt_buf[FM1_BLOCK_WORDS];
static unsigned fm1core_clt_gain;
void fm1core_clt_audio(int16_t *out, uint32_t frames)
{
    uint32_t f, i;
    for (f = 0; f + FM1P_BLOCK <= frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        unsigned target;
        int delta;
        if (fm1core_halted() || !fm1core_clt_up) {
            memset(o, 0, FM1P_BLOCK * 2u * sizeof *o);
            continue;
        }
        (void)clatter_pocket_render(fm1core_clt_buf);
        target = clatter_pocket_output_level();
        if (target > 127u)
            target = 127u;
        delta = (int)target - (int)fm1core_clt_gain;
        fm1core_clt_gain = (unsigned)((int)fm1core_clt_gain + (delta > 8 ? 8 : delta < -8 ? -8 : delta));
        for (i = 0; i < 2u * FM1P_BLOCK; i++) {
            int64_t v = ((int64_t)fm1core_clt_buf[i] * fm1core_clt_gain) >> 7;
            v = v > 8388607 ? 8388607 : v < -8388608 ? -8388608 : v;
            o[i] = (int16_t)(v >> 8);
        }
    }
    if (f < frames)
        memset(out + 2u * f, 0, (size_t)(frames - f) * 2u * sizeof *out);
}
_Static_assert(FM1_BLOCK_FRAMES == FM1P_BLOCK && FM1_BLOCK_WORDS == 2 * FM1P_BLOCK, "the APP's block is the ABI's");

/* ---- MIDI in: USB-MIDI packets (CIN in bits 0..3, the bytes from bit 8) ---- */
static uint8_t fm1core_clt_sx[1024];
static uint32_t fm1core_clt_sxn, fm1core_clt_sx_on;
int fm1core_clt_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 15u;
    uint8_t b[3];
    uint32_t n = 0, i;
    if (fm1core_halted() || !fm1core_clt_up)
        return 1;
    b[0] = (uint8_t)(pkt >> 8);
    b[1] = (uint8_t)(pkt >> 16);
    b[2] = (uint8_t)(pkt >> 24);
    if (cin >= 4u && cin <= 7u && (fm1core_clt_sx_on || b[0] == 0xF0u)) {
        n = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
        for (i = 0; i < n; i++) {
            if (b[i] == 0xF0u) {
                fm1core_clt_sx_on = 1;
                fm1core_clt_sxn = 0;
            }
            if (!fm1core_clt_sx_on)
                continue;
            if (fm1core_clt_sxn == sizeof fm1core_clt_sx) {
                fm1core_clt_sx_on = 0;
                continue;
            }
            fm1core_clt_sx[fm1core_clt_sxn++] = b[i];
            if (b[i] == 0xF7u) {
                fm1core_clt_sx_on = 0;
                fm1_app_sysex(fm1core_clt_sx, fm1core_clt_sxn);
            }
        }
        return 1;
    }
    if (b[0] < 0x80u)
        return 1;
    if (b[0] < 0xF0u)
        n = (b[0] & 0xE0u) == 0xC0u ? 2u : 3u;
    else if (b[0] == 0xF1u || b[0] == 0xF3u)
        n = 2u;
    else if (b[0] == 0xF2u)
        n = 3u;
    else if (b[0] != 0xF0u && b[0] != 0xF7u)
        n = 1u;
    if (n && b[0] < 0xF8u)
        fm1core_clt_sx_on = 0;
    if (n)
        fm1_app_midi_received(FM1_MIDI_USB, b, n);
    return 1;
}
int fm1core_clt_midi_out_take(uint32_t *pkt)
{
    (void)pkt;                            /* (CLATTER Pocket sends no MIDI) */
    return 0;
}

/* ---- diagnostics ---- */
void fm1core_clt_dump(void)
{
    printf("clatter: %u ms; state %u; buttons %04X keys %07X; master %d; flash %s, %u writes\n",
           (unsigned)fm1core_clt_ms, (unsigned)state, (unsigned)fm1core_clt_btns, (unsigned)fm1core_clt_keys,
           (int)fm1core_clt_master, fm1nor_path()[0] ? fm1nor_path() : "RAM only", (unsigned)fm1nor_dirty());
}
void fm1core_clt_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
void fm1core_clt_ui_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "state %u, %u MIDI hits", (unsigned)state, (unsigned)status.midi_hits);
}
const int8_t *fm1core_clt_keymap(void) { return &FM1CORE_CLT_KEYMAP[0][0]; }

/* ---- the flash (ABI 2): common/nor.c ---- */
uint8_t *fm1core_clt_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_clt_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_clt_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_clt_flash_sync(void) { return 1; }   /* (the store writes as it goes) */
