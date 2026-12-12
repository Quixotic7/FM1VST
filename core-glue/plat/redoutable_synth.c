/* SPDX-License-Identifier: GPL-3.0-only */
/* Redoutable's firmware/src/dsp/synth.c (the 64 voices, the stereo delay, chorus, reverb and DJ filter) as its own
 * unit, as the firmware builds it (tools/build.py: every dsp/*.c at -O2, no fused multiply-add; host/build_host.sh and
 * web/emu/build.sh: -DOM_HOST), unmodified */
#define OM_HOST 1
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#include "dsp/synth.c"
