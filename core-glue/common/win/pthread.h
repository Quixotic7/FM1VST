/* SPDX-License-Identifier: GPL-3.0-only */
/* pthread for the cores on Windows (core-glue/common/win is on their include path there, last): what the firmwares'
 * host builds use (ChoralRoot's emulator unit: a core-1 thread, its mutex and condition, pthread_self / equal), on
 * Win32 SRW locks, condition variables and CRT threads. Not a full pthread. */
#ifndef FM1W_PTHREAD_H
#define FM1W_PTHREAD_H
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "fm1w_kernel32.h"

typedef uintptr_t pthread_t;                       /* the thread's id */
typedef struct { int unused; } pthread_attr_t;
typedef fm1w_srw_t pthread_mutex_t;
typedef int pthread_mutexattr_t;
typedef fm1w_cv_t pthread_cond_t;
typedef int pthread_condattr_t;
typedef struct { volatile long state; } pthread_once_t;
#define PTHREAD_MUTEX_INITIALIZER {0}
#define PTHREAD_COND_INITIALIZER {0}
#define PTHREAD_ONCE_INIT {0}

static __inline pthread_t pthread_self(void) { return (pthread_t)fm1w_GetCurrentThreadId(); }
static __inline int pthread_equal(pthread_t a, pthread_t b) { return a == b; }

typedef struct {
    void *(*fn)(void *);
    void *arg;
} fm1w_start_t;
static unsigned __stdcall fm1w_thread_main(void *p)
{
    fm1w_start_t s = *(fm1w_start_t *)p;
    free(p);
    s.fn(s.arg);
    return 0;
}
static __inline int pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*fn)(void *), void *arg)
{
    unsigned id = 0;
    uintptr_t h;
    fm1w_start_t *s = (fm1w_start_t *)malloc(sizeof *s);
    (void)a;
    if (!s)
        return ENOMEM;
    s->fn = fn;
    s->arg = arg;
    h = _beginthreadex(NULL, 0, fm1w_thread_main, s, 0, &id);
    if (!h) {
        free(s);
        return EAGAIN;
    }
    fm1w_CloseHandle((void *)h);                   /* (joined by its id: pthread_join opens it again) */
    if (t)
        *t = (pthread_t)id;
    return 0;
}
static __inline int pthread_join(pthread_t t, void **ret)
{
    void *h = fm1w_OpenThread(FM1W_SYNCHRONIZE, 0, (unsigned long)t);
    if (ret)
        *ret = NULL;
    if (!h)
        return 0;                                  /* (already gone) */
    fm1w_WaitForSingleObject(h, FM1W_INFINITE);
    fm1w_CloseHandle(h);
    return 0;
}
static __inline int pthread_detach(pthread_t t) { (void)t; return 0; }

static __inline int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)
{
    (void)a;
    m->p = 0;
    return 0;
}
static __inline int pthread_mutex_destroy(pthread_mutex_t *m) { (void)m; return 0; }
static __inline int pthread_mutex_lock(pthread_mutex_t *m) { fm1w_AcquireSRWLockExclusive(m); return 0; }
static __inline int pthread_mutex_trylock(pthread_mutex_t *m) { return fm1w_TryAcquireSRWLockExclusive(m) ? 0 : EBUSY; }
static __inline int pthread_mutex_unlock(pthread_mutex_t *m) { fm1w_ReleaseSRWLockExclusive(m); return 0; }

static __inline int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a)
{
    (void)a;
    c->p = 0;
    return 0;
}
static __inline int pthread_cond_destroy(pthread_cond_t *c) { (void)c; return 0; }
static __inline int pthread_cond_signal(pthread_cond_t *c) { fm1w_WakeConditionVariable(c); return 0; }
static __inline int pthread_cond_broadcast(pthread_cond_t *c) { fm1w_WakeAllConditionVariable(c); return 0; }
static __inline int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m)
{
    return fm1w_SleepConditionVariableSRW(c, m, FM1W_INFINITE, 0) ? 0 : EINVAL;
}
static __inline int pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *abstime)
{
    struct timespec now;
    long long ms;
    timespec_get(&now, TIME_UTC);
    ms = ((long long)abstime->tv_sec - (long long)now.tv_sec) * 1000LL + (abstime->tv_nsec - now.tv_nsec) / 1000000L;
    if (ms < 0)
        ms = 0;
    return fm1w_SleepConditionVariableSRW(c, m, (unsigned long)ms, 0) ? 0 : ETIMEDOUT;
}
static __inline int sched_yield(void) { fm1w_SwitchToThread(); return 0; }
#endif
