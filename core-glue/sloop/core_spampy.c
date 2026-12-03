/* SPDX-License-Identifier: GPL-3.0-only */
/* SPAMPY (https://github.com/Spampy-Droid/SPAMPY-0.0-r949, the pinned submodule cores/spampy): a SLOOP 2.7.1 fork
 * (its felucca.c has SLOOP's include list; main.c is SLOOP's before 2.8.3's second-core bar), so the SLOOP-family
 * glue (sloop_core.c) runs it as SLOOP. Its own engines (PROPHET, CZ, SID, OBERVAVE, WAVETABLE, DRONE), the scenes and
 * the five games come in through those units (engines.c, ui_draw.c, ui_input.c, ui_menu.c). */
#define FM1CORE_SL_FW 1                   /* FM1CORE_SL_SLOOP (sloop_firmware.h) */
#include "sloop_core.c"
