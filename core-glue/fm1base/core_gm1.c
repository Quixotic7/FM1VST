/* SPDX-License-Identifier: GPL-3.0-only */
/* The GM-1 core: GM-1 0.6 by Laurent Massy (https://github.com/Bat51/gm-1, the pinned, unmodified submodule
 * cores/gm-1, GPL-3.0-only with MPL-2.0 parts from fm1-ctl; Sonivox EAS Apache-2.0; with its own submodules base =
 * fm1-base @ c8e0599 and base/bsp = felucca-bsp @ 18eadad, MPL-2.0) built as one unit with the fm1-base glue
 * (core-glue/fm1base/README.md). Its fm1-base is SY1's, CHOPPAH's and TOMBA's (c8e0599 + 18eadad: core_tomba.c, with
 * felucca-bsp's chip/ota.c on its own hooks); backup and restore (backup.c, fm1.toml backup = true) and the resource
 * region built in (FM1B_RES) follow the swtdr34mz unit (swtdr_unit.h: fm1-base 7932dff, whose backup.c, res.c,
 * storage.c are c8e0599's file for file) and core_loom.c. The include list follows fm1-base's device unity build
 * (base/device/unity.c) with the hardware left out: plat.h, the app's header, gfx.c, fm1-base's defaults
 * (fm1b_config.h), the platform's screens (sys_text.c), the store (storage.c on the NOR image, the app's
 * APP_STORE_MAP: settings, panel, Bluetooth), the updater's framing (felucca-bsp's chip/ota.c: the M-UPGRADE identity
 * and a restore's pulls), the screen reader (announce.c), the panel calibration (panel.c), the build with no radio
 * (radio_none.c), the device's plat.h implementation (plat_fm1.c), backup and restore (backup.c) and the app (app.c,
 * which includes ui.c). The engine and the panel's helpers are fm1.toml's "o2" units (dsp/gm.c, the replacement bank
 * dsp/bankmix*.c, gmctl.c, gmlink.c, scope.c, lcdv.c, anim.c, keyled.c and Sonivox EAS, dsp/eas/), their own units.
 *
 * THE REPLACEMENT BANK (23 GM instruments from GeneralUser GS and FluidR3_GM, THIRD-PARTY-NOTICES.md): two parts, as
 * the release builds them. The application section (res/bankmix-app.bin) is compiled in by the app's own generator
 * (fm1.toml gen: tools/bankmix/gen_app.py -> bankmix_app_data.h). The resource region (fm1.toml resources =
 * res/bankmix.bin) is what the installer writes to 0x97000 after the firmware; here it is built in (plat_res over
 * build.py's fm1_res_data.h, as fm1-base's host simulator and browser emulator have it): always there, so the bank is
 * whole from the first boot. The region's own transfer (res.c, the installer's write) is not built.
 *
 * USB SYSEX (APP_SYSEX_BYTE): on the device felucca-bsp's usb.c hands every SysEx byte from USB to app_sysex_byte
 * (F0 and F7 too, realtime left out, another status ends the frame) before its frame collector: GM System On, GM
 * reset and Master Volume reach the engine that way. plat_glue.h's midi_in gives SysEx packets to the managers'
 * collector only; this unit's fm1core_pl_midi_in (below, the descriptor's midi_in) feeds app_sysex_byte the same
 * bytes in the same order first, then hands the packet to plat_glue.h's (renamed fm1core_gm1_pl_midi_in). APP_SYSEX's
 * app_sysex takes no frame (GM-1's own says so: it is there for plat_usb_session).
 *
 * Its version (APP_VERSION) and package identity (FELUCCA_ID) are build.py --release 0.6.1's (the release's
 * gm1-0.6.fwsc): "0.6.1" and FM-1_79000601 (fm1.toml id_prefix FM-1_79 + 00 06 00); core_gm1.cmake derives both.
 *
 * What differs from the device:
 *   - no radio (Bluetooth MIDI on fm1-base's own stack is not built, as in every fm1base core: REC held changes the
 *     saved Bluetooth switch, nothing connects); APP_QUIET (the radio's first second) is never needed;
 *   - app_render's overload guard (plat_ticks24 around the render, four voices shed past 85 % of the block) never
 *     fires: simulated time has no render load;
 *   - the splash is skipped, as the plat glue does; no TRS jack, no USB audio (fm1.toml has none either).
 *
 * THE MANAGERS (core-glue/plat/plat_sx.h): fm1-base's main loop (main_fm1.c fm1_main) gives each SysEx frame to the
 * screen reader (announce.c, 7D 53 52), the log readout (7D 4C 47: "no crash recorded", then "end") and the remote
 * control (7D 4C 43); a frame none took goes to ota_service (the M-UPGRADE handshake) and usb_cmd: backup (0x42,
 * streamed by bu_step) and restore (0x41, RESTORE FROM USB? SEL / HOME; the service waits on a coroutine). The update
 * key F0 22 24 35 7F F7 and UBOOT's F0 22 24 35 7D F7 are not taken (plat_sx.h). */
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
#error "APP_VERSION: build.py --release's (core_gm1.cmake)"
#endif
#ifndef FELUCCA_ID
#error "FELUCCA_ID: the package identity (core_gm1.cmake)"
#endif
#define FM1B_BACKUP 1                     /* fm1.toml backup = true */
#define FM1B_RES 1                        /* fm1.toml resources = "res/bankmix.bin": built in (above) */
#define FM1B_CPU2 0                       /* (fm1.toml has no cpu2) */
#define FM1CORE_PL_SX 1                   /* the managers' SysEx (core-glue/plat/plat_sx.h) */
#define FM1CORE_PL_SX_CORO 1              /* (a restore waits for the host and for SEL: the service's coroutine) */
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
 * ms, the wait (the watchdog fed: the coroutine yields), the update's staging area (OTA_AREA; backup.c keeps its
 * journal record there) on the NOR image. The update's own steps (ota_session: its screen, its commit) are never
 * reached here */
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1core_pl_sx_send(p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_pl_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_pl_sxi); }
#include "../../cores/gm-1/base/bsp/chip/ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int fm1core_gm1_ota_in(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    if (!fm1core_gm1_ota_in(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fm1nor_erase(off);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!fm1core_gm1_ota_in(off, n))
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
static uint8_t backup_streaming(void);
static int ann_wire_send(const uint8_t *p, uint32_t n)   /* never waits: no room (nobody reading), a backup
                                                          * streaming: not sent (unity.c's) */
{
    if (backup_streaming())
        return -1;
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

#include "backup.c"
/* unity.c's hooks for backup.c (fm1-base's "backup and restore" section, on the core's HAL: the same statements) */
static uint8_t backup_streaming(void) { return bu.on; }
static int rs_fetch(uint32_t addr, uint8_t *dst, uint32_t n) { return ota_read(addr, dst, n); }
static int rs_note(uint32_t addr)                   /* (past the question: no session deadline, 3 tries) */
{
    uint8_t b[8];
    ota_deadline = 0;
    return ota_read(addr, b, 8);
}
static int rs_playing(void) { return app_backup_playing() != 0; }
static void rs_screen(const char *a, const char *b)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    sys_box(0, 92, 240, SYS_S, a, C_WHITE, 1);
    if (b)
        sys_box(0, 124, 240, SYS_S, b, C_HI, 1);
}
static void rs_begin(void)                          /* a backup is coming: patient now (5 s a read, 2 min in all) */
{
    app_panic();
    ota_try_ms = 5000u;
    ota_deadline = ota_now_ms() + 120000u;
}
static void rs_show(uint32_t pct)
{
    char b[8];
    uint32_t i = 0;
    if (pct >= 100u)
        b[i++] = '1';
    if (pct >= 10u)
        b[i++] = (char)('0' + pct / 10u % 10u);
    b[i++] = (char)('0' + pct % 10u);
    b[i++] = '%';
    b[i] = 0;
    if (!pct)
        lcd_fill(0, 0, 240, 240, C_BLACK);
    sys_box(0, 92, 240, SYS_S, "RESTORE", C_WHITE, 1);
    sys_box(0, 124, 240, SYS_S, b, C_HI, 1);
}
static int rs_ask(void)                             /* SEL yes, HOME no; playing or 60 s: no. The hand's buttons only */
{
    uint32_t t0 = fm1_ms, was = plat_buttons() & ~mirror_in_buttons() & ~remote.btn;
    rs_screen("RESTORE FROM USB?", "SEL yes   HOME no");
    sys_box(0, 156, 240, SYS_S, APP_BACKUP_WHAT, C_GRAY, 1);
    ann_say("Restore from USB? It " APP_BACKUP_WHAT ". SEL: yes. HOME: no.", 0, ANN_NOW | ANN_KEEP);
    while (fm1_ms - t0 < 60000u) {
        uint32_t b = plat_buttons() & ~mirror_in_buttons() & ~remote.btn, down = b & ~was;
        fm1_wdt_feed();
        was = b;
        if (down >> B_SEL & 1u)
            return 1;
        if ((down >> B_HOME & 1u) || rs_playing())
            return 0;
    }
    return 0;
}
static void rs_reload(void)
{
    app_panic();
    app_backup_restored();
}
static int rs_rec_erase(void) { return ota_erase(RS_REC); }
static int rs_rec_prog(uint32_t off, const void *src, uint32_t n) { return ota_prog(RS_REC + off, src, n); }
static int rs_rec_read(uint32_t off, void *dst, uint32_t n) { return ota_fread(RS_REC + off, dst, n); }
static int bu_room(void)                            /* the SysEx ring empty: a frame goes in whole (a host is there) */
{
    return !fm1sx_out_queued(&fm1core_pl_sxo);
}
static int bu_send(const uint8_t *p, uint32_t n) { return ota_wire_send(p, n); }
static void bu_flush(void) { app_backup_flush(); }
static void bu_hold(int on) { app_backup_hold(on); }

