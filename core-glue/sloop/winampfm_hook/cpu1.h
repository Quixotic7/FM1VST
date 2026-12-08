/* SPDX-License-Identifier: GPL-3.0-only */
/* winampFM is on SLOOP 2.6's line with one core: its felucca.c has no cpu1.c and its tree no cpu1.h (fx.c renders every
 * part itself). sloop_firmware.h (FM1CORE_SL_SLOOP) includes "cpu1.h" and "cpu1.c": these stand-ins (-iquote,
 * core_winampfm.cmake) are all there is. Nothing in the firmware hands a job to a second core. */
#pragma once
