/* SPDX-License-Identifier: GPL-3.0-only */
/* zp12 3.0 by zvenson (https://github.com/zvenson/zp12, the pinned submodule cores/zp12 at tag v3.0 = 70972d2): the
 * core unit. zp12 is its own firmware (firmware/src/zp12.c: a 12-bit sampling drum machine) on the platform of SLOOP /
 * Felucca as sloopDX carries it (usb.c, ota.c, the boot guard), not a SLOOP fork: no felucca.c, so not the family's
 * sloop_fw.c. Its browser simulator (sim/sim.c) runs the firmware's own sources unchanged on a fake FM-1 (sim/hal: the
 * screen, keys, LEDs, clock, I2S), the main loop as a coroutine; this unit does what sim.c does, on the ABI's clock:
 *   the HAL      sim/hal's headers (the include path, core_zp12.cmake), but the flash and the XIP window: zp12_hal/
 *                (the same API on common/nor.c's image, so saves land in the core's flash and stall the audio)
 *   init         the NOR (a blank one gets the factory kit at ZK_LO, as the package's loader writes it, from the
 *                generated zp12_kit.h: the waves, built here without KIT_NO_DATA), then fm1_cstart on a coroutine
 *                (common/coro.h) up to its first wait: lcd_init, the splash with its drums
 *   tick(ms)     TIMER4 + 24000 ticks a ms, the TIMER5 ISR (fm1_ms), the panel into fm1_in (held, edges, detents,
 *                MASTER), one pass of the main loop (fm1_wdt_feed / fm1_delay_* park it: sim_yield)
 *   audio        the ALNK0 ISR whenever the next 128-frame half is due (sp_render, the punch-ins, MASTER, sp_out's
 *                knee), its 24-bit words as int16 (common/fifo.h); an erase's stall is silence
 *   MIDI         USB-MIDI packets into usb.c's own parser (midi_in_event: notes and clock to midi_in_q, SysEx to
 *                sysex_byte and its one frame, sx_frame, for the web tools' link sp_link.c and ota.c's identity);
 *                out of usb.c's rings (sx_out_q first, then midi_out_q), as ep1_tx sends them
 *   LEDs, LCD    fm1_led / fm1_led_dim (lit / glow), sim_fb (the ST7789's RAM as lcd.c writes it)
 * Not here (hardware, as in the simulator): USB enumeration and USB audio (FELUCCA_UAI: sampling from a computer
 * over USB hears silence; sampling from the browser editor is the editor's), the TRS MIDI IN (sim/hal fm1_uart.h),
 * the battery, the update modes: M-UPGRADE's start key and UBOOT's (usb.ota_req / uboot_req) are cleared, the core
 * runs on (the device would leave for its updater / ROM loader); OCT- held at power-on (the USB rescue) is not held. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "exit.h"
#include "env.h"
#include "nor.h"
#include "coro.h"
#include "fifo.h"
#include "ticks.h"
#include "panel.h"

/* fm1_cstart's linker symbols: empty ranges (C data is initialised by the module's image), as sim.c */
uint32_t fm1core_zp_nil[1];
#define _data_start fm1core_zp_nil
#define _data_end fm1core_zp_nil
#define _data_load fm1core_zp_nil
#define _bss_start fm1core_zp_nil
#define _bss_end fm1core_zp_nil
#define _pool_start fm1core_zp_nil
#define _pool_end fm1core_zp_nil
#define _rt_start fm1core_zp_nil
#define _rt_end fm1core_zp_nil
#define _rt_load fm1core_zp_nil

#define ZP12_SIM 1                              /* (midi_uart.c: sim/hal's fm1_uart.h, not the registers) */
#define memset zp_memset                        /* (libc.c's own, under other names: the host's libc stays) */
#define memcpy zp_memcpy
#define memcmp zp_memcmp
#include "zp12.c"
#undef memset
#undef memcpy
#undef memcmp

