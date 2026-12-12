/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 Multiverse Vol. 1 core: the launcher's unit (multiverse_glue.h says how the combined firmware is put
 * together here). Ten instruments, each its own unit (multiverse_i_<key>.c); the picker list is multiverse.cmake's
 * mv_list.h (tools/build_combo.py VOLS["vol1"]). */
#define FELUCCA_ID "FM-1_934100"          /* tools/build_combo.py VOLS["vol1"]: the package identity */
#include "multiverse_glue.h"
