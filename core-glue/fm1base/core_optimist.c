/* SPDX-License-Identifier: GPL-3.0-only */
/* The optimist core: Optimist 0.5 (https://github.com/w0ts/optimist, the pinned submodule cores/optimist), whose
 * release is an fm1-base app (fm1base/optimist, on w0ts's fm1-base fork, its submodule fm1base/), in its default
 * flavour mots-config. The app runs on fm1-base's own host simulator, host/plat_host.c as the browser's (PLAT_WEB:
 * no script, no main), the way fm1-base's tools/build.py --rfm1 builds it (host/rfm1.c, Charles Vestal, MPL-2.0: this
 * file is the same embedding written for FM1VST's descriptor, core-api/fm1core.h ABI 6). The app's audio core and UI
 * (optimist/core/opt_core.c and its o2 units) are Optimist's own tree, built with the release configuration's switches
 * (build/optgen/felucca_config.h); the platform's stand-ins are plat_host.c's (the flash as its RAM store, Bluetooth,
 * the SD card, the second core, USB audio and the USB host as its simulations: none reaches hardware).
 *
 *   the clock     tick(ms): sim_ms_begin (the app's 1 kHz work); frame / idle: sim_ms_end (a UI frame / the input
 *                 only); audio: sim_render's APP_BLOCK-frame blocks through a ring, 24-bit to 16
 *   the panel     the matrix buttons and encoders through the stock panel's table into plat's held_btn / enc_acc,
 *                 the keys into held_keys, MASTER into master; the LEDs from plat_lights' planes (lit, mid, the glow)
 *   the screen    the app draws into the panel's LCD (PLAT_FB), RGB565 high byte first
 *   the flash     a 1 MiB image: the RAM store's objects packed at 0 (magic "FMB1", a count, then number, length,
 *                 bytes; a CRC-32), the data area and its windows at their device addresses, read in place
 *                 (PLAT_DATA_AREA). A fresh or foreign image: an empty store and an erased data area
 *   MIDI          in: notes to the app's queue (USB); SysEx frames, as the device's main loop offers them: the
 *                 platform's crash history and stats requests, then the app (app_sysex: Optimist's web editor, with
 *                 app_sysex_byte for every byte), then the companion services (comp_sysex), and the screen reader
 *                 (announce.c). Out: the app's MIDI (plat_midi_send's log) and its SysEx (plat_sysex_send's frames)
 *   restart       plat_restart (a settings reset, an update): the core halts (0x100), as a reboot does elsewhere */
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "exit.h"
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

fm1panel_t fm1core_op_panel;
#define FM1CORE_OP_FLASH 0x100000u
static uint8_t fm1core_op_image[FM1CORE_OP_FLASH];
#define PLAT_FB (fm1core_op_panel.lcd)                         /* the app draws straight into the panel */
#define PLAT_DATA_AREA (&fm1core_op_image[PLAT_XDATA0_LO])     /* plat_data reads the image in place */
static void web_audio(const int32_t *blk, uint32_t n) { (void)blk, (void)n; }   /* (run_ms's: not used here) */
#include "plat_host.c"
#undef __attribute__

#include "exit_end.h"

/* the FM-1's matrix: key id at (row, column), 0..13 the buttons, 14..40 the note keys; LED line l is row l + 1 */
static const int8_t FM1CORE_OP_KEYMAP[6][FM1P_NCOL] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
/* the stock panel (device/panel.c PANEL_DEFAULT): label (plat's B_* = FM1P_B_* order) -> matrix button, role -> encoder */
static const uint8_t FM1CORE_OP_BTN[FM1P_NB] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
static const uint8_t FM1CORE_OP_ENC[FM1P_NE - 1] = {0, 1, 6, 2, 3, 4, 5};

static uint8_t fm1core_op_staged, fm1core_op_booted, fm1core_op_halted;

