/* SPDX-License-Identifier: GPL-3.0-only */
/* The Cardbox core (https://github.com/alex32125/cardbox, the pinned, unmodified submodule cores/cardbox): Alex
 * Wang's clip groovebox (one drum lane, four synth lanes, an arrangement timeline, THE TABLE), an app
 * (firmware/app/) on the M-Vave-OP1 kit's platform (firmware/src/: Felucca's main.c, usb.c, gfx.c, audio.c behind
 * five app calls, app.h). Not Felucca's web/emu/felucca_web.c (so not fw_core.h): this unit is its host build, the
 * firmware's sources in firmware/src/firmware.c's order as its own tests and browser emulator build them
 * (tests/host_platform.h), with the device's HAL replaced by the glue's and main.c's boot and loop driven from the
 * ABI. Unlike tests/host_platform.h, the device's own audio.c (the 128-frame halves, the fade around a save) and
 * ota.c (the M-UPGRADE identity) are compiled in. The family's descriptor (fw_desc.h).
 *
 *   ABI                  the device
 *   init                 main.c fm1_main's boot: the flash check, the palette, panel_init, app_init (the saved
 *                        song and settings, the opening's first picture), audio_init
 *   frame                one pass of main.c's loop: aud_mute 0, the OCT- + OCT+ countdown (UBOOT at 5 s: the core
 *                        exits 3), ota_service, app_frame
 *   idle                 nothing: main.c's wait between frames is an empty loop
 *   audio(128)           audio.c fm1_alnk0_irq, one I2S half: abuf (Q15 << OUT_SHIFT) >> OUT_SHIFT as s16. A save:
 *                        the half after it fades out, its erases are silent, the next half fades in (audio.c)
 *   midi_in              usb.c midi_in_event, and the glue's frame buffer (sysex.h) for the updater's frames
 *   midi_out_take        SysEx replies first, then usb.c's queue (notes, the clock, SONGS > SEND's song dump)
 *   flash                the NOR image (common/nor.c) behind storage_hw.c's st_read / st_erase / st_prog, with its
 *                        area check (store.c's 36 records in 0x97000..0xE0000)
 *
 * The HAL's stand-ins: MASTER is the panel's, the battery reads 700 (tests/host_platform.h's) and USB is up, so the
 * screen shows a charging battery, as a unit on a computer's USB does. Not here: the update itself and UBOOT over
 * USB (ignored), the boot guard, the crash screen, TRS MIDI IN, the CPU meter (no clock inside the ISR: 0),
 * Bluetooth MIDI and the USB MIDI host (0.5: they switch on and find nothing).
 *
 * Statics here are cb_-prefixed where the firmware has no name for them (it is in this unit). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the NOR image */
#include "version.h"
#include "exit.h"                         /* (halted / shutdown: UBOOT is an exit) */
#include "sysex.h"                        /* (core-glue/common) the frame buffer and the reply ring */

/* ---- firmware.c's build options, as tests/host_platform.h has them (FELUCCA_OTA 0: usb.c's SysEx plumbing is the
 * glue's, ota.c itself is compiled in below) */
#define FELUCCA_OTA 0
#define FELUCCA_CDC 0
#define FELUCCA_UAC 0
#define FELUCCA_UART 0
#define FELUCCA_ID "FM-1_900"             /* tools/build.py PRODUCT: every build and release */
#define __attribute__(x)                  /* (no .pool / .noinit sections on the host) */

#define memset kit_memset                 /* (tests/host_platform.h: the target's own, under other names) */
#define memcpy kit_memcpy
#define memcmp kit_memcmp
#include "../../cores/cardbox/firmware/src/platform.h"
#include "../../cores/cardbox/firmware/src/libc.c"
#undef memset
#undef memcpy
#undef memcmp

