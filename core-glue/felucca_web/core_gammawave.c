/* SPDX-License-Identifier: GPL-3.0-only */
/* The Pocket GammaWave core (https://github.com/fvalente/GammaWave-FM1, tag v1.2.1-GW = 8bf1a12, the pinned,
 * unmodified submodule cores/GammaWave-FM1): Frederic Valente's (ShadowTune, GammaWave Audio) fork of JIANT FM, itself
 * a Felucca fork, whose browser unit, web/emu/felucca_web.c (the one its emulator.yml builds for the author's page),
 * is driven by the family's glue (fw_core.h). After core_jiant.c, whose notes hold here but for:
 *   - no fifth LED plane (fm1_led_hi): the tree's HAL has JIANT's four (lit, dim, breath, mid).
 * Still as JIANT: the session's random macros (session_dice) take the web unit's default seed, 1 (no host clock in a
 * core); MENU > RESTORE LAST is OFF by default (PREF_RESTORE_ON). */
#ifndef FM1CORE_GAMMAWAVE_SEED
#define FM1CORE_GAMMAWAVE_SEED 1u
#endif
#define FM1CORE_FW_P gw
#define FM1CORE_FW_WEB_C "../../cores/GammaWave-FM1/web/emu/felucca_web.c"
#define FM1CORE_FW_BEFORE_BOOT() web_seed(FM1CORE_GAMMAWAVE_SEED)
#define FM1CORE_FW_RESTORE_ON() ((ui_prefs & PREF_RESTORE_ON) != 0)
#define FM1CORE_FW_EDITOR_C "../../cores/GammaWave-FM1/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/GammaWave-FM1/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_981"       /* tools/build.py PRODUCT: Pocket GammaWave's own identity, every release */
#include "fw_core.h"