/* ------------------------------------------------------------ the flash image --- */
#define FM1CORE_OP_MAGIC 0x31424D46u      /* "FMB1": the store's objects, as fm1-base's host/rfm1.c packs them */
static uint32_t fm1core_op_store_seen = ~0u;
static uint32_t fm1core_op_crc32(const uint8_t *p, uint32_t n)
{
    uint32_t c = ~0u;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++)
            c = c & 1u ? 0xEDB88320u ^ (c >> 1) : c >> 1;
    }
    return ~c;
}
static void fm1core_op_put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8), p[2] = (uint8_t)(v >> 16), p[3] = (uint8_t)(v >> 24);
}
static uint32_t fm1core_op_get32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
static void fm1core_op_store_out(void)    /* the store into the image, when it changed */
{
    uint32_t pos = 12, i, n = 0;
    store_ready();
    if (fm1core_op_store_seen == store_writes)
        return;
    fm1core_op_store_seen = store_writes;
    for (i = 0; i < OBJ_NOBJ; i++) {
        if (store_len[i] <= 0)
            continue;
        if (pos + 8u + (uint32_t)store_len[i] + 4u > PLAT_XDATA0_LO)
            break;                        /* (more than the room below the data area: never with the app's objects) */
        fm1core_op_put32(fm1core_op_image + pos, i);
        fm1core_op_put32(fm1core_op_image + pos + 4, (uint32_t)store_len[i]);
        memcpy(fm1core_op_image + pos + 8, store[i], (size_t)store_len[i]);
        pos += 8u + (uint32_t)store_len[i];
        n++;
    }
    fm1core_op_put32(fm1core_op_image, FM1CORE_OP_MAGIC);
    fm1core_op_put32(fm1core_op_image + 4, n);
    fm1core_op_put32(fm1core_op_image + 8, pos - 12u);
    fm1core_op_put32(fm1core_op_image + pos, fm1core_op_crc32(fm1core_op_image, pos));
    memset(fm1core_op_image + pos + 4, 0xFF, PLAT_XDATA0_LO - pos - 4u);
}
static void fm1core_op_store_in(void)     /* the image's objects into the store; damaged or foreign: an empty store */
{
    uint32_t n = fm1core_op_get32(fm1core_op_image + 4), len = fm1core_op_get32(fm1core_op_image + 8), pos = 12, i;
    store_ready();
    for (i = 0; i < OBJ_NOBJ; i++)
        store_len[i] = -1;
    if (fm1core_op_get32(fm1core_op_image) != FM1CORE_OP_MAGIC || len > PLAT_XDATA0_LO - 16u ||
        fm1core_op_get32(fm1core_op_image + 12 + len) != fm1core_op_crc32(fm1core_op_image, 12 + len))
        return;
    for (i = 0; i < n && pos + 8u <= 12u + len; i++) {
        uint32_t obj = fm1core_op_get32(fm1core_op_image + pos), l = fm1core_op_get32(fm1core_op_image + pos + 4);
        if (obj >= OBJ_NOBJ || l > PLAT_STORE_MAX || pos + 8u + l > 12u + len)
            break;
        memcpy(store[obj], fm1core_op_image + pos + 8, l);
        store_len[obj] = (int)l;
        pos += 8u + l;
    }
}

