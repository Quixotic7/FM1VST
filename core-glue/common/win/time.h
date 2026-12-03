/* SPDX-License-Identifier: GPL-3.0-only */
/* time.h for the cores on Windows: the C runtime's, plus POSIX clock_gettime (CLOCK_REALTIME and CLOCK_MONOTONIC,
 * both from C11's timespec_get: the firmwares' host code measures with it, it never paces the device clock) and
 * nanosleep. */
#include_next <time.h>
#ifndef FM1W_TIME_H
#define FM1W_TIME_H
#ifndef CLOCK_REALTIME
typedef int clockid_t;
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
#define CLOCK_PROCESS_CPUTIME_ID 2
#define CLOCK_THREAD_CPUTIME_ID 3
static __inline int clock_gettime(clockid_t id, struct timespec *ts)
{
    (void)id;
    return timespec_get(ts, TIME_UTC) ? 0 : -1;
}
#endif
#endif
