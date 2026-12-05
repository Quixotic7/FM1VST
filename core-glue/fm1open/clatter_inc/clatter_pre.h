/* SPDX-License-Identifier: GPL-3.0-only */
/* Force-included (-include) into each CLATTER Pocket engine, panel and sequencer unit of the clatter core, in the
 * place of the FM-1 build's -include pocket_fm1_config.h (core_clatter.cmake): the same file, after the one thing
 * that is the chip's: its ring barrier (csync, a PI32 instruction) is a compiler barrier here (one thread). */
#ifndef CLATTER_PRE_H
#define CLATTER_PRE_H
#define POCKET_BARRIER() __asm__ volatile("" ::: "memory")
#include "pocket_fm1_config.h"
#endif
