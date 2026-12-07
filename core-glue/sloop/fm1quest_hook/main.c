/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1 Quest's main.c (the firmware's own, next on the path: -iquote, core_fm1quest.cmake), then its power-on lights
 * and sound on the glue's clock. fm1_main runs boot_keys() after the splash (in place of SLOOP's 900 ms wait): 3.3 s
 * of key lights (a wave up the keyboard, then every key blinks once) while FLUTE DUST (GRAIN) plays a phrase on track
 * 1, then the track and the global settings as they were. boot_keys is a busy loop (fm1_delay_ms(10) a step); the
 * glue's main loop (sloop_fw.c) calls fm1_wdt_feed() first in every frame after the splash: here that call runs
 * the same steps on the 10 ms grid boot_keys walks, by the simulated clock, and leaves the frame (no UI yet, as on
 * the unit) until the 3.3 s are over. The notes fire where boot_keys' T == on / off on that grid (2578, 2625 and
 * 2953 are never met there: on the unit too, the fourth note holds to the end and the fifth never sounds).
 * The splash stays drawn meanwhile (sloop_fw.c clears it after main.c's 930 ms: the logo is drawn again). */
#include_next "main.c"

static uint8_t fm1core_fq_boot;            /* 0 not started, 1 the lights and the phrase, 2 over */
static uint32_t fm1core_fq_t0;
static int32_t fm1core_fq_t;               /* the last 10 ms step done */
static int16_t fm1core_fq_gs[G_COUNT];

static void fm1core_fq_boot_begin(void)    /* boot_keys' set-up, verbatim */
{
    int32_t i;
    boot_trk = trk[0];
    for (i = 0; i < (int32_t)G_COUNT; i++) {
        fm1core_fq_gs[i] = song.g[i];
        if (i != G_SLOT && i != G_DRCH && i != G_SYNC) song.g[i] = GP[i].def;
    }
    song.g[G_BPM] = 80;
    fm1_irq_off();
    set_engine_of(&trk[0], 8u);                         /* GRAIN */
    apply_preset_to(&trk[0], 2u);                       /* FLUTE DUST */
    trk[0].engine = trk[0].eng_req;
    fm1_irq_on();
    song.master_q12 = 410;
    trk[0].p[P_LEVEL] = TP[P_LEVEL].def, trk[0].p[P_PAN] = 0, trk[0].p[P_MUTE] = 0;
}

static void fm1core_fq_boot_end(void)      /* boot_keys' end, verbatim, and fm1_main's lcd_fill */
{
    int32_t i;
    for (i = 0; i < (int32_t)FM1_NKEY; i++)
        fm1_led_lv[i] = 0;
    fm1_irq_off();
    trk[0] = boot_trk;
    for (i = 0; i < (int32_t)G_COUNT; i++) song.g[i] = fm1core_fq_gs[i];
    fm1_irq_on();
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

static int fm1core_fq_boot_step(void)      /* 1: still booting (the frame ends here) */
{
    int32_t T, now, i;
    if (fm1core_fq_boot == 2u)
        return 0;
    if (fm1core_fq_boot == 0u) {
        sloop_splash();                                 /* (the logo stays while the keys play) */
        fm1core_fq_boot_begin();
        fm1core_fq_t0 = fm1_ms;
        fm1core_fq_t = -10;
        fm1core_fq_boot = 1u;
    }
    now = (int32_t)(fm1_ms - fm1core_fq_t0);
    for (T = fm1core_fq_t + 10; T <= now && T < 3300; T += 10) {
        for (i = 0; i < 5; i++) {
            if (boot_mute) break;
            if (T == (int32_t)BOOT_MEL[i].on) trk_note_on(&trk[0], BOOT_MEL[i].note, 100);
            if (T == (int32_t)BOOT_MEL[i].off) trk_note_off(&trk[0], BOOT_MEL[i].note);
        }
        for (i = 0; i + 14 < (int32_t)FM1_NKEY; i++)
            fm1_led_lv[14 + i] = (uint8_t)(T < 2430 ? boot_lv(T - (i / 3) * 270, 90, 0, 420) : boot_lv(T - 2430, 160, 120, 600));
        for (i = 0; i < 14; i++)
            fm1_led_lv[i] = (uint8_t)(T < 2430 ? 0u : boot_lv(T - 2430, 160, 120, 600));
        fm1core_fq_t = T;
    }
    if (now < 3300)
        return 1;
    fm1core_fq_boot_end();
    fm1core_fq_boot = 2u;
    return 0;
}
/* sloop_fw.c's frame: `fm1_wdt_feed();` first after the splash (a no-op otherwise, sloop_hal.h) */
#define fm1_wdt_feed() if (fm1core_fq_boot_step()) return; else (void)0
