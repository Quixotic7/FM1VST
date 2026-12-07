/* SPDX-License-Identifier: GPL-3.0-only */
/* The Guru-600 core (https://github.com/MarcGoudy/guru-600, the pinned, unmodified submodule cores/guru-600; its
 * firmware is the firmware/ folder): Marc Massé's Prophet-600 emulator firmware, on Felucca 1.6.1, with the P600
 * engine (eng_p600.c), its 255 sounds (p600_bank.h: the Prophet-600's 100 factory programs, the p600fw v2022
 * collection, Guru-600's own), MORPH / MUTATE, its own screens and splash. Guru-600 ships no browser unit: the glue's
 * felucca_web_guru.c is Felucca 1.6.1's, with Guru-600's boot and loop (that file says what), driven by the family's
 * glue (fw_core.h).
 * Version and identity as the release (docs/firmware/guru-600-1.6.0.fwsc, the package the repository ships: its
 * marker reads FM-1_600600): tools/build.py without --release, so FELUCCA_ID is PRODUCT "FM-1_600600" and
 * FELUCCA_VERSION felucca.c's "v1.6.1"; Guru-600's own version is guru_version.h's 1.6.0 (the editor's INFO says
 * "GURU-600 1.6.0 (v1.6.1)"). The build flags are felucca.c's defaults (build.sh passes none). */
#define FM1CORE_FW_P g6
#define FM1CORE_FW_WEB_C "felucca_web_guru.c"   /* Felucca 1.6.1's web/emu/felucca_web.c with Guru-600's main.c changes */
#define FM1CORE_FW_ANIM_IDLE 1
#define FM1CORE_FW_EDITOR_C "../../cores/guru-600/firmware/firmware/src/editor.c"   /* the Guru-600 editor's SysEx */
#define FM1CORE_FW_OTA_C "../../cores/guru-600/firmware/firmware/src/ota.c"         /* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_600600"    /* tools/build.py PRODUCT: Guru-600's own identity on the Firmware Hub */
/* The SysEx the core passes to editor.c: fw_core.h takes Felucca's 7D 46 4C frames (and M-UPGRADE); Guru-600's
 * editor.c (ed_service) also serves its own 7D 47 36 frames (ed_p6: the editor's STATE, places, export) and a
 * Prophet-600 program dump (p600_sysex: Sequential's 01 02 nn, GliGli's 00 61 16 01), so those pass too */
#include <stdint.h>
#include "sysex.h"
static int fm1core_g6_sx_ok(const uint8_t *f, uint32_t n)
{
    return fm1sx_is_fl(f, n)
        || (n >= 4u && f[0] == 0x7Du && f[1] == 0x47u && f[2] == 0x36u)
        || (n == 35u && f[0] == 0x01u && f[1] == 0x02u)
        || (n > 9u && f[0] == 0x00u && f[1] == 0x61u && f[2] == 0x16u && f[3] == 0x01u);
}
#define fm1sx_is_fl(f, n) fm1core_g6_sx_ok((f), (n))
#include "fw_core.h"
