/* SPDX-License-Identifier: GPL-3.0-only */
/* Sillon's firmware/src/dsp/drone.c (the drone engine; it includes drone_fx.c, the delay, reverb and Live FX,
 * drone_plaits.c, drone_strings.c and Sillon's sillon.c: the Motif synth, the percussion and the sequencer) as its
 * own unit, as the firmware builds it (tools/build.py O2_UNITS, -O2, no fused multiply-add, -DOM_NO_STRINGS=1;
 * host/build_host.sh -DOM_HOST), unmodified */
#define OM_HOST 1
#define OM_PLAITS 1                     /* the Plaits engines (build.py's default; drone_plaits.c) */
#define OM_NO_STRINGS 1                 /* (build.py: Sillon replaced FX 3/3 Strings with Master Live FX) */
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#include "dsp/drone.c"
