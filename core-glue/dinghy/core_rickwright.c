/* SPDX-License-Identifier: GPL-3.0-only */
/* The Rick Wright core: Rick Wright by Arctecto (Rodrigo Albano) (https://github.com/rodrigoalbanovfx/rick-wright, the
 * pinned, unmodified submodule cores/rick-wright) on its own fake FM-1, tests/host.c: RW_HOST + RW_WASM (host.c's
 * panel statics, RAM stores and MIDI queue; no script, no main; the glue supplies platform_poll). The family glue
 * (dinghy_pre.h, dinghy_glue.h) runs the main loop as a coroutine. Rick Wright is a fork of OberVave 3.6.1 and keeps
 * its host shim (OBV_HOST / OBV_WASM renamed RW_*), so this unit follows core_shineon.c; what differs:
 *   - the store's tags (platform.c): "RWST" for the settings, program and blob sectors (Dinghy's sector format with
 *     its own magic: the sector reader / writer here, not dinghy_pre.h's "DNGY" ones), "RWSL" for the library slots;
 *     the places are OberVave's (settings 0xFC000, the 8 blobs 0xF4000.. (the four loops, the live sounds), the 2
 *     program sectors 0x97000.., the 8 library slots of four sectors 0x99000..);
 *   - its host.c keeps the script's mixer settings (host_set_at / host_set_to, read by rickwright.c's main loop under
 *     RW_HOST) outside RW_WASM: defined here, idle (99: none);
 *   - flash_sync runs the store as the backup does before it reads (bk_flush: store_idle until nothing waits), when
 *     the device's main loop would (nothing sounds, the transport stands, no pass armed), else it defers.
 * host.c logs its saves and its MIDI out with printf ("settings saved (n B)", "blob i saved", "programs i saved",
 * "pattern slot i saved", "MIDI out st d1 d2"): printf goes to fm1core_rw_printf, which takes those lines as the
 * events they report: a save copies the RAM record into the NOR image in platform.c's format at the device's offsets,
 * a MIDI out line becomes a USB-MIDI packet. Before the boot the image's records are read back into host.c's arrays.
 * The USB backup (rw_backup.h) is built out under RW_HOST (the host keeps its storage in memory), as the device's
 * frame source host.c's no-op (renamed below).
 * The .pool section attribute Mach-O rejects: core_rickwright.cmake's FLAGS. */
#define RW_HOST 1
#define RW_WASM 1
#include "dinghy_pre.h"
#define ota_frame_get fm1core_rw_host_frame_get
#define ota_frame_done fm1core_rw_host_frame_done

static int fm1core_rw_printf(const char *fmt, ...);
#define printf(...) fm1core_rw_printf(__VA_ARGS__)

static uint32_t host_set_at = 99u;        /* (host.c's script only, outside RW_WASM: no mixer setting asked for) */
static uint8_t host_set_to;

#include "rickwright.c"

#undef printf
#undef ota_frame_get
#undef ota_frame_done
#include "exit_end.h"

/* platform.c's FM-1 layout and tags (its device branch: not compiled here) */
#define FM1CORE_RW_SETTINGS_AT 0x000FC000u
#define FM1CORE_RW_BLOBS_AT 0x000F4000u
#define FM1CORE_RW_PSECT_AT 0x00097000u
#define FM1CORE_RW_SLOTS_AT 0x00099000u
#define FM1CORE_RW_SECTOR_MAGIC 0x54535752u  /* "RWST" (platform.c SETTINGS_MAGIC) */
#define FM1CORE_RW_SLOT_MAGIC 0x4C535752u    /* "RWSL" (platform.c SLOT_MAGIC) */

/* the poll (host.c declares it under RW_WASM: a millisecond of the page's clock) */
static void platform_poll(void) { fm1core_dg_poll(); }

