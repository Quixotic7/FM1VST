/* SPDX-License-Identifier: GPL-3.0-only */
/* The Cardbox core's descriptor: the family's (fw_desc.h), over core_cardbox.c's entry points. No boot guard (the
 * device's is main.c fm1_cstart's, not in this host build) */
#define FM1CORE_FW_P cb
#define FM1CORE_FW_NAME "Cardbox"
#define FM1CORE_FW_REPO "https://github.com/alex32125/cardbox"
#define FM1CORE_FW_BOOTGUARD 0
#include "fw_desc.h"
