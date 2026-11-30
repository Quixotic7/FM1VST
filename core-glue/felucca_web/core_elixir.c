/* SPDX-License-Identifier: GPL-3.0-only */
/* The Elixir core (https://github.com/dmajka/elixir, the pinned, unmodified submodule cores/elixir): Dan Majka's port
 * of the LXR-02 firmware to the FM-1, on Felucca's hardware layer. Its browser unit, web/emu/elixir_web.c, is a host
 * build of the whole device kept by its author, so this unit #includes it, unmodified, for the HAL, the sources in
 * firmware/src/elixir.c's order and the boot (web_power_on). It is not Felucca 1.6's unit (none of its songs, parts,
 * key edges or UI flags), so not fw_core.h: the glue here drives it. The family's descriptor (fw_desc.h).
 *
 *   ABI                  the device
 *   init                 main.c fm1_main's boot (web_power_on: the tables unpacked, the settings, the splash, the
 *                        engine, the last session, MASTER, the LED sweep)
 *   frame / idle         the splash's 1.2 s (MASTER polled, the output muted: fm1_audio_unmute comes after it), then
 *                        main.c's loop: a pass (web_frame: MASTER, the battery, lib_poll, ui_input, the settings'
 *                        and the session's saves, the LEDs, the drawing) in frame(), at most every 15 ms, ui_input
 *                        otherwise; then lib_service and ota_service on a waiting SysEx frame, which the web unit
 *                        leaves to its page. OCT- + OCT+ held from power-on for 5 s: UBOOT (the core exits 3)
 *   audio(128)           audio.c fm1_alnk0_irq, the real ISR (two engine blocks), one I2S half: abuf (Q15 <<
 *                        OUT_SHIFT) >> OUT_SHIFT as s16. Not web_ms's float ring: the half is rendered in the call,
 *                        so the USB stems (below) come out with it
 *   midi_in              usb.c midi_in_event (as the endpoint takes it) and the glue's frame buffer (sysex.h: the
 *                        library's F0 7D 'K' 'T' and the updater's frames)
 *   midi_out_take        the SysEx answers first (usb.c ep1_tx), then the notes (midi_out_q; usb.config = 1)
 *   audio_out (aout1)    the 8-channel USB audio (elixir.c ELIXIR_USB_AUDIO 8): channels 3..8 are the six voices'
 *                        stems, taken where usb.c's ring takes them (voices.c mix_one; before MASTER, the sends and
 *                        the master's effects). A host that takes them is the computer that records: CONFIG > USB
 *                        MIX then works as on the device. (Channels 1-2 are audio()'s, after MASTER: the device's USB
 *                        1-2 are before it)
 *   flash                the web unit's nor[] (1 MiB); flash_sync: the settings, and the session as autosave_poll
 *                        saves it, if nothing plays or sounds
 *
 * The second core. FELUCCA_CPU2 is 0 (the web unit's): one thread renders D1-D3, then SN-HH, then the reverb, as
 * voices.c does when the core does not answer. The sound is the two-core device's: voices.c renders a block ahead of
 * the mixer either way, and model_cap keeps its initial value 2 (rings.c; only main.c cores_boot, not built here,
 * lowers it to 1), so two Rings / Plaits models play at once, as on a unit with both cores. What says otherwise is
 * CONFIG > LOAD alone (cores_why CW_BUILD: "1 CORE: ONE-CORE BUILD", the loads 0 %: no clock runs inside the ISR, so
 * the GRAIN model never drops grains for the load either).
 *
 * Not here: the boot guard, the crash screen, REC held at power-on (one core), the update itself (F0 22 24 35 7F F7:
 * no update inside a core), UBOOT over USB (F0 22 24 35 7D F7: ignored), the TRS jack (the ABI has one MIDI in: all
 * of it is USB's, source 1, so MIDI routing's TRS > USB thru has nothing to pass on), the erase's stall (the web
 * unit's writes are instant: flash_hush's ramp never bites, a save is not heard), an external power sense (usb.config
 * 1: the battery shows as charging).
 *
 * Statics here are el_-prefixed (the firmware is in this unit). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the staged bytes (fm1nor_stage) */
