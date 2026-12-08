/* SPDX-License-Identifier: GPL-3.0-only */
/* The FuMi-1 core: FuMi-1 (https://github.com/cartesive/fumi-1, the pinned, unmodified submodule cores/fumi-1; a
 * shigin conductor after the Suiko ST-50, on FoMni) built as one unit with the plat glue (core-glue/plat/README.md).
 * ZEN-1's glue (core_zen1.c, ZEN-1 being a fork of FuMi-1) is the model. The include list follows the device's unity
 * build (firmware/src/main.c) with the hardware left out, as the firmware's own host simulator (host/fumi_host.c)
 * does: gfx.c, the kanji (fumi_kanji.h), plat.h, Felucca's storage.c (on the NOR image: the project, the panel
 * calibration, 1.1's looper object at 0xD6000 / 0xD9000), the app's header, the panel calibration (panel.c), the
 * device's plat.h implementation (plat_fm1.c), the project and the UI. No screen reader (FuMi-1 has none). The
 * instrument (dsp/fumi.c, with the FM engine, the patches, the tunings, the looper and the reverb it includes) is its
 * own unit (fumi_fumi.c), as tools/build.py builds it (O2_UNITS).
 *
 * Left out: USB audio (uac_tap), the TRS jack, the splash (its 400 ms), SAFE MODE.
 *
 * Its version: tools/build.py --release 1.1.1: identity FM-1_7010101 (the hub's package), version "1.1.1 BETA" (FM_VERSION:
 * build.py appends BETA to every release's version string). */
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
#define FM_HOST 1                         /* (dsp/fumi.c FM_POOL, as host/fumi_host.c) */
#define FM_VERSION FM1CORE_VERSION " BETA"   /* build.py --release: X.Y.Z + " BETA" */
#define FELUCCA_ID "FM-1_7010101"         /* the package identity: build.py --release 1.1.1 (FM-1_7 01 01 01) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator) */
#include "gfx.c"
#include "app/fumi_kanji.h"               /* (main.c: after gfx.c, before plat.h) */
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
 * ota_service (the firmware's ota.c, through common/sysex_ota.h). The update key F0 22 24 35 7F F7 and UBOOT's
 * F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the installer times out), nothing is written,
 * the core runs on. */
#define FM1SX_OTA_C "../../cores/fumi-1/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_fumi_sx_accept(const uint8_t *f, uint32_t n) { return fm1sx_is_mupg(f, n); }
static void fm1core_fumi_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_fumi_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_fumi_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "FuMi-1"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main */
{
    fm_init();
    project_load();                       /* defaults when nothing (or another format) is saved */
    project_apply();
    loop_load();                          /* the loop as it was stopped last time (1.1.0), before the audio runs */
}
static void fm1core_pl_ui_start(void) { ui_init(); }   /* (ui_init clears the screen to K_BG) */
static void fm1core_pl_render(int32_t *lr, uint32_t n) { fm_render(lr, n, master_q12); }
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
/* the lazy save now (ui.c autosave: a few seconds after a change, nothing sounding, nothing touched: the loop, once
 * stopped and changed, then the setup); while voices sound or the loop runs the device never erases: deferred */
static int fm1core_pl_sync(void)
{
    const int loop_due = fm_loop_gen != ui.loop_gen;
    if (!ui.dirty && !loop_due)
        return 1;
    if (fm_nvoices || (fm_loop_state != LP_IDLE && fm_loop_state != LP_STOP))
        return 0;
    if (loop_due) {
        uint32_t g;
        if (loop_save(&g) == 0)
            ui.loop_gen = g;
    }
    if (ui.dirty && project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = plat_ms();
    }
    return !ui.dirty && fm_loop_gen == ui.loop_gen;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u voices %u loop %u layers %u dirty %u", (unsigned)ui.view, (unsigned)fm_nvoices,
             (unsigned)fm_loop_state, (unsigned)fm_loop_layers, (unsigned)ui.dirty);
}

#include "plat_glue.h"
#include "exit_end.h"
