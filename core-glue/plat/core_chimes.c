/* SPDX-License-Identifier: GPL-3.0-only */
/* The Chimes core: Chimes by Trust This Mechanism (https://github.com/adamcharleswilsonmusic-code/chimes, the pinned,
 * unmodified submodule cores/chimes, 0477e80 = tag v1.4.12-rc.1, the Firmware Hub's release "Chimes 1.4.12"), six
 * tuned wind chimes on the plat layout (FoMni / X0X's plat.h over Felucca's HAL), built as one unit with the plat glue
 * (core-glue/plat/README.md), as core_fartmachine.c (the same author's FoMni fork). The include list follows the
 * device's unity build (firmware/src/main.c) with the hardware left out: gfx.c, plat.h, Felucca's storage.c (on the
 * NOR image: the panel calibration and the saved chimes, OBJ_CHERRY at 0xDE000), the panel calibration (panel.c),
 * the device's plat.h implementation (plat_fm1.c) and the app (cherry_app.c). The instrument (dsp/cherry_audio.c,
 * dsp/cherry_fx.c, app/cherry_scene.c) is three units of its own at -O2 (chimes_audio.c, chimes_fx.c,
 * chimes_scene.c), the sample bank (pearled_bank.S's .incbin) a C array (chimes_bank.c).
 *
 *   the loop      main_fm1.c fm1_main: MASTER through its IIR (master_q12 = k10^2 >> 8), the OCT- + OCT+ hold, the
 *                 SysEx service, ui_input_only each pass and ui_frame every 34 ms (FM1CORE_PL_FRAME_MS)
 *   the boot      cherry_app_init(fm1_ticks()) (the wind's seed: the device's TIMER4 count, here simulated time, so
 *                 every power-on blows the same way); the "CHIMES" splash and the crash notice are left out
 *   SysEx         ota.c's ota_service (the M-UPGRADE identity FM-1_8810412: tools/build.py PRODUCT for 1.4.12), with
 *                 its four read-only test replies (0x75 audio timing, 0x76 levels, 0x77 tuning, 0x78 preset:
 *                 main_fm1.c's, redone below on this core's state; the timing's counts are this core's blocks)
 *   the audio     cherry_audio_render(lr, 256, master_q12), Q23 stereo; its USB audio tap (FELUCCA_UAC) is not here
 * Not here: USB audio, the TRS MIDI in, SAFE MODE, the panel setup (OCT- + OCT+ at power-on), the update itself. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>                       /* before exit.h: its prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "nor.h"
#include "fifo.h"
#include "ticks.h"
#include "panel.h"
#include "exit.h"
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

#define OM_HOST 1                         /* the device's .pool section off (plat.h OM_POOL) */
#define OM_VERSION FM1CORE_VERSION
#define FELUCCA_ID "FM-1_8810412"         /* the package identity (tools/build.py PRODUCT, Chimes 1.4.12) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- Chimes' HAL additions --- */
/* Its hal/fm1_input.h has two things the plat HAL half lacks, which its plat_fm1.c uses:
 *   fm1_input_note_edges   the note keys' press edges since the last call (plat_key_presses): here from the
 *                          debounced state plat_glue.h delivers (a press shows at once and is held 9 ms or more, and
 *                          ui_input_only reads it every pass, so no tap is missed)
 *   the LED PWM            32 phase masks per column, published as a set (plat_led_levels: each key's brightness
 *                          0..32 as the share of phases it is lit, the buttons' glow on one phase in four). The
 *                          panel has three levels besides off: a position lit on 24+ phases shows lit, on 12..23
 *                          the mid level (FM1CORE_PL_MID_PLANE), on 1..11 dim (the glow's 8 among them). The legacy
 *                          path (plat_leds: fm1_led / fm1_led_dim and the glow's divider) is the HAL half's own */
static uint32_t fm1core_chimes_keys_seen;
static uint32_t fm1_input_note_edges(void)
{
    const uint32_t k = fm1_in.notes, e = k & ~fm1core_chimes_keys_seen;
    fm1core_chimes_keys_seen = k;
    return e;
}
#define FM1_LED_PWM_PHASES 32u
#define FM1_LED_PWM_BUFFERS 3u
#define FM1_LED_PWM_LEGACY FM1_LED_PWM_BUFFERS
static uint8_t fm1_led_pwm[FM1_LED_PWM_BUFFERS][FM1_LED_PWM_PHASES][FM1P_NCOL];
static uint8_t fm1core_chimes_mid[FM1P_NCOL];
static uint8_t fm1_led_pwm_begin(void) { return 0; }   /* (one writer, one reader, between passes: one slot) */
static void fm1_led_pwm_publish(uint8_t slot)
{
    uint32_t c, r, ph, n;
    memset(fm1core_chimes_mid, 0, sizeof fm1core_chimes_mid);
    if (slot >= FM1_LED_PWM_BUFFERS)
        return;                           /* (the legacy planes: plat_leds set them) */
    for (c = 0; c < FM1P_NCOL; c++) {
        uint8_t lit = 0, mid = 0, dim = 0;
        for (r = 0; r < 8u; r++) {
            for (ph = n = 0; ph < FM1_LED_PWM_PHASES; ph++)
                n += fm1_led_pwm[slot][ph][c] >> r & 1u;
            if (n >= 24u)
                lit |= (uint8_t)(1u << r);
            else if (n >= 12u)
                mid |= (uint8_t)(1u << r);
            else if (n)
                dim |= (uint8_t)(1u << r);
        }
        fm1_led[c] = lit;
        fm1core_chimes_mid[c] = mid;
        fm1_led_dim[c] = dim;
    }
    fm1_led_dim_div = 4u;                 /* (the dim plane shows) */
}
#define FM1CORE_PL_MID_PLANE fm1core_chimes_mid

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the plat family's host builds) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
#include "storage.c"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/cherry_app.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main.c's ota.c with LOOM_AUDIO_TIMING: the M-UPGRADE handshake and the four test replies (declared before it, as
 * main.c does, and defined after it: they use its ota_send_msg / ota_wr32). The update key F0 22 24 35 7F F7 and
 * UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): nothing is written, the core runs on. */
