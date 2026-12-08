/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM1_GTA core's descriptor: the family's (fw_desc.h), over core_fm1gta.c's entry points. No boot guard (the
 * device's is the platform's, fm1.c, not in the core). The second button is SEL, as foma's fm1.h names it (BTN_SEL) */
#define FM1CORE_FW_P gta
#define FM1CORE_FW_NAME "FM1_GTA"
#define FM1CORE_FW_REPO "https://github.com/mlwilki/FM1_GTA"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"
#include "fw_desc.h"
