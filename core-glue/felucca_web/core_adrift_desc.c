/* SPDX-License-Identifier: GPL-3.0-only */
/* The Adrift core's descriptor: the family's (fw_desc.h), over core_adrift.c's entry points. No boot guard (the
 * device's is platform_fm1.c's, not in the app this glue drives). The second button is SEL (platform_fm1.c: SCL/SEL
 * opens the EXC page) */
#define FM1CORE_FW_P adr
#define FM1CORE_FW_NAME "Adrift"
#define FM1CORE_FW_REPO "https://github.com/romainguy/adrift"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"
#include "fw_desc.h"
