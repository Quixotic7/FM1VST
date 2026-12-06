/* SPDX-License-Identifier: GPL-3.0-only */
/* The Sillage core (https://github.com/lelacnoir-lab/Sillage, the pinned, unmodified submodule cores/Sillage): T-TAURI's
 * eight-track groovebox, a fork of Skiff (illuminus5) on Felucca, whose browser unit, web/emu/felucca_web.c, is driven
 * by the family's glue (fw_core.h) as core_skiff.c drives Skiff's. The FM-1 board (recompiler-fm1.sh: build.py
 * --board fm1, no new flag). What differs from Skiff's unit:
 *   - the web unit's second-core stand-ins (C1_ON 1, C1_RUN 0: the two-core voice budget in one thread);
 *   - the 3 s Sillage splash before the first frame (main.c SILLAGE_SPLASH_MS);
 *   - chain_simple.c (Sillage's linked A-B-C-D parts, up to 256 steps) is in the device unit (felucca.c) but neither in
 *     web/emu/felucca_web.c nor in tests/hostsim.c: it is included here, after the web unit, as felucca.c includes it
 *     after main.c; no other device file is missing.
 * Version and identity as the release (recompiler-fm1.sh: build.py --board fm1 without --release): FELUCCA_VERSION
 * "Sillage 3.8" (felucca.c's own default), FELUCCA_ID FM-1_946380 (build.py PRODUCT; RELEASE_NOTES_3.8.md "USB
 * identity: FM-1_946380"; felucca.c's own fallback FM-1_946221 is not the release's). */
#define FM1CORE_FW_P sil
#define FM1CORE_FW_WEB_C "../../cores/Sillage/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 0
#define FM1CORE_FW_EDITOR_C "../../cores/Sillage/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/Sillage/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_946380"                                          /* (tools/build.py PRODUCT) */
#include "fw_core.h"
#include "../../cores/Sillage/firmware/src/chain_simple.c"                /* (felucca.c, after main.c) */
