/* SPDX-License-Identifier: GPL-3.0-only */
/* The JIANT EAR core (https://github.com/juanjiant-bit/JIANT at the EAR beta104 commit, the pinned, unmodified second
 * checkout cores/JIANT-EAR): JIANT FM's sample firmware (a sampler, a drum kit, GRAIN and RADIO engines, the factory
 * banks of tools/gen_ear_samples.py, recordings kept in the flash by smp_bank.c). Its browser unit, web/emu/felucca_web.c
 * (JIANT's, with web/emu/ear_host.c in place of tests/hostsim.c), is driven by the family's glue (fw_core.h) as
 * JIANT FM's is (core_jiant.c): the session's seed fixed (1, the web unit's default), the fifth LED plane fm1_led_hi,
 * RESTORE LAST OFF by default (PREF_RESTORE_ON). */
#ifndef FM1CORE_JIANTEAR_SEED
#define FM1CORE_JIANTEAR_SEED 1u
#endif
#define FM1CORE_FW_P jear
#define FM1CORE_FW_WEB_C "../../cores/JIANT-EAR/web/emu/felucca_web.c"
#define FM1CORE_FW_BEFORE_BOOT() web_seed(FM1CORE_JIANTEAR_SEED)
#define FM1CORE_FW_RESTORE_ON() ((ui_prefs & PREF_RESTORE_ON) != 0)
#define FM1CORE_JIANTEAR_HI_LEVEL 160u     /* fm1_led_hi: lit on a third of the mid phases, between MID and lit */
#define FM1CORE_FW_LED(c, r, lv)                                                                             \
    do {                                                                                                     \
        if (((fm1_led_hi[c] >> (r)) & 1u) && (lv) < FM1CORE_JIANTEAR_HI_LEVEL)                               \
            (lv) = FM1CORE_JIANTEAR_HI_LEVEL;                                                                \
    } while (0)
#define FM1CORE_FW_EDITOR_C "../../cores/JIANT-EAR/firmware/src/editor.c"   /* the web editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/JIANT-EAR/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_909"       /* tools/build.py PRODUCT (no --release: the betas' packages) */
#include "fw_core.h"
