/* SPDX-License-Identifier: GPL-3.0-only
 * Based on plugin/RemoteMidi.c (FM1VST's CoreMIDI back end, itself based on RemoteFM1's host/src/macos/coremidi.c,
 * Copyright (C) 2026 RemoteFM1 contributors). */
/* FM1VST's WinMM back end for libremotefm1 on Windows: the same interface (mac_priv.h's cm_*), so RemoteFM1's host
 * glue (host/src/macos/host.c, built unmodified against plugin/win's pthread shim) runs over it.
 *
 * Discovery: WinMM has no USB IDs (wMid / wPid are the driver's, not the device's), so a port pair is a candidate by
 * its name only (RemoteCandidates.h's rule without the USB property: "FM-1" in the name, never an updater port), as
 * for Bluetooth MIDI on macOS. An output and an input are a pair when their names match (Windows names both sides of
 * a USB MIDI device alike; "MIDIIN2 (FM-1)" / "MIDIOUT2 (FM-1)" for the further ports). The session sends HELLO to
 * candidates only, so other MIDI hardware never gets a message.
 *
 * An endpoint is (WinMM device index + 1); its unique ID is a hash of its name, so a link is recognised across
 * scans even when other devices come and go. Input: one midiIn handle per connected source, short messages and SysEx
 * (eight 64 KiB buffers, re-queued from the callback as RtMidi does) pushed into the receive queue as they come.
 * Output: midiOutLongMsg for SysEx (waited for: the header is reused), midiOutShortMsg for the panel's plain MIDI. */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "RemoteCandidates.h"
#include "mac_priv.h"

#define CM_MAX_DEV 64
#define CM_NBUF 8
#define CM_BUFLEN 65536

typedef struct {
    HMIDIIN h;
    uint16_t tag;
    volatile LONG closing;
    MIDIHDR hdr[CM_NBUF];
    char *mem[CM_NBUF];
    rxq_t *q;
} cm_in_t;

struct cm {
    rxq_t *q;
    cm_in_t *in[CM_MAX_DEV];                 /* by input index */
    HMIDIOUT out[CM_MAX_DEV];                /* by output index, opened on first send */
    MIDIHDR ohdr;
};

static int contains_ci(const char *hay, const char *needle)
{
    size_t i, j, nh, nn;
    if (!hay || !needle)
        return 0;
    nh = strlen(hay);
    nn = strlen(needle);
    for (i = 0; i + nn <= nh; i++) {
        for (j = 0; j < nn && tolower((unsigned char)hay[i + j]) == tolower((unsigned char)needle[j]); j++)
            ;
        if (j == nn)
            return 1;
    }
    return 0;
}

int fm1_remote_midi_candidate(int has_usb, int32_t usb_id, const char *device_name, const char *endpoint_name)
{
    if (contains_ci(endpoint_name, "update"))
        return 0;
    if (has_usb)
        return usb_id == FM1_REMOTE_USB_ID;
    return contains_ci(device_name, "FM-1") || contains_ci(endpoint_name, "FM-1");
}

static void utf8(const WCHAR *w, char *out, size_t n)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, (int)n, NULL, NULL))
        out[0] = 0;
    out[n - 1] = 0;
}

static void in_name(UINT i, char *out, size_t n)
{
    MIDIINCAPSW caps;
    out[0] = 0;
    if (midiInGetDevCapsW(i, &caps, sizeof caps) == MMSYSERR_NOERROR)
        utf8(caps.szPname, out, n);
}

static void out_name(UINT i, char *out, size_t n)
{
    MIDIOUTCAPSW caps;
    out[0] = 0;
    if (midiOutGetDevCapsW(i, &caps, sizeof caps) == MMSYSERR_NOERROR)
        utf8(caps.szPname, out, n);
}

/* "MIDIOUT2 (FM-1)" and "MIDIIN2 (FM-1)" are a pair; so are equal names */
static void base_name(const char *name, char *out, size_t n)
{
    const char *p = name;
    if (!strncmp(p, "MIDIIN", 6) || !strncmp(p, "MIDIOUT", 7)) {
        p += p[4] == 'I' ? 6 : 7;
        while (*p >= '0' && *p <= '9')
            p++;
        while (*p == ' ')
            p++;
    }
    snprintf(out, n, "%s", p);
}

