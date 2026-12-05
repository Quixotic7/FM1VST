/* SPDX-License-Identifier: GPL-3.0-only */
/* L/RRY's editor service (firmware/src/editor.c, unmodified) for the core (core_lrry.c's FM1CORE_FW_EDITOR_C).
 * The web unit (lrry_web.c) builds no editor, and its hardware stand-ins are older than editor.c's INFO block 5E
 * (2026-12-03: the last crash record, the write fence's words, the stack depths). That block reads, on the unit:
 * hal/fm1_irq.h's full fm1_crash_t, fm1_crash_x and fm1_fence_live, and the linker's stack bounds. Here (the editor
 * only, undone after it): a crash record that holds none (magic 0: the editor reports "no record", as a unit that never
 * crashed), fence words 0 (no fence hit), and stack bounds all at one address (depth 0), as lrry_web.c does for main.c. */
static struct {
    uint32_t magic, count, vec, pc, rets, emu, dbg, sp, psr, icfg, uptime_ms;
    uint32_t etm[4];
    uint32_t early;
} fm1core_lr_crash;
static struct { uint32_t dbg, num, prp_id, rsv; } fm1core_lr_crash_x;
static void fm1core_lr_fence_live(uint32_t w[3]) { w[0] = w[1] = w[2] = 0; }
#define fm1_crash fm1core_lr_crash
#define fm1_crash_x fm1core_lr_crash_x
#define fm1_fence_live fm1core_lr_fence_live
#define _ustack_lo _ustack_top
#define _sstack_lo _ustack_top
#define _sstack_top _ustack_top
#include "../../cores/LRRY/lrry/firmware/src/editor.c"
#undef fm1_crash
#undef fm1_crash_x
#undef fm1_fence_live
#undef _ustack_lo
#undef _sstack_lo
#undef _sstack_top

/* fw_core.h's dump() and ui_info() (after this file) read Felucca's four parts: NTRK, song.sel, trk[i] with its engine,
 * ENGINES[]. L/RRY has ONE part (core.h: `static track_t trk`, no engine list, no song.sel). For that code only (the
 * firmware's own files are all compiled by now; ota.c, compiled after, uses neither name): read-only views, refreshed
 * at each use, of the one part (engine 0, "L/RRY") and of the song (sel 0). Nothing is written through them. */
static track_t *const fm1core_lr_t = &trk;
static song_t *const fm1core_lr_s = &song;
static struct { uint8_t engine, preset; int16_t p[P_LEVEL + 1]; } fm1core_lr_tv[1];
static struct { uint32_t playing, master_q12, cpu_q8, sel; } fm1core_lr_sv;
static const struct { const char *name; } fm1core_lr_eng = {"L/RRY"}, *const fm1core_lr_engines[1] = {&fm1core_lr_eng};
static __typeof__(fm1core_lr_tv[0]) *fm1core_lr_trk(void)
{
    fm1core_lr_tv[0].engine = 0;
    fm1core_lr_tv[0].preset = fm1core_lr_t->preset;
    fm1core_lr_tv[0].p[P_LEVEL] = fm1core_lr_t->p[P_LEVEL];
    return fm1core_lr_tv;
}
static __typeof__(fm1core_lr_sv) *fm1core_lr_song(void)
{
    fm1core_lr_sv.playing = fm1core_lr_s->playing;
    fm1core_lr_sv.master_q12 = fm1core_lr_s->master_q12;
    fm1core_lr_sv.cpu_q8 = fm1core_lr_s->cpu_q8;
    fm1core_lr_sv.sel = 0;
    return &fm1core_lr_sv;
}
#define NTRK 1u
#define ENGINES fm1core_lr_engines
#define FM1CORE_FW_VOICE(t, vv) (fm1core_lr_t->v[vv])
#define trk (fm1core_lr_trk())
#define song (*fm1core_lr_song())
