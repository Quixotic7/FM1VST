/* SPDX-License-Identifier: GPL-3.0-only */
/* The fm1dock core's stand-in for fm1-dock's hal/fm1_uart.h (overlaid by core_fm1dock.cmake), which dock.c includes
 * for the DIN / TRS jack's MIDI in (UART1 DMA into a ring dock.c reads by content). The plugin's MIDI reaches the core
 * as USB-MIDI: the jack's ring stays as dock.c fills it at boot (0xFF, nothing received). */
#pragma once
#include <stdint.h>
static void fm1_uart1_midi_init(volatile uint8_t *ring, uint32_t n) { (void)ring; (void)n; }
static void fm1_uart1_rx_take(void) {}
