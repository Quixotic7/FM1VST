/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM1-GM core: FM1-GM (https://github.com/jartificer/fm1-gm, the pinned, unmodified submodule cores/fm1-gm), a
 * General MIDI sound module and 16-track sequencer on Felucca's platform (by way of X0X and FoMni), built as one unit
 * with the plat glue (core-glue/plat/README.md). The include list follows the device's unity build
 * (firmware/src/main.c) with the hardware left out, as the firmware's own browser build (host/gm_web.c) does:
 * libc.c's string helpers, gfx.c, plat.h, Felucca's storage.c (on the NOR image: the settings, the panel and the
 * song store), the app's header, the panel calibration (panel.c), the device's plat.h implementation (plat_fm1.c,
 * with plat_store.c), the settings and song slots (settings.c), the UI (ui.c) and the link to the web song editor
 * (link.c). main_fm1.c (the boot, the audio interrupt, the main loop) is the hardware's: plat_glue.h redoes it, and
 * the hooks below hold its statements (the boot's order, the render with MASTER). The GM engine and the sequencer
 * (dsp/gm.c, dsp/seq.c) are their own units, as tools/build.py builds them (fm1gm_*.c: -O2, no fused multiply-add).
 * FM1-TRAX's glue (core_trax.c) is the model: TRAX is the same author's later fork of this platform.
 *
 * THE EDITOR: the web song editor (web/editor.html, web/fm1link.js) lists, reads, writes and deletes the songs over
 * SysEx, F0 7D 46 44 cmd .. F7 (link.c's header comment). main_fm1.c's loop runs link_service, then ota_service,
 * each pass; here the same, on the glue's transport (plat_sx.h). The update itself never runs (the update key
 * F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken: plat_sx.h).
 *
 * Left out: USB audio (uac_tap), the TRS jack, the splash (its 400 ms), the render's load guard (gm_load / gm_shed:
 * simulated time measures no load), the battery (plat_battery: none, as before a reading), SAFE MODE.
 *
 * The release's package (fm1gm.fwsc, built by the workflow's plain ./build.sh, web/build.txt: REV 158) is identity
 * FM-1_600 with no --release version: OM_VERSION is the hub's version here (core_fm1gm.cmake), OM_REV the release's
 * build number. */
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
#define OM_REV "158"                      /* the release package's build number (web/build.txt: REV 158) */
#define FELUCCA_ID "FM-1_600"             /* the package identity: the release's (main.c, tools/build.py PRODUCT) */
#define FM1CORE_PL_SX 1                   /* the editor's link and the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (the device's .pool / .noinit sections: as the browser build) */
/* libc.c: the freestanding device's memset / memcpy / memcmp under other names (the host's are used), then its
 * string helpers as the UI calls them */
#define memset fm1core_fm1gm_memset
#define memcpy fm1core_fm1gm_memcpy
#define memcmp fm1core_fm1gm_memcmp
#include "libc.c"
#undef memset
#undef memcpy
#undef memcmp
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
static void audio_silence(void) {}        /* (main_fm1.c: an erase silences the DMA buffer: fm1nor_stall_take) */
#include "storage.c"
#include "app/app.h"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/settings.c"
#include "app/ui.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* ota.c on the glue's transport (common/sysex_ota.h): the M-UPGRADE identity answered, its flash hooks refuse; then
 * link.c on the same three calls main.c gives it (usb.c's SysEx frame, ota_wire_send) */
#define FM1SX_OTA_C "../../cores/fm1-gm/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int link_rx(const uint8_t **p, uint32_t *n) { return ota_frame_get(p, n); }   /* usb.c's SysEx frame */
static void link_rx_done(void) { ota_frame_done(); }
static int link_tx(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
#include "app/link.c"
static int fm1core_fm1gm_sx_accept(const uint8_t *f, uint32_t n)   /* the editor's 7D 46 44, the M-UPGRADE 00 32 */
{
    return fm1sx_is_mupg(f, n) || fm1core_pl_sx_is(f, n, 0x46u, 0x44u);
}
static void fm1core_fm1gm_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    link_service();                       /* the songs over SysEx (the web song editor) */
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_fm1gm_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_fm1gm_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "FM1-GM"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main, after panel_init and led_pos_init */
{
    seq_init();                           /* the engine and a default song */
    settings_load();                      /* defaults when nothing (or another format) is saved */
    song_boot_load();                     /* the song last used, before the audio runs */
}
static void fm1core_pl_ui_start(void) { ui_init(); }   /* (main_fm1.c: the splash stays until ui_init draws) */
/* main_fm1.c render_block: one 256-frame part, the sequencer and the engine with the MASTER (Q12) */
static void fm1core_pl_render(int32_t *lr, uint32_t n) { seq_render(lr, n, master_q12); }
static void fm1core_pl_master(int32_t knob)
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_q12 = (k10 * k10) >> 8;        /* 0 .. ~4096 */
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
/* ui.c's autosave (the settings, once quiet and stopped) without its wait; a song is written when SAVE (or the
 * editor) asks */
static int fm1core_pl_sync(void)
{
    if (!ui.set_dirty)
        return 1;
    if (seq_playing)
        return 0;                         /* (autosave waits for the stop) */
    if (settings_save() == 0)
        ui.set_dirty = 0;
    return !ui.set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u playing %u rec %u tick %u set_dirty %u song_dirty %u", (unsigned)ui.view,
             (unsigned)seq_playing, (unsigned)seq_rec, (unsigned)seq_tick, (unsigned)ui.set_dirty,
             (unsigned)ui_song_dirty());
}

#include "plat_glue.h"
#include "exit_end.h"
