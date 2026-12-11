/* SPDX-License-Identifier: GPL-3.0-only */
/* Chimes' sample bank, which its dsp/pearled_bank.S puts in the image with .incbin
 * (firmware/assets/pearled-aluminum.ima: twelve IMA ADPCM strikes of its own Pearled Aluminum instrument), here a C
 * array made at configure time by chimes_bank.py (core_chimes.cmake): the same bytes, 4-byte aligned. */
#include <stdint.h>
#include "pearled_bank_data.h"
__attribute__((aligned(4))) const uint8_t pearled_bank_data[FM1CORE_CHIMES_BANK_BYTES] = FM1CORE_CHIMES_BANK_INIT;
