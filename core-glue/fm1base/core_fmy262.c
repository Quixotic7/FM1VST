/* SPDX-License-Identifier: GPL-3.0-only */
/* The FMY262 core: FMY262 0.8.3 by Mr. Tracy Evans (https://github.com/jpark-spec/fmy262, the pinned, unmodified
 * submodule cores/fmy262, GPL-2.0-or-later, the OPL3 emulated by DBOPL: the DOSBox Team, GPL-2.0-or-later) on fm1-base
 * (cores/fmy262-fm1-base, fm1-base @ 2bb8e74 with its submodule bsp = felucca-bsp @ 2bd9dbe, MPL-2.0: the repository
 * has none of its own, tools/fetch-vendor.sh names this commit) built as one unit with the fm1-base glue
 * (core-glue/fm1base/README.md). The same fm1-base as swtdr_unit.h's firmwares (MONSUN, RAND, FIKH-S): this unit is
 * that one's statements for one firmware, with the second core simulated, no backup (fm1.toml has none) and the
 * companion services built (fm1.toml companion = true: device/companion.c, as core_fm1again.c builds it). The include
 * list follows fm1-base's device unity build (device/unity.c) with the hardware left out: plat.h, the app's header,
 * gfx.c, fm1-base's defaults (fm1b_config.h), the platform's screens (sys_text.c), the store (storage.c on the NOR
 * image, the app's APP_STORE_MAP: the panel calibration, the settings, the user presets), the updater's framing
 * (felucca-bsp's chip/ota.c: the M-UPGRADE identity), the screen reader (announce.c), the panel calibration (panel.c),
 * the build with no radio (radio_none.c, fm1.toml ble = false), the device's plat.h implementation (plat_fm1.c), the
 * companion (companion.c) and the app (firmware/tracker/app.c). fm1.toml's "o2" units (the engine, the screen and its
 * song files and slots, DBOPL) are units of their own (core_fmy262.cmake).
 *
 * app.c is compiled with PLAT_HOST, as fm1-base's host simulator and browser emulator compile it: its render timing
 * reads no cycle counter (perf_cyc 0) and the device's stall counters are not switched on; nothing else in it differs.
 *
 * THE SECOND CORE (fm1.toml cpu2 = true: DBOPL's bank 1 on it, dbs_split): as fm1-base's host simulator
 * (host/plat_host.c) and swtdr_unit.h run it, a job runs at once, in order, on the host's one thread, plat_core() 1
 * while it runs; it is never given up or barred (SYS CORE shows 2). fm1-base's device half (cpu2.c) is not built;
 * plat_fm1.c's plat_core is renamed away.
 *
 * THE SONG SLOTS: firmware/ui/slots.c keeps four songs in the data area (0x97000..0xD6FFF and XDATA1 0xE5000..), raw
 * flash on the NOR image (plat_data_erase / plat_data_write, read in place), kept with the plugin's state. app.h's
 * FM1B_ERASE_SLICED (the erase in 1 ms windows on the device, the sound going on) is one erase of the NOR image here
 * (fm1base_hal.h data_erase), with no audio stall (fm1nor_set_stall_ms(0), as core_a22.c): a SAVE while the song
 * plays keeps playing.
 *
 * Its package identity (FELUCCA_ID) is the release's: tools/release.sh builds with build.py WITHOUT --release, so
 * FM-1_7800 (fm1.toml id_prefix FM-1_78 + 00) and APP_VERSION "DEV" (unity.c's default; the screen reader says
 * "FMY262 DEV" as on the device); the app's own screens show V0.8.3.
 * Left out, as in every core: the splash (plat_glue.h starts the UI at power-on), the battery and the headphone jack
 * (fm1.toml headphones = true: plat_headphones as the HAL has it), USB audio (none in fm1.toml), CPU load figures
 * (plat_cpu_pct 0, plat_xruns 0: simulated time).
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (main_fm1.c fm1_main) gives each SysEx frame to the
 * screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", the app's own lines
 * (APP_LOG: app_log), then "end") and the remote control (7D 4C 43); a frame none took goes to ota_service (the
 * M-UPGRADE handshake) and usb_cmd: the companion services (companion.c comp_cmd: the capability query, the four song
 * slots "slot1.fmy" .. "slot4.fmy" listed, read, written and deleted, as the workbench page's Songs tab does it); the
 * main loop's comp_step each pass. The update key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken
 * (plat_sx.h). */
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
#error "APP_VERSION: the release's (core_fmy262.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_fmy262.cmake)"
#endif
#define FM1B_BACKUP 0                     /* (fm1.toml has no backup) */
#define FM1B_CPU2 1                       /* fm1.toml cpu2 = true: the second core, simulated (below) */
#define FM1B_COMPANION 1                  /* fm1.toml companion = true */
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
#include "../../cores/fmy262-fm1-base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_fy_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_fy_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_fy_ota_in(off, n))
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
/* felucca-bsp's fm1_clock.h, for plat_cpu_khz (app.h APP_CPU_KHZ: SYS's CPU line): the stock clock, 360 MHz (fm1.toml
 * has no cpu_clock) */
