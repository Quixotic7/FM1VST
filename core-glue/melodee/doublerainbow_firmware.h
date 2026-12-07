/* SPDX-License-Identifier: GPL-3.0-only */
/* The firmware the Double Rainbow core runs: the ONE include list (included once, by doublerainbow_fw.c), from the
 * unmodified submodule cores/Double-Rainbow (v1.1). Double Rainbow is Melodee 0.13.1 (keremimo/melodee, its tag
 * v0.13.1 is an ancestor of the pin) with its own app on top (firmware/src/dr.c with dr_arp.c, dr_name.c; seq.c's
 * keyboard modes; main.c's dr_splash / dr_boot / dr_frame). Melodee 0.13.1's device unit (firmware/src/melodee.c) has
 * Melodee 0.11's include list: no dual core (no audio_worker.h), fx.c and slicer.c in the place of 1.4's mix.c. This
 * follows that unit as the firmware's own browser build does (web/emu/melodee_web.c: tests/hostsim.c's sound side,
 * then audio.c, the UI with dr.c after ui_layer.c, the storage), on the family's HAL (melodee_hal.h) as
 * melodee_firmware.h does for Melodee 1.5.1.
 *
 * The build options are the 1.1 release's (.github/workflows: ./build.sh --release 1.1-dr, melodee.c's defaults):
 * MELODEE_FLASH 1, MELODEE_UART 1 (TRS MIDI IN's parser; no UART here, nothing arrives on it), MELODEE_ICONS default.
 * Built out (hardware), as in the Melodee core: MELODEE_OTA (usb.c's SysEx plumbing and the update entry: the
 * managers' frames come through the glue's transport below), MELODEE_USB_AUDIO, MELODEE_CDC. The version and the
 * identity are the release's (build.py --release 1.1-dr: MELODEE_VERSION "v1.1-dr", MELODEE_ID FM-1_696 + 1 1).
 *
 * THE MANAGERS' SYSEX: as melodee_firmware.h: the firmware's own editor.c (the web editor's FL protocol, the general
 * preset frames 7D 4D 4C, the Prophet's Sequential frames; Double Rainbow adds the NAME record) and ota.c (the
 * M-UPGRADE identity, common/sysex_ota.h; its update never runs) on core-glue/common/sysex.h. */

/* ------------------------------------------------ the build options --- */
#include <stddef.h>
#include <stdint.h>
#define MELODEE_OTA 0                                 /* (melodee.c's defaults are 1: hardware) */
#define MELODEE_USB_AUDIO 0
#define MELODEE_CDC 0
#define MELODEE_UART 1                                /* (as released: TRS MIDI IN, its parser; no UART here) */
#define MELODEE_VERSION "v1.1-dr"                     /* build.py --release 1.1-dr ("v" + the release) */
#define MELODEE_ID "FM-1_69611"                       /* build.py --release 1.1-dr: FM-1_696 + 1 + 1 */

/* ------------------------------------------------------ the clock --- */
/* TIMER4 at 24 MHz (hal/fm1_time.h); MIDI in stamped in its ticks as on the device (melodee.c, and the firmware's
 * browser build: "MIDI_TIME_NOW() web_ticks"), not hostsim's milliseconds */
#define FM1_TICKS_PER_US 24u
static uint32_t fm1_ticks(void);
#define MIDI_TIME_NOW() fm1_ticks()
#define MIDI_TICKS_PER_MS (1000u * FM1_TICKS_PER_US)

/* ------------------------------------------------ sound, MIDI, sequencer --- */
#include "nor.h"                                  /* (core-glue/common) */
#define EMU_FLASH_SIZE FM1NOR_SIZE
#define emu_flash fm1nor_image
#define main hostsim_main
#include "../../cores/Double-Rainbow/tests/hostsim.c"
#undef main

/* ------------------------------------------------------------ the HAL --- */
/* hal/fm1_input.h's fm1_input_edges hands out the button RELEASES since the last call too (fm1_in.released): dr.c
 * tells a tap of ARP or SEQ from a hold by them (dr_frame). The family's HAL gives none (Melodee 1.5's UI takes
 * none), so its function is renamed away and this one, fed by doublerainbow_fw.c's tick, takes its place */
