/* SPDX-License-Identifier: GPL-3.0-only */
/* The Demake core (https://github.com/InigoHernandez/demake-synth, the pinned, unmodified submodule
 * cores/demake-synth): Sequencist's ambient lofi machine on 64 of the author's own pedal recordings, three synths with
 * piano rolls, scenes and a song mode. Demake's core (firmware/src, the unity build dmk_core.c) has no platform code:
 * the FM-1 build (firmware/fm1/dmk_fm1.c, on CS-1's platform after Dinghy and Felucca, as MONO2K carries it), the
 * browser (web/dmk_web.c) and the host (host/dmk_host.c) each drive it through dmk.h. This unit drives it as
 * dmk_fm1.c does, built as tools/fm1/build.py builds the FM-1's core, and compiles the FM-1's own store
 * (firmware/fm1/dmk_flash_store.c) and update entry (firmware/fm1/src/ota.c, Felucca's) unmodified over the glue's NOR
 * and SysEx transport. Modelled on core_mono2k.c (MONO2K, the same author's, on the same platform). Not
 * felucca_web.c (Demake has none, nor fw_core.h): the family's descriptor (fw_desc.h) over the entry points here.
 *
 *   ABI                  dmk_fm1.c
 *   init                 app_init: the store's hooks (store_read / store_write over Demake's 64 KiB at 0xB0000 in the
 *                        NOR image), dmk_init (it loads the newest song kept there), a first frame
 *   frame / idle         app_loop's pass: the panel (take_panel: the platform's button and encoder ids to the core's,
 *                        the keys' edges), MIDI in (midi_get: everything here is USB) and MIDI out (dmk_midi_take ->
 *                        midi_send), the platform's SysEx (platform_poll: ota_service; Demake has no APP_SYSEX), a
 *                        frame when 33 ms have gone (screen_frame: the 4-bit frame through the theme's 16 colours,
 *                        big-endian RGB565 as lcd_blit sends it), the LEDs (lights: on from a quarter)
 *   audio(128)           dmk_render of the block (the device renders ahead into a ring the interrupt copies), MASTER
 *                        applied as platform.c's ISR does (master_q12 = k10^2 >> 8, then the clip); a sector erase is
 *                        silence (the device's loop stalls, and store_write zeroes the DMA buffer)
 *   midi_in              usb.c midi_in_event: channel messages, the clock and transport (also inside SysEx, CIN 5 or
 *                        F); SysEx frames to the platform's one frame buffer (sysex.h)
 *   flash_sync           nothing waits: the core writes a record at once (SAVE, a song erased), from the panel
 *
 * The identity: FM-1_969 (tools/fm1/build.py PRODUCT, every release); the version 0.4.25 (the release workflow's
 * build.py --release ${GITHUB_REF_NAME#v}), APP_VER / DMK_VER (core_demake.cmake). Not here: the update itself
 * (F0 22 24 35 7F F7: no update inside a core) and its screen (APP_OTA_SHOW: the core's update frame), UBOOT, the rescue
 * (OCT- at power-on), the boot guard, the second core (dmk_par_begin unset: the core renders every synth in place, as
 * in the browser), the load meter (dmk_status never called: GLO shows no load, as in the browser), dmk_yield (the
 * device tops its ring up between a frame's parts; here the audio is rendered when the host asks for it), USB audio,
 * the TRS jack.
 *
 * Statics here are fm1core_dm_-prefixed (the core, ota.c and dmk_flash_store.c are in this unit). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm1core.h"
#include "panel.h"                        /* (core-glue/common) the panel helpers */
#include "nor.h"                          /* (core-glue/common) the NOR image */
#include "version.h"
#include "exit.h"                         /* (halted / shutdown: Demake never exits) */
#include "sysex.h"                        /* (core-glue/common) the frame buffer and the reply ring */

#include "../../cores/demake-synth/firmware/src/dmk_core.c"   /* the core: dmk.h's API (and its statics) */

#include "exit_end.h"

