/* SPDX-License-Identifier: GPL-3.0-only */
/* The XMOD core's descriptor: the family's (fw_desc.h), over core_xmod.c's entry points. No boot guard (a core boots
 * once per power-on: core_xmod.c). The second button is SEL on XMOD (its README's controls: the block selection) */
#define FM1CORE_FW_P xm
#define FM1CORE_FW_NAME "XMOD"
#define FM1CORE_FW_REPO "https://github.com/KotMorderca/XMOD"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"
#include "fw_desc.h"
