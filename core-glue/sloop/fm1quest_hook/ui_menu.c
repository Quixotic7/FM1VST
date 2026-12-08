/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1 Quest's own interface, where its felucca.c has it (-iquote: core_fm1quest.cmake): sloop_firmware.h includes
 * "ui_menu.c" and finds this first; the firmware's own ui_menu.c is the next one on the path. Its felucca.c:
 *   ui_layers.c, ui_menu.c, ui_quest.c, ui_input.c */
#include_next "ui_menu.c"
#include "ui_quest.c"        /* PARTY, BOSS, DUEL, REC, DUNGEON, KIT, layers, EQUIP, WEATHER, INN (and its own units) */