/* ---- the platform's names, as dmk_fm1.c sets them and platform.c gives them */
#define APP_NAME "DEMAKE"
#ifndef APP_VER
#define APP_VER "0.0"
#endif
#define FELUCCA_ID "FM-1_969"             /* tools/fm1/build.py PRODUCT */
#define BANK_AT 0x000B0000u               /* dmk_fm1.c: Demake's store, 0xB0000..0xC0000 */
#define BANK_LEN 0x00010000u
#define HALF_WORDS 256u                   /* (platform.c: the DMA's half, in words; store_write zeroes abuf) */
static int32_t abuf[2u * HALF_WORDS];
static uint32_t fm1_ms;                   /* the device's milliseconds (tick) */
static uint8_t flash_ok = 1;
static uint32_t fm1core_dm_writes, fm1core_dm_writes_failed;
static int st_read(uint32_t off, void *dst, uint32_t n) { return fm1nor_read(off, dst, n); }
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    *took = FM1NOR_ERASE_MS;
    return fm1nor_erase(off);
}
static int fl_write(uint32_t off, const void *p, uint32_t n) { return fm1nor_prog_span(off, p, n); }

#include "../../cores/demake-synth/firmware/fm1/dmk_flash_store.c"   /* the store: store_read / store_write */

static int fm1core_dm_store_write(uint32_t at, const void *p, uint32_t n)   /* (counted, for dump) */
{
    const int rc = store_write(at, p, n);
    if (rc)
        fm1core_dm_writes_failed++;
    else
        fm1core_dm_writes++;
    return rc;
}

/* ---- the platform's SysEx: one frame (usb.c sx_frame), the update entry (ota.c) */
static fm1sx_in_t fm1core_dm_sxi;
static fm1sx_out_t fm1core_dm_sxo;
static int fm1core_dm_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
#define FM1SX_OTA_C "../../cores/demake-synth/firmware/fm1/src/ota.c"
#define FM1SX_OTA_IN fm1core_dm_sxi
#define FM1SX_OTA_OUT fm1core_dm_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"

/* ---- the glue's state (hidden: reached only through the descriptor) */
fm1panel_t fm1core_dm_panel;
#define FM1CORE_DM_PANEL (&fm1core_dm_panel)
static const int8_t fm1core_dm_kmap[6][FM1P_NCOL] = FM1P_KEYMAP_INIT;
static uint8_t fm1core_dm_ready;
static fm1p_edges_t fm1core_dm_bedge, fm1core_dm_kedge;
static int32_t fm1core_dm_knob = 724 * 16, fm1core_dm_q12 = 2047;   /* platform.c knob_avg, master_q12 */
static uint32_t fm1core_dm_frame_ms;
static uint16_t fm1core_dm_lut[256][2];  /* dmk_fm1.c lut: a byte (two pixels) to their two colours, big-endian */
static uint16_t fm1core_dm_pal[16];
#define FM1CORE_DM_MQ 256u                /* usb.c's MIDI ring (MQ) */
static uint32_t fm1core_dm_mi[FM1CORE_DM_MQ], fm1core_dm_mi_w, fm1core_dm_mi_r;
#define FM1CORE_DM_OQ 1024u
static uint32_t fm1core_dm_mo[FM1CORE_DM_OQ], fm1core_dm_mo_w, fm1core_dm_mo_r;

/* ------------------------------------------------------------- input --- */
/* dmk_fm1.c take_panel: the platform's ids are the FM-1's matrix ids (0 OCT-, 1 OCT+, 2..13 FX .. REC; encoders
 * SELECT ALGO K1..K4 PRESETS), the panel's too */
static int fm1core_dm_button_of(uint32_t id) { return id == 0u ? B_OCTD : id == 1u ? B_OCTU : (int)id - 2; }
static const uint8_t FM1CORE_DM_ENC_OF[7] = {E_SELECT, E_ALGO, E_K1, E_K2, E_K3, E_K4, E_PRESET};