#include "version.h"
#include "exit.h"                         /* (halted / shutdown: UBOOT is an exit) */
#include "env.h"
#include "sysex.h"                        /* (core-glue/common) the frame buffer and the reply ring */

/* ------------------------------------------------- the USB audio's stems --- */
/* usb.c's multichannel producer (UAC_STEMS, FELUCCA_UAC_CH 8), which the web unit builds out (FELUCCA_UAC 0), on the
 * host's buffer instead of the USB ring: the same four calls, the same block layout (UAC_NCH int16s a frame: the mix
 * on 0-1, voice v on 2 + v). voices.c, engine.c, audio.c and ui_draw.c take it through UAC_STEMS as on the device */
#define UAC_STEMS 1
#define UAC_NCH 8u
#define EL_UB 64u                         /* BLOCK (dsp.c; checked below) */
static int16_t el_ub[EL_UB * UAC_NCH];
static int16_t *el_out;                   /* where the next block's stems go (channels 3..8), NULL: nobody records */
static uint32_t el_out_n;                 /* the frames left there */
static uint8_t el_rec;                    /* this half is recorded (uac.feed) */
static void uac_render_start(void) { el_rec = el_out != NULL && el_out_n >= 2u * EL_UB; }
static int16_t *uac_block(void) { return el_rec ? el_ub : NULL; }
static void uac_block_done(void)
{
    uint32_t i, c;
    if (!el_rec)
        return;
    for (i = 0; i < EL_UB; i++)
        for (c = 2u; c < UAC_NCH; c++) {
            const int32_t v = *el_out + el_ub[i * UAC_NCH + c];
            *el_out++ = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    el_out_n -= EL_UB;
}
static uint32_t uac_recording(void) { return el_rec; }
static uint32_t uac_load_pm(uint32_t *glitches)   /* (CONFIG > LOAD: no USB service here, no glitches) */
{
    *glitches = 0;
    return 0;
}

#include "../../cores/elixir/web/emu/elixir_web.c"
#undef memset                             /* (the firmware's own, above only) */
#undef memcpy
#undef memcmp
_Static_assert(BLOCK == EL_UB && HALF_FRAMES == FM1P_BLOCK, "elixir: the engine's block is 64, the I2S half 128");
_Static_assert(NVOICE == 6, "elixir: six stems on channels 3..8");

/* the power-on sweep's picture (the web unit has only its clock: web_anim_run, web_anim_t0) */
#include "../../cores/elixir/firmware/hal/fm1_led_anim.h"

/* ------------------------------------------------- the SysEx: library.c, ota.c --- */
static fm1sx_in_t el_sxi;
static fm1sx_out_t el_sxo;
static int el_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || (n >= 3u && f[0] == 0x7Du && f[1] == 'K' && f[2] == 'T');
}
#define FELUCCA_ID "FM-1_359010504"       /* tools/build.py product_for("v1.5.4") */
#define FM1SX_OTA_C "../../cores/elixir/firmware/src/ota.c"
#define FM1SX_OTA_IN el_sxi
#define FM1SX_OTA_OUT el_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"

/* main.c: lib_service (library.c, FELUCCA_OTA: lib_poll is in web_frame), then ota_service on what is left. lib_send
 * is the web unit's: the answer in web_lib_outb */
static void el_services(void)
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&el_sxi, &p, &n)) {
        web_lib_outn = 0;
        if (lib_in(p, n))
            fm1sx_done(&el_sxi);
        if (web_lib_outn)
            fm1sx_send(&el_sxo, web_lib_outb, web_lib_outn);
        web_lib_outn = 0;
    }
    ota_service();
    if (usb.uboot_req) {
        usb.uboot_req = 0;
        printf("%s: UBOOT requested over USB: ignored (no update inside a core)\n", FM1CORE_ID);
    }
}