/* -------------------------------------------------------------- the panel --- */
static uint8_t fm1core_op_led_pos[FM1P_NB + FM1P_NKEY];   /* (column << 2) | line, 0xFF none: plat's buttons, keys */
static void fm1core_op_led_pos_init(void)
{
    for (uint32_t i = 0; i < FM1P_NB + FM1P_NKEY; i++) {
        int id = i < FM1P_NB ? FM1CORE_OP_BTN[i] : 14 + (int)(i - FM1P_NB);
        fm1core_op_led_pos[i] = 0xFF;
        for (uint32_t r = 1; r <= FM1P_NLINE; r++)
            for (uint32_t c = 0; c < FM1P_NCOL; c++)
                if (FM1CORE_OP_KEYMAP[r][c] == id)
                    fm1core_op_led_pos[i] = (uint8_t)(c << 2 | (r - 1u));
    }
}
static void fm1core_op_publish(void)      /* plat_lights' planes into the panel: lit, the mid level, the glow */
{
    const uint8_t glow = lights_glow == 1 ? FM1P_LED_FAINT : FM1P_LED_DIM;
    const uint32_t b = lights_b & ((1u << NB) - 1u), db = lights_glow > 0 ? lights_db : 0u;
    fm1panel_t *p = &fm1core_op_panel;
    memset(p->led, 0, sizeof p->led);
    for (uint32_t i = 0; i < FM1P_NB + FM1P_NKEY; i++) {
        const uint8_t q = fm1core_op_led_pos[i];
        const int on = i < FM1P_NB ? (int)(b >> i & 1u) : (int)(lit_keys >> (i - FM1P_NB) & 1u);
        const int mid = i >= FM1P_NB && (mid_keys >> (i - FM1P_NB) & 1u);
        const int dim = i < FM1P_NB ? (int)(db >> i & 1u) : (int)(dim_keys >> (i - FM1P_NB) & 1u);
        if (q == 0xFF)
            continue;
        p->led[q >> 2][q & 3u] = on ? FM1P_LED_LIT : mid ? FM1P_LED_MID : dim ? glow : FM1P_LED_OFF;
    }
    p->led_play_green = lights_b & LED_PLAY_GREEN ? FM1P_LED_LIT : db & LED_PLAY_GREEN ? glow : FM1P_LED_OFF;
    p->lcd_writes = lcd_changes;
}
static void fm1core_op_input(void)        /* the panel into the simulator's input, as the scan hands it over */
{
    fm1panel_t *p = &fm1core_op_panel;
    uint32_t keys = p->keys | p->keys_tap, btns = p->buttons | p->buttons_tap, b = 0;
    const int32_t m = p->master;
    p->keys_tap = p->buttons_tap = 0;     /* (a tap: held for this millisecond) */
    for (uint32_t i = 0; i < FM1P_NB; i++)
        if (btns >> FM1CORE_OP_BTN[i] & 1u)
            b |= 1u << i;
    held_btn = b;
    for (uint32_t e = 0; e < FM1P_NE - 1; e++) {
        const int32_t n = p->enc[FM1CORE_OP_ENC[e]];
        if (n) {
            p->enc[FM1CORE_OP_ENC[e]] = 0;
            enc_acc[e] += n;
        }
    }
    master = (uint32_t)(m < 0 ? 0 : m > 1023 ? 1023 : m) * 4096u / 1023u;
    held_keys = keys & ((1u << FM1P_NKEY) - 1u);
}

/* ------------------------------------------------------------------ MIDI --- */
#define FM1CORE_OP_OQ 4096u               /* USB-MIDI packets out: the app's MIDI, its SysEx, the reader's words */
static uint32_t fm1core_op_oq[FM1CORE_OP_OQ], fm1core_op_ow, fm1core_op_or;
static uint32_t fm1core_op_out_seen, fm1core_op_sx_seen;
static void fm1core_op_out(uint32_t pkt)
{
    if (fm1core_op_ow - fm1core_op_or < FM1CORE_OP_OQ)
        fm1core_op_oq[fm1core_op_ow++ % FM1CORE_OP_OQ] = pkt;
}
static void fm1core_op_out_frame(const uint8_t *p, uint32_t n)   /* F0 .. F7 as SysEx packets on cable 0 */
{
    uint32_t i = 0;
    while (n - i > 3u) {
        fm1core_op_out(0x04u | p[i] << 8 | (uint32_t)p[i + 1] << 16 | (uint32_t)p[i + 2] << 24);
        i += 3;
    }
    if (n - i == 3u)
        fm1core_op_out(0x07u | p[i] << 8 | (uint32_t)p[i + 1] << 16 | (uint32_t)p[i + 2] << 24);
    else if (n - i == 2u)
        fm1core_op_out(0x06u | p[i] << 8 | (uint32_t)p[i + 1] << 16);
    else if (n - i == 1u)
        fm1core_op_out(0x05u | p[i] << 8);
}
static void fm1core_op_out_app(void)      /* what the app sent since the last look, in the order it was sent */
{
    for (; fm1core_op_out_seen < n_out; fm1core_op_out_seen++)
        if (out_to[fm1core_op_out_seen] & TO_USB)
            fm1core_op_out(out_pkt[fm1core_op_out_seen]);
    n_out = fm1core_op_out_seen = 0;
    for (; fm1core_op_sx_seen < hsx_n; ) {   /* plat_sysex_send's frames (hsx_keep), one after another */
        uint32_t k = fm1core_op_sx_seen + 1u;
        while (k < hsx_n && hsx_out[k - 1u] != 0xF7u)
            k++;
        fm1core_op_out_frame(hsx_out + fm1core_op_sx_seen, k - fm1core_op_sx_seen);
        fm1core_op_sx_seen = k;
    }
    hsx_n = fm1core_op_sx_seen = 0;
}
static void web_said(const uint8_t *p, uint32_t n)   /* a reader's words (whole frames) */
{
    fm1core_op_out_app();
    fm1core_op_out_frame(p, n);
}
/* SysEx in: gathered to F7 (each byte to app_sysex_byte as the USB interrupt hands it over), then the frame as the
 * device's main loop offers it: the platform's requests, the app's, the companion's; the reader's (announce.c) */