static void fm1core_dm_in(void)
{
    fm1panel_t *p = FM1CORE_DM_PANEL;
    uint32_t down, up, i;
    int32_t a;
    uint8_t st, d1, d2;
    fm1p_edges(&fm1core_dm_bedge, p->buttons & 0x3FFFu, fm1p_take_button_taps(p) & 0x3FFFu, &down, &up);
    for (i = 0; i < 14u; i++) {
        if (down >> i & 1u) dmk_button(fm1core_dm_button_of(i), 1);
        if (up >> i & 1u) dmk_button(fm1core_dm_button_of(i), 0);
    }
    fm1p_edges(&fm1core_dm_kedge, p->keys & ((1u << DMK_KEYS) - 1u), fm1p_take_key_taps(p) & ((1u << DMK_KEYS) - 1u),
               &down, &up);
    for (i = 0; i < DMK_KEYS; i++) {
        if (down >> i & 1u) dmk_key((int)i, 1);
        if (up >> i & 1u) dmk_key((int)i, 0);
    }
    for (i = 0; i < 7u; i++) {
        int32_t d = fm1p_take_enc(p, i);
        if (d) dmk_encoder(FM1CORE_DM_ENC_OF[i], d);
    }
    /* MASTER: platform_poll's IIR on the pot, its square law (724 when the host gives none) */
    a = p->master > 0 ? (p->master > 1023 ? 1023 : p->master) : 724;
    fm1core_dm_knob += (a * 16 - fm1core_dm_knob) / 8;
    {
        uint32_t k10 = (uint32_t)(fm1core_dm_knob / 16);
        fm1core_dm_q12 = (int32_t)((k10 * k10) >> 8);
    }
    /* MIDI in (midi_get: USB), then the core's MIDI out (midi_send, over USB: the synths' notes, the clock) */
    while (fm1core_dm_mi_r != fm1core_dm_mi_w) {
        uint32_t pk = fm1core_dm_mi[fm1core_dm_mi_r++ % FM1CORE_DM_MQ];
        dmk_midi((int)(pk >> 8 & 0xFFu), (int)(pk >> 16 & 0xFFu), (int)(pk >> 24 & 0xFFu));
    }
    while (dmk_midi_take(&st, &d1, &d2)) {
        const uint32_t cin = st == 0xF2u ? 3u : (uint32_t)st >> 4;
        if (fm1core_dm_mo_w - fm1core_dm_mo_r >= FM1CORE_DM_OQ)
            continue;                     /* (usb.c: a full ring drops) */
        fm1core_dm_mo[fm1core_dm_mo_w++ % FM1CORE_DM_OQ] =
            cin | (uint32_t)st << 8 | (uint32_t)(d1 & 0x7Fu) << 16 | (uint32_t)(d2 & 0x7Fu) << 24;
    }
}

/* ------------------------------------------------------------- output --- */
static void fm1core_dm_lights(void)       /* dmk_fm1.c lights: on from a quarter (the panel's LEDs are on / off) */
{
    fm1panel_t *p = FM1CORE_DM_PANEL;
    const uint8_t *l = dmk_leds();
    uint32_t i;
    for (i = 0; i < DMK_KEYS; i++)
        fm1p_led_id(p, &fm1core_dm_kmap[0][0], (int)(14u + i), l[i] >= 64u ? FM1P_LED_LIT : FM1P_LED_OFF);
    for (i = 0; i < 14u; i++)
        fm1p_led_id(p, &fm1core_dm_kmap[0][0], (int)i,
                    l[DMK_KEYS + fm1core_dm_button_of(i)] >= 64u ? FM1P_LED_LIT : FM1P_LED_OFF);
}
static uint16_t fm1core_dm_be16(uint16_t c) { return (uint16_t)((c >> 8) | (c << 8)); }
static void fm1core_dm_screen(void)       /* dmk_fm1.c screen_frame + screen_send: the 4-bit frame, the theme's colours */
{
    fm1panel_t *p = FM1CORE_DM_PANEL;
    const uint8_t *f;
    const uint16_t *pal;
    uint32_t i, diff = 0;
    fm1core_dm_frame_ms = fm1_ms;
    fm1core_dm_lights();                  /* (app_loop: the lights, then the frame) */
    f = dmk_frame(fm1_ms);
    pal = dmk_palette565();
    if (memcmp(pal, fm1core_dm_pal, sizeof fm1core_dm_pal)) {   /* a new theme: the table again */
        memcpy(fm1core_dm_pal, pal, sizeof fm1core_dm_pal);
        for (i = 0; i < 256u; i++) {
            fm1core_dm_lut[i][0] = fm1core_dm_be16(pal[i >> 4]);
            fm1core_dm_lut[i][1] = fm1core_dm_be16(pal[i & 15u]);
        }
    }
    for (i = 0; i < DMK_FB_BYTES; i++) {  /* the left pixel in the high nibble */
        const uint16_t a = fm1core_dm_lut[f[i]][0], b = fm1core_dm_lut[f[i]][1];
        diff |= (uint32_t)(p->lcd[2u * i] ^ a) | (uint32_t)(p->lcd[2u * i + 1u] ^ b);
        p->lcd[2u * i] = a;
        p->lcd[2u * i + 1u] = b;
    }
    if (diff)
        p->lcd_writes++;
}