/* ---- the glue's state (hidden: reached only through the descriptor) */
fm1panel_t fm1core_el_panel;
#define EL_PANEL (&fm1core_el_panel)
static uint8_t el_ready;
static uint32_t el_t0;                    /* fm1_ms at power-on */

/* ------------------------------------------------------------- flash --- */
/* the image is the web unit's nor[]: erased at power-on, then the staged bytes or a file; the file is rewritten whole
 * after a call in which the firmware wrote (as fw_core.h) */
static char el_path[1024];                /* "" RAM only, FM1CORE_FLASH_STAGED, or the file */
static uint32_t el_file_writes;
static void el_file_write(void)
{
    FILE *f;
    if (!el_path[0] || !strcmp(el_path, FM1CORE_FLASH_STAGED) || el_file_writes == web_flash_writes)
        return;
    f = fopen(el_path, "wb");
    if (f) {
        fwrite(nor, 1, sizeof nor, f);
        fclose(f);
    }
    el_file_writes = web_flash_writes;
}
static void el_flash_open(void)
{
    web_nor_erase();
    if (!strcmp(el_path, FM1CORE_FLASH_STAGED)) {
        uint32_t n = fm1nor_stage_len();
        if (n > sizeof nor)
            n = sizeof nor;
        if (n && fm1nor_stage_bytes())
            memcpy(nor, fm1nor_stage_bytes(), n);
    } else if (el_path[0]) {
        FILE *f = fopen(el_path, "rb");
        if (f) {
            const size_t got = fread(nor, 1, sizeof nor, f);
            (void)got;                    /* (short: the rest stays erased) */
            fclose(f);
        }
    }
    el_file_writes = web_flash_writes;
}
static void el_cleanup(void)
{
    el_file_write();
    el_path[0] = 0;
}

/* ------------------------------------------------------------- input --- */
/* the panel into the web unit's input, as web_buttons / web_keys / web_enc / web_master put it there: held masks (a
 * tap: pressed now, released at the next call) with the edges ui_input takes, the detents by matrix encoder (the
 * panel's enc[] is by matrix id already), MASTER as the ADC. The keys' notes are read from fm1_in.notes */
static void el_in(void)
{
    fm1panel_t *p = EL_PANEL;
    const uint32_t b = (p->buttons | fm1p_take_button_taps(p)) & 0x3FFFu, old = fm1_in.buttons;
    uint32_t i;
    web_pressed |= b & ~old;
    web_released |= old & ~b;
    fm1_in.buttons = b;
    fm1_in.notes = (p->keys | fm1p_take_key_taps(p)) & ((1u << 27) - 1u);
    for (i = 0; i < FM1P_NENC; i++)
        web_enc_steps[i] += fm1p_take_enc(p, i);
    web_master_adc = (uint32_t)(p->master < 0 ? 0 : p->master > 1023 ? 1023 : p->master);
}

/* ------------------------------------------------------------- output --- */
/* the LEDs: lit (fm1_led) full, the steady mid level (fm1_led_mid), the glow (fm1_led_dim; CONFIG's darker glow:
 * fm1_led_dim_level(1)), a breath (fm1_led_breath) its level now (hal/fm1_input.h's curve: a smoothstep squared of a
 * ~1.13 s triangle, up to ~60 % of lit, ~30 % with the darker glow, starting at its peak); the power-on sweep while
 * it runs (its level per LED, 0..64 / 64 of lit, the glow under it); PLAY's green from its place */
