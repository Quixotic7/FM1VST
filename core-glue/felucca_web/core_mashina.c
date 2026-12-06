/* SPDX-License-Identifier: GPL-3.0-only */
/* The MASHINA core (https://github.com/MishaMashinaMM/mashina-fm1-fw, the pinned, unmodified submodule
 * cores/mashina-fm1-fw): Misha Mashina's six-track live-performance sound module, a fork of JIANT FM (Felucca 1.1.5.1
 * with SLOOP's song system) without the song sequencer (FELUCCA_NO_SEQUENCER 1): MIDI routing per track, splits and
 * velocity zones, four drum engines, 32 USER + 96 LIBRARY preset slots, 8 projects x 4 sections. Its browser unit,
 * web/emu/felucca_web.c, is driven by the family's glue (fw_core.h) as core_jiant.c drives JIANT's, with the same hooks
 * (the page's seed, the fifth LED plane, MENU > RESTORE LAST off by default). Built as the author's published emulator
 * (.github/workflows/emulator.yml: MASHINA_EMU_REFS=1 MASHINA_EMU_LIB96=1, EMU_VERSION=v1.0; core_mashina.cmake), so
 * the presets and projects are the release's reference layout (FELUCCA_LIB32, FELUCCA_PROJECT_REFS, 96 LIBRARY slots).
 * What differs from the device (tools/build.py --release 1.0):
 *   - no Bluetooth MIDI (the device's MASHINA_BLE_EXPERIMENT stack, fetched from Melodee at build time): no radio
 *     here; the author's emulator only simulates a BLE link (MASHINA_EMU_BLE, whose decoder is the fetched source),
 *     left out (0): the two BLE controllers' channel banks are not there, USB / TRS MIDI is;
 *   - the second core's render is built off in the web unit (FELUCCA_DUAL_CORE 0), as JIANT's;
 *   - the reference layout's flash sits in the web unit's NOR array (no clean-install format step, no OTA).
 * Identity and version as the release: FELUCCA_ID FM-1_917 (tools/build.py --release 1.0: "v1.0 must not reuse v0.10
 * identity"), FELUCCA_VERSION "v1.0". The USB product string is usb.c's: "MASHINA". */
#ifndef FM1CORE_MASHINA_SEED
#define FM1CORE_MASHINA_SEED 1u
#endif
#define FM1CORE_FW_P ma
#define FM1CORE_FW_WEB_C "../../cores/mashina-fm1-fw/web/emu/felucca_web.c"
#define FM1CORE_FW_BEFORE_BOOT() web_seed(FM1CORE_MASHINA_SEED)
#define FM1CORE_FW_RESTORE_ON() ((ui_prefs & PREF_RESTORE_ON) != 0)
#define FM1CORE_MASHINA_HI_LEVEL 160u      /* fm1_led_hi: lit on a third of the mid phases, between MID and lit */
#define FM1CORE_FW_LED(c, r, lv)                                                                             \
    do {                                                                                                     \
        if (((fm1_led_hi[c] >> (r)) & 1u) && (lv) < FM1CORE_MASHINA_HI_LEVEL)                                \
            (lv) = FM1CORE_MASHINA_HI_LEVEL;                                                                 \
    } while (0)
#define FM1CORE_FW_EDITOR_C "../../cores/mashina-fm1-fw/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/mashina-fm1-fw/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_917"       /* tools/build.py --release 1.0 */
#include "fw_core.h"
