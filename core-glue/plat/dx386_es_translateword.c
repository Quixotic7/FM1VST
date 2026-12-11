/* SPDX-License-Identifier: GPL-3.0-or-later */
/* 386DX: eSpeak NG's src/libespeak-ng/translateword.c as tools/prepare_espeak.py patched it (build/espeak/src), its own unit as tools/build.py compiles it
 * (-include firmware/src/app/espeak_port.h; DX_HOST as the firmware's browser build, tools/build_web.py) */
#pragma clang diagnostic ignored "-Weverything"
#define DX_HOST 1
#include "espeak_port.h"
#include "../../cores/386-DX-FM1-KaraokeBot/build/espeak/src/translateword.c"
