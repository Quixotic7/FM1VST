/* SPDX-License-Identifier: GPL-3.0-only */
/* Chimes' firmware/src/app/cherry_scene.c as its own unit, as its tools/build.py builds it (O2_UNITS: -O2, no fused
 * multiply-add: the FPU flags' -ffp-contract=off), unmodified */
#define OM_HOST 1
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#include "app/cherry_scene.c"
