/* SPDX-License-Identifier: GPL-3.0-only */
/* The OPLBend Tracker core (https://github.com/AudrenThibault/OPLBend-Tracker, the pinned, unmodified submodule
 * cores/OPLBend-Tracker): Audren's LSDJ-style tracker on an OPL3-style FM engine. The firmware has no browser unit;
 * its host build is the VST plugin's library (plugin/native: firmware/src/tracker.c with FM1_HOST, the tracker's
 * C++ (firmware/amber), the host HAL plugin/native/hal). This core builds that, with this folder's fm1_host.c in
 * place of the plugin's (pthreads: see that file), in its own units (oplbend_fw.c and the tracker's wrappers, with the
 * firmware's own C library renamed: oplbend_rename.h). This unit is the ABI, on Emscripten's C library:
 *
 *   options / init   the 1 MiB flash (the HAL's fm1_host_flash): erased, then the staged bytes or a file; the boot
 *                    and the tracker's main() on a coroutine (common/coro.h), run up to its first wait
 *   tick / frame /   the panel into fm1_in (its matrix ids: the factory table, as the HAL's FM1_KEYMAP; taps held
 *   idle             one ms), then one pass of the tracker (it yields when it waits for the time); the LEDs and the
 *                    LCD out, the flash file written when the image changed
 *   audio(128)       the audio interrupt (audio.c) once per 128-frame half: guest time is the audio rendered, as in
 *                    the plugin. The DAC's 44,118 Hz played at the ABI's 44,100 (0.04 % low)
 *   midi             none: the FM1_HOST build has no usb.c (USB MIDI, the Mac's song transfer, the M-UPGRADE
 *                    identity). midi_in takes and drops, midi_out has nothing
 * The firmware's version and identity are the release's: build.py --release 0.4.1 gives TK_VERSION "V0.4.1" (on the
 * splash and in the tracker) and FELUCCA_ID FM-1_804 (RELEASE_PRODUCT; the identity is unused here, no USB). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the staged bytes (fm1nor_stage) */
#include "coro.h"                         /* (core-glue/common) the tracker's coroutine */
#include "version.h"
#include "exit.h"                         /* fm1core_exit / the park (common/exit.h) */
#include "exit_end.h"                     /* (no exit() in this unit to redirect) */

/* the firmware's side (fm1_host.c) */
void fm1core_obt_fw_main(void *arg);
void fm1core_obt_fw_half(int16_t *out);
uint32_t fm1core_obt_fw_half_frames(void);
void fm1core_obt_fw_input(uint32_t buttons, uint32_t notes, const int32_t *enc, int32_t master);
const uint16_t *fm1core_obt_fw_lcd(void);
uint8_t *fm1core_obt_fw_flash(void);
uint32_t fm1core_obt_fw_flash_size(void);
uint32_t fm1core_obt_fw_ms(void);
uint32_t fm1core_obt_fw_frames(void);
int fm1core_obt_fw_playing(void);
uint32_t fm1core_obt_fw_led(uint32_t c, uint32_t r);
const int8_t *fm1core_obt_fw_keymap(void);

/* ---- the glue's state (hidden: reached only through the descriptor) ---- */
fm1panel_t fm1core_obt_panel;
#define FM1CORE_OBT_PANEL (&fm1core_obt_panel)
#define FM1CORE_OBT_HALF 128u
static fm1coro_t *fm1core_obt_co;
static uint8_t fm1core_obt_booted;
static int16_t fm1core_obt_buf[2u * FM1CORE_OBT_HALF];
static uint32_t fm1core_obt_buf_pos = FM1CORE_OBT_HALF;
static uint8_t *fm1core_obt_shadow;       /* the flash as last written to the file / counted */
static uint32_t fm1core_obt_writes, fm1core_obt_file_writes, fm1core_obt_check_ms;
static char fm1core_obt_path[1024];       /* "" RAM only, FM1CORE_FLASH_STAGED, or the file */

/* fm1_host.c: the firmware stopped (exit, abort, UBOOT, main returned) */
void fm1core_obt_halt(int code, const char *why)
{
    printf("%s: %s: halted\n", FM1CORE_ID, why);
    fm1core_exit(code);                   /* (inside the coroutine: parked there for good) */
}

