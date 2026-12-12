/* SPDX-License-Identifier: GPL-3.0-only */
/* The CHIPTRACK core: CHIPTRACK 1.0 by Serëja (https://github.com/SerejaChip/CHIPTRACK, the pinned, unmodified
 * submodule cores/CHIPTRACK: GPL-3.0-only with the FM1 SDK linking exception; its 808 kit CC0, its 909 kit CC BY 4.0
 * and CC0, its pixel font CC0; fm1-base @ 35a0348 and felucca-bsp @ 41a6e86 vendored in third_party/fm1-base, MPL-2.0)
 * built with the fm1-base glue (core-glue/fm1base/README.md), from JAMTRACK's glue (core_jamtrack.c: the same fm1-base
 * and felucca-bsp) without backup.c.
 *
 * CHIPTRACK's device build (tools/chip/build_felucca.py --public) compiles fm1-base's device/unity.c with the port
 * (ports/fm1-base: app.h, app.c, adapter.c) as the app, and each app/chip/*.c as its own -O2 unit. The include list
 * here follows unity.c with the hardware left out: plat.h, the app's header, gfx.c, fm1-base's defaults
 * (fm1b_config.h), the platform's screen faces (sys_text.c: APP_SYS_TEXT, CHIPTRACK's own pixel font), the store
 * (storage.c on the NOR image: APP_STORE_MAP, the panel calibration at 0xDE000), the updater's framing (felucca-bsp's
 * chip/ota.c), the screen reader (announce.c), the panel calibration (panel.c), the build with no radio
 * (radio_none.c: FM1B_BLE 0, FM1B_WIFI 0), the device's plat.h implementation (plat_fm1.c) and the app (the port's
 * app.c with adapter.c: CHIPTRACK's services on plat.h). The app/chip units are EXTRA_SOURCES (core_chiptrack.cmake)
 * with the defines of the author's browser build (FM1_HOST_TEST: a portable memory fence instead of PI32's "csync",
 * and the host's string.h through compat/string.h; the port's strings.c, the device's freestanding libc, is left out
 * by the same define).
 *
 * CHIPTRACK's projects, presets and sample slots are raw flash at 0x69000..0xDDFFF (adapter.c fm1_flash_*: plat_data,
 * plat_data_erase, plat_data_write on the NOR image, read in place), kept with the plugin's state. As on the device, a
 * fresh (erased) area is claimed at the first save, and only SAVE (and the file pages) write: no autosave.
 *
 * Its version (APP_VERSION, ports/fm1-base/app.h) and package identity (FELUCCA_ID) are build_felucca.py --public's:
 * "1.0" and FM-1_21000100, from core_chiptrack.cmake.
 * Left out, as in every core: the splash (APP_SPLASH: CHIPTRACK draws its own startup in chip_panel_control), the
 * second core (FM1B_CPU2 0, as the device), USB audio (FM1B_UAC / FM1B_UAC_OUT on the device: here the core's output
 * is the host's audio), the speaker routing (APP_LOCAL_OUTPUT, app_local_output: on the device, after the USB
 * recording's tap, the speaker gets (L+R)/2 unless headphones are in; the host gets the stereo the USB recording
 * gets), the headphone jack (FM1B_HEADPHONES: plat_headphones -1), the battery (plat_battery_raw 0: CHIPTRACK hides
 * its battery icon, as its browser build), the USB MIDI host (FM1B_USB_HOST: plat_usb_host does nothing; the host's
 * MIDI is the device side), the MIDI landing stamps (FM1B_MIDI_STAMP: plat_midi_in_t24 is the time it is read).
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (base/device/main_fm1.c fm1_main) gives a SysEx frame
 * to the screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47), the remote control (7D 4C 43) and the app
 * (app_sysex: CHIPTRACK's transfer, 7D 43 54 01: projects and presets to and from its page); a frame none took goes to
 * ota_service (the M-UPGRADE handshake; usb_cmd has nothing in this build: no backup, no mirror). Here the same, in that
 * order, from the submodule's files. The log readout says what an emulated unit has: no crash recorded, then "end".
 * The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h): an installer gets the
 * identity, no read requests (it times out), and nothing is written. */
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

#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_chiptrack.cmake)"
#endif
#define FM1B_MIRROR 0                     /* (as the device: no mirror) */
#define FM1B_CPU2 0                       /* (build_felucca.py: FM1B_CPU2 0) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_FB_MIRROR_DIM 1           /* (this fm1-base's mirror_leds with the glow's LEDs; mirror_mid) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool / .ram_text sections) */
#include "plat.h"
#include "app.h"
#include "gfx.c"
#include "fm1b_config.h"
#include "sys_text.c"
#include "storage.c"

