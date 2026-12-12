/* SPDX-License-Identifier: GPL-3.0-only */
/* The OPLBend Tracker core's firmware side: the file firmware/src/tracker.c includes as "fm1_host.c" when built with
 * FM1_HOST (in place of main.c, usb.c and ota.c), found here first on the include path (core_oplbendtracker.cmake), in
 * place of the VST plugin's own (plugin/native/fm1_host.c, pthreads). The HAL stays the plugin's (plugin/native/hal:
 * the FM-1's hardware layer on the host: guest time = the audio rendered, the ST7789 drawn into a picture, 1 MiB of
 * NOR in RAM), as the author's host build has it. What this file adds, for core_oplbendtracker.c (the ABI, another
 * translation unit: this one has the firmware's own libc, oplbend_rename.h):
 *   - the device's boot (main.c fm1_main, without the chip's parts: no USB, no timers): the JEDEC check, lcd_init,
 *     the splash (main.c's, the generated fm1_splash.h), MASTER, opl3_reset, audio_init, the 2.5 s on the splash,
 *     then the tracker's main() (firmware/amber/main.cpp), on the glue's coroutine (common/coro.h);
 *   - the tracker's wait for the time to move on (its loops read fm1_ms / fm1_ticks, or feed the watchdog): after
 *     OBT_SPINS reads of the same time the coroutine yields (the plugin's host_poll sleeps there), never with the IRQs
 *     off (fm1_crit_prof: a busy-wait with them off creeps the clock, as TIMER4 runs on the chip);
 *   - the audio interrupt (audio.c fm1_alnk0_irq) once per 128-frame half, from the glue's audio(): guest time is the
 *     audio rendered (host_frames), as in the plugin;
 *   - fm1_entretien (main.c's, once a frame from swiWaitForVBlank): MASTER, OCT- + OCT+ held 5 s = UBOOT (its
 *     countdown with main.c's sys_message), without the USB parts (no usb.c here: the Mac's song transfer, the
 *     M-UPGRADE handshake and USB MIDI are not in the FM1_HOST build);
 *   - the plugin's Mac hooks answered as "no Mac": PROJECT > LOAD from the Mac gets "none chosen" (the songs saved in
 *     the project, as on the FM-1), PROJECT > SAVE keeps nothing outside the flash, the host's transport never
 *     drives the song (fm1_host_tempo.suit 0).
 * The splash and sys_message are main.c's (OPLBend Tracker, after Felucca's main.c, Copyright (C) 2026 Leo
 * Kuroshita, Hügelton Instruments; GPL-3.0-only), copied here because main.c itself is not built with FM1_HOST. */
#include "coro.h"                         /* (core-glue/common) the tracker's coroutine */

#define OBT_SPINS 256u                    /* the same time read this often: the tracker waits (the plugin's HOST_SPINS) */

/* the glue (core_oplbendtracker.c) */
void fm1core_obt_halt(int code, const char *why);
_Bool md_replayer_host_joue_song(void);   /* (amber/moteur/CustomReplayer/md_replayer.c) */

static uint64_t host_frames;              /* guest time: the frames rendered */
static uint64_t host_seen_frames;
static uint32_t host_creep, host_spins;
static uint32_t obt_lcd_frames;           /* swiWaitForVBlank's frames (fm1_entretien) */

static void host_poll(void)
{
    if (!fm1coro_inside() || fm1_crit_prof)
        return;
    if (host_frames != host_seen_frames) {
        host_seen_frames = host_frames;
        host_spins = 0;
    } else if (++host_spins >= OBT_SPINS) {
        host_spins = 0;
        fm1coro_yield();                  /* (back when the glue resumes it: a device ms later) */
    }
}
static uint32_t fm1_host_ticks(void)
{
    if (fm1coro_inside() && fm1_crit_prof)
        host_creep += FM1_TICKS_PER_US;   /* (a wait with the IRQs off ends: TIMER4 runs on the chip) */
    host_poll();
    return (uint32_t)(host_frames * 24000000u / FS) + host_creep;
}
static uint32_t fm1_host_ms(void)
{
    host_poll();
    return (uint32_t)(host_frames * 1000u / FS);
}
static void fm1_host_wait_ticks(uint32_t span)
{
    const uint32_t t0 = fm1_host_ticks();
    while ((uint32_t)(fm1_host_ticks() - t0) < span)
        ;
}
static void fm1_host_stop(const char *why)
{
    fm1core_obt_halt(!strcmp(why, "UBOOT") ? 3 : 1, why);
}
static void fm1_fatal(const char *quoi) { fm1_host_stop(quoi); }

