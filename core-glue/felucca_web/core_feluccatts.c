/* SPDX-License-Identifier: GPL-3.0-only */
/* The Felucca-TTS core (https://github.com/substatica/Felucca-TTS, the pinned, unmodified submodule cores/Felucca-TTS
 * with its engines and felucca-bsp submodules): substatica's unofficial fork of Felucca 1.8.3 that speaks the screen,
 * for blind and low-vision musicians (firmware/tts, an MIT formant speech engine on the NRL letter-to-sound rules;
 * firmware/src/a11y.c, its hooks into the screen, buttons and audio; announce.c, the FM-1 Screen Reader's SysEx).
 * Its own browser unit, web/emu/felucca_web.c, is Felucca 1.8.1's with the speech built in (FELUCCA_A11Y 1,
 * a11y_init at boot, a11y_frame in the loop, as main.c on the device), driven by the family's glue (fw_core.h) as
 * core_felucca.c drives Felucca's. The speech plays through the FM-1's own audio, so it is in the core's output.
 * Version and identity as the release (tools/build.py --release 1.8.3-tts3, its release notes): FELUCCA_VERSION
 * "v1.8.3-tts3" (core_feluccatts.cmake), FELUCCA_ID FM-1_918 ("FM-1_9" X Y: Felucca 1.8.x's identity). */
#define FM1CORE_FW_P ft
#define FM1CORE_FW_WEB_C "../../cores/Felucca-TTS/web/emu/felucca_web.c"
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/Felucca-TTS/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/Felucca-TTS/firmware/bsp/chip/ota.c"    /* the M-UPGRADE identity (felucca-bsp's) */
#define FELUCCA_ID "FM-1_918"       /* tools/build.py --release 1.8.3-tts3: FM-1_9XY (release notes: "as Felucca 1.8.3") */
#include "fw_core.h"