static uint8_t fm1core_op_sx[8192];
static uint32_t fm1core_op_sx_n;
static void fm1core_op_frame_in(const uint8_t *raw, uint32_t n)
{
    const uint8_t *body = raw + 1;
    const uint32_t len = n - 2u;
    uint32_t i, ok = 1;
    for (i = 1; i + 1u < n; i++)
        ok &= raw[i] < 0x80u;
    if (!ok)
        return;
    if (len >= 4u && body[0] == ANN_H0 && body[1] == ANN_H1 && body[2] == ANN_H2) {
        if (body[3] == ANN_HELLO)
            sim_listen = 1;
        if (body[3] == ANN_BYE)
            sim_listen = 0;
        ann_frame(body, len, now_ms);
        return;
    }
    if (len > 640u)
        return;                           /* (too long: the device's usb.c drops it; plat_host.c HOST_SX_MAX) */
    if (cl_request(body, len) || ds_request(body, len))
        return;
#ifdef APP_SYSEX
    if (app_sysex(body, len))
        return;
#endif
#if FM1B_COMPANION
    (void)comp_sysex(raw, n);
#endif
}
static void fm1core_op_sysex_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 0xFu, n = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t c = (uint8_t)(pkt >> (8u + 8u * i));
        if (c == 0xF0u)
            fm1core_op_sx_n = 0;
#ifdef APP_SYSEX_BYTE
        app_sysex_byte(c);
#endif
        if (fm1core_op_sx_n < sizeof fm1core_op_sx)
            fm1core_op_sx[fm1core_op_sx_n++] = c;
        if (c == 0xF7u) {
            if (fm1core_op_sx_n >= 2u && fm1core_op_sx[0] == 0xF0u && fm1core_op_sx_n < sizeof fm1core_op_sx)
                fm1core_op_frame_in(fm1core_op_sx, fm1core_op_sx_n);
            fm1core_op_sx_n = 0;
        }
    }
}

