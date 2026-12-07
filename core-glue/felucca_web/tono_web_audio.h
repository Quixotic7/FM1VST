/* SPDX-License-Identifier: GPL-3.0-only */
/* Tono (core_tono.c): the audio bring-up audio.c calls under AMBPLUS (hal/fm1_audio.h splits fm1_audio_init into
 * prepare + start; main.c starts the clock after the boot music is set up). In the web unit nothing is started: its
 * clock renders the halves (web_ms). Included by the build-tree copy of web/emu/felucca_web.c, before audio.c. */
static void fm1_audio_prepare(int32_t *buf, uint32_t words, void (*isr)(void), uint32_t prio)
{
    fm1_audio_init(buf, words, isr, prio);
}
static void fm1_audio_start(void) {}
