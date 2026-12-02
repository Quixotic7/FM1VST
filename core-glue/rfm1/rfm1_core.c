/* SPDX-License-Identifier: GPL-3.0-only */
/* The .rfm1 engine (core-glue/rfm1/README.md): a native core module that runs an .rfm1 firmware (docs/RFM1-FORMAT.md,
 * version 1) in wasm3 v0.5.0 (third_party/wasm3, MIT), as the RemoteFM1 apps do, behind FM1VST's core ABI. The plugin
 * loads it like the fm1emu engine and gives it a file:
 *
 *     fm1core_boot_option("file", "<path>.rfm1")    before boot: parse, link, compile, _initialize, rfm1_get; 1 / -1
 *     fm1core_rfm1_info()                           the cart: "id=..;name=..;version=..;virtual=0|1;needs=..;wants=..;
 *                                                   folders=..;authors=..;memory=<MiB>" (or "error=..")
 *
 * The descriptor stays the engine's (id "rfm1", as fm1emu's stays "fm1emu" whatever package runs); its button names,
 * flash size, panel, keymap and credits become the cart's once it is loaded. The panel IS the cart's: fm1panel_t is
 * laid out alike in wasm32 (rfm1_layout checks it, as rfm1_run does) and a cart's memory is fixed (the format), so
 * the host's pointer into it stays valid for the cart's life. Every entry point calls the cart's export (rfm1_shim.c's
 * flat exports); pointer arguments go through a scratch buffer the cart allocated (rfm1_alloc).
 *
 * The imports (the format's section 3): WASI fd_write (the log: stderr with FM1_RFM1_VERBOSE), fd_read / fd_close /
 * fd_seek (EBADF), clock_time_get, proc_exit (the cart halts: halted() = 0x100 | code); a Fantasy CFW's rfm1_host_1
 * (fs1) through core-glue/common/rfm1_host.c, set to the cart's id and folders (the host gives the folder with
 * fm1core_fs_root, as for a native Fantasy CFW). A trap halts the cart too (0x1FF; ui_info says why).
 * Optional module symbols forwarded when the cart has them: labels (fm1core_labels_epoch / fm1core_label), live input
 * (fm1core_audio_in / _info), fm1core_fantasy for a virtual cart.
 * The tests' shortcut: FM1_RFM1_FILE=<path> loads that file at fm1core_get (core_conformance, core_bench). */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "fm1core.h"
#include "rfm1_host.h"
#include "wasm3.h"

#ifndef FM1CORE_VERSION
#define FM1CORE_VERSION "dev"
#endif

void rfm1_fs_cart(const char *id, const char *folders);   /* core-glue/common/rfm1_host.c */

/* ---------------------------------------------------------------------------------------------- the exports --- */
enum {
    F_INITIALIZE, F_VERSION, F_GET, F_LAYOUT, F_ALLOC, F_FREE, F_OPTIONS, F_BOOT_OPTIONS, F_INIT, F_TICK, F_FRAME,
    F_IDLE, F_AUDIO, F_MIDI_IN, F_MIDI_OUT_TAKE, F_HALTED, F_SHUTDOWN, F_FLASH_STAGE, F_FLASH, F_FLASH_DIRTY,
    F_FLASH_SYNC, F_STATS, F_UI_INFO,
    F_AUDIO_IN, F_AUDIO_IN_INFO, F_LABELS_EPOCH, F_LABEL,   /* (optional) */
    F_N
};
static const struct {
    const char *name;
    unsigned nargs, nret, optional;
} FN[F_N] = {
    {"_initialize", 0, 0, 1},   {"rfm1_version", 0, 1, 0},     {"rfm1_get", 1, 1, 0},          {"rfm1_layout", 1, 1, 0},
    {"rfm1_alloc", 1, 1, 0},    {"rfm1_free", 1, 0, 0},        {"rfm1_options", 4, 0, 0},      {"rfm1_boot_options", 3, 1, 0},
    {"rfm1_init", 1, 0, 0},     {"rfm1_tick", 1, 0, 0},        {"rfm1_frame", 0, 0, 0},        {"rfm1_idle", 0, 0, 0},
    {"rfm1_audio", 2, 0, 0},    {"rfm1_midi_in", 1, 1, 0},     {"rfm1_midi_out_take", 1, 1, 0}, {"rfm1_halted", 0, 1, 0},
    {"rfm1_shutdown", 0, 0, 0}, {"rfm1_flash_stage", 2, 1, 0}, {"rfm1_flash", 0, 1, 0},        {"rfm1_flash_dirty", 0, 1, 0},
    {"rfm1_flash_sync", 0, 1, 0}, {"rfm1_stats", 2, 0, 0},     {"rfm1_ui_info", 2, 0, 0},
    {"rfm1_audio_in", 2, 0, 1}, {"rfm1_audio_in_info", 2, 0, 1}, {"rfm1_labels_epoch", 0, 1, 1}, {"rfm1_label", 1, 1, 1},
};

