/* SPDX-License-Identifier: GPL-3.0-only */
/* The randomsleight core: RANDOM-SLEIGHT 0.2 by Chewie (https://github.com/salamattder/random-sleight, the pinned,
 * unmodified submodule cores/random-sleight, tag v0.2 = bcda4b8), its release package random-sleight-0.2.fwsc: a solo
 * app on fm1-dock (build.sh: tools/build.py --modules module --name random-sleight --app-name RANDOM-SLEIGHT --identity
 * FM-1_96411 --release 0.2), fm1-dock being the copy in its tree, fm1-dock/ (joakimeriksson/fm1-dock b3e87ec, v1.1.1
 * and three commits, unchanged but for build.py's identity check: fm1-dock/VENDORED.md). The image's one slot holds
 * the module (module/rsleight.c), the sine built in. This unit is core_fm1dock.c's with that package's choices:
 *
 *   the host     fm1-dock/firmware/src/dock.c, the firmware's own, whole, built as a solo app (HB_SOLO: a new install
 *                starts the module, not the sine; APP_NAME RANDOM-SLEIGHT on the crash and rescue screens): the
 *                picker (HOME held), OPTIONS, the settings sector, the module's records (its sounds U1-U8), the log, the
 *                deploy protocol's answers. Dinghy's platform.c in its host branch (DINGHY_HOST), whose fake FM-1 is
 *                core-glue/dinghy/fm1dock_host.c (the fm1dock core's, used unchanged: core_randomsleight.cmake overlays
 *                it where platform.c includes "../../tests/host.c")
 *   the module   on the device a relocated image in its slot, code run in place from flash. Here module/rsleight.c
 *                compiled for this core as tools/hbmod.py builds it (module.cfg's flags, those of the FM-1's CPU
 *                aside), its descriptor renamed as tools/build.py names the built-in sine's. At every power-on
 *                fm1core_dock_image() writes the slot table (0x18000) and, from 0x19000, the module's hb_file_t with its
 *                descriptor as the image; dock.c then scans, checks (header, ABI, CRC) and starts it through its own
 *                code. Its .data / .bss are the core's own memory (kept between two starts: its init() sets them)
 *   deploys      machine code for the FM-1's CPU: BEGIN and RUN answered REFUSED (dock.c's own D_REFUSED); the other
 *                frames are dock.c's
 *   module RAM   HB_MOD_RAM is the whole of this core's memory (dock.c's bank load / save checks a buffer against it)
 *   the clock    one pass of dock.c's main loop per device ms (dinghy_glue.h); fm1_wdt_feed / fm1_delay_ms yield
 *   the sound    platform.c's ISR: dock.c's app_audio (the module's render, the effect, the EQ), then MASTER and the
 *                app's level (CC7 VOLUME) with platform.c's per-frame ramp and clip (FM1CORE_DG_RENDER)
 *   SysEx        each frame to dock.c (7D 48 42: its deploy protocol) or else ota.c (the M-UPGRADE identity FM-1_96411)
 *   MIDI in      USB-MIDI into platform.c's ring; clock and transport (F8 FA FB FC) to dock.c's rt_in, as usb.c's
 *                APP_MIDI_RT (the module follows MIDI clock: HB_F_MIDI_RT)
 *   the rescue   OCT- held at power-on (recovery_main) and a restart after a deploy (fm1_reboot): the park screen
 * Not here: BLE-MIDI (a solo app has none), the DIN jack's UART (the plugin's MIDI is USB's), the keys' force sensing
 * (no analog rows), the second core (one core: CPU1_NOSTART). */
#include <stdint.h>

#if UINTPTR_MAX == 0xFFFFFFFFu             /* (dock.c keeps flash and RAM addresses in 32-bit words: wasm32, the .rfm1) */

#define DINGHY_HOST 1
#include "dinghy_pre.h"

/* build.sh --release 0.2 (the release workflow): APP_VER "0.2" (core_randomsleight.cmake), APP_BUILD the source's
 * short hash (tools/build.py git_build: the repository's HEAD), the package identity --identity, the solo app's name */
#define APP_BUILD "bcda4b8"
#define FELUCCA_ID "FM-1_96411"
#define APP_NAME "RANDOM-SLEIGHT"
#define HB_SOLO 1