/* ------------------------------------------------------------ the pass --- */
static void fm1core_dm_pass(void)
{
    if (fm1core_halted() || !fm1core_dm_ready)
        return;
    fm1core_dm_in();
    ota_service();                        /* (platform_poll: no APP_SYSEX in Demake) */
    if (fm1_ms - fm1core_dm_frame_ms >= 33u)   /* (app_loop: 30 frames a second at most) */
        fm1core_dm_screen();
}

/* ------------------------------------------------------- entry points --- */
int fm1core_dm_halted(void) { return fm1core_halted(); }
static void fm1core_dm_cleanup(void) { fm1nor_close(); }
void fm1core_dm_shutdown(void) { fm1core_run_exit(); }

void fm1core_dm_options(const char *flash_path, int no_flash, int save_on_exit, int headless)
{
    (void)save_on_exit;                   /* (every write reaches the image at once; shutdown closes the file) */
    fm1nor_options(flash_path, no_flash, headless, "build/" FM1CORE_ID "/flash.bin");
    fm1core_exit_cleanup = fm1core_dm_cleanup;
}

void fm1core_dm_init(int demo)
{
    fm1panel_t *p = FM1CORE_DM_PANEL;
    (void)demo;
    fm1core_exit_cleanup = fm1core_dm_cleanup;
    fm1sx_in_init(&fm1core_dm_sxi, fm1core_dm_sx_accept);
    fm1sx_out_reset(&fm1core_dm_sxo);
    fm1nor_open();
    fm1p_panel_default(p);                /* (Felucca's wiring: the platform's ids) */
    if (p->master > 0) {
        fm1core_dm_knob = (p->master > 1023 ? 1023 : p->master) * 16;
        fm1core_dm_q12 = (int32_t)(((uint32_t)fm1core_dm_knob / 16u) * ((uint32_t)fm1core_dm_knob / 16u) >> 8);
    }
    /* app_init: the store's hooks before init (it loads the newest song), the core, a first frame */
    dmk_store_read = store_read;
    dmk_store_write = fm1core_dm_store_write;
    dmk_init(1u);                         /* (the device seeds it with its ticks: a fixed seed here, reproducible) */
    dmk_latency(FM1P_BLOCK);              /* (the device's 1280 is its render ring, I2S half and key debounce; here a
                                           * key reaches the next block the host asks for) */
    fm1core_dm_ready = 1;
    p->ready = 1;
    fm1core_dm_screen();
}
void fm1core_dm_tick(uint32_t ms) { fm1_ms = ms; }
void fm1core_dm_frame(void) { fm1core_dm_pass(); }
void fm1core_dm_idle(void) { fm1core_dm_pass(); }
void fm1core_dm_audio(int16_t *out, uint32_t frames)
{
    uint32_t f, i;
    if (fm1core_halted() || !fm1core_dm_ready) {
        memset(out, 0, (size_t)frames * 2u * sizeof *out);
        return;
    }
    for (f = 0; f < frames; f += FM1P_BLOCK) {
        int16_t *o = out + 2u * f;
        if (fm1nor_stall_take()) {        /* an erase: the loop stalls, the ring runs dry */
            memset(o, 0, FM1P_BLOCK * 2u * sizeof *o);
            continue;
        }
        dmk_render(o, FM1P_BLOCK);
        for (i = 0; i < FM1P_BLOCK * 2u; i++) {   /* platform.c's ISR: MASTER, the clip */
            int32_t v = (o[i] * fm1core_dm_q12) >> 12;
            o[i] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        }
    }
}

