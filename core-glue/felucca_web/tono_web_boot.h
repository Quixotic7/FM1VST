/* SPDX-License-Identifier: GPL-3.0-only */
/* Tono (core_tono.c): main.c fm1_main's AMBPLUS boot, which JIANT's web unit (web_power_on, web_ms) does not replay.
 * Included by the build-tree copy of web/emu/felucca_web.c right after main.c (acid_bloom_* are main.c's).
 *   web_power_on   no autosave_boot; on a clean boot Acid Bloom starts under the splash (acid_bloom_start, CUE_PLAYING)
 *   the splash     its score from 48 ms on (acid_bloom_tick, main.c's splash loop: every 4 ms there, every ms here)
 *   its end        layers 1..3 back to the factory piece (amb_reset_piece), CUE_TAIL: the tail rings into HOME
 *   the loop       no autosave_poll / mutate_poll (Tono writes only on SAVE / REC: the copy drops the call) */
static unsigned tono_web_bloom_next;

static void tono_web_boot_music(void)
{
    if (boot_clean) {
        acid_bloom_start();
        acid_bloom_state = CUE_PLAYING;
    }
    tono_web_bloom_next = 0;
}

/* each device ms of the splash; left = ms until the UI's first frame (web_boot_ms - fm1_ms) */
static void tono_web_splash_ms(uint32_t left)
{
    uint32_t ms;
    if (!boot_clean || left > SPL_WRITE + SPL_HOLD)
        return;                           /* (main.c's 30 ms before the splash loop) */
    ms = SPL_WRITE + SPL_HOLD - left;
    if (ms >= 48u)
        acid_bloom_tick(ms - 48u, &tono_web_bloom_next);
}

static void tono_web_splash_end(void)
{
    unsigned k;
    if (!boot_clean)
        return;
    for (k = 0; k < 3u; k++) {
        amb.layer[k] = amb_reset_piece.layer[k];
        amb_apply_patch(k);
    }
    acid_bloom_state = CUE_TAIL;
}