/* ------------------------------------------------------- the entry points --- */
int fm1core_op_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 0xFu;
    if (fm1core_op_halted)
        return 1;
    if (cin >= 4u && cin <= 7u) {
        fm1core_op_sysex_in(pkt);
        return 1;
    }
    if (mi_w - mi_r >= MQ)
        return 0;                         /* (no room: the host offers it again) */
    min_q[mi_w % MQ] = pkt & ~0xF0u;
    min_port[mi_w++ % MQ] = PORT_USB;
    return 1;
}
int fm1core_op_midi_out_take(uint32_t *pkt)
{
    fm1core_op_out_app();
    if (fm1core_op_or == fm1core_op_ow)
        return 0;
    *pkt = fm1core_op_oq[fm1core_op_or++ % FM1CORE_OP_OQ];
    return 1;
}
int fm1core_op_flash_stage(const uint8_t *bytes, uint32_t n)
{
    memset(fm1core_op_image, 0xFF, sizeof fm1core_op_image);
    if (bytes && n)
        memcpy(fm1core_op_image, bytes, n > sizeof fm1core_op_image ? sizeof fm1core_op_image : n);
    fm1core_op_staged = 1;
    return 1;
}
uint8_t *fm1core_op_flash(void)
{
    if (fm1core_op_booted)
        fm1core_op_store_out();
    return fm1core_op_image;
}
uint32_t fm1core_op_flash_dirty(void) { return store_writes + data_writes; }
int fm1core_op_flash_sync(void)
{
    if (fm1core_op_booted && !fm1core_op_halted)
        fm1core_op_store_out();
    return 1;
}
void fm1core_op_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)no_flash, (void)save_on_exit, (void)headless;
    if (!flash_path || strcmp(flash_path, FM1CORE_FLASH_STAGED) || !fm1core_op_staged)
        fm1core_op_flash_stage(NULL, 0);  /* no file system: anything but the staged bytes is a fresh flash */
}
int fm1core_op_boot_options(int fail, const char *reason, int stage)
{
    (void)fail, (void)reason, (void)stage;
    return 1;
}
void fm1core_op_init(int demo)
{
    fm1panel_t *p = &fm1core_op_panel;
    (void)demo;
    if (!fm1core_op_staged)
        fm1core_op_flash_stage(NULL, 0);
    data_ready = 1;                       /* (the data area is the image's, as staged) */
    fm1core_op_store_in();
    fm1core_op_store_seen = store_writes;
    fm1core_op_led_pos_init();
    memcpy(p->btn_id, FM1CORE_OP_BTN, sizeof p->btn_id);
    memcpy(p->enc_id, FM1CORE_OP_ENC, sizeof p->enc_id);
    memset(p->enc_dir, 1, sizeof p->enc_dir);
    if (!p->master)
        p->master = 512;                  /* MASTER at half, as the simulator starts */
    fm1core_op_input();
    boot();
    fm1core_op_booted = 1;
    p->ready = 1;
    fm1core_op_publish();
}
static void fm1core_op_restart_check(void)
{
    if (restart_req && !fm1core_op_halted) {
        restart_req = 0;
        fm1core_op_store_out();           /* (what it saved before asking stays in the image) */
        fm1core_op_halted = 1;
        printf("%s: plat_restart: the core halts (a reboot)\n", FM1CORE_ID);
    }
}
void fm1core_op_tick(uint32_t ms)
{
    if (!fm1core_op_booted || fm1core_op_halted)
        return;
    fm1core_op_input();
    sim_ms_begin(ms);
}
void fm1core_op_frame(void)
{
    if (!fm1core_op_booted || fm1core_op_halted)
        return;
    sim_ms_end(1);
    fm1core_op_publish();
    fm1core_op_restart_check();
}
void fm1core_op_idle(void)
{
    if (!fm1core_op_booted || fm1core_op_halted)
        return;
    sim_ms_end(0);
    fm1core_op_publish();
    fm1core_op_restart_check();
}
/* frames (a multiple of 128) of s16 stereo: the app's APP_BLOCK-frame renders through a ring, 24-bit samples to 16 */
#define FM1CORE_OP_RING (APP_BLOCK > 1024u ? 2u * APP_BLOCK : 2048u)
static int32_t fm1core_op_ring[FM1CORE_OP_RING * 2u], fm1core_op_blk[2u * APP_BLOCK];
static uint32_t fm1core_op_rw, fm1core_op_rr;
void fm1core_op_audio(int16_t *out, uint32_t frames)
{
    for (uint32_t k = 0; k < frames; k++) {
        int32_t l, r;
        if (fm1core_op_rw == fm1core_op_rr && fm1core_op_booted && !fm1core_op_halted) {
            sim_render(fm1core_op_blk);
            for (uint32_t j = 0; j < APP_BLOCK; j++) {
                const uint32_t w = (fm1core_op_rw++ % FM1CORE_OP_RING) * 2u;
                fm1core_op_ring[w] = fm1core_op_blk[2u * j];
                fm1core_op_ring[w + 1u] = fm1core_op_blk[2u * j + 1u];
            }
        }
        if (fm1core_op_rw == fm1core_op_rr) {
            out[2u * k] = out[2u * k + 1u] = 0;
            continue;
        }
        l = fm1core_op_ring[(fm1core_op_rr % FM1CORE_OP_RING) * 2u] >> 8;
        r = fm1core_op_ring[(fm1core_op_rr++ % FM1CORE_OP_RING) * 2u + 1u] >> 8;
        out[2u * k] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
        out[2u * k + 1u] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
    }
}
void fm1core_op_dump(void) {}
void fm1core_op_stats(uint32_t *shed, uint32_t *cpu)
{
    if (shed)
        *shed = 0;
    if (cpu)
        *cpu = cpu_pct;
}
void fm1core_op_ui_info(char *buf, uint32_t n)
{
    if (buf && n)
        snprintf(buf, n, "%s %s", APP_NAME, APP_VERSION);
}
void fm1core_op_shutdown(void)
{
    if (fm1core_op_booted)
        fm1core_op_store_out();
    fm1core_run_exit();
}
int fm1core_op_halted_fn(void) { return fm1core_op_halted ? 0x100 : fm1core_halted(); }
const int8_t *fm1core_op_keymap(void) { return &FM1CORE_OP_KEYMAP[0][0]; }