/* fm1core_t as wasm32 lays it out (every pointer 32 bits) and the layout the cart must report (rfm1_run's) */
typedef struct {
    uint32_t abi_version, id, name, version, source_url, family, license, gated, flash_size;
    uint32_t button_names[FM1P_NB];
    uint32_t params, nparams, panel, keymap;
    uint32_t options, boot_options, init, tick, frame, idle, audio, midi_in, midi_out_take, dump, stats, ui_info,
        shutdown, halted, flash_stage, flash, flash_dirty, flash_sync, param_epoch, knob_target, credits;
} core_w32;
static const int32_t LAYOUT[] = {
    sizeof(fm1panel_t),
    offsetof(fm1panel_t, keys), offsetof(fm1panel_t, buttons), offsetof(fm1panel_t, keys_tap),
    offsetof(fm1panel_t, buttons_tap), offsetof(fm1panel_t, enc), offsetof(fm1panel_t, master),
    offsetof(fm1panel_t, key_vel), offsetof(fm1panel_t, key_lean), offsetof(fm1panel_t, led),
    offsetof(fm1panel_t, led_play_green), offsetof(fm1panel_t, lcd), offsetof(fm1panel_t, lcd_writes),
    offsetof(fm1panel_t, btn_id), offsetof(fm1panel_t, enc_id), offsetof(fm1panel_t, enc_dir),
    offsetof(fm1panel_t, ready),
    sizeof(core_w32),
    offsetof(core_w32, abi_version), offsetof(core_w32, id), offsetof(core_w32, name), offsetof(core_w32, version),
    offsetof(core_w32, source_url), offsetof(core_w32, family), offsetof(core_w32, license), offsetof(core_w32, gated),
    offsetof(core_w32, flash_size), offsetof(core_w32, button_names), offsetof(core_w32, params),
    offsetof(core_w32, nparams), offsetof(core_w32, panel), offsetof(core_w32, keymap), offsetof(core_w32, options),
    offsetof(core_w32, credits),
};
#define NLAYOUT ((int)(sizeof LAYOUT / sizeof LAYOUT[0]))

/* ------------------------------------------------------------------------------------------------- state --- */
static IM3Environment g_env;
static IM3Runtime g_rt;
static IM3Function g_fn[F_N];
static uint8_t *g_bytes;                   /* the module's bytes (wasm3 keeps pointers into them) */
static int g_loaded, g_tried_env;
static char g_err[512];                    /* the first trap, or why the file did not load */
static int g_exit_code = -1;               /* proc_exit's code */
static uint32_t g_scr, g_ain;              /* the scratch buffer (8 KiB), the input block */
static char g_info[2048];
static char g_fantasy[512];
static int g_virtual;

/* before a cart: an empty panel and keymap, so a host may look at them (nothing runs) */
static fm1panel_t g_idle_panel;
static int8_t g_idle_keymap[6 * FM1P_NCOL];
static const char *const g_idle_buttons[FM1P_NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME",
                                                    "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"};

static uint8_t *mem(uint32_t *size)
{
    uint32_t s = 0;
    uint8_t *m = g_rt ? m3_GetMemory(g_rt, &s, 0) : NULL;
    if (size)
        *size = s;
    return m;
}
static int in_mem(uint32_t off, uint32_t n)
{
    uint32_t size = 0;
    return mem(&size) && off && (uint64_t)off + n <= size;
}
static uint32_t rd32(uint32_t off)
{
    uint32_t v = 0;
    if (in_mem(off, 4))
        memcpy(&v, mem(NULL) + off, 4);
    return v;
}
static const char *str(uint32_t off)       /* a C string in the cart's memory, NULL if not one */
{
    uint32_t size = 0;
    const uint8_t *m = mem(&size);
    if (!m || !off || off >= size)
        return NULL;
    return memchr(m + off, 0, size - off) ? (const char *)(m + off) : NULL;
}

static uint32_t call(int f, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    const uint32_t a[4] = {a0, a1, a2, a3};
    const void *ap[4] = {&a[0], &a[1], &a[2], &a[3]};
    uint32_t r = 0;
    M3Result res;
    if (!g_loaded || !g_fn[f] || g_err[0])
        return 0;
    res = m3_Call(g_fn[f], FN[f].nargs, ap);
    if (res) {
        M3ErrorInfo info;
        memset(&info, 0, sizeof info);
        m3_GetErrorInfo(g_rt, &info);
        if (g_exit_code >= 0)
            snprintf(g_err, sizeof g_err, "the firmware called exit(%d)", g_exit_code);
        else
            snprintf(g_err, sizeof g_err, "trap in %s: %s%s%s", FN[f].name, res, info.message ? " " : "",
                     info.message ? info.message : "");
        fprintf(stderr, "rfm1 engine: %s\n", g_err);
        return 0;
    }
    if (FN[f].nret) {
        const void *rp[1] = {&r};
        if (m3_GetResults(g_fn[f], 1, rp))
            return 0;
    }
    return r;
}