/* ---------------------------------------------------------- the panel --- */
#define FM1_NCOL 11u
#define FM1_NENC 7u
static const int8_t FM1_KEYMAP[6][FM1_NCOL] = FM1P_KEYMAP_INIT;   /* (hal/fm1_input.h's: the same table) */
static volatile struct {
    uint32_t notes;                       /* bit n = note key n (0 = F3 .. 26 = G5) */
    uint32_t buttons;                     /* bit i = matrix button i (0..13) */
    int16_t enc_steps[FM1_NENC];          /* + = clockwise, matrix encoder ids */
} fm1_in;
static uint8_t cb_led[41];                /* by key id: 0..13 buttons, 14..40 note keys */
static int32_t fm1_enc_take(uint32_t e)
{
    int32_t s = fm1_in.enc_steps[e];
    fm1_in.enc_steps[e] = 0;
    return s;
}
static void fm1_led_key(uint32_t id, int on)
{
    if (id < sizeof cb_led)
        cb_led[id] = (uint8_t)(on != 0);
}
static uint8_t cb_glow[41];               /* the dim glow by key id (KEY LIGHT, 0.5: fm1_led_key_dim); a lit key wins */
static void fm1_led_key_dim(uint32_t id, int on)
{
    if (id < sizeof cb_glow)
        cb_glow[id] = (uint8_t)(on != 0);
}
enum { FM1_ADC_BATT = 3, FM1_ADC_MASTER = 4 };   /* (hal/fm1_adc.h's channels) */
static int32_t cb_master_adc = 700;
static int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? cb_master_adc : 700; }

/* ------------------------------------------------------------- the LCD --- */
/* the panel's frame, RGB565 as sent (high byte first): lcd_fill's colour swapped, lcd_blit's pixels already are */
static uint16_t cb_fb[240 * 240];
static uint32_t cb_draws;
static void lcd_sync(void) {}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    const uint16_t sw = (uint16_t)((c >> 8) | (c << 8));
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            cb_fb[j * 240u + i] = sw;
    cb_draws++;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h && y + j < 240u; j++)
        for (i = 0; i < w && x + i < 240u; i++)
            cb_fb[(y + j) * 240u + x + i] = px[j * w + i];
    cb_draws++;
}
static void lcd_wake_now(void) {}
#include "../../cores/cardbox/firmware/src/gfx.c"
#include "../../cores/cardbox/firmware/src/panel.c"

/* ------------------------------------------------------------ USB-MIDI --- */
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#include "../../cores/cardbox/firmware/src/usb.c"   /* (its SIE driver is never called: the MIDI rings and parser) */
/* Bluetooth MIDI and the USB MIDI host (0.5: platform.h's bt_* and uhost_*, ble.c and uhost.c on the device). No radio
 * and no USB host in a core: BLUETOOTH and USB HOST switch on, a scan finds nothing and no controller arrives (as
 * tests/host_platform.h's simulation with no devices); MIDI stays the host's USB-MIDI */
static uint8_t cb_bt_on, cb_uh_on;
static void bt_enable(int on) { cb_bt_on = (uint8_t)(on != 0); bt_skipped = 0; }
static int bt_state(void) { return cb_bt_on ? BT_ON : BT_OFF; }
static int bt_computer(void) { return 0; }
static void bt_scan(int on) { (void)on; }
static int bt_found(int i, char *name) { (void)i; (void)name; return 0; }
static int bt_connect(int i) { (void)i; return -1; }
static void bt_disconnect(void) {}
static int bt_device(void) { return BT_DEV_IDLE; }
static int bt_device_failed(void) { return 0; }
static int bt_device_needs_pairing(void) { return 0; }
static const char *bt_device_name(void) { return ""; }
static void bt_midi_out(uint32_t pkt) { (void)pkt; }
static void uhost_enable(int on) { cb_uh_on = (uint8_t)(on != 0); }
static int uhost_state(void) { return cb_uh_on ? UHOST_WAITING : UHOST_OFF; }
static int uhost_computer(void) { return !cb_uh_on && usb.config; }
static const char *uhost_name(void) { return ""; }
static int uhost_news(void) { return UHOST_NEWS_NONE; }
#include "../../cores/cardbox/firmware/src/midi.c"

