/* SPDX-License-Identifier: GPL-3.0-only */
/* The Burger Studio core (https://github.com/perawoga2-coder/Fm1sampa, the pinned, unmodified submodule
 * cores/burger-studio, felucca-bsp and Felucca-Engines in its tree): Maker Hip's sampler workstation on Felucca 1.8.2
 * (the SAMPLE row, SAMPLING / SAMPLE FX, the looper, ROCK LIVE, the AMBIENT engine), driven by the family's glue
 * (fw_core.h) through felucca_web_burger.c. The looper's takes are written by editor.c (burger_bounce_write) on the
 * glue's flash stand-ins, so FM1CORE_FW_EDITOR_C is needed. The device build's defaults (release.yml sets none).
 * No Tier 2 parameter map: the panel only, as the other forks. */
#define FM1CORE_FW_P bu
#define FM1CORE_FW_WEB_C "felucca_web_burger.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/burger-studio/firmware/src/editor.c"   /* the editor's / app's SysEx, the looper */
#define FM1CORE_FW_OTA_C "../../cores/burger-studio/firmware/bsp/chip/ota.c"    /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_4627"      /* BURGER_ID (tools/build.py --release) */
#include "fw_core.h"