/* the resource region (fm1.toml resources: the replacement bank's region part) built in, as fm1-base's host simulator
 * and browser emulator have it (plat_host.c's plat_res over build.py's fm1_res_data.h) */
#include "fm1_res_data.h"
const uint8_t *plat_res(uint32_t *len)
{
    if (len)
        *len = (uint32_t)sizeof fm1b_res_data;
    return fm1b_res_data;
}

#include "app.c"                          /* (the device's paths: PLAT_HOST off; app_expect is host-only) */
#undef __attribute__

/* ---------------------------------------------------------------- the managers' SysEx (plat_sx.h) --- */
/* main_fm1.c log_frame's answer on a unit that never crashed: one frame a line, F0 7D 4C 47 <ASCII> F7: "no crash
 * recorded", "end" last (GM-1 has no APP_LOG) */
static void fm1core_gm1_log_line(const char *t)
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
static int fm1core_gm1_log_frame(const uint8_t *p, uint32_t n)
{
    if (n < 3u || p[0] != 0x7Du || p[1] != 0x4Cu || p[2] != 0x47u)
        return 0;
    fm1core_gm1_log_line("no crash recorded");
    fm1core_gm1_log_line("end");
    return 1;
}
/* main_fm1.c usb_cmd: a frame in the update's framing that ota_service did not take: backup and restore (the mirror
 * and APP_USB_CMD are not built) */
