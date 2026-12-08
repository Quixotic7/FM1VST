/* SPDX-License-Identifier: GPL-3.0-only */
/* The STACK core: STACK 4.22-beta by Maker Hip (https://github.com/perawoga2-coder/stack, the pinned, unmodified
 * submodule cores/stack, MPL-2.0, the app in stack/app) on fm1-base (cores/stack-fm1-base, fm1-base @ 2bb8e74 with its
 * submodule bsp = felucca-bsp @ 2bd9dbe, MPL-2.0: the repository has none of its own, stack/BASE_COMMITS.txt names
 * these two and build.sh checks them out) built as one unit with the fm1-base glue (core-glue/fm1base/README.md),
 * after core_fmy262.c (the same fm1-base) and swtdr_unit.h (APP_TICK_FAST) with the app's SysEx (APP_SYSEX, as
 * core_bigscreenbirds.c). The include list follows fm1-base's device unity build (device/unity.c) with the hardware
 * left out: plat.h, the app's header, lib/touch.h (APP_TOUCH), gfx.c, fm1-base's defaults (fm1b_config.h), the
 * platform's screens (sys_text.c), the store (storage.c on the NOR image, the app's APP_STORE_MAP: the song, the panel
 * calibration, Bluetooth's address), the updater's framing (felucca-bsp's chip/ota.c: the M-UPGRADE identity), the
 * screen reader (announce.c), the panel calibration (panel.c), the build with no radio (radio_none.c), the device's
 * plat.h implementation (plat_fm1.c), lib/touch.c's host part and the app (stack/app/app.c with my_samples.c, clock.c,
 * fx.c, looper.c, perform.c, dump.c, city.c).
 *
 * app.c is compiled with PLAT_HOST, as fm1-base's host simulator and browser emulator compile it: on the device,
 * my_stop spins on plat_ms for the audio interrupt to end a slot's voices before an erase (simulated time does not
 * move inside a pass: it would hang), and clock.c times the MIDI clock by plat_ticks24 and the MIDI in stamps
 * (fm1.toml midi_stamp); with PLAT_HOST the voices end at once and the clock counts app_tick_fast's ticks, MIDI in
 * taken and stamped each millisecond (APP_HOST_MS: app_host_ms, called here each device ms after the ticks, as
 * host/plat_host.c does). The app's simulator checks (app_expect) are compiled, unused.
 *
 * The samples the Burger Studio app sends (my_samples.c: MY 1 .. MY 3 in the data area) are raw flash on the NOR
 * image (plat_data_erase / plat_data_write, read in place), kept with the plugin's state.
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are the release's (./build.sh --release 4.22-beta in the
 * Firmware Hub's workflow, build.py): "4.22-BETA" and FM-1_34042200 (fm1.toml id_prefix FM-1_34 + 04 22 00).
 * Left out, as in every core: the splash (plat_glue.h starts the UI at power-on), Bluetooth MIDI (fm1.toml ble,
 * ble_stack "own": radio_none.c; GLO's Bluetooth finds nothing), the USB MIDI host (fm1.toml usb_host: FM1B_USB_HOST 0,
 * the port stays a device: GLO page 2's MOTHER mode has no device to talk to), FM Monitor (fm1.toml mirror: FM1B_MIRROR
 * 0, the Burger app's screen requests get no answer), USB audio (the FM-1 recorded over USB, and MUTE's silencing of
 * the speaker for it: the core's output is the host's audio, APP_GAIN with stack_mute as the app sets it), the
 * second core (fm1.toml has no cpu2), CPU load figures (plat_cpu_pct 0: simulated time).
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (main_fm1.c fm1_main) lets go of a SysEx stream the
 * app left open (plat_sysex_hold), then gives each SysEx frame to the screen reader (announce.c, 7D 53 52), the log
 * readout (7D 4C 47: "no crash recorded", then "end"), the remote control (7D 4C 43) and the app (app_sysex: the
 * Burger Studio app's 7D 46 4C messages, my_samples.c: INFO, HELLO, BEGIN / WRITE / END of a sample, ERASE, the song
 * and loop dump for VACUUM, MUTE); a frame none took goes to ota_service (the M-UPGRADE handshake; usb_cmd has nothing
 * in this build). The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h). */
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
#error "APP_VERSION: the release's (core_stack.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_stack.cmake)"
#endif
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1B_MIRROR 0                     /* (fm1.toml mirror = true: not built, above) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_FB_MIRROR_DIM 1           /* (this fm1-base's mirror_leds: the glow's LEDs too; mirror_mid) */
#include "fm1base_hal.h"
#include "../plat/plat_sx.h"

