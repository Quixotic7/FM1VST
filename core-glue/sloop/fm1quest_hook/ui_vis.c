/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1 Quest builds no ui_vis.c (its felucca.c leaves SLOOP's visualiser out; ui_draw.c has its own no-op vis_shown /
 * vis_draw): sloop_firmware.h's "ui_vis.c" (FM1CORE_SL_SLOOP) finds this empty file first (-iquote,
 * core_fm1quest.cmake) */