/* platform.c sector_load / sector_save with Rick Wright's tag: [magic][length][crc32] then the bytes */
static int fm1core_rw_sector_read(uint32_t at, void *p, uint32_t max, uint32_t *n)
{
    uint32_t h[3];
    if (fm1nor_read(at, h, sizeof h) || h[0] != FM1CORE_RW_SECTOR_MAGIC || h[1] > max || h[1] > FM1CORE_DG_SECTOR_MAX)
        return -1;
    if (fm1core_dg_crc32(fm1nor_image + at + sizeof h, h[1]) != h[2])
        return -1;
    memcpy(p, fm1nor_image + at + sizeof h, h[1]);
    *n = h[1];
    return 0;
}
static int fm1core_rw_sector_save(uint32_t at, const void *p, uint32_t n)
{
    uint32_t h[3] = {FM1CORE_RW_SECTOR_MAGIC, n, 0};
    if (n > FM1CORE_DG_SECTOR_MAX)
        return -1;
    h[2] = fm1core_dg_crc32((const uint8_t *)p, n);
    if (fm1nor_erase(at) || fm1nor_prog_span(at + sizeof h, p, n))
        return -8;
    return fm1nor_prog_span(at, h, sizeof h);
}

static uint8_t *fm1core_rw_rec(uint32_t kind, uint32_t i, uint32_t *at)   /* 0 settings, 1 blob, 2 program sector */
{
    if (kind == 0) {
        *at = FM1CORE_RW_SETTINGS_AT;
        return host_store;
    }
    if (kind == 1 && i < NBLOB) {
        *at = FM1CORE_RW_BLOBS_AT + i * 0x1000u;
        return host_blob[i];
    }
    if (kind == 2 && i < NPSECT) {
        *at = FM1CORE_RW_PSECT_AT + i * 0x1000u;
        return host_psect[i];
    }
    return NULL;
}
static void fm1core_rw_saved(uint32_t kind, uint32_t i, uint32_t n)
{
    uint32_t at = 0;
    uint8_t *r = fm1core_rw_rec(kind, i, &at);
    if (r && r[0] == 1u && n <= SETTINGS_MAX)
        fm1core_rw_sector_save(at, r + 4, n);
}
/* a library slot (host_slot: [0] used, [4..7] a's length, [8..11] b's, the bytes from 16) in platform.c's slot format:
 * {magic, na, nb, crc32 of a then b}, then a and b, over SLOT_SECT sectors */
