/* SPDX-License-Identifier: GPL-3.0-only */
/* The CUMBIA core (https://github.com/alandaf-lab/cumbia-fm1, the pinned, unmodified submodule cores/cumbia-fm1 with
 * its felucca-bsp and Felucca-Engines submodules): Alan Daf's Monterrey cumbia generator, a Felucca 1.8.2 fork with its
 * own UI (cumbia_ui.c) and song generator (cumbia.c). It has no browser unit of Felucca's kind (1.8.2 dropped web/emu),
 * so the family's glue (fw_core.h) drives the glue's copy of Felucca 1.8.1's with CUMBIA's main.c changes,
 * felucca_web_cumbia.c.
 *   - the managers' SysEx: the firmware's editor.c (its web installer writes the user sample slots through it) and
 *     felucca-bsp's ota.c with CUMBIA's identity, FELUCCA_ID "FM-1_925" (felucca.c, tools/build.py PRODUCT);
 *   - the sample slots: the installer writes, after the firmware, the percussion kit to USR1 (web/kit_perc.js) and
 *     the shouts to USR2 and USR3 (web/gritos.js). The shouts are the author's own recordings (CREDITS.md, README.md,
 *     GPL-3.0-only with the tree); the kit's one-shots (assets/perc) are from his own sample library, preloaded at his
 *     request (RemoteFM1FW issue 13, 2026-12-13). All three are compiled in (cumbia_gritos.py over web/kit_perc.js
 *     and web/gritos.js) and written into the flash image's USR1..USR3 at power-on when that slot holds no sample set
 *     (an image that holds one keeps it, as an FM-1 keeps its slots across updates). */
#define FM1CORE_FW_P cb
#define FM1CORE_FW_WEB_C "felucca_web_cumbia.c"   /* Felucca 1.8.1's web unit with CUMBIA's main.c changes */
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/cumbia-fm1/firmware/src/editor.c"   /* the editor / installer SysEx */
#define FM1CORE_FW_OTA_C "../../cores/cumbia-fm1/firmware/bsp/chip/ota.c"    /* the M-UPGRADE identity (felucca-bsp's) */
#define FELUCCA_ID "FM-1_925"                                                /* (felucca.c, tools/build.py PRODUCT) */
static void fm1core_cb_gritos(void);
#define FM1CORE_FW_BEFORE_BOOT() fm1core_cb_gritos()
/* CUMBIA's main.c has no autosave_poll: its music is not written to flash while it runs (autosave_boot reads it,
 * cumbia_tracks sets the tracks anyway), so flash_sync has no music to write: 1, current */
#define FM1CORE_FW_SYNC_MUSIC() 1
#include "fw_core.h"

#include "cumbia_gritos.h"                /* <build>/cumbia: cumbia_gritos.py over web/kit_perc.js + gritos.js */

/* one slot as the installer leaves it (web/index_pkg.html, editor.c: the slot's sectors erased, the data at +512,
 * then the header), when the slot holds no sample set (eng_sample.c's magic) */
static void fm1core_cb_slot(uint32_t k, const uint8_t *hdr, uint32_t hn, const uint8_t *data, uint32_t dn)
{
    uint32_t a = SMP_USER_BASE + k * SMP_USER_SIZE, i;
    const smp_user_hdr_t *h = (const smp_user_hdr_t *)(nor + a);
    if (h->magic == SMP_USER_MAGIC)
        return;
    for (i = 0; i < SMP_USER_DATA + dn; i += 4096u)
        st_erase(a + i);
    st_prog(a + SMP_USER_DATA, data, dn);
    st_prog(a, hdr, hn);
}
static void fm1core_cb_gritos(void)
{
    fm1core_cb_slot(CUMBIA_KIT_PERC_SLOT, cumbia_kit_perc_hdr, sizeof cumbia_kit_perc_hdr, cumbia_kit_perc_data,
                    sizeof cumbia_kit_perc_data);
    fm1core_cb_slot(CUMBIA_GRITOS_SLOT, cumbia_gritos_hdr, sizeof cumbia_gritos_hdr, cumbia_gritos_data,
                    sizeof cumbia_gritos_data);
    fm1core_cb_slot(CUMBIA_GRITOS2_SLOT, cumbia_gritos2_hdr, sizeof cumbia_gritos2_hdr, cumbia_gritos2_data,
                    sizeof cumbia_gritos2_data);
}