#define EL_DIM_LO 24u
static uint32_t el_breath(void)
{
    static uint32_t t0;
    static uint8_t on;
    uint32_t any = 0, c, x, s;
    for (c = 0; c < FM1_NCOL; c++)
        any |= fm1_led_breath[c];
    if (!any) {
        on = 0;
        return 0;
    }
    if (!on) {
        on = 1;
        t0 = fm1_ms;
    }
    x = (512u + (fm1_ms - t0) * 10u / 11u) & 1023u;   /* frames into the breath (a scan frame ~1.1 ms) */
    x >>= 1;
    x = x & 256u ? 511u - x : x;
    s = x * x * (765u - 2u * x) / 65025u;
    s = s * s / 255u;
    return s * (web_dim_lo ? 77u : 154u) / 256u;
}
static void el_show(void)
{
    fm1panel_t *p = EL_PANEL;
    uint32_t c, l;
    const uint32_t br = el_breath(), glow = web_dim_lo ? EL_DIM_LO : FM1P_LED_DIM;
    const int anim = fm1_led_anim_on();
    const uint32_t f = anim ? (web_ticks - web_anim_t0) / (1100u * FM1_TICKS_PER_US) : 0;
    for (c = 0; c < FM1_NCOL; c++)
        for (l = 0; l < FM1P_NLINE; l++) {
            const uint32_t bit = 1u << (l + 1u);
            uint32_t lv = 0;
            if (anim && FM1_KEYMAP[l + 1u][c] >= 0) {
                const uint32_t a = fm1_anim_level(f, (uint32_t)FM1_KEYMAP[l + 1u][c], kset.leds != 0u);
                lv = (a & 0x7Fu) * 255u / FM1_ANIM_FULL;
                if ((a & FM1_ANIM_GLOW) && lv < glow)
                    lv = glow;
            } else if (fm1_led[c] & bit) {
                lv = FM1P_LED_LIT;
            } else {
                if (fm1_led_dim[c] & bit)
                    lv = glow;
                else if (fm1_led_breath[c] & bit)
                    lv = br;
                if ((fm1_led_mid[c] & bit) && lv < FM1P_LED_MID)
                    lv = FM1P_LED_MID;
            }
            p->led[c][l] = (uint8_t)(lv > 255u ? 255u : lv);
        }
    p->led_play_green = p->led[LED_PLAY_GREEN >> 3][(LED_PLAY_GREEN & 7u) - 1u];
    fm1p_lcd_out(p, web_fb, web_draws);
    el_file_write();
}

/* ------------------------------------------------------- the main loop --- */
/* main.c uboot_held, uboot_watch: OCT- + OCT+ held from power-on (looked at 50 ms into the splash) for 5 s; let go of
 * either and it is gone until the next power-on */
static uint8_t el_uboot;
static int el_uboot_watch(void)           /* 1: UBOOT (the core halts) */
{
    const uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
    if (!el_uboot)
        return 0;
    if ((fm1_in.buttons & both) != both) {
        el_uboot = 0;
        return 0;
    }
    if (fm1_ms - el_t0 <= 5000u)
        return 0;
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 110, 240, &AF_M, "UBOOT", T_THEME, 1);
    printf("%s: OCT- + OCT+ held 5 s: UBOOT\n", FM1CORE_ID);
    fm1core_exit(3);
    return 1;
}
static void el_run(int host_frame)
{
    if (web_boot_ms) {                    /* the splash */
        static uint8_t looked;
        const uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
        if (!looked && fm1_ms - el_t0 >= 50u) {
            looked = 1;
            el_uboot = (fm1_in.buttons & both) == both;
        }
        if ((fm1_ms - el_t0) % 10u == 0)
            master_poll();
        if ((int32_t)(fm1_ms - web_boot_ms) < 0)
            return;
        web_boot_ms = 0;                  /* (the output unmuted: fm1core_el_audio) */
        lcd_fill(0, 0, 240, 240, T_BG);
        ui.force = 1;
        if (tbl_state == TBL_BAD)
            ui_message("TABLES BAD");
        web_last_frame = fm1_ms - 15u;
    }
    if (el_uboot_watch())
        return;
    if (host_frame && fm1_ms - web_last_frame >= 15u) {
        web_last_frame = fm1_ms;
        web_frame();
    } else {
        ui_input();
    }
    el_services();
}

/* ------------------------------------------------------- entry points --- */
#include "exit_end.h"

