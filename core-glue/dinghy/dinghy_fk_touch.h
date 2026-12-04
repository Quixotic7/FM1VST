/* SPDX-License-Identifier: GPL-3.0-only */
/* Velocity and pressure from the keys, for the Dinghy cores whose firmware builds fm1-kit's fk_touch (M-vance /
 * JT-80x0, M-Vsynth2: their GLO > KEYS page, TOUCH OFF at first). Included by the unit after the firmware. The
 * firmware's own host path is used (DINGHY_HOST, FK_TOUCH 1), as its tests/host.c "touch" lines do: the panel's
 * key_vel / key_lean go through fm1-base's key model (touch.c PLAT_HOST: fk_touch_host_key, a key landing at a
 * velocity and pressed a percentage harder; fk_touch_host_tick, its samples while TOUCH is on). Only the converter is
 * left out (fk_plat_sense, the analog rows): that is fk_touch.c's own host branch. With TOUCH OFF the firmware plays
 * fm1_in.notes at 100, as on the FM-1. As on the FM-1, a sensed key (F3..C5) needs a few ms of contact with TOUCH ON. */
#pragma once

extern fm1panel_t fm1core_dg_panel;       /* (dinghy_glue.h) */
static uint32_t fm1core_fkt_prev;
static uint8_t fm1core_fkt_vel[FM1P_NKEY], fm1core_fkt_lean[FM1P_NKEY];
/* once a pass, with the keys as fm1_in.notes has them (fm1_ms is this pass's already) */
static void fm1core_fk_touch_in(uint32_t notes)
{
    const uint32_t was = fm1core_fkt_prev;
    uint32_t k;
    fm1core_fkt_prev = notes;
    for (k = 0; k < FM1P_NKEY; k++) {
        const uint32_t on = notes >> k & 1u;
        const uint8_t lean = fm1p_lean(&fm1core_dg_panel, k);
        if (on && !(was >> k & 1u)) {
            fm1core_fkt_vel[k] = fm1p_vel(&fm1core_dg_panel, k, 100);   /* (none given: 100, TOUCH OFF's) */
            fm1core_fkt_lean[k] = lean;
            fk_touch_host_key(k, fm1core_fkt_vel[k], lean);
        } else if (!on && (was >> k & 1u)) {
            fk_touch_host_key(k, 0, 0);
        } else if (on && lean != fm1core_fkt_lean[k]) {
            fm1core_fkt_lean[k] = lean;
            if (FK_TOUCH_ANALOG >> k & 1u)   /* (the top row has no pressure: no second probe of its landing) */
                fk_touch_host_key(k, fm1core_fkt_vel[k], lean);
        }
    }
    fk_touch_host_tick();
}
