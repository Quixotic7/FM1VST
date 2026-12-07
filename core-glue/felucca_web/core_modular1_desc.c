/* SPDX-License-Identifier: GPL-3.0-only */
/* The Modular-1 core's descriptor: the family's (fw_desc.h), over core_modular1.c's entry points. No boot guard
 * (a core boots once per power-on: core_modular1.c). The second button is SEL on Modular-1 (main.c BTN_SEL, its
 * manual: "SEL: NEXT VOICE") */
#define FM1CORE_FW_P m1
#define FM1CORE_FW_NAME "Modular-1"
#define FM1CORE_FW_REPO "https://github.com/wiggismodular/modular-1"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"
#include "fw_desc.h"