/* the module interface first: the device's fixed RAM addresses become this core's memory (see "module RAM") */
#include "hb_module.h"
#undef HB_MOD_RAM
#undef HB_MOD_RAM_SIZE
#undef HB_MOD_RT
#undef HB_FX_RAM
#define HB_MOD_RAM 0x400u                  /* (wasm32: data from 1024 up) */
#define HB_MOD_RAM_SIZE (0x800000u - 0x400u)   /* the .rfm1's 8 MiB */
static uint8_t fm1core_dock_rt[0x4000u], fm1core_dock_fxram[0x6000u];
#define HB_MOD_RT ((uint32_t)(uintptr_t)fm1core_dock_rt)   /* (.ram_text: no module here has any) */
#define HB_FX_RAM ((uint32_t)(uintptr_t)fm1core_dock_fxram)
/* BLE-MIDI's unit: its header read through the image (FM1_XIP), where it is erased */
#include "ble/hx.h"
#undef HX_XIP
#define HX_XIP FM1_XIP(HX_AT)

#include "dock.c"

#include "exit_end.h"

/* ---- the image: the slot table and the module, as tools/build.py pack_slots lays them out */
extern const hb_module_t hb_builtin_rsleight;
static const struct {
    const hb_module_t *m;
    const char *name;                      /* module.cfg's name = (the picker's) */
    uint32_t version;                      /* module.cfg's version = */
} FM1CORE_DOCK_BUILTIN[] = {
    {&hb_builtin_rsleight, "RANDOM-SLEIGHT", 1u},   /* --modules module: module.cfg's name and version */
};
#define FM1CORE_DOCK_N (sizeof FM1CORE_DOCK_BUILTIN / sizeof FM1CORE_DOCK_BUILTIN[0])
static void fm1core_dock_image(void)
{
    static uint8_t sec[0x1000u];           /* (written whole, as an update leaves it: no erase stall at power-on) */
    hb_slot_t *t = (hb_slot_t *)sec;
    hb_slot_t tab[FM1CORE_DOCK_N];
    uint32_t i, at = HB_AREA_LO;
    for (i = 0; i < FM1CORE_DOCK_N; i++, at += 0x1000u) {
        hb_file_t *f = (hb_file_t *)sec;
        const uint32_t io = (sizeof *f + 255u) & ~255u, code = (uint32_t)sizeof(hb_module_t);
        memset(sec, 0xFF, sizeof sec);
        memset(f, 0, sizeof *f);
        f->magic = HB_MAGIC;
        f->abi = HB_ABI;
        f->flags = 0;                      /* (a synth: hbmod.py's flags for one) */
        strncpy(f->name, FM1CORE_DOCK_BUILTIN[i].name, sizeof f->name - 1u);
        f->version = FM1CORE_DOCK_BUILTIN[i].version;
        f->code_size = code;
        f->desc = 0;
        f->base = FM1_XIP(at) + io;
        memcpy(sec + io, FM1CORE_DOCK_BUILTIN[i].m, code);
        f->crc = crc_upd(crc_upd(0, sec, (uint32_t)__builtin_offsetof(hb_file_t, crc)), sec + io, code);
        tab[i].magic = HB_SLOT_MAGIC;
        tab[i].at = FM1_XIP(at);
        tab[i].size = io + code;
        tab[i].crc = f->crc;
        fm1nor_write(at, sec, sizeof sec);
    }
    memset(sec, 0xFF, sizeof sec);
    memcpy(t, tab, sizeof tab);
    fm1nor_write(HB_TABLE_AT, sec, sizeof sec);
}

/* ---- the rescue / the restart: the sound off, the screen says it, HOME goes back (the device: a restart) */
static void fm1core_dock_park(const char *what)
{
    uint32_t r = 0;
    const uint8_t was = fm1core_dock_audio_off;
    fm1core_dock_audio_off = 1;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 100, 240, &FONT_S, what, C_WHITE, 1);
    draw_text_box(0, 124, 240, &FONT_S, "HOME: BACK", C_GRAY, 1);
    fm1_input_edges(0);
    while (!(fm1_input_edges(&r) & (1u << BTN_HOME)))
        platform_poll();
    lcd_fill(0, 0, 240, 240, C_BLACK);
    fm1core_dock_audio_off = was;
}
static void recovery_main(void) { fm1core_dock_park("USB RESCUE"); }
static void fm1_reboot(void) { fm1core_dock_park("RESTART"); }

/* ---- SysEx: dock.c's frames (BEGIN / RUN refused: see "deploys"), else ota.c's (platform_poll's order) */
static void fm1core_dock_sysex(const uint8_t *p, uint32_t n)
{
    if (n >= 5u && p[0] == 0x7Du && p[1] == 0x48u && p[2] == 0x42u && (p[3] == D_BEGIN || p[3] == D_RUN)) {
        uint8_t r[1] = {D_REFUSED};
        hb_log(p[3] == D_BEGIN ? "deploy refused: modules run as code for the FM-1's CPU (not in this core)"
                               : "probe refused: not in this core");
        d_reply(p[3], p[4], r, 1u);
        return;
    }
    if (hb_sysex(p, n))
        return;
    fm1core_dock_ota_p = p;
    fm1core_dock_ota_n = n;
    ota_service();
    fm1core_dock_ota_p = NULL;
}
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dock_sysex((p), (n))

