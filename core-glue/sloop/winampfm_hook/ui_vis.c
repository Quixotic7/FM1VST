/* SPDX-License-Identifier: GPL-3.0-only */
/* winampFM builds no ui_vis.c (its felucca.c leaves SLOOP's visualiser out: the file is in its tree, not compiled; its
 * own visualisers are ui_winamp.c's): sloop_firmware.h's "ui_vis.c" (FM1CORE_SL_SLOOP) finds this empty file first
 * (-iquote, core_winampfm.cmake) */
