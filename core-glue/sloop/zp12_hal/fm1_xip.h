/* SPDX-License-Identifier: GPL-3.0-only */
/* zp12 core: the XIP window on the core's NOR image (common/nor.c fm1nor_image), in place of the simulator's
 * sim/hal/fm1_xip.h (its own 1 MiB array): found first on the include path (core_zp12.cmake) */
#pragma once
#include <stdint.h>
#include "fm1_cc.h"
#include "nor.h"
#define FM1_XIP(off) ((uintptr_t)(fm1nor_image + ((uint32_t)(off) & 0xFFFFFu)))
FM1_INLINE const uint8_t *fm1_xip_ptr(uint32_t off) { return (const uint8_t *)FM1_XIP(off); }
