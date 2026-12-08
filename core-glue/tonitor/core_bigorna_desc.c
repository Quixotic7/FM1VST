/* SPDX-License-Identifier: GPL-3.0-only */
/* Bigorna's descriptor (core-api/fm1core.h ABI 6). Its own translation unit (-Wall), as core_felucca_desc.c: the
 * firmware unit (core_bigorna.c) defines the panel and the fm1core_bg_* entry points with external (hidden) linkage;
 * they are declared here. Bigorna labels nothing on the panel itself: the button names are the FM-1's printed labels
 * (FM1P_B_* order; FX .. GLO choose tracks 1 .. 6, README.md). No parameter map (CORES-PLAN.md 4: every knob a
 * relative turn). */
#include <stddef.h>
#include "fm1core.h"
#include "version.h"

extern fm1panel_t fm1core_bg_panel;
void fm1core_bg_options(const char *flash_path, int no_flash, int save_on_exit, int headless);
int fm1core_bg_boot_options(int fail, const char *reason, int stage);
void fm1core_bg_init(int demo);
void fm1core_bg_tick(uint32_t ms);
void fm1core_bg_frame(void);
void fm1core_bg_idle(void);
void fm1core_bg_audio(int16_t *stereo, uint32_t frames);
int fm1core_bg_midi_in(uint32_t pkt);
int fm1core_bg_midi_out_take(uint32_t *pkt);
void fm1core_bg_dump(void);
void fm1core_bg_stats(uint32_t *shed, uint32_t *cpu_pct);
void fm1core_bg_ui_info(char *buf, uint32_t n);
const int8_t *fm1core_bg_keymap(void);
int fm1core_bg_halted(void);
void fm1core_bg_shutdown(void);
uint8_t *fm1core_bg_flash(void);
uint32_t fm1core_bg_flash_dirty(void);
int fm1core_bg_flash_stage(const uint8_t *bytes, uint32_t n);
int fm1core_bg_flash_sync(void);

static fm1core_t CORE = {
    .abi_version = FM1CORE_ABI,
    .id = FM1CORE_ID,
    .name = "Bigorna",
    .version = FM1CORE_VERSION,
    .source_url = FM1CORE_SOURCE_URL("https://github.com/nzimas/bigorna"),
    .family = FM1CORE_FAMILY,
    .license = FM1CORE_LICENSE,
    .gated = FM1CORE_GATED_OR_NULL,
    .credits = FM1CORE_CREDITS_OR_NULL,
    .flash_size = 0x100000u,
    /* the printed labels, FM1P_B_* order */
    .button_names = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC",
                     "OCT-", "OCT+"},
    .params = NULL,
    .nparams = 0,
    .panel = &fm1core_bg_panel,
    .keymap = NULL,
    .options = fm1core_bg_options,
    .boot_options = fm1core_bg_boot_options,
    .init = fm1core_bg_init,
    .tick = fm1core_bg_tick,
    .frame = fm1core_bg_frame,
    .idle = fm1core_bg_idle,
    .audio = fm1core_bg_audio,
    .midi_in = fm1core_bg_midi_in,
    .midi_out_take = fm1core_bg_midi_out_take,
    .dump = fm1core_bg_dump,
    .stats = fm1core_bg_stats,
    .ui_info = fm1core_bg_ui_info,
    .shutdown = fm1core_bg_shutdown,
    .halted = fm1core_bg_halted,
    .flash_stage = fm1core_bg_flash_stage,
    .flash = fm1core_bg_flash,
    .flash_dirty = fm1core_bg_flash_dirty,
    .flash_sync = fm1core_bg_flash_sync,
    .param_epoch = NULL,
    .knob_target = NULL,
};

FM1CORE_EXPORT const fm1core_t *fm1core_get(uint32_t abi_version)
{
    if (abi_version != FM1CORE_ABI)
        return NULL;
    if (!CORE.keymap)
        CORE.keymap = fm1core_bg_keymap();
    return &CORE;
}
