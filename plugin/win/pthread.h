/* SPDX-License-Identifier: GPL-3.0-only */
/* The few pthread calls RemoteFM1's host glue (remote/RemoteFM1/host/src/macos/host.c, its receive queue) makes, on
 * Win32 primitives, so that file builds unmodified on Windows (CMakeLists.txt: remotefm1). Only what it uses. */
#ifndef FM1_WIN_PTHREAD_H
#define FM1_WIN_PTHREAD_H
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <time.h>

typedef SRWLOCK pthread_mutex_t;
typedef CONDITION_VARIABLE pthread_cond_t;
typedef int pthread_mutexattr_t, pthread_condattr_t;

static __inline int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)
{
    (void)a;
    InitializeSRWLock(m);
    return 0;
}
static __inline int pthread_mutex_destroy(pthread_mutex_t *m) { (void)m; return 0; }
static __inline int pthread_mutex_lock(pthread_mutex_t *m) { AcquireSRWLockExclusive(m); return 0; }
static __inline int pthread_mutex_unlock(pthread_mutex_t *m) { ReleaseSRWLockExclusive(m); return 0; }
static __inline int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a)
{
    (void)a;
    InitializeConditionVariable(c);
    return 0;
}
static __inline int pthread_cond_destroy(pthread_cond_t *c) { (void)c; return 0; }
static __inline int pthread_cond_signal(pthread_cond_t *c) { WakeConditionVariable(c); return 0; }
static __inline int pthread_cond_broadcast(pthread_cond_t *c) { WakeAllConditionVariable(c); return 0; }
static __inline int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m)
{
    return SleepConditionVariableSRW(c, m, INFINITE, 0) ? 0 : -1;
}
/* abstime: CLOCK_REALTIME, as gettimeofday (sys/time.h here) gives it */
static __inline int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *abstime)
{
    struct timespec now;
    long long ms;
    timespec_get(&now, TIME_UTC);
    ms = ((long long)abstime->tv_sec - (long long)now.tv_sec) * 1000LL + (abstime->tv_nsec - now.tv_nsec) / 1000000L;
    if (ms < 0)
        ms = 0;
    return SleepConditionVariableSRW(c, m, (DWORD)ms, 0) ? 0 : 138 /* ETIMEDOUT */;
}
#endif
