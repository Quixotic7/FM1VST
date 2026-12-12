/* SPDX-License-Identifier: GPL-3.0-only */
/* The FMPC3000 core's descriptor: the family's (fw_desc.h), over core_fmpc3000.c's entry points. No boot guard (the
 * simulator FMPC3000's unit is built on has no bootguard record). The second button keeps the family's "SCL", the
 * name FMPC3000's manual gives it (docs/manual/06-panel.md) */
#define FM1CORE_FW_P fpc
#define FM1CORE_FW_NAME "FMPC3000"
#define FM1CORE_FW_REPO "https://github.com/jazzyrhythmer/fmpc3000"
#define FM1CORE_FW_BOOTGUARD 0
#include "fw_desc.h"
