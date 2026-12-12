/* SPDX-License-Identifier: GPL-3.0-only */
/* OPLBend Tracker's firmware/amber/main.cpp (the pinned, unmodified submodule), built with the firmware's own C library renamed
 * (oplbend_rename.h) and the plugin's host options, FM1_HOST (core_oplbendtracker.cmake) */
#include "oplbend_rename.h"
extern "C" int obt_tracker_main(void);   /* (main(), renamed: C linkage, as fm1_host.c calls it) */
#include "../../cores/OPLBend-Tracker/firmware/amber/main.cpp"
