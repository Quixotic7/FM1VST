/* SPDX-License-Identifier: GPL-3.0-only */
/* BB-BOB's three banks, as the R51 full package (BB-BOB-r51-full.fwsc, tools/embed_banks.py) installs them in the
 * FM-1's flash beside the application: the timbre bank at 0xA0000 (release/timbres.bank), the show / voice bank at
 * 0xB4000 (release/voice.bank: Bob's recorded calls and the show's pictures) and the art bank at 0xE8000
 * (release/art.bank). The files are the pinned repository's, checked against R51-RELEASE.json's SHA-256s by
 * core_bbbob.cmake; core_bbbob.c preloads them into the NOR image. They are not covered by the firmware's GPL
 * (LICENSING.md: character art, historical recordings, fonts and musical editions keep their separate rights). */
const unsigned char fm1core_bbbob_timbres[] = {
#embed FM1CORE_BBBOB_TIMBRES
};
const unsigned char fm1core_bbbob_voice[] = {
#embed FM1CORE_BBBOB_VOICE
};
const unsigned char fm1core_bbbob_art[] = {
#embed FM1CORE_BBBOB_ART
};
const unsigned fm1core_bbbob_timbres_len = sizeof fm1core_bbbob_timbres;
const unsigned fm1core_bbbob_voice_len = sizeof fm1core_bbbob_voice;
const unsigned fm1core_bbbob_art_len = sizeof fm1core_bbbob_art;
