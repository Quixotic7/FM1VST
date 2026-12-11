/* SPDX-License-Identifier: GPL-3.0-only */
/* The Switch Blade core (https://github.com/OllieNicklinUK/switchblade, the pinned, unmodified submodule
 * cores/switchblade): Ollie Nicklin's four-part groovebox on Felucca (eight synth machines, any four at once, BEAT-Z
 * drums, 16 scenes), whose browser unit, web/emu/felucca_web.c (its own, as web/emu/build.sh builds the Play page), is
 * driven by the family's glue (fw_core.h). The idle LED animation is there (ANIM_IDLE); one core, as the web unit
 * builds it. The web unit also carries the Play page's demo song (web_demo, demo_song.h): an export of the page only,
 * never called by the glue or the device's UI. Version and identity as tools/build.py --release 2.0 builds the
 * release (switchblade-2.0.fwsc): FELUCCA_VERSION "v2.0" (core_switchblade20.cmake; felucca.c's default says v0.1),
 * FELUCCA_ID FM-1_9420 (release builds are FM-1_94XY). */
#define FM1CORE_FW_P swb
#define FM1CORE_FW_WEB_C "../../cores/switchblade/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/switchblade/firmware/src/editor.c"   /* the editor protocol's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/switchblade/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_9420"                                                /* (build.py --release 2.0) */
#include "fw_core.h"
