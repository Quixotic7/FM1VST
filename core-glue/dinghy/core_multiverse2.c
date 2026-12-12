/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 Multiverse Vol. 2 core: the launcher's unit (multiverse_glue.h says how the combined firmware is put
 * together here). Two instruments, each its own unit (multiverse_i_blot.c, multiverse_i_pr0blem.c); the picker list is
 * multiverse.cmake's mv_list.h (tools/build_combo.py VOLS["vol2"]). */
#define FELUCCA_ID "FM-1_934200"          /* tools/build_combo.py VOLS["vol2"]: the package identity */
#include "multiverse_glue.h"
