/* SPDX-License-Identifier: GPL-3.0-only */
/* BB1's sound library, as the author's installer writes it to the FM-1's flash at 0xA0000 (core_bb1.c preloads it
 * into the NOR image): the v2.4 release's asset (RELEASE-BUILD-PINS.json sound_library), downloaded by
 * core_bb1.cmake from the release and checked against the SHA-256 the release and the pins give. The library is not
 * covered by the firmware's GPL: it keeps its own distribution terms (BIG-BEAT-LICENSING.md, LICENSING.md). */
const unsigned char fm1core_bb1_sounds[] = {
#embed FM1CORE_BB1_SOUNDS_FILE
};
const unsigned fm1core_bb1_sounds_len = sizeof fm1core_bb1_sounds;