static void fm1core_rw_slot_saved(uint32_t i)
{
    uint32_t h[4] = {FM1CORE_RW_SLOT_MAGIC, 0, 0, 0}, at = FM1CORE_RW_SLOTS_AT + i * SLOT_SECT * 0x1000u, k;
    if (i >= NBLOB || !host_slot[i][0])
        return;
    memcpy(&h[1], host_slot[i] + 4, 8);
    if (h[1] + h[2] > SLOT_MAX)
        return;
    h[3] = fm1core_dg_crc32(host_slot[i] + 16, h[1] + h[2]);
    for (k = 0; k < SLOT_SECT; k++)
        fm1nor_erase(at + k * 0x1000u);
    fm1nor_prog_span(at + sizeof h, host_slot[i] + 16, h[1] + h[2]);
    fm1nor_prog_span(at, h, sizeof h);
}
static void fm1core_rw_slots_load(void)
{
    uint32_t i, h[4], at;
    for (i = 0; i < NBLOB; i++) {
        at = FM1CORE_RW_SLOTS_AT + i * SLOT_SECT * 0x1000u;
        memset(host_slot[i], 0, sizeof host_slot[i]);
        if (fm1nor_read(at, h, sizeof h) || h[0] != FM1CORE_RW_SLOT_MAGIC || h[1] + h[2] > SLOT_MAX ||
            fm1core_dg_crc32(fm1nor_image + at + sizeof h, h[1] + h[2]) != h[3])
            continue;
        host_slot[i][0] = 1;
        memcpy(host_slot[i] + 4, &h[1], 8);
        memcpy(host_slot[i] + 16, fm1nor_image + at + sizeof h, h[1] + h[2]);
    }
}
static int fm1core_rw_printf(const char *fmt, ...)
{
    va_list a;
    unsigned ms, x, y, z;
    if (!strstr(fmt, " ms  "))
        return 0;                         /* (only host.c's event lines: "%6u ms  ...") */
    va_start(a, fmt);
    ms = va_arg(a, unsigned);
    (void)ms;
    if (strstr(fmt, "MIDI out")) {
        x = va_arg(a, unsigned);
        y = va_arg(a, unsigned);
        z = va_arg(a, unsigned);
        fm1core_dg_midi_out(x, y, z);
    } else if (strstr(fmt, "settings saved")) {
        x = va_arg(a, unsigned);
        fm1core_rw_saved(0, 0, x);
    } else if (strstr(fmt, "blob %u saved")) {
        x = va_arg(a, unsigned);
        y = va_arg(a, unsigned);
        fm1core_rw_saved(1, x, y);
    } else if (strstr(fmt, "programs %u saved")) {
        x = va_arg(a, unsigned);
        y = va_arg(a, unsigned);
        fm1core_rw_saved(2, x, y);
    } else if (strstr(fmt, "pattern slot %u saved")) {
        x = va_arg(a, unsigned);
        fm1core_rw_slot_saved(x);
    }
    va_end(a);
    return 0;
}

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    host_edges |= down;                   /* (fm1_input_edges: taken by the app's pass) */
    host_rel |= up;
    for (i = 0; i < FM1P_NENC; i++) {
        host_enc[i] += enc[i];
        host_enc_pos[i] += enc[i];
    }
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    return host_leds >> id & 1u ? FM1P_LED_LIT : host_glow >> id & 1u ? FM1P_LED_DIM : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)   /* (the host's MIDI queue) */
{
    if (st == 0xFEu)
        return 1;
    if (mq_w - mq_r >= 64u)
        return 0;
    mq[mq_w % 64u][0] = st;
    mq[mq_w % 64u][1] = d1;
    mq[mq_w % 64u][2] = d2;
    mq_w++;
    return 1;
}
static void fm1core_dg_stores_load(void)
{
    uint32_t k, i, at = 0, n = 0;
    for (k = 0; k < 3u; k++)
        for (i = 0; i < (k == 1 ? NBLOB : k == 2 ? NPSECT : 1u); i++) {
            uint8_t *r = fm1core_rw_rec(k, i, &at);
            memset(r, 0, SETTINGS_MAX + 4u);
            if (!fm1core_rw_sector_read(at, r + 4, SETTINGS_MAX, &n))
                r[0] = 1;
        }
    fm1core_rw_slots_load();
}
static void fm1core_dg_stores_poll(void) {}   /* (each save is copied when host.c reports it) */
static int fm1core_dg_sync(void)
{
    uint32_t i;
    /* the main loop writes when nothing sounds, the transport stands and no pass is armed, 1.5 s after the last
     * change (rw_store.h store_idle): now, as the backup's bk_flush does, if the loop would write at all */
    if (!engine_quiet() || sq_run || sq_rec != RS_OFF)
        return !st_dirty;
    for (i = 0; st_dirty && i < 16u; i++) {
        st_t = fm1_ms - 2000u;
        store_idle(1);
    }
    return !st_dirty;
}
static void fm1core_dg_info(char *buf, uint32_t n) { snprintf(buf, n, "track %u", (unsigned)TRK + 1u); }

/* the installer's M-UPGRADE identity: the device's platform_poll runs ota_service every pass (dinghy_glue.h) */
#define FELUCCA_ID "FM-1_4315"            /* tools/build.py --release 0.15: FM-1_43NN for 0.NN */
#define FM1CORE_DG_OTA_C "../../cores/rick-wright/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
