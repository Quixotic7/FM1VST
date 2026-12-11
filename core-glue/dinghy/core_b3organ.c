/* SPDX-License-Identifier: GPL-3.0-only */
/* The B3 ORGAN core: B3 ORGAN by R-Jeb (https://github.com/R-Jeb/setBfree-fm1, the pinned, unmodified submodule
 * cores/setBfree-fm1), a B3 tonewheel organ computed from setBfree's own data (91 wheels, three manuals' drawbars, key
 * click, vibrato and chorus, percussion, overdrive, reverb, a Leslie, an output equalizer, setBfree's 110 programs and
 * 16 of the user's), on Dinghy's platform.c over Felucca's. Its platform.c is its own (an earlier Dinghy, plus the
 * second core and the SMK-37): under DINGHY_HOST it includes "../../tests/host.c" and nothing else, a program (script,
 * WAV, main()): core_b3organ.cmake maps that path to b3organ_host.c (clang's -ivfsoverlay), whose platform_poll is the
 * coroutine's yield. The second core's half of the wheels runs inline, after the first (organ_core.h: the host's
 * ORGAN_C1_RUN, the same sum). The family glue (dinghy_pre.h, dinghy_glue.h) runs the main loop:
 *
 *   the input      into the shim's fm1_in, edges (host_edges / host_rel) and encoder steps (host_enc); the keys are
 *                  switches (velocity 100, as on the FM-1 board)
 *   the flash      the device's own layout in the NOR image (b3organ_host.c): the sound now (settings, 0xFC000) and
 *                  the user programs (data, 0xFD000), saved by the app when nothing sounds, as on the device
 *   SysEx          in: as the device's platform_poll does, a frame that starts with 7D waits for the app (sysex_get:
 *                  the web editor's F0 7D 42 33 ..), the next only once the app took it (sysex_done); any other goes to
 *                  ota.c's ota_service: the M-UPGRADE identity FM-1_953 (tools/build.py IDENT, every version); out:
 *                  the editor's answers and ota.c's replies as USB-MIDI SysEx packets
 * MASTER is the glue's (the device's curve, after app_audio, the block zeroed first, as platform.c's fm1_alnk0_irq).
 * Not here: USB audio, the TRS MIDI in, the battery (four bars), the rescue, the boot guard (the device branch's). */
#define DINGHY_HOST 1
#include "dinghy_pre.h"

#include "dinghy.c"

#include "exit_end.h"

/* the ISR: the block zeroed first (platform.c's fm1_alnk0_irq hands app_audio a zeroed half), then MASTER and the
 * clip */
static void fm1core_b3_render(int32_t *o, uint32_t frames, int32_t q12)
{
    uint32_t i;
    memset(o, 0, (size_t)frames * 2u * sizeof *o);
    app_audio(o, frames);
    for (i = 0; i < 2u * frames; i++) {
        const int32_t v = (int32_t)(((int64_t)o[i] * q12) >> 12);
        o[i] = v > 32767 ? 32767 : v < -32767 ? -32767 : v;
    }
}
#define FM1CORE_DG_RENDER(o, frames, q12) fm1core_b3_render((o), (frames), (q12))

/* ---- the hooks (dinghy_glue.h) */
static void fm1core_dg_hal_in(uint32_t notes, uint32_t held, uint32_t down, uint32_t up, const int32_t *enc)
{
    uint32_t i;
    fm1_in.notes = notes;
    fm1_in.buttons = held;
    host_edges |= down;
    host_rel |= up;
    for (i = 0; i < FM1_NENC; i++)
        host_enc[i] += enc[i];
}
static uint8_t fm1core_dg_led_level(uint32_t id)
{
    (void)id;
    return FM1P_LED_OFF;                  /* (the organ lights no LED on the FM-1) */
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
/* the stores are the NOR image itself (b3organ_host.c): nothing to copy */
static void fm1core_dg_stores_load(void) {}
static void fm1core_dg_stores_poll(void) {}
static int fm1core_dg_sync(void)
{
    return 1;                             /* (the app saves by itself, when nothing sounds) */
}
static void fm1core_dg_info(char *buf, uint32_t n)
{
    snprintf(buf, n, "screen %u, program %u, leslie %u, keys %u", (unsigned)screen, (unsigned)P.pgm, (unsigned)P.les,
             (unsigned)P.keys);
}

/* SysEx in (dinghy_glue.h FM1CORE_DG_SYSEX_IN / _READY): the app's frames (7D ..) into its mailbox, the rest to ota.c */
static void fm1core_dg_ota_frame(const uint8_t *p, uint32_t n);
static void fm1core_b3_sx_in(const uint8_t *p, uint32_t n)
{
    if (n && p[0] == 0x7Du) {
        if (n > sizeof host_sx)
            return;
        memcpy(host_sx, p, n);
        host_sx_n = n;
        host_sx_ready = 1;
    } else {
        fm1core_dg_ota_frame(p, n);
    }
}

/* the M-UPGRADE identity */
#define FELUCCA_ID "FM-1_953"             /* tools/build.py IDENT: one identity for every version */
#define FM1CORE_DG_OTA_C "../../cores/setBfree-fm1/firmware/src/ota.c"
#define FM1CORE_DG_SYSEX_IN(p, n) fm1core_b3_sx_in((p), (n))
#define FM1CORE_DG_SYSEX_READY() (!host_sx_ready)

#undef NB                                 /* (organ_core.h's drawbar count: dinghy_glue.h has a local of that name) */
#include "dinghy_glue.h"
