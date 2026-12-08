/* SPDX-License-Identifier: GPL-3.0-only */
/* winampFM's main.c (the firmware's own, next on the path: -iquote, core_winampfm.cmake), then its power-on lights
 * and jingle on the glue's clock (after fm1quest_hook/main.c: the same author's boot_keys). fm1_main runs boot_keys()
 * after the splash: 3.3 s of key lights (a wave up the keyboard, then every key blinks once) while track 1 plays
 * WFM_JINGLE on its FM bell (ui_winamp.c wfm_jingle_voice), then the track and the global settings as they were.
 * boot_keys is a busy loop (fm1_delay_ms(10) a step); the glue's main loop (sloop_fw.c) calls fm1_wdt_feed() first in
 * every frame after the splash: here that call runs the same steps on the 10 ms grid boot_keys walks, by the simulated
 * clock, and leaves the frame (no UI yet, as on the unit) until the 3.3 s are over. Every WFM_JINGLE time is a
 * multiple of 10 ms, so each note starts and ends where it does on the unit. The splash stays drawn meanwhile
 * (sloop_fw.c clears it after main.c's 930 ms: the logo is drawn again). */
#include_next "main.c"

static uint8_t fm1core_wfm_boot;           /* 0 not started, 1 the lights and the jingle, 2 over */
static uint32_t fm1core_wfm_t0;
static int32_t fm1core_wfm_t;              /* the last 10 ms step done */
static int16_t fm1core_wfm_gs[G_COUNT];

static void fm1core_wfm_boot_begin(void)   /* boot_keys' set-up, verbatim */
{
    int32_t i;
    boot_trk = trk[0];
    for (i = 0; i < (int32_t)G_COUNT; i++)
        fm1core_wfm_gs[i] = song.g[i];
    fm1_irq_off();
    wfm_jingle_voice();
    fm1_irq_on();
    song.master_q12 = 410;
}

static void fm1core_wfm_boot_end(void)     /* boot_keys' end, verbatim, and fm1_main's lcd_fill */
{
    int32_t i;
    for (i = 0; i < (int32_t)FM1_NKEY; i++)
        fm1_led_lv[i] = 0;
    fm1_irq_off();
    trk[0] = boot_trk;
    for (i = 0; i < (int32_t)G_COUNT; i++) song.g[i] = fm1core_wfm_gs[i];
    fm1_irq_on();
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

static int fm1core_wfm_boot_step(void)     /* 1: still booting (the frame ends here) */
{
    int32_t T, now, i;
    if (fm1core_wfm_boot == 2u)
        return 0;
    if (fm1core_wfm_boot == 0u) {
        sloop_splash();                                 /* (the logo stays while the keys play) */
        fm1core_wfm_boot_begin();
        fm1core_wfm_t0 = fm1_ms;
        fm1core_wfm_t = -10;
        fm1core_wfm_boot = 1u;
    }
    now = (int32_t)(fm1_ms - fm1core_wfm_t0);
    for (T = fm1core_wfm_t + 10; T <= now && T < (int32_t)WFM_JINGLE_MS; T += 10) {
        for (i = 0; i < (int32_t)WFM_JINGLE_N; i++) {
            if (boot_mute) break;
            if (T == (int32_t)WFM_JINGLE[i].on) trk_note_on(&trk[0], WFM_JINGLE[i].note, 100);
            if (T == (int32_t)WFM_JINGLE[i].off) trk_note_off(&trk[0], WFM_JINGLE[i].note);
        }
        for (i = 0; i + 14 < (int32_t)FM1_NKEY; i++)
            fm1_led_lv[14 + i] = (uint8_t)(T < 2430 ? boot_lv(T - (i / 3) * 270, 90, 0, 420) : boot_lv(T - 2430, 160, 120, 600));
        for (i = 0; i < 14; i++)
            fm1_led_lv[i] = (uint8_t)(T < 2430 ? 0u : boot_lv(T - 2430, 160, 120, 600));
        fm1core_wfm_t = T;
    }
    if (now < (int32_t)WFM_JINGLE_MS)
        return 1;
    fm1core_wfm_boot_end();
    fm1core_wfm_boot = 2u;
    return 0;
}
/* sloop_fw.c's frame: `fm1_wdt_feed();` first after the splash (a no-op otherwise, sloop_hal.h) */
#define fm1_wdt_feed() if (fm1core_wfm_boot_step()) return; else (void)0