static int32_t name_uid(const char *s)       /* FNV-1a, never 0 */
{
    uint32_t h = 2166136261u;
    for (; *s; s++)
        h = (h ^ (uint8_t)*s) * 16777619u;
    return (int32_t)(h ? h : 1u);
}

cm_t *cm_open(rxq_t *q, int midi_restart, char *err, size_t errn)
{
    cm_t *c = (cm_t *)calloc(1, sizeof *c);
    (void)midi_restart;
    if (!c) {
        snprintf(err, errn, "WinMM: no memory");
        return NULL;
    }
    c->q = q;
    return c;
}

static void close_in(cm_in_t *in)
{
    int i;
    if (!in)
        return;
    InterlockedExchange(&in->closing, 1);
    midiInStop(in->h);
    midiInReset(in->h);                      /* (returns the SysEx buffers: not re-queued while closing) */
    for (i = 0; i < CM_NBUF; i++) {
        if (in->mem[i]) {
            midiInUnprepareHeader(in->h, &in->hdr[i], sizeof in->hdr[i]);
            free(in->mem[i]);
        }
    }
    midiInClose(in->h);
    free(in);
}

void cm_close(cm_t *c)
{
    int i;
    if (!c)
        return;
    for (i = 0; i < CM_MAX_DEV; i++) {
        close_in(c->in[i]);
        if (c->out[i]) {
            midiOutReset(c->out[i]);
            midiOutClose(c->out[i]);
        }
    }
    free(c);
}

int cm_scan(cm_t *c, cm_cand_t *out, int max, int allow_devices, const char *virtual_name, const char *filter)
{
    int n = 0;
    UINT i, k, nout, nin;
    (void)c;
    (void)virtual_name;                      /* (no virtual ports on Windows: the tests' loopback is macOS only) */
    if (!allow_devices)
        return 0;
    nout = midiOutGetNumDevs();
    nin = midiInGetNumDevs();
    for (i = 0; i < nout && i < CM_MAX_DEV && n < max; i++) {
        char oname[64], obase[64];
        out_name(i, oname, sizeof oname);
        if (!oname[0] || !fm1_remote_midi_candidate(0, 0, oname, oname))
            continue;                        /* not an FM-1: never touched */
        if (filter && *filter && !contains_ci(oname, filter))
            continue;
        base_name(oname, obase, sizeof obase);
        for (k = 0; k < nin && k < CM_MAX_DEV; k++) {
            char iname[64], ibase[64];
            in_name(k, iname, sizeof iname);
            base_name(iname, ibase, sizeof ibase);
            if (strcmp(ibase, obase))
                continue;
            out[n].src = k + 1u;
            out[n].dst = i + 1u;
            out[n].uid = name_uid(oname);
            snprintf(out[n].name, sizeof out[n].name, "%s", oname);
            n++;
            break;
        }
    }
    return n;
}

/* the status byte's message length (running status is not used by USB MIDI drivers) */
static uint32_t short_len(uint8_t st)
{
    if (st < 0x80)
        return 0;
    if (st < 0xF0)
        return (st & 0xE0) == 0xC0 ? 2u : 3u;
    switch (st) {
    case 0xF1:
    case 0xF3:
        return 2;
    case 0xF2:
        return 3;
    default:
        return 1;
    }
}

static void CALLBACK in_cb(HMIDIIN h, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR p2)
{
    cm_in_t *in = (cm_in_t *)inst;
    (void)p2;
    if (msg == MIM_DATA) {
        uint8_t b[3];
        uint32_t len;
        b[0] = (uint8_t)(p1 & 0xFF);
        b[1] = (uint8_t)((p1 >> 8) & 0xFF);
        b[2] = (uint8_t)((p1 >> 16) & 0xFF);
        len = short_len(b[0]);
        if (len)
            rxq_push(in->q, in->tag, b, len);
    } else if (msg == MIM_LONGDATA) {
        MIDIHDR *hd = (MIDIHDR *)p1;
        if (hd->dwBytesRecorded && !in->closing)
            rxq_push(in->q, in->tag, (const uint8_t *)hd->lpData, hd->dwBytesRecorded);
        if (!in->closing) {
            hd->dwBytesRecorded = 0;
            midiInAddBuffer(h, hd, sizeof *hd);   /* (back in the queue: RtMidi does the same) */
        }
    }
}

