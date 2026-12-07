/* SPDX-License-Identifier: GPL-3.0-only */
/* The Bark EP core: Bark EP (https://github.com/areichow/bark-ep, the pinned, unmodified submodule cores/bark-ep), a
 * fork of Frodhes, on its web route, web/web_hal.c (DINGHY_HOST + DINGHY_WEB: the shim its browser emulator uses,
 * built as web/build.sh builds it: FR_C1=1 FR_C1_LAT=1, the FM-1 package's two-core sound, core 1's job run in turn
 * by c1_host.h), natively with a stub <emscripten.h> (barkep_inc/: the exports plain functions, emscripten_sleep the
 * coroutine's yield). The family glue (dinghy_pre.h, dinghy_glue.h) runs the main loop as a coroutine; web_hal.c's
 * own main() and web_audio() are not used. Modelled on core_frodhes.c (Frodhes 0.9.4).
 *
 *   the audio  the two-core build's 128-frame interrupts (FR_C1_LAT: HALF_FRAMES 128), two per 256-frame block of
 *              the family's fifo, then MASTER and the clip as web_audio / platform.c's USB tap do
 *   MIDI out   web_hal.c drops it; the app has it (the keys' notes, the arpeggiator, the sequencer): its no-op is
 *              renamed below and barkep_hook/rhodes_tables.h gives the name back to the glue's midi_send
 *   the flash  web_hal.c keeps the record (the 256-byte settings + the 16 user presets, ST_TAIL_N) in web_store_buf and
 *              the rest of the flash in host_mem. Here host_mem is the NOR image at power-on (so the migration from the
 *              places before 0.9.6 reads what a unit has there), the record is read from and written to the device's
 *              own place and format (set_store.c: sectors A 0xFC000 / B 0xFD000, [STORE_MAGIC][n][crc32][data]
 *              [seq][~seq], the newer valid seq wins, a save goes to the other sector), and the pattern's sector (seq.c,
 *              0xFE000, written into host_mem in the device's format) is copied into the image when it changes. A
 *              unit's dump boots here and a save here boots on a unit */
#define DINGHY_HOST 1
#define DINGHY_WEB 1
#define FR_C1 1                                   /* (web/build.sh: the FM-1's sound, 14 voices, as the package) */
#define FR_C1_LAT 1
#include "dinghy_pre.h"

#define main fm1core_bk_web_main                  /* (web_hal.c's main: unused) */
#define midi_send fm1core_bk_web_midi_send        /* (web_hal.c's no-op: barkep_hook/rhodes_tables.h undoes it) */
#include "bark-ep.c"
#undef main
#undef midi_send
#include "exit_end.h"

static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }

