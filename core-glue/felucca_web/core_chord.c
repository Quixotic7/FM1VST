/* SPDX-License-Identifier: GPL-3.0-only */
/* The fm1-chord core (https://github.com/math0ne/fm1-chord, tag v0.3 = 377235d, the pinned, unmodified submodule
 * cores/fm1-chord): math0ne's chord machine on Felucca 1.0.1 (white keys play the scale's chords, then strum them;
 * black keys change them; play / strum / lead / drone / arp / repeat modes, a 16-step chord sequencer, drum pads and
 * loops, a 4-layer looper, Chord Hiro, the ear trainer; hui.c over Felucca's UI). Felucca 1.0.1 had no browser
 * unit, so this core is the family's glue (fw_core.h) over the glue's own unit for this tree, felucca_web_chord.c
 * (Felucca 1.8.1's design, cut back to the 1.0.1 HAL, with fm1-chord's main.c boot and loop). The core id is the
 * Firmware Hub's. What differs from Felucca's unit:
 *   - no music autosave (1.0.1 has none): flash_sync writes the settings (and with them hui.c's live state and the
 *     presets, settings_persist.c) only (FM1CORE_FW_SYNC_MUSIC 1);
 *   - no power-on LED sweep, no breath or mid LED planes (the 1.0.1 HAL has two).
 * Version and identity as the release workflow builds v0.3 (./build.sh --release 0.3): FELUCCA_VERSION "v0.3"
 * (felucca.c's own default says v1.0), FELUCCA_ID "FM-1_903" (build.py: FM-1_9XY). */
#define FM1CORE_FW_P ch
#define FM1CORE_FW_WEB_C "felucca_web_chord.c"   /* the glue's unit for this tree (Felucca 1.0.1 has none) */
#define FM1CORE_FW_SYNC_MUSIC() 1               /* (no autosave of the music in 1.0.1) */
#define FM1CORE_FW_EDITOR_C "../../cores/fm1-chord/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/fm1-chord/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_903"                                               /* (build.py --release 0.3) */
#include "fw_core.h"
