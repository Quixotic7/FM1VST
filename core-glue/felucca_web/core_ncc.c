/* SPDX-License-Identifier: GPL-3.0-only */
/* The NCC core, Novation Circuit Companion (https://github.com/fenderberg/fm1-nc-companion, tag v0.7 = cfb735f, the
 * pinned, unmodified submodule cores/fm1-nc-companion with its Felucca-Engines submodule): Fenderberg's Felucca 1.6.1
 * fork, a two-part synth for the Novation Circuit Tracks (parts L and R on MIDI channels 1 and 2, the Circuit's
 * macros as CCs), whose browser unit, web/emu/felucca_web.c, is driven by the family's glue (fw_core.h) as Felucca
 * 1.6.1's. The core id: ncc (short; the Hub matches by repository). What differs from Felucca's unit:
 *   - built with FELUCCA_LIVEUI=1, as the release (tools/ncc_dev.sh release: FELUCCA_LIVEUI=1 tools/build.py
 *     --release 0.7): main.c maps ui_input / ui_leds / ui_draw to NCC's live UI (live_ui.c), and the web unit's frame,
 *     included after main.c, takes the same mapping;
 *   - NCC_DEMO is not set (the page's fake Circuit, web/emu/ncc_demo.c, never on the device): without MIDI the core
 *     is quiet but for the keys, as the FM-1 with nothing plugged in;
 *   - the editor service is the tree's editor.c (with editor_ncc.c), its web manager's protocol.
 * Version and identity as the release builds them: FELUCCA_VERSION "v0.7" (felucca.c's default says v1.6.1),
 * FELUCCA_ID "FM-1_707" (build.py: NCC's FM-1_7XY range). */
#define FM1CORE_FW_P ncc
#define FM1CORE_FW_WEB_C "../../cores/fm1-nc-companion/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/fm1-nc-companion/firmware/src/editor.c"   /* the web manager's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/fm1-nc-companion/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_707"                                                      /* (build.py --release 0.7) */
#include "fw_core.h"
