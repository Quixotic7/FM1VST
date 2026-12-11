/* SPDX-License-Identifier: GPL-3.0-only */
/* The Araminta core (https://github.com/Wulgaren/Araminta, the pinned, unmodified submodule cores/Araminta):
 * Wulgaren's Felucca 1.5.1 fork (free take, punch-ins, DRUM-X, 13 engines, a chainable effects list, SEQ GENERATION
 * after Grids), whose browser unit, web/emu/felucca_web.c (its own, as web/emu/build.sh builds Try Araminta), is
 * driven by the family's glue (fw_core.h). The idle LED animation is there (ANIM_IDLE: MENU > ANIM IDLE); one core,
 * as the web unit builds it. Version and identity as tools/build.py --release 5.0 builds the release: FELUCCA_VERSION
 * "v5.0" (felucca.c's own), FELUCCA_ID FM-1_4250 (release builds are FM-1_42XY). */
#define FM1CORE_FW_P ara
#define FM1CORE_FW_WEB_C "../../cores/Araminta/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/Araminta/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/Araminta/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_4250"                                             /* (build.py --release 5.0) */
#include "fw_core.h"