/* ---------------------------------------------------------------- the firmware --- */
#define __attribute__(x)                  /* (as the host simulator: .noinit / .pool sections) */
#include "plat.h"
#include "app.h"
#ifdef APP_TOUCH
#include "touch.h"
#endif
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
#include "../../cores/stack-fm1-base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_stk_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_stk_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_stk_ota_in(off, n))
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
#ifdef APP_TICK_FAST
static int usb_midi_rt(uint32_t pkt)      /* (usb.c's: EP1 at once; 1 taken) */
{
    if (!midi_out_room())
        return 0;
    midi_out_event(pkt);
    return 1;
}
#endif
#define ANN_NAME APP_NAME " " APP_VERSION
#include "ann_words.h"
#include "announce.c"
static uint8_t backup_streaming(void) { return 0; }   /* (no backup built) */
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), not sent */
{
    return fm1core_pl_sx_send(p, n);
}
#include "panel.c"
#include "radio_none.c"
/* plat_fm1.c's SysEx stream (plat_sysex_begin / put / end, plat_sysex_room) writes USB-MIDI packets into usb.c's
 * SysEx ring: here the managers' out ring (plat_sx.h fm1core_pl_sxo, the same CIN 4..7 packets), read by
 * midi_out_take; the stream holds it (sx_busy) from begin to end */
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

/* the second core (cpu2.c, not built): one core, never given up */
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

#ifdef APP_TOUCH
#define PLAT_HOST 1                       /* lib/touch.c's host part: app_host_key / app_host_tick (the readings) */
#include "touch.c"
#undef PLAT_HOST
#endif
/* app.c as the host simulator and the browser emulator compile it (above): PLAT_HOST. Its simulator checks (app_expect,
 * never called here) time themselves with the C library's clock(): no clock in a core, 0 */
#include <time.h>
#define clock() ((clock_t)0)
#define PLAT_HOST 1
#include "app.c"
#undef PLAT_HOST
#undef clock
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", "end" last */
static void fm1core_stk_log_line(const char *t)
{
    uint8_t f[64];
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
static int fm1core_stk_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_stk_log_line("no crash recorded");
    fm1core_stk_log_line("end");
    return 1;
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_stk_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u) || fm1core_pl_sx_is(f, n, 0x46u, 0x4Cu);
}
static void fm1core_stk_sx_service(void) /* main_fm1.c fm1_main, each pass */
{
    const uint8_t *p;
    uint32_t n;
    int waiting;
    plat_sysex_hold();                    /* (APP_SYSEX: a stream the app left open let go, so replies go out) */
    waiting = ota_frame_get(&p, &n);
    if (waiting && (ann_frame(p, n, fm1_ms) || fm1core_stk_log_frame(p, n) || fm1core_fb_remote_frame(p, n) ||
                    app_sysex(p, n)))
        ota_frame_done();
    else
        ota_service();                    /* M-UPGRADE handshake (usb_cmd: nothing in this build; other SysEx dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_stk_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_stk_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: LEDS LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

/* main_fm1.c's TIMER5, each device ms: the keys' readings while plat_sense is on (the converter is the scan's), the
 * app's 10 kHz tick ten times; then, as host/plat_host.c, app_host_ms (APP_HOST_MS: MIDI in taken and stamped) */
static void fm1core_stk_tick(void)
{
#ifdef APP_KEY_SENSE
    if (fm1_an.con)
        app_host_tick();
#endif
#ifdef APP_TICK_FAST
    {
        int i;
        for (i = 0; i < 10; i++)
            app_tick_fast();
    }
#endif
#ifdef APP_HOST_MS
    app_host_ms();
#endif
}
#define FM1CORE_PL_TICK_HOOK() fm1core_stk_tick()
#ifdef APP_KEY_SENSE
/* the keys' velocity (APP_TOUCH): the panel's key_vel / key_lean become the readings the scan would hand the app,
 * through lib/touch.c's own host model (as swtdr_unit.h) */
extern fm1panel_t fm1core_pl_panel;
static uint8_t fm1core_fb_vel[NKEYS], fm1core_fb_lean[NKEYS];
static void fm1core_fb_keys(uint32_t down, uint32_t up, uint32_t held)
{
    uint32_t k;
    for (k = 0; k < NKEYS; k++) {
        const uint8_t lean = fm1p_lean(&fm1core_pl_panel, k);
        if ((down >> k) & 1u) {
            fm1core_fb_vel[k] = fm1p_vel(&fm1core_pl_panel, k, 100);   /* (none given: 100, the emulator's) */
            fm1core_fb_lean[k] = lean;
            app_host_key(k, fm1core_fb_vel[k], lean);
        } else if ((up >> k) & 1u) {
            app_host_key(k, 0, 0);
        } else if (((held >> k) & 1u) && lean != fm1core_fb_lean[k]) {
            fm1core_fb_lean[k] = lean;
            app_host_key(k, fm1core_fb_vel[k], lean);   /* the lean changed: the same landing, pressed more */
        }
    }
}
#define FM1CORE_PL_KEY_HOOK(down, up, held) fm1core_fb_keys(down, up, held)
#endif

static void fm1core_pl_flash_boot(void) { ota_boot_cleanup(); }
static void fm1core_pl_app_boot(void)    /* fm1-base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the sounds, the saved song, the app's samples */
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
    uint32_t k;
    for (k = 0; k < n; k += APP_BLOCK)
        app_render(lr + 2u * k, APP_BLOCK, APP_GAIN(master_pos));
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
/* nothing to force: only SAVE writes the song (OBJ_SETTINGS), as on the device; the app's samples are written as
 * they come */
static int fm1core_pl_sync(void) { return 1; }
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "track %d sound %d octave %d", ui.sel + 1, (int)trk[ui.sel].sound, (int)ui.octave);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