/* ------------------------------------------------------------------------------------------- the imports --- */
static m3ApiRawFunction(w_fd_write)
{
    m3ApiReturnType(int32_t);
    m3ApiGetArg(uint32_t, fd);
    m3ApiGetArg(uint32_t, iovs);
    m3ApiGetArg(uint32_t, niov);
    m3ApiGetArg(uint32_t, nwritten);
    const uint32_t size = m3_GetMemorySize(runtime);
    uint8_t *m = (uint8_t *)_mem;
    uint32_t total = 0, i;
    static int verbose = -1;
    (void)_ctx;
    if (verbose < 0)
        verbose = getenv("FM1_RFM1_VERBOSE") != NULL;
    if (fd != 1 && fd != 2)
        m3ApiReturn(8);                     /* EBADF */
    for (i = 0; i < niov; i++) {
        uint32_t p, n;
        if ((uint64_t)iovs + 8u * i + 8u > size)
            m3ApiReturn(28);
        memcpy(&p, m + iovs + 8u * i, 4);
        memcpy(&n, m + iovs + 8u * i + 4u, 4);
        if ((uint64_t)p + n > size)
            m3ApiReturn(28);
        if (verbose)
            fwrite(m + p, 1, n, stderr);
        total += n;
    }
    if ((uint64_t)nwritten + 4u <= size)
        memcpy(m + nwritten, &total, 4);
    m3ApiReturn(0);
}
static m3ApiRawFunction(w_ebadf)
{
    m3ApiReturnType(int32_t);
    (void)runtime, (void)_ctx, (void)_mem, (void)_sp;
    m3ApiReturn(8);
}
static m3ApiRawFunction(w_clock_time_get)
{
    m3ApiReturnType(int32_t);
    m3ApiGetArg(uint32_t, id);
    m3ApiGetArg(uint64_t, precision);
    m3ApiGetArg(uint32_t, out);
    struct timespec t;
    uint64_t ns;
    (void)id, (void)precision, (void)_ctx;
    if ((uint64_t)out + 8u > m3_GetMemorySize(runtime))
        m3ApiReturn(28);
    timespec_get(&t, TIME_UTC);
    ns = (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
    memcpy((uint8_t *)_mem + out, &ns, 8);
    m3ApiReturn(0);
}
static m3ApiRawFunction(w_proc_exit)
{
    m3ApiGetArg(uint32_t, code);
    (void)runtime, (void)_ctx, (void)_mem;
    g_exit_code = (int)(code & 0xFFu);
    m3ApiTrap(m3Err_trapExit);
}
/* rfm1_host_1 (fs1): rfm1_host.c with the cart's pointers made the host's (the memory is fixed: they stay valid
 * while a request is pending, and rfm1_host.c writes the buffer only inside fs_poll, a call of the cart's) */
static m3ApiRawFunction(w_fs_request)
{
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, op);
    m3ApiGetArg(uint32_t, path);
    m3ApiGetArg(int32_t, path_len);
    m3ApiGetArg(int64_t, off);
    m3ApiGetArg(uint32_t, buf);
    m3ApiGetArg(int32_t, len);
    const uint32_t size = m3_GetMemorySize(runtime);
    (void)_ctx;
    if (path_len <= 0 || len < 0 || (uint64_t)path + (uint32_t)path_len > size || (uint64_t)buf + (uint32_t)len > size)
        m3ApiReturn(FS_EIO);
    m3ApiReturn(rfm1_fs_request(op, (const char *)_mem + path, path_len, off, len ? (uint8_t *)_mem + buf : NULL, len));
}
static m3ApiRawFunction(w_fs_poll)
{
    m3ApiReturnType(int32_t);
    m3ApiGetArg(int32_t, id);
    (void)runtime, (void)_ctx, (void)_mem;
    m3ApiReturn(rfm1_fs_poll(id));
}
static m3ApiRawFunction(w_fs_cancel)
{
    m3ApiGetArg(int32_t, id);
    (void)runtime, (void)_ctx, (void)_mem;
    rfm1_fs_cancel(id);
    m3ApiSuccess();
}
static m3ApiRawFunction(w_fs_changed)
{
    m3ApiReturnType(int32_t);
    (void)runtime, (void)_ctx, (void)_mem, (void)_sp;
    m3ApiReturn(rfm1_fs_changed());
}