/* ------------------------------------------------------------- flash --- */
static void fm1core_obt_note_writes(void)   /* the image changed since the last look: one more write */
{
    const uint8_t *f = fm1core_obt_fw_flash();
    const uint32_t n = fm1core_obt_fw_flash_size();
    if (fm1core_obt_shadow && memcmp(fm1core_obt_shadow, f, n)) {
        memcpy(fm1core_obt_shadow, f, n);
        fm1core_obt_writes++;
    }
}
static void fm1core_obt_file_write(void)
{
    FILE *fp;
    fm1core_obt_note_writes();
    if (!fm1core_obt_path[0] || !strcmp(fm1core_obt_path, FM1CORE_FLASH_STAGED) ||
        fm1core_obt_file_writes == fm1core_obt_writes)
        return;
    fp = fopen(fm1core_obt_path, "wb");
    if (fp) {
        fwrite(fm1core_obt_fw_flash(), 1, fm1core_obt_fw_flash_size(), fp);
        fclose(fp);
    }
    fm1core_obt_file_writes = fm1core_obt_writes;
}
static void fm1core_obt_flash_open(void)  /* the power-on */
{
    uint8_t *f = fm1core_obt_fw_flash();
    const uint32_t size = fm1core_obt_fw_flash_size();
    memset(f, 0xFF, size);
    if (!strcmp(fm1core_obt_path, FM1CORE_FLASH_STAGED)) {
        uint32_t n = fm1nor_stage_len();
        if (n > size)
            n = size;
        if (n && fm1nor_stage_bytes())
            memcpy(f, fm1nor_stage_bytes(), n);
    } else if (fm1core_obt_path[0]) {
        FILE *fp = fopen(fm1core_obt_path, "rb");
        if (fp) {
            size_t got = fread(f, 1, size, fp);
            (void)got;                    /* (short: the rest stays erased) */
            fclose(fp);
        }
    }
    fm1core_obt_shadow = (uint8_t *)malloc(size);
    if (fm1core_obt_shadow)
        memcpy(fm1core_obt_shadow, f, size);
}
static void fm1core_obt_cleanup(void)     /* exit / shutdown: the file current, later writes RAM only */
{
    fm1core_obt_file_write();
    fm1core_obt_path[0] = 0;
}

/* ------------------------------------------------------- input, output --- */
static void fm1core_obt_in(void)
{
    fm1panel_t *p = FM1CORE_OBT_PANEL;
    const uint32_t b = (p->buttons | fm1p_take_button_taps(p)) & 0x3FFFu;
    const uint32_t k = (p->keys | fm1p_take_key_taps(p)) & ((1u << 27) - 1u);
    int32_t enc[7];
    uint32_t n;
    for (n = 0; n < 7u; n++)
        enc[n] = fm1p_take_enc(p, n);
    fm1core_obt_fw_input(b, k, enc, p->master > 0 ? p->master : -1);
}
static void fm1core_obt_out(void)
{
    fm1panel_t *p = FM1CORE_OBT_PANEL;
    const uint16_t *lcd = fm1core_obt_fw_lcd();
    uint32_t c, l;
    for (c = 0; c < FM1P_NCOL; c++)
        for (l = 0; l < FM1P_NLINE; l++) {
            const uint32_t v = fm1core_obt_fw_led(c, l + 1u);
            p->led[c][l] = v == 2u ? FM1P_LED_LIT : v ? FM1P_LED_DIM : FM1P_LED_OFF;
        }
    p->led_play_green = p->led[FM1P_PLAY_GREEN_POS >> 3][(FM1P_PLAY_GREEN_POS & 7u) - 1u];
    fm1p_lcd_out_native(p, lcd);          /* (the HAL's picture: native RGB565, as the ST7789 took it) */
}

/* ------------------------------------------------------------ the tracker --- */
static int fm1core_obt_running(void)
{
    return fm1core_obt_booted && !fm1core_halted() && fm1core_obt_co && !fm1coro_done(fm1core_obt_co);
}
static void fm1core_obt_pass(void)
{
    if (fm1coro_resume(fm1core_obt_co) <= 0 && !fm1core_halted()) {
        printf("%s: the tracker returned: halted\n", FM1CORE_ID);
        fm1core_exit(0);
    }
}
static void fm1core_obt_ms(void)          /* one device millisecond: the input, one pass, the output */
{
    if (!fm1core_obt_running())
        return;
    fm1core_obt_in();
    fm1core_obt_pass();
    fm1core_obt_out();
    if (fm1core_obt_fw_ms() - fm1core_obt_check_ms >= 50u) {   /* (the flash compared 20 times a second) */
        fm1core_obt_check_ms = fm1core_obt_fw_ms();
        fm1core_obt_file_write();
    }
}

