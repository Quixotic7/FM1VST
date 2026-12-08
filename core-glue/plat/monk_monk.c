/* SPDX-License-Identifier: GPL-3.0-only */
/* MONK-1's firmware/src/dsp/monk.c (MonkSynth's voice, MIT) as its own unit (tools/build.py O2_UNITS: -O2, no fused
 * multiply-add), unmodified */
#define OM_HOST 1
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#include "dsp/monk.c"