/* ---- the record in the device's format (set_store.c) */
#define FM1CORE_BK_N (256u + ST_TAIL_N)
static uint32_t fm1core_bk_at = SETTINGS_B, fm1core_bk_seq;   /* the newest valid record's sector and seq (none: A next) */
static int fm1core_bk_rec_valid(uint32_t at, uint32_t *seq)
{
    uint32_t h[3], s[2];
    if (fm1nor_read(at, h, sizeof h) || h[0] != STORE_MAGIC || h[1] != FM1CORE_BK_N ||
        fm1core_dg_crc32(fm1nor_image + at + 12u, FM1CORE_BK_N) != h[2])
        return 0;
    *seq = !fm1nor_read(at + 12u + FM1CORE_BK_N, s, sizeof s) && s[0] == ~s[1] ? s[0] : 0u;
    return 1;
}
static void fm1core_bk_rec_save(void)
{
    static uint8_t rec[12u + FM1CORE_BK_N + 8u];
    const uint32_t at = fm1core_bk_at == SETTINGS_AT ? SETTINGS_B : SETTINGS_AT, seq = fm1core_bk_seq + 1u;
    uint32_t h[3] = {STORE_MAGIC, FM1CORE_BK_N, 0}, t[2] = {seq, ~seq};
    memcpy(rec + 12u, web_store_buf + 4u, FM1CORE_BK_N);
    h[2] = fm1core_dg_crc32(rec + 12u, FM1CORE_BK_N);
    memcpy(rec + 12u + FM1CORE_BK_N, t, sizeof t);
    if (fm1nor_erase(at) || fm1nor_prog_span(at + 12u, rec + 12u, FM1CORE_BK_N + 8u) ||
        fm1nor_prog_span(at, h, sizeof h))   /* (the header last, as set_store.c) */
        return;
    fm1core_bk_at = at;
    fm1core_bk_seq = seq;
}

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    host_edges |= down;
    host_released |= up;
    for (i = 0; i < FM1P_NENC; i++)
        host_enc[i] += enc[i];
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    return host_led[id] ? FM1P_LED_LIT : host_glow[id] ? FM1P_LED_DIM : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)   /* web_hal.c web_midi (the clock's arrival stamp) */
{
    if (mq_w - mq_r >= 64u)
        return 0;
    web_midi(st, d1, d2);
    return 1;
}
static void fm1core_dg_stores_load(void)
{
    uint32_t sa = 0, sb = 0, at;
    const int va = fm1core_bk_rec_valid(SETTINGS_AT, &sa), vb = fm1core_bk_rec_valid(SETTINGS_B, &sb);
    memcpy(host_mem, fm1nor_image, sizeof host_mem);   /* (the flash as the unit has it: the pattern, the old places) */
    memset(web_store_buf, 0, sizeof web_store_buf);
    if (va || vb) {
        at = va && vb ? ((int32_t)(sb - sa) > 0 ? SETTINGS_B : SETTINGS_AT) : va ? SETTINGS_AT : SETTINGS_B;
        fm1core_bk_at = at;
        fm1core_bk_seq = at == SETTINGS_B ? sb : sa;
        web_store_buf[0] = 1;                       /* (web_hal.c settings_load: [0] 1 saved, [1] 2 the 0.9.6 record) */
        web_store_buf[1] = 2;
        memcpy(web_store_buf + 4u, fm1nor_image + at + 12u, FM1CORE_BK_N);
    }
    web_store_dirty = 0;
}
static void fm1core_dg_stores_poll(void)
{
    if (web_store_dirty) {
        web_store_dirty = 0;
        fm1core_bk_rec_save();
    }
    fm1core_dg_raw_sync(SQ_A, host_mem + SQ_A);
}
static int fm1core_dg_sync(void)
{
    /* the main loop's deferred saves, now: the settings' record (2 s after a change, when quiet: bark-ep.c
     * settings_poll), the recorded pattern (1.5 s after an edit, stopped and quiet) */
    settings_t r;
    settings_record(&r);
    if (memcmp(&r, &set_saved, sizeof r)) {
        set_saved = r;
        set_pend = r;
        set_pend_new = 0;
        settings_save(&set_saved, sizeof set_saved);
    }
    if (sq_dirty && !seq_play) {
        sq_change_t = fm1_ms - 1501u;
        seq_save_poll();                            /* (still waits for the voices and effects to fall quiet) */
    }
    return !sq_dirty;
}
static void fm1core_dg_info(char *buf, uint32_t n) { snprintf(buf, n, "page %s", web_page()); }

/* the audio: two 128-frame interrupts per 256-frame block (web_audio's loop), then MASTER and the clip */
static void fm1core_bk_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t h, i;
    for (h = 0; h + HALF_FRAMES <= frames; h += HALF_FRAMES) {
        memset(o + 2u * h, 0, 2u * HALF_FRAMES * sizeof *o);
        app_audio(o + 2u * h, HALF_FRAMES);
    }
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_bk_render((o), (frames), (q12))

/* the installer's M-UPGRADE identity: the device's platform_poll runs ota_service every pass (dinghy_glue.h) */
/* (FELUCCA_ID "FM-1_1968": core_barkep.cmake's DEFINES, tools/build.py PRODUCT, every Bark EP version) */
static uint32_t fr_ota_area = FR_OTA_V16;  /* (platform.c's, device part: ota.c's staging place, never reached here) */
#define FM1CORE_DG_OTA_C "../../cores/bark-ep/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