#define fm1_input_edges fm1core_dr_hal_input_edges_unused
#include "melodee_hal.h"
#undef fm1_input_edges
static uint32_t host_released;                    /* release edges since the last take (emu_fw_tick) */
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t p = host_pressed;
    if (released)
        *released = host_released;
    host_pressed = host_released = 0;
    return p;
}
static void fm1_audio_stop(void) {}               /* (dr.c / the UBOOT paths: the DMA, nothing here) */
#include "../../cores/Double-Rainbow/firmware/src/audio.c"   /* fm1_alnk0_irq: the audio ISR, called per block */

/* --------------------------------------------------------------------- UI --- */
#define MELODEE_FLASH 1                               /* storage.c on the NOR image: settings, projects, presets */
#include "../../cores/Double-Rainbow/firmware/src/gfx.c"
#include "../../cores/Double-Rainbow/firmware/src/panel.c"
#include "../../cores/Double-Rainbow/firmware/src/ui.c"
#include "../../cores/Double-Rainbow/firmware/src/icons.c"
#include "../../cores/Double-Rainbow/firmware/src/ui_graph.c"
#include "../../cores/Double-Rainbow/firmware/src/ui_draw.c"
#include "../../cores/Double-Rainbow/firmware/src/ui_menu.c"
#include "../../cores/Double-Rainbow/firmware/src/ui_input.c"
#include "../../cores/Double-Rainbow/firmware/src/ui_layer.c"
#include "../../cores/Double-Rainbow/firmware/src/dr.c"   /* Double Rainbow: the splash, the cast, the codex, the
                                                            * ear trainer, TRACE (with dr_arp.c, dr_name.c) */

/* --------------------------------------------- storage, presets, projects --- */
#include "../../cores/Double-Rainbow/firmware/hal/fm1_flash_id.h"   /* FL_JEDEC_OK (project.c persist_boot) */
#include "../../cores/Double-Rainbow/firmware/src/storage.c"
#include "../../cores/Double-Rainbow/firmware/src/upreset.c"
#include "../../cores/Double-Rainbow/firmware/src/project.c"
#include "../../cores/Double-Rainbow/firmware/src/cz_store.c"
#include "../../cores/Double-Rainbow/firmware/src/fm6_store.c"

/* -------------------------------------------- the managers' SysEx (above) --- */
#include "sysex.h"                                    /* (core-glue/common) */
static fm1sx_in_t fm1core_me_sxi;                     /* the request waiting for the main loop (usb.c sx_frame) */
static fm1sx_out_t fm1core_me_sxo;                    /* the replies, CIN 4..7 packets (usb.c sx_out_q) */
static int fm1core_me_sx_accept(const uint8_t *f, uint32_t n)   /* the frames ed_service / ota_service take */
{
    return fm1sx_is_fl(f, n) || fm1sx_is_mupg(f, n) ||
           (n >= 3u && f[0] == 0x7Du && f[1] == 0x4Du && f[2] == 0x4Cu) ||   /* upreset.c general_sysex_frame */
           (n >= 2u && f[0] == 0x01u && (f[1] == 0x31u || f[1] == 0x32u));    /* editor_prophet.c p5_native_frame */
}
static int ota_wire_send(const uint8_t *p, uint32_t n) { return fm1sx_send(&fm1core_me_sxo, p, n); }
static int ota_frame_get(const uint8_t **p, uint32_t *n) { return fm1sx_frame(&fm1core_me_sxi, p, n); }
static void ota_frame_done(void) { fm1sx_done(&fm1core_me_sxi); }
#define FM1SX_OTA_TRANSPORT_DONE 1
#define SXQ FM1SX_OUT_PKTS
#define so_w (fm1core_me_sxo.w)
#define so_r (fm1core_me_sxo.r)
#define FM1SX_OTA_C "../../cores/Double-Rainbow/firmware/src/ota.c"
#define FM1SX_OTA_IN fm1core_me_sxi
#define FM1SX_OTA_OUT fm1core_me_sxo
#define FM1SX_OTA_MS() fm1_ms
#include "sysex_ota.h"
#define ED_BK_FLASH_PTR(off) ((const uint8_t *)fm1nor_image + (off))   /* (editor_backup.c: the flash as XIP reads it) */
#include "../../cores/Double-Rainbow/firmware/src/editor.c"  /* the web editor's SysEx */
#undef so_w
#undef so_r
