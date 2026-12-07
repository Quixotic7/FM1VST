/* SPDX-License-Identifier: GPL-3.0-only */
/* The Modular One core's descriptor: the family's (fw_desc.h), over core_modularone.c's entry points. No boot guard
 * (a core boots once per power-on: core_modularone.c) */
#define FM1CORE_FW_P mo
#define FM1CORE_FW_NAME "Modular One"
#define FM1CORE_FW_REPO "https://github.com/bunglesociety/modular-one"
#define FM1CORE_FW_BOOTGUARD 0
#include "fw_desc.h"
