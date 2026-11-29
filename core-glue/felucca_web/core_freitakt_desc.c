/* SPDX-License-Identifier: GPL-3.0-only */
/* The FREITAKT core's descriptor: the family's (fw_desc.h), over core_freitakt.c's entry points. No boot guard (the
 * simulator FREITAKT's unit is built on has no bootguard record) */
#define FM1CORE_FW_P frt
#define FM1CORE_FW_NAME "FREITAKT"
#define FM1CORE_FW_REPO "https://github.com/StripedBear/freitakt"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"              /* (the panel's print, and FREITAKT's manual and screens; B_NAME: SCL) */
#include "fw_desc.h"