/* ---------------------------------------------------- main.c's screens --- */
static void sys_texte(uint32_t x, uint32_t y, const char *s, u16 c)
{
    for (; *s; s++, x += 6u) {
        uint32_t ch = (uint8_t)*s, gy, gx;
        if (ch >= 'a' && ch <= 'z')
            ch -= 32u;
        if (ch < 0x20u || ch >= 0x60u)
            ch = '?';
        for (gy = 0; gy < MD_FONT_HT; gy++)
            for (gx = 0; gx < MD_FONT_W; gx++)
                if ((md_font[ch - 0x20u][gy] & (0x10u >> gx)) && x + gx < FM1_VUE_L_COMPACTE && y + gy < RG_ECRAN_H)
                    fm1_px((int)((y + gy) * RG_ECRAN_L + x + gx), c);
    }
}
static void sys_message(const char *l1, const char *l2, u16 fond)
{
    uint32_t i;
    for (i = 0; i < RG_ECRAN_L * RG_ECRAN_H; i++)
        fm1_px((int)i, fond);
    fm1_zoom(0);
    fm1_traits(0, 0, 0, 0, 0, 0);
    fm1_vu_page();
    fm1_nom_page("");
    for (i = 1; i < 9u; i++)
        if (i != 7u)
            fm1_rangee_vide((int)i);
    sys_texte((FM1_VUE_L_COMPACTE - 6u * (uint32_t)strlen(l1)) / 2u, 7u * FM1_CELL_H, l1, RGB15(31, 31, 31));
    if (l2)
        sys_texte((FM1_VUE_L_COMPACTE - 6u * (uint32_t)strlen(l2)) / 2u, 9u * FM1_CELL_H, l2, RGB15(28, 24, 31));
    s_page_perdue = 1;
    s_ecran_neuf = 1;
    montre();
    lcd_sync();
}

#include "fm1_splash.h"                   /* generated (tools/splash.py: the release's version in the picture) */
static void splash(void)
{
    static uint16_t ligne[2][240];
    uint32_t y, x, k = 0;
    for (y = 0; y < 240u; y++) {
        uint16_t *l = ligne[k];
        k ^= 1u;
        for (x = 0; x < 240u; x++) {
            const uint32_t c = SPLASH_PAL[SPLASH_IDX[y * 240u + x]];
            l[x] = (uint16_t)((c >> 8) | (c << 8));
        }
        lcd_blit(0, y, 240, 1, l);
    }
    lcd_sync();
    s_page_perdue = 1;
    s_ecran_neuf = 1;
}

static void master_poll(void)
{
    static int32_t knob = -1;
    const int32_t a = fm1_adc_read(FM1_ADC_MASTER);
    if (a < 0)
        return;
    knob = knob < 0 ? a * 16 : knob + (a * 16 - knob) / 8;
    {
        const uint32_t k = (uint32_t)knob / 16u;
        master_vol = (uint8_t)((k * k) >> 12 > 255u ? 255u : (k * k) >> 12);
    }
}

/* once a frame (swiWaitForVBlank): main.c's duties without USB */
static void fm1_entretien(void)
{
    obt_lcd_frames++;
    master_poll();
    {   /* OCT- + OCT+ held 5 s: UBOOT; from 2 s a countdown over the whole screen */
        static uint32_t t0, shown;
        const uint32_t both = (1u << FM1_B_OCTDN) | (1u << FM1_B_OCTUP);
        while ((fm1_in.buttons & both) == both) {
            const uint32_t held = fm1_ms - t0;
            fm1_wdt_feed();
            if (held > 5000u) {
                sys_message("UBOOT", 0, RGB15(0, 0, 0));
                fm1_enter_uboot();
            }
            if (held <= 2000u)
                break;
            {
                static char b[] = "UBOOT IN 5";
                b[9] = (char)('0' + (5000u - held + 999u) / 1000u);
                sys_message(b, "LET GO TO CANCEL", RGB15(0, 0, 0));
                shown = 1;
            }
            fm1_delay_ms(20);
        }
        if ((fm1_in.buttons & both) != both) {
            t0 = fm1_ms;
            if (shown) {
                shown = 0;
                s_ecran_neuf = 1;
            }
        }
    }
}

