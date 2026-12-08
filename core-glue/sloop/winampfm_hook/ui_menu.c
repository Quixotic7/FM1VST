/* SPDX-License-Identifier: GPL-3.0-only */
/* winampFM's player screen, where its felucca.c has it (-iquote: core_winampfm.cmake): sloop_firmware.h includes
 * "ui_menu.c" and finds this first; the firmware's own ui_menu.c is the next one on the path. Its felucca.c:
 *   ui_layers.c, ui_menu.c, ui_winamp.c, ui_input.c */
#include_next "ui_menu.c"
#include "ui_winamp.c"       /* winampFM: the player screen */