/* ------------------------------------------------------------------------------------------ the manifest --- */
/* (rfm1_run's readers: the custom section "rfm1" holds the manifest's JSON) */
static int leb_u32(const uint8_t *p, size_t n, size_t *at, uint32_t *v)
{
    uint32_t r = 0;
    int shift = 0;
    while (*at < n && shift < 35) {
        const uint8_t b = p[(*at)++];
        r |= (uint32_t)(b & 0x7F) << shift;
        if (!(b & 0x80)) {
            *v = r;
            return 1;
        }
        shift += 7;
    }
    return 0;
}
static const uint8_t *custom_section(const uint8_t *p, size_t n, const char *want, uint32_t *len)
{
    size_t at = 8;
    const size_t wl = strlen(want);
    while (at < n) {
        const uint8_t id = p[at++];
        uint32_t sz = 0, nl = 0;
        size_t end, name_at;
        if (!leb_u32(p, n, &at, &sz) || at + sz > n)
            return NULL;
        end = at + sz;
        if (id == 0) {
            name_at = at;
            if (leb_u32(p, n, &name_at, &nl) && name_at + nl <= end && nl == wl && !memcmp(p + name_at, want, wl)) {
                *len = (uint32_t)(end - (name_at + nl));
                return p + name_at + nl;
            }
        }
        at = end;
    }
    return NULL;
}
/* "key": "value" anywhere in j (the manifest's keys are unique); 1 if found */
static int json_get_str(const char *j, size_t n, const char *key, char *out, size_t cap)
{
    char pat[80];
    const char *p, *e = j + n;
    size_t k = 0;
    snprintf(pat, sizeof pat, "\"%s\"", key);
    for (p = j; p + strlen(pat) <= e; p++) {
        if (memcmp(p, pat, strlen(pat)))
            continue;
        p += strlen(pat);
        while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
            p++;
        if (p >= e || *p != ':')
            continue;
        p++;
        while (p < e && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
            p++;
        if (p >= e || *p != '"')
            return 0;
        for (p++; p < e && *p != '"' && k + 1 < cap; p++) {
            if (*p == '\\' && p + 1 < e)
                p++;
            out[k++] = *p;
        }
        out[k] = 0;
        return 1;
    }
    return 0;
}
/* whether the manifest's list "key" (an array of strings) holds name */
static int manifest_lists(const char *j, size_t n, const char *key, const char *name)
{
    char pat[64], q[64];
    const char *p, *e;
    snprintf(pat, sizeof pat, "\"%s\"", key);
    snprintf(q, sizeof q, "\"%s\"", name);
    p = j;
    e = j + n;
    for (; p + strlen(pat) <= e; p++) {
        const char *open, *close;
        if (memcmp(p, pat, strlen(pat)))
            continue;
        open = memchr(p, '[', (size_t)(e - p));
        close = open ? memchr(open, ']', (size_t)(e - open)) : NULL;
        if (!open || !close)
            return 0;
        for (p = open; p + strlen(q) <= close; p++)
            if (!memcmp(p, q, strlen(q)))
                return 1;
        return 0;
    }
    return 0;
}
static int manifest_true(const char *j, size_t n, const char *key)   /* "key": true */
{
    char pat[64];
    const char *p, *e = j + n;
    snprintf(pat, sizeof pat, "\"%s\"", key);
    for (p = j; p + strlen(pat) <= e; p++) {
        if (memcmp(p, pat, strlen(pat)))
            continue;
        p += strlen(pat);
        while (p < e && (*p == ' ' || *p == ':' || *p == '\t'))
            p++;
        return e - p >= 4 && !memcmp(p, "true", 4);
    }
    return 0;
}

/* ------------------------------------------------------------------------------------ the descriptor --- */
static void t_options(const char *path, int no_flash, int save, int headless);
static int t_boot_options(int fail, const char *reason, int stage);
static void t_init(int demo) { call(F_INIT, (uint32_t)demo, 0, 0, 0); }
static void t_tick(uint32_t ms) { call(F_TICK, ms, 0, 0, 0); }
static void t_frame(void) { call(F_FRAME, 0, 0, 0, 0); }
static void t_idle(void) { call(F_IDLE, 0, 0, 0, 0); }
static void t_audio(int16_t *out, uint32_t frames);
static int t_midi_in(uint32_t pkt) { return (int)call(F_MIDI_IN, pkt, 0, 0, 0); }
static int t_midi_out_take(uint32_t *pkt);
static void t_dump(void) {}
static void t_stats(uint32_t *shed, uint32_t *cpu);
static void t_ui_info(char *buf, uint32_t n);
static void t_shutdown(void) { call(F_SHUTDOWN, 0, 0, 0, 0); }
static int t_halted(void);
static int t_flash_stage(const uint8_t *bytes, uint32_t n);
static uint8_t *t_flash(void);
static uint32_t t_flash_dirty(void) { return call(F_FLASH_DIRTY, 0, 0, 0, 0); }
static int t_flash_sync(void) { return g_loaded && !g_err[0] ? (int)call(F_FLASH_SYNC, 0, 0, 0, 0) : 1; }

static fm1core_t g_desc;

static void desc_idle(void)
{
    int i;
    memset(&g_desc, 0, sizeof g_desc);
    g_desc.abi_version = FM1CORE_ABI;
    g_desc.id = "rfm1";
    g_desc.name = "RFM1 (wasm3)";
    g_desc.version = FM1CORE_VERSION;
    g_desc.source_url = "https://github.com/Quixotic7/FM1VST (core-glue/rfm1, wasm3 v0.5.0)";
    g_desc.family = "rfm1";
    g_desc.license = "GPL-3.0-only AND MIT";
    g_desc.flash_size = 1024u * 1024u;
    for (i = 0; i < FM1P_NB; i++)
        g_desc.button_names[i] = g_idle_buttons[i];
    g_desc.panel = &g_idle_panel;
    memset(g_idle_keymap, -1, sizeof g_idle_keymap);
    g_desc.keymap = g_idle_keymap;
    g_desc.options = t_options;
    g_desc.boot_options = t_boot_options;
    g_desc.init = t_init;
    g_desc.tick = t_tick;
    g_desc.frame = t_frame;
    g_desc.idle = t_idle;
    g_desc.audio = t_audio;
    g_desc.midi_in = t_midi_in;
    g_desc.midi_out_take = t_midi_out_take;
    g_desc.dump = t_dump;
    g_desc.stats = t_stats;
    g_desc.ui_info = t_ui_info;
    g_desc.shutdown = t_shutdown;
    g_desc.halted = t_halted;
    g_desc.flash_stage = t_flash_stage;
    g_desc.flash = t_flash;
    g_desc.flash_dirty = t_flash_dirty;
    g_desc.flash_sync = t_flash_sync;
    g_desc.credits = "The .rfm1 engine: wasm3 v0.5.0 (https://github.com/wasm3/wasm3), MIT, Copyright (c) 2019-2021 "
                     "Steven Massey, Volodymyr Shymanskyy. The firmware it runs is the .rfm1 file's own, under its "
                     "own licence (shown when it is loaded).";
}

static void t_options(const char *path, int no_flash, int save, int headless)
{
    uint32_t p = 0;
    if (path && in_mem(g_scr, 1024)) {
        snprintf((char *)mem(NULL) + g_scr, 1024, "%s", path);
        p = g_scr;
    }
    call(F_OPTIONS, p, (uint32_t)no_flash, (uint32_t)save, (uint32_t)headless);
}
static int t_boot_options(int fail, const char *reason, int stage)
{
    uint32_t r = 0;
    if (reason && in_mem(g_scr, 1024)) {
        snprintf((char *)mem(NULL) + g_scr, 1024, "%s", reason);
        r = g_scr;
    }
    return (int)call(F_BOOT_OPTIONS, (uint32_t)fail, r, (uint32_t)stage, 0);
}
static void t_audio(int16_t *out, uint32_t frames)
{
    uint32_t done = 0;
    while (done < frames) {                       /* (the scratch's 4 KiB: 1024 frames at a time) */
        const uint32_t n = frames - done > 1024u ? 1024u : frames - done;
        if (!g_loaded || g_err[0] || !in_mem(g_scr + 4096u, n * 4u)) {
            memset(out + 2u * done, 0, (size_t)(frames - done) * 4u);
            return;
        }
        call(F_AUDIO, g_scr + 4096u, n, 0, 0);
        if (g_err[0]) {
            memset(out + 2u * done, 0, (size_t)(frames - done) * 4u);
            return;
        }
        memcpy(out + 2u * done, mem(NULL) + g_scr + 4096u, (size_t)n * 4u);
        done += n;
    }
}
static int t_midi_out_take(uint32_t *pkt)
{
    if (!call(F_MIDI_OUT_TAKE, g_scr + 1024u, 0, 0, 0))
        return 0;
    *pkt = rd32(g_scr + 1024u);
    return 1;
}
static void t_stats(uint32_t *shed, uint32_t *cpu)
{
    call(F_STATS, g_scr + 1024u, g_scr + 1028u, 0, 0);
    if (shed)
        *shed = rd32(g_scr + 1024u);
    if (cpu)
        *cpu = rd32(g_scr + 1028u);
}
static void t_ui_info(char *buf, uint32_t n)
{
    if (!buf || !n)
        return;
    buf[0] = 0;
    if (g_err[0]) {
        snprintf(buf, n, "rfm1: halted: %s", g_err);
        return;
    }
    if (!g_loaded || !in_mem(g_scr, 1024)) {
        snprintf(buf, n, "rfm1: no file");
        return;
    }
    call(F_UI_INFO, g_scr, n < 1024u ? n : 1024u, 0, 0);
    if (str(g_scr))
        snprintf(buf, n, "%s", (const char *)mem(NULL) + g_scr);
}
static int t_halted(void)
{
    if (g_err[0])
        return 0x100 | (g_exit_code >= 0 ? g_exit_code : 0xFF);
    return g_loaded ? (int)call(F_HALTED, 0, 0, 0, 0) : 0;
}
static int t_flash_stage(const uint8_t *bytes, uint32_t n)
{
    uint32_t at = 0;
    int ok;
    if (!g_loaded)
        return 0;
    if (bytes && n) {
        at = call(F_ALLOC, n, 0, 0, 0);
        if (!at || !in_mem(at, n))
            return 0;
        memcpy(mem(NULL) + at, bytes, n);
    }
    ok = (int)call(F_FLASH_STAGE, at, bytes ? n : 0u, 0, 0);
    if (at)
        call(F_FREE, at, 0, 0, 0);               /* (staged: the cart copied it) */
    return ok;
}
static uint8_t *t_flash(void)
{
    const uint32_t p = call(F_FLASH, 0, 0, 0, 0);
    return p && in_mem(p, g_desc.flash_size) ? mem(NULL) + p : NULL;
}

/* -------------------------------------------------------------------------------------------- the load --- */
static void unload(void)
{
    if (g_rt)
        m3_FreeRuntime(g_rt);
    if (g_env)
        m3_FreeEnvironment(g_env);
    free(g_bytes);
    g_rt = NULL, g_env = NULL, g_bytes = NULL;
    memset(g_fn, 0, sizeof g_fn);
    g_loaded = 0, g_virtual = 0, g_exit_code = -1, g_scr = 0, g_ain = 0;
    g_err[0] = 0, g_fantasy[0] = 0;
    desc_idle();
}

static int fail(const char *fmt, ...)
{
    va_list ap;
    char why[480];
    va_start(ap, fmt);
    vsnprintf(why, sizeof why, fmt, ap);
    va_end(ap);
    unload();
    snprintf(g_info, sizeof g_info, "error=%s", why);
    snprintf(g_err, sizeof g_err, "%s", why);
    fprintf(stderr, "rfm1 engine: %s\n", why);
    return -1;
}

static uint8_t *read_all(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b = NULL;
    long len;
    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (len = ftell(f)) > 0 && len < 64L * 1024 * 1024 && fseek(f, 0, SEEK_SET) == 0) {
        b = (uint8_t *)malloc((size_t)len);
        if (b && fread(b, 1, (size_t)len, f) != (size_t)len) {
            free(b);
            b = NULL;
        }
        *n = (size_t)len;
    }
    fclose(f);
    return b;
}

