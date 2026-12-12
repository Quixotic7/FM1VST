/* SPDX-License-Identifier: GPL-3.0-only */
/* OPLBend Tracker's firmware/src/tracker.c (the pinned, unmodified submodule), built with the firmware's own C library renamed
 * (oplbend_rename.h) and the plugin's host options, FM1_HOST (core_oplbendtracker.cmake) */
#include "oplbend_rename.h"
#define FELUCCA_ID "FM-1_804"             /* build.py --release: RELEASE_PRODUCT */
#define TK_VERSION "V0.4.1"               /* build.py --release 0.4.1: VERSION.upper() */
int obt_tracker_main(void);              /* (main(), renamed: firmware/amber/main.cpp) */
#include "../../cores/OPLBend-Tracker/firmware/src/tracker.c"
