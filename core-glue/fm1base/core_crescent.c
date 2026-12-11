/* SPDX-License-Identifier: GPL-3.0-only */
/* The Crescent core: Crescent 0.9.0 by Dr. Saff (https://github.com/dr-saff/crescent, the pinned, unmodified submodule
 * cores/crescent, tag v0.9.0 = f31c9e7: MPL-2.0. The repository is fm1-base itself, forked at fm1-base 7337375, with
 * the app in crescent/, and its own submodules bsp = felucca-bsp and third_party/vendor/mutable-instruments =
 * Mutable Instruments' eurorack, MIT) built with the fm1-base glue (core-glue/fm1base/README.md), from h1's glue
 * (core_h1.c: fm1-base 548a2b0, the nearest pinned base; the second core simulated, the app's own SysEx) with
 * FM-KICK's layout (core_fmkick.c: fm1-base at the repository's root). The include list follows fm1-base's device
 * unity build (device/unity.c) with the hardware left out: plat.h, the app's header, gfx.c, fm1-base's defaults
 * (fm1b_config.h), the platform's screens (sys_text.c), the store (storage.c on the NOR image, the app's
 * APP_STORE_MAP: OBJ_PATCH, OBJ_PANEL, OBJ_ARP), the updater's framing (felucca-bsp's chip/ota.c: the M-UPGRADE
 * identity), the screen reader (announce.c), the panel calibration (panel.c), the build with no radio (radio_none.c,
 * fm1.toml has no ble), the device's plat.h implementation (plat_fm1.c) and the app (crescent/app.c, on the device's
 * paths: PLAT_HOST off, which only drops the host simulator's test hooks). The synth engine, sequencer, arps and FX
 * (fm1.toml "o2") and the Mutable Instruments engines with their C++ wrappers (fm1.toml "cxx") are units of their own
 * (core_crescent.cmake).
 *
 * Saving: the patch on SAVE (preset.h's save log in the data area, 0x97000..), the 64 presets in PLAT_XDATA1
 * (0xE5000..0xFBFFF, with a journal sector), each written at once by plat_data_erase / plat_data_write on the NOR
 * image (plat_fm1.c's, with Crescent's 256-byte pieces); nothing is left for later, so flash_sync has nothing to do.
 *
 * Crescent's own additions to the platform: plat_trs_clock (the TRS jack as an analog clock: GLO CLOCK SYNC) is
 * plat_fm1.c's without FM1B_TRS (no jack here: no pulses, 0); plat_ota_just_booted is the host simulator's (0: an
 * .rfm1 never booted from an update, so the boot splash never says FINISHING UPDATE).
 *
 * THE SECOND CORE (fm1.toml cpu2 = true: the two FX slots, app.c fx_job): as fm1-base's host simulator and browser
 * emulator run it (host/plat_host.c), a job runs at once, in order, on the host's one thread, plat_core() 1 while it
 * runs; it is never given up or barred. The sums are the same as on a two-core FM-1 (the FX one block behind, as there:
 * fx_job takes the previous block). fm1-base's device half (cpu2.c) is not built; plat_fm1.c's plat_core is renamed.
 * Left out, as in every fm1base core: the render's own time (the PERF page's load sees 0 %), the headphone jack
 * (fm1.toml headphones: FM1B_HEADPHONES 0), USB audio (fm1.toml usb_audio_in: the FM-1 recorded by a computer; the
 * core's output is the host's audio), the crash history (fm1.toml crash_history: plat_stack_left -1, as main_fm1.c
 * without it), the update loader's theme (fm1.toml loader_theme: the loader is not built), the device's RAM layout,
 * input rate and render-aside (ram_layout, input_hz, audio_aside: the host's clock and memory).
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 1.1.0's: "1.1.0" and
 * FM-1_37010100 (fm1.toml id_prefix FM-1_37 + 00 09 00, as the release notes say); core_crescent.cmake derives both.
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (device/main_fm1.c fm1_main) gives each SysEx frame to
 * the screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", then "end"), the remote
 * control (7D 4C 43) and the app's own (app_sysex, 7D 43 52: the Preset Manager page's protocol, preset.h, and the
 * performance capture, perf_cap.h), then runs ota_service (the M-UPGRADE handshake; usb_cmd has nothing in this
 * build: no backup). The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h). */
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

#ifndef APP_VERSION
#error "APP_VERSION: build.py --release's (core_crescent.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_crescent.cmake)"
#endif
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1B_MIRROR 0                     /* (fm1.toml has no mirror) */
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true: the second core, simulated (below) */
#define FM1B_HEADPHONES 0                 /* (fm1.toml headphones = true: no jack here, above) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_FB_MIRROR_DIM 1           /* (this fm1-base's mirror_leds: the glow's LEDs too; mirror_mid) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool sections) */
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
#include "../../cores/crescent/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_cr_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_cr_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_cr_ota_in(off, n))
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

/* felucca-bsp's usb.c and guard, as plat_fm1.c reads them: the USB link never lost (a host is always there); no
 * guarded PC range to extend */
