/* SPDX-License-Identifier: GPL-3.0-only */
/* COLD CASE's own units, where its felucca.c has them (-iquote: core_coldcase.cmake): sloop_firmware.h includes
 * "ui_menu.c" and finds this first; the firmware's own ui_menu.c is the next one on the path. Its felucca.c:
 *   ui_layers.c, cases.c, ui_menu.c, stakeout.c, lean.c, ui_input.c */
#include "cases.c"           /* the factory cases (MENU > CASE) */
#include_next "ui_menu.c"
#include "stakeout.c"        /* STAKEOUT, the city on its own */
#include "lean.c"            /* leaning into the keys */
