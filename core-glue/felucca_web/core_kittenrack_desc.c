/* SPDX-License-Identifier: GPL-3.0-only */
/* The Kitten Rack core's descriptor: the family's (fw_desc.h), over core_kittenrack.c's entry points. No boot guard
 * (a core boots once per power-on: core_kittenrack.c). The second button is SEL (panel.c BTN_SEL, as Matryoshka) */
#define FM1CORE_FW_P kr
#define FM1CORE_FW_NAME "Kitten Rack"
#define FM1CORE_FW_REPO "https://github.com/BlackKittenDevices/kitten-rack"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"
#include "fw_desc.h"
