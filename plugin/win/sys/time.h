/* SPDX-License-Identifier: GPL-3.0-only */
/* gettimeofday on Windows (wall clock, as timespec_get(TIME_UTC)), for RemoteFM1's host glue (plugin/win/pthread.h). */
#ifndef FM1_WIN_SYS_TIME_H
#define FM1_WIN_SYS_TIME_H
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>   /* struct timeval */
#include <time.h>

static __inline int gettimeofday(struct timeval *tv, void *tz)
{
    struct timespec ts;
    (void)tz;
    timespec_get(&ts, TIME_UTC);
    tv->tv_sec = (long)ts.tv_sec;
    tv->tv_usec = (long)(ts.tv_nsec / 1000);
    return 0;
}
#endif