static uint32_t fm1_clock_khz(void) { return 360000u; }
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
#define plat_core fm1core_fy_dev_core     /* (the device's, fm1_cnum: the simulated second core's below) */
#include "plat_fm1.c"
#undef plat_core
#undef SXQ
#undef sx_out_q
#undef so_w
#undef so_r

/* the second core, simulated (plat_host.c's, as swtdr_unit.h): a job runs at once, in order; never given up */
static int fm1core_fy_c2_on, fm1core_fy_c2_in_job;
int plat_cpu2_set(int on)
{
    fm1core_fy_c2_on = on != 0;
    return 0;
}
int plat_cpu2_on(void) { return fm1core_fy_c2_on; }
int plat_cpu2_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!fm1core_fy_c2_on)
        return 0;
    fm1core_fy_c2_in_job = 1;
    fn(arg);
    fm1core_fy_c2_in_job = 0;
    return 1;
}
uint32_t plat_core(void) { return (uint32_t)fm1core_fy_c2_in_job; }
int plat_cpu2_wait(void) { return 0; }
void plat_cpu2_sync(void) {}
int plat_cpu2_busy(void) { return 0; }   /* (a job ran at once) */
int plat_cpu2_gave_up(void) { return 0; }
uint32_t plat_cpu2_bad(void) { return 0; }
int plat_cpu2_barred(void) { return 0; }
uint32_t plat_cpu2_stack(void) { return 0; }

#include "companion.c"
/* unity.c's hooks for companion.c, on the managers' ring (a host is always there: one connection) */
static int cp_send(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
static int cp_room(uint32_t n)
{
    return !sx_busy && !backup_streaming() && FM1SX_OUT_PKTS - fm1sx_out_queued(&fm1core_pl_sxo) >= (n + 2u) / 3u;
}
static uint32_t cp_link(void) { return 1u; }
static int cp_held(void) { return backup_streaming(); }

/* app.c as the host simulator and the browser emulator compile it (above): PLAT_HOST */
#define PLAT_HOST 1
#include "app.c"
#undef PLAT_HOST
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", the app's own lines (APP_LOG), "end" last */
static void fm1core_fy_log_line(const char *t)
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
static int fm1core_fy_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_fy_log_line("no crash recorded");
    app_log(fm1core_fy_log_line);
    fm1core_fy_log_line("end");
    return 1;
}
/* main_fm1.c usb_cmd: a frame in the update's framing that ota_service did not take: the companion's (no backup, no
 * mirror, no APP_USB_CMD) */
static void fm1core_fy_usb_cmd(uint32_t d)
{
    if (d < 7u || ota_dec[2] == 0x11u)
        return;
    (void)comp_cmd(ota_dec, d);           /* the companion services (companion.c) */
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_fy_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
static void fm1core_fy_sx_service(void)  /* main_fm1.c fm1_main, each pass */
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n) && (ann_frame(p, n, fm1_ms) || fm1core_fy_log_frame(p, n) || fm1core_fb_remote_frame(p, n)))
        ota_frame_done();
    else
        fm1core_fy_usb_cmd(ota_service());   /* M-UPGRADE handshake; the companion (other SysEx is dropped) */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_fy_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_fy_sx_service()

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: LEDS LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_pl_flash_boot(void)
{
    fm1nor_set_stall_ms(0);               /* (app.h FM1B_ERASE_SLICED: the sound goes on through each erase, as core_a22.c) */
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* fm1-base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the engine, DBOPL, the demo song, the settings; both cores; RESTORE LAST */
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
static void fm1core_pl_loop(void)
{
    ble_poll();
    if (!fm1core_pl_sx_held)
        comp_step();                      /* the companion: what a watched parameter did (main_fm1.c, each pass) */
}
static void fm1core_pl_uboot_say(uint32_t left)
{
    if (left) {
        char d[4] = {(char)('0' + left), '.', '.', 0};
        app_say("UPDATE MODE IN", d);
    } else {
        app_say("UPDATE MODE", "CANCELLED");
    }
}
/* the lazy save now: the settings and user presets are written by input() as soon as the UI says they changed
 * (keepPrefs); one still pending is written here. A song is written only by SAVE (its slot), as on the device */
static int fm1core_pl_sync(void)
{
    if (prefs_dirty) {
        prefs_dirty = 0;
        keepPrefs();
    }
    return 1;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "playing %d order %d row %d cores %d load_fail %u slot_seq %u", ui_playing(), (int)pos_ord,
             (int)pos_row, plat_cpu2_on() ? 2 : 1, (unsigned)load_fail, (unsigned)slt.seq);
}

#include "../plat/plat_glue.h"
#include "exit_end.h"
