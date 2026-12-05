/* SPDX-License-Identifier: GPL-3.0-only */
/* The FIENDBOX core (https://github.com/emilystgeist/fiendbox, the pinned, unmodified submodule cores/fiendbox):
 * bemily's demon synth, a fork of GHOULBOX (Jason Persinger's dungeon synth, itself Felucca 1.4.1) with ideas and
 * drawing code from JIANT FM: five power-on scenes, the FIEND palette, familiars and the coven, the BYTE / FLOAT waves,
 * DRUM-X. Its browser unit, web/emu/felucca_web.c, is GHOULBOX's (MENU > USB SERIAL kept, FELUCCA_CDC 1, as its
 * felucca.c), driven by the family's glue (fw_core.h) as core_ghoulbox.c drives GHOULBOX's; the same differences from
 * the device: GHOULBOX's boot guard (a second failed boot starts the USB RESCUE) is not emulated, and the browser's
 * chord overlay is the page's. The device build (build_device.sh) leaves SLICE out: FELUCCA_SLICE 0 here too
 * (core_fiendbox.cmake).
 * The identity: tools/build.py PRODUCT, FM-1_66605, which the device build stamps (-DFELUCCA_ID) and its ota.c
 * answers; the release commit (0fdd617, "FM-1_666005 identity") wrote FM-1_666005 in felucca.c and the loader but
 * FM-1_66605 in build.py, so the app is FM-1_66605 and only the update loader says FM-1_666005. */
#define FM1CORE_FW_P fb
#define FM1CORE_FW_WEB_C "../../cores/fiendbox/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_EDITOR_C "../../cores/fiendbox/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/fiendbox/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_66605"                                             /* (tools/build.py PRODUCT) */
#include "fw_core.h"
