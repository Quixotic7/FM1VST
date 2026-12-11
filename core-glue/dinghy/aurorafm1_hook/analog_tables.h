/* SPDX-License-Identifier: GPL-3.0-only */
/* Aurora core (core_aurorafm1.c): MIDI out. GR!MM 2.0.2's firmware/src/fm1_web.c drops it (its midi_send is a no-op:
 * the page has no MIDI out), so the name is pointed at the glue here, after fm1_web.c has defined it: dsp.c, the first
 * file aurora.c includes after platform.c (the web shim), includes "analog_tables.h", which finds this file first (the
 * -iquote directory of core_aurorafm1.cmake); aurora.c's calls (the keys' notes out) then reach the glue. The real
 * header (GR!MM's firmware/gen) follows. As core-glue/dinghy/grimm_hook/ does for GR!MM itself. */
#define midi_send fm1core_aur_midi_send
static void fm1core_aur_midi_send(uint32_t st, uint32_t d1, uint32_t d2);
#include_next "analog_tables.h"