int fm1core_el_halted(void) { return fm1core_halted(); }
void fm1core_el_shutdown(void) { fm1core_run_exit(); }

void fm1core_el_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    const char *p = no_flash || (headless && !flash_path) ? ""
                  : flash_path ? flash_path : "build/" FM1CORE_ID "/flash.bin";
    (void)save_on_exit;                   /* (every write reaches the image at once) */
    snprintf(el_path, sizeof el_path, "%s", p);
    fm1core_exit_cleanup = el_cleanup;
}

static void el_at_exit(void)              /* a queued settings change written (settings_poll: while stopped) */
{
    settings_ms = fm1_ms - 1000u;
    settings_poll();
}

void fm1core_el_init(int demo)
{
    fm1panel_t *p = EL_PANEL;
    uint32_t i;
    (void)demo;
    fm1core_exit_cleanup = el_cleanup;
    fm1sx_in_init(&el_sxi, el_sx_accept);
    fm1sx_out_reset(&el_sxo);
    el_flash_open();
    if (p->master > 0)                    /* (0: the host gave none; the web unit's 700) */
        web_master_adc = (uint32_t)(p->master > 1023 ? 1023 : p->master);
    el_t0 = fm1_ms;
    web_boot();                           /* web_power_on: main.c fm1_main's boot */
    usb.up = 1;                           /* a host is there (usb.config = 1 since web_power_on): MIDI out flows */
    fm1core_atexit(el_at_exit);
    for (i = 0; i < FM1P_NB; i++)
        p->btn_id[i] = panel.btn[i];
    for (i = 0; i < FM1P_NE - 1u; i++) {
        p->enc_id[i] = panel.enc[i];
        p->enc_dir[i] = (int8_t)(panel.dir[i] < 0 ? -1 : 1);
    }
    p->master = (int32_t)web_master_adc;
    el_in();
    el_ready = 1;
    p->ready = 1;
    el_show();
}
void fm1core_el_tick(uint32_t ms)
{
    fm1_ms = ms;
    web_ticks = ms * 1000u * FM1_TICKS_PER_US;
}
static void el_call(int host_frame)
{
    if (fm1core_halted() || !el_ready)
        return;
    el_in();
    el_run(host_frame);
    if (!fm1core_halted())
        el_show();
}
void fm1core_el_frame(void) { el_call(1); }
void fm1core_el_idle(void) { el_call(0); }

