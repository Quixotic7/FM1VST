/* SPDX-License-Identifier: GPL-3.0-only */
/* The Volna core: Volna by MaxMaximoff (https://github.com/MaxMaximoff/volna, the pinned, unmodified submodule
 * cores/volna), a wavetable synth with an arpeggiator, on Dinghy's platform.c over Felucca's, built as its host mode
 * (DINGHY_HOST). platform.c then includes "../../tests/host.c", a program (script, WAV, main()): core_volna.cmake
 * maps that path to volna_host.c (clang's -ivfsoverlay), whose platform_poll is the coroutine's yield. The family
 * glue (dinghy_pre.h, dinghy_glue.h) runs the main loop:
 *
 *   the main loop  volna.c's own app_main (the boot with the splash, then platform_poll and the pass for ever)
 *   the voices     all 4, always: the device's limit (poly_service, poly_learn: fewer voices while a block takes too
 *                  long) is measured with the chip's ticks, which the host mode leaves out. Its CPU figures on SETUP
 *                  too, and the flash chip's name ("FLASH: HOST")
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches (SETUP's KEYVEL gives their velocity)
 *   the flash      store.h's FM-1 layout over the NOR image (volna_host.c). The main loop saves when nothing sounds;
 *                  flash_sync writes the settings (and the sound being edited, kept in them) at once
 *   SysEx          in: every frame to ota.c's ota_service, as the device's platform_poll: it hands the editor's
 *                  (7D 56 4C ..) to volna.c's ed_take (OTA_APP_FRAME) and answers the M-UPGRADE identity FM-1_3006
 *                  (tools/build.py's BOARD_IDENTITY, every version); out: their replies (host_sysex_out, ota_wire_send)
 *   the LEDs       host_leds per id (0..13 buttons, 14 + k keys): lit; host_glow (fm1_led_key_glow): dim
 * MASTER is the glue's (the device's curve, after app_audio). Not here: USB audio, the TRS jack, the battery, the
 * rescue, the boot guard (the device branch's). */
#include "dinghy_pre.h"

#define section(x) aligned(4)                   /* the .pool buffers (gfx.c's canvas, volna.c's fx_mem): the device's
                                                 * linker's section, which Mach-O rejects */
#include "volna.c"

#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the
 * clip */
static void fm1core_vo_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_vo_render((o), (frames), (q12))

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    host_edges |= down;
    host_rel |= up;
    for (i = 0; i < 7u; i++)
        host_enc[i] += enc[i];
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    if (id >= 64u)
        return FM1P_LED_OFF;
    return host_leds >> id & 1u ? FM1P_LED_LIT : host_glow >> id & 1u ? FM1P_LED_DIM : FM1P_LED_OFF;
}
static int fm1core_dg_midi_put(uint8_t st, uint8_t d1, uint8_t d2)
{
    if (mq_w - mq_r >= 64u)
        return 0;
    mq[mq_w % 64u][0] = st;
    mq[mq_w % 64u][1] = d1;
    mq[mq_w % 64u][2] = d2;
    mq_w++;
    return 1;
}
/* the stores are the NOR image itself (volna_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    /* the main loop's settings_put (2 s after a change, when silent), now. Its dirty flag is app_main's local: the box
     * is packed and compared with the one stored, and written when it differs */
    static uint8_t was[SETBOX];
    setbox_pack(setbox, &set, SET_HEAD, &set.p, sizeof set.p);
    if ((settings_load(was, SETBOX) || memcmp(was, setbox, SETBOX)) && settings_save(setbox, SETBOX))
        return 0;
    /* what waits for silence (SAVE, the editor's writes) is the main loop's: not yet */
    return save_to < 0 && ed_put_to < 0 && ed_pat_to < 0 && !uwt_op;
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "section %u, patch %u \"%.12s\"%s", (unsigned)set.sec, (unsigned)set.prog + 1u, set.name,
             arp.run ? ", arp" : "");
}

/* (FELUCCA_ID is core_volna.cmake's: the SETUP page shows it too) */
#define FM1CORE_DG_OTA_C "../../cores/volna/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_dg_ota_frame((p), (n))

#include "dinghy_glue.h"