#define LOOM_AUDIO_TIMING 1
static void loom_reply_audio_timing(void);
static void chime_reply_levels(void);
static void chime_reply_tuning(void);
static void chime_reply_preset(void);
#define FM1SX_OTA_C "../../cores/chimes/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static uint32_t fm1core_chimes_blocks, fm1core_chimes_frames;   /* (main_fm1.c om_dbg.halves / ui_frames) */
static int32_t fm1core_chimes_last[512];  /* the last block rendered (main_fm1.c reads the DMA buffer's half) */
static void loom_reply_audio_timing(void)  /* main_fm1.c: halves, max us, late, UI frames, ms */
{
    uint8_t reply[20];
    ota_wr32(reply, fm1core_chimes_blocks);
    ota_wr32(reply + 4, 0);               /* (no wall clock: the render takes no time here) */
    ota_wr32(reply + 8, 0);
    ota_wr32(reply + 12, fm1core_chimes_frames);
    ota_wr32(reply + 16, fm1_ms);
    ota_send_msg(0x75, reply, sizeof reply);
}
static void chime_reply_levels(void)      /* main_fm1.c, unchanged but for the buffer it scans */
{
    CherrySnapshot s;
    uint8_t reply[32];
    uint32_t peaks[2] = {0, 0}, age = 0xffffffffu;
    unsigned ch, i;
    cherry_audio_snapshot(&s);
    for (ch = 0; ch < CHIME_COUNT; ++ch) {
        uint32_t elapsed = s.now_ms - s.hit_ms[ch];
        if (s.hit_strength[ch] && elapsed < age) age = elapsed;
    }
    for (i = 0; i < 512u; ++i) {
        int32_t v = fm1core_chimes_last[i] >> 8;
        unsigned magnitude = (unsigned)(v < 0 ? -v : v);
        if (magnitude > peaks[i & 1u]) peaks[i & 1u] = magnitude;
    }
    ota_wr32(reply, master_q12);
    ota_wr32(reply + 4, (uint32_t)(int32_t)s.pre_master_sample[0]);
    ota_wr32(reply + 8, (uint32_t)(int32_t)s.pre_master_sample[1]);
    ota_wr32(reply + 12, peaks[0]);
    ota_wr32(reply + 16, peaks[1]);
    ota_wr32(reply + 20, age);
    ota_wr32(reply + 24, 0);              /* (no USB audio: uac.pkts, uac.go) */
    ota_wr32(reply + 28, 0);
    ota_send_msg(0x76, reply, sizeof reply);
}
static void chime_reply_tuning(void)      /* main_fm1.c, unchanged */
{
    CherrySnapshot current;
    cherry_audio_snapshot(&current);
    ota_send_msg(0x77, current.chime_notes, CHIME_COUNT);
}
static void chime_reply_preset(void)      /* main_fm1.c, unchanged */
{
    CherryPatch stored = {0};
    int bytes = plat_store_load(OBJ_CHERRY, &stored, sizeof stored);
    uint8_t reply[19] = {0};
    unsigned i;
    if (bytes >= CHERRY_PATCH_V1_BYTES && stored.magic == CHERRY_PATCH_MAGIC) {
        reply[0] = stored.version;
        reply[1] = stored.params.scale;
        reply[2] = stored.params.key;
        reply[3] = stored.chord_root;
        if (bytes >= CHERRY_PATCH_V11_V12_BYTES)
            for (i = 0; i < CHIME_COUNT; ++i) reply[4 + i] = stored.degrees[i];
    }
    reply[10] = cherry_params.scale;
    reply[11] = cherry_params.key;
    reply[12] = chord_root;
    for (i = 0; i < CHIME_COUNT; ++i) reply[13 + i] = cherry_branch_pitch(i);
    ota_send_msg(0x78, reply, sizeof reply);
}
static int fm1core_chimes_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n);
}
static void fm1core_chimes_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    ota_service();
}
#define FM1CORE_PL_SX_ACCEPT fm1core_chimes_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_chimes_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "Chimes"
#define FM1CORE_PL_FRAME_MS 34u           /* main_fm1.c: ui_frame when 34 ms have passed */
#define FM1CORE_PL_UI_FRAME() (fm1core_chimes_frames++, ui_frame())
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main */
{
    cherry_app_init(fm1_ticks());
}
static void fm1core_pl_ui_start(void)
{
    ui_discard_input();
    ui_say("Chimes", "Pearled Aluminum");
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block */
{
    cherry_audio_render(lr, n, master_q12);
    fm1core_chimes_blocks++;
    if (n * 2u <= 512u)
        memcpy(fm1core_chimes_last, lr, n * 2u * sizeof *lr);
}
static void fm1core_pl_master(int32_t knob)
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = (k10 * k10) >> 8;
}
static void fm1core_pl_loop(void) {}
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        ui_say("UPDATE MODE IN", d);
    } else {
        ui_say("UPDATE MODE", "CANCELLED");
    }
}
static int fm1core_pl_sync(void) { return 1; }   /* (SAVE writes at once: nothing deferred) */
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u, wind %s, scale %u key %u", (unsigned)cherry_page,
             cherry_params.running ? "playing" : "paused", (unsigned)cherry_params.scale, (unsigned)cherry_params.key);
}

#include "plat_glue.h"
#include "exit_end.h"
