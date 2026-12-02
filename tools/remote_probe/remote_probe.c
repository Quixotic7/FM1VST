/* SPDX-License-Identifier: GPL-3.0-only */
/* remote_probe: Remote FM-1 against a real unit, without the plugin: libremotefm1's session over the platform back
 * end the plugin uses (Windows: plugin/RemoteMidiWin.c over WinMM; macOS: CoreMIDI). It discovers the unit (HELLO
 * to the candidate ports only: an "FM-1" name), starts a session, streams a moving test pattern to its screen and
 * LEDs for SECONDS, prints every panel event the unit sends (press its keys, buttons, knobs), then ends the session
 * (the unit goes back to its waiting screen). The unit must run the RemoteFM1 firmware.
 *
 *   remote_probe [SECONDS]        (default 15)
 * Exit: 0 a session was active and frames were acknowledged; 1 not. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rfm/macos.h"
#include "rfm/session.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
static uint32_t now_ms(void) { return (uint32_t)GetTickCount64(); }
#else
#include <time.h>
static uint32_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
}
#endif

static rfm_mac_t *g_mac;
static int g_events, g_by_type[6];

static void on_event(void *ctx, const rfm_event_t *ev)
{
    static const char *const T[] = {"?", "key", "button", "encoder", "master", "pressure"};   /* RFM_EV_* (1-based) */
    const unsigned t = ev->type <= RFM_EV_PRESS ? ev->type : 0u;
    (void)ctx;
    g_events++;
    g_by_type[t]++;
    if ((ev->type == RFM_EV_MASTER || ev->type == RFM_EV_PRESS) && g_by_type[t] % 8 != 1)
        return;                                  /* (a sweep: the first and every 8th) */
    printf("  event: %s %u value %d%s\n", T[t], (unsigned)ev->index, (int)ev->value,
           ev->source ? " (panel correction)" : "");
}
static void on_state(void *ctx, int state, const char *why)
{
    (void)ctx;
    printf("state: %s%s%s\n", rfm_session_state_name(state), why && *why ? ": " : "", why ? why : "");
}
static void on_rescan(void *ctx)
{
    (void)ctx;
    if (g_mac)
        rfm_mac_rescan(g_mac);
}
static void on_log(void *ctx, const char *msg)
{
    (void)ctx;
    printf("  log: %s\n", msg);
}

/* a 240 x 240 RGB565 big-endian frame: colour bars that scroll, a white box that moves */
static void pattern(uint16_t *lcd, uint32_t t)
{
    static const uint16_t bars[8] = {0xFFFF, 0xFFE0, 0x07FF, 0x07E0, 0xF81F, 0xF800, 0x001F, 0x0000};
    int x, y;
    const int bx = (int)(t / 20 % 200), by = 100;
    for (y = 0; y < 240; y++)
        for (x = 0; x < 240; x++) {
            uint16_t c = bars[((x + (int)(t / 10)) / 30) & 7];
            if (x >= bx && x < bx + 40 && y >= by && y < by + 40)
                c = (uint16_t)(y & 4 ? 0xFFFF : 0x0000);
            lcd[y * 240 + x] = (uint16_t)(c >> 8 | c << 8);
        }
}

int main(int argc, char **argv)
{
    const uint32_t seconds = argc > 1 ? (uint32_t)atoi(argv[1]) : 15u;
    rfm_session_cfg_t sc;
    rfm_session_cb_t cb = {NULL, on_event, on_state, on_rescan, on_log, NULL};
    rfm_mac_cfg_t mc;
    rfm_session_t *s;
    rfm_session_stats_t st;
    char err[200] = "";
    static uint16_t lcd[240 * 240];
    rfm_leds_t leds;
    uint32_t t0, t, last_frame = 0, active_ms = 0;
    int stopping = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    rfm_session_cfg_default(&sc);
    sc.host_name = "FM1VST remote_probe";
    sc.transport = RFM_T_AUTO;
    s = rfm_session_new(&sc, &cb);
    memset(&mc, 0, sizeof mc);
    mc.allow_devices = 1;
    mc.use_midi = 1;
    mc.use_bulk = 0;
    mc.log = on_log;
    g_mac = rfm_mac_new(&mc, err, sizeof err);
    if (!s || !g_mac) {
        printf("remote_probe: cannot start: %s\n", err[0] ? err : "out of memory");
        return 1;
    }
    rfm_mac_attach(g_mac, s);
    printf("remote_probe: searching for an FM-1 running RemoteFM1 (%u s)\n", (unsigned)seconds);
    memset(&leds, 0, sizeof leds);
    t0 = now_ms();
    for (;;) {
        t = now_ms();
        if (!stopping && t - t0 >= seconds * 1000u) {
            rfm_session_stop(s, t);
            stopping = 1;
        }
        if (stopping && (rfm_session_state(s) == RFM_S_STOPPED || t - t0 >= seconds * 1000u + 3000u))
            break;
        rfm_mac_pump(g_mac, t);
        if (!stopping && t - last_frame >= 50u) {   /* (20 fps of a moving picture) */
            pattern(lcd, t - t0);
            rfm_session_set_frame(s, lcd);
            rfm_session_set_leds(s, &leds);
            last_frame = t;
        }
        rfm_session_poll(s, t);
        if (rfm_session_state(s) == RFM_S_ACTIVE)
            active_ms += 2;
        rfm_mac_wait(g_mac, 2);
    }
    rfm_session_stats(s, &st);
    printf("remote_probe: frames %u, acks %u (mean %u ms, max %u ms, timeouts %u), decode errors %u, wire %u bytes, "
           "events %d, sessions %u, lost %u\n",
           (unsigned)st.frames, (unsigned)st.acks, st.acks ? (unsigned)(st.ack_ms_sum / st.acks) : 0u,
           (unsigned)st.ack_ms_max, (unsigned)st.ack_timeouts, (unsigned)st.decode_errs, (unsigned)st.wire_bytes,
           g_events, (unsigned)st.sessions, (unsigned)st.lost);
    printf("remote_probe: events by type: keys %d, buttons %d, encoders %d, master %d, pressure %d\n", g_by_type[1],
           g_by_type[2], g_by_type[3], g_by_type[4], g_by_type[5]);
    if (rfm_session_hello(s))
        printf("remote_probe: the unit answered HELLO\n");
    rfm_mac_free(g_mac);
    rfm_session_free(s);
    return st.acks > 0 && active_ms > 0 ? 0 : 1;
}