/* ----------------------------------------------------------- the sound --- */
/* audio.c over hal/fm1_audio.h: a half due each call (cb_half the one the DMA has free) */
#include "../../cores/cardbox/firmware/app/app.h"
#define FM1_TICKS_PER_US 24u
static uint32_t fm1_ticks(void) { return 0; }   /* (no clock inside the ISR: its load reads 0) */
#define FM1_AUDIO_HALF 1u
static uint32_t cb_half;
static uint8_t fm1_audio_pending(void) { return FM1_AUDIO_HALF; }
static void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static uint32_t fm1_audio_free_half(void) { return cb_half; }
static void fm1_audio_ack_half(void) {}
static void fm1_audio_init(int32_t *buf, uint32_t words, void (*isr)(void), uint32_t prio)
{
    (void)buf; (void)words; (void)isr; (void)prio;
}
void isr_alnk0(void) {}
#include "../../cores/cardbox/firmware/src/audio.c"

/* ------------------------------------------------------------ the flash --- */
/* storage_hw.c's three calls on the NOR image, with fm1_flash.h's area check. st_erase's audio_fade_out waits for
 * the audio ISR on the device; here time stands still inside a call, so it only asks for the mute: the next half
 * rendered fades out, then the erases' silence plays (fm1core_cb_audio) */
static uint8_t flash_ok;
static int cb_store_ok(uint32_t off, uint32_t n)
{
    return (off >= 0x97000u && off <= 0xE0000u && n <= 0xE0000u - off);   /* (the app's: store.c's area only) */
}
static int st_read(uint32_t off, void *dst, uint32_t n) { return fm1nor_read(off, dst, n); }
static int st_erase(uint32_t off)
{
    if (!cb_store_ok(off, 0x1000u))
        return -8;
    if (aud_live)
        aud_mute = 1;
    return fm1nor_erase(off);
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    return cb_store_ok(off, n) ? fm1nor_prog_span(off, src, n) : -8;
}
#include "../../cores/cardbox/firmware/src/store.c"

/* ------------------------------------------------- the SysEx: ota.c --- */
static fm1sx_in_t cb_sxi;
static fm1sx_out_t cb_sxo;
static int cb_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
#define FM1SX_OTA_C "../../cores/cardbox/firmware/src/ota.c"
#define FM1SX_OTA_IN cb_sxi
#define FM1SX_OTA_OUT cb_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"

/* ------------------------------------------------------------- the app --- */
#include "../../cores/cardbox/firmware/app/app.c"

#undef __attribute__
#include "exit_end.h"

/* ---- the glue's state (hidden: reached only through the descriptor) */
fm1panel_t fm1core_cb_panel;
#define CB_PANEL (&fm1core_cb_panel)
static uint8_t cb_ready;

/* main.c uboot_hold: OCT- + OCT+ held, a countdown from 2 s, UBOOT at 5 s (the core exits 3); letting go cancels */
static int cb_uboot_hold(void)
{
    static uint32_t t0;
    static uint8_t shown;
    const uint32_t both = 1u << panel.btn[B_OCTDN] | 1u << panel.btn[B_OCTUP];
    if ((fm1_in.buttons & both) != both) {
        if (shown) {
            shown = 0;
            app_redraw = 1;
        }
        t0 = fm1_ms;
    } else if (fm1_ms - t0 > 5000u) {
        app_audio_stop();
        lcd_fill(0, 0, 240, 240, T_BG);
        draw_text_box(0, 110, 240, &AF_M, "UBOOT", T_THEME, 1);
        printf("%s: OCT- + OCT+ held 5 s: UBOOT\n", FM1CORE_ID);
        fm1core_exit(3);
        return 1;
    } else if (fm1_ms - t0 > 2000u) {
        uint32_t left = (5000u - (fm1_ms - t0) + 999u) / 1000u;
        if (left != shown) {
            char b[12] = "UBOOT IN ";
            shown = (uint8_t)left;
            b[9] = (char)('0' + left);
            b[10] = 0;
            lcd_fill(0, 0, 240, 240, T_BG);
            draw_text_box(0, 110, 240, &AF_M, b, T_THEME, 1);
        }
    }
    return 0;
}

