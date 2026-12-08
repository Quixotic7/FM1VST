/* SPDX-License-Identifier: GPL-3.0-only */
/* winampFM has no second core (see cpu1.h here): sloop_fw.c's power-on calls cpu1_boot (FM1CORE_SL_SLOOP), which does
 * nothing, as the firmware's main.c starts no core 1 */
static void cpu1_boot(void) {}
