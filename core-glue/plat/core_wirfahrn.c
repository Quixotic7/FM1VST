/* SPDX-License-Identifier: GPL-3.0-only */
/* The Wirfahrn core: Wirfahrn 1.0.2 by LordAskaron (alb:bis) (https://github.com/alb-bis/Wirfahrn, the pinned,
 * unmodified submodule cores/Wirfahrn at tag v1.0.2 = de8af85; a fork of NACHTFAHRT by Cranky Man, itself a fork of
 * DUB-1 and of AMB-1 from before AMB moved onto fm1-base, so on the plat layout) built as one unit with the plat glue
 * (core-glue/plat/README.md), from NACHTFAHRT's glue: its platform files are NACHTFAHRT 1.0.2's (main.c,
 * main_fm1.c, panel.c, plat_fm1.c unchanged; storage.c, plat.h, app.h, project.c, ui.c and the instrument its own).
 * The include list follows the device's unity build (firmware/src/main.c) with the hardware left out, as the
 * firmware's own host simulator (host/amb_host.c) does: gfx.c, plat.h, Felucca's storage.c (on the NOR image), the
 * app's header, the screen reader (announce.c, nobody listening), the panel calibration (panel.c), the device's
 * plat.h implementation (plat_fm1.c), the project and the UI. The instrument (dsp/amb.c, with seq.c, fm.c, the SEA
 * table and the piano it includes) is its own unit (wirfahrn_amb.c). Its version is a build-time define (EN_VERSION,
 * "DEV" by default): the glue's VERSION (core_wirfahrn.cmake). Left out, as in every plat core: USB audio (EN_UAC),
 * the TRS jack (EN_TRS), the splash. */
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
#define FELUCCA_ID "FM-1_719010002"       /* the package identity: build.py --release 1.0.2 (FM-1_719 01 00 02) */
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
#define ANN_NAME "NACHTFAHRT " EN_VERSION /* (main.c's, unchanged in the fork) */
#include "ann_words.h"                    /* the words file's link (tools/gen_words.py, from firmware/words.tsv) */
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "app/panel.c"
/* plat_fm1.c's plat.h implementation needs nothing from the ADC (main_fm1.c reads MASTER and the battery: the ABI
 * gives the pot, the battery stays unread, -1: none drawn, as with the host simulator's AMB_BATT unset) */
#include "app/plat_fm1.c"
#include "app/project.c"
#include "app/ui.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer (the hub's, fm1ota-style) finds the unit by the M-UPGRADE identity: main_fm1.c's loop runs
 * the screen reader's frame, then ota_service (the firmware's ota.c, through common/sysex_ota.h). The update key
 * F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the installer
 * times out), nothing is written, the core runs on. */
#define FM1SX_OTA_C "../../cores/Wirfahrn/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_wirfahrn_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n);
}
static void fm1core_wirfahrn_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key: not taken) */
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) && ann_frame(p, n, fm1_ms))   /* a screen reader's, before the updater */
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_wirfahrn_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_wirfahrn_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "Wirfahrn"
/* the live knob labels and readouts (common/rd_cols.h): the knob row as app/ui.c draw_knobs draws it (VIEW_KNOB[ui.view],
 * its KNOB_LABEL, knob_text without a leading plus, as drawn); REC held (the effects' grid over the whole screen): not
 * given; no knob there "" */
#include "rd_cols.h"
static void fm1core_wirfahrn_rd(void)
{
    int i;
    rdc_begin();
    if (grid_up())
        return;
    for (i = 0; i < 4; i++) {
        const int k = VIEW_KNOB[ui.view][i];
        char t[24];
        t[0] = 0;
        if (k != K_NONE)
            knob_text(k, t);
        rdc_col((uint32_t)i, k == K_NONE ? "" : KNOB_LABEL[ui.view][i], t + (t[0] == '+'));
    }
}
#define FM1CORE_PL_UI_FRAME() (ui_frame(), fm1core_wirfahrn_rd())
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
    ui_init();                            /* (it plays from the start: en_play(1)) */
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
/* the lazy save now. ui.c's autosave never writes while the music plays, and it plays from power-on to the user's
 * PLAY: flash_sync does what SAVE does (written at once), as Penumbra's */
static int fm1core_pl_sync(void)
{
    if (!ui.dirty)
        return 1;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = fm1_ms;
    }
    return !ui.dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u playing %u dirty %u", (unsigned)ui.view, (unsigned)en_playing, (unsigned)ui.dirty);
}

#include "plat_glue.h"
#include "exit_end.h"
