/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1 Open's descriptor (core-api/fm1core.h ABI 6). Its own translation unit (-Wall), as core_dx747_desc.c: the core
 * unit (core_fm1_open.c) defines the panel and the fm1core_fo_* entry points with external (hidden) linkage. The
 * button names are the FM-1's printed labels. No parameter map: every knob a relative turn. */
#include <stddef.h>
#include "fm1core.h"
#include "../common/version.h"

extern fm1panel_t fm1core_fo_panel;
void fm1core_fo_options(const char *flash_path, int no_flash, int save_on_exit, int headless);
void fm1core_fo_init(int demo);
void fm1core_fo_tick(uint32_t ms);
void fm1core_fo_frame(void);
void fm1core_fo_idle(void);
void fm1core_fo_audio(int16_t *stereo, uint32_t frames);
int fm1core_fo_midi_in(uint32_t pkt);
int fm1core_fo_midi_out_take(uint32_t *pkt);
void fm1core_fo_dump(void);
void fm1core_fo_stats(uint32_t *shed, uint32_t *cpu_pct);
void fm1core_fo_ui_info(char *buf, uint32_t n);
const int8_t *fm1core_fo_keymap(void);
int fm1core_fo_halted(void);
void fm1core_fo_shutdown(void);
uint8_t *fm1core_fo_flash(void);
uint32_t fm1core_fo_flash_dirty(void);
int fm1core_fo_flash_stage(const uint8_t *bytes, uint32_t n);
int fm1core_fo_flash_sync(void);

static fm1core_t CORE = {
    .abi_version = FM1CORE_ABI,
    .id = FM1CORE_ID,
    .name = "FM1 Open",
    .version = FM1CORE_VERSION,
    .source_url = FM1CORE_SOURCE_URL("https://github.com/m-vave/fm1_open"),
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
    .panel = &fm1core_fo_panel,
    .keymap = NULL,
    .options = fm1core_fo_options,
    .boot_options = NULL,
    .init = fm1core_fo_init,
    .tick = fm1core_fo_tick,
    .frame = fm1core_fo_frame,
    .idle = fm1core_fo_idle,
    .audio = fm1core_fo_audio,
    .midi_in = fm1core_fo_midi_in,
    .midi_out_take = fm1core_fo_midi_out_take,
    .dump = fm1core_fo_dump,
    .stats = fm1core_fo_stats,
    .ui_info = fm1core_fo_ui_info,
    .shutdown = fm1core_fo_shutdown,
    .halted = fm1core_fo_halted,
    .flash_stage = fm1core_fo_flash_stage,
    .flash = fm1core_fo_flash,
    .flash_dirty = fm1core_fo_flash_dirty,
    .flash_sync = fm1core_fo_flash_sync,
    .param_epoch = NULL,
    .knob_target = NULL,
};

FM1CORE_EXPORT const fm1core_t *fm1core_get(uint32_t abi_version)
{
    if (abi_version != FM1CORE_ABI)
        return NULL;
    if (!CORE.keymap)
        CORE.keymap = fm1core_fo_keymap();
    return &CORE;
}