/* ------------------------------------------------------ input, output --- */
/* held masks (a tap: pressed now, released at the next call; the app finds its own edges from them), the detents by
 * matrix encoder, MASTER as the ADC. The keys are read by the audio ISR too (dbx_seq.c) */
static void cb_in(void)
{
    fm1panel_t *p = CB_PANEL;
    uint32_t i;
    fm1_in.buttons = (p->buttons | fm1p_take_button_taps(p)) & 0x3FFFu;
    fm1_in.notes = (p->keys | fm1p_take_key_taps(p)) & ((1u << 27) - 1u);
    for (i = 0; i < FM1P_NENC; i++)
        fm1_in.enc_steps[i] = (int16_t)(fm1_in.enc_steps[i] + fm1p_take_enc(p, i));
    cb_master_adc = p->master < 0 ? 0 : p->master > 1023 ? 1023 : p->master;
}
static void cb_out(void)
{
    fm1panel_t *p = CB_PANEL;
    uint32_t c, l;
    for (c = 0; c < FM1_NCOL; c++)
        for (l = 0; l < FM1P_NLINE; l++) {
            const int32_t id = FM1_KEYMAP[l + 1u][c];
            p->led[c][l] = id < 0 || id >= 41 ? FM1P_LED_OFF : cb_led[id] ? FM1P_LED_LIT
                         : cb_glow[id] ? FM1P_LED_DIM : FM1P_LED_OFF;
        }
    p->led_play_green = p->led[8][0];
    fm1p_lcd_out(p, cb_fb, cb_draws);
}

/* ------------------------------------------------------- entry points --- */
int fm1core_cb_halted(void) { return fm1core_halted(); }
static void cb_cleanup(void) { fm1nor_close(); }
void fm1core_cb_shutdown(void) { fm1core_run_exit(); }

void fm1core_cb_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write reaches the image at once; shutdown closes the file) */
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
    fm1core_exit_cleanup = cb_cleanup;
}

