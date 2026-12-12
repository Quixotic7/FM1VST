/* SPDX-License-Identifier: GPL-3.0-only */
/* FM-1 Multiverse: one instrument's unit (multiverse_i_<key>.c defines MV_APP_SYM, then includes this), as
 * tools/build_combo.py compiles each: mv/mv_wrap.c over the instrument's unchanged firmware/src (ktea.c, its engine,
 * its world), the platform from shared/. multiverse.cmake puts a copy of that firmware/src without the platform files
 * first on the quote path (as build_combo.py copies it to build/inst/<key>), then shared/ and mv/. In the instrument's
 * units the platform's names are static (MVS) and the host's state is the launcher's (MV_INSTRUMENT,
 * multiverse_host.c); mv_wrap.c hands the launcher its app_main, app_audio and LCD_IDLE (MV_APP_SYM). */
#define DINGHY_HOST 1
#define MV_INSTRUMENT 1
#define MVS static
#define APP_VER "0.1"                     /* tools/build_combo.py build_app: -DAPP_VER="0.1" */
#include "dinghy_pre.h"
#include "mv_wrap.c"
#include "exit_end.h"
