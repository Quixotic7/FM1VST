/* SPDX-License-Identifier: GPL-3.0-only */
/* 386DX's firmware/src/dsp/music.c (the synth voices, the drum models and the reverb and master: MUSIC_UNITS as one
 * unit) as its own unit, as tools/build.py compiles it (O2_UNITS), unmodified */
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#define DX_HOST 1
#include "../../cores/386-DX-FM1-KaraokeBot/firmware/src/dsp/music.c"
