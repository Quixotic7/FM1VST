/* SPDX-License-Identifier: GPL-3.0-only */
/* The JIANT FM core (https://github.com/juanjiant-bit/JIANT, the pinned, unmodified submodule cores/JIANT): a Felucca
 * 1.1.5.1 fork with SLOOP's song system, whose browser unit, web/emu/felucca_web.c (Felucca 1.6's design: JIANT's
 * boot with prefs_update, the signature splash and session_dice, song_poll in the frame), is driven by the family's
 * glue (fw_core.h). What differs from Felucca 1.6.1's unit:
 *   - the session's random macros (session_dice) take the page's seed (web_seed): the core gives the web unit's own
 *     default, 1, always (FM1CORE_JIANT_SEED), so a run is deterministic (no host clock is read in a core);
 *   - a fifth LED plane, fm1_led_hi (0.6.96: a brighter steady level than mid);
 *   - MENU > RESTORE LAST is OFF by default (PREF_RESTORE_ON): no autosave until it is turned on;
 *   - six parts (NPART 6); the dual-core render is built off in the web unit (FELUCCA_DUAL_CORE 0). */
#ifndef FM1CORE_JIANT_SEED
#define FM1CORE_JIANT_SEED 1u
#endif
#define FM1CORE_FW_P ji
#define FM1CORE_FW_WEB_C "../../cores/JIANT/web/emu/felucca_web.c"
#define FM1CORE_FW_BEFORE_BOOT() web_seed(FM1CORE_JIANT_SEED)
#define FM1CORE_FW_RESTORE_ON() ((ui_prefs & PREF_RESTORE_ON) != 0)
#define FM1CORE_JIANT_HI_LEVEL 160u        /* fm1_led_hi: lit on a third of the mid phases, between MID and lit */
#define FM1CORE_FW_LED(c, r, lv)                                                                             \
    do {                                                                                                     \
        if (((fm1_led_hi[c] >> (r)) & 1u) && (lv) < FM1CORE_JIANT_HI_LEVEL)                                  \
            (lv) = FM1CORE_JIANT_HI_LEVEL;                                                                   \
    } while (0)
#define FM1CORE_FW_EDITOR_C "../../cores/JIANT/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/JIANT/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_909"       /* tools/build.py PRODUCT, JIANT's packages (the Hub's jiant V10.x) */
/* The web editor's screen mirror (V10.8.x, editor_screen.c: 78 SCREEN, 79 SCREEN_DATA). On the device lcd.c sets
 * SCR_HAS_LCD and hands each fill and strip it sends to scr_rows (SCR_TAP); the web unit's lcd_fill / lcd_blit draw
 * into web_fb instead and have no tap, so without this SCREEN answers rc 1 and the editor offers no mirror. Here the
 * mirror reads web_fb (RGB565 as the panel gets it, as SCR_TAP's strips are) after each host frame, through the
 * firmware's own scr_rows (only the rows whose hash changed are sent), a band of rows at a time while the reply ring
 * has room for a band's worst case: a full redraw (SCREEN 1) goes out over a few frames, never dropped as "nobody
 * reads" (on the device the UI waits for the USB instead). */
#include <stdint.h>
#define SCR_HAS_LCD 1
static uint8_t scr_on;
static void scr_rows(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px, uint32_t stride, uint32_t fill);
static void fm1core_ji_mirror(void);
#define FM1CORE_FW_AFTER_FRAME() fm1core_ji_mirror()
#include "fw_core.h"

#define FM1CORE_JI_BAND 4u                 /* rows per scr_rows call: 960 pixels, at most ~1100 packets of SysEx */
#define FM1CORE_JI_BAND_PKTS 1200u
static uint32_t fm1core_ji_scr_y;          /* the next band's first row */
static void fm1core_ji_mirror(void)
{
    uint32_t k;
    if (!scr_on) {
        fm1core_ji_scr_y = 0;
        return;
    }
    for (k = 0; k < 240u / FM1CORE_JI_BAND && scr_on; k++) {
        if (FM1SX_OUT_PKTS - (fm1core_fw_sxo.w - fm1core_fw_sxo.r) < FM1CORE_JI_BAND_PKTS)
            break;                         /* (the rest at the next frame, once the host has read the ring) */
        scr_rows(0, fm1core_ji_scr_y, 240u, FM1CORE_JI_BAND, web_fb + fm1core_ji_scr_y * 240u, 240u, 0u);
        fm1core_ji_scr_y = (fm1core_ji_scr_y + FM1CORE_JI_BAND) % 240u;
    }
}