/* felucca-bsp's chip/ota.c on the glue's transport (plat_sx.h), with unity.c's hooks on the core's HAL: the device's
 * ms, the wait (the watchdog fed), the update's staging area (OTA_AREA) on the NOR image. The update's own steps
 * (ota_session: its screen, its commit) are never reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/CHIPTRACK/third_party/fm1-base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_ct_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_ct_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_ct_ota_in(off, n))
        return -8;
    return fm1nor_prog_span(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)
{
    (void)step;
    (void)code;
}
static void ota_commit(const uint8_t *parm) { (void)parm; }

#define ANN_NAME APP_NAME " " APP_VERSION
#include "ann_words.h"
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading): not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
static volatile uint8_t midi_usb_lost;   /* (usb.c's: the host's link never drops here; plat_usb_lost says 0) */
static void fm1_guard_pc_extend(uint32_t end) { (void)end; }   /* (the guard's code window: no meaning here) */
/* plat_fm1.c's SysEx out (APP_SYSEX: plat_sysex_send, plat_sysex_room, the stream) writes USB-MIDI packets into usb.c's
 * SysEx ring: here the managers' out ring (plat_sx.h fm1core_pl_sxo, the same CIN 4..7 packets), read by
 * midi_out_take; a stream holds it (sx_busy) from begin to end (as core_assid.c) */
static uint8_t sx_busy;
#define SXQ FM1SX_OUT_PKTS
#define sx_out_q fm1core_pl_sxo.q
#define so_w fm1core_pl_sxo.w
#define so_r fm1core_pl_sxo.r
#include "plat_fm1.c"
#undef SXQ
#undef sx_out_q
#undef so_w
#undef so_r
/* the second core (cpu2.c, not built): one core, never given up (plat.h) */
int plat_cpu2_set(int on) { return on ? -1 : 0; }
int plat_cpu2_on(void) { return 0; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg) { (void)fn, (void)arg; return 0; }
int plat_cpu2_wait(void) { return 0; }
void plat_cpu2_sync(void) {}
int plat_cpu2_busy(void) { return 0; }
int plat_cpu2_gave_up(void) { return 0; }
uint32_t plat_cpu2_bad(void) { return 0; }
int plat_cpu2_barred(void) { return 0; }
uint32_t plat_cpu2_stack(void) { return 0; }
/* the app: ports/fm1-base/app.c (adapter.c; strings.c is the device's libc, left out by FM1_HOST_TEST) */
#include "app.c"
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7, "end" last */
static void fm1core_ct_log_line(const char *t)
{
    uint8_t f[48];
    uint32_t n = 0;
    f[n++] = 0xF0;
    f[n++] = 0x7D;
    f[n++] = 0x4C;
    f[n++] = 0x47;
    while (*t && n < sizeof f - 1u)
        f[n++] = (uint8_t)(*t++ & 0x7Fu);
    f[n++] = 0xF7;
    fm1core_pl_sx_send(f, n);
}
static int fm1core_ct_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_ct_log_line("no crash recorded");
    fm1core_ct_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_ct_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u) || fm1core_pl_sx_is(f, n, 0x43u, 0x54u);   /* (CHIPTRACK's "CT") */
}
/* main_fm1.c fm1_main, each pass: a frame the screen reader, the log readout, the remote control or the app took is
 * done; a frame none took goes to ota_service (usb_cmd: nothing in this build) */
static void fm1core_ct_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n) && (ann_frame(p, n, fm1_ms) || fm1core_ct_log_frame(p, n) ||
                                  fm1core_fb_remote_frame(p, n) || app_sysex(p, n)))
        ota_frame_done();
    else
        ota_service();
}
#define FM1CORE_PL_SX_ACCEPT fm1core_ct_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_ct_sx_service()
#define FM1CORE_PL_SX_WORK() (fm1core_pl_sxi.ready)

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's */

static void fm1core_pl_flash_boot(void)  /* fm1_main: nothing (no backup.c: no restore record) */
{
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the transfer, the flash's owner check (no write), the panel */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block (no USB audio here) */
{
    app_render(lr, n, APP_GAIN(master_pos));   /* (CHIPTRACK reads MASTER itself: its own curve) */
}
static void fm1core_pl_master(int32_t knob)   /* main_fm1.c: MASTER's position 0..4092 */
{
    fm1core_fb_master_adc = knob / 16;
    if (!fm1_an.con)
        fm1_an.master = (uint16_t)fm1core_fb_master_adc;
    master_pos = remote.master >= 0 ? (uint32_t)remote.master : (uint32_t)(knob / 4);
}
static void fm1core_pl_loop(void) { ble_poll(); }
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        app_say("UPDATE MODE IN", d);
    } else {
        app_say("UPDATE MODE", "CANCELLED");
    }
}
/* the lazy save now: CHIPTRACK has none (only SAVE and the file pages write, at once) */
static int fm1core_pl_sync(void) { return 1; }
void chip_test_view(CtView *view);        /* (panel.c, FM1_HOST_TEST) */
static void fm1core_pl_info(char *buf, uint32_t n)
{
    static CtView v;
    chip_test_view(&v);
    snprintf(buf, n, "page %u track %u playing %u recording %u slot %u dirty %u", (unsigned)v.page, (unsigned)v.track,
             (unsigned)v.playing, (unsigned)v.recording, (unsigned)v.file_slot, (unsigned)v.dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
