/* SPDX-License-Identifier: GPL-3.0-only */
/* Bark EP core (core_barkep.c): MIDI out. web/web_hal.c drops it (its midi_send is a no-op), so the unit renames
 * that definition (#define midi_send fm1core_bk_web_midi_send) and puts the name back here: rhodes.c (engine.c's
 * first include, the first file after platform.c that names a header) includes "rhodes_tables.h", which finds this
 * file first (the -iquote directory of core_barkep.cmake); the app's calls (notes.c, arp.c, seq.c, bark-ep.c) then
 * reach the glue's midi_send. The real header (firmware/gen) follows. As frodhes_hook/ for Frodhes. */
#undef midi_send
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2);
#include_next "rhodes_tables.h"