void isr_timer5(void) { fm1_timer5_irq(); }    /* (on the device: hal/fm1_isr.S wrappers) */
void isr_alnk0(void) { fm1_alnk0_irq(); }

/* ---- the main loop as a coroutine (sim.c: ucontext / Asyncify) ---- */
static fm1coro_t *fm1core_zp_co;
static uint8_t fm1core_zp_booted;
static void sim_yield(void) { fm1coro_yield(); }
static void sim_halt(uint32_t why)              /* 1 reboot, 2 UBOOT, 3 update: the FM-1 stops (exit parks the loop) */
{
    printf("fm1core %s: %s: halted\n", FM1CORE_ID, why == 1u ? "reboot" : why == 2u ? "UBOOT" : "update mode");
    exit(why == 1u ? 2 : 3);
}
static void fm1core_zp_main(void *arg)
{
    (void)arg;
    fm1_cstart();                               /* (never returns) */
}
static int fm1core_zp_running(void) { return fm1core_zp_booted && !fm1core_halted() && !fm1coro_done(fm1core_zp_co); }
static void fm1core_zp_pass(void)
{
    if (usb.ota_req || usb.uboot_req) {         /* (the update keys over USB: not in a core, see the top) */
        printf("fm1core %s: %s key over USB ignored\n", FM1CORE_ID, usb.ota_req ? "M-UPGRADE" : "UBOOT");
        usb.ota_req = 0;
        usb.uboot_req = 0;
    }
    if (fm1coro_resume(fm1core_zp_co) <= 0 && !fm1core_halted()) {
        printf("fm1core %s: the main loop returned: halted\n", FM1CORE_ID);
        fm1core_exit(0);
    }
}

