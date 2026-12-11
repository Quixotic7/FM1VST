/* SPDX-License-Identifier: GPL-3.0-or-later */
/* 386DX: the Unicode character table subset (tools/prepare_espeak.py: build/espeak/unicode.c), its own unit as tools/build.py compiles it
 * (-include firmware/src/app/espeak_port.h; DX_HOST as the firmware's browser build, tools/build_web.py) */
#pragma clang diagnostic ignored "-Weverything"
#define DX_HOST 1
#include "espeak_port.h"
#include "../../cores/386-DX-FM1-KaraokeBot/build/espeak/unicode.c"
