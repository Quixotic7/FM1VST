/* SPDX-License-Identifier: GPL-3.0-only */
/* The FM-1 ZX core's descriptor (core-api/fm1core.h): the one exported symbol of fm1zx.fm1core. Its own translation
 * unit (-Wall -Wextra, no firmware header): core_fm1zx.c defines the panel and the fm1core_zx_* entry points with
 * external (hidden) linkage; they are declared here. No boot guard (a core boots once per power-on). The buttons are
 * the FM-1's own names, as FM-1 ZX's docs/controls.md names them (SCL for the second). */
#include <stddef.h>
#include "fm1core.h"
#include "version.h"

extern fm1panel_t fm1core_zx_panel;
void fm1core_zx_options(const char *flash_path, int no_flash, int save_on_exit, int headless);
void fm1core_zx_init(int demo);
void fm1core_zx_tick(uint32_t ms);
void fm1core_zx_frame(void);
void fm1core_zx_idle(void);
void fm1core_zx_audio(int16_t *stereo, uint32_t frames);
int fm1core_zx_midi_in(uint32_t pkt);
int fm1core_zx_midi_out_take(uint32_t *pkt);
void fm1core_zx_dump(void);
void fm1core_zx_stats(uint32_t *shed, uint32_t *cpu_pct);
void fm1core_zx_ui_info(char *buf, uint32_t n);
const int8_t *fm1core_zx_keymap(void);
int fm1core_zx_halted(void);
void fm1core_zx_shutdown(void);
uint8_t *fm1core_zx_flash(void);
uint32_t fm1core_zx_flash_dirty(void);
int fm1core_zx_flash_stage(const uint8_t *bytes, uint32_t n);
int fm1core_zx_flash_sync(void);

static fm1core_t CORE = {
    .abi_version = FM1CORE_ABI,
    .id = FM1CORE_ID,
    .name = "FM-1 ZX",
    .version = FM1CORE_VERSION,
    .source_url = FM1CORE_SOURCE_URL("https://github.com/okulik/fm1-zx"),
    .family = FM1CORE_FAMILY,
    .license = FM1CORE_LICENSE,
    .gated = FM1CORE_GATED_OR_NULL,
    .credits = FM1CORE_CREDITS_OR_NULL,
    .flash_size = 0x100000u,
    /* FM1P_B_* order */
    .button_names = {"FX", "SCL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-",
                     "OCT+"},
    .params = NULL,
    .nparams = 0,
    .panel = &fm1core_zx_panel,
    .keymap = NULL,
    .options = fm1core_zx_options,
    .boot_options = NULL,
    .init = fm1core_zx_init,
    .tick = fm1core_zx_tick,
    .frame = fm1core_zx_frame,
    .idle = fm1core_zx_idle,
    .audio = fm1core_zx_audio,
    .midi_in = fm1core_zx_midi_in,
    .midi_out_take = fm1core_zx_midi_out_take,
    .dump = fm1core_zx_dump,
    .stats = fm1core_zx_stats,
    .ui_info = fm1core_zx_ui_info,
    .shutdown = fm1core_zx_shutdown,
    .halted = fm1core_zx_halted,
    .flash_stage = fm1core_zx_flash_stage,
    .flash = fm1core_zx_flash,
    .flash_dirty = fm1core_zx_flash_dirty,
    .flash_sync = fm1core_zx_flash_sync,
    .param_epoch = NULL,
    .knob_target = NULL,
};

FM1CORE_EXPORT const fm1core_t *fm1core_get(uint32_t abi_version)
{
    if (abi_version != FM1CORE_ABI)
        return NULL;
    if (!CORE.keymap)
        CORE.keymap = fm1core_zx_keymap();
    return &CORE;
}
