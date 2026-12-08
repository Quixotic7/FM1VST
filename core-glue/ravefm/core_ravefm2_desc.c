/* SPDX-License-Identifier: GPL-3.0-only */
/* The RAVE FM 2 core's descriptor (core-api/fm1core.h). Its own translation unit, as core_playloopfm_desc.c: the
 * core unit (core_ravefm2.c) defines the panel and the fm1core_rf_* entry points with external (hidden) linkage. The
 * button names: the FM-1's printed labels (fm1.h: OCT- OCT+ FX SCL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC, the
 * matrix order). No boot guard (boot_options NULL), no parameter map. */
#include <stddef.h>
#include "fm1core.h"
#include "version.h"

extern fm1panel_t fm1core_rf_panel;
void fm1core_rf_options(const char *flash_path, int no_flash, int save_on_exit, int headless);
void fm1core_rf_init(int demo);
void fm1core_rf_tick(uint32_t ms);
void fm1core_rf_frame(void);
void fm1core_rf_idle(void);
void fm1core_rf_audio(int16_t *stereo, uint32_t frames);
int fm1core_rf_midi_in(uint32_t pkt);
int fm1core_rf_midi_out_take(uint32_t *pkt);
void fm1core_rf_dump(void);
void fm1core_rf_stats(uint32_t *shed, uint32_t *cpu_pct);
void fm1core_rf_ui_info(char *buf, uint32_t n);
const int8_t *fm1core_rf_keymap(void);
int fm1core_rf_halted(void);
void fm1core_rf_shutdown(void);
uint8_t *fm1core_rf_flash(void);
uint32_t fm1core_rf_flash_dirty(void);
int fm1core_rf_flash_stage(const uint8_t *bytes, uint32_t n);
int fm1core_rf_flash_sync(void);

static fm1core_t CORE = {
    .abi_version = FM1CORE_ABI,
    .id = FM1CORE_ID,
    .name = "RAVE FM 2",
    .version = FM1CORE_VERSION,
    .source_url = FM1CORE_SOURCE_URL("https://github.com/MorrisKraken/ravefm2"),
    .family = FM1CORE_FAMILY,
    .license = FM1CORE_LICENSE,
    .gated = FM1CORE_GATED_OR_NULL,
    .credits = FM1CORE_CREDITS_OR_NULL,
    .flash_size = 0x100000u,
    /* the printed labels, FM1P_B_* order */
    .button_names = {"FX", "SCL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC",
                     "OCT-", "OCT+"},
    .params = NULL,
    .nparams = 0,
    .panel = &fm1core_rf_panel,
    .keymap = NULL,
    .options = fm1core_rf_options,
    .boot_options = NULL,
    .init = fm1core_rf_init,
    .tick = fm1core_rf_tick,
    .frame = fm1core_rf_frame,
    .idle = fm1core_rf_idle,
    .audio = fm1core_rf_audio,
    .midi_in = fm1core_rf_midi_in,
    .midi_out_take = fm1core_rf_midi_out_take,
    .dump = fm1core_rf_dump,
    .stats = fm1core_rf_stats,
    .ui_info = fm1core_rf_ui_info,
    .shutdown = fm1core_rf_shutdown,
    .halted = fm1core_rf_halted,
    .flash_stage = fm1core_rf_flash_stage,
    .flash = fm1core_rf_flash,
    .flash_dirty = fm1core_rf_flash_dirty,
    .flash_sync = fm1core_rf_flash_sync,
    .param_epoch = NULL,
    .knob_target = NULL,
};

FM1CORE_EXPORT const fm1core_t *fm1core_get(uint32_t abi_version)
{
    if (abi_version != FM1CORE_ABI)
        return NULL;
    if (!CORE.keymap)
        CORE.keymap = fm1core_rf_keymap();
    return &CORE;
}
