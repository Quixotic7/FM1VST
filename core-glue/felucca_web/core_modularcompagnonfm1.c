/* SPDX-License-Identifier: GPL-3.0-only */
/* The Modular Compagnon FM-1 core (https://github.com/bunglesociety/modular-compagnon-fm1, the pinned, unmodified
 * submodule cores/modular-compagnon-fm1 with its Felucca-Engines submodule): Bungle Society's fork of Felucca 1.6.1,
 * sixteen Modular Town sounds (the VILLE engine), an arpeggiator, a gliding echo, the tape and a companion living in
 * the screen. Its browser unit, web/emu/felucca_web.c, is Felucca's: it builds plain Felucca. So, as Modular Koi's (the
 * same author, the same tree), it is driven by the family's glue (fw_core.h) with the fm1c board's flags
 * (core_modularcompagnonfm1.cmake: MODULAR_ONE, FELUCCA_SLICE=0, as tools/build.py BOARD=fm1c), Modular Compagnon's
 * own files included after the editor (core_modularcompagnonfm1_ui.h) and main.c's MODULAR_ONE loop
 * (FM1CORE_FW_WEB_MS). The second core off, the idle LED animation in. No Tier 2 parameter map: the panel only.
 * Version and identity as BOARD=fm1c tools/build.py --release 0.9.3 builds the release
 * (modular-compagnon-fm1-0.9.3.fwsc): "MC 0.9.3 BETA", FELUCCA_ID "FM-1_893" (OWN_ID, fixed across releases). */
#define FM1CORE_FW_P mc
#define FM1CORE_FW_WEB_C "../../cores/modular-compagnon-fm1/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/modular-compagnon-fm1/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/modular-compagnon-fm1/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_893"                                                             /* (build.py OWN_ID fm1c) */
/* The controls, the tape's book and the companion (felucca.c includes them under MODULAR_ONE, before main.c; the
 * author's web/emu/felucca_web.c does not, its browser unit being Felucca's): main.c's calls declared here, the files
 * themselves included after the editor (core_modularcompagnonfm1_ui.h, FM1CORE_FW_EDITOR_AFTER: its flash stand-ins). */
static void m1_init(void);
static void m1_boot(void);
static void m1_input(void);
static void m1_service(void);
static void m1_leds(void);
static void m1_draw(void);
#define FM1CORE_FW_EDITOR_AFTER "core_modularcompagnonfm1_ui.h"
#define FM1CORE_FW_WEB_MS mc_web_ms                      /* main.c's MODULAR_ONE loop (core_modularcompagnonfm1_ui.h) */
#include "fw_core.h"
