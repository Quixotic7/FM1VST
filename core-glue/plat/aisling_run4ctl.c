/* SPDX-License-Identifier: MIT */
/* AISLING's vendored RUN4 CTL SDK 0.2.1 (Eugen Schott, MIT: firmware/src/run4ctl/LICENSE-MIT): run4ctl.c as its own
 * unit, as the firmware's build compiles it (tools/build.py OS_UNITS), unmodified. (The device's shim/string.h is for
 * its toolchain without C library headers: here the real one.) */
#pragma clang diagnostic ignored "-Weverything"
#include "run4ctl.c"
