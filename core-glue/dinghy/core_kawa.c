/* SPDX-License-Identifier: GPL-3.0-only */
/* The KAWA core: KAWA by Omnipotard (https://github.com/Guizmoh/Kawa-Tracker-Fm1, the pinned, unmodified submodule
 * cores/Kawa-Tracker-Fm1), a pocket tracker for chiptune and IDM, on Dinghy's platform.c over Felucca's. The app is one
 * unit, source/firmware/src/kawa.c (KAWA's file names), built as its host mode (DINGHY_HOST): platform.c then includes
 * "../../tests/host.c", which core_kawa.cmake maps to kawa_host.c (clang's -ivfsoverlay), whose platform_poll is the
 * coroutine's yield. The family glue (dinghy_pre.h, dinghy_glue.h) runs the main loop:
 *
 *   the main loop  kawa_ui.c's app_main (app_init, then platform_poll and app_step for ever); g_frame_send polls
 *                  between the screen's bands, as on the device. Not the browser's build (KAWA_WASM), which starts
 *                  with the demo: here a fresh flash is an empty song, as on the FM-1
 *   the input      into the shim's fm1_in, edges (press, release, the keys' note edges) and encoder steps
 *   the flash      the device's own layout in the NOR image: the 4 project slots of 0x9000 at 0x97000 (kawa_edit.c
 *                  store_write: the slot erased, the magic last), the 4 user samples at 0xBB000, the settings at
 *                  0xFC000 (kawa_host.c). Under DINGHY_HOST the app keeps the first two in RAM arrays, host_flash and
 *                  kw_flash: filled from the image before the boot, copied back when a project is saved
 *                  (store_gen) and when a sample transfer is over
 *   SysEx          in: as the device's platform_poll, the app's own first (kawa_sysex.c app_sysex: the sample
 *                  importer, 7D 4B 57 ..), the rest to ota.c's ota_service (the M-UPGRADE identity). The app's replies
 *                  are printed under DINGHY_HOST ("sysex < F0 7D ..", one %02X a byte): fm1core_kw_printf sends them
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys): 2 = lit, 1 = glow
 * MASTER is the glue's (the device's curve, after app_audio). The CPU meter reads 0 (the tick is the millisecond
 * clock's: it does not move inside a block), so the load never sheds voices. Not here: USB audio, the rescue, the
 * boot guard (the device branch's). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"

static int fm1core_kw_printf(const char *fmt, ...);
#define printf(...) fm1core_kw_printf(__VA_ARGS__)

#include "kawa.c"

#undef printf
#include "exit_end.h"

/* kw_send's prints (kawa_sysex.c under DINGHY_HOST): a reply's start, its bytes one by one, its end */
static uint8_t fm1core_kw_rep[300];
static uint32_t fm1core_kw_rep_n, fm1core_kw_rep_on;
static int fm1core_kw_printf(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    if (strstr(fmt, "sysex <")) {
        fm1core_kw_rep_on = 1;
        fm1core_kw_rep_n = 0;
    } else if (fm1core_kw_rep_on && !strcmp(fmt, " %02X")) {
        const unsigned b = va_arg(a, unsigned);
        if (fm1core_kw_rep_n < sizeof fm1core_kw_rep)
            fm1core_kw_rep[fm1core_kw_rep_n++] = (uint8_t)b;
    } else if (fm1core_kw_rep_on && !strcmp(fmt, "\n")) {
        fm1core_dg_sysex_out(fm1core_kw_rep, fm1core_kw_rep_n);
        fm1core_kw_rep_on = 0;
    }
    va_end(a);
    return 0;
}

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq zeroes the half), then MASTER and the clip */
static void fm1core_kw_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_kw_render((o), (frames), (q12))

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    host_note_edges |= notes & ~fm1_in.notes;
    fm1_in.notes = notes & 0x7FFFFFFu;
    fm1_in.buttons = held;
    host_pressed |= down;
    host_released |= up;
    for (i = 0; i < 7u; i++)
        host_enc[i] += enc[i];
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    if (id > 40u)
        return FM1P_LED_OFF;
    return host_led_state[id] == 2u ? FM1P_LED_LIT : host_led_state[id] == 1u ? FM1P_LED_DIM : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    if (mq_w - mq_r >= 64u)
        return 0;
    mq[mq_w % 64u][0] = st;
    mq[mq_w % 64u][1] = d1;
    mq[mq_w % 64u][2] = d2;
    mq_w++;
    return 1;
}

static uint32_t fm1core_kw_gen;                 /* the saves copied (store_gen) */
static uint8_t fm1core_kw_smp;                  /* a frame of the sample importer came: its flash may have changed */
static void fm1core_dg_stores_load(void)
{
    fm1nor_read(STORE_LO, host_flash, sizeof host_flash);
    fm1nor_read(USR_AT, kw_flash, sizeof kw_flash);
}
static void fm1core_dg_stores_poll(void)
{
    uint32_t k, s;
    if (fm1core_kw_gen != store_gen) {          /* a project saved: kawa_edit.c's device store_write */
        fm1core_kw_gen = store_gen;
        for (k = 0; k < NSLOT; k++) {
            if (!memcmp(fm1nor_image + slot_at(k), host_flash[k], SLOT_SIZE))
                continue;
            for (s = 0; s < SLOT_SIZE; s += 0x1000u)
                fm1nor_erase(slot_at(k) + s);
            fm1nor_prog_span(slot_at(k) + 8u, host_flash[k] + 8u, SLOT_SIZE - 8u);
            fm1nor_prog_span(slot_at(k), host_flash[k], 8u);
        }
    }
    if (fm1core_kw_smp && kw_slot == 0xFFu) {   /* no transfer open (END, ERASE, given up): the samples' sectors */
        fm1core_kw_smp = 0;
        for (s = 0; s < sizeof kw_flash; s += 0x1000u)
            fm1core_dg_raw_sync(USR_AT + s, kw_flash + s);
    }
}
static int fm1core_dg_sync(void)
{
    /* app_step's deferred saves (2 s and 8 s after a change, when nothing sounds), now: the settings, the autosave */
    if (set_dirty) {
        set_dirty = 0;
        settings_save(&set, sizeof set);
    }
    if (auto_due)
        prj_save(0);
    return 1;
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "page %u, track %u, pattern %u, \"%.15s\"%s", (unsigned)page, (unsigned)trk() + 1u,
             (unsigned)ui_pat + 1u, prj.name, sq_play ? ", playing" : "");
}

/* SysEx in, as platform.c's platform_poll: the app's own frame first (the sample importer), then the updater's.
 * FELUCCA_ID is platform.c's, FM-1_957 (tools/build.py's PRODUCT, every version) */
#define FM1CORE_DG_OTA_C "../../cores/Kawa-Tracker-Fm1/source/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) \
    do { \
        if (app_sysex((p), (n))) \
            fm1core_kw_smp = 1; \
        else \
            fm1core_dg_ota_frame((p), (n)); \
    } while (0)

#include "dinghy_glue.h"