/* the plugin's Mac hooks: no Mac here */
static int obt_mac_wanted;
void fm1_host_mac_demande(void) { obt_mac_wanted = 1; }
int fm1_host_mac_arrive(char *nom, int max)
{
    (void)nom;
    (void)max;
    if (!obt_mac_wanted)
        return 0;
    obt_mac_wanted = 0;
    return 2;                             /* none chosen: the songs saved in the project */
}
void fm1_host_mac_sauve(const char *nom, const uint8_t *data, uint32_t n) { (void)nom; (void)data; (void)n; }
int fm1_host_lecture(void) { return 0; }
void fm1_host_start(int joue) { (void)joue; }

/* ------------------------------------------------- for the glue (the ABI) --- */
void fm1core_obt_fw_main(void *arg)       /* the coroutine: main.c fm1_main's boot, then the tracker */
{
    (void)arg;
    {
        const uint32_t f = irq_save();
        const uint32_t id = FL_FAR(fl_jedec_ram)();
        flash_ok = id == 0x856014u || id == 0xB36014u;
        irq_restore(f);
    }
    lcd_init();
    splash();
    master_poll();
    opl3_reset();
    audio_init();
    fm1_delay_ms(2500);                   /* (le temps de voir l'ecran d'accueil) */
    s_ecran_neuf = 1;
    main();
    fm1_fatal("MAIN RETURNED");
}
void fm1core_obt_fw_half(int16_t *out)    /* one audio half (HALF_FRAMES stereo frames), the IRQ's: 24-bit >> 8 */
{
    uint32_t i;
    fm1_crit_irq = 1;
    fm1_alnk0_irq();
    fm1_crit_irq = 0;
    for (i = 0; i < 2u * HALF_FRAMES; i++) {
        const int32_t v = abuf[i] >> 8;
        out[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
    host_frames += HALF_FRAMES;
}
uint32_t fm1core_obt_fw_half_frames(void) { return HALF_FRAMES; }
void fm1core_obt_fw_input(uint32_t buttons, uint32_t notes, const int32_t *enc, int32_t master)
{
    uint32_t n;
    fm1_in.pressed |= buttons & ~fm1_in.buttons;
    fm1_in.released |= fm1_in.buttons & ~buttons;
    fm1_in.buttons = buttons;
    fm1_in.notes_pressed |= notes & ~fm1_in.notes;
    fm1_in.notes = notes;
    for (n = 0; n < FM1_NENC; n++) {
        const int32_t s = fm1_in.enc_steps[n] + enc[n];
        fm1_in.enc_steps[n] = (int16_t)(s > 32 ? 32 : s < -32 ? -32 : s);
    }
    if (master >= 0)
        fm1_host_master = master > 1023 ? 1023 : master;
}
const uint16_t *fm1core_obt_fw_lcd(void) { return fm1_host_lcd; }
uint8_t *fm1core_obt_fw_flash(void) { return fm1_host_flash; }
uint32_t fm1core_obt_fw_flash_size(void) { return FM1_HOST_FLASH; }
uint32_t fm1core_obt_fw_ms(void) { return (uint32_t)(host_frames * 1000u / FS); }
uint32_t fm1core_obt_fw_frames(void) { return obt_lcd_frames; }
int fm1core_obt_fw_playing(void) { return md_replayer_host_joue_song() ? 1 : 0; }
/* an LED's level (column c, row bit r): 2 lit, 1 faint (mid, dim or breathing), 0 dark (the plugin's fm1n_leds) */
uint32_t fm1core_obt_fw_led(uint32_t c, uint32_t r)
{
    const uint8_t m = (uint8_t)(1u << r);
    if (c >= FM1_NCOL)
        return 0;
    return (fm1_led[c] & m) ? 2u : ((fm1_led_mid[c] | fm1_led_dim[c] | fm1_led_breath[c]) & m) ? 1u : 0u;
}
const int8_t *fm1core_obt_fw_keymap(void) { return &FM1_KEYMAP[0][0]; }