static int load_file(const char *path)
{
    static const uint8_t magic[8] = {0, 'a', 's', 'm', 1, 0, 0, 0};
    static const struct {
        const char *mod, *name, *sig;
        M3RawCall f;
    } imp[] = {
        {"wasi_snapshot_preview1", "fd_write", "i(iiii)", w_fd_write},
        {"wasi_snapshot_preview1", "fd_read", "i(iiii)", w_ebadf},
        {"wasi_snapshot_preview1", "fd_close", "i(i)", w_ebadf},
        {"wasi_snapshot_preview1", "fd_seek", "i(iIii)", w_ebadf},
        {"wasi_snapshot_preview1", "clock_time_get", "i(iIi)", w_clock_time_get},
        {"wasi_snapshot_preview1", "proc_exit", "v(i)", w_proc_exit},
        {"rfm1_host_1", "fs_request", "i(iiiIii)", w_fs_request},
        {"rfm1_host_1", "fs_poll", "i(i)", w_fs_poll},
        {"rfm1_host_1", "fs_cancel", "v(i)", w_fs_cancel},
        {"rfm1_host_1", "fs_changed", "i()", w_fs_changed},
    };
    size_t n = 0, i;
    uint32_t mlen = 0, desc, memsize = 0, panel, keymap, ver;
    const char *man;
    char id[64] = "", name[256] = "", version[128] = "", authors[256] = "", folders[96] = "", needs[96] = "",
         wants[96] = "";
    IM3Module mod = NULL;
    M3Result r;

    unload();
    g_info[0] = 0;
    g_bytes = read_all(path, &n);
    if (!g_bytes)
        return fail("cannot read %s", path);
    if (n < 8 || memcmp(g_bytes, magic, 8))
        return fail("%s: not a WebAssembly module", path);
    man = (const char *)custom_section(g_bytes, n, "rfm1", &mlen);
    if (!man)
        return fail("%s: no rfm1 section (not an .rfm1)", path);
    json_get_str(man, mlen, "id", id, sizeof id);
    json_get_str(man, mlen, "name", name, sizeof name);
    json_get_str(man, mlen, "version", version, sizeof version);
    g_virtual = manifest_true(man, mlen, "virtual");
    {   /* the capabilities the engine knows, as the manifest lists them */
        static const char *const CAPS[] = {"fs1", "ain1", "aout1", "cpu2", "rd1", "tk1", "ep1"};
        for (i = 0; i < sizeof CAPS / sizeof CAPS[0]; i++) {
            char *dst = manifest_lists(man, mlen, "needs", CAPS[i]) ? needs
                        : manifest_lists(man, mlen, "wants", CAPS[i]) ? wants : NULL;
            if (dst)
                snprintf(dst + strlen(dst), 96 - strlen(dst), "%s%s", *dst ? "," : "", CAPS[i]);
        }
    }
    {   /* "folders": {"audio": "r", "data": "rw"} -> "audio:r,data:rw" */
        const char *f = strstr(man, "\"folders\"");
        const char *fe = f ? memchr(f, '}', mlen - (size_t)(f - man)) : NULL;
        static const char *const AREA[3] = {"audio", "code", "data"};
        int a;
        if (f && fe && f < man + mlen)
            for (a = 0; a < 3; a++) {
                char acc[8] = "";
                if (json_get_str(f, (size_t)(fe - f), AREA[a], acc, sizeof acc) && acc[0])
                    snprintf(folders + strlen(folders), sizeof folders - strlen(folders), "%s%s:%s",
                             folders[0] ? "," : "", AREA[a], acc);
            }
    }
    {   /* the first author, for a card */
        const char *a = strstr(man, "\"authors\"");
        const char *q = a ? memchr(a, '[', mlen - (size_t)(a - man)) : NULL;
        if (q && (q = memchr(q, '"', mlen - (size_t)(q - man))) != NULL) {
            size_t k = 0;
            for (q++; q < man + mlen && *q != '"' && k + 1 < sizeof authors; q++)
                authors[k++] = *q;
            authors[k] = 0;
        }
    }

    g_env = m3_NewEnvironment();
    g_rt = g_env ? m3_NewRuntime(g_env, 1024 * 1024, NULL) : NULL;
    if (!g_env || !g_rt)
        return fail("wasm3: no memory");
    r = m3_ParseModule(g_env, &mod, g_bytes, (uint32_t)n);
    if (r)
        return fail("%s: parse: %s", path, r);
    r = m3_LoadModule(g_rt, mod);
    if (r) {
        m3_FreeModule(mod);
        return fail("%s: load: %s (its memory: more than this machine can give?)", path, r);
    }
    for (i = 0; i < sizeof imp / sizeof imp[0]; i++) {
        r = m3_LinkRawFunction(mod, imp[i].mod, imp[i].name, imp[i].sig, imp[i].f);
        if (r && r != m3Err_functionLookupFailed)
            return fail("%s: import %s.%s: %s", path, imp[i].mod, imp[i].name, r);
    }
    r = m3_CompileModule(mod);
    if (r)
        return fail("%s: compile: %s", path, r);
    for (i = 0; i < F_N; i++) {
        r = m3_FindFunction(&g_fn[i], g_rt, FN[i].name);
        if (r) {
            g_fn[i] = NULL;
            if (FN[i].optional)
                continue;
            return fail("%s: no export %s", path, FN[i].name);
        }
        if (m3_GetArgCount(g_fn[i]) != FN[i].nargs || m3_GetRetCount(g_fn[i]) != FN[i].nret)
            return fail("%s: export %s has the wrong signature", path, FN[i].name);
    }
    g_loaded = 1;
    mem(&memsize);
    call(F_INITIALIZE, 0, 0, 0, 0);
    ver = call(F_VERSION, 0, 0, 0, 0);
    if (g_err[0] || ver != 1)
        return fail("%s: rfm1_version() = %u%s%s", path, ver, g_err[0] ? ": " : "", g_err);
    desc = call(F_GET, FM1CORE_ABI, 0, 0, 0);
    if (!desc || g_err[0] || !in_mem(desc, sizeof(core_w32)))
        return fail("%s: rfm1_get(%u) gave no descriptor (another ABI)", path, FM1CORE_ABI);
    for (i = 0; i <= (size_t)NLAYOUT; i++) {
        const int32_t v = (int32_t)call(F_LAYOUT, (uint32_t)i, 0, 0, 0);
        if (v != (i < (size_t)NLAYOUT ? LAYOUT[i] : -1))
            return fail("%s: rfm1_layout(%u) = %d: another panel or descriptor layout", path, (unsigned)i, v);
    }
#define D(field) (desc + (uint32_t)offsetof(core_w32, field))
    panel = rd32(D(panel));
    keymap = rd32(D(keymap));
    if (!in_mem(panel, sizeof(fm1panel_t)) || !in_mem(keymap, 6 * FM1P_NCOL))
        return fail("%s: the descriptor's panel or keymap is outside memory", path);
    g_scr = call(F_ALLOC, 8192, 0, 0, 0);
    g_ain = g_fn[F_AUDIO_IN] ? call(F_ALLOC, FM1P_BLOCK * 4u, 0, 0, 0) : 0;
    if (!in_mem(g_scr, 8192) || (g_fn[F_AUDIO_IN] && !in_mem(g_ain, FM1P_BLOCK * 4u)))
        return fail("%s: rfm1_alloc refused the engine's buffers", path);
    /* the descriptor: the engine's identity, the cart's panel, buttons, flash and credits */
    g_desc.flash_size = rd32(D(flash_size));
    for (i = 0; i < FM1P_NB; i++) {
        const char *b = str(rd32(D(button_names) + 4u * (uint32_t)i));
        g_desc.button_names[i] = b ? b : g_idle_buttons[i];
    }
    g_desc.panel = (fm1panel_t *)(mem(NULL) + panel);
    g_desc.keymap = (const int8_t *)(mem(NULL) + keymap);
    if (str(rd32(D(credits))))
        g_desc.credits = str(rd32(D(credits)));
    if (!id[0])
        snprintf(id, sizeof id, "%s", str(rd32(D(id))) ? str(rd32(D(id))) : "cart");
    if (!name[0])
        snprintf(name, sizeof name, "%s", str(rd32(D(name))) ? str(rd32(D(name))) : id);
    if (!version[0])
        snprintf(version, sizeof version, "%s", str(rd32(D(version))) ? str(rd32(D(version))) : "");
#undef D
    rfm1_fs_cart(id, folders[0] ? folders : "audio:r,code:r,data:rw");
    snprintf(g_fantasy, sizeof g_fantasy, "needs=%s;wants=%s;folders=%s", needs, wants, folders);
    snprintf(g_info, sizeof g_info,
             "id=%s;name=%s;version=%s;virtual=%d;needs=%s;wants=%s;folders=%s;authors=%s;memory=%u;flash=%u", id,
             name, version, g_virtual, needs, wants, folders, authors, memsize >> 20, g_desc.flash_size);
    return 1;
}

