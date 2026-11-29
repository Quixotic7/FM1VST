/* SPDX-License-Identifier: GPL-3.0-only */
/* CRT-4's firmware/src/dsp/crt4.c (with the consoles' engines and effects it includes) as its own unit, as the
 * firmware's build compiles it (tools/build.py O2_UNITS), unmodified */
#define EN_HOST 1
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#include "crt4.c"
