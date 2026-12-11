/* SPDX-License-Identifier: GPL-3.0-only */
/* The AISLING core: AISLING 1.9 by Stephen Cummins (https://github.com/stephencummins/fm1-aisling, the pinned,
 * unmodified submodule cores/fm1-aisling at tag v1.9 = c797cc9; a fork of NACHTFAHRT, itself of DUB-1 and AMB-1, so
 * on the plat layout as FoMni) built as one unit with the plat glue (core-glue/plat/README.md), from NACHTFAHRT's
 * glue. The include list follows the device's unity build (firmware/src/main.c) with the hardware left out, as the
 * firmware's own host simulator (host/amb_host.c) does: gfx.c, plat.h, Felucca's storage.c (on the NOR image), the
 * app's header, the screen reader (announce.c), the panel calibration (panel.c), the device's plat.h implementation
 * (plat_fm1.c), the project (with the sound pack, OBJ_PACK / OBJ_PROJ_B) and the UI, which includes the USB link
 * (app/link.c: the web editor) and RUN4 CTL (app/run4.c). The instrument (dsp/amb.c with seq.c) is its own unit
 * (aisling_amb.c), the RUN4 CTL SDK's two files theirs (aisling_run4ctl.c, aisling_r4p.c). Its version is a
 * build-time define (EN_VERSION, the release's "1.9"): the glue's VERSION (core_aisling.cmake). Left out, as in
 * every plat core: USB audio (EN_UAC: en_usb_out stays 0), the TRS jack (EN_TRS), the launch animation. */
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
#define FELUCCA_ID "FM-1_353010900"       /* the package identity: build.py --release 1.9 (FM-1_353 01 09 00) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity, the editor's link (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
#include "storage.c"
#include "app/app.h"
#define ANN_NAME "AISLING " EN_VERSION    /* (main.c's) */
#include "ann_words.h"                    /* the words file's link (tools/gen_words.py, from firmware/words.tsv) */
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    return fm1core_pl_sx_send(p, n);
}
static int link_wire_send(const uint8_t *p, uint32_t n) { return ann_wire_send(p, n); }   /* the USB link's (app/link.c) */
/* (RUN4 CTL, app/run4.c, as main.c) a whole frame or nothing, never waiting: 1 sent. A note (one USB-MIDI packet) goes
 * in the SysEx ring too, behind any frame */
static int run4_wire_send(const uint8_t *p, uint32_t n) { return ann_wire_send(p, n) == 0; }
static int run4_usb_up(void) { return usb.config && !usb.suspended; }
static int run4_pkt_send(uint32_t pkt)
{
    if (!run4_usb_up() || fm1sx_out_queued(&fm1core_pl_sxo) >= FM1SX_OUT_PKTS)
        return 0;
    fm1core_pl_sxo.q[fm1core_pl_sxo.w % FM1SX_OUT_PKTS] = pkt;
    fm1core_pl_sxo.w++;
    return 1;
}
static int run4_frame_take(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void run4_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "app/panel.c"
/* plat_fm1.c's plat.h implementation: the screen's sleep (plat_screen) sends the panel's own DISPOFF / SLPIN, SLPOUT /
 * DISPON; ui.c has filled the screen black before it sleeps and draws it whole when it wakes, so the commands are
 * nothing here. The battery stays unread (-1: none drawn, as with the host simulator's AMB_BATT unset) */
static void lcd_cmd(uint8_t c) { (void)c; }
#include "app/plat_fm1.c"
#include "app/project.c"
#include "app/ui.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c's loop runs run4_pump (the screen reader's frame, the editor's link, RUN4's), then ota_service (the
 * firmware's ota.c, through common/sysex_ota.h: the installer's M-UPGRADE identity). The flash's JEDEC and unique IDs
 * (main.c's, for the identity queries 01 and 02) are given as ota.c's "not read" (0). The update key F0 22 24 35 7F F7
 * and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the installer times out), nothing
 * is written, the core runs on. */
static const uint8_t fm1core_aisling_uid[8];
#define OTA_FLASH_ID() 0u
#define OTA_UNIQUE_ID() fm1core_aisling_uid
#define FM1SX_OTA_TRANSPORT_DONE
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1sx_send(&fm1core_pl_sxo, p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#define FM1SX_OTA_C "../../cores/fm1-aisling/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
static int fm1core_aisling_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x41u, 0x4Cu) /* the link */
           || fm1core_pl_sx_is(f, n, 0x52u, 0x34u);                                                 /* RUN4 */
}
static void fm1core_aisling_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key: not taken) */
{
    run4_pump();                          /* the screen reader's, the editor's, RUN4's, before the updater looks */
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_aisling_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_aisling_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "AISLING"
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
    ui_init();                            /* (it plays from the start: en_play(1)) */
}
/* main_fm1.c render_block: MASTER, then the sleep fade (ui_gain_q12) and a CC 7's volume (ui_vol_q12) */
static void fm1core_pl_render(int32_t *lr, uint32_t n)
{
    en_render(lr, n, (master_q12 * ui_gain_q12 >> 12) * ui_vol_q12 >> 12);
}
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: the knob's 10 bits through master.h's cube */
{
    const uint32_t k10 = (uint32_t)(knob / 16);
    master_raw = (uint16_t)k10;
    master_q12 = master_curve(k10);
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
 * PLAY: flash_sync does what SAVE does (written at once), as NACHTFAHRT's */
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
    snprintf(buf, n, "view %u playing %u dirty %u bank %u", (unsigned)ui.view, (unsigned)en_playing,
             (unsigned)ui.dirty, (unsigned)bank);
}

#include "plat_glue.h"
#include "exit_end.h"