/* --------------------------------------------------------------------------------- the module's symbols --- */
FM1CORE_EXPORT const fm1core_t *fm1core_get(uint32_t abi_version)
{
    if (!g_desc.id)
        desc_idle();
    if (abi_version != FM1CORE_ABI)
        return NULL;
    if (!g_loaded && !g_tried_env) {              /* (the tests' shortcut) */
        const char *f = getenv("FM1_RFM1_FILE");
        g_tried_env = 1;
        if (f && *f)
            load_file(f);
    }
    return &g_desc;
}

FM1CORE_EXPORT int fm1core_boot_option(const char *key, const char *value)
{
    if (!key)
        return 0;
    if (!strcmp(key, "file"))
        return value && *value && load_file(value) == 1 ? 1 : -1;
    return 0;
}

FM1CORE_EXPORT const char *fm1core_rfm1_info(void) { return g_info; }

FM1CORE_EXPORT const char *fm1core_fantasy(void) { return g_loaded && g_virtual ? g_fantasy : NULL; }

FM1CORE_EXPORT uint32_t fm1core_labels_epoch(void) { return g_fn[F_LABELS_EPOCH] ? call(F_LABELS_EPOCH, 0, 0, 0, 0) : 0; }
FM1CORE_EXPORT const char *fm1core_label(int32_t which)
{
    return g_fn[F_LABEL] ? str(call(F_LABEL, (uint32_t)which, 0, 0, 0)) : NULL;
}

FM1CORE_EXPORT void fm1core_audio_in(const int16_t *stereo, uint32_t frames)
{
    if (!stereo || !frames || !g_fn[F_AUDIO_IN] || !in_mem(g_ain, FM1P_BLOCK * 4u))
        return;
    if (frames > FM1P_BLOCK)
        frames = FM1P_BLOCK;
    memcpy(mem(NULL) + g_ain, stereo, (size_t)frames * 4u);
    call(F_AUDIO_IN, g_ain, frames, 0, 0);
}
FM1CORE_EXPORT void fm1core_audio_in_info(uint32_t state, uint32_t latency_frames)
{
    if (g_fn[F_AUDIO_IN_INFO])
        call(F_AUDIO_IN_INFO, state, latency_frames, 0, 0);
}
