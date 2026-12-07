/* SPDX-License-Identifier: GPL-3.0-only */
/* The DUB-1 core: DUB-1 1.5.0 by Santiago Beguería (https://github.com/sbegueria/fm1-dub, the pinned, unmodified
 * submodule cores/fm1-dub at tag v1.5.0 = 05b992a; a fork of AMB-1 from before AMB moved onto fm1-base, so on the plat
 * layout as HYP-1 and FoMni) built as one unit with the plat glue (core-glue/plat/README.md), from HYP-1's glue with
 * FoMni's screen reader. The include list follows the device's unity build (firmware/src/main.c) with the hardware
 * left out, as the firmware's own host simulator (host/amb_host.c) does: gfx.c, plat.h, Felucca's storage.c (on the NOR
 * image), the app's header, the screen reader (announce.c, nobody listening), the panel calibration (panel.c), the
 * device's plat.h implementation (plat_fm1.c), the project (its container.c, the 1.5.0 frame store and the two sets
 * the FM-1 comes with), the updater's handshake (ota.c: its decode buffer is the set protocol's too), the set protocol
 * (setwire.c: the Set page's Store and Load, the Sets web page over SysEx) and the UI. The instrument (dsp/amb.c) is
 * its own unit (dub_amb.c). Left out, as in the other plat cores: USB audio (EN_UAC), the TRS MIDI jack (EN_TRS), the
 * launch animation (ui_splash), the battery (no reading: plat_battery -1, USB power shown).
 * Its version is a build-time define (EN_VERSION, "DEV" by default): the glue's VERSION (core_dub.cmake). */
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
#define EN_BUILD "v1.5.0 05b992a"         /* the Setup page's build line (build.py: the commit and the build's time) */
#define FELUCCA_ID "FM-1_8010601"         /* the package identity: build.py --release 1.6.1 (FM-1_8 01 05 00) */
#define FM1CORE_PL_SX 1                   /* the installer's M-UPGRADE identity, the screen reader (plat_sx.h) */
#include "plat_hal.h"
#include "plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator) */
#include "gfx.c"
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
#include "app/plat.h"
#include "storage.c"
#include "app/app.h"
#define ANN_NAME "DUB-1 " EN_VERSION
#define ANN_DATA EN_POOL
#include "ann_words.h"                    /* the link to DUB-1's words file (tools/gen_words.py, firmware/words.tsv) */
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "app/panel.c"
/* plat_fm1.c's hardware beyond the HAL half: the CPU's cycle counter and clock registers (the Setup page's figures:
 * 0, as the host simulator's), and plat_clock_mhz, which busy-waits 20 ms on TIMER4 (simulated time does not move
 * inside a call: common/ticks.h): the device's renamed away, the host simulator's (0 MHz) below */
static uint32_t fm1_perf_cycles(void) { return 0; }
static void fm1_clock_regs(uint32_t r[3]) { r[0] = r[1] = r[2] = 0; }
/* its plat_boot_failed reads main_fm1.c's boot guard record: the glue's guard (plat_glue.h) is the one that counts, so
 * the device's is renamed away (this record is never written) and the glue's is at the end of the file */
static struct {
    uint32_t magic, failed, pending;
} bootguard;
#define plat_clock_mhz fm1core_dub_clock_mhz_device
#define plat_boot_failed fm1core_dub_boot_failed_device
#include "app/plat_fm1.c"
#undef plat_boot_failed
#undef plat_clock_mhz
uint32_t plat_clock_mhz(void) { return 0; }
#include "app/project.c"

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* The installer (the firmware's web/amb_installer.html, the hub's) finds the unit by the M-UPGRADE identity:
 * main_fm1.c's loop runs the set protocol's frame (setwire.c, F0 7D 44 31: the firmware's web/dub1_sets.html and
 * tools/dub1_set.py), the screen reader's, then ota_service (the firmware's ota.c, through common/sysex_ota.h). The
 * update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): no read requests follow (the
 * installer times out), nothing is written, the core runs on. */
#define FM1SX_OTA_C "../../cores/fm1-dub/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_pl_sxi
#define FM1SX_OTA_OUT fm1core_pl_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
#define SXW_DEC ota_dec                   /* (main.c) the set protocol decodes into the updater's buffer */
static int sxw_wire(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
#include "app/setwire.c"
#include "app/ui.c"
#undef __attribute__

static int fm1core_dub_sx_accept(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_mupg(f, n) || fm1core_pl_sx_is(f, n, SXW_H1, SXW_H2) || FM1CORE_PL_SX_READER(f, n);
}
static void fm1core_dub_sx_service(void)   /* main_fm1.c fm1_main, each pass (the update key's ota_req: not taken) */
{
    const uint8_t *p;
    uint32_t n;
    if (fm1sx_frame(&fm1core_pl_sxi, &p, &n) &&
        (sxw_frame(p, n, fm1_ms) || ann_frame(p, n, fm1_ms)))   /* the sets', a screen reader's, before the updater */
        fm1sx_done(&fm1core_pl_sxi);
    ota_service();                        /* M-UPGRADE handshake (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_dub_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_dub_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME "DUB-1"
#define FM1CORE_PL_UI_FRAME() ui_frame()
#define FM1CORE_PL_UI_INPUT() ui_input_only()
#define FM1CORE_PL_DIM_LEVEL FM1P_LED_DIM /* the buttons' glow: one scan frame in GLOW_DIV */
static void fm1core_pl_flash_boot(void) {}
static void fm1core_pl_app_boot(void)    /* main_fm1.c fm1_main */
{
    en_init();
    project_load();                       /* defaults when nothing (or another format) is saved; the frame store read
                                           * (1.4's save migrated, the two sets stored once), frames erased ahead */
    while (fm1nor_stall_take())           /* (its erases: before audio_init on the device, so nothing to silence) */
        ;
    project_apply();
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_init();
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
/* the lazy save now, as GLO held saves (ui.c do_save): while it plays only into a frame erased ahead (1.5.0: pages
 * only, no gap), else PLAT_FS_BUSY, and PLAT_FS_HELD while a set comes in: deferred, autosave saves it later */
static int fm1core_pl_sync(void)
{
    if (!ui.dirty)
        return 1;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = plat_ms();
    }
    return !ui.dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "view %u playing %u dirty %u", (unsigned)ui.view, (unsigned)en_playing, (unsigned)ui.dirty);
}

#include "plat_glue.h"
/* (plat.h) the boot before this one crashed or hung, as main_fm1.c's fm1_cstart counts it: the host's failed boots
 * (boot_options), 0 after a normal power-on: project_load then takes the save before the last, erases nothing */
int plat_boot_failed(void) { return fm1core_pl_guard.failed >= 1u; }
#include "exit_end.h"