void fm1core_el_audio(int16_t *out, uint32_t frames)
{
    uint32_t f, k;
    if (fm1core_halted() || !el_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        el_out = NULL;
        return;
    }
    for (f = 0; f < frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        const int32_t *a = &abuf[web_half * HALF_WORDS];
        fm1_alnk0_irq();                  /* audio.c: one half (two engine blocks) */
        for (k = 0; k < FM1P_BLOCK * 2u; k++) {
            const int32_t v = web_boot_ms ? 0 : a[k] >> OUT_SHIFT;   /* (the codec is muted under the splash) */
            o[k] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        web_half ^= 1u;
    }
    el_out = NULL;                        /* (one audio() a buffer: the host gives the next before the next) */
}
/* aout1: the mix and the six voices' stems (fm1core.h, optional symbols) */
FM1CORE_EXPORT uint32_t fm1core_audio_out_info(void) { return UAC_NCH; }
FM1CORE_EXPORT void fm1core_audio_out(int16_t *buf, uint32_t frames)
{
    el_out = buf;
    el_out_n = buf ? frames : 0;
}

int fm1core_el_midi_in(uint32_t pkt)
{
    if (fm1core_halted() || !el_ready)
        return 1;                         /* (halted: taken and dropped, never "retry") */
    if (MQ - (mi_w - mi_r) < 8u)
        return 0;                         /* (usb.c ep1_take: the packet waits while the ring is full) */
    if (fm1sx_in_would_refuse(&el_sxi, pkt))
        return 0;                         /* (a request waits for the main loop: this one after it) */
    midi_in_event(pkt);
    fm1sx_in_pkt(&el_sxi, pkt);
    return 1;
}
int fm1core_el_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted())
        return 0;
    if (fm1sx_take(&el_sxo, pkt))
        return 1;                         /* (usb.c ep1_tx: SysEx first, never split by notes) */
    if (mo_r == mo_w)
        return 0;
    *pkt = midi_out_q[mo_r % MQ];
    mo_r++;
    return 1;
}
void fm1core_el_dump(void)
{
    printf("%s: fm1_ms %u  buttons %04X notes %07X  master %u (q12 %d)  splash %u\n", FM1CORE_ID, (unsigned)fm1_ms,
           (unsigned)fm1_in.buttons, (unsigned)fm1_in.notes, (unsigned)web_master_adc, (int)master_q12,
           (unsigned)(web_boot_ms != 0));
    printf("  playing %u page %u  models %u %u %u (at most %u)  voices 0x%02X  stems %s  midi in %u out %u\n",
           (unsigned)sq.running, (unsigned)ui.page, (unsigned)mdl[0].type, (unsigned)mdl[1].type,
           (unsigned)mdl[2].type, (unsigned)model_cap, (unsigned)voice_active, el_rec ? "taken" : "off",
           (unsigned)(mi_w - mi_r), (unsigned)(mo_w - mo_r));
    printf("  sysex in %u frames, out %u (%u lost)  flash: %s, %u writes%s\n", (unsigned)el_sxi.frames,
           (unsigned)el_sxo.frames, (unsigned)el_sxo.lost, el_path[0] ? el_path : "RAM only",
           (unsigned)web_flash_writes, settings_dirty ? ", a settings save pending" : "");
}
void fm1core_el_ui_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u track %u pattern %u playing %u models %u,%u,%u cap %u kit '%.8s' tables %u", (unsigned)ui.page,
             (unsigned)ui_track() + 1u, (unsigned)ui_pattern() + 1u, (unsigned)sq.running, (unsigned)mdl[0].type,
             (unsigned)mdl[1].type, (unsigned)mdl[2].type, (unsigned)model_cap, kit_names[kit_loaded],
             (unsigned)(tbl_state == TBL_OK));
}
void fm1core_el_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = cpu_q8 * 100u / 256u;      /* (0: no clock inside the ISR) */
}
const int8_t *fm1core_el_keymap(void) { return &FM1_KEYMAP[0][0]; }

/* ---- the flash (fm1core.h ABI 2) */
uint8_t *fm1core_el_flash(void) { return nor; }
uint32_t fm1core_el_flash_dirty(void) { return web_flash_writes; }
int fm1core_el_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
/* make the image current: the settings if a change is queued, and the session (project.c autosave_poll: into AUTO) if
 * it changed, once stopped and quiet (its 8 s of rest waived). Projects, kits and sounds are written when SAVEd.
 * 1: current; 0: the firmware defers a write (the sequencer runs, something still sounds, the library writes). A
 * locked flash (another app's data: the screen asks), the autosave off or a session that does not fit (its message
 * said so): nothing to wait for */
int fm1core_el_flash_sync(void)
{
    uint32_t sig;
    int ok = 1;
    if (fm1core_halted() || !el_ready || !flash_ok || data_locked)
        return 1;
    if (settings_dirty) {
        settings_ms = fm1_ms - 1000u;
        settings_poll();
        ok = !settings_dirty;
    }
    if (proj_lock)
        return 0;
    if (autosave_on) {
        sig = session_sig();
        if (sig != pj.saved_sig && sig != pj.failed_sig) {
            if (sq.running || quiet_blocks < FS / BLOCK / 2u)
                return 0;
            pj.last_sig = sig;
            pj.sig_ms = fm1_ms - 2000u;
            pj.idle_since = fm1_ms - 8000u;
            autosave_poll();
        }
    }
    el_file_write();
    return ok;
}
