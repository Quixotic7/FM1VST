/* SPDX-License-Identifier: GPL-3.0-only */
/* The BGIRL-FM1 core (https://github.com/track-forge/bgirl-fm1, the pinned, unmodified submodule cores/bgirl-fm1,
 * tag v0.0.2 = b4c033b, with its submodules felucca/firmware/engines and felucca/firmware/bsp): Doug Smith's electro
 * groovebox on Felucca 1.8.1 (felucca/). It ships Felucca 1.8.1's browser unit, felucca/web/emu/felucca_web.c (the
 * firmware's felucca.c list with the HAL replaced, its own device clock web_ms), so it is driven by the family's glue
 * (fw_core.h) as Felucca 1.8's is (core_felucca.c), built as the device's hardware asset profile
 * (core_bgirlfm1.cmake: BGIRL_PACK_DANCERS, BGIRL_MIAMI_SLOT):
 *   - the boot guard: main.c fm1_cstart's (a second failed boot in a row enters UBOOT), emulated by fw_core.h;
 *   - the idle LED animation: 1.2's (web_anim_idle), FM1CORE_FW_ANIM_IDLE;
 *   - the managers' SysEx: the firmware's own editor.c (the web editor's protocol, with BGIRL's additions: the Miami
 *     Bass slot's provisioning, SysEx 82, editor_miami.c) and the M-UPGRADE identity, felucca-bsp's chip/ota.c with
 *     FELUCCA_ID "FM-1_247101" (tools/build.py PRODUCT since b4c033b, the identity of every build, release or not);
 *   - the second core (Felucca's FELUCCA_CPU2): every web unit builds it off, one core. */
#define FM1CORE_FW_P bg
#define FM1CORE_FW_WEB_C "../../cores/bgirl-fm1/felucca/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/bgirl-fm1/felucca/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/bgirl-fm1/felucca/firmware/bsp/chip/ota.c"    /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_247101"                       /* (tools/build.py PRODUCT) */
#include "fw_core.h"
