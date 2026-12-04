/* SPDX-License-Identifier: GPL-3.0-only */
/* The ABYSS core's descriptor: the family's (fw_desc.h), over tentacle_glue.h's entry points. No boot guard (the
 * device's is fm1_cstart's, not run here) */
#define FM1CORE_FW_P abyss
#define FM1CORE_FW_NAME "ABYSS"
#define FM1CORE_FW_REPO "https://github.com/Tentacletunes/abyss"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"
#include "fw_desc.h"