static void fm1core_gm1_usb_cmd(uint32_t d)
{
    if (d < 7u || ota_dec[2] == 0x11u)
        return;
    if (d == 11u && ota_dec[2] == BU_REQ && bu_rd32(ota_dec + 6) == BU_MAGIC && flash_ok) {
        bu_start(app_backup_playing());   /* a backup to the host: streamed by bu_step, playing on */
        return;
    }
    if (d == 15u && ota_dec[2] == RS_REQ && flash_ok) {   /* a restore from the host */
        uint32_t len = ota_rd32(ota_dec + 6), crc = ota_rd32(ota_dec + 10);
        int begun = 0, rc;
        if (bu.on)
            bu_stop();                    /* (a backup streaming: given up) */
        ota_try_ms = 300u;                /* its head first: a host that does not answer costs a second */
        ota_deadline = ota_now_ms() + 3000u;
        rc = restore_rx(len, crc, &begun);
        ota_try_ms = 5000u;
        ota_deadline = 0;
        if (begun)
            app_ui_init();                /* the screen again (restored: everything reloaded) */
        app_say(rc == RS_E_PLAYING ? "STOP FIRST" : "RESTORE FROM USB",
                !rc ? "RESTORED" : rc == RS_E_PLAYING ? "then restore" : rc == RS_E_NO ? "NOTHING CHANGED" : "NOT RESTORED");
    }
}
#include "fm1base_remote.h"           /* the remote control, 7D 4C 43 (this fm1-base's: no lease) */
static int fm1core_gm1_sx_accept(const uint8_t *f, uint32_t n)   /* the frames a service of fm1_main reads */
{
    return fm1sx_is_mupg(f, n) || FM1CORE_PL_SX_READER(f, n) || fm1core_pl_sx_is(f, n, 0x4Cu, 0x47u) ||
           fm1core_pl_sx_is(f, n, 0x4Cu, 0x43u);
}
static void fm1core_gm1_sx_service(void)  /* main_fm1.c fm1_main, each pass */
{
    const uint8_t *p;
    uint32_t n;
    if (ota_frame_get(&p, &n) &&
        (ann_frame(p, n, fm1_ms) || fm1core_gm1_log_frame(p, n) || fm1core_fb_remote_frame(p, n) || app_sysex(p, n)))
        ota_frame_done();
    else
        fm1core_gm1_usb_cmd(ota_service());   /* M-UPGRADE handshake; backup and restore (other SysEx is dropped) */
    bu_step();                            /* a backup streaming to the host */
}
#define FM1CORE_PL_SX_ACCEPT fm1core_gm1_sx_accept
#define FM1CORE_PL_SX_SERVICE() fm1core_gm1_sx_service()
#define FM1CORE_PL_SX_WORK() (fm1core_pl_sxi.ready || bu.on)

