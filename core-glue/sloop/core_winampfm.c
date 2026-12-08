/* SPDX-License-Identifier: GPL-3.0-only */
/* winampFM Synth 0.12 (https://github.com/hericdk/winampFM, the pinned submodule cores/winampFM, tag v0.12 = 8b34321;
 * its firmware tree one level down, cores/winampFM/firmware): Winamp 2.x-style screens over SLOOP 2.6, one core. Its
 * felucca.c is SLOOP's without cpu1.c and ui_vis.c and with ui_winamp.c after ui_menu.c (winampfm_hook/, -iquote),
 * and its main.c plays its power-on lights and jingle (winampfm_hook/main.c), so the SLOOP-family glue (sloop_core.c)
 * runs it as SLOOP. The identity: felucca.c's default FM-1_900 (sloop_sx.h; the release is a plain ./build.sh, as the
 * Hub's winampfm says), the version string ui.c's "winampFM 0.12". Credit (the author's request, README):
 *     Features from winampFM Synth by Hericdk (github.com/hericdk/winampFM) */
#define FM1CORE_SL_NO_ED_MASTER 1          /* (SLOOP 2.6) no LIVE page level: main.c reads the MASTER pot only */
#define FM1CORE_SL_FW 1                   /* FM1CORE_SL_SLOOP (sloop_firmware.h) */
#include "sloop_core.c"
