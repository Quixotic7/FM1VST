/* SPDX-License-Identifier: GPL-3.0-only */
/* CS-1's computer-side driver for the cs1 core (core_cs1.c), in place of its tests/host.c. platform.c includes
 * tests/fake_fm1.h (the fake FM-1 the browser and the host share: the panel, the screen, the MIDI in queue, the RAM
 * settings and bank, the second core as a serial call) and then, under DINGHY_HOST, "../../tests/host.c" by a
 * relative path: that file is a program (a script, a WAV, PPM files, main(), exit at its end), so core_cs1.cmake maps
 * the path to this file with clang's -ivfsoverlay (as core_aurora.cmake does); the firmware tree stays unmodified.
 * What host.c supplies, here:
 *   platform_poll  the coroutine's yield (dinghy_pre.h): one pass of app_loop per device millisecond. The clock
 *                  (fm1_ms), the panel and the audio are the glue's (tick, hal_in, the ISR), not the poll's
 *   midi_send      a USB-MIDI packet into the glue's out queue (platform.c's midi_send: CIN = status >> 4)
 * (CS-1's platform.c has no midi_sysex, unlike AURORA's.) After Dinghy's tests/host.c (zvenson) and CS-1's
 * (twochannels), GPL-3.0-only. */
static void platform_poll(void) { fm1core_dg_poll(); }
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2) { fm1core_dg_midi_out(st, d1, d2); }