/* ---------------------------------------------------------------- the hooks (plat_glue.h) --- */
#define FM1CORE_PL_NAME APP_NAME
#define FM1CORE_PL_UI_FRAME() app_frame()
#define FM1CORE_PL_UI_INPUT() app_input_only()
#define FM1CORE_PL_DIM_LEVEL (fm1core_fb_dim_lo ? FM1P_LED_FAINT : FM1P_LED_DIM)   /* the glow: DIM LO / HI */
#define FM1CORE_PL_DIM_ON 1               /* (plat_lights fills the dim plane only while glowing) */
#define FM1CORE_PL_MID_PLANE fm1_led_mid  /* plat_lights_mid's steady mid level */
#define FM1CORE_PL_PALETTE APP_PALETTE
#define FM1CORE_PL_DEFAULT_MASTER 512     /* -> master_pos 2048, plat_fm1.c's (the gain APP_GAIN(2048)) */

static void fm1core_pl_flash_boot(void)  /* fm1_main: a restore's commit cut short by a power loss finished */
{
    rs_boot();
    ota_boot_cleanup();
}
static void fm1core_pl_app_boot(void)    /* base/device/main_fm1.c fm1_main */
{
    app_init();                           /* the settings, the replacement bank, the GM engine */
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
/* the lazy save now: ui.c's (the settings 1.5 s after a change, once no voice sounds, no key is held and nothing came
 * in for 2 s) without its waits, through app_backup_flush (no "SAVED" message); while a voice sounds, a key is held or
 * a USB backup runs: deferred */
static int fm1core_pl_sync(void)
{
    if (!set_dirty)
        return 1;
    if (gm_voices || ui.keys || save_held)
        return 0;
    app_backup_flush();
    return !set_dirty;
}
static void fm1core_pl_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "synth %u voices %u kbd_ch %u dirty %u", (unsigned)synth_ok, (unsigned)gm_voices,
             (unsigned)set.kbd_ch + 1u, (unsigned)set_dirty);
}

#define fm1core_pl_midi_in fm1core_gm1_pl_midi_in   /* plat_glue.h's, behind the SysEx bytes' hook (below) */
#include "../plat/plat_glue.h"
#undef fm1core_pl_midi_in

/* felucca-bsp usb.c midi_in_event / sysex_byte: every SysEx byte from USB to the app (APP_SYSEX_BYTE) as it comes,
 * before the frame collector; realtime left out, another status ends the frame unseen. A packet plat_glue.h refuses
 * ("no room, retry": a managers' request waits) is not given to the app either, so no byte is seen twice */
static uint8_t fm1core_gm1_sx_on;
static void fm1core_gm1_sx_byte(uint8_t b)
{
    if (b >= 0xF8u)
        return;
    if ((b & 0x80u) && b != 0xF0u && b != 0xF7u) {
        fm1core_gm1_sx_on = 0;
        return;
    }
    app_sysex_byte(b);
    if (b == 0xF0u)
        fm1core_gm1_sx_on = 1;
    else if (b == 0xF7u)
        fm1core_gm1_sx_on = 0;
}
int fm1core_pl_midi_in(uint32_t pkt)
{
    const uint32_t cin = pkt & 15u, st = (pkt >> 8) & 0xFFu;
    if (fm1core_halted())
        return 1;
    if (fm1sx_in_would_refuse(&fm1core_pl_sxi, pkt))
        return 0;
    if (cin >= 4u && cin <= 7u) {
        const uint32_t nb = cin == 4u || cin == 7u ? 3u : cin == 6u ? 2u : 1u;
        uint32_t k;
        for (k = 0; k < nb; k++)
            fm1core_gm1_sx_byte((uint8_t)(pkt >> (8u * (k + 1u))));
        return fm1core_gm1_pl_midi_in(pkt);
    }
    if (cin == 0xFu && st < 0xF8u && (fm1core_gm1_sx_on || st == 0xF0u)) {
        fm1core_gm1_sx_byte((uint8_t)st);   /* a SysEx byte alone (CIN 0xF): the device keeps it out of the app's queue */
        return fm1sx_in_pkt(&fm1core_pl_sxi, pkt);
    }
    if (st >= 0x80u && st < 0xF8u)
        fm1core_gm1_sx_on = 0;            /* channel / system common also ends SysEx */
    return fm1core_gm1_pl_midi_in(pkt);
}
#include "exit_end.h"
