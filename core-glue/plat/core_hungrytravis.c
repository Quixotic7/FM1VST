/* SPDX-License-Identifier: GPL-3.0-only */
/* The Hungry Travis core: Hungry Travis (https://github.com/adamcharleswilsonmusic-code/Hungry-Travis, the pinned,
 * unmodified submodule cores/Hungry-Travis, its firmware in fm1/), Trust This Mechanism's spoon-feeding balance game,
 * built as one unit with the plat glue (core-glue/plat/README.md). It is a fork of the same author's Fart Machine One
 * (a FoMni fork): its platform files are Fart Machine One 1.1.0's (storage.c, ota.c, usb.c, panel.c, plat_fm1.c,
 * project.c: the same bytes), gfx.c draws into two full-screen canvases, ui.c is the game (the face, the spoon, the
 * feeding, the rewards) and dsp/omni.c its sound (the ambient melody and the thirteen voice clips). So this unit is
 * core_fartmachine.c's: the include list of the device's unity build (fm1/firmware/src/main.c) with the hardware
 * left out, gfx.c, plat.h, storage.c (on the NOR image: only the panel calibration), the app's header, panel.c,
 * plat_fm1.c, project.c and ui.c; the sound is its own unit (hungrytravis_omni.c), as build.py's O2_UNITS.
 * What main.c adds to Fart Machine One's is the live view's bridge (app/capture_fm1.h: CC 119 on channel 16 leases
 * state snapshots, F0 7D 48 54 .., for the author's local viewer; CC 118 = 1 one diagnostics frame, F0 7D 44 43 ..):
 * compiled in unchanged, capture_poll at its place in main_fm1.c's loop (before the update's service) and
 * capture_tx_poll each device ms (the 2 kHz timer's, after usb_poll), on the HAL half's USB rings.
 * The identity FM-1_797 is the release's (tools/build.py PRODUCT, a build without --release: OM_VERSION unset, the
 * firmware's own default). */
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

#define OM_HOST 1                         /* the device's .pool section off (plat.h OM_POOL, gfx.c's canvases) */
#define FELUCCA_ID "FM-1_797"             /* the package identity: tools/build.py PRODUCT */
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

/* ---------------------------------------------------------------- the live view's bridge (main.c) --- */
/* capture_fm1.h reads usb.c's state by its names: the bus up (usb.config), no update pending (ota_req / uboot_req:
 * never taken here), no SysEx frame in or out (sx_ready / sx_busy: the managers' frame waiting, or a reply still
 * leaving), and writes the out ring (midi_out_q, mo_w / mo_r) as usb.c's ep1_tx sends it */
static struct {
    uint8_t config, ota_req, uboot_req;
} fm1core_ht_usb = {1, 0, 0};
#define usb fm1core_ht_usb
#define sx_ready (fm1core_pl_sxi.ready)
#define sx_busy (fm1sx_out_queued(&fm1core_pl_sxo) != 0u)
#define midi_out_q fm1core_pl_mo_q
#include "app/capture_fm1.h"
#undef usb
#undef sx_ready
#undef sx_busy
#undef midi_out_q

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer (the hub's, fm1ota-style) finds the unit by the M-UPGRADE identity: main_fm1.c's loop runs
 * ota_service (the firmware's ota.c, through common/sysex_ota.h). The update key F0 22 24 35 7F F7 and UBOOT's
 * F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the installer times out), nothing is
 * written, the core runs on. */
#define FM1SX_OTA_C "../../cores/Hungry-Travis/fm1/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_ht_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n);
}
static void fm1core_ht_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    capture_poll();                       /* the live view's lease (CC 119 / 118 on channel 16) */
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_ht_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_ht_sx_service()
#define FM1CORE_PL_TICK_HOOK() capture_tx_poll()   /* (isr_timer5: after usb_poll) */

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "Hungry Travis"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main */
{
    om_init();
    project_load();                       /* defaults when nothing (or another format) is saved */
    project_apply();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n) { om_render(lr, n, master_q12); }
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
static int fm1core_pl_sync(void) { return 1; }   /* (the game saves nothing: "No save writes", ui.c) */
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "feed state %d, %s, %s, frames %u", (int)ht_feed.state, ht_test_mode ? "spoon game" : "face study",
             ht_motion ? "running" : "paused", (unsigned)ht_render_frames);
}

#include "plat_glue.h"
#include "exit_end.h"
