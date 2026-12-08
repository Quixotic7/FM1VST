/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1 Quest build 43 (https://github.com/hericdk/fm1-quest, the pinned submodule cores/fm1-quest): a SLOOP 2.8.4 fork
 * whose felucca.c is SLOOP's without ui_vis.c and with ui_quest.c after ui_menu.c (fm1quest_hook/, -iquote), and
 * whose main.c plays its power-on lights and phrase (fm1quest_hook/main.c), so the SLOOP-family glue (sloop_core.c)
 * runs it as SLOOP, on its two cores (the jobs inline). Credit (the author's request, README):
 *     FM1 Quest · Hericdk · https://fm1.quest */
#define FM1CORE_SL_C1_BAR 1                /* (on SLOOP 2.8.4) fm1_cpu1_bar / fm1_cpu1_halt / fm1_c1_mb (sloop_hal.h) */
#define FM1CORE_SL_FW 1                   /* FM1CORE_SL_SLOOP (sloop_firmware.h) */
#include "sloop_core.c"