int cm_connect(cm_t *c, uint32_t src, uint16_t tag)
{
    cm_in_t *in;
    UINT idx;
    int i;
    if (!src || src > CM_MAX_DEV)
        return -1;
    idx = src - 1u;
    if (c->in[idx])
        return 0;
    in = (cm_in_t *)calloc(1, sizeof *in);
    if (!in)
        return -1;
    in->q = c->q;
    in->tag = tag;
    if (midiInOpen(&in->h, idx, (DWORD_PTR)in_cb, (DWORD_PTR)in, CALLBACK_FUNCTION) != MMSYSERR_NOERROR) {
        free(in);
        return -1;
    }
    for (i = 0; i < CM_NBUF; i++) {
        in->mem[i] = (char *)malloc(CM_BUFLEN);
        if (!in->mem[i])
            break;
        in->hdr[i].lpData = in->mem[i];
        in->hdr[i].dwBufferLength = CM_BUFLEN;
        if (midiInPrepareHeader(in->h, &in->hdr[i], sizeof in->hdr[i]) != MMSYSERR_NOERROR ||
            midiInAddBuffer(in->h, &in->hdr[i], sizeof in->hdr[i]) != MMSYSERR_NOERROR) {
            free(in->mem[i]);
            in->mem[i] = NULL;
            break;
        }
    }
    if (midiInStart(in->h) != MMSYSERR_NOERROR) {
        close_in(in);
        return -1;
    }
    c->in[idx] = in;
    return 0;
}

void cm_disconnect(cm_t *c, uint32_t src)
{
    if (!src || src > CM_MAX_DEV)
        return;
    close_in(c->in[src - 1u]);
    c->in[src - 1u] = NULL;
}

int cm_send(cm_t *c, uint32_t dst, const uint8_t *p, uint32_t n)
{
    UINT idx;
    HMIDIOUT h;
    uint32_t i;
    if (!dst || dst > CM_MAX_DEV || n > 65535u || !n)
        return -1;
    idx = dst - 1u;
    if (!c->out[idx] && midiOutOpen(&c->out[idx], idx, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        c->out[idx] = NULL;
        return -1;
    }
    h = c->out[idx];
    for (i = 0; i < n;) {
        if (p[i] == 0xF0) {                  /* a SysEx message: to its F7 */
            uint32_t e = i + 1u;
            DWORD t0;
            while (e < n && p[e] != 0xF7)
                e++;
            if (e < n)
                e++;
            memset(&c->ohdr, 0, sizeof c->ohdr);
            c->ohdr.lpData = (LPSTR)(p + i);
            c->ohdr.dwBufferLength = e - i;
            if (midiOutPrepareHeader(h, &c->ohdr, sizeof c->ohdr) != MMSYSERR_NOERROR)
                return -1;
            if (midiOutLongMsg(h, &c->ohdr, sizeof c->ohdr) != MMSYSERR_NOERROR) {
                midiOutUnprepareHeader(h, &c->ohdr, sizeof c->ohdr);
                return -1;
            }
            t0 = GetTickCount();
            while (!(c->ohdr.dwFlags & MHDR_DONE) && GetTickCount() - t0 < 2000u)
                Sleep(0);
            while (midiOutUnprepareHeader(h, &c->ohdr, sizeof c->ohdr) == MIDIERR_STILLPLAYING)
                Sleep(1);
            i = e;
        } else {
            uint32_t len = short_len(p[i]), k;
            DWORD m = 0;
            if (!len) {
                i++;                         /* (a stray data byte) */
                continue;
            }
            for (k = 0; k < len && i + k < n; k++)
                m |= (DWORD)p[i + k] << (8u * k);
            midiOutShortMsg(h, m);
            i += len;
        }
    }
    return 0;
}