static volatile uint8_t midi_usb_lost;
static void fm1_guard_pc_extend(uint32_t end) { (void)end; }
#define ANN_NAME APP_NAME " " APP_VERSION
#include "ann_words.h"
#include "announce.c"
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading): not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
/* plat_fm1.c's SysEx stream (plat_sysex_begin / put / end, plat_sysex_room; the app's replies through
 * plat_sysex_send) writes USB-MIDI packets into usb.c's SysEx ring: here the managers' out ring (plat_sx.h
 * fm1core_pl_sxo, the same CIN 4..7 packets), read by midi_out_take; the stream holds it (sx_busy) from begin to end */
static uint8_t sx_busy;
#define SXQ FM1SX_OUT_PKTS
#define sx_out_q fm1core_pl_sxo.q
#define so_w fm1core_pl_sxo.w
#define so_r fm1core_pl_sxo.r
#define plat_core fm1core_cr_dev_core     /* (the device's, fm1_cnum: the simulated second core's below) */
/* felucca-bsp's boards/fm1/fm1_input.h: the LED rows' lines, which Crescent's plat_data_erase / plat_data_write and
 * st_erase drive low around a flash operation (no LED current while the flash is busy): the HAL has no lines */
static void fm1__led_lines(uint32_t rowmask) { (void)rowmask; }
#include "plat_fm1.c"
#undef plat_core
#undef SXQ
#undef sx_out_q
#undef so_w
#undef so_r

/* main_fm1.c's (Crescent's addition): 1 on the first boot after an update cleaned its staged sectors; the host
 * simulator's answer, 0 (host/plat_host.c) */
int plat_ota_just_booted(void) { return 0; }

/* the second core, simulated (plat_host.c's, as loom_plat.c): a job runs at once, in order; never given up */
static int fm1core_cr_c2_on, fm1core_cr_c2_in_job;
int plat_cpu2_set(int on)
{
    fm1core_cr_c2_on = on != 0;
    return 0;
}
int plat_cpu2_on(void) { return fm1core_cr_c2_on; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fm1core_cr_c2_on)
        return 0;
    fm1core_cr_c2_in_job = 1;
    fn(arg);
    fm1core_cr_c2_in_job = 0;
    return 1;
}
uint32_t plat_core(void) { return (uint32_t)fm1core_cr_c2_in_job; }
int plat_cpu2_wait(void) { return 0; }
void plat_cpu2_sync(void) {}
int plat_cpu2_busy(void) { return 0; }   /* (a job ran at once) */
int plat_cpu2_gave_up(void) { return 0; }
uint32_t plat_cpu2_bad(void) { return 0; }
int plat_cpu2_barred(void) { return 0; }
uint32_t plat_cpu2_stack(void) { return 0; }
/* the stacks' room (device/stacks.c, fm1.toml crash_history = true): not measured on the host, as main_fm1.c's own
 * stand-in without it */
int32_t plat_stack_left(int k)
{
    (void)k;
    return -1;
}

#include "app.c"                          /* (the device's paths: PLAT_HOST off) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", "end" last */
static void fm1core_cr_log_line(const char *t)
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
static int fm1core_cr_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_cr_log_line("no crash recorded");
    fm1core_cr_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_cr_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u) || fm1core_pl_sx_is(f, n, 0x43u, 0x52u);   /* (app_sysex) */
}
/* main_fm1.c fm1_main, each pass: a frame one service took is done; a frame none took goes to ota_service (usb_cmd:
 * nothing in this build) */
static void fm1core_cr_sx_service(void)
{
    const uint8_t *p;
    uint32_t n;
    plat_sysex_hold();                    /* (a stream the app left open: let go, so replies go out) */
    if (ota_frame_get(&p, &n)) {
        if (ann_frame(p, n, fm1_ms) || fm1core_cr_log_frame(p, n) || fm1core_fb_remote_frame(p, n) ||
            app_sysex(p, n))
            ota_frame_done();
        else
            ota_service();
    }
}
#define FM1CORE_PL_SX_ACCEPT fm1core_cr_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_cr_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_pl_flash_boot(void)  /* fm1_main: nothing (no backup.c: no restore record) */
{
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* device/main_fm1.c fm1_main */
{
    app_init();                           /* the engines, the saved patch and arp, the second core */
    radio_boot_note();
    if (!radio_last_bad && APP_BLE_AT_BOOT)
        ble_start();                      /* (no radio in this build: nothing) */
}
static void fm1core_pl_ui_start(void)
{
    lcd_fill(0, 0, 240, 240, 0);
    app_ui_init();
}
static void fm1core_pl_render(int32_t *lr, uint32_t n)   /* main_fm1.c render_block (no USB audio) */
{
    app_render(lr, n, APP_GAIN(master_pos));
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
/* nothing waits to be saved: SAVE and the preset bank write at once (above) */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "screen %d osc_algo %d preset %u dirty %d", (int)screen, (int)patch.osc_algo,
             (unsigned)active_preset_slot, (int)patch_dirty);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