static void fm1core_dm_mi_put(uint32_t pkt)
{
    if (fm1core_dm_mi_w - fm1core_dm_mi_r < FM1CORE_DM_MQ)
        fm1core_dm_mi[fm1core_dm_mi_w++ % FM1CORE_DM_MQ] = pkt;
}
static void fm1core_dm_rt(uint32_t b)     /* usb.c midi_in_rt: the clock and transport */
{
    if (b == 0xF8u || b == 0xFAu || b == 0xFBu || b == 0xFCu)
        fm1core_dm_mi_put(0xFu | b << 8);
}
int fm1core_dm_midi_in(uint32_t pkt)      /* usb.c midi_in_event */
{
    uint32_t cin = pkt & 15u, st = (pkt >> 8) & 0xFFu;
    if (fm1core_halted() || !fm1core_dm_ready)
        return 1;
    if (FM1CORE_DM_MQ - (fm1core_dm_mi_w - fm1core_dm_mi_r) < 8u)
        return 0;                         /* (ep1_take: the host keeps the packet) */
    if (fm1sx_in_would_refuse(&fm1core_dm_sxi, pkt))
        return 0;                         /* (a frame waits for the pass: this one after it) */
    pkt &= ~0xF0u;                        /* cable 0 */
    if (cin >= 4u && cin <= 7u) {         /* SysEx (CIN 5: also a lone realtime byte) */
        uint32_t k, nb = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
        for (k = 0; k < nb; k++) {
            uint32_t b = (pkt >> (8u * (k + 1u))) & 0xFFu;
            if (b >= 0xF8u)
                fm1core_dm_rt(b);
        }
        fm1sx_in_pkt(&fm1core_dm_sxi, pkt);   /* (it skips the realtime bytes itself) */
        return 1;
    }
    fm1sx_in_pkt(&fm1core_dm_sxi, pkt);   /* (a status ends a frame) */
    if (cin == 0xFu && st >= 0xF8u) {
        fm1core_dm_rt(st);
        return 1;
    }
    if (cin >= 8u && cin <= 0xEu && (st >> 4) == cin && !((pkt >> 16) & 0x80u) &&
        (cin == 0xCu || cin == 0xDu || !(pkt & 0x80000000u)))
        fm1core_dm_mi_put(pkt);
    return 1;
}
int fm1core_dm_midi_out_take(uint32_t *pkt)
{
    if (fm1core_halted())
        return 0;
    if (fm1sx_take(&fm1core_dm_sxo, pkt))
        return 1;                         /* (usb.c ep1_tx: SysEx first) */
    if (fm1core_dm_mo_r == fm1core_dm_mo_w)
        return 0;
    *pkt = fm1core_dm_mo[fm1core_dm_mo_r++ % FM1CORE_DM_OQ];
    return 1;
}
void fm1core_dm_dump(void)
{
    printf("%s: fm1_ms %u  playing %d  master_q12 %d  store writes %u (failed %u)  flash %s\n", FM1CORE_ID,
           (unsigned)fm1_ms, dmk_playing(), (int)fm1core_dm_q12, (unsigned)fm1core_dm_writes,
           (unsigned)fm1core_dm_writes_failed, fm1nor_path()[0] ? fm1nor_path() : "RAM only");
}
void fm1core_dm_ui_info(char *buf, uint32_t n) { snprintf(buf, n, "playing %d", dmk_playing()); }
void fm1core_dm_stats(uint32_t *shed, uint32_t *cpu_pct)
{
    *shed = 0;
    *cpu_pct = 0;
}
const int8_t *fm1core_dm_keymap(void) { return &fm1core_dm_kmap[0][0]; }

/* ---- the flash (fm1core.h ABI 2) */
uint8_t *fm1core_dm_flash(void) { return fm1nor_flash(); }
uint32_t fm1core_dm_flash_dirty(void) { return fm1nor_dirty(); }
int fm1core_dm_flash_stage(const uint8_t *bytes, uint32_t n) { return fm1nor_stage(bytes, n); }
int fm1core_dm_flash_sync(void) { return 1; }   /* (every record is written when the core makes it) */
