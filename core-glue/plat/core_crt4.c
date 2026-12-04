/* SPDX-License-Identifier: GPL-3.0-only */
/* The CRT-4 core: CRT-4 1.0.0 by devrvega (https://github.com/devrvega/CRT-4, the pinned, unmodified submodule
 * cores/CRT-4 at tag v1.0.0 = 661fc79: GPL-3.0-only, on LCD-4, IND-1 and the AMB-1 from before fm1-base, so on the
 * plat layout) built as one unit with the plat glue (core-glue/plat/README.md), after core_nachtfahrt.c (the nearest
 * plat_fm1.c). The include list follows the device's unity build (firmware/src/main.c) with the hardware left out, as
 * the firmware's own host simulator (host/crt4_host.c) does: gfx.c, plat.h, Felucca's storage.c (on the NOR image),
 * the app's header, the panel calibration (panel.c), the device's plat.h implementation (plat_fm1.c), the project (one
 * song a console) and the UI (with scenes.c and scenes3d.c). No screen reader (CRT-4 has none). The instrument
 * (dsp/crt4.c, with the nine consoles' engines and the sample bank) is its own unit (crt4_crt4.c). Its version is a
 * build-time define (EN_VERSION, "DEV" by default): the glue's VERSION (core_crt4.cmake).
 * en_time (the engine's clock, which the device sets after en_init) stays unset, as in the firmware's host simulator
 * and browser emulator: it only times the render for the voice governor and the load readout, and simulated time stands
 * still inside a render. So the governor never takes voices away.
 * Left out, as in every plat core: USB audio (EN_UAC), the TRS jack (EN_TRS), the splash (the console's own power-on
 * screen, scene_boot, is drawn), and the developer's SysEx (dev_sysex, 7D 43 34: the audio load and the store). */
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
#define FELUCCA_ID "FM-1_2010000"         /* the package identity: build.py --release 1.0.0 (FM-1_2 01 00 00) */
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
#define FM1SX_OTA_C "../../cores/CRT-4/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_crt4_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n);
}
static void fm1core_crt4_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key: not taken) */
{
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_crt4_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_crt4_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "CRT-4"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main */
{
    project_load();                       /* the console's demo when nothing (or another format) is saved */
    en_init();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();                            /* (the console's power-on screen) */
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
/* the lazy save now: ui.c's autosave (stopped and quiet: an erase silences the sound) without its 4 s wait; while it
 * plays or sounds: deferred */
static int fm1core_pl_sync(void)
{
    int t;
    if (!ui_dirty())
        return 1;
    if (en_playing)
        return 0;
    for (t = 0; t < EN_NTRACK; t++)
        if (en_level[t] > 0.01f)
            return 0;
    project_save();
    return !ui_dirty();
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "con %u view %u playing %u dirty %u", (unsigned)en_con, (unsigned)ui.view, (unsigned)en_playing,
             (unsigned)(ui_dirty() != 0));
}

#include "plat_glue.h"
#include "exit_end.h"
