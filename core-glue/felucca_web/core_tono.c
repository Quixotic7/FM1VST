/* SPDX-License-Identifier: GPL-3.0-only */
/* The Tono core (https://github.com/pietrobolcato/tono, the pinned, unmodified submodule cores/tono): Pietro Bolcato's
 * four-layer generative ambient instrument (formerly AMB+), a fork of JIANT FM (Juan Ignacio Antonucci) on Felucca.
 * The device is JIANT's tree built with AMBPLUS=1 (ambplus/build.sh): Tono's own HOME, layers, pieces, AMBO choir,
 * A22 pianos, the SAMPLE / SINE FM / SOFT PULSE engines and its splash. The tree's web/emu/felucca_web.c is JIANT's
 * browser unit, never built with AMBPLUS by its author (Tono's own player runs the .fwsc in fm1-emu), so this core
 * builds a build-tree copy of it (core_tono.cmake) with AMBPLUS 1 and what the device does under AMBPLUS that the
 * unit leaves out: amb_native.c before main.c (as felucca.c), the audio prepare / start split (tono_web_audio.h),
 * main.c's AMBPLUS boot (Acid Bloom under the splash, then the factory layers back; no autosave) and loop (no
 * autosave_poll) (tono_web_boot.h). Tono saves only on SAVE / REC, so flash_sync has no music to write
 * (FM1CORE_FW_SYNC_MUSIC 1). A22 is compiled into the unit (TONO_A22_EXTERNAL_DSP unset: the device builds the same
 * a22_dsp.c as a separate FPU object).
 * Version and identity as the release: TONO_RELEASE_VERSION "0.99.5-opt" (tono_version.h: the splash, the editor's
 * INFO), FELUCCA_VERSION felucca.c's default (ambplus/build.sh passes no --release), FELUCCA_ID FM-1_967 (tools/build.py:
 * every AMBPLUS package). */
#ifndef FM1CORE_TONO_SEED
#define FM1CORE_TONO_SEED 1u
#endif
#define AMBPLUS 1
#define FM1CORE_FW_P tono
#define FM1CORE_FW_WEB_C "tono_felucca_web.c"   /* (build tree: core_tono.cmake) */
#define FM1CORE_FW_BEFORE_BOOT() web_seed(FM1CORE_TONO_SEED)
#define FM1CORE_FW_RESTORE_ON() ((ui_prefs & PREF_RESTORE_ON) != 0)
#define FM1CORE_FW_SYNC_MUSIC() 1           /* (no autosave in Tono: SAVE / REC write the pieces) */
#define FM1CORE_TONO_HI_LEVEL 160u         /* fm1_led_hi: lit on a third of the mid phases, between MID and lit */
#define FM1CORE_FW_LED(c, r, lv)                                                                             \
    do {                                                                                                     \
        if (((fm1_led_hi[c] >> (r)) & 1u) && (lv) < FM1CORE_TONO_HI_LEVEL)                                   \
            (lv) = FM1CORE_TONO_HI_LEVEL;                                                                    \
    } while (0)
#define FM1CORE_FW_EDITOR_C "../../cores/tono/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/tono/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_967"       /* tools/build.py: AMBPLUS=1 packages */
#include "fw_core.h"