/* ------------------------------------------------------- entry points --- */
int fm1core_obt_halted(void) { return fm1core_halted(); }
void fm1core_obt_shutdown(void) { fm1core_run_exit(); }
void fm1core_obt_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    const char *p = no_flash || (headless && !flash_path) ? "" : flash_path ? flash_path : "build/" FM1CORE_ID "/flash.bin";
    (void)save_on_exit;                   /* (the image reaches the file within 50 ms; shutdown flushes it) */
    snprintf(fm1core_obt_path, sizeof fm1core_obt_path, "%s", p);
    fm1core_exit_cleanup = fm1core_obt_cleanup;
}
void fm1core_obt_init(int demo)
{
    fm1panel_t *p = FM1CORE_OBT_PANEL;
    (void)demo;
    if (fm1core_obt_booted)
        return;
    fm1core_exit_cleanup = fm1core_obt_cleanup;
    fm1core_exit_park = fm1coro_park;
    fm1core_obt_flash_open();
    fm1p_panel_default(p);                /* (the matrix ids: the HAL's FM1_KEYMAP is the factory table) */
    if (p->master <= 0)
        p->master = 512;
    fm1core_obt_co = fm1coro_new(fm1core_obt_fw_main, NULL, 0);
    if (!fm1core_obt_co) {
        printf("%s: no memory for the tracker's stack: halted\n", FM1CORE_ID);
        fm1core_exit(1);
        return;
    }
    fm1core_obt_booted = 1;
    fm1core_obt_in();
    fm1core_obt_pass();                   /* the boot, up to its first wait */
    fm1core_obt_out();
    p->ready = 1;
}
void fm1core_obt_tick(uint32_t ms) { (void)ms; }
void fm1core_obt_frame(void) { fm1core_obt_ms(); }
void fm1core_obt_idle(void) { fm1core_obt_ms(); }
void fm1core_obt_audio(int16_t *out, uint32_t frames)
{
    uint32_t k;
    for (k = 0; k < frames; k++) {
        if (!fm1core_obt_running()) {
            out[2u * k] = out[2u * k + 1u] = 0;
            continue;
        }
        if (fm1core_obt_buf_pos >= FM1CORE_OBT_HALF) {
            fm1core_obt_fw_half(fm1core_obt_buf);
            fm1core_obt_buf_pos = 0;
        }
        out[2u * k] = fm1core_obt_buf[2u * fm1core_obt_buf_pos];
        out[2u * k + 1u] = fm1core_obt_buf[2u * fm1core_obt_buf_pos + 1u];
        fm1core_obt_buf_pos++;
    }
}
int fm1core_obt_midi_in(uint32_t pkt) { (void)pkt; return 1; }   /* (no USB MIDI in the host build: dropped) */
int fm1core_obt_midi_out_take(uint32_t *pkt) { (void)pkt; return 0; }
void fm1core_obt_dump(void)
{
    printf("%s %s: ms %u, frames %u, song %s; flash writes %u; tracker stack %u B, %u passes\n", FM1CORE_ID,
           FM1CORE_VERSION, (unsigned)fm1core_obt_fw_ms(), (unsigned)fm1core_obt_fw_frames(),
           fm1core_obt_fw_playing() ? "playing" : "stopped", (unsigned)fm1core_obt_writes,
           (unsigned)(fm1core_obt_co ? fm1coro_stack_peak(fm1core_obt_co) : 0),
           (unsigned)(fm1core_obt_co ? fm1coro_resumes(fm1core_obt_co) : 0));
}
void fm1core_obt_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    if (shed)
        *shed = 0;
    if (cpu_pct)
        *cpu_pct = 0;
}
void fm1core_obt_ui_info(char *buf, uint32_t n)
{
    if (!buf || !n)
        return;
    snprintf(buf, n, "ms %u frames %u song %s", (unsigned)fm1core_obt_fw_ms(), (unsigned)fm1core_obt_fw_frames(),
             fm1core_obt_fw_playing() ? "playing" : "stopped");
}
const int8_t *fm1core_obt_keymap(void) { return fm1core_obt_fw_keymap(); }
uint8_t *fm1core_obt_flash(void) { return fm1core_obt_fw_flash(); }
uint32_t fm1core_obt_flash_dirty(void)
{
    fm1core_obt_note_writes();
    return fm1core_obt_writes;
}
int fm1core_obt_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_obt_flash_sync(void)
{
    fm1core_obt_file_write();
    return 1;
}
