/* SPDX-License-Identifier: GPL-3.0-only */
/* The Demake core's descriptor: the family's (fw_desc.h), over core_demake.c's entry points. No boot guard (the
 * device's is the platform's, not in the core this glue drives). The second button is SEL (dmk.h B_SEL) */
#define FM1CORE_FW_P dm
#define FM1CORE_FW_NAME "Demake"
#define FM1CORE_FW_REPO "https://github.com/InigoHernandez/demake-synth"
#define FM1CORE_FW_BOOTGUARD 0
#define FM1CORE_FW_SCL "SEL"
#include "fw_desc.h"
