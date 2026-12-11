/* SPDX-License-Identifier: GPL-3.0-only */
/* 386DX's firmware/src/app/speech.c as its own unit, as tools/build.py compiles it (O2_UNITS), unmodified; DX_HOST as
 * its browser build (tools/build_web.py): no .pool section, the speech job run in place (no second core) */
#pragma clang diagnostic ignored "-Weverything"
#pragma STDC FP_CONTRACT OFF
#define DX_HOST 1
#include "../../cores/386-DX-FM1-KaraokeBot/firmware/src/app/speech.c"
