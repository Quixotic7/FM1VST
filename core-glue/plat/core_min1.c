/* SPDX-License-Identifier: GPL-3.0-only */
/* The MIN-1 core: MIN-1 0.2.2 by Reytian (https://github.com/Reytian/fm1-min1, the pinned, unmodified submodule
 * cores/fm1-min1 at tag v0.2.2 = 85c26d3; built on AMB-1 at d4a211c, on the plat layout) built as one unit with the
 * plat glue (core-glue/plat/README.md), from HYP-1's glue (an AMB-1 fork of the same layout). The include list follows
 * the device's unity build (firmware/src/main.c) with the hardware left out, as the firmware's own host simulator
 * (host/min_host.c) does: gfx.c, plat.h, Felucca's storage.c (on the NOR image: the project, the panel calibration
 * and MIN-1's eight songs from 0x97000), the app's header, the panel calibration (panel.c), the device's plat.h
 * implementation (plat_fm1.c), the project and the UI (no screen reader: MIN-1 has none). The instrument (dsp/min.c)
 * is its own unit (min1_min.c).
 * Not carried: the overload guard's load report (main_fm1.c render_block: en_load after each half, measured on the
 * device's timer; in simulated time there is no load to measure, so the guard never engages), the boot card (the
 * paper with "MIN-1" drawn by main_fm1.c before ui_init clears it), SAFE MODE, the crash report, USB audio, TRS.
 * Its version is a build-time define (EN_VERSION, "DEV" by default): the glue's VERSION (core_min1.cmake). */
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

#define EN_HOST 1                         /* the device's .pool section off (plat.h EN_POOL) */
#define EN_VERSION FM1CORE_VERSION
#define FELUCCA_ID "FM-1_5000202"         /* the package identity: build.py --release 0.2.2 (FM-1_5 00 02 02), the hub's */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
#include "storage.c"
#include "app/app.h"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/project.c"
#include "app/ui.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer (the hub's, fm1ota-style) finds the unit by the M-UPGRADE identity: main_fm1.c's loop runs
 * ota_service (the firmware's ota.c, through common/sysex_ota.h). The update key
 * F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the installer
 * times out), nothing is written, the core runs on. */
#define FM1SX_OTA_C "../../cores/fm1-min1/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_min1_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n);
}
static void fm1core_min1_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_min1_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_min1_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "MIN-1"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main */
{
    en_init();
    project_load();                       /* defaults when nothing (or another format) is saved */
    project_apply();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();                            /* (it starts playing: en_play(1)) */
}
static void fm1core_pl_render(int32_t *lr, uint32_t n) { en_render(lr, n, master_q12); }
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
/* the lazy save now: ui.c autosave's saves (the pieces, then the song in memory to its slot) without its wait for a
 * stop and 4 s of quiet (on the device a flash erase silences the audio; here it does not) */
static int fm1core_pl_sync(void)
{
    if (!ui.dirty)
        return 1;
    if (project_save() == 0 && (!ui.song_dirty || ui.blob_slot < 0 || song_save(ui.blob_slot) == 0)) {
        ui.dirty = 0;
        ui.song_dirty = 0;
        ui.saved_t = plat_ms();
    }
    return !ui.dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "playing %u song %u voices %u dirty %u", (unsigned)en_playing, (unsigned)en_song_state,
             (unsigned)en_voices, (unsigned)ui.dirty);
}

#include "plat_glue.h"
#include "exit_end.h"
