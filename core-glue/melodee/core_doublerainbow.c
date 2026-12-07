/* SPDX-License-Identifier: GPL-3.0-only */
/* The Double Rainbow core: Double Rainbow's firmware (https://github.com/joshbartlettband-web/Double-Rainbow, a
 * game-like firmware for ages ten and up on Melodee 0.13.1, by Josh Bartlett; the pinned, unmodified submodule
 * cores/Double-Rainbow at v1.1) built as one translation unit with the melodee family's glue:
 *   doublerainbow_fw.c        the emu_fw_* hooks (power-on, the 1 ms tick, the UI frame, audio, MIDI)
 *   doublerainbow_firmware.h  the include list (hostsim.c's sound side, the HAL, audio.c, the UI with dr.c, storage,
 *                             the SysEx)
 *   melodee_hal.h             the HAL on the host (the family's)
 *   melodee_glue.h            the ABI entry points (the family's: fm1core_me_*)
 * exit() / atexit() are redirected as in the Melodee core (core_melodee.c). */
#include <stdio.h>
#include <stdlib.h>                       /* first: its exit / atexit prototypes must not see the macros */
#include <string.h>
#include "fm1core.h"
#include "version.h"
#include "exit.h"                         /* exit / atexit -> fm1core_exit / fm1core_atexit (common/exit.h) */
#include "env.h"                          /* getenv -> NULL: no environment in a core (common/env.h) */

#include "doublerainbow_fw.c"

#include "exit_end.h"

#include "melodee_glue.h"                 /* the ABI entry points (fm1core_me_*) */