void fm1core_cb_init(int demo)
{
    fm1panel_t *p = CB_PANEL;
    uint32_t i;
    (void)demo;
    fm1core_exit_cleanup = cb_cleanup;
    fm1sx_in_init(&cb_sxi, cb_sx_accept);
    fm1sx_out_reset(&cb_sxo);
    fm1nor_open();
    if (p->master > 0)                    /* (0: the host gave none; the ADC's 700) */
        cb_master_adc = p->master > 1023 ? 1023 : p->master;
    /* main.c fm1_main's boot */
    flash_ok = 1;
    palette_set(UI_GREY_INDEX);
    memset(&felucca_dbg, 0, sizeof felucca_dbg);
    felucca_dbg.magic = DBG_MAGIC;
    panel_init();
    for (i = 0; i < FM1P_NB; i++)
        p->btn_id[i] = panel.btn[i];
    for (i = 0; i < FM1P_NE - 1u; i++) {
        p->enc_id[i] = panel.enc[i];
        p->enc_dir[i] = (int8_t)(panel.dir[i] < 0 ? -1 : 1);
    }
    p->master = cb_master_adc;
    cb_in();
    app_init();
    audio_init();
    usb.up = usb.config = 1;              /* a host is there: MIDI out flows */
    cb_ready = 1;
    p->ready = 1;
    cb_out();
}
void fm1core_cb_tick(uint32_t ms) { fm1_ms = ms; }
void fm1core_cb_frame(void)               /* one pass of main.c's loop */
{
    if (fm1core_halted() || !cb_ready)
        return;
    cb_in();
    aud_mute = 0;                         /* the sound back after a save's erases */
    if (cb_uboot_hold())
        return;
    ota_service();
    if (usb.uboot_req) {                  /* SysEx F0 22 24 35 7D F7 (the update's 7F key: usb.c drops it here) */
        usb.uboot_req = 0;
        printf("%s: UBOOT requested over USB: ignored (no update inside a core)\n", FM1CORE_ID);
    }
    felucca_dbg.ui_frames++;
    app_frame();
    cb_out();
}
void fm1core_cb_idle(void)
{
    if (fm1core_halted() || !cb_ready)
        return;
    cb_in();
}
void fm1core_cb_audio(int16_t *out, uint32_t frames)
{
    uint32_t f, k;
    if (fm1core_halted() || !cb_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        return;
    }
    for (f = 0; f < frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        const int32_t *a;
        if (!(aud_mute && !aud_muted) && fm1nor_stall_take()) {   /* an erase (after its fade-out): silence */
            memset(o, 0, FM1P_BLOCK * 2u * sizeof *o);
            continue;
        }
        fm1_alnk0_irq();                  /* audio.c: one half (four app_audio blocks) */
        a = &abuf[cb_half * HALF_WORDS];
        for (k = 0; k < FM1P_BLOCK * 2u; k++) {
            const int32_t v = a[k] >> OUT_SHIFT;
            o[k] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        cb_half ^= 1u;
    }
}
int fm1core_cb_midi_in(uint32_t pkt)      /* usb.c ep1_take / midi_in_event */
{
    if (fm1core_halted() || !cb_ready)
        return 1;
    if (MQ - (mi_w - mi_r) < EP1_ROOM)
        return 0;                         /* (the host keeps the packet, as ep1_take leaves it in the endpoint) */
    if (fm1sx_in_would_refuse(&cb_sxi, pkt))
        return 0;
    midi_in_event(pkt);
    fm1sx_in_pkt(&cb_sxi, pkt);
    return 1;
}
int fm1core_cb_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted())
        return 0;
    if (fm1sx_take(&cb_sxo, pkt))
        return 1;                         /* (usb.c ep1_tx: SysEx first) */
    if (mo_r == mo_w)
        return 0;
    *pkt = midi_out_q[mo_r % MQ];
    mo_r++;
    return 1;
}
void fm1core_cb_dump(void)
{
    printf("%s %s: fm1_ms %u  buttons %04X notes %07X  master %d (q12 %u)  view %u lane %u  splash %u\n", FM1CORE_ID,
           APP_VERSION, (unsigned)fm1_ms, (unsigned)fm1_in.buttons, (unsigned)fm1_in.notes, (int)cb_master_adc,
           (unsigned)dsp_master_q12, (unsigned)ui.view, (unsigned)set.lane, (unsigned)ui.splash);
    printf("  midi in %u out %u  sysex in %u frames out %u frames (%u lost)  flash: %s, %u erases\n",
           (unsigned)(mi_w - mi_r), (unsigned)(mo_w - mo_r), (unsigned)cb_sxi.frames, (unsigned)cb_sxo.frames,
           (unsigned)cb_sxo.lost, fm1nor_path()[0] ? fm1nor_path() : "RAM only", (unsigned)fm1nor_stalls());
}
void fm1core_cb_ui_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u lane %u%s", (unsigned)ui.view, (unsigned)set.lane, ui.splash ? " (the opening)" : "");
}
void fm1core_cb_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = audio_cpu_q8 * 100u / 256u;
}
const int8_t *fm1core_cb_keymap(void) { return &FM1_KEYMAP[0][0]; }

/* ---- the flash (fm1core.h ABI 2) */
uint8_t *fm1core_cb_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_cb_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_cb_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_cb_flash_sync(void) { return 1; }   /* (a song is saved when its player says so, never behind their back) */
