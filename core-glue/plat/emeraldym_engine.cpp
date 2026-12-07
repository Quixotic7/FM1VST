/* SPDX-License-Identifier: GPL-3.0-only */
/* Emerald YM's engine (firmware/src/ym/ym_engine.cpp: the YM2612 through ymfm, the DAC drums, the PSG, the effects and
 * the generative sequencer; MIT) as its own unit, as the firmware's build compiles it (tools/build.py O2_UNITS),
 * unmodified. Its placement attributes (.ym_control, .ym_pitch, .audio_hot.fx, .pool: the device's RAM / XIP map)
 * become alignments here (Mach-O takes no ELF section names). */
#define section(x) aligned(4)
#include "ym_engine.cpp"