/* ---- the panel ---- */
fm1panel_t fm1core_zp_panel;
#define FM1CORE_ZP_PANEL (&fm1core_zp_panel)
static const int8_t fm1core_zp_keymap[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;
static fm1p_edges_t fm1core_zp_kedge, fm1core_zp_bedge;
static uint32_t fm1core_zp_last_ms;
static uint16_t fm1core_zp_fb_seen[240 * 240];

static void fm1core_zp_in(void)                 /* the debounced state and its edges, as fm1_input_tick leaves them */
{
    fm1panel_t *p = FM1CORE_ZP_PANEL;
    uint32_t kd = 0, ku = 0, bd = 0, bu = 0, i, keys, btns;
    keys = fm1p_edges(&fm1core_zp_kedge, p->keys & 0x7FFFFFFu, fm1p_take_key_taps(p) & 0x7FFFFFFu, &kd, &ku);
    btns = fm1p_edges(&fm1core_zp_bedge, p->buttons & 0x3FFFu, fm1p_take_button_taps(p) & 0x3FFFu, &bd, &bu);
    fm1_in.notes = keys;
    fm1_in.notes_pressed |= kd;
    fm1_in.buttons = btns;
    fm1_in.pressed |= bd;
    fm1_in.released |= bu;
    for (i = 0; i < FM1_NENC; i++)
        fm1_in.enc_steps[i] = (int16_t)(fm1_in.enc_steps[i] + fm1p_take_enc(p, i));
    fm1_in.frames++;
    sim_master10 = p->master < 0 ? 0 : p->master > 1023 ? 1023 : p->master;
}
static void fm1core_zp_out(int lcd)            /* lcd: the screen too (init and frame: a compare of 115 KB) */
{
    fm1panel_t *p = FM1CORE_ZP_PANEL;
    uint32_t c, l;
    for (c = 0; c < FM1P_NCOL; c++)
        for (l = 0; l < FM1P_NLINE; l++) {
            const uint32_t bit = 1u << (l + 1u);
            p->led[c][l] = (uint8_t)((fm1_led[c] & bit) ? FM1P_LED_LIT : (fm1_led_dim[c] & bit) ? FM1P_LED_DIM
                                                                                                  : FM1P_LED_OFF);
        }
    p->led_play_green = 0;
    if (lcd && memcmp(fm1core_zp_fb_seen, sim_fb, sizeof fm1core_zp_fb_seen)) {   /* (only when the screen changed) */
        memcpy(fm1core_zp_fb_seen, sim_fb, sizeof fm1core_zp_fb_seen);
        fm1p_lcd_out_native(p, sim_fb);
    }
}

/* ---- the sound: the ALNK0 ISR, one half (128 frames) a render ---- */
static fm1fifo_t fm1core_zp_fifo;
static void fm1core_zp_render(void *ctx, void *buf, uint32_t frames)
{
    (void)ctx;
    if (!sim_aon || !sim_abuf || !sim_audio_isr) {
        memset(buf, 0, (size_t)frames * 2u * sizeof(int32_t));
        return;
    }
    sim_ahalf ^= 1u;
    sim_audio_isr();
    memcpy(buf, sim_abuf + sim_ahalf * sim_ahalf_words, (size_t)frames * 2u * sizeof(int32_t));
}

/* ---- the entry points (core_zp12_desc.c) ---- */
int fm1core_zp_halted(void) { return fm1core_halted(); }
void fm1core_zp_shutdown(void) { fm1core_run_exit(); }
void fm1core_zp_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                         /* (zp12 saves by itself, 3 s after a change, when quiet) */
    fm1core_exit_cleanup = fm1nor_close;
    fm1nor_options(flash_path, no_flash, headless, NULL);
}
void fm1core_zp_init(int demo)
{
    fm1panel_t *p = FM1CORE_ZP_PANEL;
    uint32_t i, blank = 1;
    (void)demo;
    if (fm1core_zp_booted)
        return;
    fm1core_exit_cleanup = fm1nor_close;
    fm1core_exit_park = fm1coro_park;
    fm1nor_open();
    for (i = 0; i < FM1NOR_SIZE && blank; i++)
        blank = fm1nor_image[i] == 0xFFu;
    if (blank)                                  /* a new FM-1: the factory kit where the package puts it */
        fm1nor_write(ZK_LO, KIT_DATA, KIT_BYTES);
    fm1p_panel_default(p);
    if (!p->master)
        p->master = 1023;                       /* (the host gave none: sim/hal's full MASTER) */
    fm1t_set_ms(0);
    fm1core_zp_last_ms = 0;
    usb.config = 1;                             /* a host is there: MIDI out flows (usb.c midi_out_event) */
    fm1fifo_init(&fm1core_zp_fifo, HALF_FRAMES, 2, FM1FIFO_S32, 8, fm1core_zp_render, NULL);
    fm1core_zp_co = fm1coro_new(fm1core_zp_main, NULL, 0);
    if (!fm1core_zp_co) {
        printf("fm1core %s: no memory for the main loop's stack: halted\n", FM1CORE_ID);
        fm1core_exit(1);
        return;
    }
    fm1core_zp_booted = 1;
    fm1core_zp_in();
    fm1core_zp_pass();                          /* the boot, up to its first wait */
    if (!fm1core_halted()) {
        p->ready = 1;
        fm1core_zp_out(1);
    }
}
void fm1core_zp_tick(uint32_t ms)
{
    if (!fm1core_zp_running())
        return;
    fm1t_set_ms(ms);
    sim_ticks += (ms - fm1core_zp_last_ms) * 1000u * FM1_TICKS_PER_US;   /* TIMER4 */
    fm1core_zp_last_ms = ms;
    if (sim_timer_isr)
        sim_timer_isr();                        /* TIMER5: fm1_ms */
    fm1core_zp_in();
    fm1core_zp_pass();
}
void fm1core_zp_frame(void)
{
    if (fm1core_zp_running())
        fm1core_zp_out(1);
}
void fm1core_zp_idle(void)
{
    if (fm1core_zp_running())
        fm1core_zp_out(0);                      /* (the LEDs; the screen with the next frame) */
}
void fm1core_zp_audio(int16_t *stereo, uint32_t frames)
{
    while (frames) {
        const uint32_t k = frames < FM1P_BLOCK ? frames : FM1P_BLOCK;
        if (!fm1core_zp_running() || fm1nor_stall_take())   /* (an erase: the ISR does not run) */
            memset(stereo, 0, (size_t)k * 2u * sizeof *stereo);
        else
            fm1fifo_pull(&fm1core_zp_fifo, stereo, k);
        stereo += 2u * k;
        frames -= k;
    }
}
int fm1core_zp_midi_in(uint32_t pkt)            /* usb.c ep1_take: no room, the packet waits (NAK) */
{
    const uint32_t cin = pkt & 0xFu;
    if (!fm1core_zp_running())
        return 1;
    if (MQ - (mi_w - mi_r) < 8u)
        return 0;
    if (cin >= 4u && cin <= 7u && ((pkt >> 8) & 0xFFu) == 0xF0u && sx_ready)
        return 0;                               /* (a new frame while the last one waits for the loop: later) */
    midi_in_event(pkt);
    return 1;
}
int fm1core_zp_midi_out_take(uint32_t *pkt)     /* usb.c ep1_tx: SysEx first, then the MIDI out ring */
{
    if (!fm1core_zp_running())
        return 0;
    if (so_r != so_w) {
        *pkt = sx_out_q[so_r % SXQ];
        so_r++;
        return 1;
    }
    if (mo_r != mo_w) {
        *pkt = midi_out_q[mo_r % MQ];
        mo_r++;
        return 1;
    }
    return 0;
}
void fm1core_zp_dump(void)
{
    printf("fm1core %s %s: fm1_ms %u, page %u, playing %u, bpm %u.%u, loop %u; flash writes %u, erases %u; main loop "
           "stack %u B, %u passes\n", FM1CORE_ID, FM1CORE_VERSION, (unsigned)fm1_ms, (unsigned)ui.page,
           (unsigned)sq.playing, (unsigned)(sq.bpm10 / 10u), (unsigned)(sq.bpm10 % 10u), (unsigned)sq.seg + 1u,
           (unsigned)fm1nor_dirty(), (unsigned)fm1nor_stalls(), (unsigned)fm1coro_stack_peak(fm1core_zp_co),
           (unsigned)fm1coro_resumes(fm1core_zp_co));
}
void fm1core_zp_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    if (shed)
        *shed = 0;
    if (cpu_pct)
        *cpu_pct = 0;
}
void fm1core_zp_ui_info(char *buf, uint32_t n)
{
    if (!buf || !n)
        return;
    if (!fm1core_zp_booted) {
        snprintf(buf, n, "off");
        return;
    }
    snprintf(buf, n, "page %u, loop %u, bank %s%s%s", (unsigned)ui.page, (unsigned)sq.seg + 1u, ui.pair ? "C/D" : "A/B",
             sq.playing ? ", playing" : "", sq.recording ? ", recording" : "");
}
const int8_t *fm1core_zp_keymap_get(void) { return &fm1core_zp_keymap[0][0]; }
uint8_t *fm1core_zp_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_zp_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_zp_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
/* the image current: zp12 writes every own sample at once and its store when stopped and quiet (3 s after a change,
 * or SAVE): a change not saved yet is asked for (ui.save_req, the next pass), 0 until it is in */
int fm1core_zp_flash_sync(void)
{
    if (!fm1core_zp_running())
        return 1;
    if (zs_sig() == zs_saved_sig)
        return 1;
    ui.save_req = 1;
    return 0;
}

__attribute__((destructor)) static void fm1core_zp_fini(void)   /* the module's unload: the main loop's stack */
{
    if (fm1core_zp_co && !fm1coro_inside()) {
        fm1coro_free(fm1core_zp_co);
        fm1core_zp_co = NULL;
    }
}

#include "exit_end.h"