/* ---- the hooks (dinghy_glue.h) */
extern fm1panel_t fm1core_dg_panel;
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    static int32_t knob_avg = 512 * 16;
    int32_t a = fm1core_dg_panel.master;
    uint32_t i;
    host_note_taps |= notes & ~fm1_in.notes;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    host_edges |= down;
    host_released |= up;
    for (i = 0; i < FM1_NENC; i++)
        host_enc[i] += enc[i];
    a = a < 0 ? 0 : a > 1023 ? 1023 : a;  /* the pot as platform_poll reads it (master_k10: MASTER CC7) */
    knob_avg += (a * 16 - knob_avg) / 8;
    master_k10 = (uint32_t)(knob_avg / 16);
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    uint32_t c, r;
    for (c = 0; c < FM1_NCOL; c++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][c] == (int8_t)id)
                return fm1_led[c] >> r & 1u ? FM1P_LED_LIT : fm1_led_dim[c] >> r & 1u ? FM1P_LED_DIM : FM1P_LED_OFF;
    return FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    if (st >= 0xF8u) {                     /* clock and transport: usb.c's APP_MIDI_RT (the rest of F8..FF: dropped) */
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)
            rt_in(st);
        return 1;
    }
    if (mi_w - mi_r >= MQ)
        return 0;
    midi_in_q[mi_w % MQ] = (uint32_t)(st >> 4) | (uint32_t)st << 8 | (uint32_t)d1 << 16 | (uint32_t)d2 << 24;
    mi_w++;
    return 1;
}
static void fm1core_dg_stores_load(void)   /* the power-on, before the main loop: platform.c fm1_cstart's part */
{
    fm1core_dock_image();                  /* (dock.c reads its own sectors itself) */
    bootguard_clear(&bootguard);           /* (a power-on reset: the guard begins clear) */
    (void)bootguard_begin(&bootguard);
    hb_early_init();                       /* APP_EARLY_INIT */
}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)           /* flash_sync: dock.c's settings flush (store_flush) now */
{
    if (st_dirty)
        store_flush();
    return 1;
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "%s, %s", n_mods > cur ? mods[cur].name : "?", hb_active ? "playing" : "silent");
}

/* the ISR's block: platform.c's fm1_alnk0_irq (zeroed, app_audio, the gain ramped over the block, the clip) */
static int32_t fm1core_dock_gain_was = 2048;
static void fm1core_dock_render(int32_t *o, uint32_t frames, int32_t q12)
{
    int32_t gain, gq, dg;
    uint32_t i;
    master_q12 = q12;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    if (fm1core_dock_audio_off)
        return;
    in_audio = 1;
    app_audio(o, frames);
    in_audio = 0;
    gain = (master_q12 * app_vol_q12) >> 12;
    gq = fm1core_dock_gain_was << 8;
    dg = gain - fm1core_dock_gain_was;
    for (i = 0; i < 2u * frames; i += 2u) {
        int32_t g, v;
        gq += dg;
        g = gq >> 8;
        v = (o[i] * g) >> 12;
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
        v = (o[i + 1u] * g) >> 12;
        o[i + 1u] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
    fm1core_dock_gain_was = gain;
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_dock_render((o), (frames), (q12))

/* the installer's M-UPGRADE identity is ota.c's, above (fm1dock_host.c: FELUCCA_ID) */
#include "dinghy_glue.h"

#else /* a 64-bit build (the native plugin): dock.c's 32-bit flash and RAM words do not hold a pointer here */

#define DINGHY_HOST 1
#include "dinghy_pre.h"
#include "exit_end.h"
static volatile uint32_t fm1_ms;
static uint16_t fb[240 * 240];
static void app_audio(int32_t *out, uint32_t n) { (void)out; (void)n; }
static void app_main(void)
{
    for (;;)
        fm1core_dg_poll();
}
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    (void)notes; (void)held; (void)down; (void)up; (void)enc;
}
static uint8_t fm1core_dg_led_level(uint32_t id) { (void)id; return FM1P_LED_OFF; }
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2) { (void)st; (void)d1; (void)d2; return 1; }
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void) { return 1; }
static void fm1core_dg_info(char *buf, uint32_t n) { snprintf(buf, n, "RANDOM-SLEIGHT: the .rfm1 (wasm32) build only"); }
#include "dinghy_glue.h"

#endif
