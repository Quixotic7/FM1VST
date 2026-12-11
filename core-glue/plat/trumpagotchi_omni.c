/* SPDX-License-Identifier: GPL-3.0-only */
/* Trumpagotchi's firmware/src/dsp/omni.c (the keyboard and bongo voices, the footsteps and the twelve recorded
 * reactions of dsp/voice_bank.h) as its own unit (as the firmware builds it: tools/build.py O2_UNITS, -O2, no fused
 * multiply-add), unmodified */
#define OM_HOST 1
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#include "dsp/omni.c"
