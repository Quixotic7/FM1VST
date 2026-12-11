/* SPDX-License-Identifier: GPL-3.0-only */
/* The JIANT BYTE core (https://github.com/juanjiant-bit/JIANT-BYTE, the pinned, unmodified submodule cores/JIANT-BYTE):
 * bytebeat, floatbeat and formula engines on JIANT FM V10.7.37 (itself Felucca 1.1.5.1 with SLOOP's song system),
 * whose browser unit, web/emu/felucca_web.c (JIANT FM's design: the boot with prefs_update, session_dice, song_poll
 * in the frame; BYTE adds the stems tap, AUDIO IN, the simulated Bluetooth swarm), is driven by the family's glue
 * (fw_core.h), as core_jiant.c drives JIANT FM's. As JIANT FM's:
 *   - the session's random macros (session_dice) take the page's seed (web_seed): the core gives the web unit's own
 *     default, 1, always (FM1CORE_JIANTBYTE_SEED), so a run is deterministic (no host clock is read in a core);
 *   - a fifth LED plane, fm1_led_hi (a brighter steady level than mid);
 *   - MENU > RESTORE LAST is OFF by default (PREF_RESTORE_ON): no autosave until it is turned on.
 * The web editor's own exports (FELUCCA_WEB_EDITOR: editor-api.h, formula-api.h, pm-api.h, for JIANT Studio's
 * emulator page) are left out, as the author's native build does: the editor talks to this core over MIDI SysEx
 * (firmware/src/editor.c, below), as to the FM-1. */
#ifndef FM1CORE_JIANTBYTE_SEED
#define FM1CORE_JIANTBYTE_SEED 1u
#endif
#define FM1CORE_FW_P jb
#define FM1CORE_FW_WEB_C "../../cores/JIANT-BYTE/web/emu/felucca_web.c"
#define FM1CORE_FW_BEFORE_BOOT() web_seed(FM1CORE_JIANTBYTE_SEED)
#define FM1CORE_FW_RESTORE_ON() ((ui_prefs & PREF_RESTORE_ON) != 0)
#define FM1CORE_JIANTBYTE_HI_LEVEL 160u    /* fm1_led_hi: between MID and lit, as JIANT FM's */
#define FM1CORE_FW_LED(c, r, lv)                                                                             \
    do {                                                                                                     \
        if (((fm1_led_hi[c] >> (r)) & 1u) && (lv) < FM1CORE_JIANTBYTE_HI_LEVEL)                              \
            (lv) = FM1CORE_JIANTBYTE_HI_LEVEL;                                                               \
    } while (0)
#define FM1CORE_FW_EDITOR_C "../../cores/JIANT-BYTE/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/JIANT-BYTE/firmware/src/ota.c"         /* the M-UPGRADE identity */
/* the editor's screen mirror (SCREEN 78 / SCREEN_DATA 79, editor_screen.c): on the FM-1 lcd.c (FELUCCA_OTA builds)
 * owns scr_on and hands every strip it sends to scr_rows; a host build has no lcd.c (SCR_HAS_LCD 0: SCREEN answers
 * "not here" and the editor hides its Screen button). Here SCR_HAS_LCD 1 with lcd.c's flag, and the web unit's
 * lcd_fill / lcd_blit (statics of its own) draw into web_fb, so after each host frame the whole frame goes to
 * scr_rows, row by row, which sends only the rows whose hash changed, as the device does. The device's send waits up
 * to 200 ms for USB to drain (a full ring there: the mirror stops); the glue's reply ring is whole-or-nothing with no
 * one draining it inside a frame, so a row goes only while the ring has room for its worst case (240 pixels of 3
 * bytes and two frame headers: < 300 packets); the rows left are still unsent (their hash not taken), the next frame
 * sends them, from the row this one stopped at (a screen that moves everywhere is sent whole, in turn) */
#define SCR_HAS_LCD 1
static unsigned char scr_on;
static unsigned fm1core_jb_scr_r0;      /* the row the next frame's pass starts at */
#define FM1CORE_JIANTBYTE_SCR_ROOM 320u
#define FM1CORE_FW_AFTER_FRAME()                                                                             \
    do {                                                                                                     \
        uint32_t k_, r_;                                                                                     \
        for (k_ = 0; scr_on && k_ < 240u; k_++) {                                                            \
            r_ = (fm1core_jb_scr_r0 + k_) % 240u;                                                            \
            if (FM1SX_OUT_PKTS - (fm1core_fw_sxo.w - fm1core_fw_sxo.r) < FM1CORE_JIANTBYTE_SCR_ROOM) {       \
                fm1core_jb_scr_r0 = r_;                                                                      \
                break;                                                                                       \
            }                                                                                                \
            scr_rows(0, r_, 240, 1, web_fb + r_ * 240u, 240, 0);                                             \
        }                                                                                                    \
    } while (0)
#define FELUCCA_ID "FM-1_909"       /* tools/build.py PRODUCT: the installer's packages (emulator.yml: build.py, no --release) */
#include "fw_core.h"
